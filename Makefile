CC = gcc
FLAGS = `pkg-config --cflags --libs gtk+-3.0`

all : 
	${CC} -O3 -Wall -std=c11 training.c -o test_gtk	$(FLAGS)

clean : 
	rm test_gtk
