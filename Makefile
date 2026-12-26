CXX ?= g++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra

all: minimax verify

minimax: src/minimax.cpp src/burning_game.hpp
	$(CXX) $(CXXFLAGS) -o minimax src/minimax.cpp

verify: src/verify.cpp src/burning_game.hpp
	$(CXX) $(CXXFLAGS) -o verify src/verify.cpp

clean:
	rm -f minimax verify
