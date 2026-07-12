#include "socket_client.h"
#include "../common/constants.h"
#include "../common/utils.h"
#include <iostream>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")

TCPClient::TCPClient() : clientSocket(INVALID_SOCKET), connected(false) {}

TCPClient::~TCPClient() { close(); }

bool TCPClient::initialize() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        logMessage("ERROR", "WSAStartup failed");
        return false;
    }
    
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        logMessage("ERROR", "Socket creation failed");
        WSACleanup();
        return false;
    }
    
    return true;
}

bool TCPClient::connect(const std::string& host, int port) {
    if (clientSocket == INVALID_SOCKET) {
        clientSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (clientSocket == INVALID_SOCKET) {
            logMessage("ERROR", "Socket recreation failed");
            return false;
        }
    }

    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    
    struct hostent* server = gethostbyname(host.c_str());
    if (server == nullptr) {
        logMessage("ERROR", "Host resolution failed");
        return false;
    }
    
    memcpy(&serverAddr.sin_addr.s_addr, server->h_addr, server->h_length);
    
    if (::connect(clientSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        logMessage("ERROR", "Connection failed");
        return false;
    }
    
    connected = true;
    logMessage("INFO", "Connected to " + host + ":" + std::to_string(port));
    return true;
}

bool TCPClient::sendData(const std::string& data) {
    if (!connected) return false;
    
    int dataLength = data.length();
    send(clientSocket, reinterpret_cast<char*>(&dataLength), sizeof(dataLength), 0);
    
    int totalSent = 0;
    while (totalSent < dataLength) {
        int sent = send(clientSocket, data.c_str() + totalSent, dataLength - totalSent, 0);
        if (sent == SOCKET_ERROR) return false;
        totalSent += sent;
    }
    
    logMessage("INFO", "Sent " + std::to_string(totalSent) + " bytes");
    return true;
}

void TCPClient::close() {
    if (clientSocket != INVALID_SOCKET) {
        closesocket(clientSocket);
        clientSocket = INVALID_SOCKET;
    }
    connected = false;
}