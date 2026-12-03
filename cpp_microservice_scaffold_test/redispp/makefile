CXX = g++

CXXFLAGS = -std=c++17 -O2 -pthread

LDLIBS = -lredis++ -lhiredis -pthread

all: string

string: string.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)
expire: expire.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)
structures: structures.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

advanced: advanced.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)
clean:
	rm -f string expire structures	advanced