#ifndef __UDP_CLIENT_H__
#define __UDP_CLIENT_H__
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string>
#include <iostream>
#include <fcntl.h>  // 用于fcntl函数
#include <chrono>




class UdpClient {
public:
    UdpClient():sockfd_(-1) {
        memset(&serv_addr_, 0, sizeof(serv_addr_));
    }

    ~UdpClient() {
        if(sockfd_ > 0) {
            close(sockfd_);
        }
    }

    bool init(const std::string& ip, int port) {
        // 创建UDP套接字
        if ((sockfd_ = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
            perror("socket creation failed");
            // exit(EXIT_FAILURE);
            return false;
        }

        // 配置服务器地址
        serv_addr_.sin_family = AF_INET;
        serv_addr_.sin_port = htons(port);
        serv_addr_.sin_addr.s_addr = INADDR_ANY;

        // 转换IPv4地址格式
        if (inet_pton(AF_INET, ip.c_str(), &serv_addr_.sin_addr) <= 0) {
            std::cout << "udpclient: Invalid address/ Address not supported\n";
            close(sockfd_);
            return false;
        }

        // 2. 设置非阻塞模式
        int flags = fcntl(sockfd_, F_GETFL, 0);  // 获取当前文件状态标志
        if (flags == -1) {
            std::cerr << "获取文件状态失败: " << strerror(errno) << std::endl;
            close(sockfd_);
            return -1;
        }

        // 添加非阻塞标志（O_NONBLOCK）
        if (fcntl(sockfd_, F_SETFL, flags | O_NONBLOCK) == -1) {
            std::cerr << "设置非阻塞模式失败: " << strerror(errno) << std::endl;
            close(sockfd_);
            return -1;
        }

        return true;
    }

    int send(const char* data, int len) {
        send_start_ = std::chrono::steady_clock::now();
// #if !DO_EXHIBITION
#if 0
        std::cout << "[timestamp] send time (steady_clock) frame " \
            << *((int*)data)  << ": " \
            << send_start_.time_since_epoch().count() << std::endl;
#endif
        // std::string message = "hello";
        // ssize_t sent = sendto(sockfd_, message.c_str(), 5,
        //       MSG_CONFIRM, (const struct sockaddr *)&serv_addr_,
        //       sizeof(serv_addr_));
        return sendto(sockfd_, data, len,
              MSG_CONFIRM, (const struct sockaddr *)&serv_addr_,
              sizeof(serv_addr_));
    }
    
    int recv(char* data, int buffer_size) {
        socklen_t serv_addr_len = sizeof(serv_addr_);
        int len = recvfrom(sockfd_, (char *)data, buffer_size,
                          MSG_WAITALL, (struct sockaddr *)&serv_addr_,
                          &serv_addr_len);
        auto now = std::chrono::steady_clock::now();
        std::cout << "[timestamp] recv time (steady_clock): frame " \
            << *((int*)data)  << ": " \
            << now.time_since_epoch().count() << std::endl;

        std::cout << "control time is " \
            << (now - send_start_).count() << std::endl;

        auto steady_clock_start = std::chrono::steady_clock::now();
        return len;
    }
private:
    int sockfd_;
    struct sockaddr_in serv_addr_;
    std::chrono::_V2::steady_clock::time_point send_start_;
};

#endif // __UDP_CLIENT_H__