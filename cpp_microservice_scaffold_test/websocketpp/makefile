CXX = g++
CXXFLAGS = -std=c++17 -pthread

server: server.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ -lboost_system

clean:
	rm -f server