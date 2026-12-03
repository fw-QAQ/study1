CXX = g++
CXXFLAGS = -std=c++17 -O2 -pthread

LFLAGS = -lbrpc -lleveldb -lgflags -lssl -lcrypto -lprotobuf -ljsoncpp -lz -ldl -pthread

all: client http_server rpc_server

client: client.cc example.pb.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LFLAGS)

http_server: http_server.cc example.pb.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LFLAGS)

rpc_server: rpc_server.cc example.pb.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LFLAGS)

example.pb.cc: example.proto
	protoc --experimental_allow_proto3_optional --cpp_out=. $<

clean:
	rm -f client http_server rpc_server example.pb.cc example.pb.h