#!/usr/bin/env python3
"""
Generate native Sailfish OS Silica-style PNG app icons for harbour-chime
(86x86, 108x108, 128x128, 172x172) using pure Python standard library.

Design: Sailfish squircle/teardrop-inspired rounded badge with a crisp brass/ivory
chime bell silhouette and acoustic wave arcs so it looks right at home on Sailfish OS 5.3.
"""

import math
import os
import struct
import zlib


SIZES = (86, 108, 128, 172)


def _png_chunk(chunk_type: bytes, data: bytes) -> bytes:
    chunk = chunk_type + data
    crc = zlib.crc32(chunk) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + chunk + struct.pack(">I", crc)


def _write_png(path: str, width: int, height: int, rgba_rows: list) -> None:
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    raw = bytearray()
    for row in rgba_rows:
        raw.append(0)  # Filter type 0 (None)
        raw.extend(row)

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    png = (
        b"\x89PNG\r\n\x1a\n"
        + _png_chunk(b"IHDR", ihdr)
        + _png_chunk(b"IDAT", zlib.compress(bytes(raw), 9))
        + _png_chunk(b"IEND", b"")
    )
    with open(path, "wb") as f:
        f.write(png)


def _smoothstep(edge0: float, edge1: float, x: float) -> float:
    t = max(0.0, min(1.0, (x - edge0) / max(1e-6, edge1 - edge0)))
    return t * t * (3.0 - 2.0 * t)


def _blend(dst, src):
    """Alpha-composite src (r,g,b,a in 0..1) over dst (r,g,b,a in 0..1)."""
    sr, sg, sb, sa = src
    dr, dg, db, da = dst
    out_a = sa + da * (1.0 - sa)
    if out_a <= 1e-6:
        return (0.0, 0.0, 0.0, 0.0)
    out_r = (sr * sa + dr * da * (1.0 - sa)) / out_a
    out_g = (sg * sa + dg * da * (1.0 - sa)) / out_a
    out_b = (sb * sa + db * da * (1.0 - sa)) / out_a
    return (out_r, out_g, out_b, out_a)


def _render_icon(size: int) -> list:
    rows = []
    aa = 1.6 / size

    for py in range(size):
        row = bytearray()
        # Normalized coords in [-1, 1]
        y = ((py + 0.5) / size) * 2.0 - 1.0
        for px in range(size):
            x = ((px + 0.5) / size) * 2.0 - 1.0

            # Sailfish-style asymmetric badge: rounded square with sharp bottom-left corner
            # Approximated with superellipse + corner rounding
            r_rad = math.hypot(x, y)
            # Soft squircle mask (radius ~0.92)
            box_d = max(abs(x), abs(y)) - 0.88
            # Round top-left, top-right, bottom-right; slightly tighter bottom-left like Sailfish icons
            corner_r = 0.24 if (x < 0 and y > 0) else 0.44
            qx = max(abs(x) - (0.88 - corner_r), 0.0)
            qy = max(abs(y) - (0.88 - corner_r), 0.0)
            sdf_bg = math.hypot(qx, qy) - corner_r
            if box_d > 0.0 and qx == 0.0 and qy == 0.0:
                sdf_bg = box_d

            bg_alpha = 1.0 - _smoothstep(-aa, aa, sdf_bg)
            # Deep coastal teal-navy gradient matching Sailfish aesthetic
            grad = max(0.0, min(1.0, (y + 1.0) * 0.5))
            bg_r = 0.07 + 0.07 * (1.0 - grad)
            bg_g = 0.25 + 0.23 * (1.0 - grad)
            bg_b = 0.36 + 0.22 * (1.0 - grad)
            col = (bg_r, bg_g, bg_b, bg_alpha)

            # Subtle inner rim highlight
            rim = _smoothstep(-0.06, -0.02, sdf_bg) * (1.0 - _smoothstep(-0.01, 0.01, sdf_bg))
            if rim > 0.0 and bg_alpha > 0.0:
                col = _blend(col, (0.65, 0.90, 0.96, rim * 0.28 * bg_alpha))

            # Crisp minimalist chime bell + sound wave arcs in warm ivory/gold
            # Bell dome: centered at (0, -0.10), widens gently toward y = 0.32
            bell_alpha = 0.0
            if -0.44 <= y <= 0.34:
                if y < -0.12:
                    # Top dome circle
                    d_dome = math.hypot(x, (y + 0.12) * 1.02) - 0.29
                    bell_alpha = max(bell_alpha, 1.0 - _smoothstep(-aa, aa, d_dome))
                else:
                    # Flared skirt
                    t = (y + 0.12) / 0.46
                    half_w = 0.29 + 0.13 * (t * t)
                    d_skirt = abs(x) - half_w
                    bell_alpha = max(bell_alpha, 1.0 - _smoothstep(-aa, aa, d_skirt))

            # Bottom rim flare of bell
            d_lip = math.hypot(max(abs(x) - 0.41, 0.0), y - 0.33) - 0.045
            bell_alpha = max(bell_alpha, 1.0 - _smoothstep(-aa, aa, d_lip))

            # Top handle knob
            d_knob = math.hypot(x, y + 0.46) - 0.075
            bell_alpha = max(bell_alpha, 1.0 - _smoothstep(-aa, aa, d_knob))

            # Clapper underneath
            d_clapper = math.hypot(x, y - 0.47) - 0.095
            bell_alpha = max(bell_alpha, 1.0 - _smoothstep(-aa, aa, d_clapper))

            if bell_alpha > 0.0 and bg_alpha > 0.0:
                # Warm ivory-gold shading
                shine = max(0.0, 1.0 - abs(x + 0.10) * 2.2) * 0.10
                col = _blend(
                    col,
                    (
                        min(1.0, 0.96 + shine),
                        min(1.0, 0.93 + shine),
                        min(1.0, 0.84 + shine),
                        bell_alpha * bg_alpha,
                    ),
                )

            # Two symmetric chime wave arcs on upper left & upper right
            arc_alpha = 0.0
            for radius in (0.56, 0.71):
                d_ring = abs(math.hypot(x, y + 0.06) - radius) - 0.028
                # Restrict arcs to left/right upper flanks (|x| > 0.35, -0.45 < y < 0.10)
                if abs(x) > 0.38 and -0.45 < y < 0.08:
                    a = 1.0 - _smoothstep(-aa, aa, d_ring)
                    # Soft end-cap fade
                    fade_y = _smoothstep(-0.45, -0.35, y) * (1.0 - _smoothstep(-0.02, 0.08, y))
                    arc_alpha = max(arc_alpha, a * fade_y)

            if arc_alpha > 0.0 and bg_alpha > 0.0:
                col = _blend(col, (0.45, 0.92, 0.95, arc_alpha * 0.85 * bg_alpha))

            r, g, b, a = col
            row.extend(
                (
                    int(round(max(0.0, min(1.0, r)) * 255)),
                    int(round(max(0.0, min(1.0, g)) * 255)),
                    int(round(max(0.0, min(1.0, b)) * 255)),
                    int(round(max(0.0, min(1.0, a)) * 255)),
                )
            )
        rows.append(bytes(row))
    return rows


def main() -> None:
    script_dir = os.path.dirname(os.path.abspath(__file__))
    icons_root = os.path.normpath(os.path.join(script_dir, "..", "icons"))
    for size in SIZES:
        out_path = os.path.join(icons_root, f"{size}x{size}", "harbour-chime.png")
        rows = _render_icon(size)
        _write_png(out_path, size, size, rows)
        print(f"Generated {out_path}")


if __name__ == "__main__":
    main()
