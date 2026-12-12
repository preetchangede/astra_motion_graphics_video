CXX ?= g++
CXXFLAGS ?= -O3 -ffast-math -march=native -fopenmp -std=c++17 -Wall -Wextra -Wno-missing-field-initializers
PYTHON ?= python3
export OMP_NUM_THREADS ?= 4
export OMP_WAIT_POLICY ?= PASSIVE
export OPENBLAS_NUM_THREADS = 1

.PHONY: prepare test boards render music stems encode prores gallery review verify release
prepare: build/film build/training.bin build/type.bin

build/film: src/film.cpp $(wildcard src/*.h)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -Ibuild/include src/film.cpp -o $@ -l:libembree4.so.4

build/training.bin: pipeline/learn.py
	$(PYTHON) $<

build/type.bin: pipeline/type.py $(wildcard art/type/*.ttf)
	$(PYTHON) $<

test: prepare
	$(PYTHON) pipeline/smoke.py

boards:
	$(PYTHON) pipeline/boards.py

render: prepare
	$(PYTHON) pipeline/render.py

music: build/score.wav
	mkdir -p exports
	cp build/score.wav exports/We-Taught-Rocks-to-Think-Score.wav

build/score.wav: $(wildcard sound/*.py) art/light.csv
	mkdir -p build
	$(PYTHON) sound/score.py
	ffmpeg -v error -y -i build/print.wav -c:a pcm_s24le $@

stems:
	mkdir -p build
	$(PYTHON) sound/score.py --stems
	$(PYTHON) pipeline/session.py

# Encode and review only an existing, complete negative.
encode: music
	$(PYTHON) pipeline/encode.py share master

prores: music
	$(PYTHON) pipeline/encode.py prores

gallery: prepare music
	$(PYTHON) pipeline/gallery.py
	$(PYTHON) pipeline/diagram.py

review:
	$(PYTHON) pipeline/review.py

verify:
	$(PYTHON) pipeline/verify.py exports/*1080p*.mp4

release: render music
	$(MAKE) encode
	$(MAKE) verify
