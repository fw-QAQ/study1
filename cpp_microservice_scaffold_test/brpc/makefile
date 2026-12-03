CXX = g++
CXXFLAGS = -std=c++17 -O2 -pthread

LDLIBS = -lbrpc -lleveldb -lgflags -lssl -lcrypto -lprotobuf -lz -ldl -pthread

all: brpc_server  brpc_async_client

brpc_server: brpc_server.cc main.pb.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)



brpc_async_client: brpc_async_client.cc main.pb.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

timer_test: timer_test.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

timer_cancel_test: timer_cancel_test.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

main.pb.cc: main.proto
	protoc --cpp_out=. $<

clean:
	rm -f brpc_server brpc_client brpc_async_client main.pb.h main.pb.cc