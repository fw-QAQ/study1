all: example

example: example.cc example.pb.cc
	g++ -std=c++17 $^ -o $@ -lprotobuf

example.pb.cc: example.proto
	protoc --cpp_out=./ --experimental_allow_proto3_optional $^

clean:
	rm -f example example.pb.h example.pb.cc