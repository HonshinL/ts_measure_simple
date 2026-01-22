#ifndef __UDP_SENDER_ENGINE_H__
#define __UDP_SENDER_ENGINE_H__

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

// 分片头部结构（网络字节序）
#pragma pack(push, 1)
struct FragmentHeader {
    uint32_t total_length;    // 总数据长度
    uint16_t fragment_id;     // 当前分片ID
    uint16_t total_fragments; // 总分片数
    uint32_t packet_id;       // 数据包唯一标识
    uint8_t  is_last;         // 是否为最后一个分片
    uint16_t checksum;        // 校验和
};
#pragma pack(pop)

// UDP发送引擎配置结构体
struct UdpSenderConfig {
    std::string target_ip = "127.0.0.1"; // 目标IP地址
    uint16_t target_port = 12345;        // 目标端口
    int mtu = 1472;                      // MTU大小
    int send_buffer_size = 8192;         // 发送缓冲区大小
    int timeout_ms = 5000;               // 超时时间(毫秒)
    bool enable_broadcast = false;       // 是否允许广播
    int fragment_delay_ms = 10;          // 分片发送间隔(毫秒)
};

// 计算简单校验和
uint16_t calculateChecksum(const uint8_t* data, size_t length);

// UDP发送引擎类（单例模式，支持大数据分片）
class UdpSenderEngine {
private:
    int socket_fd_;               // 套接字文件描述符
    UdpSenderConfig config_;      // 配置信息
    sockaddr_in target_addr_;     // 目标地址结构
    std::atomic<bool> is_running_; // 引擎运行状态
    std::thread sender_thread_;   // 发送线程
    std::mutex send_mutex_;       // 发送互斥锁
    std::atomic<uint32_t> next_packet_id_; // 下一个数据包ID
    static std::once_flag init_flag_; // 单例初始化标志
    static std::unique_ptr<UdpSenderEngine> instance_; // 单例实例

    // 私有构造函数，防止外部实例化
    UdpSenderEngine() : socket_fd_(-1), is_running_(false), next_packet_id_(1) {}

public:
    // 私有析构函数
    ~UdpSenderEngine() {
        stop();
    }

    // 禁止拷贝构造和赋值操作
    UdpSenderEngine(const UdpSenderEngine&) = delete;
    UdpSenderEngine& operator=(const UdpSenderEngine&) = delete;

    // 初始化套接字
    bool initSocket();

    // 线程主函数
    void threadMain();

    // 计算分片大小
    size_t getFragmentDataSize() const;

    // 发送单个分片
    ssize_t sendFragment(const FragmentHeader& header, const uint8_t* data, size_t data_len);

public:
    // 获取单例实例
    static UdpSenderEngine& getInstance() {
        std::call_once(init_flag_, []() {
            instance_.reset(new UdpSenderEngine());
        });
        return *instance_;
    }

    // 配置引擎（必须在启动前调用）
    void configure(const UdpSenderConfig& config);

    // 获取当前配置
    const UdpSenderConfig& getConfig() const {
        return config_;
    }

    // 启动引擎
    bool start();

    // 停止引擎
    void stop();

    // 发送数据(自动分片)
    bool sendProtocolData(const uint8_t* data, size_t length);

    // 发送字符串数据(自动分片)
    bool sendProtocolData(const std::string& data);

    // 检查引擎是否在运行
    bool isRunning() const {
        return is_running_;
    }

    // 修改MTU设置
    bool setMTU(int mtu) {
        if (mtu <= static_cast<int>(sizeof(FragmentHeader))) {
            return false;
        }
        
        std::lock_guard<std::mutex> lock(send_mutex_);
        config_.mtu = mtu;
        return true;
    }

    // 修改目标地址
    bool setTargetAddress(const std::string& ip, uint16_t port);
};


#endif // __UDP_SENDER_ENGINE_H__