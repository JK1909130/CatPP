#!/usr/bin/env python3
"""Turns the smug cat photo into the ASCII art pwint prints (src/generation.hpp, cat_art).

usage: python3 tools/photo_to_ascii.py smug_cat.png [width]     (needs: pip install opencv-python numpy)

How it works:
  1. a traced outline of the cat's head masks out the background (the beige wall
     is almost as bright as the white fur, so automatic background removal fails)
  2. "ink" = how much darker a pixel is than its surroundings (so features like eyes,
     nose and the mouth line show, while smooth shading and white fur stay blank),
     plus extra ink for truly dark pixels (the eyes) and for pink (the nose)
  3. each character cell gets a character from a density ramp by its average ink;
     where there's no ink but a strong edge (eyebrow folds), a / \\ | _ along the edge;
     cells on the mask's border get an outline character the same way
The outline points are for an 860x860 image; they're scaled if yours is a different size.
"""
import sys

import cv2
import numpy as np

OUTLINE_860 = [(0, 165), (60, 190), (120, 228), (260, 215), (420, 205), (500, 185), (560, 140),
               (640, 100), (700, 95), (705, 140), (690, 240), (700, 330), (715, 470), (735, 600),
               (770, 720), (800, 800), (820, 860), (0, 860)]
RAMP = " .:-=+*#%@"
CROP_BOTTOM_860 = 760   # cut off below the chin


def orient(gx, gy):
    """character for a line perpendicular to the gradient (gx, gy)"""
    a = (np.degrees(np.arctan2(gy, gx)) + 180) % 180
    if a < 22.5 or a >= 157.5:
        return "|"
    if a < 67.5:
        return "\\"
    if a < 112.5:
        return "_"
    return "/"


def convert(path, width=60):
    img = cv2.imread(path)
    h0, w0 = img.shape[:2]
    sx, sy = w0 / 860, h0 / 860
    gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY).astype(np.float32)
    b, g, r = [img[:, :, i].astype(np.float32) for i in range(3)]

    mask = np.zeros((h0, w0), np.uint8)
    cv2.fillPoly(mask, [np.array([(x * sx, y * sy) for x, y in OUTLINE_860], np.int32)], 255)

    local = cv2.GaussianBlur(gray, (0, 0), 8 * sx)
    darker_than_around = np.clip((local - gray) / 40, 0, 1)
    really_dark = np.clip((200 - gray) / 120, 0, 1)
    pink = np.clip(((r - g) - 18) / 30, 0, 1)
    ink = np.clip(np.maximum(darker_than_around, 0.9 * really_dark ** 2) + 0.6 * pink, 0, 1)

    blur = cv2.GaussianBlur(gray, (0, 0), 2.5 * sx)
    gx = cv2.Sobel(blur, cv2.CV_32F, 1, 0, ksize=3)
    gy = cv2.Sobel(blur, cv2.CV_32F, 0, 1, ksize=3)
    edge = np.hypot(gx, gy)
    edge = np.clip(edge / np.percentile(edge[mask > 0], 98), 0, 1)
    mb = cv2.GaussianBlur(mask.astype(np.float32), (0, 0), 2)
    mgx = cv2.Sobel(mb, cv2.CV_32F, 1, 0, ksize=5)
    mgy = cv2.Sobel(mb, cv2.CV_32F, 0, 1, ksize=5)

    bottom = int(CROP_BOTTOM_860 * sy)
    rows = int(width * bottom / w0 * 0.5)   # terminal cells are about twice as tall as wide
    cw, ch = w0 / width, bottom / rows
    thr = 0.15
    out = []
    for rr in range(rows):
        line = ""
        for c in range(width):
            y0, y1, x0, x1 = int(rr * ch), int((rr + 1) * ch), int(c * cw), int((c + 1) * cw)
            m = mask[y0:y1, x0:x1].mean() / 255
            if m < 0.15:
                line += " "
            elif m < 0.85:
                line += orient(mgx[y0:y1, x0:x1].sum(), mgy[y0:y1, x0:x1].sum())
            else:
                d = ink[y0:y1, x0:x1].mean() ** 0.9
                if d > thr:
                    line += RAMP[min(len(RAMP) - 1, int((d - thr) / (1 - thr) * len(RAMP)))]
                elif edge[y0:y1, x0:x1].mean() > 0.45:
                    line += orient(gx[y0:y1, x0:x1].sum(), gy[y0:y1, x0:x1].sum())
                else:
                    line += " "
        out.append(line.rstrip())
    while out and not out[0].strip():
        out.pop(0)
    return out


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    print("\n".join(convert(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 60)))
