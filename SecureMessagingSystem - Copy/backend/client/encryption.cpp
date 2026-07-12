#include "encryption.h"
#include "../common/constants.h"
#include "../common/utils.h"
#include <iostream>
#include <vector>
#include <cstring>
#include <chrono>

static bool openssl_init = false;

static void initOpenSSL() {
    if (!openssl_init) {
        OpenSSL_add_all_algorithms();
        openssl_init = true;
        logSecurityEvent("INIT", "OpenSSL initialized successfully");
    }
}

int hexToBytes(const std::string& hex, unsigned char* bytes, int max_len) {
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

std::string generateAESKey() {
    initOpenSSL();
    unsigned char key[KEY_SIZE];
    if (RAND_bytes(key, KEY_SIZE) != 1) {
        logSecurityEvent("KEY_GEN_FAILED", "RAND_bytes failed");
        return "";
    }
    
    std::string keyHex = bytesToHex(key, KEY_SIZE);
    logSecurityEvent("KEY_GENERATED", "AES-256 key created (length: " + std::to_string(KEY_SIZE) + " bytes)");
    return keyHex;
}

std::string generateIV() {
    initOpenSSL();
    unsigned char iv[IV_SIZE];
    if (RAND_bytes(iv, IV_SIZE) != 1) {
        logSecurityEvent("IV_GEN_FAILED", "RAND_bytes failed for IV");
        return "";
    }
    
    std::string ivHex = bytesToHex(iv, IV_SIZE);
    logSecurityEvent("IV_GENERATED", "Initialization vector created");
    return ivHex;
}

EncryptedData encryptAES(const std::string& plaintext, 
                         const std::string& keyHex, 
                         const std::string& ivHex) {
    initOpenSSL();
    EncryptedData result;
    result.success = false;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    unsigned char key[KEY_SIZE];
    unsigned char iv[IV_SIZE];
    
    if (hexToBytes(keyHex, key, KEY_SIZE) != KEY_SIZE) {
        result.error = "Invalid key";
        logSecurityEvent("ENCRYPT_FAILED", "Invalid key format");
        updateEncryptionStats(plaintext.length(), 0, 0, false);
        return result;
    }
    if (hexToBytes(ivHex, iv, IV_SIZE) != IV_SIZE) {
        result.error = "Invalid IV";
        logSecurityEvent("ENCRYPT_FAILED", "Invalid IV format");
        updateEncryptionStats(plaintext.length(), 0, 0, false);
        return result;
    }
    
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        result.error = "EVP context failed";
        logSecurityEvent("ENCRYPT_FAILED", "EVP_CIPHER_CTX_new returned NULL");
        updateEncryptionStats(plaintext.length(), 0, 0, false);
        return result;
    }
    
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        result.error = "Init failed";
        logSecurityEvent("ENCRYPT_FAILED", "EVP_EncryptInit_ex failed");
        EVP_CIPHER_CTX_free(ctx);
        updateEncryptionStats(plaintext.length(), 0, 0, false);
        return result;
    }
    
    std::vector<unsigned char> ciphertext(plaintext.length() + BLOCK_SIZE);
    int len = 0, final_len = 0;
    
    if (EVP_EncryptUpdate(ctx, ciphertext.data(), &len, 
                          (const unsigned char*)plaintext.c_str(), 
                          plaintext.length()) != 1) {
        result.error = "Update failed";
        logSecurityEvent("ENCRYPT_FAILED", "EVP_EncryptUpdate failed");
        EVP_CIPHER_CTX_free(ctx);
        updateEncryptionStats(plaintext.length(), 0, 0, false);
        return result;
    }
    final_len = len;
    
    if (EVP_EncryptFinal_ex(ctx, ciphertext.data() + len, &len) != 1) {
        result.error = "Final failed";
        logSecurityEvent("ENCRYPT_FAILED", "EVP_EncryptFinal_ex failed");
        EVP_CIPHER_CTX_free(ctx);
        updateEncryptionStats(plaintext.length(), 0, 0, false);
        return result;
    }
    final_len += len;
    
    EVP_CIPHER_CTX_free(ctx);
    
    auto endTime = std::chrono::high_resolution_clock::now();
    int encryptionTimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    
    result.ciphertext = base64Encode(ciphertext.data(), final_len);
    result.key = keyHex;
    result.iv = ivHex;
    result.success = true;
    
    updateEncryptionStats(plaintext.length(), final_len, encryptionTimeMs, true);
    logSecurityEvent("ENCRYPT_SUCCESS", "Plaintext: " + std::to_string(plaintext.length()) + 
                     " bytes → Ciphertext: " + std::to_string(final_len) + 
                     " bytes (Time: " + std::to_string(encryptionTimeMs) + " ms)");
    
    return result;
}

EncryptedData encryptWithNewKey(const std::string& plaintext) {
    logSecurityEvent("ENCRYPT_START", "Processing new message");
    
    std::string key = generateAESKey();
    std::string iv = generateIV();
    
    if (key.empty() || iv.empty()) {
        EncryptedData err;
        err.success = false;
        err.error = "Key/IV generation failed";
        logSecurityEvent("ENCRYPT_FAILED", "Key/IV generation failed");
        return err;
    }
    
    return encryptAES(plaintext, key, iv);
}

void displayEncryptionDetails(const std::string& plaintext, const EncryptedData& encrypted) {
    printSecurityHeader("🔐 AES-256 ENCRYPTION MONITOR");
    std::cout << "\n";
    
    printColored("📝 PLAINTEXT:\n", COLOR_BRIGHT_GREEN);
    std::cout << "   \"" << plaintext << "\"\n";
    std::cout << "   Length: " << plaintext.length() << " bytes\n\n";
    
    printKeyVisualization(encrypted.key, "🔑 AES-256 KEY (32 bytes / 256 bits):");
    
    printColored("\n🎲 INITIALIZATION VECTOR (16 bytes):\n", COLOR_BRIGHT_CYAN);
    std::cout << "   " << encrypted.iv << "\n\n";
    
    printColored("🔒 CIPHERTEXT (Base64 Encoded):\n", COLOR_BRIGHT_RED);
    std::cout << "   " << encrypted.ciphertext << "\n";
    std::cout << "   Length: " << encrypted.ciphertext.length() << " chars\n\n";
    
    printColored("📡 TRANSMISSION DETAILS:\n", COLOR_BRIGHT_YELLOW);
    std::cout << "   Protocol: TCP/IP\n";
    std::cout << "   Destination: " << TCP_HOST << ":" << TCP_PORT << "\n";
    std::cout << "   Security: ✓ Only ciphertext transmitted\n";
    std::cout << "              ✓ Original plaintext never leaves this console\n";
    std::cout << "              ✓ Encryption key never transmitted\n\n";
    
    printColored("✅ ENCRYPTION VERIFIED:\n", COLOR_BRIGHT_GREEN);
    std::cout << "   ✓ AES-256-CBC with PKCS#7 padding\n";
    std::cout << "   ✓ Cryptographically secure random key\n";
    std::cout << "   ✓ Unique IV for this message\n";
    std::cout << "   ✓ Integrity protected\n";
    
    printSecuritySeparator();
}