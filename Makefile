CXX = g++
CPPFLAGS += -Iinclude
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -Werror -g
OBJETOS := $(patsubst src/%.cpp,build/%.o,$(filter-out src/main.cpp,$(wildcard src/*.cpp)))
TESTES := $(patsubst tests/%.cpp,build/%,$(wildcard tests/test_*.cpp))

.PHONY: all test clean
all: simulador

simulador: build/main.o $(OBJETOS)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

build/test_falhas: LDFLAGS += -Wl,--wrap=calloc -Wl,--wrap=time
build/test_dinamico: LDFLAGS += -Wl,--wrap=calloc
build/test_%: tests/test_%.cpp $(OBJETOS) Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter-out Makefile,$^) $(LDFLAGS) $(LDLIBS) -o $@

build:
	mkdir -p $@

test: simulador $(TESTES)
	@set -e; for teste in $(TESTES); do echo "== $$teste =="; ./$$teste; done

clean:
	rm -rf build simulador

-include $(wildcard build/*.d)
