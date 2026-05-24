CXX := c++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude

BENCH_TARGET := build/string_sort_benchmark
BENCH_SOURCES := src/main.cpp src/StringGenerator.cpp src/StringSortTester.cpp
CF_SOURCES := $(wildcard codeforces/*.cpp)
CF_TARGETS := $(patsubst codeforces/%.cpp,build/%,$(CF_SOURCES))

.PHONY: all bench self-test plots cf clean

all: $(BENCH_TARGET)

$(BENCH_TARGET): $(BENCH_SOURCES) include/StringGenerator.hpp include/StringSortTester.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(BENCH_SOURCES) -o $@

bench: $(BENCH_TARGET)
	./$(BENCH_TARGET) --repeats 7 --out data/results.csv

self-test: $(BENCH_TARGET)
	./$(BENCH_TARGET) --self-test

plots:
	python3 scripts/plot_results.py data/results.csv plots

cf: $(CF_TARGETS)

build/%: codeforces/%.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -rf build plots/*.svg data/results.csv
