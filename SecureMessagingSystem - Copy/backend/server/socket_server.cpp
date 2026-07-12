#include "socket_server.h"
#include "../common/constants.h"
#include "../common/utils.h"
#include <iostream>

#pragma comment(lib, "ws2_32.lib")

TCPServer::TCPServer(int port) : port(port), running(false) {
    serverSocket = INVALID_SOCKET;
}

TCPServer::~TCPServer() { stop(); }

bool TCPServer::initialize() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) return false;
    
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        WSACleanup();
        return false;
    }
    return true;
}

bool TCPServer::start(MessageCallback cb) {
    callback = cb;
    
    if (serverSocket == INVALID_SOCKET) {
        if (!initialize()) return false;
    }
    
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    
    if (bind(serverSocket, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        return false;
    }
    
    if (listen(serverSocket, 5) == SOCKET_ERROR) {
        return false;
    }
    
    running = true;
    logMessage("INFO", "TCP server on port " + std::to_string(port));
    
    while (running) {
        SOCKET client = accept(serverSocket, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;
        
        // Receive message length
        int msgLen;
        recv(client, reinterpret_cast<char*>(&msgLen), sizeof(msgLen), 0);
        
        if (msgLen > 0 && msgLen < MAX_MESSAGE_SIZE) {
            char* buffer = new char[msgLen + 1];
            int received = 0;
            while (received < msgLen) {
                int r = recv(client, buffer + received, msgLen - received, 0);
                if (r <= 0) break;
                received += r;
            }
            buffer[msgLen] = '\0';
            std::string message(buffer);
            delete[] buffer;
            
            logMessage("INFO", "Received " + std::to_string(msgLen) + " bytes");
            
            if (callback) {
                callback(message);
            }
        }
        closesocket(client);
    }
    return true;
}

void TCPServer::stop() {
    running = false;
    if (serverSocket != INVALID_SOCKET) {
        closesocket(serverSocket);
    }
    WSACleanup();
}