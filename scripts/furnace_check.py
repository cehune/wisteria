#!/usr/bin/env python3
# white furnace test needing at least 256 spp
import sys
from pathlib import Path
from pfm_to_png import read_pfm
import numpy as np

MEAN_TOL = 0.001   # for full img
TILE_TOL = 0.02    # worst case that a grouping of pixels can have
TILE_SIZE = 8 

def main():
    # take numpy array of image rgb, norm
    img_arr = read_pfm(Path(sys.argv[1])).astype("f8")
    mean = img_arr.mean()
    h, w = img_arr.shape[0] - TILE_SIZE + 1, img_arr.shape[1] - TILE_SIZE + 1

    tile_means = []
    # select sub matrix of pixels and calculate the mean of colour
    for y in range(0, h, TILE_SIZE):
        for x in range(0, w, TILE_SIZE):
            tile = img_arr[y : y + TILE_SIZE, x : x + TILE_SIZE]
            tile_means.append(tile.mean(axis=(0, 1)))

    tiles = np.array(tile_means)
    
    ok = abs(mean - 1) < MEAN_TOL and abs(tiles - 1).max() < TILE_TOL
    print(f"mean {mean:.5f}  darkest tile {tiles.min():.5f}  brightest tile {tiles.max():.5f}  (want 1)")
    print("PASS" if ok else "FAIL")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
