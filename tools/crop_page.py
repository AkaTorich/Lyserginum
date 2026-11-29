# Lyserginum: cuts a region of a PDF page into PNG pictures, to read the service notes' schematic closely.
#   python tools/crop_page.py <pdf> <page> <x0> <y0> <x1> <y1> <zoom> <out.png>
#       one picture of the region
#   python tools/crop_page.py --tiles <pdf> <page> <x0> <y0> <x1> <y1> <zoom> <out-prefix> [tile-px]
#       the region cut into overlapping tiles no larger than tile-px (1400) a side, named
#       <out-prefix>_r<row>_c<column>.png, with <out-prefix>_overview.png (the whole region, 1400 px at most) beside
#       them
# Coordinates are page points (72 to an inch): the page as it lies at zoom 1; page numbers start at 1.
# Needs PyMuPDF (pip install pymupdf).
import math
import sys

import pymupdf


def crop(page, x0, y0, x1, y1, zoom, out):
    pix = page.get_pixmap(matrix=pymupdf.Matrix(zoom, zoom), clip=pymupdf.Rect(x0, y0, x1, y1))
    pix.save(out)
    return pix.width, pix.height


def tiles(page, x0, y0, x1, y1, zoom, prefix, tile_px):
    side = tile_px / zoom                       # a tile's side in points
    overlap = side * 0.16
    columns = max(1, math.ceil((x1 - x0 - overlap) / (side - overlap)))
    rows = max(1, math.ceil((y1 - y0 - overlap) / (side - overlap)))
    step_x = (x1 - x0 - side) / (columns - 1) if columns > 1 else 0.0
    step_y = (y1 - y0 - side) / (rows - 1) if rows > 1 else 0.0
    written = []
    for r in range(rows):
        for c in range(columns):
            tx0 = x0 + c * step_x
            ty0 = y0 + r * step_y
            tx1 = min(x1, tx0 + side)
            ty1 = min(y1, ty0 + side)
            name = "%s_r%d_c%d.png" % (prefix, r + 1, c + 1)
            crop(page, tx0, ty0, tx1, ty1, zoom, name)
            written.append(name)
    overview_zoom = min(zoom, 1400.0 / max(x1 - x0, y1 - y0))
    name = prefix + "_overview.png"
    crop(page, x0, y0, x1, y1, overview_zoom, name)
    written.append(name)
    return written


if __name__ == "__main__":
    args = sys.argv[1:]
    if args and args[0] == "--tiles":
        pdf, number = args[1], int(args[2])
        x0, y0, x1, y1, zoom = map(float, args[3:8])
        prefix = args[8]
        tile_px = float(args[9]) if len(args) > 9 else 1400.0
        for name in tiles(pymupdf.open(pdf)[number - 1], x0, y0, x1, y1, zoom, prefix, tile_px):
            print(name)
    elif len(args) == 8:
        pdf, number = args[0], int(args[1])
        x0, y0, x1, y1, zoom = map(float, args[2:7])
        print("%d x %d" % crop(pymupdf.open(pdf)[number - 1], x0, y0, x1, y1, zoom, args[7]))
    else:
        print(__doc__ or "see the comment at the top of this file")
