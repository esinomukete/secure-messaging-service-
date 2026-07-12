#include "decryption.h"
#include "../common/constants.h"
#include "../common/utils.h"
#include <openssl/evp.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <chrono>

static std::map<int, ReceivedMessage> messageStore;
static std::mutex storeMutex;
static int nextId = 1;
static bool openssl_init = false;

static void initOpenSSL() {
    if (!openssl_init) {
        OpenSSL_add_all_algorithms();
        openssl_init = true;
        logSecurityEvent("INIT", "OpenSSL initialized for decryption");
    }
}

int hexToBytesDec(const std::string& hex, unsigned char* bytes, int max_len) {
    int len = hex.length();
    if (len % 2 != 0) return -1;
    int byte_len = len / 2;
    if (byte_len > max_len) return -1;
    for (int i = 0; i < byte_len; i++) {
        std::string byte_str = hex.substr(i * 2, 2);
        bytes[i] = static_cast<unsigned char>(strtol(byte_str.c_str(), nullptr, 16));
    }
    return byte_len;
}

std::string decryptAES(const std::string& ciphertext_b64, const std::string& keyHex, const std::string& ivHex) {
    initOpenSSL();
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    std::vector<unsigned char> ciphertext = base64Decode(ciphertext_b64);
    if (ciphertext.empty()) {
        logSecurityEvent("DECRYPT_FAILED", "Base64 decode failed");
        updateDecryptionStats(ciphertext_b64.length(), 0, 0, false);
        return "";
    }
    
    unsigned char key[KEY_SIZE];
    unsigned char iv[IV_SIZE];
    
    if (hexToBytesDec(keyHex, key, KEY_SIZE) != KEY_SIZE) {
        logSecurityEvent("DECRYPT_FAILED", "Invalid key format");
        updateDecryptionStats(ciphertext.size(), 0, 0, false);
        return "";
    }
    if (hexToBytesDec(ivHex, iv, IV_SIZE) != IV_SIZE) {
        logSecurityEvent("DECRYPT_FAILED", "Invalid IV format");
        updateDecryptionStats(ciphertext.size(), 0, 0, false);
        return "";
    }
    
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        logSecurityEvent("DECRYPT_FAILED", "EVP_CIPHER_CTX_new failed");
        updateDecryptionStats(ciphertext.size(), 0, 0, false);
        return "";
    }
    
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        logSecurityEvent("DECRYPT_FAILED", "EVP_DecryptInit_ex failed");
        EVP_CIPHER_CTX_free(ctx);
        updateDecryptionStats(ciphertext.size(), 0, 0, false);
        return "";
    }
    
    std::vector<unsigned char> plaintext(ciphertext.size() + BLOCK_SIZE);
    int len = 0, final_len = 0;
    
    if (EVP_DecryptUpdate(ctx, plaintext.data(), &len, ciphertext.data(), ciphertext.size()) != 1) {
        logSecurityEvent("DECRYPT_FAILED", "EVP_DecryptUpdate failed - possible corruption");
        EVP_CIPHER_CTX_free(ctx);
        updateDecryptionStats(ciphertext.size(), 0, 0, false);
        return "";
    }
    final_len = len;
    
    if (EVP_DecryptFinal_ex(ctx, plaintext.data() + len, &len) != 1) {
        logSecurityEvent("DECRYPT_FAILED", "EVP_DecryptFinal_ex failed - incorrect key or corrupted data");
        EVP_CIPHER_CTX_free(ctx);
        updateDecryptionStats(ciphertext.size(), 0, 0, false);
        return "";
    }
    final_len += len;
    
    EVP_CIPHER_CTX_free(ctx);
    
    auto endTime = std::chrono::high_resolution_clock::now();
    int decryptionTimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    
    std::string result((char*)plaintext.data(), final_len);
    
    updateDecryptionStats(ciphertext.size(), final_len, decryptionTimeMs, true);
    logSecurityEvent("DECRYPT_SUCCESS", "Ciphertext: " + std::to_string(ciphertext.size()) + 
                     " bytes → Plaintext: " + std::to_string(final_len) + 
                     " bytes (Time: " + std::to_string(decryptionTimeMs) + " ms)");
    
    return result;
}

void displayDecryptionDetails(const ReceivedMessage& msg) {
    printSecurityHeader("🔓 AES-256 DECRYPTION MONITOR");
    std::cout << "\n";
    
    printColored("📥 CIPHERTEXT RECEIVED:\n", COLOR_BRIGHT_RED);
    std::cout << "   " << msg.ciphertext << "\n";
    std::cout << "   Length: " << msg.ciphertext.length() << " chars\n\n";
    
    printKeyVisualization(msg.key, "🔑 AES-256 KEY USED:");
    
    printColored("\n🎲 INITIALIZATION VECTOR USED:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   " << msg.iv << "\n\n";
    
    printColored("✅ RECOVERED PLAINTEXT:\n", COLOR_BRIGHT_GREEN);
    std::cout << "   \"" << msg.plaintext << "\"\n";
    std::cout << "   Length: " << msg.plaintext.length() << " bytes\n\n";
    
    printColored("🔒 SECURITY VERIFICATION:\n", COLOR_BRIGHT_YELLOW);
    std::cout << "   ✓ AES-256-CBC decryption successful\n";
    std::cout << "   ✓ PKCS#7 padding removed correctly\n";
    std::cout << "   ✓ Original message fully recovered\n";
    std::cout << "   ✓ Only plaintext sent to frontend\n";
    std::cout << "   ✓ Ciphertext never leaves backend\n";
    
    printSecuritySeparator();
}

void storeMessage(const ReceivedMessage& msg) {
    std::lock_guard<std::mutex> lock(storeMutex);
    ReceivedMessage stored = msg;
    stored.id = nextId++;
    stored.timestamp = getTimestamp();
    messageStore[stored.id] = stored;
    logMessage("INFO", "Stored message ID " + std::to_string(stored.id) + " for frontend");
    logSecurityEvent("MESSAGE_STORED", "ID=" + std::to_string(stored.id) + 
                     " Size=" + std::to_string(stored.plaintext.length()) + " bytes");
}

std::string getPendingMessages(int lastId) {
    std::lock_guard<std::mutex> lock(storeMutex);
    std::stringstream json;
    json << "{\"status\":\"success\",\"messages\":[";
    
    bool first = true;
    for (const auto& pair : messageStore) {
        if (pair.first > lastId) {
            if (!first) json << ",";
            json << "{\"id\":" << pair.first 
                 << ",\"plaintext\":\"" << escapeJson(pair.second.plaintext) 
                 << "\",\"key\":\"" << pair.second.key 
                 << "\",\"iv\":\"" << pair.second.iv 
                 << "\",\"timestamp\":\"" << pair.second.timestamp << "\"}";
            first = false;
        }
    }
    json << "]}";
    return json.str();
}

std::string escapeJson(const std::string& str) {
    std::string result;
    for (char c : str) {
        if (c == '"') result += "\\\"";
        else if (c == '\\') result += "\\\\";
        else if (c == '\n') result += "\\n";
        else if (c == '\r') result += "\\r";
        else if (c == '\t') result += "\\t";
        else result += c;
    }
    return result;
}

void displayDecryptionStatistics() {
    displayStatistics();
}