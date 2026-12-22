# Host-Build (Linux/macOS) für Tests der portablen Teile. Kein devkitPro nötig.
#   make -C host test     -> Einheitentests
#   make -C host server   -> Testserver mit Fake-Backend (liefert web/index.html aus)
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined

SRC = ../source
COMMON = $(SRC)/protocol.cpp $(SRC)/wsproto.cpp $(SRC)/webserver.cpp $(SRC)/padmanager.cpp \
         $(SRC)/config.cpp $(SRC)/log.cpp $(SRC)/control.cpp

all: test_units host_server qr_dump

test_units: test_units.cpp $(SRC)/protocol.cpp $(SRC)/wsproto.cpp $(SRC)/config.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^

host_server: host_main.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o $@ $^

qr_dump: qr_dump.cpp ../shared/qr.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^

test: test_units qr_dump
	./test_units
	./qr_dump "http://192.168.178.23:8080" | head -2 | tail -1 | grep -q "^264 264$$" && echo "qr_dump ok" 

server: host_server
	./host_server ../web/index.html 8080

clean:
	rm -f test_units host_server qr_dump

.PHONY: all test server clean
