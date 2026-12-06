# Makefile (SHARED)
#   make        -> builds build/huff(.exe)
#   make test   -> builds and runs the C tests
#   make clean  -> deletes the build folder

CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -O2

SRC     = $(wildcard src/*.c)
LIB_SRC = $(filter-out src/main.c, $(SRC))   # everything except main() for the tests

ifeq ($(OS),Windows_NT)
    EXE     = .exe
    RMDIR   = if exist build rmdir /s /q build
    RUNTEST = build\test_huffman.exe
else
    EXE     =
    RMDIR   = rm -rf build
    RUNTEST = ./build/test_huffman
endif

TARGET = build/huff$(EXE)
TESTS  = build/test_huffman$(EXE)

all: $(TARGET)

$(TARGET): $(SRC) src/huffman.h | build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) -lm

$(TESTS): tests/test_huffman.c $(LIB_SRC) src/huffman.h | build
	$(CC) $(CFLAGS) -Isrc tests/test_huffman.c $(LIB_SRC) -o $(TESTS) -lm

test: $(TESTS)
	$(RUNTEST)

build:
	mkdir build

clean:
	$(RMDIR)

.PHONY: all test clean
