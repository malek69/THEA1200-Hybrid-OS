ARCH ?= host
ifeq ($(ARCH),aarch64)
  CC := aarch64-linux-gnu-gcc
  OUT := thea_launcher_aarch64
else
  CC := gcc
  OUT := thea_launcher
endif

CFLAGS ?= -O2 -Wall -Wextra
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS := $(shell pkg-config --libs sdl2 2>/dev/null || echo "-lSDL2")

all: $(OUT)

fb_aarch64: thea_fb_launcher_aarch64

$(OUT): thea_launcher.c
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -o $@ $< $(SDL_LIBS)

thea_fb_launcher_aarch64: thea_fb_launcher.c
	aarch64-linux-gnu-gcc -O2 -Wall -Wextra -static -pthread -o $@ $<

clean:
	rm -f thea_launcher thea_launcher_aarch64 thea_fb_launcher_aarch64

.PHONY: all fb_aarch64 clean
