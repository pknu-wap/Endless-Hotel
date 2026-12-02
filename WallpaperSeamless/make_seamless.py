"""Make an RGB tile and tiled previews. Requires NumPy and Pillow."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image


def seam_statistics(pixels):
    """Each pair is the seam measurement and median interior measurement."""
    y = pixels @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
    for axis, label in enumerate(("top/bottom", "left/right")):
        rgb = np.moveaxis(pixels, axis, 0)
        lum = np.moveaxis(y, axis, 0)
        color_step = np.abs(rgb - np.roll(rgb, 1, axis=0)).mean(axis=(1, 2))
        step = lum - np.roll(lum, 1, axis=0)
        rate = np.abs(step).mean(axis=1)
        curvature = np.abs(step - np.roll(step, -1, axis=0)).mean(axis=1)
        span = min(32, len(lum) // 4)
        band_step = np.abs(
            sum(np.roll(lum, -i, axis=0) for i in range(span))
            - sum(np.roll(lum, i + 1, axis=0) for i in range(span))
        ).mean(axis=1) / span
        metrics = {"RGB": color_step, "luma": rate, "slope change": curvature,
                   "band luma": band_step}
        for metric, values in metrics.items():
            seam = max(values[-1], values[0]) if metric == "slope change" else values[0]
            print(f"  {label:11} {metric:12} {seam:.2f} / {np.median(values[1:]):.2f}")
    dy, dx = min(32, y.shape[0] // 4), min(32, y.shape[1] // 4)
    corners = y[np.ix_(np.r_[-dy:0, :dy], np.r_[-dx:0, :dx])]
    print(f"  corner crossing luma: {np.abs(np.diff(corners, axis=0)[dy-1]).mean():.2f}"
          f" / {np.abs(np.diff(corners, axis=1)[:, dx-1]).mean():.2f} (vertical / horizontal)")


def repair(pixels, leveling):
    """Integrate corrected wrap gradients with a periodic Poisson solve."""
    height, width = pixels.shape[:2]
    offset = (height // 2, width // 2)
    fy = np.fft.fftfreq(height)[:, None]
    fx = np.fft.rfftfreq(width)[None, :]
    laplacian = 4 * (np.sin(np.pi * fy)**2 + np.sin(np.pi * fx)**2)
    laplacian[0, 0] = 1
    sigma = min(height, width) / 12
    lowpass = np.exp(-2 * np.pi**2 * sigma**2 * (fy**2 + fx**2))
    lowpass[0, 0] = 0
    result = np.empty_like(pixels)
    for channel in range(pixels.shape[2]):
        plane = np.roll(pixels[..., channel], offset, axis=(0, 1))
        correction = np.zeros_like(plane)
        for axis, seam in enumerate(offset):
            data = np.moveaxis(plane, axis, 0)
            rhs = np.moveaxis(correction, axis, 0)
            current = data[seam] - data[seam - 1]
            continued = 0.5 * (data[seam - 1] - data[seam - 2]
                               + data[seam + 1] - data[seam])
            rhs[seam] += continued - current
            rhs[seam - 1] -= continued - current
        spectrum = np.fft.rfft2(plane) + np.fft.rfft2(correction) / laplacian
        corrected = np.fft.irfft2(spectrum * (1 - leveling * lowpass), s=plane.shape)
        result[..., channel] = np.roll(corrected, (-offset[0], -offset[1]), axis=(0, 1))
    return result


def periodic_noise(rng, cells, size):
    grid = rng.random((cells, cells), dtype=np.float32)
    padded = np.pad(grid, 2, mode="wrap")
    image = Image.fromarray(padded)
    return np.asarray(image.resize((size, size), Image.Resampling.BICUBIC,
                                   box=(2, 2, cells + 2, cells + 2)))


def tear_masks(size, rng):
    """Rasterize tapered tears on a torus, including all crossed boundaries."""
    from PIL import ImageDraw

    raster_size = 2 * size
    layers = [Image.new("L", (raster_size, raster_size)) for _ in range(2)]
    draws = [ImageDraw.Draw(layer) for layer in layers]
    for index in range(235):
        length = rng.uniform(.065, .245) if index < 28 else rng.uniform(.006, .085)
        width = length * rng.uniform(.012, .16)
        if index < 28:
            width += rng.uniform(.003, .014)
        angle = rng.normal(1.10, .52)
        tangent = np.array([np.cos(angle), np.sin(angle)])
        normal = np.array([-tangent[1], tangent[0]])
        center = rng.random(2)
        steps = 19 if index < 28 else 9
        t = np.linspace(0, 1, steps)
        taper = np.sin(np.pi * t)**rng.uniform(.72, 2.1)
        drift = np.cumsum(rng.normal(0, .14, steps)) * width
        spine = center + (t[:, None] - .5) * length * tangent + drift[:, None] * normal
        left = spine + (width * taper * rng.uniform(.15, 1, steps))[:, None] * normal
        right = spine - (width * taper * rng.uniform(.15, 1, steps))[:, None] * normal
        polygon = np.concatenate((left, right[::-1]))
        draw = draws[index >= 28]
        weight = int(rng.integers(145, 256))
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                points = (polygon + (dx, dy)) * raster_size
                draw.polygon([tuple(point) for point in points], fill=weight)
    return [np.asarray(layer.resize((size, size), Image.Resampling.BOX), dtype=np.float32)
            / 255 for layer in layers]


def char_wallpaper(paper, seed):
    """Layer heat discoloration, tapered torn paper, char and fine ash."""
    size = paper.shape[0]
    rng = np.random.default_rng(seed)
    n = {cells: periodic_noise(rng, cells, size)
         for cells in (5, 11, 24, 49, 105, 245, 510)}
    fibers = rng.random((size, size), dtype=np.float32)
    fibers = .60 * fibers + .25 * np.roll(fibers, 1, axis=0) + .15 * np.roll(fibers, 2, axis=0)
    grain = .50 * n[245] + .32 * n[510] + .18 * fibers
    heat = (.24 * n[5] + .34 * n[11] + .19 * n[24] + .10 * n[49]
            + .07 * n[105] + .04 * n[245] + .02 * n[510])
    char = np.clip((heat - .35) / .28, 0, 1)
    front = np.clip((heat - .455) * 25, 0, 1) * (1 - np.clip((heat - .54) * 14, 0, 1))
    pattern = (paper @ np.array([.2126, .7152, .0722], dtype=np.float32) - 134) / 48
    pattern = np.clip(pattern, -1.5, 1.5)
    value = 51 - 31 * char + (13 - 11 * char) * pattern
    value += 29 * (grain - .5) + 13 * (n[105] - .5) + 13 * front

    tears, fissures = tear_masks(size, rng)
    # Reveal substrate under the openings. Nested, offset lips trace one side.
    openness = tears * (.56 + .44 * char)
    shadow_scale = max(1, round(size / 510))
    curl_scale = max(1, round(size / 245))
    shadow = np.clip(np.roll(tears, (shadow_scale, shadow_scale), axis=(0, 1)) - tears, 0, 1)
    inner_lip = np.clip(tears - np.roll(tears, (-shadow_scale, -shadow_scale), axis=(0, 1)), 0, 1)
    outer_lip = np.clip(np.roll(tears, (-curl_scale, -curl_scale), axis=(0, 1)) - tears, 0, 1)
    substrate = 11 + 11 * n[105] + 21 * (grain - .5)
    value += openness * (substrate - value)
    value -= shadow * 21 + fissures * (.31 + .48 * char) * 36
    value += (inner_lip * 41 + outer_lip * 17) * (.45 + .55 * n[105])

    # Ash settles in broken streaks and sparse specks on matte char.
    dust = np.clip((.52 * n[105] + .27 * n[245] + .21 * n[510] - .52) * 4, 0, 1)
    ash = dust * (.24 + .76 * np.maximum(char, outer_lip)) * (1 - .75 * openness)
    specks = np.clip((fibers - .71) * 5, 0, 1) * ash
    value += 16 * ash + 60 * specks
    ember_stain = (.28 * (1 - char) + .72 * front) * (1 - openness) * (1 - .65 * ash)
    olive = (1 - char)**1.5 * (1 - .8 * front) * (1 - openness) * (1 - .75 * ash)
    return np.stack((value + 22 * ember_stain + 4 * olive,
                     value + 7 * ember_stain + 15 * olive,
                     value + ember_stain + 2 * ash - 12 * olive), axis=-1)


def save_preview(tile, count, tile_size, path):
    # Filter across the repeated joins as well as within each tile.
    width, height = tile.size
    pad = 32
    padded = Image.fromarray(np.pad(np.asarray(tile), ((pad, pad), (pad, pad), (0, 0)),
                                   mode="wrap"))
    reduced = padded.resize((tile_size, tile_size), Image.Resampling.LANCZOS,
                            box=(pad, pad, width + pad, height + pad))
    preview = Image.new("RGB", (tile_size * count, tile_size * count))
    for row in range(count):
        for col in range(count):
            preview.paste(reduced, (col * tile_size, row * tile_size))
    preview.save(path)


def choose_tile_origin(pixels):
    """Keep broad soot transitions away from joins at preview scales."""
    luma = pixels @ np.array([.2126, .7152, .0722], dtype=np.float32)
    candidates = []
    for axis in (0, 1):
        plane = np.moveaxis(luma, axis, 0)
        count = len(plane)
        score = np.zeros(count)
        slope = plane - np.roll(plane, 1, axis=0)
        bend = np.abs(slope - np.roll(slope, -1, axis=0)).mean(axis=1)
        adjacent_bend = np.maximum(bend, np.roll(bend, 1))
        score += 2 * np.maximum(adjacent_bend / max(np.median(bend), .01) - .95, 0)**2
        for span in (1, 8, 32, 64):
            if span > count // 4:
                continue
            wrapped = np.concatenate((plane[-span:], plane, plane[:span]))
            integral = np.pad(np.cumsum(wrapped, axis=0, dtype=np.float64), ((1, 0), (0, 0)))
            delta = integral[2 * span:2 * span + count] - 2 * integral[span:span + count]
            delta += integral[:count]
            levels = np.abs(delta).mean(axis=1) / span
            score += (levels / max(np.median(levels), .01) - .85)**2
        candidates.append([(int(index), score[index]) for index in np.argsort(score)[:16]])
    height, width = luma.shape
    offsets = np.arange(-16, 16)

    def corner_cost(pair):
        (row, row_score), (col, col_score) = pair
        cols = (col + offsets) % width
        rows = (row + offsets) % height
        vertical = np.abs(luma[row, cols] - luma[row - 1, cols]).mean()
        horizontal = np.abs(luma[rows, col] - luma[rows, col - 1]).mean()
        return row_score + col_score + .04 * max(vertical, horizontal)

    row, col = min(((r, c) for r in candidates[0] for c in candidates[1]), key=corner_cost)
    return np.roll(pixels, (-row[0], -col[0]), axis=(0, 1))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--output", type=Path, default=Path.cwd())
    parser.add_argument("--size", type=int, default=2048)
    parser.add_argument("--leveling", type=float, default=.6)
    parser.add_argument("--char", action="store_true", help="Apply procedural burn to clean paper")
    parser.add_argument("--seed", type=int, default=45)
    args = parser.parse_args()
    if args.size < 8 or not 0 <= args.leveling <= 1:
        parser.error("--size must be at least 8 and --leveling must be in [0, 1]")
    args.output.mkdir(parents=True, exist_ok=True)
    names = ("Burned_Wallpaper_Seamless.png", "Preview_3x3.png", "Preview_5x5.png")
    paths = [args.output / name for name in names]
    if any(path.resolve() == args.source.resolve() or
           (path.exists() and path.samefile(args.source)) for path in paths):
        parser.error("An output would overwrite the source")
    with Image.open(args.source) as source:
        source = source.convert("RGB")
        source.thumbnail((args.size, args.size), Image.Resampling.LANCZOS)
        if source.size != (args.size, args.size):
            scale = args.size / min(source.size)
            source = source.resize(tuple(round(dim * scale) for dim in source.size),
                                   Image.Resampling.LANCZOS)
            x, y = ((dim - args.size) // 2 for dim in source.size)
            source = source.crop((x, y, x + args.size, y + args.size))
        pixels = np.array(source, dtype=np.float32)
    print("Input: seam / median interior (8-bit levels)")
    seam_statistics(pixels)
    result = repair(pixels, args.leveling)
    if args.char:
        result = char_wallpaper(result, args.seed)
        result = choose_tile_origin(repair(result, .28))
    tile = Image.fromarray(np.rint(result).clip(0, 255).astype(np.uint8))
    print("Output: seam / median interior (8-bit levels)")
    seam_statistics(np.array(tile, dtype=np.float32))
    tile.save(paths[0])
    save_preview(tile, 3, 512, paths[1])
    save_preview(tile, 5, 256, paths[2])


if __name__ == "__main__":
    main()
