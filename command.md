gcc -Wall -Wextra -std=c11 test_gtk.c \
    $(pkg-config --cflags --libs gtk+-3.0) \
    -o test_gtk
