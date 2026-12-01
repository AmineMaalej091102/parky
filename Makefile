# Thin convenience wrapper around the cross-platform CMake build.
CMAKE ?= cmake
BUILD_DIR ?= build
COVERAGE_BUILD_DIR ?= build-coverage
BUILD_TYPE ?= Release
CMAKE_FLAGS ?=

.PHONY: all run test bench coverage clean

all:
	$(CMAKE) -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_FLAGS)
	$(CMAKE) --build $(BUILD_DIR)

run: all
	./$(BUILD_DIR)/parky

test:
	$(CMAKE) -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_FLAGS)
	$(CMAKE) --build $(BUILD_DIR) --target test_suite
	./$(BUILD_DIR)/test_suite

bench:
	$(CMAKE) -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_FLAGS)
	$(CMAKE) --build $(BUILD_DIR) --target benchmark
	./$(BUILD_DIR)/benchmark

coverage:
	$(CMAKE) -B $(COVERAGE_BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON $(CMAKE_FLAGS)
	$(CMAKE) --build $(COVERAGE_BUILD_DIR) --target coverage

clean:
	rm -rf $(BUILD_DIR) $(COVERAGE_BUILD_DIR)
	rm -f coverage.xml *.gcda *.gcno tests/*.gcda tests/*.gcno
	rm -rf tests/tmp_data tests/bench_tmp_data
