#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <string>
using namespace std;

int connect_to_server(const string& ip, int port){
    int sock_fd=  socket(AF_INET, SOCK_STREAM, 0);
    if(sock_fd < 0){
        perror("socket");
        return -1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if(inet_pton(AF_INET, ip.c_str(), &server_addr.sin_addr) <= 0){
        cerr << "ip address is incorrect\n";
        close(sock_fd);
        return -1;
    }
    if(connect(sock_fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) < 0){
        perror("connect");
        close(sock_fd);
        return -1;
    }
    return sock_fd;
}

void launch_chat(int sock_fd){
    string message;
    char buf[1024];
    while(true){
        if(!getline(cin, message) || message == "exit"){
            break;
        }
        if(message.empty()){
            continue;

        }
        if(send(sock_fd, message.c_str(), message.size(), 0) < 0){
            perror("send");
            break;
        }
        ssize_t bytes = recv(sock_fd, buf, sizeof(buf) -1, 0);
        if(bytes <= 0){
            cout << "server interupted connection\n";
            break;
        }
        buf[bytes] = '\0';
        cout << "Server response: " << buf << "\n";
    }

}

int main()
{
    int sock_fd = connect_to_server("127.0.0.1", 8080);
    if(sock_fd < 0){
        return 1;
    }
    cout << "coonection established, enter ping to get answer(exit to escape)\n";
    launch_chat(sock_fd);
    close(sock_fd);
    return 0;
}