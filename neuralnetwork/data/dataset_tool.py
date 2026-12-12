#!/usr/bin/env python3
import argparse
import glob
import os
import random
import re
import shutil
import sys

try:
    import numpy as np
    from PIL import Image, ImageDraw, ImageFilter, ImageFont
except ImportError:
    sys.exit("Missing packages. Run:  pip install pillow numpy")

ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"

DEFAULT_WORDS = """
ABOUT ACROSS ACTION ADVICE AFTER AGAIN ALARM ALIVE ANIMAL ANSWER APPLE ARMY
AUTUMN BADGE BAKERY BALLOON BANANA BASKET BEACH BEAUTY BELOW BIRD BLANKET
BOTTLE BRANCH BREAD BRIDGE BRIGHT BUTTER CABLE CAMERA CANDLE CARPET CASTLE
CHAIR CHEESE CHERRY CIRCLE CLOUD COFFEE COOL CORNER COTTON COUNTRY CRAYON
DANCE DECIDE DESERT DINNER DOCTOR DOLPHIN DRAGON DREAM EAGLE EARTH EASY
ENGINE ENOUGH EVENING FABRIC FAMILY FARMER FEATHER FIELD FINGER FLOWER FOREST
FRIEND FROZEN GARDEN GENTLE GIANT GINGER GLASS GOLDEN GRAPE GREEN GUITAR
HAMMER HAPPY HARBOR HEALTH HEAVEN HONEY HORSE HOUSE IMAGINE ISLAND JACKET
JELLY JOURNEY JUNGLE KETTLE KITCHEN KNIGHT LADDER LAUGH LEMON LETTER LIBRARY
LIGHT LISTEN MAGIC MARKET MEADOW MIRROR MONKEY MORNING MOUNTAIN MUSIC NATURE
NEEDLE NIGHT NOODLE OCEAN ORANGE OXYGEN PAINT PARROT PENCIL PEPPER PICNIC
PILLOW PLANET PLASTIC POCKET POTATO PUZZLE QUIET RABBIT RAINBOW RELAX RESTING
RIVER ROCKET SAILOR SCHOOL SHADOW SILVER SIMPLE SPIDER SPRING STREAM STRESS
SUMMER SUNSET TENSION THUNDER TICKET TIGER TOMATO TRAVEL TURTLE UMBRELLA
VALLEY VELVET VILLAGE VIOLIN WALNUT WATER WEATHER WINDOW WINTER WIZARD WONDER
YELLOW ZEBRA ZIPPER BREATHE CALM
""".split()

DIRECTIONS = [(0, 1), (1, 0), (0, -1), (-1, 0),
              (1, 1), (-1, -1), (1, -1), (-1, 1)]
EASY_DIRECTIONS = DIRECTIONS[:2]

BAD_FONT_WORDS = (
    "symbol", "dingbat", "wingding", "webding", "emoji", "braille",
    "ornament", "zapf", "bitmap", "lastresort", "stixgeneral",
    "stixmath", "math", "noto sans symbols", "apple symbols",
)


def font_dirs():
    home = os.path.expanduser("~")
    return [
        "/System/Library/Fonts", "/System/Library/Fonts/Supplemental",
        "/Library/Fonts", os.path.join(home, "Library/Fonts"),
        "/usr/share/fonts", "/usr/local/share/fonts",
        os.path.join(home, ".fonts"),
    ]


def discover_fonts(extra_dir=None):
    dirs = font_dirs() + ([extra_dir] if extra_dir else [])
    paths = []
    for d in dirs:
        for ext in ("ttf", "otf", "ttc"):
            pattern = os.path.join(d, "**", "*." + ext)
            paths += glob.glob(pattern, recursive=True)
    good = []
    for p in sorted(set(paths)):
        low = os.path.basename(p).lower()
        if any(b in low for b in BAD_FONT_WORDS):
            continue
        if font_is_usable(p):
            good.append(p)
    return good


def font_is_usable(path):
    try:
        font = ImageFont.truetype(path, 40)
        for text in (ALPHABET, ALPHABET.lower()):
            shapes = set()
            for ch in text:
                img = Image.new("L", (80, 80), 255)
                ImageDraw.Draw(img).text((10, 10), ch, font=font, fill=0)
                arr = np.array(img)
                if (arr < 128).sum() < 20:
                    return False
                shapes.add(arr.tobytes())
            if len(shapes) != 26:
                return False
        return True
    except Exception:
        return False


def place_words(rows, cols, words, directions, rng):
    grid = [[None] * cols for _ in range(rows)]
    placed = []
    for word in words:
        for _ in range(300):
            dr, dc = rng.choice(directions)
            r0 = rng.randrange(rows)
            c0 = rng.randrange(cols)
            r1 = r0 + dr * (len(word) - 1)
            c1 = c0 + dc * (len(word) - 1)
            if not (0 <= r1 < rows and 0 <= c1 < cols):
                continue
            cells = [(r0 + dr * k, c0 + dc * k) for k in range(len(word))]
            if all(grid[r][c] in (None, word[k])
                   for k, (r, c) in enumerate(cells)):
                for k, (r, c) in enumerate(cells):
                    grid[r][c] = word[k]
                placed.append((word, (r0, c0), (r1, c1)))
                break
    return grid, placed


def fill_grid(grid, rng):
    for row in grid:
        for c in range(len(row)):
            if row[c] is None:
                row[c] = rng.choice(ALPHABET)
    return grid


def pick_colors(rng):
    backgrounds = [(255, 255, 255)] * 6 + [
        (250, 248, 240), (240, 244, 250), (255, 252, 235), (245, 245, 245)]
    inks = [(0, 0, 0)] * 6 + [(30, 30, 30), (20, 20, 60), (50, 50, 50)]
    bg = rng.choice(backgrounds)
    ink = rng.choice(inks)
    line = rng.choice([(120, 120, 255), (150, 150, 150),
                       (200, 120, 120), (90, 90, 90)])
    list_ink = rng.choice([ink, ink, (235, 90, 90), (40, 40, 160)])
    return bg, ink, line, list_ink


def draw_centered(draw, ch, font, box, fill, stroke):
    x0, y0, x1, y1 = box
    bb = draw.textbbox((0, 0), ch, font=font, stroke_width=stroke)
    w, h = bb[2] - bb[0], bb[3] - bb[1]
    x = x0 + (x1 - x0 - w) / 2 - bb[0]
    y = y0 + (y1 - y0 - h) / 2 - bb[1]
    draw.text((x, y), ch, font=font, fill=fill, stroke_width=stroke,
              stroke_fill=fill)


def render(grid, words, font_path, list_font_path, rng, opts, lower=False):
    rows, cols = len(grid), len(grid[0])
    if lower:
        grid = [[ch.lower() for ch in row] for row in grid]
        words = [w.lower() for w in words]
    cell = rng.randint(opts.min_cell, opts.max_cell)
    bg, ink, line, list_ink = pick_colors(rng)
    size = max(8, int(cell * rng.uniform(0.55, 0.78)))
    font = ImageFont.truetype(font_path, size)
    stroke = 1 if (rng.random() < 0.15 and size >= 24) else 0
    lines = rng.random() < 0.6
    pad = rng.randint(10, 40)
    list_size = max(10, int(cell * rng.uniform(0.45, 0.65)))
    lfont = ImageFont.truetype(list_font_path, list_size)
    spacing = int(list_size * rng.uniform(1.5, 2.2))
    probe = ImageDraw.Draw(Image.new("RGB", (10, 10)))
    list_w = max(probe.textlength(w, font=lfont) for w in words)
    list_w = int(list_w) + pad if opts.with_list else 0
    gx = pad + list_w + (pad if opts.with_list else 0)
    width = gx + cols * cell + pad
    height = max(pad * 2 + rows * cell, pad * 2 + spacing * len(words))
    img = Image.new("RGB", (width, height), bg)
    d = ImageDraw.Draw(img)
    top = pad + (height - 2 * pad - rows * cell) // 2
    if lines:
        for r in range(rows + 1):
            y = top + r * cell
            d.line([(gx, y), (gx + cols * cell, y)], fill=line, width=1)
        for c in range(cols + 1):
            x = gx + c * cell
            d.line([(x, top), (x, top + rows * cell)], fill=line, width=1)
    for r in range(rows):
        for c in range(cols):
            box = (gx + c * cell, top + r * cell,
                   gx + (c + 1) * cell, top + (r + 1) * cell)
            draw_centered(d, grid[r][c], font, box, ink, stroke)
    if opts.with_list:
        for i, w in enumerate(words):
            d.text((pad, pad + i * spacing), w, font=lfont, fill=list_ink)
    return img, bg


def augment(img, bg, rng, opts):
    if opts.rotate > 0:
        angle = rng.uniform(-opts.rotate, opts.rotate)
        img = img.rotate(angle, resample=Image.BICUBIC, expand=True,
                         fillcolor=bg)
    if opts.blur > 0 and rng.random() < 0.5:
        radius = rng.uniform(0.2, opts.blur)
        img = img.filter(ImageFilter.GaussianBlur(radius))
    if opts.noise > 0 and rng.random() < 0.5:
        arr = np.array(img).astype(np.float32)
        nrng = np.random.default_rng(rng.randrange(1 << 30))
        arr += nrng.normal(0, rng.uniform(1, opts.noise), arr.shape)
        img = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))
    return img


def load_words(path, min_len, max_len):
    if path:
        with open(path, encoding="utf-8") as f:
            raw = [w.strip().upper() for w in f]
    else:
        raw = DEFAULT_WORDS
    words = sorted({w for w in raw
                    if w.isalpha() and w.isascii()
                    and min_len <= len(w) <= max_len})
    if len(words) < 5:
        sys.exit("Not enough usable words (A-Z only).")
    return words


def cmd_gen(opts):
    rng = random.Random(opts.seed)
    fonts = discover_fonts(opts.fonts)
    if not fonts:
        sys.exit("No usable font found. Use --fonts DIR.")
    print(f"{len(fonts)} usable fonts found")
    words_pool = load_words(opts.words, opts.min_word, opts.max_word)
    os.makedirs(opts.out, exist_ok=True)
    directions = EASY_DIRECTIONS if opts.easy else DIRECTIONS
    start = len(glob.glob(os.path.join(opts.out, "grid_*.png")))
    made = 0
    while made < opts.count:
        rows = rng.randint(opts.min_size, opts.max_size)
        if rng.random() < 0.6:
            cols = rows
        else:
            cols = rng.randint(opts.min_size, opts.max_size)
        longest = max(rows, cols)
        pool = [w for w in words_pool if len(w) <= longest]
        count = rng.randint(opts.min_words, opts.max_words)
        chosen = rng.sample(pool, min(count, len(pool)))
        grid, placed = place_words(rows, cols, chosen, directions, rng)
        if len(placed) < 3:
            continue
        fill_grid(grid, rng)
        listed = [p[0] for p in placed]
        font_path = rng.choice(fonts)
        list_font = font_path if rng.random() < 0.5 else rng.choice(fonts)
        n = start + made + 1
        lower = opts.lower > 0 and n % opts.lower == 0
        img, bg = render(grid, listed, font_path, list_font, rng, opts, lower)
        img = augment(img, bg, rng, opts)
        stem = os.path.join(opts.out, f"grid_{n:04d}")
        img.save(stem + ".png")
        with open(stem + ".txt", "w", encoding="utf-8") as f:
            f.write(f"{rows} {cols}\n")
            for row in grid:
                f.write("".join(row) + "\n")
            f.write("words\n")
            for w, a, b in placed:
                f.write(f"{w} {a[1]},{a[0]} {b[1]},{b[0]}\n")
        made += 1
        if made % 50 == 0 or made == opts.count:
            print(f"{made}/{opts.count}")
    print(f"done: images and truth files are in {opts.out}")


def read_truth(path):
    with open(path, encoding="utf-8") as f:
        lines = [line.rstrip("\n") for line in f]
    rows, cols = map(int, lines[0].split())
    grid = lines[1:1 + rows]
    idx = lines.index("words")
    words = [line.split()[0] for line in lines[idx + 1:] if line.strip()]
    return rows, cols, grid, words


def run_time(path):
    st = os.stat(path)
    return getattr(st, "st_birthtime", st.st_mtime)


def next_numbers(dest):
    nums = {}
    pat = re.compile(r"^([a-z])_(\d+)\.bmp$")
    for name in os.listdir(dest):
        m = pat.match(name)
        if m:
            nums[m.group(1)] = max(nums.get(m.group(1), 0), int(m.group(2)))
    return nums


def pair_runs(opts, truths, runs):
    by_stem = {os.path.basename(d): d for d in runs}
    stems = [os.path.splitext(os.path.basename(t))[0] for t in truths]
    use_names = opts.pair == "name" or (
        opts.pair == "auto" and any(s in by_stem for s in stems))
    if use_names:
        pairs = [(t, by_stem[s]) for t, s in zip(truths, stems)
                 if s in by_stem]
        missing = [s for s in stems if s not in by_stem]
        if missing:
            shown = ", ".join(missing[:5])
            more = "..." if len(missing) > 5 else ""
            print(f"{len(missing)} grid(s) have no letter folder (the "
                  f"preprocess failed on them): {shown}{more}")
        return pairs
    runs.sort(key=run_time)
    if opts.skip:
        truths = truths[opts.skip:]
    if len(truths) != len(runs):
        print(f"warning: {len(truths)} truth files but {len(runs)} run "
              "folders; pairing the first ones in order")
    return list(zip(truths, runs))


def grid_files(run):
    found = {}
    for f in sorted(glob.glob(os.path.join(run, "grid_r*_c*.bmp"))):
        m = re.search(r"grid_r(\d+)_c(\d+)\.bmp$", f)
        if m:
            found[(int(m.group(1)), int(m.group(2)))] = f
    return found


def word_items(run, words):
    wfiles = {}
    for f in glob.glob(os.path.join(run, "word_*_l*.bmp")):
        m = re.search(r"word_(\d+)_l(\d+)\.bmp$", f)
        if m:
            wfiles.setdefault(int(m.group(1)), {})[int(m.group(2))] = f
    complete = sorted(wfiles) == list(range(len(words))) and all(
        sorted(wfiles[i]) == list(range(len(w))) for i, w in enumerate(words))
    if not complete:
        print(f"  {os.path.basename(run)}: word list not usable, "
              "grid letters only")
        return []
    return [(wfiles[i][j], ch)
            for i, w in enumerate(words) for j, ch in enumerate(w)]


def cmd_label(opts):
    truths = sorted(glob.glob(os.path.join(opts.truth, "grid_*.txt")))
    runs = [d for d in glob.glob(os.path.join(opts.runs, opts.run_glob))
            if os.path.isdir(d)]
    pairs = pair_runs(opts, truths, runs)
    if not pairs:
        sys.exit("Nothing to do: no truth files or no run folders found.")
    os.makedirs(opts.dest, exist_ok=True)
    counters = next_numbers(opts.dest)
    total = skipped_runs = 0
    for truth, run in pairs:
        rows, cols, grid, words = read_truth(truth)
        found = grid_files(run)
        ok = (len(found) == rows * cols and
              all((r, c) in found for r in range(rows) for c in range(cols)))
        if not ok:
            print(f"skip {os.path.basename(run)}: {len(found)} cells, "
                  f"expected {rows}x{cols} ({os.path.basename(truth)})")
            skipped_runs += 1
            continue
        items = [(found[(r, c)], grid[r][c])
                 for r in range(rows) for c in range(cols)]
        if opts.words_too:
            items += word_items(run, words)
        for src, ch in items:
            key = ch.lower()
            counters[key] = counters.get(key, 0) + 1
            dst = os.path.join(opts.dest, f"{key}_{counters[key]:04d}.bmp")
            if opts.dry_run:
                continue
            (shutil.move if opts.move else shutil.copy2)(src, dst)
        total += len(items)
        print(f"ok {os.path.basename(run)} <- {os.path.basename(truth)}: "
              f"{len(items)} letters")
    verb = "would be written" if opts.dry_run else "written"
    print(f"{total} letters {verb} in {opts.dest}; "
          f"{skipped_runs} run(s) skipped")


def add_gen_parser(sub):
    g = sub.add_parser("gen", help="generate grids + ground truth")
    g.add_argument("--out", default="grids")
    g.add_argument("--count", type=int, default=100)
    g.add_argument("--seed", type=int, default=None)
    g.add_argument("--fonts", help="extra folder with .ttf/.otf fonts")
    g.add_argument("--words", help="text file, one word per line")
    g.add_argument("--min-size", type=int, default=8)
    g.add_argument("--max-size", type=int, default=16)
    g.add_argument("--min-words", type=int, default=6)
    g.add_argument("--max-words", type=int, default=15)
    g.add_argument("--min-word", type=int, default=3)
    g.add_argument("--max-word", type=int, default=12)
    g.add_argument("--min-cell", type=int, default=30)
    g.add_argument("--max-cell", type=int, default=56)
    g.add_argument("--rotate", type=float, default=0.0,
                   help="max rotation in degrees (try 2)")
    g.add_argument("--blur", type=float, default=0.0, help="max blur radius")
    g.add_argument("--noise", type=float, default=0.0,
                   help="max noise sigma")
    g.add_argument("--lower", type=int, default=2, metavar="N",
                   help="draw every Nth grid in lowercase (0 = never)")
    g.add_argument("--easy", action="store_true",
                   help="only left-to-right and top-to-bottom words")
    g.add_argument("--no-list", dest="with_list", action="store_false",
                   help="do not draw the word list next to the grid")
    g.set_defaults(func=cmd_gen)


def add_label_parser(sub):
    p = sub.add_parser("label", help="name letters from the ground truth")
    p.add_argument("--truth", required=True,
                   help="folder with grid_XXXX.txt")
    p.add_argument("--runs", required=True,
                   help="folder holding the letters-* folders")
    p.add_argument("--dest", default="dataset",
                   help="flat output folder (default: ./dataset)")
    p.add_argument("--run-glob", default="*",
                   help="which sub-folders of --runs to use")
    p.add_argument("--pair", choices=("auto", "name", "time"),
                   default="auto",
                   help="pair folders with truth files by name or by time")
    p.add_argument("--skip", type=int, default=0,
                   help="ignore the first N truth files")
    p.add_argument("--no-words", dest="words_too", action="store_false",
                   help="use only the grid letters")
    p.add_argument("--move", action="store_true",
                   help="move instead of copy")
    p.add_argument("--dry-run", action="store_true")
    p.set_defaults(func=cmd_label)


def main():
    parser = argparse.ArgumentParser(
        description="Word-search grid generator and letter labeller")
    sub = parser.add_subparsers(dest="cmd", required=True)
    add_gen_parser(sub)
    add_label_parser(sub)
    opts = parser.parse_args()
    opts.func(opts)


if __name__ == "__main__":
    main()