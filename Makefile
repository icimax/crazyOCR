CC = gcc
PKG_CONFIG ?= pkg-config
CFLAGS ?= -O0 -g
CFLAGS += -std=c11 -Wall -Wextra
OBJ = main.o gui.o

GTK_CFLAGS = $(eval GTK_CFLAGS := $(shell $(PKG_CONFIG) \
	--cflags gtk+-3.0))$(GTK_CFLAGS)
GTK_LIBS = $(eval GTK_LIBS := $(shell $(PKG_CONFIG) \
	--libs gtk+-3.0))$(GTK_LIBS)

.PHONY: all clean
all: ocr-gui

ocr-gui: $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ) $(GTK_LIBS) $(LDLIBS)

%.o: %.c gui.h
	$(CC) $(CPPFLAGS) $(GTK_CFLAGS) $(CFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJ) ocr-gui
