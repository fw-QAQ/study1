CXX = g++

CXXFLAGS = -std=c++17 -O2 -pthread

LDLIBS = -lfdfsclient -lfastcommon -pthread

all: upload download remove

upload: upload.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

download: download.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

remove: remove.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

clean:
	rm -f upload download remove