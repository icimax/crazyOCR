# Proof of Concept OCR

---

## Structure

### 1. `neural.h`
Defines the core data structures and functions.
* **`struct neuron`**: Stores weights (`w`), bias (`b`), weight gradients (`dw`), bias gradient (`db`), and the backpropagation error (`delta`).
* **`struct layer`**: Represents a layer containing an array of neurons and their outputs.
* **`struct network`**: Manages the multi-layer architecture (number of layers and layer pointers).

### 2. `tools.c`
Contains the mathematical functions, forward pass logic, and model persistence:
* **Activation**: `sigmoidf`
* **Math**: assign random weights `rand_float` and decision threshold `predict`.
* **Forward Propagation**: `layer_forward` and `network_forward` to compute network predictions.
* **Persistence**: `save_weights` and `load_weights` to write and read network weights and biases (`weight.txt`).
* **print_progress_bar**: display the progression

### 3. `training.c` (The Learning Module)
Implements the backpropagation algorithm and gradient descent optimization:
* **Backpropagation**: `backward_propagation` computing deltas and gradients layer by layer.
* **Training Loop**: `network_training` updating weights and biases based on the learning rate.
* **Main Entry Point (`main`)**: Trains the network on the XNOR dataset and saves the resulting weights.

### 4. `inference.c` (The Prediction Module)
Handles model evaluation independently of the training phase:
* **Single Prediction**: `network_predict_single` to load a trained model and evaluate inputs.
* **Main Entry Point (`main`)**: Loads `weights.txt` and runs inference tests on sample data.

---

## Compilation and Execution

### Training Phase
To train the neural network on the logical function and generate the weight file:
```bash
gcc training.c tools.c -o training -lm
./training
```
### Inference Phase
To train the neural network on the logical function and generate the weight file:
```bash
gcc inference.c tools.c -o inference -lm
./inference
```