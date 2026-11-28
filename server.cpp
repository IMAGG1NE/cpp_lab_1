#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <string>
using namespace std;

int create_server_socket(int port){
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd < 0){
        perror("Socket");
        return -1;
    }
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
        return "pong";
    }
    return "unkown command";
}

void process_client(int client_fd){
    char buf[1024];
    while(true){
        ssize_t bytes = recv(client_fd, buf, sizeof(buf)-1, 0);
        if(bytes <= 0){
            cout << "Client interupted connection";
            break;
        }
        buf[bytes] = '\0';
        string request(buf);
        cout << "message from client: " << request << "\n";
        string response = make_response(request);
        send(client_fd, response.c_str(), response.size(), 0);
    }
}


int main(){
    int server_fd = create_server_socket(8080);
    if(server_fd < 0){
        return 1;
    }
    cout << "server launched on port 8080\n";
    int client_fd = accept(server_fd, nullptr, nullptr);
    if(client_fd < 0){
        perror("accept");
        close(server_fd);
        return 1;
    }
    cout << "Client connected\n";
    process_client(client_fd);
    close(client_fd);
    close(server_fd);
}