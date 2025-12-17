#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <cstring>
#include <chrono>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstdint>
#include <sstream>
#include <algorithm>
#include <memory>
#include "udp_sender_engine.h"

// 初始化静态成员
std::once_flag UdpSenderEngine::init_flag_;
std::unique_ptr<UdpSenderEngine> UdpSenderEngine::instance_ = nullptr;

// 计算简单校验和
uint16_t calculateChecksum(const uint8_t* data, size_t length) {
    uint32_t sum = 0;
    for (size_t i = 0; i < length; ++i) {
        sum += data[i];
    }
    return static_cast<uint16_t>(sum & 0xFFFF);
}

// 初始化套接字
bool UdpSenderEngine::initSocket() {
    // 创建UDP套接字
    socket_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_fd_ < 0) {
        std::cerr << "创建套接字失败: " << strerror(errno) << std::endl;
        return false;
    }

    // 设置发送缓冲区大小
    int buffer_size = config_.send_buffer_size;
    if (setsockopt(socket_fd_, SOL_SOCKET, SO_SNDBUF, 
                  &buffer_size, sizeof(buffer_size)) < 0) {
        std::cerr << "设置发送缓冲区失败: " << strerror(errno) << std::endl;
        // 不中断，继续执行
    }

    // 设置超时时间
    struct timeval timeout;
    timeout.tv_sec = config_.timeout_ms / 1000;
    timeout.tv_usec = (config_.timeout_ms % 1000) * 1000;
    if (setsockopt(socket_fd_, SOL_SOCKET, SO_SNDTIMEO, 
                  &timeout, sizeof(timeout)) < 0) {
        std::cerr << "设置超时失败: " << strerror(errno) << std::endl;
        close(socket_fd_);
        return false;
    }

    // 允许广播
    if (config_.enable_broadcast) {
        int broadcast = 1;
        if (setsockopt(socket_fd_, SOL_SOCKET, SO_BROADCAST, 
                      &broadcast, sizeof(broadcast)) < 0) {
            std::cerr << "设置广播失败: " << strerror(errno) << std::endl;
            close(socket_fd_);
            return false;
        }
    }

    // 初始化目标地址结构
    memset(&target_addr_, 0, sizeof(target_addr_));
    target_addr_.sin_family = AF_INET;
    target_addr_.sin_port = htons(config_.target_port);
    
    // 转换IP地址
    if (inet_pton(AF_INET, config_.target_ip.c_str(), 
                 &target_addr_.sin_addr) <= 0) {
        std::cerr << "无效的IP地址: " << config_.target_ip << std::endl;
        close(socket_fd_);
        return false;
    }

    return true;
}

// 线程主函数
void UdpSenderEngine::threadMain() {
    while (is_running_) {
        // 可以在这里添加周期性发送逻辑
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

// 计算分片大小
size_t UdpSenderEngine::getFragmentDataSize() const {
    // 分片数据大小 = MTU - 分片头部大小
    return config_.mtu - sizeof(FragmentHeader);
}

// 发送单个分片
ssize_t UdpSenderEngine::sendFragment(const FragmentHeader& header, const uint8_t* data, size_t data_len) {
    if (!is_running_ || socket_fd_ == -1) {
        std::cerr << "引擎未运行，无法发送分片" << std::endl;
        return -1;
    }

    // 构建完整的分片数据包
    size_t packet_size = sizeof(FragmentHeader) + data_len;
    std::vector<uint8_t> packet(packet_size);

    // 复制头部（需要转换为网络字节序）
    FragmentHeader net_header;
    net_header.total_length = htonl(header.total_length);
    net_header.fragment_id = htons(header.fragment_id);
    net_header.total_fragments = htons(header.total_fragments);
    net_header.packet_id = htonl(header.packet_id);
    net_header.is_last = header.is_last;
    net_header.checksum = htons(header.checksum);
    
    memcpy(packet.data(), &net_header, sizeof(FragmentHeader));
    
    // 复制数据
    if (data_len > 0 && data != nullptr) {
        memcpy(packet.data() + sizeof(FragmentHeader), data, data_len);
    }

    // 发送分片
    std::lock_guard<std::mutex> lock(send_mutex_);
    ssize_t bytes_sent = sendto(socket_fd_, 
                               packet.data(), 
                               packet_size, 
                               0, 
                               reinterpret_cast<struct sockaddr*>(&target_addr_), 
                               sizeof(target_addr_));

    if (bytes_sent < 0) {
        std::cerr << "分片发送失败: " << strerror(errno) << std::endl;
    } else if (bytes_sent != static_cast<ssize_t>(packet_size)) {
        std::cerr << "分片发送不完整: 预期发送 " << packet_size 
                  << " 字节，实际发送 " << bytes_sent << " 字节" << std::endl;
    }

    return bytes_sent;
}

// 配置引擎（必须在启动前调用）
void UdpSenderEngine::configure(const UdpSenderConfig& config) {
    std::lock_guard<std::mutex> lock(send_mutex_);
    config_ = config;
}

// 启动引擎
bool UdpSenderEngine::start() {
    std::lock_guard<std::mutex> lock(send_mutex_);
    
    if (is_running_) {
        std::cout << "引擎已经在运行中" << std::endl;
        return true;
    }

    // 检查MTU是否合理
    if (config_.mtu <= static_cast<int>(sizeof(FragmentHeader))) {
        std::cerr << "MTU设置过小，至少需要 " << sizeof(FragmentHeader) + 1 << " 字节" << std::endl;
        return false;
    }

    // 初始化套接字
    if (!initSocket()) {
        return false;
    }

    is_running_ = true;
    // 启动发送线程
    sender_thread_ = std::thread(&UdpSenderEngine::threadMain, this);
    std::cout << "UDP发送引擎已启动，目标: " << config_.target_ip 
              << ":" << config_.target_port 
              << ", MTU: " << config_.mtu 
              << ", 最大分片数据: " << getFragmentDataSize() << "字节" << std::endl;
    return true;
}

// 停止引擎
void UdpSenderEngine::stop() {
    std::lock_guard<std::mutex> lock(send_mutex_);
    
    if (!is_running_) return;

    is_running_ = false;
    if (sender_thread_.joinable()) {
        sender_thread_.join();
    }

    if (socket_fd_ != -1) {
        close(socket_fd_);
        socket_fd_ = -1;
    }

    std::cout << "UDP发送引擎已停止" << std::endl;
}

// 发送数据(自动分片)
bool UdpSenderEngine::sendProtocolData(const uint8_t* data, size_t length) {
    if (!is_running_ || socket_fd_ == -1) {
        std::cerr << "引擎未运行，无法发送数据" << std::endl;
        return false;
    }

    if (!data || length == 0) {
        std::cerr << "无效的发送数据" << std::endl;
        return false;
    }

    // 获取分片数据大小
    size_t fragment_data_size = getFragmentDataSize();
    if (fragment_data_size <= 0) {
        std::cerr << "分片大小计算错误" << std::endl;
        return false;
    }

    // 计算总分片数
    uint16_t total_fragments = static_cast<uint16_t>(
        (length + fragment_data_size - 1) / fragment_data_size
    );

    // 获取数据包ID
    uint32_t packet_id = next_packet_id_++;

    std::cout << "开始发送数据包 #" << packet_id 
              << ", 总长度: " << length 
              << ", 总分片数: " << total_fragments << std::endl;

    // 发送所有分片
    for (uint16_t frag_id = 0; frag_id < total_fragments; ++frag_id) {
        // 计算当前分片数据偏移和长度
        size_t offset = frag_id * fragment_data_size;
        size_t current_len = std::min(fragment_data_size, length - offset);
        
        // 准备分片头部
        FragmentHeader header;
        header.total_length = static_cast<uint32_t>(length);
        header.fragment_id = frag_id;
        header.total_fragments = total_fragments;
        header.packet_id = packet_id;
        header.is_last = (frag_id == total_fragments - 1) ? 1 : 0;
        header.checksum = calculateChecksum(data + offset, current_len);

        // 发送分片
        ssize_t sent = sendFragment(header, data + offset, current_len);
        if (sent < 0) {
            std::cerr << "数据包 #" << packet_id 
                      << " 分片 " << frag_id << " 发送失败" << std::endl;
            return false;
        }

        // 输出进度
        if (frag_id % 10 == 0 || header.is_last) {
            std::cout << "数据包 #" << packet_id 
                      << " 分片 " << frag_id + 1 << "/" << total_fragments 
                      << " 发送完成" << std::endl;
        }

        // 分片之间添加延迟，避免网络拥塞
        if (config_.fragment_delay_ms > 0 && !header.is_last) {
            std::this_thread::sleep_for(std::chrono::milliseconds(config_.fragment_delay_ms));
        }
    }

    std::cout << "数据包 #" << packet_id << " 所有分片发送完成" << std::endl;
    return true;
}

// 发送字符串数据(自动分片)
bool UdpSenderEngine::sendProtocolData(const std::string& data) {
    return sendProtocolData(reinterpret_cast<const uint8_t*>(data.data()), data.size());
}

// 修改目标地址
bool UdpSenderEngine::setTargetAddress(const std::string& ip, uint16_t port) {
    std::lock_guard<std::mutex> lock(send_mutex_);
    
    // 暂时保存旧配置
    UdpSenderConfig old_config = config_;
    
    // 更新配置
    config_.target_ip = ip;
    config_.target_port = port;
    
    // 如果引擎正在运行，需要重新初始化套接字
    if (is_running_) {
        // 先关闭当前套接字
        if (socket_fd_ != -1) {
            close(socket_fd_);
            socket_fd_ = -1;
        }
        
        // 重新初始化
        if (!initSocket()) {
            // 初始化失败，恢复旧配置
            config_ = old_config;
            initSocket(); // 尝试恢复旧配置
            return false;
        }
    }
    
    return true;
}

// 示例用法
int main_test() {
    // 获取单例实例
    UdpSenderEngine& sender = UdpSenderEngine::getInstance();
    
    // 配置引擎
    UdpSenderConfig config;
    config.target_ip = "127.0.0.1";
    config.target_port = 12345;
    config.mtu = 1472;
    config.fragment_delay_ms = 5;
    sender.configure(config);
    
    // 启动引擎
    if (!sender.start()) {
        std::cerr << "启动发送引擎失败" << std::endl;
        return 1;
    }

    try {
        // 测试1: 发送小数据(不需要分片)
        std::string small_data = "这是一个不需要分片的小数据";
        if (sender.sendProtocolData(small_data)) {
            std::cout << "小数据发送成功" << std::endl;
        }

        // 测试2: 发送大数据(需要分片)
        const size_t big_data_size = 1024 * 10; // 10KB数据
        std::vector<uint8_t> big_data(big_data_size);
        
        // 填充测试数据
        for (size_t i = 0; i < big_data_size; ++i) {
            big_data[i] = static_cast<uint8_t>(i % 256);
        }
        
        if (sender.sendProtocolData(big_data.data(), big_data.size())) {
            std::cout << big_data_size << "字节大数据发送成功" << std::endl;
        }

        // 测试3: 动态修改目标地址
        if (sender.setTargetAddress("127.0.0.1", 54321)) {
            std::cout << "目标地址已修改" << std::endl;
            sender.sendProtocolData("这是发送到新地址的数据");
        }
    } catch (const std::exception& e) {
        std::cerr << "发送过程中发生错误: " << e.what() << std::endl;
    }

    // 停止引擎
    sender.stop();
    return 0;
}