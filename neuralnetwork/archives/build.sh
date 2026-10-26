#!/bin/sh

set -xe

mkdir -p build/
clang -Wall -Wextra -o build/gates gates.c -lm
