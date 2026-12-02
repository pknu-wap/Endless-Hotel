"""Render a periodic burned-paper base color. Requires NumPy and Pillow."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageCms, ImageDraw, ImageFilter, ImageOps

from make_seamless import choose_tile_origin, repair, save_preview, seam_statistics


SIZE = 2048


def noise(rng, columns, rows):
    grid = rng.random((rows, columns), dtype=np.float32)
    wrapped = Image.fromarray(np.pad(grid, 2, mode="wrap"))
    return np.asarray(wrapped.resize((SIZE, SIZE), Image.Resampling.BICUBIC,
                                     box=(2, 2, columns + 2, rows + 2))) - .5


def blur(mask, radius):
    pad = int(4 * radius + 4)
    wrapped = np.pad(np.rint(mask * 255).astype(np.uint8), pad, mode="wrap")
    filtered = Image.fromarray(wrapped).filter(ImageFilter.GaussianBlur(radius))
    return np.asarray(filtered, dtype=np.float32)[pad:-pad, pad:-pad] / 255


def cover(field, threshold, steepness):
    return np.clip((field - threshold) * steepness + .5, 0, 1)


def tear_layers(rng, stress):
    layers = [Image.new("L", (SIZE, SIZE)) for _ in range(3)]
    drawers = [ImageDraw.Draw(layer) for layer in layers]

    def tear(draw, center, angle, length, width, steps):
        t = np.linspace(-.5, .5, steps)
        tangent = np.array([np.cos(angle), np.sin(angle)])
        normal = np.array([-tangent[1], tangent[0]])
        drift = np.cumsum(rng.uniform(-.6, .6, steps)) * width
        spine = center + t[:, None] * length * tangent + drift[:, None] * normal
        taper = (1 - 2 * abs(t)) ** rng.uniform(.55, 1.5)
        a = spine + (width * taper * rng.uniform(.12, 1, steps))[:, None] * normal
        b = spine - (width * taper * rng.uniform(.12, 1, steps))[:, None] * normal
        polygon = np.concatenate((a, b[::-1]))
        for dx in (-SIZE, 0, SIZE):
            for dy in (-SIZE, 0, SIZE):
                draw.polygon([tuple(p) for p in polygon + (dx, dy)], fill=255)
        return spine

    count = 0
    while count < 125:
        x, y = rng.integers(0, SIZE, 2)
        if stress[y, x] < rng.uniform(-.19, .14):
            continue
        length = rng.uniform(48, 194)
        width = rng.uniform(4, 25)
        angle = rng.normal(1.27, .50)
        spine = tear(drawers[0], (x, y), angle, length, width, 17)
        for _ in range(rng.integers(2, 6)):
            point = spine[rng.integers(2, len(spine) - 2)]
            direction = angle + rng.choice((-1, 1)) * rng.uniform(.32, 1.3)
            tear(drawers[1], point, direction, length * rng.uniform(.12, .65),
                 rng.uniform(.45, 2.1), 9)
            particle = point + rng.normal(0, 13, 2)
            tear(drawers[2], particle, direction, rng.uniform(6, 33),
                 rng.uniform(1, 4), 7)
        count += 1
    return [np.asarray(layer, dtype=np.float32) / 255 for layer in layers]


def burned_paper(paper, seed):
    rng = np.random.default_rng(seed)
    broad = noise(rng, 9, 7)
    plume = noise(rng, 28, 11)
    patch = noise(rng, 38, 31)
    chips = noise(rng, 125, 93)
    fine = noise(rng, 305, 227)
    fiber = noise(rng, 640, 440)
    grit = rng.random((SIZE, SIZE), dtype=np.float32) - .5

    heat = .25 * broad + .32 * plume + .29 * patch + .10 * chips + .04 * fine
    char = cover(heat, -.037, 9)
    breakup = .26 * plume + .43 * patch + .21 * chips + .075 * fine + .025 * grit
    torn, fissures, fragments = tear_layers(rng, breakup)
    missing = np.maximum(cover(breakup, .178, 95), torn)
    missing = blur(missing, .64)
    halo = blur(missing, 13)
    rim = blur(missing, 2.5)
    # The same directional offset passes through the complete periodic tile.
    shift = np.roll(rim, (-3, -5), axis=(0, 1))
    curl = np.clip(shift - rim, 0, 1) * (1 - missing)
    undercut = np.clip(rim - shift, 0, 1) * (1 - .45 * missing)
    heat_tint = np.clip(halo * 3.8 + cover(heat, -.07, 12) * .63, 0, 1)
    heat_tint *= (1 - char) * (1 - missing)

    luminance = paper @ np.array([.2126, .7152, .0722], dtype=np.float32)
    ink = np.clip((luminance - 130) / 43, -1.5, 1.5)
    pigment = np.clip((paper[..., 0] - paper[..., 2] - 30) / 45, -.6, 1.1)
    olive = (1 - char) * (1 - .76 * heat_tint)
    value = 63 - 44 * char + ink * (20 - 15 * char)
    value += chips * 10 + fine * 12 + fiber * 15 + grit * 8
    value -= 23 * halo + 31 * blur(fissures, .58)
    paper_color = np.stack((value + olive * 4 + 39 * heat_tint + 4 * pigment * olive,
                            value + olive * 6 + 9 * heat_tint,
                            value - olive * 7 - 4 * heat_tint), axis=-1)

    ash_field = .35 * patch + .33 * chips + .21 * fine + .11 * fiber
    ash = cover(ash_field, .135, 13)
    deposits = ash * (.22 + .78 * cover(chips + .5 * fine, .05, 3))
    substrate = 27 + 31 * deposits + 20 * fine + 22 * fiber + 10 * grit
    ash_color = np.stack((substrate + 4, substrate + 2, substrate - 1), axis=-1)
    result = paper_color + missing[..., None] * (ash_color - paper_color)
    pale_flakes = blur(fragments, .65) * (char * .6 + .4)
    residue = 11 * deposits * char + 13 * deposits * cover(grit, .24, 6)
    lip = curl * (79 + 36 * fine + 17 * fiber)
    result += (lip + residue + 36 * pale_flakes - 49 * undercut)[..., None]
    result += curl[..., None] * np.array([13, 6, -2], dtype=np.float32)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--output", type=Path, default=Path(__file__).parent / "Burned_Paper_Final")
    parser.add_argument("--seed", type=int, default=3329)
    args = parser.parse_args()
    names = ("T_Wallpaper_Burned_BC.png", "Preview_3x3.png", "Preview_5x5.png")
    paths = [args.output / name for name in names]
    if any(path.resolve() == args.source.resolve() or
           (path.exists() and path.samefile(args.source)) for path in paths):
        parser.error("An output would overwrite the source")
    with Image.open(args.source) as source:
        paper = ImageOps.fit(source.convert("RGB"), (SIZE, SIZE), Image.Resampling.LANCZOS)
        source_pixels = np.asarray(paper, dtype=np.float32)
    print("Source seam / median interior")
    seam_statistics(source_pixels)
    result = burned_paper(repair(source_pixels, .48), args.seed)
    result = choose_tile_origin(result)
    tile = Image.fromarray(np.rint(result).clip(0, 255).astype(np.uint8))
    print("Final seam / median interior")
    seam_statistics(np.asarray(tile, dtype=np.float32))
    args.output.mkdir(parents=True, exist_ok=True)
    profile = ImageCms.ImageCmsProfile(ImageCms.createProfile("sRGB")).tobytes()
    tile.save(paths[0], icc_profile=profile)
    save_preview(tile, 3, 640, paths[1])
    save_preview(tile, 5, 384, paths[2])


if __name__ == "__main__":
    main()
