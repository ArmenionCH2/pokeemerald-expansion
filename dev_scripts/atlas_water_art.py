"""Derive animated shoreline-depth transitions from General's native water.

No new palette, hand-drawn texture, external assets, or change to water
metatiles. Each 8x8 quarter mixes two native palette-4 animated motifs at a
feathered boundary. Hardware flips orient these four masks for every corner.
"""
from PIL import Image


def feather(motif, x, y):
    # N, W, both outward sides, diagonal-only rounded corner. The inner
    # (bottom-right) core remains the darker band in every mask.
    if motif == 3:
        d = x + y
        return d < 3 or (d == 3 and ((x ^ y) & 2) == 0)
    # One-pixel variations follow the edge, avoiding rectilinear hard seams.
    n = y - (x in (2, 3, 6))
    w = x - (y in (2, 3, 6))
    d = (n, w, min(n,w))[motif]
    return d < 2 or (d == 2 and ((x+y)&1) == 0)


def native_quarter(image, tile):
    # General's native animated water sheet begins at tile 432.
    tile -= 432
    x, y = tile % (image.width//8)*8, tile // (image.width//8)*8
    return [image.getpixel((x+u,y+v)) for v in range(8) for u in range(8)]


def depth_frames(paths):
    """Return eight native-phase frames, each containing eight 4bpp tiles."""
    assert len(paths)==8
    frames=[]
    for path in paths:
        with Image.open(path) as image:
            assert image.mode=='P' and image.width*image.height==30*64
            native=[native_quarter(image,tile) for tile in (448,454,456)]
            frame=[]
            for tier in range(2):
                for motif in range(4):
                    # Blend existing animated index values with fixed mask;
                    # motion stays aligned with General's eight-frame cycle.
                    indices=[
                        native[tier if feather(motif,x,y) else tier+1][y*8+x]
                        for y in range(8) for x in range(8)
                    ]
                    assert all(0<index<=15 for index in indices)
                    frame.append(bytes(indices[i] | indices[i+1]<<4 for i in range(0,64,2)))
            frames.append(frame)
    assert all(len(frame)==8 and all(len(tile)==32 for tile in frame) for frame in frames)
    assert len({b''.join(frame) for frame in frames})>1
    return frames
