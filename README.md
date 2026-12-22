# Crazy OCR

2nd-year group project at EPITA: a word-search grid OCR and solver written in C, featuring a GTK3/SDL2 graphical interface , a standalone C neural network module, and a Python/C synthetic dataset pipeline.

## Project Structure

* **Root application & pipeline:** `main.c`, `gui.c`, `backend.c`, `pipeline.c`, `preprocess.c`, `decoupage.c`, `deskew.c`, `display.c`, `solver.c`, `recognize.c`, `give.c`, `Makefile`
* **Assets & sample grids:** `assets/` (`background.css`, `menu-background.png`), `level_1_image_1.png`, `level_2_image_1.png`, `level_2_image_2.png`, `level_3_image_2.png`, `test.bmp`
* **Solver proof:** `solver_proof/` (`grid.txt`, `solver.c`, `solver.h`)
* **Neural network (`neuralnetwork/`):**
  * Core C files: `neural.h`, `tools.c`, `training.c`, `inference.c`, `main_inference.c`, `weight.txt`, `Makefile`
  * Proof of concept: `poc/` (`POC.md`, `neural.h`, `tools.c`, `training.c`, `inference.c`)
  * Data generation: `data/` (`dataset_tool.py`, `batch_letters.c`, `fonts/`, `Makefile`)

## Dependencies

* **C toolchain:** `gcc`, `make`, `pkg-config`, math library (`-lm`)
* **GUI & image pipeline:** `gtk+-3.0`, `sdl2`, `SDL2_image`
* **Dataset generator (optional):** `python3` with `Pillow` and `numpy`

## Build & Run

### 1. Main GUI Application (`ocr-gui`)

```bash
make
./ocr-gui
```

Clean build artifacts:

```bash
make clean
```

### 2. Neural Network Training & Standalone Inference

```bash
cd neuralnetwork
make
make run-training
make run-inference IMG=/path/to/letter_28x28.bmp
```

Notes based on the current code:
* `train_network()` (called from `main()` under `-DTRAIN_STANDALONE`) loads `data/dataset_2` (`<dir>/<a-z>_0001.bmp`, capped at `108011` samples) for `20` epochs and writes `weight.txt`.
* `neuralnetwork/Makefile` still defines an old `IMG` default; pass an existing $28 \times 28$ BMP via `IMG=...`.
* At runtime, `inference_path()` checks `neuralnetwork/weight.txt` first, then falls back to `weight.txt`.

### 3. Synthetic Dataset Pipeline

```bash
cd neuralnetwork/data
make
```

This runs three stages:
1. **`dataset_tool.py gen`** — Generates random word-search grid PNGs and matching ground-truth `.txt` files in `grids/` using usable fonts discovered in `FONTS` (or system font directories). Supports uppercase/lowercase alternation (`--lower`, default every 2nd grid), optional grid lines, word lists (`--no-list`), rotation (`--rotate`), Gaussian blur (`--blur`), and Gaussian noise (`--noise`).
2. **`batch_letters`** — Runs the real C preprocessing/segmentation pipeline on every `grids/grid_*.png` and saves $28 \times 28$ letter crops (`grid_r*_c*.bmp` and `word_*_l*.bmp`) into `letters/<grid_name>/`.
3. **`dataset_tool.py label`** — Pairs `grids/grid_*.txt` with `letters/<grid_name>/` (by name or creation time), validates cell counts against `rows x cols`, and writes a flat labeled dataset (`<a-z>_0001.bmp`, etc.) into `dataset/`.

Configurable variables in `neuralnetwork/data/Makefile`:

* `COUNT` (default `30`), `SEED` (default `1`)
* `ROTATE` (default `2`), `BLUR` (default `1`), `NOISE` (default `8`)
* `FONTS` (default `fonts`)

## Neural Network & Key Functions

The production MLP ($784 \to 384 \to 26$, compiled with `-O3` on `tools.c` and `training.c` in the root `Makefile`, and `-O3 -march=native` in `neuralnetwork/Makefile`) uses ReLU, max-subtracted Softmax, SGD with exponential decay (`0.001f -> 0.0001f`), He initialization, and label smoothing ($\epsilon = 0.05$):

* `network_forward()`: Computes the forward pass with a safeguard against overflow.
* `compute_decayed_lr()`: Smoothly lowers the learning rate during training.
* `load_image_as_inputs()`: Normalizes $28 \times 28$ crops and flips polarity when needed.
* `init_weights()` / `rand_he_uniform()`: Sets He-scaled initial weights to prevent dying neurons.
* `apply_label_smoothing()`: Softens target labels to reduce look-alike letter mix-ups.
* `create_shifted_inputs()`: Helper in `training.c` (currently commented out) for 1-pixel shifted copies to handle off-center crops.
* `save_weights()` / `load_weights()`: Saves and loads `weight.txt` to skip retraining.
* `predict_character()` / `inference_path()`: Returns the top predicted letter (`A`–`Z`) during grid solving.

## NixOS Notes

When building or running under NixOS, enter a shell with the required packages (`pkg-config`, `gtk3`, `SDL2`, `SDL2_image`, and a Python environment with `pillow` and `numpy`), rebuild cleanly (`rm -f *.o && make`), and if GTK3 reports a missing `org.gtk.Settings.FileChooser` schema, compile the `gtk+3` GSettings schemas into a writable directory (such as `/tmp`) and prepend it to `XDG_DATA_DIRS`.