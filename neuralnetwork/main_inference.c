#include "neural.h"

int main(int argc, char **argv) {
    char c = inference(argc, argv);
    return (c != '\0') ? 0 : 1;
}