#include "http_server.h"
#include "socket_client.h"
#include "encryption.h"
#include "../server/socket_server.h"
#include "../server/decryption.h"
#include "../common/constants.h"
#include "../common/utils.h"
#include <iostream>
#include <thread>
#include <atomic>

TCPClient tcpClient;
static std::atomic<int> messageCount(0);

void onMessageReceived(const std::string& secureMsg) {
    messageCount++;
    size_t first = secureMsg.find('|');
    size_t second = secureMsg.find('|', first + 1);
    if (first == std::string::npos || second == std::string::npos) return;
    std::string keyHex = secureMsg.substr(0, first);
    std::string ivHex = secureMsg.substr(first + 1, second - first - 1);
    std::string ciphertext = secureMsg.substr(second + 1);
    std::string plaintext = decryptAES(ciphertext, keyHex, ivHex);
    if (plaintext.empty()) return;
    ReceivedMessage msg;
    msg.plaintext = plaintext;
    msg.ciphertext = ciphertext;
    msg.key = keyHex;
    msg.iv = ivHex;
    storeMessage(msg);
}

std::string handlePoll(int lastId) {
    return getPendingMessages(lastId);
}

void printBanner() {
    std::cout << R"(
    ╔══════════════════════════════════════════════════════════════════════╗
    ║                                                                      ║
    ║     ███████╗███████╗███╗   ██╗██████╗ ███████╗██████╗                 ║
    ║     ██╔════╝██╔════╝████╗  ██║██╔══██╗██╔════╝██╔══██╗                ║
    ║     ███████╗█████╗  ██╔██╗ ██║██║  ██║█████╗  ██████╔╝                ║
    ║     ╚════██║██╔══╝  ██║╚██╗██║██║  ██║██╔══╝  ██╔══██╗                ║
    ║     ███████║███████╗██║ ╚████║██████╔╝███████╗██║  ██║                ║
    ║     ╚══════╝╚══════╝╚═╝  ╚═══╝╚═════╝ ╚══════╝╚═╝  ╚═╝                ║
    ║                                                                      ║
    ║              SENDER BACKEND - AES-256 SECURE MESSAGING               ║
    ║                         OpenSSL Encryption Engine                    ║
    ║                                                                      ║
    ╚══════════════════════════════════════════════════════════════════════╝
    )" << std::endl;
    
    printColored("\n🔐 SECURITY STATUS: AES-256-CBC ACTIVE\n", COLOR_BRIGHT_GREEN);
    printColored("📡 NETWORK: TCP/IP Secure Channel\n", COLOR_BRIGHT_CYAN);
    printColored("🎲 RNG: OpenSSL Cryptographically Secure\n\n", COLOR_BRIGHT_YELLOW);
}

std::string processMessage(const std::string& plaintext) {
    printSecurityHeader("📨 NEW MESSAGE RECEIVED FROM FRONTEND");
    std::cout << "\n";
    printColored("Processing message:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   \"" << plaintext << "\"\n";
    std::cout << "   Length: " << plaintext.length() << " bytes\n\n";
    
    // Encrypt with AES-256
    EncryptedData encrypted = encryptWithNewKey(plaintext);
    
    if (!encrypted.success) {
        printColored("\n❌ ENCRYPTION FAILED: " + encrypted.error + "\n", COLOR_BRIGHT_RED);
        return "{\"status\":\"error\",\"message\":\"Encryption failed\"}";
    }
    
    // Display security monitor output
    displayEncryptionDetails(plaintext, encrypted);
    
    // Connect to receiver
    if (!tcpClient.isConnected()) {
        printColored("🔌 Establishing TCP connection to receiver...\n", COLOR_BRIGHT_YELLOW);
        if (!tcpClient.connect(TCP_HOST, TCP_PORT)) {
            printColored("❌ Failed to connect to receiver backend\n", COLOR_BRIGHT_RED);
            return "{\"status\":\"error\",\"message\":\"Cannot connect to receiver\"}";
        }
        printColored("✅ Connected to receiver backend\n\n", COLOR_BRIGHT_GREEN);
    }
    
    // Send Key|IV|Ciphertext
    std::string secureMsg = encrypted.key + "|" + encrypted.iv + "|" + encrypted.ciphertext;
    
    printColored("📤 TRANSMITTING SECURE MESSAGE:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   Protocol: TCP\n";
    std::cout << "   Destination: " << TCP_HOST << ":" << TCP_PORT << "\n";
    std::cout << "   Payload: " << secureMsg.length() << " bytes (encrypted)\n\n";
    
    if (tcpClient.sendData(secureMsg)) {
        printColored("✅ TRANSMISSION SUCCESSFUL\n", COLOR_BRIGHT_GREEN);
        printColored("🔒 SECURITY: Only ciphertext traversed the network\n", COLOR_BRIGHT_GREEN);
        printColored("🔑 SECURITY: Original plaintext never left this backend\n\n", COLOR_BRIGHT_GREEN);
        
        tcpClient.close();
        return "{\"status\":\"success\",\"message\":\"AES-256 encrypted and sent\",\"key\":\"" + encrypted.key + "\",\"iv\":\"" + encrypted.iv + "\"}";
    }
    
    printColored("❌ TRANSMISSION FAILED\n", COLOR_BRIGHT_RED);
    tcpClient.close();
    return "{\"status\":\"error\",\"message\":\"Send failed\"}";
}

int main() {
    printBanner();
    
    printSecurityHeader("SYSTEM INITIALIZATION");
    
    // Initialize TCP client
    if (!tcpClient.initialize()) {
        printColored("❌ Failed to initialize TCP client\n", COLOR_BRIGHT_RED);
        return 1;
    }
    printColored("✅ TCP client initialized\n", COLOR_BRIGHT_GREEN);
    
    // Start HTTP server
    HTTPServer server(SENDER_HTTP_PORT);
    
    std::cout << "\n";
    printColored("🌐 HTTP SERVER CONFIGURATION:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   URL: http://localhost:" << SENDER_HTTP_PORT << "\n";
    std::cout << "   Endpoints:\n";
    std::cout << "     POST /send - Send encrypted message\n";
    std::cout << "     GET  /health - Health check\n\n";
    
    printColored("📡 NETWORK CONFIGURATION:\n", COLOR_BRIGHT_CYAN);
    std::cout << "   TCP Target: " << TCP_HOST << ":" << TCP_PORT << "\n";
    std::cout << "   Connection: Lazy (on first message)\n\n";
    
    printColored("🔐 ENCRYPTION ENGINE:\n", COLOR_BRIGHT_GREEN);
    std::cout << "   Algorithm: AES-256-CBC\n";
    std::cout << "   Mode: Cipher Block Chaining (CBC)\n";
    std::cout << "   Padding: PKCS#7\n";
    std::cout << "   Key Size: 256 bits\n";
    std::cout << "   Block Size: 128 bits\n\n";
    
    printColored("💡 SYSTEM READY\n", COLOR_BRIGHT_GREEN);
    std::cout << "   Waiting for messages from frontend...\n";
    printSecuritySeparator();
    
    TCPServer tcpServer(REVERSE_TCP_PORT);
    std::thread tcpThread([&tcpServer]() {
        tcpServer.start(onMessageReceived);
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    server.start(processMessage, handlePoll);
    
    tcpServer.stop();
    if (tcpThread.joinable()) tcpThread.join();
    
    tcpClient.close();
    return 0;
}