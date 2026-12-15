CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Iinclude
LDLIBS   = -lX11 -lGL -lpthread -lpng -lstdc++fs
SRC      = $(wildcard src/*.cpp)
OBJ      = $(SRC:src/%.cpp=build/%.o)
CORE     = $(filter-out build/NES_2C02.o,$(OBJ))
TARGET   = build/NESt

.PHONY: all clean run test

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LDLIBS) -lpulse-simple -lpulse

build/%.o: src/%.cpp $(wildcard include/*.h) | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/nestest: tests/nestest.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $< $(CORE) -o $@ $(LDLIBS)

build:
	mkdir -p build

clean:
	rm -rf build

run: $(TARGET)
	./$(TARGET) $(ROM)

test: build/nestest
	./build/nestest nestest.nes
