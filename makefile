CC := gcc
CFLAGS := -g -Wall -Wextra -pedantic -Llib/cimgui -Ilib -Isrc -Ilib/csl -Wl,-rpath=lib/cimgui
LDFLAGS := -lglfw -lGL -lGLEW -lm -lcimgui

SRC_DIR := src
OBJ_DIR := obj
BIN_DIR := bin
TARGET := $(BIN_DIR)/main

SRCS := $(shell find $(SRC_DIR) -name '*.c')

OBJS := $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

check-for-leaks:
	valgrind -s --leak-check=full --show-leak-kinds=all $(TARGETMAIN)

check-for-leaks-file:
	valgrind --log-file=valgrind.log -s --leak-check=full --show-leak-kinds=all $(TARGETMAIN)

run:
	./$(TARGET)

.PHONY: all clean check-for-leaks check-for-leaks-file run
