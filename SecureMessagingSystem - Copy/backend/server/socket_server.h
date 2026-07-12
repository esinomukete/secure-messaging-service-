#ifndef SOCKET_SERVER_H
#define SOCKET_SERVER_H

#include <string>
#include <functional>
#include <winsock2.h>

using MessageCallback = std::function<void(const std::string&)>;

class TCPServer {
private:
    SOCKET serverSocket;
    int port;
    bool running;
    MessageCallback callback;
    
public:
    TCPServer(int port);
    ~TCPServer();
    bool initialize();
    bool start(MessageCallback cb);
    void stop();
};

#endif