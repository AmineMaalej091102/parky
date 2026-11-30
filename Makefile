CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Iinclude
TARGET := parky

SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(SOURCES:.cpp=.o)

GTK_CFLAGS := $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS := $(shell pkg-config --libs gtk+-3.0)

# Backend objects the tests and benchmark link against (no GTK dependency).
LIB_SOURCES := src/storage.cpp src/admin.cpp src/agent.cpp src/citoyen.cpp
LIB_OBJECTS := $(LIB_SOURCES:.cpp=.o)

TEST_TARGET := tests/test_suite
TEST_OBJECTS := tests/test_suite.o

BENCH_TARGET := tests/benchmark
BENCH_OBJECTS := tests/benchmark.o

.PHONY: all run test bench clean

all: $(TARGET)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(GTK_CFLAGS) -c $< -o $@

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) $(GTK_LIBS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

$(TEST_TARGET): $(TEST_OBJECTS) $(LIB_OBJECTS)
	$(CXX) $(TEST_OBJECTS) $(LIB_OBJECTS) -o $(TEST_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(BENCH_TARGET): $(BENCH_OBJECTS) $(LIB_OBJECTS)
	$(CXX) $(BENCH_OBJECTS) $(LIB_OBJECTS) -o $(BENCH_TARGET)

bench: $(BENCH_TARGET)
	./$(BENCH_TARGET)

clean:
	rm -f $(TARGET) $(OBJECTS) $(TEST_TARGET) $(TEST_OBJECTS) $(BENCH_TARGET) $(BENCH_OBJECTS)