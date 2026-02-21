CXX = g++
CXXFLAGS = -std=c++11 -Wall -g

all: serverM serverA serverB serverC client monitor

extra: CXXFLAGS += -DUSE_EXTRA_CRYPTO
extra: serverM serverA serverB serverC client monitor

serverM: serverM.cpp
	$(CXX) $(CXXFLAGS) -o serverM serverM.cpp

serverA: serverA.cpp crypto.cpp
	$(CXX) $(CXXFLAGS) -o serverA serverA.cpp crypto.cpp

serverB: serverB.cpp crypto.cpp
	$(CXX) $(CXXFLAGS) -o serverB serverB.cpp crypto.cpp

serverC: serverC.cpp crypto.cpp
	$(CXX) $(CXXFLAGS) -o serverC serverC.cpp crypto.cpp

client: client.cpp
	$(CXX) $(CXXFLAGS) -o client client.cpp

monitor: monitor.cpp
	$(CXX) $(CXXFLAGS) -o monitor monitor.cpp

clean:
	rm -f serverM serverA serverB serverC client monitor

.PHONY: all extra clean