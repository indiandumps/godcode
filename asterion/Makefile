CXX ?= c++
CXXFLAGS ?= -O3 -std=c++17 -Wall -Wextra -Wpedantic
.PHONY: all test viewer clean
all: universe
universe: universe.cpp
	$(CXX) $(CXXFLAGS) -pthread $< -o $@
libasterion.so: api/asterion.cpp api/asterion.h universe.cpp
	$(CXX) $(CXXFLAGS) -shared -fPIC -fvisibility=hidden api/asterion.cpp -o $@
game_loop: examples/game_loop.cpp universe.cpp
	$(CXX) $(CXXFLAGS) $< -o $@
viewer:
	python3 tools/build_viewer.py
test: universe game_loop libasterion.so viewer
	./universe test
	./game_loop
	python3 tests/verify.py
clean:
	rm -f universe game_loop libasterion.so
