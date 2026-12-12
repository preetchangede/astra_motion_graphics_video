CXX ?= g++
CXXFLAGS ?= -O3 -ffast-math -march=native -fopenmp -std=c++17 -Wall -Wextra -Wno-missing-field-initializers
export OMP_NUM_THREADS ?= 4
export OMP_WAIT_POLICY ?= PASSIVE
build/film: src/film.cpp $(wildcard src/*.h)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -Ibuild/include src/film.cpp -o $@ -l:libembree4.so.4

.PHONY: test
test: build/film
	./build/film 640 111 112 1 1 > /dev/null
