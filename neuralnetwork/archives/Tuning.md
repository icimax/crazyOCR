# Rapport de Tuning et Correction : Du MLP brut à la convergence du XOR
Ce rapport retrace la phase d'optimisation mathématique et algorithmique menée après la mise en place de la structure multi-couche et de la rétropropagation, face aux comportements erratiques du réseau sur le problème du XOR.

## 1. Premier constat : Le piège de la porte OR

Avec une configuration de base (taux d'apprentissage standard, initialisation positive par défaut), le réseau produit des résultats quasi aléatoires, oscillant entre 0.24 et 0.84.

### Première tentative d'ajustement 
*Augmentation des époques (100 000) et du taux d'apprentissage (5.0f).*
```
float learning_rate = 5.0f;
int epochs = 100000;
```
### Résultat observé 
Le réseau parvient à apprendre 3 cas sur 4, mais échoue systématiquement sur le dernier : le cas [1, 1] est prédit à 1 au lieu de 0.

 Le réseau a convergé vers une simple porte OR au lieu d'un XOR.
 
## 2. Le verrou logique : L'absence d'inhibition
L'obstacle mathématique : La fonction de tirage aléatoire d'origine (rand()) générait exclusivement des valeurs positives entre 0 et 1.

Conséquence : Les poids ($w$) et les biais ($b$) étant strictement positifs, le neurone calculait une somme pondérée $y = \sum (x_i \cdot w_i) + b$ qui ne pouvait qu'augmenter à mesure que les entrées s'activaient. Mathématiquement, il était impossible de traiter le cas [1, 1] (qui exige une sortie à 0) puisque l'activation maximale des deux entrées produisait mécaniquement la sortie la plus haute.

### Deuxième tentative d'ajustement 
Introduction de poids signés via un intervalle [-1, 1] pour permettre la soustraction et l'inhibition.

```
float rand_float(void)
{
    return ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
}
```

### Résultat oberservé
Le réseau commence à entrevoir le XOR, mais reste instable d'un lancement à l'autre (réussites sporadiques, alternance de prédictions correctes et de blocages).

## 3. Le verrou cinétique : La stagnation et les zones plates
Le problème persistant : Malgré les poids négatifs, le réseau se retrouvait fréquemment piégé dans des minima locaux ou des plateaux, produisant des prédictions uniformément bloquées autour de 0.5.
Diagnostic mathématique : Une plage en [-1, 1] génère des sommes pondérées initiales qui placent trop souvent les neurones au centre exact de la fonction sigmoïde. Sur cette zone, les gradients s'aplatissent (vanishing gradient), tuant la dynamique de la descente de gradient dès les premières époques.

### Troisième tentative
Élargissement de l'amplitude de l'initialisation aléatoire pour doubler la plage des poids et biais de départ :Cfloat rand_float(void)
{
    return ((float)rand() / (float)RAND_MAX) * 4.0f - 2.0f;
}

### Résultat observé

En démarant avec des signaux de plus forte amplitude, on écarte d'office les neurones du centre mou de la sigmoïde.On fournit au système l'énergie cinétique initiale nécessaire pour échapper aux zones de zéros gradients.