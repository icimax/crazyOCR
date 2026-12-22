#include "neural.h"
#include <stdio.h>
#include <stdlib.h>

int network_predict(struct network *net, const float *inputs,
                    float *out_raw_value) {
    float *outputs = network_forward(net, inputs);

    if (out_raw_value != NULL) {
        *out_raw_value = outputs[0];
    }

    return predict(outputs[0]);
}

int main(void) {
    struct network *net = load_weights("weight.txt", 2);
    if (!net) {
        fprintf(stderr, "Impossible de charger le modèle.\n");
        return 1;
    }

    float test_input[2] = {1.0f, 0.0f};
    float raw_output = 0.0f;
    int prediction = network_predict(net, test_input, &raw_output);

    printf("Entrées: [1.0, 0.0] | Valeur brute: %.4f | Prédiction: %d\n",
           raw_output, prediction);

    return 0;
}