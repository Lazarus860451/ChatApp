#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <sstream>

#pragma comment(lib, "ws2_32.lib")

const int PORT = 8080;
const char* SERVER_IP = "127.0.0.1";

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

// 带时间戳的显示函数
void print_with_timestamp(const std::string& message) {
    std::cout << "[" << get_current_timestamp() << "] " << message << std::endl;
}

// 函数声明
bool initialize_winsock();
SOCKET create_and_connect_socket();
void send_command(SOCKET sock, const std::string& command);
void print_banner();

int main() {
    // 打印欢迎信息
    print_banner();

    // 初始化Winsock
    if (!initialize_winsock()) {
        return 1;
    }

    while (true) {
        std::cout << "\nEnter command: ";
        std::string input;
        std::getline(std::cin, input);

        // 处理退出命令
        if (input == "EXIT" || input == "exit" || input == "quit") {
            print_with_timestamp("Exiting client...");
            break;
        }

        // 处理帮助命令
        if (input == "HELP" || input == "help" || input == "?") {
            std::cout << "\nAvailable commands:\n";
            std::cout << "  PING    - Send PING to test server connection\n";
            std::cout << "  GETLOG  - Get chat history\n";
            std::cout << "  EXIT    - Exit client\n";
            std::cout << "  HELP    - Show this help message\n";
            continue;
        }

        // 验证命令有效性
        if (input != "PING" && input != "GETLOG") {
            print_with_timestamp("Error: Unknown command '" + input + "'");
            std::cout << "Type HELP for available commands\n";
            continue;
        }

        // 创建并连接Socket
        SOCKET sock = create_and_connect_socket();
        if (sock == INVALID_SOCKET) {
            continue; // 连接失败，继续下一次循环
        }

        // 发送命令并接收响应
        send_command(sock, input);

        // 关闭Socket连接
        closesocket(sock);
        print_with_timestamp("Connection closed");
    }

    // 清理Winsock
    WSACleanup();
    print_with_timestamp("Client exited. Thank you for using!");
    return 0;
}

// 初始化Winsock
bool initialize_winsock() {
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        print_with_timestamp("WSAStartup failed with error: " + std::to_string(result));
        return false;
    }

    // 检查Winsock版本
    if (LOBYTE(wsaData.wVersion) != 2 || HIBYTE(wsaData.wVersion) != 2) {
        print_with_timestamp("Could not find usable Winsock 2.2");
        WSACleanup();
        return false;
    }

    print_with_timestamp("Winsock 2.2 initialized successfully");
    return true;
}

// 创建Socket并连接到服务器
SOCKET create_and_connect_socket() {
    // 创建Socket
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        print_with_timestamp("Socket creation failed: " + std::to_string(WSAGetLastError()));
        return INVALID_SOCKET;
    }

    // 设置服务器地址
    sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    // 转换IP地址
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        print_with_timestamp("Invalid IP address: " + std::string(SERVER_IP));
        closesocket(sock);
        return INVALID_SOCKET;
    }

    // 连接到服务器
    print_with_timestamp("Connecting to server " + std::string(SERVER_IP) + ":" + std::to_string(PORT) + "...");
    if (connect(sock, (sockaddr*)&serv_addr, sizeof(serv_addr)) == SOCKET_ERROR) {
        int error = WSAGetLastError();
        std::string error_msg = "Connection failed: ";

        // 提供更友好的错误信息
        switch (error) {
            case WSAECONNREFUSED:
                error_msg += "Connection refused. Please make sure server is running.";
                break;
            case WSAETIMEDOUT:
                error_msg += "Connection timeout.";
                break;
            case WSAEHOSTUNREACH:
                error_msg += "Destination host unreachable.";
                break;
            default:
                error_msg += "Error code: " + std::to_string(error);
        }

        print_with_timestamp(error_msg);
        closesocket(sock);
        return INVALID_SOCKET;
    }

    print_with_timestamp("Successfully connected to server!");
    return sock;
}

// 发送命令并接收响应
void send_command(SOCKET sock, const std::string& command) {
    // 发送命令
    int bytes_sent = send(sock, command.c_str(), (int)command.length(), 0);
    if (bytes_sent == SOCKET_ERROR) {
        print_with_timestamp("Send failed: " + std::to_string(WSAGetLastError()));
        return;
    }
    print_with_timestamp("Sent: " + command + " (" + std::to_string(bytes_sent) + " bytes)");

    // 接收响应
    char buffer[8192] = {0};
    int bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0);

    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';
        std::cout << "\n[" << get_current_timestamp() << "] Server response (" << bytes_received << " bytes):\n";
        std::cout << "========================================\n";
        std::cout << buffer << std::endl;
        std::cout << "========================================\n";
    } else if (bytes_received == 0) {
        print_with_timestamp("Server closed the connection");
    } else {
        print_with_timestamp("Receive error: " + std::to_string(WSAGetLastError()));
    }
}

// 打印欢迎信息
void print_banner() {
    std::cout << "========================================\n";
    std::cout << "       Simple Chat Client (with Timestamp)\n";
    std::cout << "========================================\n";
    std::cout << "Server: " << SERVER_IP << ":" << PORT << "\n";
    std::cout << "Type HELP for available commands\n";
    std::cout << "========================================\n\n";
}
