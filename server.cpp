#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include<vector>
using namespace std;

enum class ServerState {
    WAIT_REQUEST,
    PROCESS_REQUEST,
    HANDLE_ERROR,
    SEND_RESPONSE
};

vector<string> history;
int create_server_socket(int port){
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd < 0){
        perror("Socket");
        return -1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if(bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0){
        perror("bind");
        close(server_fd);
        return -1;
    }
    if (listen(server_fd, 5) < 0) {
        perror("listen");
        close(server_fd);
        return -1;
    }
    return server_fd;
}

string make_response(const string& req){
    if(req == "ping"){
        history.push_back(req);
        return "pong";
    }
    if(req == "/history"){
        if(history.empty()){
            return "history is empty";
        }
        string res = "\n";
        for(const string& msg : history){
            res += msg + "\n";
        }
        return res;
    }
    history.push_back(req);
    return "saved";
}
void process_client(int client_fd) {
    ServerState state = ServerState::WAIT_REQUEST;
    char buffer[1024];
    string request;
    string response;
    bool running = true;

    while (running) {
        switch (state) {
            case ServerState::WAIT_REQUEST: {
                ssize_t bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
                if (bytes > 0) {
                    buffer[bytes] = '\0';
                    request = buffer;
                    state = ServerState::PROCESS_REQUEST;
                } else if (bytes == 0) {
                    cout << "Клиент отключился.\n";
                    running = false;
                } else {
                    perror("recv");
                    state = ServerState::HANDLE_ERROR;
                }
                break;
            }

            case ServerState::PROCESS_REQUEST: {
                cout << "Получено от клиента: " << request << '\n';
                response = make_response(request);
                state = ServerState::SEND_RESPONSE;
                break;
            }

            case ServerState::SEND_RESPONSE: {
                ssize_t sent = send(client_fd, response.c_str(), response.size(), MSG_NOSIGNAL);
                if (sent > 0) {
                    state = ServerState::WAIT_REQUEST;
                } else {
                    perror("send");
                    state = ServerState::HANDLE_ERROR;
                }
                break;
            }

            case ServerState::HANDLE_ERROR: {
                cerr << "Ошибка при обмене данными с клиентом.\n";
                running = false;
                break;
            }
        }
    }
}

int main(){
    int server_fd = create_server_socket(8080);
    if(server_fd < 0){
        return 1;
    }
    cout << "server launched on port 8080\n";

    while(true){
        int client_fd = accept(server_fd, nullptr, nullptr);
        if(client_fd < 0){
            perror("accept");
            continue;
        }
        cout << "Client connected\n";
        process_client(client_fd);
        close(client_fd);
    }
}