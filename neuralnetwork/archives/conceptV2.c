#include "concept.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

float sigmoidf(float x) {
    return 1.f / (1.f + expf(-x));
}

void layer_forward(struct layer *l, const float *inputs) {
    for (int i = 0; i < l->size; i++) {
        struct neuron n = l->neurons[i];
        float y = 0;
        for (int j = 0; j < n.num; j++) {
            y += inputs[j] * n.w[j];
        }
        l->outputs[i] = sigmoidf(y + n.b);
    }
}

float *network_forward(struct network *net, const float *inputs) {
    const float *current_inputs = inputs;

    for (int i = 0; i < net->size; i++) {
        struct layer *layer = &net->layers[i];
        layer_forward(layer, current_inputs);
        current_inputs = layer->outputs;
    }

    return net->layers[net->size - 1].outputs;
}

void backward_propagation(struct network *net,
                          float *expected) { // 1. parcours par couche
    for (int i = net->size - 1; i > 0; i--) {
        struct layer *current_layer = &net->layers[i];
        struct layer *prev_layer = &net->layers[i - 1];
        // 2. parcours par neuronnes
        for (int j = 0; j < current_layer->size; j++) {
            struct neuron *curr_neuron = &current_layer->neurons[j];
            float a = current_layer->outputs[j];
            float delta = 0.0f;

            if (i == net->size - 1) {
                float prediction = a;
                float target = expected[0];
                delta = (prediction - target) * a *
                        (1.0f - a); // (prédiction - attendu) * dérivée_sigmoïde
            } else {
                float error_sum = 0.0f;
                struct layer *next_layer =
                    &net->layers[i + 1]; // SUM (delta_suivant * poids) *
                                         // dérivée_sigmoïde

                for (int k = 0; k < next_layer->size; k++) {
                    error_sum += next_layer->neurons[k].delta *
                                 next_layer->neurons[k].w[j];
                }

                delta = error_sum * a * (1.0f - a);
            }

            curr_neuron->delta = delta;

            // 3. Calcul des gradients dw db
            for (int k = 0; k < prev_layer->size; k++) {
                curr_neuron->dw[k] =
                    delta * prev_layer->outputs[k]; // dw = delta * entrée
            }
            curr_neuron->db = delta; // db = delta
        }
    }
}

float rand_float(void) {
    return ((float)rand() / (float)RAND_MAX) * 4.0f - 2.0f;
}

struct network *create_network(int *height, int l_Size, int i_Size) {
    struct network *net = malloc(sizeof(struct network));
    net->size = l_Size;
    net->layers = malloc(sizeof(struct layer) * l_Size);

    struct layer *cur;
    for (int i = 0; i < l_Size; i++) {
        cur = &net->layers[i];
        cur->size = height[i];
        cur->neurons = malloc(sizeof(struct neuron) * height[i]);
        cur->outputs = malloc(sizeof(float) * height[i]);

        for (int j = 0; j < height[i]; j++) {
            struct neuron *n = &cur->neurons[j];

            if (i == 0)
                n->num = i_Size;
            else
                n->num = height[i - 1];

            n->w = malloc(sizeof(float) * n->num);
            n->dw = malloc(sizeof(float) * n->num);
            for (int k = 0; k < n->num; k++) {
                n->w[k] = rand_float();
                n->dw[k] = 0;
            }
            n->b = rand_float();
            n->db = 0;
        }
    }
    return net;
}

void network_train_sample(struct network *net, float *inputs, float *expected,
                          float learning_rate) {
    network_forward(net, inputs); // Prédiction

    backward_propagation(net, expected); // Correction

    for (int i = 1; i < net->size; i++) { // Dsescente de gradient
        struct layer *current_layer = &net->layers[i];
        struct layer *prev_layer = &net->layers[i - 1];

        for (int j = 0; j < current_layer->size; j++) {
            struct neuron *n = &current_layer->neurons[j];

            for (int k = 0; k < prev_layer->size; k++) { // update des poids
                n->w[k] -= learning_rate * n->dw[k];
            }

            n->b -= learning_rate * n->db; // update du poids
        }
    }
}

int predict(float y) {
    return (y >= 0.5) ? 1 : 0;
}

typedef float sample[3];

sample xor_train[] = {{0, 0, 0}, {1, 0, 1}, {0, 1, 1}, {1, 1, 0}};

sample xnor_train[] = {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {1, 1, 1}};

sample *train = xnor_train;
size_t train_count = 4;

int main(void) {
    srand(time(NULL));

    int height[] = {3, 1};
    struct network *net = create_network(height, 2, 2);

    float learning_rate = 3.25f;
    int epochs = 10000000;

    // --- 1. PHASE D'ENTRAÎNEMENT ---
    printf("Entraînement du réseau en cours...\n");
    for (int epoch = 0; epoch < epochs; epoch++) {
        size_t idx = rand() % train_count;

        float inputs[2] = {train[idx][0], train[idx][1]};
        float expected = train[idx][2];

        network_train_sample(net, inputs, &expected, learning_rate);
    }
    printf("Entraînement terminé !\n\n");

    // --- 2. PHASE DE TEST (Vérification) ---
    printf("Résultats après apprentissage :\n");
    for (size_t i = 0; i < train_count; i++) {
        float inputs[2] = {train[i][0], train[i][1]};
        float expected = train[i][2];

        float *outputs = network_forward(net, inputs);

        printf("Entrées: [%.0f, %.0f] | Attendu: %.0f | Prédiction: %.4f | "
               "Estimation %d\n",
               inputs[0], inputs[1], expected, outputs[0], predict(outputs[0]));
    }

    return 0;
}