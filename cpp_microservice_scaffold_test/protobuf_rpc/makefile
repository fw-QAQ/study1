all: service_demo

user.pb.cc: user.proto
	protoc --cpp_out=. $<

service_demo: service_demo.cc user.pb.cc
	g++ -std=c++17 $^ -o $@ -lprotobuf -pthread

clean:
	rm -f service_demo user.pb.cc user.pb.h