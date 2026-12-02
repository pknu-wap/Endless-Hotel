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


def peel_layers(rng, char, heat):
    """Draw tapered, curved paper flakes with periodic copies at the joins."""
    masks = [Image.new("L", (SIZE, SIZE)) for _ in range(2)]
    draws = [ImageDraw.Draw(mask) for mask in masks]
    for index in range(112):
        for _ in range(80):
            x, y = rng.integers(0, SIZE, 2)
            if char[y, x] > .36 and heat[y, x] < .24:
                break
        large = index < 9
        length = rng.uniform(54, 149) if large else rng.uniform(8, 43)
        width = length * rng.uniform(.16, .35)
        angle = rng.normal(1.32, .86)
        tangent = np.array([np.cos(angle), np.sin(angle)])
        normal = np.array([-tangent[1], tangent[0]])
        t = np.linspace(0, 1, 13)
        curve = np.sin(np.pi * t)
        center = (x, y) + ((t - .5) * length)[:, None] * tangent
        center += (curve * width * rng.uniform(-.75, .75))[:, None] * normal
        taper = curve ** .72 * (.55 + .45 * t)
        torn_edge = center + (width * taper * rng.uniform(.67, 1.27, len(t)))[:, None] * normal
        hinge = center - (width * taper * .29)[:, None] * normal
        opening = np.concatenate((torn_edge, hinge[::-1]))
        flap = np.concatenate((torn_edge + (curve * width * .45)[:, None] * normal,
                               torn_edge[::-1]))
        for dx in (-SIZE, 0, SIZE):
            for dy in (-SIZE, 0, SIZE):
                for draw, polygon, tone in zip(draws, (opening, flap), (235, 219)):
                    draw.polygon([tuple(p) for p in polygon + (dx, dy)], fill=tone)
    return [blur(np.asarray(mask, dtype=np.float32) / 255, .72) for mask in masks]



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
    cutoff = float(np.quantile(heat, .25))
    # Break up the contour at brush scale without splitting the main burn masses.
    reach = heat + .038 * plume + .031 * patch + .018 * streak + .009 * chips
    char = cover(reach, cutoff - .035, 8)
    print(f"Severe char coverage (char >= 0.78): {np.mean(char >= .78):.1%}")
    scorch = cover(reach + .052 * patch, cutoff - .139, 15) * (1 - char)
    smoke = cover(reach + .057 * plume - .030 * patch, cutoff - .069, 11)
    ash = cover(.46 * plume + .30 * streak + .19 * patch + .05 * chips, .031, 7)
    ash *= smoke * (.25 + .75 * cover(reach, cutoff - .01, 4))

    luminance = paper @ np.array([.2126, .7152, .0722], dtype=np.float32)
    ink = np.clip((luminance - 129) / 44, -1.35, 1.35)
    pigment = np.clip((paper[..., 0] - paper[..., 2] - 28) / 42, -.7, 1)
    grain = 8 * chips + 6 * fine + 5 * fiber + 2 * grit
    brushed = 7 * plume + 9 * streak + 9 * patch + 5 * broad
    value = 65 - 38 * char - 7 * smoke + grain + brushed
    value += ink * (19 - 14 * char) + 10 * ash
    olive = (1 - scorch) * (1 - char)
    heat_tint = 16 * scorch + char * np.maximum(8 * plume - 3 * streak, 0)
    result = np.stack((value + olive * 2 + heat_tint + pigment * (5 - 3 * char),
                       value + olive * 5 + heat_tint * .23,
                       value - olive * 8 - heat_tint * .34 + 3 * ash), axis=-1)

    opening, flap = peel_layers(rng, char, reach)
    bed = 25 + 9 * ash + .55 * brushed + .65 * grain
    exposed = np.stack((bed + 5, bed + 2, bed - 1), axis=-1)
    result += opening[..., None] * (exposed - result)
    soft_flap = blur(flap, 2.1)
    shading = soft_flap - np.roll(soft_flap, (2, 3), axis=(0, 1))
    lip = np.clip(shading, 0, 1)
    shadow = np.clip(-shading, 0, 1) * (1 - flap)
    face = 39 + 9 * scorch + 8 * ash + 6 * ink + .6 * brushed + .8 * grain
    peeled = np.stack((face + 8, face + 4, face - 1), axis=-1)
    result += flap[..., None] * (peeled - result)
    result += (25 * lip - 17 * shadow)[..., None]
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--output", type=Path, default=Path(__file__).parent / "Victorian_Scorched_Paper")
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
