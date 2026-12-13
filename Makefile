CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -DTCP1553_STANDALONE -Isrc/core

BUILD_DIR := build
BENCH_BIN := $(BUILD_DIR)/tcp_1553_bench
TEST_BIN := $(BUILD_DIR)/test_protocol_parser

CORE_SRCS := src/core/protocol_parser.cpp

.PHONY: all test clean

all: $(BENCH_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BENCH_BIN): $(CORE_SRCS) src/cli/tcp_1553_bench.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(CORE_SRCS) src/cli/tcp_1553_bench.cpp -o $(BENCH_BIN)

$(TEST_BIN): $(CORE_SRCS) tests/test_protocol_parser.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -pthread $(CORE_SRCS) tests/test_protocol_parser.cpp -o $(TEST_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR)
