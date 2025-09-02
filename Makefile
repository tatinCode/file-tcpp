CXX 		:= g++
CXXFLAGS	:= -std=c++17 -Wall -Wextra -pedantic
LDFLAGS 	:= 

BIN_SERVER ?= server
BIN_CLIENT ?= client

SRC_SERVER ?= server.cpp
SRC_CLIENT ?= client.cpp

.PHONY: all clean run-server run-client run-two

PORT ?= 9000
HOST ?= 127.0.0.1

FILE ?= test.txt
OUTPUT ?= out.bin
all: $(BIN_SERVER) $(BIN_CLIENT)

$(BIN_SERVER): $(SRC_SERVER)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

$(BIN_CLIENT): $(SRC_CLIENT)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

run-server: $(BIN_CLIENT)
	./$(BIN_SERVER) $(PORT) $(FILE)

run-client: $(BIN_CLIENT)
	./$(BIN_CLIENT) $(HOST) $(PORT) $(OUTPUT)

run-two:
	@echo "On two separate terminals type: "
	@echo "./server 9000 test.txt"
	@echo "./client 127.0.0.1 9000 out.bin"

clean:
	@rm -f $(BIN_CLIENT) $(BIN_SERVER)
	@echo "cleaned"


