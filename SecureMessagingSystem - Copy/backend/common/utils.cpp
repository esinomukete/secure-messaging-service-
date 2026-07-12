#include "constants.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <string>
#include <vector>
#include <fstream>
#include <mutex>
#include <windows.h>

// Global mutex for thread-safe logging
static std::mutex logMutex;
static std::ofstream auditFile;
static bool auditFileOpened = false;

// Statistics counters
static struct {
    int totalMessagesEncrypted = 0;
    int totalMessagesDecrypted = 0;
    int totalBytesEncrypted = 0;
    int totalBytesDecrypted = 0;
    int totalEncryptionTime = 0;
    int totalDecryptionTime = 0;
    int failedEncryptions = 0;
    int failedDecryptions = 0;
} cryptoStats;

// Forward declarations
void printColored(const std::string& text, int color);

std::string getTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    struct tm time_info;
    localtime_s(&time_info, &time_t_now);
    
    std::stringstream ss;
    ss << std::put_time(&time_info, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string getTimestampForFilename() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    struct tm time_info;
    localtime_s(&time_info, &time_t_now);
    
    std::stringstream ss;
    ss << std::put_time(&time_info, "%Y%m%d_%H%M%S");
    return ss.str();
}

void openAuditLog() {
    if (!auditFileOpened && ENABLE_AUDIT_LOG) {
        std::string filename = "security_audit_" + getTimestampForFilename() + ".log";
        auditFile.open(filename, std::ios::app);
        if (auditFile.is_open()) {
            auditFile << "=== SECURITY AUDIT LOG ===\n";
            auditFile << "Started: " << getTimestamp() << "\n";
            auditFile << "========================\n\n";
            auditFileOpened = true;
            std::cout << "[AUDIT] Logging to: " << filename << std::endl;
        }
    }
}

void writeToAuditLog(const std::string& entry) {
    if (!ENABLE_AUDIT_LOG) return;
    
    std::lock_guard<std::mutex> lock(logMutex);
    openAuditLog();
    if (auditFileOpened) {
        auditFile << getTimestamp() << " | " << entry << std::endl;
        auditFile.flush();
    }
}

void printSecurityHeader(const std::string& title) {
    std::string separator(70, '=');
    std::cout << "\n" << separator << std::endl;
    
    if (ENABLE_COLORED_OUTPUT) {
        printColored(title + "\n", COLOR_BRIGHT_CYAN);
    } else {
        std::cout << title << std::endl;
    }
    
    std::cout << separator << std::endl;
    writeToAuditLog("=== " + title + " ===");
}

void printSecuritySeparator() {
    std::string separator(70, '-');
    std::cout << separator << std::endl;
    writeToAuditLog(separator);
}

void printColored(const std::string& text, int color) {
    if (!ENABLE_COLORED_OUTPUT) {
        std::cout << text;
        return;
    }
    
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO consoleInfo;
    GetConsoleScreenBufferInfo(hConsole, &consoleInfo);
    WORD savedAttributes = consoleInfo.wAttributes;
    
    SetConsoleTextAttribute(hConsole, color);
    std::cout << text;
    SetConsoleTextAttribute(hConsole, savedAttributes);
}

void logMessage(const std::string& level, const std::string& message) {
    std::string logEntry = "[" + level + "] " + message;
    std::cout << getTimestamp() << " " << logEntry << std::endl;
    writeToAuditLog(logEntry);
}

void logSecurityEvent(const std::string& event, const std::string& details) {
    std::string logEntry = "[SECURITY] " + event + " | " + details;
    std::cout << getTimestamp() << " ";
    
    if (ENABLE_COLORED_OUTPUT) {
        if (event.find("FAILED") != std::string::npos) {
            printColored(logEntry + "\n", COLOR_BRIGHT_RED);
        } else if (event.find("ENCRYPT") != std::string::npos) {
            printColored(logEntry + "\n", COLOR_BRIGHT_GREEN);
        } else if (event.find("DECRYPT") != std::string::npos) {
            printColored(logEntry + "\n", COLOR_BRIGHT_CYAN);
        } else {
            printColored(logEntry + "\n", COLOR_BRIGHT_YELLOW);
        }
    } else {
        std::cout << logEntry << std::endl;
    }
    
    writeToAuditLog(logEntry);
}

std::string bytesToHex(const unsigned char* bytes, size_t length) {
    std::stringstream ss;
    ss << std::hex << std::uppercase << std::setfill('0');
    for (size_t i = 0; i < length; i++) {
        ss << std::setw(2) << static_cast<int>(bytes[i]);
    }
    return ss.str();
}

// Base64 encoding table
const std::string BASE64_CHARS = 
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64Encode(const unsigned char* bytes, size_t len) {
    std::string ret;
    int i = 0, j = 0;
    unsigned char char_array_3[3];
    unsigned char char_array_4[4];

    while (len--) {
        char_array_3[i++] = *(bytes++);
        if (i == 3) {
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;
            for (i = 0; i < 4; i++) ret += BASE64_CHARS[char_array_4[i]];
            i = 0;
        }
    }
    if (i) {
        for (j = i; j < 3; j++) char_array_3[j] = '\0';
        char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
        char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
        char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
        for (j = 0; j < i + 1; j++) ret += BASE64_CHARS[char_array_4[j]];
        while (i++ < 3) ret += '=';
    }
    return ret;
}

std::vector<unsigned char> base64Decode(const std::string& encoded_string) {
    int in_len = encoded_string.size();
    int i = 0, j = 0, in_ = 0;
    unsigned char char_array_4[4], char_array_3[3];
    std::vector<unsigned char> ret;

    while (in_len-- && encoded_string[in_] != '=') {
        char_array_4[i++] = encoded_string[in_];
        in_++;
        if (i == 4) {
            for (i = 0; i < 4; i++)
                char_array_4[i] = BASE64_CHARS.find(char_array_4[i]);
            char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
            char_array_3[1] = ((char_array_4[1] & 0x0f) << 4) + ((char_array_4[2] & 0x3c) >> 2);
            char_array_3[2] = ((char_array_4[2] & 0x03) << 6) + char_array_4[3];
            for (i = 0; i < 3; i++) ret.push_back(char_array_3[i]);
            i = 0;
        }
    }
    if (i) {
        for (j = i; j < 4; j++) char_array_4[j] = 0;
        for (j = 0; j < 4; j++) char_array_4[j] = BASE64_CHARS.find(char_array_4[j]);
        char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
        char_array_3[1] = ((char_array_4[1] & 0x0f) << 4) + ((char_array_4[2] & 0x3c) >> 2);
        for (j = 0; j < i - 1; j++) ret.push_back(char_array_3[j]);
    }
    return ret;
}

// Enhanced Statistics Functions
void updateEncryptionStats(int plaintextLen, int ciphertextLen, int timeMs, bool success) {
    if (success) {
        cryptoStats.totalMessagesEncrypted++;
        cryptoStats.totalBytesEncrypted += plaintextLen;
        cryptoStats.totalEncryptionTime += timeMs;
    } else {
        cryptoStats.failedEncryptions++;
    }
}

void updateDecryptionStats(int ciphertextLen, int plaintextLen, int timeMs, bool success) {
    if (success) {
        cryptoStats.totalMessagesDecrypted++;
        cryptoStats.totalBytesDecrypted += plaintextLen;
        cryptoStats.totalDecryptionTime += timeMs;
    } else {
        cryptoStats.failedDecryptions++;
    }
}

void displayStatistics() {
    printSecurityHeader("📊 ENCRYPTION STATISTICS");
    std::cout << "\n";
    
    printColored("Sender Statistics:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   Messages Encrypted: " << cryptoStats.totalMessagesEncrypted << "\n";
    std::cout << "   Bytes Encrypted: " << cryptoStats.totalBytesEncrypted << "\n";
    std::cout << "   Failed Encryptions: " << cryptoStats.failedEncryptions << "\n";
    if (cryptoStats.totalMessagesEncrypted > 0) {
        std::cout << "   Avg Encryption Time: " 
                  << (cryptoStats.totalEncryptionTime / cryptoStats.totalMessagesEncrypted) 
                  << " ms\n";
    }
    
    std::cout << "\n";
    printColored("Receiver Statistics:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   Messages Decrypted: " << cryptoStats.totalMessagesDecrypted << "\n";
    std::cout << "   Bytes Decrypted: " << cryptoStats.totalBytesDecrypted << "\n";
    std::cout << "   Failed Decryptions: " << cryptoStats.failedDecryptions << "\n";
    if (cryptoStats.totalMessagesDecrypted > 0) {
        std::cout << "   Avg Decryption Time: " 
                  << (cryptoStats.totalDecryptionTime / cryptoStats.totalMessagesDecrypted) 
                  << " ms\n";
    }
    
    std::cout << "\n";
    printColored("Security Summary:\n", COLOR_BRIGHT_GREEN);
    std::cout << "   ✓ AES-256-CBC active\n";
    std::cout << "   ✓ Random key per message\n";
    std::cout << "   ✓ Random IV per message\n";
    std::cout << "   ✓ Only ciphertext transmitted\n";
    
    printSecuritySeparator();
    
    writeToAuditLog("STATISTICS: Encrypted=" + std::to_string(cryptoStats.totalMessagesEncrypted) +
                    " Decrypted=" + std::to_string(cryptoStats.totalMessagesDecrypted) +
                    " FailedEnc=" + std::to_string(cryptoStats.failedEncryptions) +
                    " FailedDec=" + std::to_string(cryptoStats.failedDecryptions));
}

void printKeyVisualization(const std::string& key, const std::string& title) {
    std::cout << "\n";
    printColored(title + "\n", COLOR_BRIGHT_YELLOW);
    
    // Print key in groups of 8 characters for readability
    for (size_t i = 0; i < key.length(); i += 8) {
        std::cout << "   " << key.substr(i, 8);
        if ((i / 8) % 2 == 1 && i + 8 < key.length()) std::cout << "  ";
    }
    std::cout << "\n";
    
    // Print a simple entropy visualization (for demo purposes)
    std::cout << "   ";
    for (size_t i = 0; i < std::min(key.length(), size_t(64)); i++) {
        char c = key[i];
        if (c >= '0' && c <= '9') {
            printColored("░", COLOR_WHITE);
        } else if (c >= 'A' && c <= 'F') {
            printColored("█", COLOR_BRIGHT_GREEN);
        } else {
            printColored("▒", COLOR_YELLOW);
        }
    }
    std::cout << "\n";
}