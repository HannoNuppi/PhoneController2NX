# Host-Build (Linux/macOS) für Tests der portablen Teile. Kein devkitPro nötig.
#   make -C host test     -> Einheitentests
#   make -C host server   -> Testserver mit Fake-Backend (liefert web/index.html aus)
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined

SRC = ../source
COMMON = $(SRC)/protocol.cpp $(SRC)/wsproto.cpp $(SRC)/webserver.cpp $(SRC)/padmanager.cpp \
         $(SRC)/config.cpp $(SRC)/log.cpp

all: test_units host_server

test_units: test_units.cpp $(SRC)/protocol.cpp $(SRC)/wsproto.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^

host_server: host_main.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o $@ $^

test: test_units
	./test_units

server: host_server
	./host_server ../web/index.html 8080

clean:
	rm -f test_units host_server

.PHONY: all test server clean
