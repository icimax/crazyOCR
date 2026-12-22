CC      := gcc
CFLAGS  := -O3 -march=native -Wall -Wextra
LDFLAGS := -lm

TRAIN_SRC := training.c
INF_SRC   := main_inference.c inference.c
TOOLS_SRC := tools.c

TRAIN_BIN := training
INF_BIN   := inference

# Image BMP par défaut pour l'inférence
IMG ?= data/dataset_variations/A/var_000.bmp

.PHONY: all training inference \
        run-training run-inference \
        clean help

all: $(TRAIN_BIN) $(INF_BIN)

# --- Compilation des binaires ---
$(TRAIN_BIN): $(TRAIN_SRC) $(TOOLS_SRC) neural.h
	$(CC) $(CFLAGS) -DTRAIN_STANDALONE $(TRAIN_SRC) $(TOOLS_SRC) -o $(TRAIN_BIN) $(LDFLAGS)

$(INF_BIN): $(INF_SRC) $(TOOLS_SRC) neural.h
	$(CC) $(CFLAGS) $(INF_SRC) $(TOOLS_SRC) -o $(INF_BIN) $(LDFLAGS)

# --- Exécution : entraînement ---
run-training: $(TRAIN_BIN)
	./$(TRAIN_BIN)

# --- Exécution : inférence classique sur une image BMP 28x28 ---
run-inference: $(INF_BIN)
	./$(INF_BIN) "$(IMG)"

clean:
	rm -f $(TRAIN_BIN) $(INF_BIN) tmp_emnist_test.bmp tmp_inference_out.txt
