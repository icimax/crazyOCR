#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "neural.h"
#include <time.h>

float sigmoidf(float x)
{
    return 1.f / (1.f + expf(-x));
}

float rand_float(void)
{
    return ((float)rand() / (float)RAND_MAX) * 4.0f - 2.0f;
}

int predict(float y)
{
    return (y >= 0.5) ? 1 : 0;
}

struct network* create_network(int *height, int l_Size, int i_Size)
{
    struct network *net = malloc(sizeof(struct network));
    net->size = l_Size;
    net->layers = malloc(sizeof(struct layer) * l_Size);

    struct layer *cur;
    for (int i = 0; i < l_Size; i++)
    {
        cur = &net->layers[i];
        cur->size = height[i];
        cur->neurons = malloc(sizeof(struct neuron) * height[i]);
        cur->outputs = malloc(sizeof(float) * height[i]);

        for (int j = 0; j < height[i]; j++)
        {
            struct neuron *n = &cur->neurons[j];
            
            if (i==0)
                n->num = i_Size;
            else
                n->num = height[i-1];

            n->w = malloc(sizeof(float)*n->num);
            n->dw = malloc(sizeof(float)*n->num);
            for (int k = 0; k < n->num; k++)
            {
                n->w[k]=rand_float();
                n->dw[k]=0;
            }
            n->b = rand_float();
            n->db = 0;
        }
    }
    return net;
}

void layer_forward(struct layer *l, const float *inputs)
{
    for (int i = 0; i < l->size; i++)
    {
        struct neuron n = l->neurons[i];
        float y = 0;
        for (int j = 0; j < n.num; j++)
        {
            y += inputs[j] * n.w[j];
        }
        l->outputs[i] = sigmoidf(y + n.b);
    }
}

float* network_forward(struct network *net, const float *inputs)
{
    const float *current_inputs = inputs;

    for (int i = 0; i < net->size; i++)
    {
        struct layer *layer = &net->layers[i];
        layer_forward(layer, current_inputs);
        current_inputs = layer->outputs;
    }
    
    return net->layers[net->size - 1].outputs;
}

void save_weights(struct network *net, const char *filename)
{
    FILE *f = fopen(filename, "w");
    if (!f) 
    {
        perror("Erreur lors de l'ouverture du fichier pour la sauvegarde");
        return;
    }

    fprintf(f, "%d\n", net->size);
    for (int i = 0; i < net->size; i++) 
        fprintf(f, "%d ", net->layers[i].size);
    fprintf(f, "\n");

    for (int i = 0; i < net->size; i++) 
    {
        struct layer *layer = &net->layers[i];
        for (int j = 0; j < layer->size; j++) 
        {
            struct neuron *n = &layer->neurons[j];
            fprintf(f, "%f\n", n->b);
            for (int k = 0; k < n->num; k++) 
                fprintf(f, "%f ", n->w[k]);
            fprintf(f, "\n");
        }
    }

    fclose(f);
}

struct network* load_weights(const char *filename, int i_Size)
{
    FILE *f = fopen(filename, "r");
    if (!f) {
        perror("Erreur lors de l'ouverture du fichier pour le chargement");
        return NULL;
    }

    int l_size;
    if (fscanf(f, "%d", &l_size) != 1) {
        fclose(f);
        return NULL;
    }

    int *height = malloc(sizeof(int) * l_size);
    for (int i = 0; i < l_size; i++) {
        fscanf(f, "%d", &height[i]);
    }

    struct network *net = malloc(sizeof(struct network));
    net->size = l_size;
    net->layers = malloc(sizeof(struct layer) * l_size);

    for (int i = 0; i < l_size; i++) {
        struct layer *cur = &net->layers[i];
        cur->size = height[i];
        cur->neurons = malloc(sizeof(struct neuron) * height[i]);
        cur->outputs = malloc(sizeof(float) * height[i]);

        for (int j = 0; j < height[i]; j++) {
            struct neuron *n = &cur->neurons[j];
            n->num = (i == 0) ? i_Size : height[i - 1];

            n->w = malloc(sizeof(float) * n->num);
            n->dw = malloc(sizeof(float) * n->num);

            fscanf(f, "%f", &n->b);
            n->db = 0;
            for (int k = 0; k < n->num; k++) {
                fscanf(f, "%f", &n->w[k]);
                n->dw[k] = 0;
            }
        }
    }

    free(height);
    fclose(f);
    return net;
}

void print_progress(int current, int total, time_t start_time) {
    int bar_width = 40;
    int filled = (current * bar_width) / total;

    time_t current_time = time(NULL);
    int elapsed = (int)difftime(current_time, start_time);

    printf("\rtraining : [");
    for (int i = 0; i < bar_width; i++) {
        if (i < filled) {
            printf("#");
        } else {
            printf(" ");
        }
    }
    printf("]  %3ds", elapsed);
    fflush(stdout);
}