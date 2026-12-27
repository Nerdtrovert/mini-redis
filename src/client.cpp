#include <arpa/inet.h>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace {
constexpr int kPort = 8080;

bool send_all(int socket_fd, const std::string &message) {
    std::size_t sent = 0;
    while (sent < message.size()) {
        const ssize_t bytes = send(
            socket_fd,
            message.data() + sent,
            message.size() - sent,
            0);
        if (bytes <= 0) {
            return false;
        }
        sent += static_cast<std::size_t>(bytes);
    }
    return true;
}

bool is_exit_command(const std::string &line) {
    std::istringstream input(line);
    std::string command;
    input >> command;
    return command == "EXIT";
}
}

int main() {
    const int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1) {
        perror("socket");
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(kPort);
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) != 1) {
        std::cerr << "Invalid server address.\n";
        close(socket_fd);
        return 1;
    }

    if (connect(
            socket_fd,
            reinterpret_cast<sockaddr *>(&server_addr),
            sizeof(server_addr)) == -1) {
        perror("connect");
        close(socket_fd);
        return 1;
    }

    if (!send_all(socket_fd, "MINI-REDIS-CLIENT/1\n")) {
        perror("send");
        close(socket_fd);
        return 1;
    }

    std::string line;
    while (true) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) {
            break;
        }
        if (line.empty()) {
            continue;
        }

        if (!send_all(socket_fd, line + "\n")) {
            perror("send");
            close(socket_fd);
            return 1;
        }
        if (is_exit_command(line)) {
            break;
        }

        std::string response;
        bool response_complete = false;
        char buffer[1024];
        while (!response_complete) {
            const ssize_t bytes = recv(socket_fd, buffer, sizeof(buffer), 0);
            if (bytes <= 0) {
                if (bytes == 0) {
                    std::cerr << "\nServer disconnected before completing the response.\n";
                } else {
                    perror("recv");
                }
                close(socket_fd);
                return 1;
            }

            for (ssize_t i = 0; i < bytes; ++i) {
                if (buffer[i] == '\0') {
                    response_complete = true;
                    break;
                }
                response.push_back(buffer[i]);
            }
        }

        std::cout << response << std::flush;
    }

    close(socket_fd);
    return 0;
}
