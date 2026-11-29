#!/bin/bash
# ============================================================================
#  Générateur de datasets de lettres A-Z pour le réseau de neurones OCR
#  (projet Ocr-Search, module Reseau_neurones)
#
#  Format de sortie : identique aux attentes de train.c
#    - arborescence : <dataset>/<LETTRE>/*.bmp  (A..Z)
#    - BMP 8 bits niveaux de gris, 32x32
#    - lettre NOIRE (0) sur fond BLANC (255)
#    - lisible par stb_image (stbi_load, 1 canal)
#
#  Datasets produits :
#    dataset_clean       6 img/lettre  : centrées, 6 échelles (0,55x-1,00x)
#    dataset_variations 24 img/lettre  : rotations ±12°, décalages ±3 px,
#                                       graisse gras/normal/fin
#    dataset_bruite     20 img/lettre  : rotations ±6°, décalages ±2 px,
#                                       + 5 % de bruit sel
#    => 1300 images au total (50 par lettre)
#
#  Dépendances : bash, awk, base64. Aucune bibliothèque externe.
#
#  Usage :
#    ./generate_datasets.sh [racine] [LFROM] [LTO] [DSET]
#      racine : dossier de sortie (défaut : dossier courant)
#      LFROM/LTO : indices de lettres 1..26 (A=1, Z=26), défaut 1..26
#      DSET : 0 = les trois datasets (défaut), 1 = clean,
#             2 = variations, 3 = bruité
# ============================================================================
set -eu
ROOT="${1:-.}"
LFROM="${2:-1}"
LTO="${3:-26}"
DSET="${4:-0}"

# portabilite base64 (Linux: -d, macOS: -D)
b64dec() { if base64 -d </dev/null >/dev/null 2>&1; then base64 -d; else base64 -D; fi; }

awk -v ROOT="$ROOT" -v LFROM="$LFROM" -v LTO="$LTO" -v DSET="$DSET" '
# ---------------------------- BMP 8 bits ----------------------------
function push(v) { B[++NB] = v }
function pu16(v) { push(v % 256); push(int(v / 256) % 256) }
function pu32(v) { pu16(v % 65536); pu16(int(v / 65536) % 65536) }
function b64enc(  out, i, b0, b1, b2) {
  AL = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
  out = ""
  for (i = 1; i <= NB; i += 3) {
    b0 = B[i]
    b1 = (i + 1 <= NB) ? B[i + 1] : 0
    b2 = (i + 2 <= NB) ? B[i + 2] : 0
    out = out substr(AL, int(b0 / 4) + 1, 1)
    out = out substr(AL, (b0 % 4) * 16 + int(b1 / 16) + 1, 1)
    if (i + 1 <= NB) out = out substr(AL, (b1 % 16) * 4 + int(b2 / 64) + 1, 1); else out = out "="
    if (i + 2 <= NB) out = out substr(AL, (b2 % 64) + 1, 1); else out = out "="
  }
  return out
}

function render_and_save() {
  cosr = cos(rot); sinr = sin(rot)
  S3 = s * 3                       # pixels canvas par cellule de la police 5x7
  # bbox du glyphe transformé (4 coins) : ne rendre que la zone utile
  x0 = 999; x1 = -1; y0 = 999; y1 = -1
  cnr[1] = 0; cnr[2] = 0; cnr[3] = 5; cnr[4] = 0; cnr[5] = 5; cnr[6] = 7; cnr[7] = 0; cnr[8] = 7
  for (i = 1; i <= 8; i += 2) {
    qx = cnr[i] - 2.5; qy = cnr[i + 1] - 3.5
    px = CX + dx + S3 * (cosr * qx - sinr * qy)
    py = CY + dy + S3 * (sinr * qx + cosr * qy)
    if (px < x0) x0 = px; if (px > x1) x1 = px
    if (py < y0) y0 = py; if (py > y1) y1 = py
  }
  x0 = int(x0) - 1; y0 = int(y0) - 1; x1 = int(x1) + 1; y1 = int(y1) + 1
  if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > SIZE - 1) x1 = SIZE - 1; if (y1 > SIZE - 1) y1 = SIZE - 1

  for (y = 0; y < SIZE; y++) for (x = 0; x < SIZE; x++) {
    p = 255
    if (nz > 0 && rand() < nz) p = 0
    P[x, y] = p
  }

  for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) {
    cov = 0
    for (sy = 0; sy < 3; sy++) for (sx = 0; sx < 3; sx++) {
      px = x + (sx + 0.5) / 3; py = y + (sy + 0.5) / 3
      ex = px - CX - dx; ey = py - CY - dy
      ux =  cosr * ex + sinr * ey          # rotation inverse
      uy = -sinr * ex + cosr * ey
      gx = ux / S3 + 2.5; gy = uy / S3 + 3.5
      ix = int(gx); iy = int(gy)
      if (ix >= 0 && ix < 5 && iy >= 0 && iy < 7 && substr(row[iy + 1], ix + 1, 1) == "#")
        cov++
    }
    v = cov / 9
    if (v >= thr) p = 0
    else p = int(255 * (1 - v))
    if (nz > 0 && rand() < nz) p = 255 - p
    P[x, y] = p
  }
  # écriture BMP (header BITMAPINFOHEADER 8 bits + palette gris 256)
  NB = 0
  push(66); push(77)                       # "BM"
  pu32(2102)                               # taille fichier
  pu16(0); pu16(0)                         # réservé
  pu32(1078)                               # offset données (54 + 1024)
  pu32(40); pu32(32); pu32(32)             # header 40, 32x32
  pu16(1); pu16(8)                         # plans=1, bpp=8
  pu32(0); pu32(1024)                      # sans compression, taille
  pu32(2835); pu32(2835)                   # résolution 72 dpi
  pu32(256); pu32(256)                     # couleurs
  for (i = 0; i < 256; i++) { push(i); push(i); push(i); push(0) }
  for (y = SIZE - 1; y >= 0; y--) for (x = 0; x < SIZE; x++) push(P[x, y])
  printf "%s/%s/%s/%s\t%s\n", ROOT, set, L, name, b64enc()
}
BEGIN {
  # ---------------------- police 5x7 (7 lignes /) ----------------------
  G["A"] = ".###./#...#/#...#/#####/#...#/#...#/#...#"
  G["B"] = "####./#...#/#...#/####./#...#/#...#/####."
  G["C"] = ".###./#...#/#..../#..../#..../#...#/.###."
  G["D"] = "####./#...#/#...#/#...#/#...#/#...#/####."
  G["E"] = "#####/#..../#..../####./#..../#..../#####"
  G["F"] = "#####/#..../#..../####./#..../#..../#...."
  G["G"] = ".###./#...#/#..../#.###/#...#/#...#/.####"
  G["H"] = "#...#/#...#/#####/#...#/#...#/#...#/#...#"
  G["I"] = "#####/..#../..#../..#../..#../..#../#####"
  G["J"] = "..###/...#./...#./...#./...#./#..#./.##.."
  G["K"] = "#...#/#..#./#.#../##.../#.#../#..#./#...#"
  G["L"] = "#..../#..../#..../#..../#..../#..../#####"
  G["M"] = "#...#/##.##/#.#.#/#.#.#/#...#/#...#/#...#"
  G["N"] = "#...#/##..#/#.#.#/#..##/#...#/#...#/#...#"
  G["O"] = ".###./#...#/#...#/#...#/#...#/#...#/.###."
  G["P"] = "####./#...#/#...#/####./#..../#..../#...."
  G["Q"] = ".###./#...#/#...#/#...#/#.#.#/#..#./.##.#"
  G["R"] = "####./#...#/#...#/####./#.#../#..#./#...#"
  G["S"] = ".####/#..../#..../.###./....#/....#/####."
  G["T"] = "#####/..#../..#../..#../..#../..#../..#.."
  G["U"] = "#...#/#...#/#...#/#...#/#...#/#...#/.###."
  G["V"] = "#...#/#...#/#...#/#...#/#...#/.#.#./..#.."
  G["W"] = "#...#/#...#/#...#/#.#.#/#.#.#/##.##/#...#"
  G["X"] = "#...#/#...#/.#.#./..#../.#.#./#...#/#...#"
  G["Y"] = "#...#/#...#/.#.#./..#../..#../..#../..#.."
  G["Z"] = "#####/....#/...#./..#../.#.../#..../#####"

  letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
  SIZE = 32
  CX = 16; CY = 16
  total = 0

  for (li = LFROM; li <= LTO; li++) {
    L = substr(letters, li, 1)
    split(G[L], row, "/")

    # ============ DATASET 1 : CLEAN (6 échelles, centré) ============
    if (DSET == 0 || DSET == 1) {
      set = "dataset_clean"
      for (k = 0; k < 6; k++) {
        srand(li * 100000 + 1000 + k)
        s = 0.55 + 0.09 * k; rot = 0; dx = 0; dy = 0; thr = 0.5; nz = 0
        name = sprintf("clean_%03d.bmp", k)
        render_and_save()
        total++
      }
    }

    # ============ DATASET 2 : VARIATIONS ============
    if (DSET == 0 || DSET == 2) {
      set = "dataset_variations"
      for (k = 0; k < 24; k++) {
        srand(li * 100000 + 2000 + k * 77)
        s  = 0.5  + rand() * 0.5            # échelle aléatoire
        rot = (rand() * 24 - 12) * 3.14159265 / 180   # rotation ±12°
        dx = int(rand() * 7) - 3            # décalage ±3 px
        dy = int(rand() * 7) - 3
        thr = (k % 3 == 0) ? 0.2 : ((k % 3 == 1) ? 0.5 : 0.8)  # gras/normal/fin
        nz = 0
        name = sprintf("var_%03d.bmp", k)
        render_and_save()
        total++
      }
    }

    # ============ DATASET 3 : BRUITE ============
    if (DSET == 0 || DSET == 3) {
      set = "dataset_bruite"
      for (k = 0; k < 20; k++) {
        srand(li * 100000 + 3000 + k * 131)
        s  = 0.6  + rand() * 0.4
        rot = (rand() * 12 - 6) * 3.14159265 / 180    # rotation ±6°
        dx = int(rand() * 5) - 2
        dy = int(rand() * 5) - 2
        thr = 0.5
        nz = 0.05                           # 5 % de bruit sel
        name = sprintf("bruit_%03d.bmp", k)
        render_and_save()
        total++
      }
    }
  }
  printf "TOTAL_IMAGES=%d\n", total > "/dev/stderr"
}
' | while IFS=$'\t' read -r path b64; do
    mkdir -p "$(dirname "$path")"
    printf '%s' "$b64" | b64dec > "$path"
  done

echo "OK : $DSET datasets générés dans $ROOT"