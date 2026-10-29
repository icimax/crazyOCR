CC ?= gcc
PKG_CONFIG ?= pkg-config

SDL_CFLAGS = $(shell $(PKG_CONFIG) --cflags sdl2 SDL2_image)
SDL_LIBS   = $(shell $(PKG_CONFIG) --libs sdl2 SDL2_image) -lm

SRCS_CLI = main.c preprocess.c decoupage.c
OBJS_CLI = $(SRCS_CLI:.c=.o)
TARGET_CLI = ocr

GTK_CFLAGS = $(shell $(PKG_CONFIG) --cflags gtk+-3.0)
GTK_LIBS   = $(shell $(PKG_CONFIG) --libs gtk+-3.0)

OBJS_GUI = gui_main.o gui.o
TARGET_GUI = ocr-gui

.PHONY: all clean

all: $(TARGET_CLI) $(TARGET_GUI)

$(TARGET_CLI): $(OBJS_CLI)
	$(CC) $(CFLAGS) -o $@ $^ $(SDL_LIBS) $(LDFLAGS)

$(TARGET_GUI): $(OBJS_GUI)
	$(CC) $(CFLAGS) -o $@ $^ $(GTK_LIBS) $(LDFLAGS)

$(OBJS_CLI): %.o: %.c decoupage.h
	$(CC) $(SDL_CFLAGS) $(CFLAGS) -c -o $@ $<

gui.o: gui.c gui.h
	$(CC) $(GTK_CFLAGS) $(CFLAGS) -c -o $@ $<

gui_main.o: gui_main.c gui.h
	$(CC) $(GTK_CFLAGS) $(CFLAGS) -c -o $@ $<

clean:
	$(RM) $(OBJS_CLI) $(OBJS_GUI) $(TARGET_CLI) $(TARGET_GUI)