CXX = g++
CXXFLAGS = -std=c++17 -pthread

JSON_DIR = ../cpp-microservice-scaffold/source
JSON_SRC = $(JSON_DIR)/json_util.cc

all: http_server http_client json_server json_client

http_server: http_server.cc
	$(CXX) $(CXXFLAGS) $< -o $@

http_client: http_client.cc
	$(CXX) $(CXXFLAGS) $< -o $@

json_server: json_server.cc $(JSON_SRC)
	$(CXX) $(CXXFLAGS) -I$(JSON_DIR) $^ -o $@ -ljsoncpp

json_client: json_client.cc $(JSON_SRC)
	$(CXX) $(CXXFLAGS) -I$(JSON_DIR) $^ -o $@ -ljsoncpp

clean:
	rm -f http_server http_client json_server json_client