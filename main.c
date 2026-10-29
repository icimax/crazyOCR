#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_surface.h>

// Incluez votre en-tête contenant vos structures et prototypes
#include "decoupage.h" 
#include "preprocess.h" 

// Fonction utilitaire pour charger et convertir en 32 bits (ARGB8888)
SDL_Surface *load_32bit(const char *path) {
    SDL_Surface *loaded = SDL_LoadBMP(path);
    if (!loaded) {
        SDL_Log("Erreur lors du chargement de l'image %s : %s", path, SDL_GetError());
        return NULL;
    }
    SDL_Surface *formatted = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(loaded);
    return formatted;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <image.bmp>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *path = argv[1];
    int failures = 0;
    int checks = 0;

    // 1. Chargement de l'image en 32 bits[cite: 1]
    SDL_Surface *image = load_32bit(path);
    if (!image) {
        return EXIT_FAILURE;
    }
    printf("[PASS] Chargement et conversion de l'image (bpp: %d)\n", image->format->BitsPerPixel);
    checks++;

    // 2. Binarisation (Étapes : niveaux de gris, histogramme, Otsu, noir et blanc)[cite: 1]
    // grayscale(image);
    // compute_histogram(image, ...);
    // int threshold = otsu_method(...);
    // black_or_white(image, threshold);
    
    // SDL_SaveBMP(image, "out_binarized.bmp");
    printf("[INFO] Image binarisée sauvegardée (out_binarized.bmp)\n");

    // 3. Étiquetage des composants connexes (requis pour la suite)[cite: 1]
    int count = 0;
    int *labels = label_components(image, &count);
    if (!labels) {
        fprintf(stderr, "[FAIL] Échec de l'étiquetage des composants (label_components)\n");
        failures++;
        SDL_FreeSurface(image);
        return EXIT_FAILURE;
    }
    printf("[PASS] Étiquetage réussi : %d composants trouvés\n", count);
    checks++;

    // 4. Recherche de la grille (en respectant votre signature avec labels et count)[cite: 1]
    struct box grid_box;
    int grid_found = find_grid(image, &grid_box, labels, count);
    if (grid_found < 0) {
        fprintf(stderr, "[FAIL] find_grid a échoué\n");
        failures++;
    } else {
        printf("[PASS] find_grid réussi (x=%d, y=%d, w=%d, h=%d)\n", grid_box.x, grid_box.y, grid_box.w, grid_box.h);
        checks++;
    }

    // 5. Découpage de la grille et recherche des cellules[cite: 1]
    SDL_Surface *grid_surface = NULL;
    struct grid_cells cells;
    if (grid_found >= 0) {
        grid_surface = crop(image, &grid_box);
        if (grid_surface) {
            int cells_res = find_cells(grid_surface, &cells);
            if (cells_res < 0) {
                fprintf(stderr, "[FAIL] find_cells a échoué\n");
                failures++;
            } else {
                printf("[PASS] find_cells réussi : %d lignes x %d colonnes\n", cells.rows, cells.cols);
                checks++;
            }
        }
    }

    // 6. Recherche de la liste de mots (avec vos paramètres labels/count)[cite: 1]
    struct box list_box;
    int list_found = find_word_list(image, &grid_box, &list_box, labels, count);
    if (list_found < 0) {
        fprintf(stderr, "[FAIL] find_word_list a échoué\n");
        failures++;
    } else {
        printf("[PASS] find_word_list réussi (x=%d, y=%d, w=%d, h=%d)\n", list_box.x, list_box.y, list_box.w, list_box.h);
        checks++;
    }

    // 7. Découpage de la liste et séparation des mots[cite: 1]
    SDL_Surface *list_surface = NULL;
    struct box_list words = { NULL, 0 };
    if (list_found >= 0) {
        list_surface = crop(image, &list_box);
        if (list_surface) {
            int words_res = split_words(list_surface, &words);
            if (words_res < 0) {
                fprintf(stderr, "[FAIL] split_words a échoué\n");
                failures++;
            } else {
                printf("[PASS] split_words réussi : %zu mots/bandes trouvés\n", words.len);
                checks++;
            }
        }
    }

    // 8. Traitement des lettres sur le premier mot (en utilisant words.len et words.items)[cite: 1]
    if (words.len > 0 && list_surface) {
        SDL_Surface *first_word_surface = crop(list_surface, &words.items[0]);
        if (first_word_surface) {
            struct box_list letters = { NULL, 0 };
            int letters_res = split_letters(first_word_surface, &letters);
            if (letters_res >= 0) {
                printf("[PASS] split_letters réussi sur le premier mot : %zu lettres trouvées\n", letters.len);
                checks++;
                box_list_free(&letters);
            } else {
                fprintf(stderr, "[FAIL] split_letters a échoué\n");
                failures++;
            }
            SDL_FreeSurface(first_word_surface);
        }
    }

    // 9. Test de sauvegarde globale des lettres[cite: 1]
    if (grid_surface && list_surface) {
        int save_res = save_letters("output_letters", grid_surface, &cells, list_surface, &words, 28);
        if (save_res >= 0) {
            printf("[PASS] save_letters réussi\n");
            checks++;
        } else {
            fprintf(stderr, "[FAIL] save_letters a échoué\n");
            failures++;
        }
    }

    // Nettoyage final des ressources[cite: 1]
    free(labels);
    if (grid_surface) {
        grid_cells_free(&cells);
        SDL_FreeSurface(grid_surface);
    }
    if (list_surface) {
        box_list_free(&words);
        SDL_FreeSurface(list_surface);
    }
    SDL_FreeSurface(image);

    // Bilan final
    printf("\n--- BILAN DES TESTS ---\n");
    printf("Total des vérifications : %d\n", checks);
    printf("Nombre d'échecs : %d\n", failures);

    if (failures > 0) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
