#include <stdio.h>
#include <stdlib.h>
#include "neural.h"

#define INPUT_SIZE (28 * 28)
#define NUM_CLASSES 26

void image_to_inputs(const unsigned char *gray_resized, float *inputs)
{
    for (int i = 0; i < INPUT_SIZE; i++)
        inputs[i] = (float)gray_resized[i] / 255.0f;
}

char inference(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <image_28x28.bmp>\n", argv[0]);
        return 1;
    }

    struct network *net = load_weights("weight.txt", INPUT_SIZE);
    if (!net) {
        fprintf(stderr, "Impossible de charger le modèle (weight.txt).\n");
        return 1;
    }

    float *inputs = load_image_as_inputs(argv[1]);
    if (!inputs) {
        fprintf(stderr, "Impossible de charger l'image : %s\n", argv[1]);
        return 1;
    }

    float *outputs = network_forward(net, inputs);
    int output_size = net->layers[net->size - 1].size;
    int predicted_class = argmax(outputs, output_size);
    char predicted_upper = (predicted_class >= 0 && predicted_class < NUM_CLASSES)
                           ? (char)('A' + predicted_class) : '\0';
    char predicted_lower = (predicted_class >= 0 && predicted_class < NUM_CLASSES)
                           ? (char)('a' + predicted_class) : '?';

    printf("Image: %s | Classe: %d (%c / %c) | Score: %.4f\n",
           argv[1], predicted_class,
           predicted_upper ? predicted_upper : '?',
           predicted_lower,
           (predicted_class >= 0 && predicted_class < output_size) ? outputs[predicted_class] : 0.0f);

    free(inputs);
    return predicted_upper;
}