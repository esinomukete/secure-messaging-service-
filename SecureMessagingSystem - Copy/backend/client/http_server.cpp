#include "http_server.h"
#include "../common/constants.h"
#include "../common/utils.h"
#include <sstream>
#include <cstring>
#include <fstream>
#include <algorithm>
#include <vector>
#include <cstdlib>
#include <direct.h>

HTTPServer::HTTPServer(int port) : port(port), running(false) {
    serverSocket = INVALID_SOCKET;
}

HTTPServer::~HTTPServer() { stop(); }

bool HTTPServer::start(MessageHandler handler, PollHandler pHandler) {
    callback = handler;
    pollCallback = pHandler;
    
    // Log current working directory
    char cwd[256];
    if (_getcwd(cwd, sizeof(cwd)) != NULL) {
        logMessage("INFO", "Working directory: " + std::string(cwd));
    }
    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) return false;
    
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        WSACleanup();
        return false;
    }
    
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    
    if (bind(serverSocket, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(serverSocket);
        WSACleanup();
        return false;
    }
    
    if (listen(serverSocket, 5) == SOCKET_ERROR) {
        closesocket(serverSocket);
        WSACleanup();
        return false;
    }
    
    running = true;
    logMessage("INFO", "HTTP server on port " + std::to_string(port));
    
    while (running) {
        SOCKET client = accept(serverSocket, nullptr, nullptr);
        if (client != INVALID_SOCKET) {
            handleClient(client);
            closesocket(client);
        }
    }
    return true;
}

void HTTPServer::handleClient(SOCKET clientSocket) {
    char buffer[BUFFER_SIZE] = {0};
    int bytesRecv = recv(clientSocket, buffer, BUFFER_SIZE - 1, 0);
    if (bytesRecv <= 0) return;
    
    buffer[bytesRecv] = '\0';
    std::string request(buffer);
    
    if (request.find("OPTIONS") != std::string::npos) {
        std::string response = "HTTP/1.1 204 No Content\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type\r\nConnection: close\r\n\r\n";
        send(clientSocket, response.c_str(), response.length(), 0);
    }
    else if (request.find("POST /send") != std::string::npos) {
        std::string body = parsePostRequest(request);
        if (body.empty()) {
            std::string errorResponse = createResponse(400, "Content-Type: application/json\r\n", "{\"status\":\"error\",\"message\":\"Invalid request\"}");
            send(clientSocket, errorResponse.c_str(), errorResponse.length(), 0);
        } else {
            std::string response = callback(body);
            std::string http = createResponse(HTTP_OK, "Content-Type: application/json\r\n", response);
            send(clientSocket, http.c_str(), http.length(), 0);
        }
    }
    else if (request.find("GET /messages") != std::string::npos && pollCallback) {
        int lastId = parseLastId(request);
        std::string response = pollCallback(lastId);
        std::string http = createResponse(HTTP_OK, "Content-Type: application/json\r\n", response);
        send(clientSocket, http.c_str(), http.length(), 0);
    }
    else if (request.find("GET /health") != std::string::npos) {
        std::string response = "{\"status\":\"ok\"}";
        std::string http = createResponse(HTTP_OK, "Content-Type: application/json\r\n", response);
        send(clientSocket, http.c_str(), http.length(), 0);
    }
    else {
        // Serve static files
        serveStaticFile(clientSocket, request);
    }
}

int HTTPServer::parseLastId(const std::string& request) {
    size_t pos = request.find("lastId=");
    if (pos == std::string::npos) return 0;
    pos += 7;
    size_t end = request.find(" ", pos);
    if (end == std::string::npos) end = request.find(" HTTP", pos);
    return std::stoi(request.substr(pos, end - pos));
}

std::string HTTPServer::parsePostRequest(const std::string& request) {
    // Find the body separator
    size_t headerEnd = request.find("\r\n\r\n");
    if (headerEnd == std::string::npos) {
        logMessage("ERROR", "Could not find body separator");
        return "";
    }
    
    std::string body = request.substr(headerEnd + 4);
    
    // Extract message from JSON
    // Expected format: {"message":"text here"}
    size_t msgStart = body.find("\"message\"");
    if (msgStart == std::string::npos) {
        logMessage("ERROR", "Could not find message field");
        return "";
    }
    
    msgStart = body.find(":", msgStart);
    if (msgStart == std::string::npos) return "";
    
    msgStart = body.find("\"", msgStart);
    if (msgStart == std::string::npos) return "";
    msgStart++;
    
    size_t msgEnd = body.find("\"", msgStart);
    if (msgEnd == std::string::npos) return "";
    
    std::string message = body.substr(msgStart, msgEnd - msgStart);
    logMessage("DEBUG", "Extracted message: " + message);
    return message;
}

std::string HTTPServer::createResponse(int status_code, const std::string& content_type, const std::string& body) {
    std::stringstream response;
    response << "HTTP/1.1 " << status_code << " OK\r\n";
    response << content_type;
    response << "Content-Length: " << body.length() << "\r\n";
    response << "Access-Control-Allow-Origin: *\r\n";
    response << "Connection: close\r\n\r\n";
    response << body;
    return response.str();
}

void HTTPServer::serveStaticFile(SOCKET clientSocket, const std::string& request) {
    // Parse the requested file path
    size_t start = request.find("GET ");
    if (start == std::string::npos) return;
    
    start += 4; // Skip "GET "
    size_t end = request.find(" HTTP", start);
    if (end == std::string::npos) return;
    
    std::string filePath = request.substr(start, end - start);
    
    // Remove leading slash and default to index.html
    if (filePath == "/" || filePath.empty()) {
        filePath = "index.html";
    } else if (filePath[0] == '/') {
        filePath = filePath.substr(1);
    }
    
    // Security: prevent directory traversal
    if (filePath.find("..") != std::string::npos) {
        std::string errorResponse = createResponse(400, "Content-Type: text/html\r\n", "<h1>400 Bad Request</h1>");
        send(clientSocket, errorResponse.c_str(), errorResponse.length(), 0);
        return;
    }
    
    // Determine content type based on file extension
    std::string contentType = "text/plain";
    if (filePath.find(".html") != std::string::npos) {
        contentType = "text/html; charset=utf-8";
    } else if (filePath.find(".css") != std::string::npos) {
        contentType = "text/css; charset=utf-8";
    } else if (filePath.find(".js") != std::string::npos) {
        contentType = "application/javascript; charset=utf-8";
    } else if (filePath.find(".json") != std::string::npos) {
        contentType = "application/json";
    }
    
    // Try multiple possible paths
    std::vector<std::string> possiblePaths = {
        "frontend/sender/" + filePath,
        ".\\frontend\\sender\\" + filePath,
        "..\\frontend\\sender\\" + filePath,
    };
    
    std::ifstream file;
    std::string fullPath;
    
    for (const auto& path : possiblePaths) {
        file.open(path, std::ios::binary);
        if (file.is_open()) {
            fullPath = path;
            break;
        }
    }
    
    if (!file.is_open()) {
        logMessage("ERROR", "File not found: " + filePath);
        for (const auto& p : possiblePaths) {
            logMessage("ERROR", "  Tried: " + p);
        }
        std::string errorResponse = createResponse(404, "Content-Type: text/html\r\n", 
            "<h1>404 Not Found</h1><p>Requested: " + filePath + "</p>");
        send(clientSocket, errorResponse.c_str(), errorResponse.length(), 0);
        return;
    }
    
    // Read file content
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string fileContent = buffer.str();
    file.close();
    
    logMessage("INFO", "Served: " + fullPath + " (" + std::to_string(fileContent.length()) + " bytes)");
    
    // Send the file
    std::string response = createResponse(200, "Content-Type: " + contentType + "\r\n", fileContent);
    send(clientSocket, response.c_str(), response.length(), 0);
}

void HTTPServer::stop() {
    running = false;
    if (serverSocket != INVALID_SOCKET) {
        closesocket(serverSocket);
    }
    WSACleanup();
}