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

# Coverage build: compiles the test suite against the backend sources with
# gcov instrumentation (no GTK), runs it, then emits a SonarQube Generic
# Coverage XML report (coverage.xml) restricted to unit-tested core code.
COVERAGE_TARGET := tests/test_coverage
COVERAGE_SOURCES := tests/test_suite.cpp $(LIB_SOURCES)

.PHONY: all run test bench coverage clean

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

$(COVERAGE_TARGET): $(COVERAGE_SOURCES)
	$(CXX) -std=c++17 --coverage -O0 -g -Iinclude $(COVERAGE_SOURCES) -o $(COVERAGE_TARGET)

coverage: $(COVERAGE_TARGET)
	./$(COVERAGE_TARGET)
	gcovr --root . --exclude-throw-branches --exclude-unreachable-branches --filter 'src/(storage|admin|agent|citoyen)\.cpp' --filter 'include/models\.hpp' --sonarqube coverage.xml

clean:
	rm -f $(TARGET) $(OBJECTS) $(TEST_TARGET) $(TEST_OBJECTS) $(BENCH_TARGET) $(BENCH_OBJECTS) $(COVERAGE_TARGET)
	rm -f coverage.xml *.gcda *.gcno tests/*.gcda tests/*.gcno