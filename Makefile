CC ?= gcc
CPPFLAGS = $(shell pkg-config --cflags sdl2 SDL2_image)
CFLAGS = -Wall -Wextra -Wvla -Werror -std=c99 -pedantic
LDLIBS = $(shell pkg-config --libs sdl2 ) -lm

SRCS = main.c preprocess.c decoupage.c
OBJS = $(SRCS:.c=.o)
TARGET = ocr

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS) $(LDLIBS)

%.o: %.c decoupage.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

clean:
	$(RM) $(TARGET) $(OBJS)

.PHONY: all clean