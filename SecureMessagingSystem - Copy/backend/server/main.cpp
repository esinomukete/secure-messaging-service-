#include "socket_server.h"
#include "http_server.h"
#include "decryption.h"
#include "../client/socket_client.h"
#include "../client/encryption.h"
#include "../common/constants.h"
#include "../common/utils.h"
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>

static std::atomic<int> messageCount(0);
static std::chrono::steady_clock::time_point startTime;
TCPClient tcpClient;

std::string processMessage(const std::string& plaintext) {
    EncryptedData encrypted = encryptWithNewKey(plaintext);
    if (!encrypted.success) {
        return "{\"status\":\"error\",\"message\":\"Encryption failed\"}";
    }
    
    if (!tcpClient.isConnected()) {
        if (!tcpClient.connect(TCP_HOST, REVERSE_TCP_PORT)) {
            return "{\"status\":\"error\",\"message\":\"Cannot connect to sender\"}";
        }
    }
    
    std::string secureMsg = encrypted.key + "|" + encrypted.iv + "|" + encrypted.ciphertext;
    if (tcpClient.sendData(secureMsg)) {
        tcpClient.close();
        return "{\"status\":\"success\",\"message\":\"AES-256 encrypted and sent\",\"key\":\"" + encrypted.key + "\",\"iv\":\"" + encrypted.iv + "\"}";
    }
    
    tcpClient.close();
    return "{\"status\":\"error\",\"message\":\"Send failed\"}";
}

void printBanner() {
    std::cout << R"(
    ╔══════════════════════════════════════════════════════════════════════╗
    ║                                                                      ║
    ║     ██████╗ ███████╗ ██████╗███████╗██╗██╗   ██╗███████╗██████╗      ║
    ║     ██╔══██╗██╔════╝██╔════╝██╔════╝██║██║   ██║██╔════╝██╔══██╗     ║
    ║     ██████╔╝█████╗  ██║     █████╗  ██║██║   ██║█████╗  ██████╔╝     ║
    ║     ██╔══██╗██╔══╝  ██║     ██╔══╝  ██║╚██╗ ██╔╝██╔══╝  ██╔══██╗     ║
    ║     ██║  ██║███████╗╚██████╗███████╗██║ ╚████╔╝ ███████╗██║  ██║     ║
    ║     ╚═╝  ╚═╝╚══════╝ ╚═════╝╚══════╝╚═╝  ╚═══╝  ╚══════╝╚═╝  ╚═╝     ║
    ║                                                                      ║
    ║             RECEIVER BACKEND - AES-256 SECURE MESSAGING              ║
    ║                         OpenSSL Decryption Engine                    ║
    ║                                                                      ║
    ╚══════════════════════════════════════════════════════════════════════╝
    )" << std::endl;
    
    printColored("\n🔐 SECURITY STATUS: AES-256-CBC DECRYPTION ACTIVE\n", COLOR_BRIGHT_GREEN);
    printColored("📡 NETWORK: TCP/IP Secure Channel Listening\n", COLOR_BRIGHT_CYAN);
    printColored("🎲 RNG: OpenSSL Cryptographically Secure\n\n", COLOR_BRIGHT_YELLOW);
}

void onMessageReceived(const std::string& secureMsg) {
    messageCount++;
    
    printSecurityHeader("📨 SECURE MESSAGE RECEIVED #" + std::to_string(messageCount.load()));
    
    // Parse Key|IV|Ciphertext
    size_t first = secureMsg.find('|');
    size_t second = secureMsg.find('|', first + 1);
    
    if (first == std::string::npos || second == std::string::npos) {
        logSecurityEvent("FORMAT_ERROR", "Invalid secure message format");
        printColored("❌ Invalid message format received\n", COLOR_BRIGHT_RED);
        return;
    }
    
    std::string keyHex = secureMsg.substr(0, first);
    std::string ivHex = secureMsg.substr(first + 1, second - first - 1);
    std::string ciphertext = secureMsg.substr(second + 1);
    
    printColored("\n📋 MESSAGE PARSING:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   Key (hex): " << keyHex.substr(0, 32) << "..." << keyHex.substr(keyHex.length() - 8) << "\n";
    std::cout << "   IV (hex): " << ivHex << "\n";
    std::cout << "   Ciphertext (Base64): " << ciphertext.substr(0, 50) << "...\n";
    std::cout << "   Total Size: " << secureMsg.length() << " bytes\n\n";
    
    // Decrypt
    printColored("🔓 DECRYPTING WITH AES-256...\n", COLOR_BRIGHT_YELLOW);
    std::string plaintext = decryptAES(ciphertext, keyHex, ivHex);
    
    if (plaintext.empty()) {
        logSecurityEvent("DECRYPT_FAILED", "Unable to decrypt message");
        printColored("❌ DECRYPTION FAILED - Incorrect key or corrupted data\n", COLOR_BRIGHT_RED);
        return;
    }
    
    // Store and display
    ReceivedMessage msg;
    msg.plaintext = plaintext;
    msg.ciphertext = ciphertext;
    msg.key = keyHex;
    msg.iv = ivHex;
    
    displayDecryptionDetails(msg);
    storeMessage(msg);
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - startTime).count();
    
    printColored("\n📊 SESSION STATISTICS:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   Messages received: " << messageCount.load() << "\n";
    std::cout << "   Session duration: " << elapsed << " seconds\n";
    std::cout << "   Rate: " << (messageCount.load() * 60 / (elapsed + 1)) << " msg/min\n\n";
    
    printColored("✅ DECRYPTION SUCCESSFUL - Message ready for frontend\n", COLOR_BRIGHT_GREEN);
}

std::string handlePoll(int lastId) {
    return getPendingMessages(lastId);
}

int main() {
    printBanner();
    
    startTime = std::chrono::steady_clock::now();
    
    printSecurityHeader("SYSTEM INITIALIZATION");
    
    // Start TCP server in background thread
    TCPServer tcpServer(TCP_PORT);
    
    printColored("✅ TCP server initialized\n", COLOR_BRIGHT_GREEN);
    
    std::thread tcpThread([&tcpServer]() {
        tcpServer.start(onMessageReceived);
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Start HTTP server
    HTTPServerReceiver httpServer(RECEIVER_HTTP_PORT);
    
    std::cout << "\n";
    printColored("🌐 HTTP SERVER CONFIGURATION:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   URL: http://localhost:" << RECEIVER_HTTP_PORT << "\n";
    std::cout << "   Endpoints:\n";
    std::cout << "     GET /messages - Poll for new messages\n";
    std::cout << "     GET /health - Health check\n\n";
    
    printColored("📡 NETWORK CONFIGURATION:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   TCP Listening: 0.0.0.0:" << TCP_PORT << "\n";
    std::cout << "   Protocol: TCP/IPv4\n";
    std::cout << "   Max Connections: Unlimited\n\n";
    
    printColored("🔐 DECRYPTION ENGINE:\n", COLOR_BRIGHT_GREEN);
    std::cout << "   Algorithm: AES-256-CBC\n";
    std::cout << "   Mode: Cipher Block Chaining (CBC)\n";
    std::cout << "   Padding: PKCS#7\n";
    std::cout << "   Key Size: 256 bits\n\n";
    
    printColored("💡 SYSTEM READY\n", COLOR_BRIGHT_GREEN);
    std::cout << "   Waiting for incoming secure messages...\n";
    printSecuritySeparator();
    
    tcpClient.initialize();
    httpServer.start(handlePoll, processMessage);
    
    tcpServer.stop();
    if (tcpThread.joinable()) tcpThread.join();
    
    // Display final statistics on shutdown
    displayDecryptionStatistics();
    
    return 0;
}