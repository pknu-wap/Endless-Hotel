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
    while count < 27:
        x, y = rng.integers(0, SIZE, 2)
        if stress[y, x] < rng.uniform(-.14, .07):
            continue
        length = rng.uniform(175, 490)
        width = rng.uniform(10, 29) if count > 8 else rng.uniform(27, 52)
        angle = rng.normal(1.37, .53)
        spine = tear(drawers[0], (x, y), angle, length, width, 27)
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

    # Mix upright soot streaks with broken diagonals and finer paper grain.
    streak = noise(rng, 47, 12)
    # Form continuous burn fronts from coarse periodic fields. Fine texture
    # remains in the paper and ash layers instead of fragmenting the burn mask.
    mass = noise(rng, 4, 3)
    lobes = noise(rng, 7, 5)
    heat = .53 * mass + .39 * lobes + .060 * broad + .015 * plume + .005 * patch
    severe_cutoff = float(np.quantile(heat, .25))
    char = cover(heat, severe_cutoff - .035, 8)
    front = cover(heat, severe_cutoff - .105, 18) * (1 - char)
    print(f"Severe char coverage (char >= 0.78): {np.mean(char >= .78):.1%}")
    breakup = .28 * plume + .32 * patch + .23 * streak + .12 * chips + .05 * fine
    torn, fissures, fragments = tear_layers(rng, heat)
    # Uneven erosion takes small bites from the torn silhouettes.
    missing = blur(torn * cover(chips + .35 * fine, -.36, 10), .68)
    halo = blur(missing, 14)
    edge = blur(missing, 1.6)
    shifted = np.roll(edge, (-3, -6), axis=(0, 1))
    curl = np.clip(shifted - edge, 0, 1) * (1 - .85 * missing)
    undercut = np.clip(edge - shifted, 0, 1)

    luminance = paper @ np.array([.2126, .7152, .0722], dtype=np.float32)
    ink = np.clip((luminance - 129) / 44, -1.35, 1.35)
    pigment = np.clip((paper[..., 0] - paper[..., 2] - 28) / 42, -.7, 1)
    olive = (1 - char) * (1 - front)
    warm = front * (1 - .65 * halo) * .66 + (1 - missing) * halo * .40
    value = 69 - 45 * char + ink * (21 - 15 * char)
    value += streak * 9 + chips * 9 + fine * 9 + fiber * 8 + grit * 4
    value -= halo * 18 + blur(fissures, .57) * (18 + 14 * char)
    paper_color = np.stack((value + 28 * warm + 2 * olive + pigment * (1 - char) * 6,
                            value + 7 * warm + 5 * olive,
                            value - 8 * warm - 7 * olive), axis=-1)

    # Ash follows streaks and worn paper grain, with subdued diffuse deposits.
    deposits = cover(.55 * streak + .25 * plume + .20 * breakup + .08 * fine, .13, 7) * cover(chips + .42 * fiber, -.07, 2.7)
    substrate = 30 + streak * 10 + chips * 12 + fine * 11 + fiber * 10 + 22 * deposits
    backing = np.stack((substrate + 3, substrate + 1, substrate - 2), axis=-1)
    result = paper_color + missing[..., None] * (backing - paper_color)
    residue = 12 * deposits * char + 15 * blur(fragments, .72) * (.45 + char)
    lip = curl * (75 + 34 * fine + 36 * chips)
    result += (lip + residue - 42 * undercut)[..., None]
    result += curl[..., None] * np.array([16, 7, -3], dtype=np.float32)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--output", type=Path, default=Path(__file__).parent / "Victorian_Extensive_Fire_Damage")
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
