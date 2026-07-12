#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <string>

// Network Configuration
const int SENDER_HTTP_PORT = 8081;
const int RECEIVER_HTTP_PORT = 8082;
const int TCP_PORT = 9090; // Sender to Receiver
const int REVERSE_TCP_PORT = 9091; // Receiver to Sender
const std::string TCP_HOST = "127.0.0.1";

// Buffer Sizes
const int BUFFER_SIZE = 4096;
const int MAX_MESSAGE_SIZE = 100000;
const int KEY_SIZE = 32;
const int IV_SIZE = 16;
const int BLOCK_SIZE = 16;

// HTTP Response Codes
const int HTTP_OK = 200;
const int HTTP_BAD_REQUEST = 400;
const int HTTP_NOT_FOUND = 404;

// Security Monitor Configuration
const bool ENABLE_AUDIT_LOG = true;
const bool ENABLE_COLORED_OUTPUT = true;
const std::string AUDIT_LOG_FILE = "security_audit.log";
const int MAX_LOG_ENTRIES = 1000;

// Statistics Configuration
const int STATISTICS_UPDATE_INTERVAL = 5; // seconds

// Console Colors (Windows)
const int COLOR_GREEN = 10;
const int COLOR_RED = 12;
const int COLOR_YELLOW = 14;
const int COLOR_CYAN = 11;
const int COLOR_WHITE = 7;
const int COLOR_BRIGHT_GREEN = 10;
const int COLOR_BRIGHT_RED = 12;
const int COLOR_BRIGHT_YELLOW = 14;
const int COLOR_BRIGHT_CYAN = 11;
const int COLOR_BRIGHT_WHITE = 15;

#endif