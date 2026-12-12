#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "neural.h"

#define IMG_SIZE (28 * 28)
#define NUM_CLASSES 26
#define MAX_SAMPLES 108011

struct sample {
    float *inputs;
    int class_idx;
};

void backward_propagation(struct network *net, float *expected)
{
    for (int i = net->size - 1; i > 0; i--)
    {
        struct layer *current_layer = &net->layers[i];
        struct layer *prev_layer = &net->layers[i - 1];

        for (int j = 0; j < current_layer->size; j++)
        {
            struct neuron *curr_neuron = &current_layer->neurons[j];
            float a = current_layer->outputs[j];
            float delta = 0.0f;

            if (i == net->size - 1)
            {
                /* SoftMax + Cross-Entropy : dL/dz_j = a_j - expected_j */
                delta = a - expected[j];
            }
            else
            {
                float error_sum = 0.0f;
                struct layer *next_layer = &net->layers[i + 1];

                for (int k = 0; k < next_layer->size; k++)
                    error_sum += next_layer->neurons[k].delta * next_layer->neurons[k].w[j];

                delta = error_sum * relu_derivative(a);
            }

            curr_neuron->delta = delta;

            for (int k = 0; k < prev_layer->size; k++)
                curr_neuron->dw[k] = delta * prev_layer->outputs[k];

            curr_neuron->db = delta;
        }
    }
}

void network_training(struct network *net, float *inputs, float *expected, float learning_rate)
{
    network_forward(net, inputs);
    backward_propagation(net, expected);

    for (int i = 1; i < net->size; i++)
    {
        struct layer *current_layer = &net->layers[i];
        struct layer *prev_layer = &net->layers[i - 1];

        for (int j = 0; j < current_layer->size; j++)
        {
            struct neuron *n = &current_layer->neurons[j];

            for (int k = 0; k < prev_layer->size; k++)
                n->w[k] -= learning_rate * n->dw[k];

            n->b -= learning_rate * n->db;
        }
    }
}

static void shuffle_samples(struct sample *samples, int count)
{
    for (int i = count - 1; i > 0; i--)
    {
        int j = rand() % (i + 1);
        struct sample tmp = samples[i];
        samples[i] = samples[j];
        samples[j] = tmp;
    }
}

static void add_pattern_samples(struct sample *samples, int *sample_count,
                                const char *dataset_dir, char letter_dir,
                                int class_idx, const char *pattern, int count)
{
    for (int img_idx = 0; img_idx < count; img_idx++)
    {
        if (*sample_count >= MAX_SAMPLES)
            break;

        char filepath[256];
        snprintf(filepath, sizeof(filepath), pattern, dataset_dir, letter_dir, img_idx);

        float *inputs = load_image_as_inputs(filepath);
        if (!inputs)
            continue;

        samples[*sample_count].inputs = inputs;
        samples[*sample_count].class_idx = class_idx;
        (*sample_count)++;
    }
}

static float compute_decayed_lr(float lr_init, float lr_min, int epoch, int total_epochs)
{
    if (total_epochs <= 1)
        return lr_init;

    float progress = (float)epoch / (float)(total_epochs - 1);
    float decay = powf(lr_min / lr_init, progress);
    return lr_init * decay;
}

static void free_samples(struct sample *samples, int count)
{
    for (int i = 0; i < count; i++)
        free(samples[i].inputs);
}

static float *create_shifted_inputs(const float *src, int dx, int dy)
{
    float *dst = calloc(28*28, sizeof(float));
    if (!dst)
        return NULL;
    for (int y = 0; y < 28; y++)
    {
        for (int x = 0; x < 28; x++)
        {
            int nx = x + dx;
            int ny = y + dy;
            if (nx >= 0 && nx < 28 && ny >= 0 && ny < 28)
                dst[ny * 28 + nx] = src[y * 28 + x];
        }
    }
    return dst;
}

static void load_extracted_samples(struct sample *samples, int *sample_count, const char *dataset_dir, int max_limit_per_letter)
{
    for (int l = 0; l < 26; l++)
    {
        char letter = 'a' + l;
        for (int img_idx = 1; img_idx <= max_limit_per_letter; img_idx++)
        {
            if (*sample_count >= MAX_SAMPLES)
                break;

            char filepath[256];
            snprintf(filepath, sizeof(filepath), "%s/%c_%04d.bmp", dataset_dir, letter, img_idx);

            FILE *f = fopen(filepath, "rb"); 
            if (!f)
                break; 
            fclose(f);

            float *inputs = load_image_as_inputs(filepath);
            if (!inputs)
                continue;

            samples[*sample_count].inputs = inputs;
            samples[*sample_count].class_idx = l;
            (*sample_count)++;
/*
            if (*sample_count < MAX_SAMPLES) 
            { 
                samples[*sample_count].inputs = create_shifted_inputs(inputs, 1, 0); 
                samples[*sample_count].class_idx = l; 
                (*sample_count)++; 
            }

            if (*sample_count < MAX_SAMPLES) 
            {
                samples[*sample_count].inputs = create_shifted_inputs(inputs, -1, 0); 
                samples[*sample_count].class_idx = l; 
                (*sample_count)++;
            }

            if (*sample_count < MAX_SAMPLES) 
            {
                samples[*sample_count].inputs = create_shifted_inputs(inputs, 0, 1); 
                samples[*sample_count].class_idx = l; 
                (*sample_count)++;
            }

            if (*sample_count < MAX_SAMPLES) 
            {
                samples[*sample_count].inputs = create_shifted_inputs(inputs, 0, -1); 
                samples[*sample_count].class_idx = l; 
                (*sample_count)++;
            }
*/
        }
    }
}

int train_network(const char *dataset_dir, const char *weights_path, int epochs, float *accuracy)
{
    srand((unsigned int)time(NULL));

    int height[] = {384, 26};
    int num_layers = 2;
    int input_size = IMG_SIZE;
    struct network *net = create_network(height, num_layers, input_size);

    float lr_init = 0.001f;
    float lr_min  = 0.0001f;
/*
    const char *dataset_names[] = {"dataset_clean", "dataset_bruite", "dataset_variations"};
    const char *maj_patterns[]  = {"data/%s/%c/clean_%03d.bmp", "data/%s/%c/bruit_%03d.bmp", "data/%s/%c/var_%03d.bmp"};
    const char *min_patterns[]  = {"data/%s/%c/min_clean_%03d.bmp", "data/%s/%c/min_bruit_%03d.bmp", "data/%s/%c/min_var_%03d.bmp"};
    const int counts_per_set[]  = {6, 20, 24};
    int num_datasets = 3;

    struct sample samples[MAX_SAMPLES];
    int sample_count = 0;

    for (int l = 0; l < 26; l++)
    {
        char current_letter = 'A' + l;
        for (int d = 0; d < num_datasets; d++)
        {
            int repeats = (d == 0) ? 2 : 1;
            for (int r = 0; r < repeats; r++)
            {
                add_pattern_samples(samples, &sample_count, dataset_names[d],
                                    current_letter, l, maj_patterns[d], counts_per_set[d]);
                add_pattern_samples(samples, &sample_count, dataset_names[d],
                                    current_letter, l, min_patterns[d], counts_per_set[d]);
            }
        }
    }*/

    struct sample *samples = malloc(sizeof(struct sample) * MAX_SAMPLES); 
    if (!samples) 
    { 
        fprintf(stderr, "Cannot allocate the training samples.\n");
        return -1;
    }
    int sample_count = 0;
    load_extracted_samples(samples, &sample_count, dataset_dir, 9999);

    if (sample_count == 0)
    {
        free(samples);
        return 0;
    }

    printf("=== CrazyOCR Training (%d images, lr %.4f -> %.4f) ===\n",
           sample_count, lr_init, lr_min);

    time_t start_time = time(NULL);

    float smooth_factor = 0.05f;

    for (int epoch = 0; epoch < epochs; epoch++)
    {
        float current_lr = compute_decayed_lr(lr_init, lr_min, epoch, epochs);
        shuffle_samples(samples, sample_count);


        for (int s = 0; s < sample_count; s++)
        {
            float expected[NUM_CLASSES];
            for (int c = 0; c < NUM_CLASSES; c++)
            {
                if (c == samples[s].class_idx)
                    expected[c] = 1.0f - smooth_factor;
                else
                    expected[c] = smooth_factor / (NUM_CLASSES - 1);
            }
            network_training(net, samples[s].inputs, expected, current_lr);
        }

        print_progress(epoch + 1, epochs, start_time);
    }

    printf("\nDone !\n\n");
    save_weights(net, weights_path);
/*
    printf("Results (toutes les variantes) :\n");
    for (int d = 0; d < num_datasets; d++)
    {
        int maj_ok = 0, maj_tot = 0;
        int min_ok = 0, min_tot = 0;

        printf("\n=== Évaluation sur : %s (%d variantes maj + %d variantes min par lettre) ===\n",
               dataset_names[d], counts_per_set[d], counts_per_set[d]);

        for (int l = 0; l < 26; l++)
        {
            char target_letter = 'A' + l;
            int l_maj_ok = 0, l_min_ok = 0;

            for (int img_idx = 0; img_idx < counts_per_set[d]; img_idx++)
            {
                char filepath[256];

                snprintf(filepath, sizeof(filepath), maj_patterns[d],
                         dataset_names[d], target_letter, img_idx);
                float *inputs = load_image_as_inputs(filepath);
                if (inputs)
                {
                    float *outputs = network_forward(net, inputs);
                    int predicted_class = argmax(outputs, NUM_CLASSES);
                    maj_tot++;
                    if (predicted_class == l)
                    {
                        maj_ok++;
                        l_maj_ok++;
                    }
                    free(inputs);
                }

                snprintf(filepath, sizeof(filepath), min_patterns[d],
                         dataset_names[d], target_letter, img_idx);
                inputs = load_image_as_inputs(filepath);
                if (inputs)
                {
                    float *outputs = network_forward(net, inputs);
                    int predicted_class = argmax(outputs, NUM_CLASSES);
                    min_tot++;
                    if (predicted_class == l)
                    {
                        min_ok++;
                        l_min_ok++;
                    }
                    free(inputs);
                }
            }

            printf("Lettre %c | Maj: %2d/%2d | Min: %2d/%2d\n",
                   target_letter, l_maj_ok, counts_per_set[d],
                   l_min_ok, counts_per_set[d]);
        }

        int total_ok = maj_ok + min_ok;
        int total_cnt = maj_tot + min_tot;
        if (total_cnt > 0)
        {
            printf("Score %s -> Maj: %d/%d (%.2f%%) | Min: %d/%d (%.2f%%) | Global: %d/%d (%.2f%%)\n",
                   dataset_names[d],
                   maj_ok, maj_tot, (float)maj_ok / maj_tot * 100.0f,
                   min_ok, min_tot, (float)min_ok / min_tot * 100.0f,
                   total_ok, total_cnt, (float)total_ok / total_cnt * 100.0f);
        }
    }
*/

    int ok = 0;
    for (int s = 0; s < sample_count; s++)
    {
        float *outputs = network_forward(net, samples[s].inputs);
        if (argmax(outputs, NUM_CLASSES) == samples[s].class_idx)
            ok++;
    }
    float percent = (float)ok / (float)sample_count * 100.0f;
    printf("Accuracy on the dataset: %d/%d (%.2f%%)\n", ok, sample_count,
           percent);

    if (accuracy)
        *accuracy = percent;

    free_samples(samples, sample_count);
    free(samples);
    return sample_count;
}
#ifdef TRAIN_STANDALONE
int main(void)
{
    float accuracy = 0.0f;
    int count = train_network("data/dataset_2", "weight.txt", 20, &accuracy);
    return count > 0 ? 0 : 1;
}
#endif

