CXX ?= g++
FLAGS ?= -std=c++17 -O3 -ffast-math -march=native -fopenmp -Wall -Wno-missing-field-initializers
PYTHON ?= $(if $(wildcard build/env/bin/python),build/env/bin/python,python3)
export OMP_NUM_THREADS ?= 4
export OMP_WAIT_POLICY ?= PASSIVE
export OPENBLAS_NUM_THREADS = 1

.PHONY: all prepare atlas test boards sound album stems workprint render gallery scorecard listen share hevc master archive review verify
all: prepare
prepare: build/film atlas build/type.bin build/sun.bin build/thermal.bin build/valley.bin

build:
	mkdir -p build
build/film: build/orbit.h src/film.cpp $(wildcard src/*.h) | build
	$(CXX) $(FLAGS) -Ibuild/include src/film.cpp -o $@ -l:libembree4.so.4
atlas: build/globe.bin
build/globe.bin: pipeline/atlas.py pipeline/maps.py $(wildcard art/earth/*) | build
	$(PYTHON) pipeline/maps.py
	$(PYTHON) $<
build/type.bin: pipeline/type.py $(wildcard art/type/*.ttf) | build
	$(PYTHON) $< > build/fonts.log
build/sun.bin: pipeline/photosphere.py | build
	$(PYTHON) $<
build/orbit.h: pipeline/mission.py | build
	$(PYTHON) $<
build/thermal.bin: pipeline/heat.py | build
	$(PYTHON) $<
build/valley.bin: build/landform
	$<
build/landform: src/math.h src/relief.h pipeline/landform.cpp | build
	$(CXX) $(FLAGS) pipeline/landform.cpp -o $@

test: prepare
	$(PYTHON) pipeline/smoke.py
boards: | build
	$(PYTHON) sound/read.py
	$(PYTHON) pipeline/sketch.py
sound: build/mix.wav
build/mix.wav: $(wildcard sound/*.py sound/*.txt art/voice/*.flac art/ensemble/*.flac) build/valley.bin | build
	mkdir -p exports
	$(PYTHON) sound/score.py
	$(PYTHON) sound/foley.py
	$(PYTHON) sound/mix.py voice music mix
album: sound
	$(PYTHON) sound/album.py
stems: sound
	$(PYTHON) sound/stems.py
workprint: prepare sound
	$(PYTHON) pipeline/animatic.py
render: prepare
	$(PYTHON) pipeline/render.py
gallery: render
	$(PYTHON) pipeline/gallery.py
scorecard: render sound
	$(PYTHON) pipeline/scorecard.py
listen: share album boards scorecard
	$(PYTHON) pipeline/listen.py
share hevc master archive: render sound
	$(PYTHON) pipeline/encode.py $@
review:
	$(PYTHON) pipeline/screen.py exports/We-Gave-the-Sky-a-Mind-1080p.mp4
verify:
	$(PYTHON) pipeline/verify.py
