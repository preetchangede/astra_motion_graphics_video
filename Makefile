CXX ?= g++
FLAGS ?= -std=c++17 -O3 -ffast-math -march=native -fopenmp -Wall -Wno-missing-field-initializers
PYTHON ?= build/env/bin/python
export OMP_NUM_THREADS ?= 4
export OMP_WAIT_POLICY ?= PASSIVE
export OPENBLAS_NUM_THREADS = 1

all: build/film atlas build/type.bin build/sun.bin build/thermal.bin build/valley.bin
build/film: build/orbit.h src/film.cpp $(wildcard src/*.h)
	mkdir -p build
	$(CXX) $(FLAGS) -Ibuild/include src/film.cpp -o $@ -l:libembree4.so.4
atlas: build/globe.bin
build/globe.bin: pipeline/atlas.py pipeline/maps.py $(wildcard art/earth/*)
	$(PYTHON) pipeline/maps.py
	$(PYTHON) $<
build/type.bin: pipeline/type.py $(wildcard art/type/*.ttf)
	$(PYTHON) $< > build/fonts.log
build/sun.bin: pipeline/photosphere.py
	$(PYTHON) $<
build/orbit.h: pipeline/mission.py
	$(PYTHON) $<
build/thermal.bin: pipeline/heat.py
	$(PYTHON) $<

build/valley.bin: build/landform
	OMP_NUM_THREADS=4 $<
build/landform: src/math.h src/relief.h pipeline/landform.cpp
	mkdir -p build
	$(CXX) $(FLAGS) pipeline/landform.cpp -o $@
