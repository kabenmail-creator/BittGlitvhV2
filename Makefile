# Build nativo para PC con SDL 1.2. La compilación ARM se realiza en GitHub Actions.
CC ?= cc
SDL_CONFIG ?= sdl-config
CFLAGS ?= -O2 -Wall -Wextra
CFLAGS += $(shell $(SDL_CONFIG) --cflags 2>/dev/null)
LDLIBS += $(shell $(SDL_CONFIG) --libs 2>/dev/null) -lm

.PHONY: all clean
all: glitchboy

glitchboy: src/main.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS) $(LDLIBS)

clean:
	rm -f glitchboy