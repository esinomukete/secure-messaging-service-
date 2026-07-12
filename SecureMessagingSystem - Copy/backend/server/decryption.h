#ifndef DECRYPTION_H
#define DECRYPTION_H

#include <string>
#include <map>
#include <mutex>

struct ReceivedMessage {
    int id;
    std::string plaintext;
    std::string ciphertext;
    std::string key;
    std::string iv;
    std::string timestamp;
};

std::string decryptAES(const std::string& ciphertext_b64, const std::string& keyHex, const std::string& ivHex);
void displayDecryptionDetails(const ReceivedMessage& msg);
void storeMessage(const ReceivedMessage& msg);
std::string getPendingMessages(int lastId);
std::string escapeJson(const std::string& str);
void displayDecryptionStatistics();

#endif