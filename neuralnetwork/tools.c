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
    return (((float)rand() / (float)RAND_MAX) - 0.5f) * 0.1f;
}

float relu(float x) {
    return x > 0.0f ? x : 0.0f;
}

float relu_derivative(float x) {
    return x > 0.0f ? 1.0f : 0.0f;
}

int argmax(float *array, int size) {
    int max_index = 0;
    float max_value = array[0];
    for (int i = 1; i < size; i++) {
        if (array[i] > max_value) {
            max_value = array[i];
            max_index = i;
        }
    }
    return max_index;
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

void layer_forward(struct layer *l, const float *inputs, int is_output_layer)
{
    for (int i = 0; i < l->size; i++)
    {
        struct neuron n = l->neurons[i];
        float y = 0;
        for (int j = 0; j < n.num; j++)
        {
            y += inputs[j] * n.w[j];
        }
        if (is_output_layer)
            l->outputs[i] = sigmoidf(y + n.b);
        else
            l->outputs[i] = relu(y + n.b);
    }
}

float* network_forward(struct network *net, const float *inputs)
{
    const float *current_inputs = inputs;

    for (int i = 0; i < net->size; i++)
    {
        struct layer *layer = &net->layers[i];
        int is_output = (i == net->size - 1);
        
        layer_forward(layer, current_inputs, is_output);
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
    int bar_width = 70;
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

float *load_image_as_inputs(const char *filepath) {
    FILE *f = fopen(filepath, "rb");
    if (!f) {
        fprintf(stderr, "Erreur ouverture fichier %s\n", filepath);
        return NULL;
    }

    unsigned char header[54];
    if (fread(header, 1, 54, f) != 54) {
        fclose(f);
        return NULL;
    }

    if (header[0] != 'B' || header[1] != 'M')
    {
        fprintf(stderr, "Erreur : pas un fichier BMP valide (%s)\n", filepath);
        fclose(f);
        return NULL;
    }

    unsigned int data_offset = *(unsigned int*)&header[10];
    int width = *(int*)&header[18];
    int height = *(int*)&header[22];
    int bpp = *(short*)&header[28];

    if (width != 32 || height != 32)
    {
        fprintf(stderr, "Erreur : l'image doit être en 32x32 (trouvé: %dx%d)\n", width, height);
        fclose(f);
        return NULL;
    }

    fseek(f, data_offset, SEEK_SET);

    int input_size = 32 * 32;
    float *inputs = malloc(input_size * sizeof(float));
    if (!inputs) 
    {
        fclose(f);
        return NULL;
    }

    for (int y = height - 1; y >= 0; y--) 
    {
        for (int x = 0; x < width; x++)
        {
            unsigned char pixel;
            if (fread(&pixel, 1, 1, f) != 1) {
                free(inputs);
                fclose(f);
                return NULL;
            }

            int index = y * width + x;
            inputs[index] = (float)pixel / 255.0f;
        }
    }

    fclose(f);
    return inputs;
}