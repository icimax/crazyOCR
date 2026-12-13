struct neuron {
    int num;
    float *w;    // Tableau dynamique des poids
    float b;     // Biais
    float *dw;   // Tableau dynamique des gradients des poids
    float db;    // Gradient du biais
    float delta; // erreur back propagation
};

struct layer {
    int size;
    struct neuron *neurons;
    float *outputs;
};

struct network {
    int size; // Le nombre total de couches (ex: 1 couche cachée + 1 couche de
              // sortie = 2)
    struct layer *layers; // Un tableau dynamique de couches
};

float sigmoidf(float x);
void layer_forward(struct layer *l, const float *inputs);
float *network_forward(struct network *net, const float *inputs);
void backward_propagation(struct network *net, float *expected);
float rand_float(void);
struct network *create_network(int *height, int l_Size, int i_Size);
void network_train_sample(struct network *net, float *inputs, float *expected,
                          float learning_rate);
int main(void);
