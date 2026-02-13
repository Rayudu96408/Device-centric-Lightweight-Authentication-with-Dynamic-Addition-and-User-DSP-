# Makefile for IoMT Platform
CXX = g++
CXXFLAGS = -std=c++11 -pthread -Wall -Wextra
LIBS = -lssl -lcrypto
TARGET = iomt_platform
SOURCES = main.cpp network_interface.cpp
HEADERS = iomt_platform.h trusted_authority.h medical_device.h emergency_unit.h application_server.h subscriber_server.h

# Default target
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCES) $(LIBS)

# Debug build
debug: CXXFLAGS += -g -DDEBUG
debug: $(TARGET)

# Clean build files
clean:
	rm -f $(TARGET)
	rm -f *.o

# Run the application
run: $(TARGET)
	./$(TARGET)

# Install dependencies (Ubuntu/Debian)
install-deps:
	sudo apt update
	sudo apt install -y g++ build-essential libssl-dev net-tools

# Check if ports are available
check-ports:
	netstat -tulpn | grep -E ':800[0-9]|:900[0-9]' || echo "Ports are available"

.PHONY: all clean run install-deps check-ports