#ifndef HTTP_SERVER_RECEIVER_H
#define HTTP_SERVER_RECEIVER_H

#include <string>
#include <functional>
#include <winsock2.h>

using PollHandler = std::function<std::string(int)>;
using MessageHandler = std::function<std::string(const std::string&)>;

class HTTPServerReceiver {
private:
    SOCKET serverSocket;
    int port;
    bool running;
    PollHandler callback;
    MessageHandler msgCallback;
    
    int parseLastId(const std::string& request);
    std::string parsePostRequest(const std::string& request);
    std::string createResponse(int status_code, const std::string& content_type, const std::string& body);
    void serveStaticFile(SOCKET clientSocket, const std::string& request);
    
public:
    HTTPServerReceiver(int port);
    ~HTTPServerReceiver();
    bool start(PollHandler handler, MessageHandler mHandler = nullptr);
    void stop();
    void handleClient(SOCKET clientSocket);
};

#endif