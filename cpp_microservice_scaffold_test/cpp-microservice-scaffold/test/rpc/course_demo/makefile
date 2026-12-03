CXX = g++

CXXFLAGS = -std=c++17 -O2 -pthread -I../../../source

LDLIBS = -lbrpc -lleveldb -lgflags -lssl -lcrypto -lprotobuf -lz -ldl -pthread

SCAFFOLD_SRC = ../../../source/rpc.cc

all: rpc_server rpc_client

cal.pb.cc: cal.proto
	protoc --cpp_out=. cal.proto

rpc_server: rpc_server.cc cal.pb.cc $(SCAFFOLD_SRC)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

rpc_client: rpc_client.cc cal.pb.cc $(SCAFFOLD_SRC)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

clean:
	rm -f rpc_server rpc_client cal.pb.cc cal.pb.h