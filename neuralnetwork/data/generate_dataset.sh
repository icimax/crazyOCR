#!/bin/bash
set -eu

ROOT="${1:-.}"
LFROM="${2:-1}"
LTO="${3:-26}"
DSET="${4:-0}"

b64dec() { if base64 -d </dev/null >/dev/null 2>&1; then base64 -d; else base64 -D; fi; }

awk -v ROOT="$ROOT" -v LFROM="$LFROM" -v LTO="$LTO" -v DSET="$DSET" '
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

function render_and_save(glyph_str, out_dir_letter, out_file) {
  split(glyph_str, row, "/")
  cosr = cos(rot); sinr = sin(rot)
  S3 = s * 2.6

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
      ux =  cosr * ex + sinr * ey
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

  # BMP 8 bits 28x28 : header (54) + palette (1024) + pixels (784) = 1862 octets
  NB = 0
  push(66); push(77)
  pu32(1862)
  pu16(0); pu16(0)
  pu32(1078)
  pu32(40); pu32(28); pu32(28)
  pu16(1); pu16(8)
  pu32(0); pu32(784)
  pu32(2835); pu32(2835)
  pu32(256); pu32(256)
  for (i = 0; i < 256; i++) { push(i); push(i); push(i); push(0) }
  for (y = SIZE - 1; y >= 0; y--) for (x = 0; x < SIZE; x++) push(P[x, y])
  printf "%s/%s/%s/%s\t%s\n", ROOT, set, out_dir_letter, out_file, b64enc()
}

BEGIN {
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

  M["a"] = "...../...../.###./....#/.####/#...#/.####"
  M["b"] = "#..../#..../####./#...#/#...#/#...#/####."
  M["c"] = "...../...../.###./#..../#..../#..../.###."
  M["d"] = "....#/...#./.####/#...#/#...#/#...#/.####"
  M["e"] = "...../...../.###./#...#/#####/#..../.###."
  M["f"] = "..##./.#..#/.#.../###../.#.../.#.../.#..."
  M["g"] = "...../...../.####/#...#/.####/....#/.###."
  M["h"] = "#..../#..../####./#...#/#...#/#...#/#...#"
  M["i"] = "..#../...../.##../..#../..#../..#../.###."
  M["j"] = "...#./...../..##./...#./...#./#..#./.##.."
  M["k"] = "#..../#..../#..#./#.#../##.../#.#../#..#."
  M["l"] = ".##../..#../..#../..#../..#../..#../.###."
  M["m"] = "...../...../##.##/#.#.#/#.#.#/#...#/#...#"
  M["n"] = "...../...../####./#...#/#...#/#...#/#...#"
  M["o"] = "...../...../.###./#...#/#...#/#...#/.###."
  M["p"] = "...../...../####./#...#/####./#..../#...."
  M["q"] = "...../...../.####/#...#/.####/...#./....#"
  M["r"] = "...../...../.###./#...#/#..../#..../#...."
  M["s"] = "...../...../.####/#..../.###./....#/####."
  M["t"] = "..#../..#../#####/..#../..#../..#../..##."
  M["u"] = "...../...../#...#/#...#/#...#/#...#/.####"
  M["v"] = "...../...../#...#/#...#/#...#/.#.#./..#.."
  M["w"] = "...../...../#...#/#...#/#.#.#/#.#.#/##.##"
  M["x"] = "...../...../#...#/.#.#./..#../.#.#./#...#"
  M["y"] = "...../...../#...#/#...#/.####/....#/.###."
  M["z"] = "...../...../#####/...#./..#../.#.../#####"

  letters_up = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
  letters_lo = "abcdefghijklmnopqrstuvwxyz"
  SIZE = 28
  CX = 14; CY = 14
  total = 0

  for (li = LFROM; li <= LTO; li++) {
    U = substr(letters_up, li, 1)
    L = substr(letters_lo, li, 1)

    if (DSET == 0 || DSET == 1) {
      set = "dataset_clean"
      for (k = 0; k < 6; k++) {
        srand(li * 100000 + 1000 + k)
        s = 0.55 + 0.09 * k; rot = 0; dx = 0; dy = 0; thr = 0.5; nz = 0
        render_and_save(G[U], U, sprintf("clean_%03d.bmp", k))
        total++
      }
      for (k = 0; k < 6; k++) {
        srand(li * 100000 + 1500 + k)
        s = 0.55 + 0.09 * k; rot = 0; dx = 0; dy = 0; thr = 0.5; nz = 0
        render_and_save(M[L], U, sprintf("min_clean_%03d.bmp", k))
        total++
      }
    }

    if (DSET == 0 || DSET == 2) {
      set = "dataset_variations"
      for (k = 0; k < 24; k++) {
        srand(li * 100000 + 2000 + k * 77)
        s  = 0.5  + rand() * 0.5
        rot = (rand() * 24 - 12) * 3.14159265 / 180
        dx = int(rand() * 5) - 2
        dy = int(rand() * 5) - 2
        thr = (k % 3 == 0) ? 0.2 : ((k % 3 == 1) ? 0.5 : 0.8)
        nz = 0
        render_and_save(G[U], U, sprintf("var_%03d.bmp", k))
        total++
      }
      for (k = 0; k < 24; k++) {
        srand(li * 100000 + 2500 + k * 77)
        s  = 0.5  + rand() * 0.5
        rot = (rand() * 24 - 12) * 3.14159265 / 180
        dx = int(rand() * 5) - 2
        dy = int(rand() * 5) - 2
        thr = (k % 3 == 0) ? 0.2 : ((k % 3 == 1) ? 0.5 : 0.8)
        nz = 0
        render_and_save(M[L], U, sprintf("min_var_%03d.bmp", k))
        total++
      }
    }

    if (DSET == 0 || DSET == 3) {
      set = "dataset_bruite"
      for (k = 0; k < 20; k++) {
        srand(li * 100000 + 3000 + k * 131)
        s  = 0.6  + rand() * 0.4
        rot = (rand() * 12 - 6) * 3.14159265 / 180
        dx = int(rand() * 5) - 2
        dy = int(rand() * 5) - 2
        thr = 0.5
        nz = 0.05
        render_and_save(G[U], U, sprintf("bruit_%03d.bmp", k))
        total++
      }
      for (k = 0; k < 20; k++) {
        srand(li * 100000 + 3500 + k * 131)
        s  = 0.6  + rand() * 0.4
        rot = (rand() * 12 - 6) * 3.14159265 / 180
        dx = int(rand() * 5) - 2
        dy = int(rand() * 5) - 2
        thr = 0.5
        nz = 0.05
        render_and_save(M[L], U, sprintf("min_bruit_%03d.bmp", k))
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

echo "OK : majuscules + minuscules (28x28) générées dans $ROOT"