CC = gcc
PKG_CONFIG = pkg-config

CFLAGS = -Wall -Wextra -g

GTK_CFLAGS = $(shell $(PKG_CONFIG) --cflags gtk+-3.0)
GTK_LIBS = $(shell $(PKG_CONFIG) --libs gtk+-3.0)

SDL_CFLAGS = $(shell $(PKG_CONFIG) --cflags sdl2)
SDL_LIBS = $(shell $(PKG_CONFIG) --libs sdl2)

TARGET = ocr-gui

OBJS = main.o gui.o preprocess.o decoupage.o solver.o backend.o pipeline.o deskew.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS) \
		$(GTK_LIBS) $(SDL_LIBS) -lm $(LDLIBS)

main.o: main.c gui.h pipeline.h backend.h decoupage.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) -c $< -o $@

gui.o: gui.c gui.h preprocess.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

preprocess.o: preprocess.c preprocess.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

decoupage.o: decoupage.c decoupage.h preprocess.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

solver.o: solver.c solver.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

backend.o: backend.c backend.h gui.h pipeline.h decoupage.h 
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

pipeline.o: pipeline.c pipeline.h preprocess.h decoupage.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

deskew.o: deskew.c deskew.h decoupage.h preprocess.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJS) $(TARGET)
