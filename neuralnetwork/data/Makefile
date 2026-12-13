PYTHON ?= python3
CC      = gcc
CFLAGS  = -Wall -Wextra -O2
ROOT   ?= ../../..
COUNT  ?= 30
SEED   ?= 1
ROTATE ?= 2
BLUR   ?= 1
NOISE  ?= 8
FONTS  ?= fonts
GRIDS   = grids
LETTERS = letters
DATASET = dataset
BATCH   = ./batch_letters

PKGS     = gtk+-3.0 sdl2 SDL2_image
PKG_CFLAGS = $(shell pkg-config --cflags $(PKGS))
PKG_LIBS   = $(shell pkg-config --libs $(PKGS))
SRC = batch_letters.c $(ROOT)/pipeline.c $(ROOT)/preprocess.c \
      $(ROOT)/decoupage.c $(ROOT)/deskew.c $(ROOT)/display.c

.PHONY: all grids letters dataset clean

all: dataset

$(BATCH): $(SRC)
	$(CC) $(CFLAGS) -I$(ROOT) $(PKG_CFLAGS) $(SRC) -o $@ $(PKG_LIBS) -lm

grids:
	$(PYTHON) dataset_tool.py gen --out $(GRIDS) --count $(COUNT) \
		--seed $(SEED) --rotate $(ROTATE) --blur $(BLUR) --noise $(NOISE) \
		$(if $(FONTS),--fonts $(FONTS))

letters: $(BATCH) grids
	$(BATCH) $(LETTERS) $(GRIDS)/grid_*.png

dataset: letters
	$(PYTHON) dataset_tool.py label --truth $(GRIDS) --runs $(LETTERS) \
		--dest $(DATASET)

clean:
	$(RM) -r $(BATCH) $(GRIDS) $(LETTERS) $(DATASET)