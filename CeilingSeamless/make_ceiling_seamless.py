"""Repair a ceiling base-color image for tiling. Requires NumPy and Pillow."""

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


def repair(pixels, leveling, tone_scale):
    """Integrate corrected wrap gradients with a periodic Poisson solve."""
    height, width = pixels.shape[:2]
    offset = (height // 2, width // 2)
    fy = np.fft.fftfreq(height)[:, None]
    fx = np.fft.rfftfreq(width)[None, :]
    laplacian = 4 * (np.sin(np.pi * fy)**2 + np.sin(np.pi * fx)**2)
    laplacian[0, 0] = 1
    sigma = min(height, width) * tone_scale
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


def soften_panel_structure(pixels, strength):
    """Reduce the aligned beams and panel outlines without moving surface details."""
    height, width = pixels.shape[:2]
    fy = np.fft.fftfreq(height)[:, None] * height
    fx = np.fft.rfftfreq(width)[None, :] * width
    horizontal = np.exp(-0.5 * (fx / (1.6 + 0.10 * np.abs(fy)))**2)
    vertical = np.exp(-0.5 * (fy / (1.6 + 0.10 * fx))**2)
    attenuation = 1 - strength * np.maximum(horizontal, vertical)
    attenuation[0, 0] = 1
    spectrum = np.fft.rfft2(pixels, axes=(0, 1))
    return np.fft.irfft2(spectrum * attenuation[..., None], s=(height, width), axes=(0, 1))


def repair_small_mark(pixels, x, y):
    """Interpolate along the wood grain around the isolated mark."""
    height, width = pixels.shape[:2]
    radius = round(min(width, height) * .028)
    rows, cols = np.ogrid[-radius:radius + 1, -radius:radius + 1]
    mask = np.clip((1 - (np.abs(rows) + np.abs(cols)) / radius) * 8, 0, 1)
    column_slice = slice(x - radius, x + radius + 1)
    region = pixels[y - radius:y + radius + 1, column_slice]
    weight = (rows[..., None] + radius) / (2 * radius)
    estimate = (1 - weight) * pixels[y - radius, column_slice] + weight * pixels[y + radius, column_slice]
    region += mask[..., None] * (estimate - region)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parent)
    parser.add_argument("--leveling", type=float, default=.96,
                        help="Fraction of broad illumination variation to remove")
    parser.add_argument("--tone-scale", type=float, default=.012,
                        help="Tone filter radius as a fraction of the shorter side")
    parser.add_argument("--detail-limit", type=float, default=9,
                        help="Soft contrast limit for prominent marks, in 8-bit levels; 0 disables")
    parser.add_argument("--trim-x", type=float, default=.055,
                        help="Fraction to trim from each side before repairing")
    parser.add_argument("--panel-softening", type=float, default=0,
                        help="Fraction of aligned panel and beam structure to suppress")
    parser.add_argument("--repair-mark", type=int, nargs=2, metavar=("X", "Y"),
                        help="Pixel center of an isolated mark to interpolate")
    parser.add_argument("--edge-band", type=float, default=0,
                        help="Fraction of each dimension where seam correction may extend")
    args = parser.parse_args()
    if not 0 <= args.edge_band <= .5:
        parser.error("--edge-band must be in [0, .5]")
    if not 0 <= args.panel_softening <= 1:
        parser.error("--panel-softening must be in [0, 1]")
    if not 0 <= args.leveling <= 1:
        parser.error("--leveling must be in [0, 1]")
    if not 0 < args.tone_scale <= .5:
        parser.error("--tone-scale must be in (0, 0.5]")
    if args.detail_limit < 0:
        parser.error("--detail-limit must be nonnegative")
    if not 0 <= args.trim_x < .5:
        parser.error("--trim-x must be in [0, 0.5)")
    names = ("Burned_Ceiling_Seamless.png", "Ceiling_Preview_3x3.png",
             "Ceiling_Preview_5x5.png")
    paths = [args.output / name for name in names]
    if any(path.resolve() == args.source.resolve() or
           (path.exists() and path.samefile(args.source)) for path in paths):
        parser.error("An output would overwrite the source")
    with Image.open(args.source) as source:
        trim = round(source.width * args.trim_x)
        if min(source.width - 2 * trim, source.height) < 8:
            parser.error("The source must be at least 8 pixels on each axis")
        original = np.asarray(source.convert("RGB"), dtype=np.float32)
        pixels = original[:, trim:source.width - trim]

    # Correct at source resolution, then resample with samples across every join.
    if args.repair_mark:
        x, y = args.repair_mark
        radius = round(min(source.width, source.height) * .028)
        if radius < 1 or not (radius <= x < source.width - radius and radius <= y < source.height - radius):
            parser.error("Repair mark must be far enough from the image edges")
        pixels = original.copy()
        repair_small_mark(pixels, x, y)
        pixels = pixels[:, trim:source.width - trim]
    result = repair(pixels, args.leveling, args.tone_scale)
    if args.edge_band:
        height, width = pixels.shape[:2]
        row, column = np.ogrid[:height, :width]
        edge_distance = np.minimum(np.minimum(row, height - 1 - row) / height,
                                   np.minimum(column, width - 1 - column) / width)
        blend = np.clip(edge_distance / args.edge_band, 0, 1)
        blend = blend**2 * (3 - 2 * blend)
        result += blend[..., None] * (pixels - result)
    if args.panel_softening:
        result = soften_panel_structure(result, args.panel_softening)
    if args.detail_limit:
        # Compress prominent marks while leaving low-contrast grain and hue intact.
        luminance = result @ np.array([.2126, .7152, .0722], dtype=np.float32)
        detail = luminance - luminance.mean()
        softened = args.detail_limit * np.arcsinh(detail / args.detail_limit)
        softened += detail.mean() - softened.mean()
        result += (softened - detail)[..., None]
    tile_size = 2048
    source_height, source_width = pixels.shape[:2]
    pad = max(4, int(np.ceil(4 * max(source_width, source_height) / tile_size)))
    padded = np.pad(result, ((pad, pad), (pad, pad), (0, 0)), mode="wrap")
    channels = [
        np.asarray(Image.fromarray(plane).resize(
            (tile_size, tile_size), Image.Resampling.LANCZOS,
            box=(pad, pad, pad + source_width, pad + source_height)))
        for plane in np.moveaxis(padded, -1, 0)
    ]
    tile = Image.fromarray(np.rint(np.stack(channels, axis=-1)).clip(0, 255).astype(np.uint8))
    print("Source seam / median interior (8-bit levels at source resolution)")
    seam_statistics(original)
    print("Output seam / median interior (8-bit levels at 2048 px)")
    seam_statistics(np.asarray(tile, dtype=np.float32))

    args.output.mkdir(parents=True, exist_ok=True)
    tile.save(paths[0])
    save_preview(tile, 3, 512, paths[1])
    save_preview(tile, 5, 256, paths[2])


if __name__ == "__main__":
    main()
