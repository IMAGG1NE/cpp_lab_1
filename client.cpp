#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <iostream>
#include <string>

using namespace std;

enum class ClientState {
    CREATE_REQUEST,
    WAIT_RESPONSE,
    READ_RESPONSE,
    HANDLE_ERROR
};

int connect_to_server(const string& ip, int port) {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket");
        return -1;
    }

    timeval tv{};
    tv.tv_sec = 5;
    setsockopt(sock_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    if (inet_pton(AF_INET, ip.c_str(), &server_addr.sin_addr) <= 0) {
        cerr << "ip address is incorrect\n";
        close(sock_fd);
        return -1;
    }

    if (connect(sock_fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
        perror("connect");
        close(sock_fd);
        return -1;
    }
    return sock_fd;
}

void launch_chat(int& sock_fd, const string& ip, int port) {
    ClientState state = ClientState::CREATE_REQUEST;
    string message;
    char buf[1024];
    bool running = true;

    while (running) {
        switch (state) {
            case ClientState::CREATE_REQUEST: {
                cout << "> ";
                if (!getline(cin, message) || message == "exit") {
                    running = false;
                } else if (!message.empty()) {
                    state = ClientState::WAIT_RESPONSE;
                }
                break;
            }

            case ClientState::WAIT_RESPONSE: {
                if (send(sock_fd, message.c_str(), message.size(), MSG_NOSIGNAL) > 0) {
                    state = ClientState::READ_RESPONSE;
                } else {
                    perror("send");
                    state = ClientState::HANDLE_ERROR;
                }
                break;
            }

            case ClientState::READ_RESPONSE: {
                ssize_t bytes = recv(sock_fd, buf, sizeof(buf) - 1, 0);
                if (bytes > 0) {
                    buf[bytes] = '\0';
                    cout << "Server response: " << buf << "\n";
                    state = ClientState::CREATE_REQUEST;
                } else {
                    state = ClientState::HANDLE_ERROR;
                }
                break;
            }

            case ClientState::HANDLE_ERROR: {
                cout << "server interrupted connection. Press Enter to reconnect (or type 'exit'): ";
                close(sock_fd);
                sock_fd = -1;

                if (!getline(cin, message) || message == "exit") {
                    running = false;
                    break;
                }

                sock_fd = connect_to_server(ip, port);
                if (sock_fd >= 0) {
                    cout << "reconnected to server\n";
                    state = ClientState::CREATE_REQUEST;
                }
                break;
            }
        }
    }
}

int main() {
    int sock_fd = connect_to_server("127.0.0.1", 8080);
    if (sock_fd < 0) {
        return 1;
    }
    cout << "connection established, enter ping to get answer (exit to escape)\n";
    launch_chat(sock_fd, "127.0.0.1", 8080);
    if (sock_fd >= 0) {
        close(sock_fd);
    }
    return 0;
}