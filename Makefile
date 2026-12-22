CC = gcc
PKG_CONFIG = pkg-config

CFLAGS = -Wall -Wextra -g

GTK_CFLAGS = $(shell $(PKG_CONFIG) --cflags gtk+-3.0)
GTK_LIBS = $(shell $(PKG_CONFIG) --libs gtk+-3.0)

SDL_CFLAGS = $(shell $(PKG_CONFIG) --cflags sdl2)
SDL_LIBS = $(shell $(PKG_CONFIG) --libs sdl2)

IMG_CFLAGS = $(shell $(PKG_CONFIG) --cflags SDL2_image)
IMG_LIBS = $(shell $(PKG_CONFIG) --libs SDL2_image)

TARGET = ocr-gui

OBJS = main.o gui.o preprocess.o decoupage.o deskew.o display.o \
       solver.o backend.o pipeline.o recognize.o \
	   neuralnetwork/tools.o neuralnetwork/inference.o neuralnetwork/training.o

.PHONY: all clean

all: $(TARGET) solver

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS) \
		$(GTK_LIBS) $(SDL_LIBS) $(IMG_LIBS) -lm $(LDLIBS)

main.o: main.c gui.h pipeline.h backend.h decoupage.h recognize.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

solver:
	$(CC) -Wall -Wextra solver_proof/solver.c -o solver
gui.o: gui.c gui.h preprocess.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

preprocess.o: preprocess.c preprocess.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) $(IMG_CFLAGS) -c $< -o $@

decoupage.o: decoupage.c decoupage.h preprocess.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

deskew.o: deskew.c deskew.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

neuralnetwork/tools.o: neuralnetwork/tools.c neuralnetwork/neural.h
	$(CC) $(CFLAGS) -O3 -c neuralnetwork/tools.c -o neuralnetwork/tools.o

neuralnetwork/training.o: neuralnetwork/training.c neuralnetwork/neural.h
	$(CC) $(CFLAGS) -O3 -c neuralnetwork/training.c -o neuralnetwork/training.o

display.o: display.c display.h decoupage.h preprocess.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) $(IMG_CFLAGS) -c $< -o $@

solver.o: solver.c solver.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@


backend.o: backend.c backend.h gui.h pipeline.h decoupage.h solver.h recognize.h neuralnetwork/neural.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

pipeline.o: pipeline.c pipeline.h preprocess.h decoupage.h deskew.h display.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

recognize.o: recognize.c recognize.h backend.h pipeline.h neuralnetwork/neural.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(SDL_CFLAGS) -c $< -o $@

neuralnetwork/inference.o: neuralnetwork/inference.c neuralnetwork/neural.h
	$(CC) $(CFLAGS) -c neuralnetwork/inference.c -o neuralnetwork/inference.o

clean:
	$(RM) $(OBJS) $(TARGET)
