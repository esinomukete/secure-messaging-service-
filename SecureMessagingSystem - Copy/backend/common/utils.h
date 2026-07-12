#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

// Forward declarations for internal use
void printColored(const std::string& text, int color);

// Logging functions
std::string getTimestamp();
std::string getTimestampForFilename();
void openAuditLog();
void writeToAuditLog(const std::string& entry);

// Display functions
void printSecurityHeader(const std::string& title);
void printSecuritySeparator();
void printColored(const std::string& text, int color);
void logMessage(const std::string& level, const std::string& message);
void logSecurityEvent(const std::string& event, const std::string& details);

// Encoding/decoding functions
std::string bytesToHex(const unsigned char* bytes, size_t length);
std::string base64Encode(const unsigned char* bytes, size_t len);
std::vector<unsigned char> base64Decode(const std::string& encoded_string);

// Statistics functions
void updateEncryptionStats(int plaintextLen, int ciphertextLen, int timeMs, bool success);
void updateDecryptionStats(int ciphertextLen, int plaintextLen, int timeMs, bool success);
void displayStatistics();
void printKeyVisualization(const std::string& key, const std::string& title);

// Decryption header functions
void displayDecryptionStatistics();

#endif
