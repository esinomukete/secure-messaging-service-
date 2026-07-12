#ifndef ENCRYPTION_H
#define ENCRYPTION_H

#include <string>
#include <openssl/evp.h>
#include <openssl/rand.h>

struct EncryptedData {
    std::string ciphertext;
    std::string key;
    std::string iv;
    bool success;
    std::string error;
};

std::string generateAESKey();
std::string generateIV();
EncryptedData encryptAES(const std::string& plaintext, const std::string& keyHex, const std::string& ivHex);
EncryptedData encryptWithNewKey(const std::string& plaintext);
void displayEncryptionDetails(const std::string& plaintext, const EncryptedData& encrypted);

#endif