#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <iomanip>

#pragma comment(lib, "ws2_32.lib")

const int PORT = 8080;
const char* LOG_FILENAME = "chat_log.txt";

// 获取当前时间戳的函数
std::string get_current_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto now_time_t = std::chrono::system_clock::to_time_t(now);
    auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;

    std::stringstream ss;
    ss << std::put_time(std::localtime(&now_time_t), "%Y-%m-%d %H:%M:%S")
       << "." << std::setfill('0') << std::setw(3) << now_ms.count();
    return ss.str();
}

// 带时间戳的日志记录函数
void log_message_with_timestamp(const std::string& message, const std::string& role) {
    std::string timestamp = get_current_timestamp();
    std::ofstream logfile(LOG_FILENAME, std::ios::app);
    if (logfile.is_open()) {
        logfile << "[" << timestamp << "][" << role << "]: " << message << "\n";
        logfile.close();
    }
}

// 原有的函数保持不变
std::string get_chat_history();

int main() {
    std::cout << "Initializing Windows Socket API..." << std::endl;

    // 初始化Winsock
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        std::cerr << "WSAStartup failed with error: " << result << std::endl;
        return 1;
    }
    std::cout << "Winsock initialized successfully." << std::endl;

    // 初始化日志文件（带时间戳）
    log_message_with_timestamp("=== Chat Server Started ===", "System");

    SOCKET server_fd, new_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    // 1. 创建Socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET) {
        std::cerr << "Socket creation failed: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }
    std::cout << "Socket created successfully." << std::endl;

    // 2. 设置Socket选项（地址重用）
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                  (char*)&opt, sizeof(opt)) == SOCKET_ERROR) {
        std::cerr << "setsockopt failed: " << WSAGetLastError() << std::endl;
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    // 3. 绑定地址和端口
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        std::cerr << "Bind failed on port " << PORT << ": " << WSAGetLastError() << std::endl;
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }
    std::cout << "Socket bound to port " << PORT << " successfully." << std::endl;

    // 4. 开始监听
    if (listen(server_fd, 3) == SOCKET_ERROR) {
        std::cerr << "Listen failed: " << WSAGetLastError() << std::endl;
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }
    std::cout << "Server listening on port " << PORT << "..." << std::endl;
    std::cout << "Supported commands: PING, GETLOG" << std::endl;
    std::cout << "Press Ctrl+C to stop the server..." << std::endl;

    // 主循环
    while (true) {
        std::cout << "\nWaiting for a client connection..." << std::endl;

        // 接受客户端连接
        new_socket = accept(server_fd, (struct sockaddr*)&address, &addrlen);
        if (new_socket == INVALID_SOCKET) {
            std::cerr << "Accept failed: " << WSAGetLastError() << std::endl;
            continue;
        }

        // 获取客户端IP地址信息
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(address.sin_addr), client_ip, INET_ADDRSTRLEN);
        std::cout << "Client connected from: " << client_ip << std::endl;
        log_message_with_timestamp("Client connected from: " + std::string(client_ip), "System");

        char buffer[1024] = {0};
        int valread = recv(new_socket, buffer, sizeof(buffer) - 1, 0);

        // 处理客户端请求
        if (valread > 0) {
            buffer[valread] = '\0';
            std::string received_msg(buffer);
            std::cout << "Received from client: " << received_msg << std::endl;

            // 使用带时间戳的日志记录
            log_message_with_timestamp(received_msg, "Received");

            std::string response;

            // 状态机逻辑：处理不同命令
            if (received_msg == "PING") {
                response = "PONG";
                std::cout << "Sending response: PONG" << std::endl;
            } else if (received_msg == "GETLOG") {
                std::cout << "Client requested chat history" << std::endl;
                response = get_chat_history();
                if (response.empty()) {
                    response = "LOG_EMPTY";
                }
            } else {
                response = "ERROR: Unknown command. Use PING or GETLOG";
                std::cerr << "Protocol error: Unknown command '" << received_msg << "'" << std::endl;
                log_message_with_timestamp(response, "Sent-Error");
            }

            // 发送响应给客户端
            int send_result = send(new_socket, response.c_str(), (int)response.length(), 0);
            if (send_result == SOCKET_ERROR) {
                std::cerr << "Send failed: " << WSAGetLastError() << std::endl;
            } else {
                std::cout << "Response sent successfully (" << send_result << " bytes)" << std::endl;
                log_message_with_timestamp(response, "Sent");
            }

        } else if (valread == 0) {
            std::cout << "Client disconnected gracefully." << std::endl;
            log_message_with_timestamp("Client disconnected", "System");
        } else {
            std::cerr << "Receive error: " << WSAGetLastError() << std::endl;
            const char* error_msg = "ERROR: Read failed";
            send(new_socket, error_msg, (int)strlen(error_msg), 0);
            log_message_with_timestamp(error_msg, "Sent-Error");
        }

        // 关闭客户端连接
        closesocket(new_socket);
        std::cout << "Connection closed. Ready for next client." << std::endl;
    }

    // 清理资源
    closesocket(server_fd);
    WSACleanup();
    log_message_with_timestamp("=== Chat Server Stopped ===", "System");
    std::cout << "Server shutdown complete." << std::endl;
    return 0;
}

std::string get_chat_history() {
    std::ifstream logfile(LOG_FILENAME);
    if (!logfile.is_open()) {
        return "ERROR: Log file not found";
    }

    std::stringstream buffer;
    buffer << "=== CHAT HISTORY ===\n";
    buffer << logfile.rdbuf();
    buffer << "=== END OF HISTORY ===";

    return buffer.str();
}
