CXX = g++

CXXFLAGS = -std=c++17 -O2 -pthread

LDLIBS = -lcpprest -letcd-cpp-api -pthread

all: get put

get: get.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

put: put.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

clean:
	rm -f get put