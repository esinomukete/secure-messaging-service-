#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <string>
#include <functional>
#include <winsock2.h>

using MessageHandler = std::function<std::string(const std::string&)>;
using PollHandler = std::function<std::string(int)>;

class HTTPServer {
private:
    SOCKET serverSocket;
    int port;
    bool running;
    MessageHandler callback;
    PollHandler pollCallback;
    
    std::string parsePostRequest(const std::string& request);
    int parseLastId(const std::string& request);
    std::string createResponse(int status_code, const std::string& content_type, const std::string& body);
    void serveStaticFile(SOCKET clientSocket, const std::string& request);
    
public:
    HTTPServer(int port);
    ~HTTPServer();
    bool start(MessageHandler handler, PollHandler pHandler = nullptr);
    void stop();
    void handleClient(SOCKET clientSocket);
};

#endif