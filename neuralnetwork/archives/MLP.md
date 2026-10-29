# Passer d'un neurone à un MultiLayer Perceptron (MLP)
---
Avant de résoudre XNOR le but est de résoudre XOR. XNOR se résoudrera trés facilement une fois cet objectif réalisé.

## 1. Rappel

Un neurone est une petite formule qui prend des nombres en entrée et en produit un seul en sortie :

```
sortie = sigmoïde( x1 * w1 + x2 * w2 + b )
```

- `x1`, `x2` : les entrées (ici 0 ou 1).
- `w1`, `w2` : les **poids**. Ils disent à quel point chaque entrée compte. Un poids négatif *freine* le signal, un poids positif le *renforce*.
- `b` : le **biais**. C'est un petit décalage qui permet de régler le « seuil de déclenchement » du neurone.
- **sigmoïde** : une fonction qui écrase n'importe quel nombre dans l'intervalle ]0 ; 1[. Très négatif donne presque 0, très positif donne presque 1, et 0 donne exactement 0.5.

On décide ensuite : si la sortie est ≥ 0.5, on répond « 1 », sinon « 0 ».

**Apprendre** = trouver les bons `w1`, `w2` et `b`. Pour cela, on mesure l'erreur du neurone, puis on ajuste légèrement les poids pour la réduire (c'est la *descente de gradient*, détaillée plus bas).

Avec ce seul neurone, on a réussi OR, AND et NAND.


## 2. La table XOR

table de vérité de la porte XOR

| A | B | XOR |
|---|---|-----|
| 0 | 0 | 0 |
| 1 | 0 | 1 |
| 0 | 1 | 1 |
| 1 | 1 | 0 |

### Pourquoi plusieurs neuronnes ?

*pov différente de la table XOR*
```
 B
 1 |  (0,1)=1      (1,1)=0
   |
 0 |  (0,0)=0      (1,0)=1
   +------------------------ A
        0              1
```

Un neurone unique ne sait faire qu'une chose : **tracer une ligne droite** et dire « d'un côté c'est 1, de l'autre c'est 0 ».

- Pour OR, AND, NAND : on peut toujours trouver une droite qui sépare les 1 des 0.
- Pour XOR : les 1 sont sur une diagonale (`(1,0)` et `(0,1)`), les 0 sur l'autre (`(0,0)` et `(1,1)`). **Aucune droite ne peut les séparer.**

On dit que l'opération XOR n'est pas *linéairement séparable*.


## 3. MLP

*Multi-Layer Perceptron*, c'est-à-dire un réseau de neurones organisé en **couches**. Chaque neurone de la couche suivante reçoit les sorties de tous les neurones de la couche précédente.

```
 Entrées        Couche cachée          Sortie
                  (3 neurones)       (1 neurone)

  x1  ───┬────►  ( h1 ) ──┐
         ├────►  ( h2 ) ──┼──────►   ( y )
  x2  ───┴────►  ( h3 ) ──┘
```

### Comment résoudre XOR?

On peut exprimer le XOR avec des portes simples, que l'on sait déjà faire :

```
A XOR B  =  (A OR B)  AND  (A NAND B)
```

Autrement dit : « au moins un des deux est à 1 » **et** « les deux ne sont pas à 1 en même temps ».

- La **couche cachée** apprend des morceaux simples (un peu comme OR et NAND).
- La **couche de sortie** les combine (un peu comme AND).

Chaque neurone trace une droite, et en combinant plusieurs droites, le réseau peut dessiner des frontières plus complexes qu'une simple ligne.

Les neurones cachés sont appelés ainsi parce qu'on ne voit pas directement ce qu'ils représentent.

### Les fonctions nécessaire

#### La fonction sigmoïde

Une fonction qui transforme la somme en un nombre entre 0 et 1.

Le calcul `x1 * w1 + x2 * w2 + b` peut donner n'importe quel nombre : −50, 0.3, 1000... 
Or on veut une réponse entre 0 et 1, que l'on peut lire comme un « degré de oui » : 0 = « non », 1 = « oui », 0.5 = « je ne sais pas ».

La sigmoïde fait exactement cela. Elle prend n'importe quel nombre et le ramène entre 0 et 1 :

| Valeur en entrée | Sortie de la sigmoïde |
|---|---|
| −10 | 0.00005 (presque 0) |
| −2 | 0.12 |
| 0 | 0.5 |
| 2 | 0.88 |
| 10 | 0.99995 (presque 1) |

Si on la dessine, elle a la forme d'un « S » : très négatif donne presque 0, très positif donne presque 1, et au milieu la courbe monte progressivement.

**Pourquoi pas un simple seuil (0 en dessous de 0, 1 au-dessus) ?** Parce que pour apprendre, le réseau a besoin de savoir *dans quel sens* corriger un poids. Avec un seuil, la sortie reste à 0 puis saute brutalement à 1 : un petit changement de poids ne change rien, et le réseau ne sait pas s'il va dans la bonne direction. Avec la sigmoïde, un petit changement de poids provoque un petit changement de sortie, ce qui permet de savoir quoi corriger.

Une fois la sortie obtenue, on décide : si elle est ≥ 0.5, on répond « 1 », sinon « 0 ».

```c
float sigmoidf(float x)
{
    return 1.f / (1.f + expf(-x));
}
```

#### La fonction de prédiction

Le réseau ne répond jamais « 0 » ou « 1 » directement. Sa sortie est un nombre à virgule entre 0 et 1, par exemple `0.9731` ou `0.0214`. `predict` sert à **traduire ce nombre en une réponse booléenne**.

`predict` n'intervient pas dans l'apprentissage. La fonction ne sert qu'à la fin. C'est un fonction floor pour arrondir à 0 ou 1 pour comparer le résultat obtenu au résultat attendu.

```c
int predict(float y)
{
    return (y >= 0.5) ? 1 : 0;
}
```

#### La fonction random


Avant l'entraînement, il faut donner une valeur de départ à chaque poids `w` et à chaque biais `b`. `rand_float` renvoie un nombre **aléatoire entre −2 et +2**. Elle est appelée dans `create_network` pour chaque poids et chaque biais.


```c
float rand_float(void)
{
    return ((float)rand() / (float)RAND_MAX) * 4.0f - 2.0f;
}
```
## 4. Comment le réseau apprend

Une étape d'entraînement (`network_train_sample`) se fait en trois temps.

### a) Propagation avant

On donne les entrées au réseau. Chaque couche calcule ses sorties et les passe à la suivante, jusqu'à la prédiction finale. Au début, les poids sont aléatoires, donc la prédiction est quelconque.

### b) Rétro propagation

On compare la prédiction à la bonne réponse, puis on se demande : **quelle part de l'erreur revient à chaque neurone ?** On remonte donc de la sortie vers l'entrée.

Pour chaque neurone, on calcule une valeur appelée `delta`, qui mesure sa « responsabilité » dans l'erreur :

- **Neurone de sortie** :
  `delta = (prédiction − attendu) × a × (1 − a)`
  où `a × (1 − a)` est la dérivée de la sigmoïde (elle indique à quel point la sortie est sensible à un petit changement).
- **Neurone caché** : sa responsabilité dépend de celle des neurones de la couche suivante, pondérée par les poids qui les relient :
  `delta = (somme des delta_suivants × poids_correspondants) × a × (1 − a)`

Ensuite, pour chaque poids : `dw = delta × entrée_de_ce_poids`, et pour le biais : `db = delta`. Ce sont les **gradients** : ils indiquent dans quelle direction et avec quelle force chaque réglage influence l'erreur.

### c) Descente de gradient

On corrige chaque réglage dans le sens qui réduit l'erreur :

```
w = w − learning_rate × dw
b = b − learning_rate × db
```

Le `learning_rate` (taux d'apprentissage) est la taille du pas : trop petit, on avance trop lentement ; trop grand, on dépasse la cible et on oscille.

On répète ces trois étapes des milliers de fois, en piochant un exemple au hasard à chaque fois. C'est une *époque* dans notre code.


## 5. Les problèmes rencontrés pendant le réglage

Une fois le MLP codé, il ne fonctionnait pas du premier coup. Voici les trois obstacles, dans l'ordre.

### Piège 1 : porte OR

**Symptôme :** 3 opérations sur 4 sont corrects, mais `[1, 1]` donne 1 au lieu de 0.

**Cause :** l'ancien `rand_float()` ne tirait que des valeurs entre 0 et 1, donc des poids **tous positifs**. Avec des poids positifs, activer plus d'entrées ne peut qu'**augmenter** la somme. Or pour `[1, 1]`, on veut que la sortie *retombe* à 0. Il faut pouvoir **soustraire** du signal, donc avoir des poids négatifs.

**Correction :** tirer les poids dans [−1, 1] :

```c
return ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
```

**Résultat :** le réseau commence à trouver le XOR, mais de façon instable : ça marche parfois, parfois non, selon le tirage aléatoire de départ.

### Piège 2 : vanishing gradient

**Symptôme :** le réseau reste bloqué sur des prédictions toutes proches de 0.5 et n'apprend plus.

**Cause :** avec des poids tirés dans [−1, 1], les sommes calculées sont petites, donc les neurones se retrouvent **au centre de la sigmoïde**. Or, la sigmoïde est justement très plate à cet endroit-là pour les corrections, dans le sens où les changements de poids ont peu d'effet visible sur la sortie. Les gradients deviennent minuscules, les corrections aussi, et l'apprentissage patine : c'est le *vanishing gradient* (disparition du gradient).

**Correction :** partir avec des poids plus grands, dans [−2, 2], pour que les neurones démarrent plus loin du centre :

```c
return ((float)rand() / (float)RAND_MAX) * 4.0f - 2.0f;
```

**Résultat :** le réseau converge de manière stable sur le XOR.

### Piège 3 : les hyperparamètres

Les paramètres choisis, `learning_rate = 3.25` et `10 000 000` époques, sont élevés. Le XOR est un problème minuscule avec très peu de données, donc ces valeurs fonctionnent, mais on les ajuste par essais. Ce ne sont pas des valeurs « magiques » valables partout.


### Résumé

| Étape | Problème | Cause | Solution |
|---|---|---|---|
| 1 | Un neurone échoue sur XOR | Problème non linéairement séparable | Passer à un MLP avec sigmoïde |
| 2 | Le réseau se comporte comme un OR | Poids tous positifs : impossible de soustraire | Poids dans [−1, 1] |
| 3 | Prédictions bloquées vers 0.5 | Neurones au centre plat de la sigmoïde | Poids dans [−2, 2] |


## 7. Glossaire

- **Poids (w)** : coefficient qui multiplie une entrée.
- **Biais (b)** : décalage ajouté à la somme pondérée.
- **Sigmoïde** : fonction qui ramène un nombre dans ]0 ; 1[.
- **Couche** : groupe de neurones qui reçoivent les mêmes entrées.
- **Couche cachée** : couche située entre les entrées et la sortie.
- **Forward** : calcul de la prédiction, de l'entrée vers la sortie.
- **Rétropropagation** : calcul des gradients, de la sortie vers l'entrée.
- **Gradient** : direction et force de l'effet d'un réglage sur l'erreur.
- **Descente de gradient** : corriger les poids en suivant le gradient pour réduire l'erreur.
- **Taux d'apprentissage** : taille du pas de correction.
- **Époque** : une itération d'entraînement (ici, un exemple tiré au hasard).
- **Vanishing gradient** : gradients trop petits pour que le réseau apprenne.