CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Iinclude
CC := gcc
CFLAGS := -std=c99 -Wall -Wextra -Iinclude
TARGET := parky

CXX_SOURCES := $(wildcard src/*.cpp)
C_SOURCES := $(wildcard src/*.c)
CXX_OBJECTS := $(CXX_SOURCES:.cpp=.o)
C_OBJECTS := $(C_SOURCES:.c=.o)
OBJECTS := $(CXX_OBJECTS) $(C_OBJECTS)

GTK_CFLAGS = $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS = $(shell pkg-config --libs gtk+-3.0)

TEST_TARGET := tests/test_suite
TEST_CXX_SOURCES := $(wildcard tests/*.cpp)
TEST_C_SOURCES := tests/test_suite.c
TEST_CXX_OBJECTS := $(TEST_CXX_SOURCES:.cpp=.o)
TEST_C_OBJECTS := $(TEST_C_SOURCES:.c=.o)
TEST_OBJECTS := $(TEST_CXX_OBJECTS) $(TEST_C_OBJECTS)

BENCH_TARGET := tests/benchmark
BENCH_CXX_SOURCES := $(wildcard tests/*.cpp)
BENCH_C_SOURCES := tests/benchmark.c
BENCH_CXX_OBJECTS := $(BENCH_CXX_SOURCES:.cpp=.o)
BENCH_C_OBJECTS := $(BENCH_C_SOURCES:.c=.o)
BENCH_OBJECTS := $(BENCH_CXX_OBJECTS) $(BENCH_C_OBJECTS)

SERVICE_OBJECTS := src/storage_compat.o src/storage.o src/admin.o src/agent.o src/citoyen.o

.PHONY: all run test bench clean

all: $(TARGET)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(GTK_CFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -c $< -o $@

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) $(GTK_LIBS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

$(TEST_TARGET): $(TEST_OBJECTS) $(SERVICE_OBJECTS)
	$(CXX) $(TEST_OBJECTS) $(SERVICE_OBJECTS) -o $(TEST_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(BENCH_TARGET): $(BENCH_OBJECTS) $(SERVICE_OBJECTS)
	$(CXX) $(BENCH_OBJECTS) $(SERVICE_OBJECTS) -o $(BENCH_TARGET)

bench: $(BENCH_TARGET)
	./$(BENCH_TARGET)

clean:
	rm -f $(TARGET) $(OBJECTS) $(TEST_TARGET) $(TEST_OBJECTS) $(BENCH_TARGET) $(BENCH_OBJECTS) src/storage.c src/admin.c src/agent.c src/citoyen.c