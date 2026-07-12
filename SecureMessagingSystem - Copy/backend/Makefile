CXX = g++
CXXFLAGS = -Wall -std=c++11
LDFLAGS = -lws2_32 -lcrypto

CLIENT_OBJS = client/main.o client/http_server.o client/socket_client.o client/encryption.o server/socket_server.o server/decryption.o common/utils.o
SERVER_OBJS = server/main.o server/http_server.o server/socket_server.o server/decryption.o client/socket_client.o client/encryption.o common/utils.o

all: sender_backend.exe receiver_backend.exe

sender_backend.exe: $(CLIENT_OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS)

receiver_backend.exe: $(SERVER_OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS)

client/%.o: client/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

server/%.o: server/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

common/%.o: common/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	del /Q client\*.o server\*.o common\*.o *.exe 2>nul || true

run-sender: sender_backend.exe
	sender_backend.exe

run-receiver: receiver_backend.exe
	receiver_backend.exe

.PHONY: all clean run-sender run-receiver