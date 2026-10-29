#include <stdio.h>
#include <stdlib.h>
#include "neural.h"
#include <time.h>

void backward_propagation(struct network *net, float *expected) 
{    // 1. parcours par couche
    for (int i = net->size - 1; i > 0; i--) 
    {
        struct layer *current_layer = &net->layers[i];
        struct layer *prev_layer = &net->layers[i - 1];
        // 2. parcours par neuronnes
        for (int j = 0; j < current_layer->size; j++) 
        {
            struct neuron *curr_neuron = &current_layer->neurons[j];
            float a = current_layer->outputs[j];
            float delta = 0.0f;

            if (i == net->size - 1) 
            {
                float prediction = a; 
                float target = expected[j]; 
                delta = (prediction - target) * a * (1.0f - a); // (prédiction - attendu) * dérivée_sigmoïde
            } else { //relu derivate
                float error_sum = 0.0f;
                struct layer *next_layer = &net->layers[i + 1]; 
                
                for (int k = 0; k < next_layer->size; k++)
                    error_sum += next_layer->neurons[k].delta * next_layer->neurons[k].w[j];
                
                delta = error_sum * relu_derivative(a); 
            }

            curr_neuron->delta = delta;

            // 3. Calcul des gradients dw db
            for (int k = 0; k < prev_layer->size; k++)
                curr_neuron->dw[k] = delta * prev_layer->outputs[k]; // dw = delta * entrée 

            curr_neuron->db = delta;  // db = delta
        }
    }
}

void network_training(struct network *net, float *inputs, float *expected, float learning_rate)
{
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

int main(void)
{
    srand(time(NULL));

    int height[] = {192, 26}; 
    int num_layers = 2;
    int input_size = 32 * 32;
    struct network *net = create_network(height, num_layers, input_size);

    float learning_rate = 0.02f;
    int epochs = 2000;
    
    const char *dataset_names[] = {"dataset_clean", "dataset_bruite", "dataset_variations"};
    const char *prefixes[] = {"clean", "bruit", "var"};
    int num_datasets = 3;

    printf("=== CrazyOCR Neural Network Training (Multi-Dataset) ===\n");
    time_t start_time = time(NULL);
    
    for (int epoch = 0; epoch < epochs; epoch++) 
    {        
        // Mélange des lettres avec Fisher-Yates
        int indices[26];
        for (int i = 0; i < 26; i++) indices[i] = i;

        for (int i = 25; i > 0; i--) {
            int j = rand() % (i + 1);
            int temp = indices[i];
            indices[i] = indices[j];
            indices[j] = temp;
        }

        // Entraînement sur les lettres mélangées
        for (int idx = 0; idx < 26; idx++) 
        {
            int l = indices[idx];
            char current_letter = 'A' + l;

            float expected[26];
            for (int i = 0; i < 26; i++) {
                expected[i] = 0.0f;
            }
            expected[l] = 1.0f;

            // Boucle sur les 3 datasets (clean, bruite, variations)
            for (int d = 0; d < num_datasets; d++) {
                for (int img_idx = 0; img_idx < 6; img_idx++) 
                {
                    char filepath[256];
                    snprintf(filepath, sizeof(filepath), "data/%s/%c/%s_%03d.bmp", 
                             dataset_names[d], current_letter, prefixes[d], img_idx);

                    float *inputs = load_image_as_inputs(filepath);
                    if (!inputs) 
                        continue;
                        
                    network_training(net, inputs, expected, learning_rate);

                    free(inputs);
                }
            }
        }
        print_progress(epoch, epochs, start_time);        
    }

    printf("\nDone !\n\n");

    save_weights(net, "weight.txt");

    printf("Results :\n");
    for (int d = 0; d < num_datasets; d++) {
        printf("\n=== Évaluation sur : %s ===\n", dataset_names[d]);
        int success_count = 0;
        int total_count = 0;

        for (int l = 0; l < 26; l++) {
            char target_letter = 'A' + l;
            char filepath[256];
            
            snprintf(filepath, sizeof(filepath), "data/%s/%c/%s_000.bmp", 
                     dataset_names[d], target_letter, prefixes[d]);

            float *inputs = load_image_as_inputs(filepath);
            if (!inputs)
                continue;

            float *outputs = network_forward(net, inputs);

            int predicted_class = argmax(outputs, 26);
            char predicted_letter = 'A' + predicted_class;

            total_count++;
            const char *icon = (predicted_letter == target_letter) ? "✔" : "X";
            if (predicted_letter == target_letter) {
                success_count++;
            }

            printf("Image: %s | Attendu: %c | Prédit: %c (confiance: %.2f%%) %s\n", 
                   filepath, target_letter, predicted_letter, outputs[predicted_class] * 100.0f, icon);

            free(inputs);
        }
        printf("Score pour %s : %d / %d (%.2f%%)\n", 
               dataset_names[d], success_count, total_count, (float)success_count / total_count * 100.0f);
    }

    return 0;
}