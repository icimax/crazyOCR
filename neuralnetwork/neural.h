#ifndef NEURAL_H
#define NEURAL_H

#include <stdio.h>
#include <time.h>

struct neuron {
    int num;
    float *w;    // board of weights
    float b;     // biais
    float *dw;   // board of gradients of weights
    float db;    // Gradient of biais
    float delta; // delta error
};

struct layer {
    int size; // number of neuron per layer
    struct neuron *neurons;
    float *outputs; // board output of neuron
};

struct network {
    int size;             // number of layers
    struct layer *layers; // board of layers
};

float sigmoidf(float x);
float rand_float(void);
float relu(float x);
float relu_derivative(float x);
void softmax(const float *logits, float *outputs, int size);
int argmax(float *array, int size);
void layer_forward(struct layer *l, const float *inputs, int is_output_layer);
float *network_forward(struct network *net, const float *inputs);
void backward_propagation(struct network *net, float *expected);
struct network *create_network(int *height, int l_Size, int i_Size);
void network_training(struct network *net, float *inputs, float *expected,
                      float learning_rate);
void save_weights(struct network *net, const char *filename);
int network_predict(struct network *net, const float *inputs,
                    float *out_raw_value);
struct network *load_weights(const char *filename, int i_Size);
void print_progress(int current, int total, time_t start_time);
float *load_image_as_inputs(const char *filepath);
char inference(int argc, char **argv);
char inference_path(const char *path);
int train_network(const char *dataset_dir, const char *weights_path, int epochs,
                  float *accuracy);
float rand_he_uniform(int n);
#endif
