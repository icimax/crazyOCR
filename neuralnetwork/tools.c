#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>
#include "neural.h"

float sigmoidf(float x)
{
    return 1.0f / (1.0f + expf(-x));
}

float rand_float(void)
{
    return (((float)rand() / (float)RAND_MAX) - 0.5f) * 0.1f;
}

float relu(float x)
{
    return x > 0.0f ? x : 0.0f;
}

float relu_derivative(float x)
{
    return x > 0.0f ? 1.0f : 0.0f;
}

int argmax(float *array, int size)
{
    int max_index = 0;
    float max_value = array[0];
    for (int i = 1; i < size; i++)
    {
        if (array[i] > max_value)
        {
            max_value = array[i];
            max_index = i;
        }
    }
    return max_index;
}

float rand_he_uniform(int n)
{
    if (n <= 0)
        return 0.0f;

    float limit = sqrtf(6.0f / (float)n);
    float r = (float)rand() / (float)RAND_MAX;

    return -limit + r * (2.0f * limit);
}

struct network* create_network(int *height, int l_Size, int i_Size)
{
    if (!height || l_Size <= 0 || i_Size <= 0)
        return NULL;

    struct network *net = malloc(sizeof(struct network));
    if (!net)
        return NULL;

    net->size = l_Size;
    net->layers = malloc(sizeof(struct layer) * (size_t)l_Size);
    if (!net->layers)
    {
        free(net);
        return NULL;
    }

    for (int i = 0; i < l_Size; i++)
    {
        struct layer *cur = &net->layers[i];
        cur->size = height[i];
        cur->neurons = malloc(sizeof(struct neuron) * (size_t)height[i]);
        cur->outputs = calloc((size_t)height[i], sizeof(float));
        if (!cur->neurons || !cur->outputs)
        {
            free(cur->neurons);
            free(cur->outputs);
            free(net->layers);
            free(net);
            return NULL;
        }

        for (int j = 0; j < height[i]; j++)
        {
            struct neuron *n = &cur->neurons[j];
            n->num = (i == 0) ? i_Size : height[i - 1];

            n->w = malloc(sizeof(float) * (size_t)n->num);
            n->dw = calloc((size_t)n->num, sizeof(float));
            if (!n->w || !n->dw)
            {
                free(n->w);
                free(n->dw);
                free(cur->neurons);
                free(cur->outputs);
                free(net->layers);
                free(net);
                return NULL;
            }

            for (int k = 0; k < n->num; k++)
                n->w[k] = rand_he_uniform(n->num);

            n->b = 0.0f;
            n->db = 0.0f;
        }
    }
    return net;
}

void softmax(const float *logits, float *outputs, int size)
{
    float max_val = logits[0];
    for (int i = 1; i < size; i++)
    {
        if (logits[i] > max_val)
            max_val = logits[i];
    }

    float sum = 0.0f;
    for (int i = 0; i < size; i++)
    {
        outputs[i] = expf(logits[i] - max_val);
        sum += outputs[i];
    }

    if (sum > 0.0f)
    {
        for (int i = 0; i < size; i++)
            outputs[i] /= sum;
    }
}

void layer_forward(struct layer *l, const float *inputs, int is_output_layer)
{
    if (is_output_layer)
    {
        float *logits = malloc(sizeof(float) * (size_t)l->size);
        if (!logits)
            return;

        for (int i = 0; i < l->size; i++)
        {
            struct neuron *n = &l->neurons[i];
            float y = n->b;
            for (int j = 0; j < n->num; j++)
                y += inputs[j] * n->w[j];
            logits[i] = y;
        }

        softmax(logits, l->outputs, l->size);
        free(logits);
    }
    else
    {
        for (int i = 0; i < l->size; i++)
        {
            struct neuron *n = &l->neurons[i];
            float y = n->b;
            for (int j = 0; j < n->num; j++)
                y += inputs[j] * n->w[j];
            l->outputs[i] = relu(y);
        }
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
    if (!f)
    {
        perror("Erreur lors de l'ouverture du fichier pour le chargement");
        return NULL;
    }

    int l_size;
    if (fscanf(f, "%d", &l_size) != 1 || l_size <= 0)
    {
        fclose(f);
        return NULL;
    }

    int *height = malloc(sizeof(int) * (size_t)l_size);
    if (!height)
    {
        fclose(f);
        return NULL;
    }

    for (int i = 0; i < l_size; i++)
    {
        if (fscanf(f, "%d", &height[i]) != 1 || height[i] <= 0)
        {
            free(height);
            fclose(f);
            return NULL;
        }
    }

    struct network *net = malloc(sizeof(struct network));
    if (!net)
    {
        free(height);
        fclose(f);
        return NULL;
    }
    net->size = l_size;
    net->layers = calloc((size_t)l_size, sizeof(struct layer));
    if (!net->layers)
    {
        free(net);
        free(height);
        fclose(f);
        return NULL;
    }

    for (int i = 0; i < l_size; i++)
    {
        struct layer *cur = &net->layers[i];
        cur->size = height[i];
        cur->neurons = calloc((size_t)height[i], sizeof(struct neuron));
        cur->outputs = calloc((size_t)height[i], sizeof(float));
        if (!cur->neurons || !cur->outputs)
        {
            free(height);
            fclose(f);
            return NULL;
        }

        for (int j = 0; j < height[i]; j++)
        {
            struct neuron *n = &cur->neurons[j];
            n->num = (i == 0) ? i_Size : height[i - 1];

            n->w = malloc(sizeof(float) * (size_t)n->num);
            n->dw = calloc((size_t)n->num, sizeof(float));
            if (!n->w || !n->dw)
            {
                free(height);
                fclose(f);
                return NULL;
            }

            if (fscanf(f, "%f", &n->b) != 1)
            {
                free(height);
                fclose(f);
                return NULL;
            }
            n->db = 0.0f;
            for (int k = 0; k < n->num; k++)
            {
                if (fscanf(f, "%f", &n->w[k]) != 1)
                {
                    free(height);
                    fclose(f);
                    return NULL;
                }
            }
        }
    }

    free(height);
    fclose(f);
    return net;
}

void print_progress(int current, int total, time_t start_time)
{
    int bar_width = 70;
    int filled = (total > 0) ? (current * bar_width) / total : 0;

    time_t current_time = time(NULL);
    int elapsed = (int)difftime(current_time, start_time);

    printf("\rtraining : [");
    for (int i = 0; i < bar_width; i++)
    {
        if (i < filled)
            printf("#");
        else
            printf(" ");
    }
    printf("]  %3ds", elapsed);
    fflush(stdout);
}

float *load_image_as_inputs(const char *filepath)
{
    FILE *f = fopen(filepath, "rb");
    if (!f)
    {
        fprintf(stderr, "Erreur ouverture fichier %s\n", filepath);
        return NULL;
    }

    unsigned char header[54];
    if (fread(header, 1, 54, f) != 54)
    {
        fclose(f);
        return NULL;
    }

    if (header[0] != 'B' || header[1] != 'M')
    {
        fprintf(stderr, "Erreur : pas un fichier BMP valide (%s)\n", filepath);
        fclose(f);
        return NULL;
    }

    unsigned int data_offset = (unsigned int)header[10] |
                               ((unsigned int)header[11] << 8) |
                               ((unsigned int)header[12] << 16) |
                               ((unsigned int)header[13] << 24);
    int width = (int)((uint32_t)header[18] |
                      ((uint32_t)header[19] << 8) |
                      ((uint32_t)header[20] << 16) |
                      ((uint32_t)header[21] << 24));
    int height = (int)((uint32_t)header[22] |
                       ((uint32_t)header[23] << 8) |
                       ((uint32_t)header[24] << 16) |
                       ((uint32_t)header[25] << 24));
    unsigned short bpp = (unsigned short)(header[28] | (header[29] << 8));

    int abs_height = (height < 0) ? -height : height;
    if (width != 28 || abs_height != 28)
    {
        fprintf(stderr, "Erreur : l'image doit être en 28x28 (trouvé: %dx%d)\n", width, height);
        fclose(f);
        return NULL;
    }

    if (bpp != 8)
    {
        fprintf(stderr, "Erreur : BMP 8 bits attendu (trouvé: %u bpp)\n", bpp);
        fclose(f);
        return NULL;
    }

    if (fseek(f, (long)data_offset, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }

    int input_size = 28 * 28;
    float *inputs = malloc((size_t)input_size * sizeof(float));
    if (!inputs)
    {
        fclose(f);
        return NULL;
    }

    int row_bytes = width;
    int padding = (4 - (row_bytes % 4)) % 4;
    int is_top_down = (height < 0);

    for (int row = 0; row < 28; row++)
    {
        int y = is_top_down ? row : (27 - row);
        for (int x = 0; x < 28; x++)
        {
            unsigned char pixel;
            if (fread(&pixel, 1, 1, f) != 1)
            {
                free(inputs);
                fclose(f);
                return NULL;
            }

            int index = y * 28 + x;
            inputs[index] = 1.0f - ((float)pixel / 255.0f);
        }
        if (padding > 0 && fseek(f, padding, SEEK_CUR) != 0)
        {
            free(inputs);
            fclose(f);
            return NULL;
        }
    }

    fclose(f);
    return inputs;
}