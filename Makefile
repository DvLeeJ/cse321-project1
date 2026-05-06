CXX := clang++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Isrc

SRC := \
	src/main.cpp \
	src/csv_loader.cpp \
	src/btree.cpp \
	src/bplustree.cpp \
	src/bstartree.cpp \
	src/tree_factory.cpp \
	src/validator.cpp \
	src/experiment.cpp

TEST_SRC := \
	tests/self_test.cpp \
	src/csv_loader.cpp \
	src/btree.cpp \
	src/bplustree.cpp \
	src/bstartree.cpp \
	src/tree_factory.cpp \
	src/validator.cpp \
	src/experiment.cpp

BIN := build/cse321_project1
TEST_BIN := build/cse321_self_test

.PHONY: all build test clean summary insert-btree insert-bplustree insert-bstartree

all: build

build: $(BIN)

$(BIN): $(SRC)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) -o $(BIN)

$(TEST_BIN): $(TEST_SRC)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(TEST_SRC) -o $(TEST_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

summary: $(BIN)
	./$(BIN) summary

insert-btree: $(BIN)
	./$(BIN) insert btree 3

insert-bplustree: $(BIN)
	./$(BIN) insert bplustree 3

insert-bstartree: $(BIN)
	./$(BIN) insert bstartree 4

clean:
	rm -rf build
