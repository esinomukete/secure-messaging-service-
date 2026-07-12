#ifndef SOCKET_CLIENT_H
#define SOCKET_CLIENT_H

#include <string>
#include <winsock2.h>

class TCPClient {
private:
    SOCKET clientSocket;
    bool connected;
    
public:
    TCPClient();
    ~TCPClient();
    bool initialize();
    bool connect(const std::string& host, int port);
    bool sendData(const std::string& data);
    void close();
    bool isConnected() const { return connected; }
};

#endif