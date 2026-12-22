#include "neural.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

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

void network_training(struct network *net, float *inputs, float *expected,
                      float learning_rate) {
    network_forward(net, inputs); // Prédiction

    backward_propagation(net, expected); // Correction

    for (int i = 1; i < net->size; i++) { // Descente de gradient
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

typedef float sample[3];

sample xnor_train[] = {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {1, 1, 1}};

sample *train = xnor_train;
size_t train_count = 4;

int main(void) {
    srand(time(NULL));

    int height[] = {3, 1};
    struct network *net = create_network(height, 2, 2);

    float learning_rate = 3.25f;
    int epochs = 10000000;

    printf("\n");
    time_t start_time = time(NULL);
    int update_interval = epochs / 100;
    for (int epoch = 0; epoch < epochs; epoch++) {
        size_t idx = rand() % train_count;

        float inputs[2] = {train[idx][0], train[idx][1]};
        float expected = train[idx][2];

        network_training(net, inputs, &expected, learning_rate);
        if (epoch % update_interval == 0) {
            print_progress(epoch, epochs, start_time);
        }
    }
    printf("\nDone !\n\n");

    save_weights(net, "weight.txt");

    printf("Results :\n");
    for (size_t i = 0; i < train_count; i++) {
        float inputs[2] = {train[i][0], train[i][1]};
        float expected = train[i][2];

        float *outputs = network_forward(net, inputs);

        printf("Inputs: [%.0f, %.0f] | Expected: %.0f | Prediction: %.4f | "
               "Estimated %d\n",
               inputs[0], inputs[1], expected, outputs[0], predict(outputs[0]));
    }

    return 0;
}