#!/usr/bin/env python3
import sys
from pathlib import Path
import numpy as np
from PIL import Image


def read_pfm(file_path: Path) -> np.ndarray:
    """Reads a color (PF) or grayscale (Pf) PFM image into a float32 numpy array."""
    with open(file_path, "rb") as f:
        # read magic header
        header = f.readline().decode("ascii").strip()
        if header not in ("PF", "Pf"):
            raise ValueError(f"Invalid PFM header: {header}")

        channels = 3 if header == "PF" else 1

        # read dimens and skip any comments
        dims_line = f.readline().decode("ascii").strip()
        while dims_line.startswith("#"):
            dims_line = f.readline().decode("ascii").strip()
        width, height = map(int, dims_line.split())

        # I hear a negative value indicates little-endian
        scale = float(f.readline().decode("ascii").strip())
        endian = "<" if scale < 0 else ">"

        # binary floating point pixel data
        data = np.frombuffer(f.read(), dtype=f"{endian}f")
        if data.size != width * height * channels:
            raise ValueError("Pixel data size does not match header metadata.")

        # Reshape array
        if channels == 3:
            image = data.reshape((height, width, 3))
        else:
            image = data.reshape((height, width))

        # PFM stores rows bottom-to-top; flip vertically for PNG/standard display
        return np.flipud(image)

# equal to engine/shading/common/ToneMap.h
# so this should match specifically
# since the headless path is specifically based on the accumulation texture, it doesn't
# have tone mapping built in
def tone_map_neutral(c: np.ndarray) -> np.ndarray:
    """"""
    start, fade = 0.8 - 0.04, 0.15
    low = c.min(axis=-1, keepdims=True)
    c = c - np.where(low < 0.08, low - 6.25 * low * low, 0.04)

    peak = c.max(axis=-1, keepdims=True)
    squeezed = np.maximum(peak, start)  # avoids dividing by zero where the curve isn't used
    d = 1.0 - start
    new_peak = 1.0 - d * d / (squeezed + d - start)
    t = 1.0 - 1.0 / (fade * (squeezed - new_peak) + 1.0)
    bright = c * (new_peak / squeezed) * (1.0 - t) + new_peak * t
    return np.where(peak < start, c, bright)


def linear_to_srgb(c: np.ndarray) -> np.ndarray:
    c = np.clip(c, 0.0, 1.0)
    return np.where(c > 0.0031308, 1.055 * np.power(c, 1.0 / 2.4) - 0.055, c * 12.92)


def main():
    if len(sys.argv) < 2:
        print("Usage: python scripts/pfm_to_png.py <path_to_pfm>")
        sys.exit(1)

    pfm_path = Path(sys.argv[1]).resolve()
    if not pfm_path.is_file():
        print(f"Error: File '{pfm_path}' not found.")
        sys.exit(1)

    # Output directory relative to script: repo_root/scripts/outputs
    script_dir = Path(__file__).resolve().parent
    output_dir = script_dir / "outputs/pfm_to_png/"
    output_dir.mkdir(parents=True, exist_ok=True)

    output_png = output_dir / f"{pfm_path.stem}.png"

    print(f"Reading PFM: {pfm_path.name}")
    hdr_data = read_pfm(pfm_path)

    # 1. Clamp negative values caused by Monte Carlo sample noise
    hdr_data = np.maximum(hdr_data, 0.0)

    # 2. Tone map (compresses HDR values > 1.0 down into printable range)
    if hdr_data.ndim == 2:  # grayscale: the curve needs three channels
        hdr_data = np.repeat(hdr_data[..., None], 3, axis=-1)
    tonemapped = tone_map_neutral(hdr_data)

    # 3. Linear space -> sRGB display space
    srgb = linear_to_srgb(tonemapped)

    # 4. Scale to 8-bit uint8 [0, 255]
    ldr_data = (srgb * 255.0).clip(0, 255).astype(np.uint8)

    # Save PNG
    img = Image.fromarray(ldr_data)
    img.save(output_png)

    print(f"Saved PNG to: {output_png}")


if __name__ == "__main__":
    main()