CFLAGS += -std=c11 -Wall -Wextra -O2 -g $(shell pkg-config --cflags glfw3 epoxy cglm) -Ilib/csl -Ilib -Isrc
CFLAGS += -DGLFW_INCLUDE_NONE
LDLIBS += $(shell pkg-config --libs glfw3 epoxy cglm gl) -lm -lcimgui -Llib/cimgui -Wl,-rpath=lib/cimgui

SRC := $(wildcard src/*.c)
OBJ := $(SRC:src/%.c=bin/%.o)

bin/seedrun: $(OBJ)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

bin/%.o: src/%.c $(wildcard src/*.h) | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p bin

# shaders are loaded relative to the project root, so run from here
run: bin/seedrun
	./bin/seedrun

clean:
	rm -rf bin

.PHONY: run clean
