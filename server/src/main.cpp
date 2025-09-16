#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <sstream>
// Linux/POSIX 系统调用头文件
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <fcntl.h>
#include <string.h> // for strerror
#include <errno.h>  // for errno

// 包含自定义的线程池
#include "ThreadPool.h"

// --- 全局常量 ---
#define SERVER_PORT 8080    // 服务器监听端口
#define MAX_EVENTS 1024     // epoll_wait 一次最多处理的事件数
#define BUFFER_SIZE 4096    // 网络读写缓冲区大小

// --- 全局资源 ---
// 使用 map 来存储所有连接的客户端 fd 及其地址信息
// 必须使用互斥锁保护，因为它会被主线程和多个工作线程并发访问
std::map<int, sockaddr_in> clients;
std::mutex clients_mutex;
// Epoll 的文件描述符，声明为全局变量以便在 remove_client 中访问
int epoll_fd = -1;

// --- 函数声明 ---
bool set_non_blocking(int fd);
void process_request(int client_fd, const std::string& data);
void add_client(int fd, sockaddr_in addr);
void remove_client(int fd);

// --- 主函数 ---
int main() {
    // 1. 初始化线程池
    ThreadPool thread_pool;
    std::cout << "线程池启动，工作线程数量: " << thread_pool.getCapacity() << std::endl;

    // 2. 创建监听套接字 (listen_fd)
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        perror("socket");
        return 1;
    }

    // 设置 SO_REUSEADDR 选项，允许服务器程序在关闭后立即重启
    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 3. 绑定服务器地址和端口
    sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY); // 监听所有网络接口
    server_addr.sin_port = htons(SERVER_PORT);

    if (bind(listen_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(listen_fd);
        return 1;
    }

    // 4. 开始监听
    if (listen(listen_fd, SOMAXCONN) < 0) { // SOMAXCONN 是系统建议的最大等待队列长度
        perror("listen");
        close(listen_fd);
        return 1;
    }

    // 将监听套接字设置为非阻塞
    if (!set_non_blocking(listen_fd)) {
        close(listen_fd);
        return 1;
    }

    // 5. 创建 epoll 实例
    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) {
        perror("epoll_create1");
        close(listen_fd);
        return 1;
    }

    // 6. 将 listen_fd 注册到 epoll 实例中
    epoll_event event;
    event.events = EPOLLIN; // 监听读事件（新连接）
    event.data.fd = listen_fd;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, listen_fd, &event) < 0) {
        perror("epoll_ctl ADD listen_fd");
        close(listen_fd);
        close(epoll_fd);
        return 1;
    }

    std::cout << "服务器启动成功，监听端口: " << SERVER_PORT << std::endl;

    // 准备好事件数组
    std::vector<epoll_event> events(MAX_EVENTS);

    // 7. 事件循环 (Reactor 的核心)
    while (true) {
        // 阻塞等待事件发生
        int num_events = epoll_wait(epoll_fd, events.data(), MAX_EVENTS, -1);
        if (num_events < 0) {
            if (errno == EINTR) continue; // 被信号中断，正常，继续等待
            perror("epoll_wait");
            continue;
        }

        // 遍历所有发生的事件
        for (int i = 0; i < num_events; ++i) {
            // 如果是listen_fd有事情 则是新连接事件
            if (events[i].data.fd == listen_fd) {
                // a. 有新的客户端连接请求
                while (true) { // 由于是ET模式，需要循环accept直到返回EAGAIN
                    sockaddr_in client_addr;
                    socklen_t client_addr_len = sizeof(client_addr);
                    int client_fd = accept(listen_fd, (struct sockaddr*)&client_addr, &client_addr_len);

                    if (client_fd < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) break; // 所有新连接已处理完毕
                        perror("accept");
                        break;
                    }

                    set_non_blocking(client_fd);
                    
                    // 将新的 client_fd 注册到 epoll
                    event.events = EPOLLIN | EPOLLET; // 监听读事件，并设置为边缘触发(ET)模式
                    event.data.fd = client_fd;
                    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event) < 0) {
                        perror("epoll_ctl ADD client_fd");
                        close(client_fd);
                    } else {
                        // 添加到全局客户端列表中（线程安全）
                        add_client(client_fd, client_addr);
                    }
                }
            } else {   // 否则就是之前注册的客户端套接字有事情 也就是
                // b. 已连接的客户端发来了数据
                int client_fd = events[i].data.fd;
                char buffer[BUFFER_SIZE];
                std::string received_data;

                // 由于是 ET 模式，必须一次性把socket缓冲区的数据全部读完
                while (true) {
                    ssize_t bytes_read = read(client_fd, buffer, BUFFER_SIZE);
                    if (bytes_read == -1) {
                        // 如果 errno 是 EAGAIN 或 EWOULDBLOCK，说明数据已经读完
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            break; 
                        }
                        // 其他错误，表示连接出错了
                        perror("read");
                        remove_client(client_fd); // 移除出错的客户端
                        break;
                    } else if (bytes_read == 0) {
                        // 客户端主动关闭了连接
                        remove_client(client_fd);
                        break;
                    } else {
                        // 成功读取到数据，追加到字符串
                        received_data.append(buffer, bytes_read);
                    }
                }

                // 如果成功读取到数据，就将处理任务交给线程池
                if (!received_data.empty()) {
                    // **核心步骤**：主线程(I/O线程)将业务逻辑处理任务提交给线程池
                    thread_pool.submit(process_request, client_fd, std::move(received_data));
                }
            }
        }
    }

    // 理论上不会执行到这里，但保持良好习惯
    close(listen_fd);
    close(epoll_fd);
    return 0;
}


// --- 辅助函数实现 ---

// 函数：设置文件描述符为非阻塞模式
bool set_non_blocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        perror("fcntl(F_GETFL)");
        return false;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("fcntl(F_SETFL)");
        return false;
    }
    return true;
}

// 函数：处理业务逻辑（此函数在工作线程中执行）
// 目前实现一个简单的聊天广播功能
void process_request(int client_fd, const std::string& data) {
    // 使用 std::hash 将 thread::id 转换为一个整数
    auto thread_id_hash = std::hash<std::thread::id>{}(std::this_thread::get_id());

    std::cout << "工作线程 " << thread_id_hash // 直接打印这个整数
              << " 正在处理来自 fd=" << client_fd 
              << " 的请求。" << std::endl;


    // TODO: 在这里解析自定义协议头，判断是聊天还是文件
    // 示例：将收到的消息广播给所有其他客户端
    
    // 构造要广播的消息
    std::string message_to_send = "用户 " + std::to_string(client_fd) + " 说: " + data;

    // 锁住 clients map 以安全地遍历
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (const auto& pair : clients) {
        // 不把消息发回给发送者自己
        if (pair.first != client_fd) {
            // 直接向客户端socket写入数据
            // 注意：大规模写操作也可能阻塞，更复杂的模型会把写操作也交给I/O线程处理
            write(pair.first, message_to_send.c_str(), message_to_send.length());
        }
    }
}

// 函数：添加一个新客户端（线程安全）
void add_client(int fd, sockaddr_in addr) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    clients[fd] = addr;
    
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &addr.sin_addr, client_ip, INET_ADDRSTRLEN);
    std::cout << "[新连接] " << client_ip << ":" << ntohs(addr.sin_port) 
              << " (fd=" << fd << "), 当前在线: " << clients.size() << " 人" << std::endl;
}

// 函数：移除一个客户端（线程安全）
void remove_client(int fd) {
    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        if (clients.find(fd) == clients.end()) {
            return; // 避免重复移除
        }
        clients.erase(fd);
    } // 锁在这里释放
    
    // 从 epoll 实例中移除描述符（epoll_ctl本身是线程安全的）
    if (epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr) < 0) {
        perror("epoll_ctl DEL client_fd");
    }
    
    close(fd); // 关闭文件描述符
    std::cout << "[断开连接] 客户端 (fd=" << fd << ")" 
              << ", 当前在线: " << clients.size() << " 人" << std::endl;
}