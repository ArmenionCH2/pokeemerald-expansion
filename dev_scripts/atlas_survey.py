"""Sample a generation 32, 33 or 34 planet and render native tile windows for each biome."""
import argparse
import csv
from pathlib import Path
import struct
import subprocess
import tempfile

from PIL import Image, ImageDraw, ImageFont
from atlas_preview import ROOT, compile_sampler, native_renderer

NAMES = "Ocean Jungle Forest Grassland Savanna Desert Taiga Tundra Wetland".split()
COLORS = "#184267 #066249 #31885c #a0c963 #e3ab4b #f7d999 #519c99 #def2f7 #a68ec5".split()
W, H = 256, 128
TW, TH = 24, 16


def render_site(exe, seed, x, y, render, generation=34):
    raw = subprocess.check_output([exe, str(generation), str(seed), str(x-TW//2), str(y-TH//2), str(TW), str(TH)])
    assert len(raw) == TW*TH*11
    panel = Image.new("RGB", (16*TW, 16*TH))
    for k, (entry, flags, *words) in enumerate(struct.iter_unpack("<HB4H", raw)):
        tile = render(entry & 1023, bool(flags & 1), tuple(words), bool(flags & 2), bool(flags & 8))
        panel.paste(tile, (16*(k % TW), 16*(k//TW)))
    return panel


def compare_plans(grid, seed, out):
    """Compare the two actual 96 by 48 plans without terrain interpolation."""
    sheet = Image.new("RGB", (1232, 1150), "#101f2d")
    draw = ImageDraw.Draw(sheet)

    def label(x, y, text, size=19):
        font = ImageFont.truetype("DejaVuSans.ttf", size)
        draw.text((x, y), text, font=font, fill="#ecf2f2", anchor="lt")

    def color(layer, node):
        height = node["height"]
        if height < 121:
            if layer:
                return "#183650"
            palette = ["#0d3757", "#185080", "#2476a4", "#469eba"]
            return palette[sum(height >= t for t in (24, 58, 104))]
        if layer == 0:
            palette = ["#5f9467", "#93bb72", "#ba9267", "#ffffff"]
            return palette[sum(height >= t for t in (140, 165, 195))]
        if layer == 1:
            palette = ["#d99055", "#e9c888", "#bcd59b", "#51b19d", "#4475bd"]
            return palette[sum(node["rain"] >= t for t in (65, 95, 130, 165))]
        return "#416553" if node["runoff"] < 600 else "#5ac7eb"

    label(26, 22, "Atlas   /   Planetary geography", 34)
    label(816, 32, f"Seed {seed}    •    96 × 48 nodes", 21)
    for version, x in [(32, 26), (33, 630)]:
        data = subprocess.check_output([grid, str(seed), "96", "48", str(version), "--plan"], text=True)
        nodes = [{k: int(v) for k, v in row.items()} for row in csv.DictReader(data.splitlines())]
        assert len(nodes) == 96*48
        label(x, 82, f"GENERATION {version}", 21)
        for layer, title in enumerate(["Elevation and ocean depth", "Rainfall over land", "Drainage and runoff"]):
            y = 150 + 330*layer
            label(x, y-29, title)
            for i, node in enumerate(nodes):
                u, v = x + i%96*6, y + i//96*6
                draw.rectangle((u, v, u+5, v+5), fill=color(layer, node))
        for i, node in enumerate(nodes):
            j = node["parent"]
            if node["height"] < 121 or node["runoff"] < 600 or abs(i%96 - j%96) > 1:
                continue
            draw.line((x+i%96*6+3, y+i//96*6+3, x+j%96*6+3, y+j//96*6+3), fill="#baf5ff", width=2)
    label(26, 1110, "White = highlands (195+)     •     Orange to blue = drier to wetter     •     Cyan = runoff 600+     •     Model units", 18)
    sheet.save(out/"comparison.png")


def survey(seed, out, tmp, generation):
    grid, sample = tmp/"grid", tmp/"sample"
    compile_sampler(grid, "survey.c")
    compare_plans(grid, seed, out)
    compile_sampler(sample)
    with (out/"plan.csv").open("w") as f:
        subprocess.run([grid, str(seed), "96", "48", str(generation), "--plan"], stdout=f, check=True)
    with (out/"equator.csv").open("w") as f:
        subprocess.run([grid, str(seed), "4096", "1", str(generation)], stdout=f, check=True)
    with (out/"grid.csv").open("w") as f:
        subprocess.run([grid, str(seed), str(W), str(H), str(generation)], stdout=f, check=True)
    with (out/"grid.csv").open() as f:
        rows = [{k: int(v) for k, v in row.items()} for row in csv.DictReader(f)]
    assert len(rows) == W*H
    render = native_renderer()
    world = Image.new("RGB", (W,H))
    for i, r in enumerate(rows):
        world.putpixel((i%W, i//W), tuple(bytes.fromhex(COLORS[r["biome"]][1:])))
    scale = 5
    world = world.resize((W*scale,H*scale), Image.Resampling.NEAREST)
    sheet = Image.new("RGB", (1344, 1830), "#101e2b")
    sheet.paste(world, (32,86))
    draw = ImageDraw.Draw(sheet)

    def label(x,y,s,size=18,color="#e4eef5",anchor="lt"):
        font = ImageFont.truetype("DejaVuSans.ttf", size)
        draw.text((x,y), s, fill=color, font=font, anchor=anchor)

    label(32,26,"ATLAS   /   Biomes of seed "+str(seed),34)
    label(1312,38,f"GEN {generation}    •    32,768 land and sea samples",19,anchor="rt")
    label(32,747,"North up   •   East and west wrap   •   Percentages are sample shares   •   Coordinates mark the center tile")
    with (out/"sites.csv").open("w",newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["biome","samples","x","y"])
        for b,name in enumerate(NAMES):
            hits = [i for i,r in enumerate(rows) if r["biome"] == b]
            x, y = 32+436*(b%3), 807+332*(b//3)
            label(x,y,f"{b+1}   {name}   {len(hits)/len(rows):.2%}",23,("#78bade","#53d3a3","#79dc90")[b] if b < 3 else COLORS[b])
            if not hits:
                writer.writerow([name,0,"",""])
                label(x,y+40,"No grid hits")
                continue
            # Prefer ordinary dry ground and a site inside a broad biome patch.
            def score(i):
                r = rows[i]
                alike = sum(rows[j*W+(i+dx)%W]["biome"] == b
                            for j in range(max(0,i//W-1),min(H,i//W+2)) for dx in (-1,0,1))
                return (r["water"] == (1 if b == 0 else 0), r["landform"] == 0,
                        alike, -abs(r["elevation"]-145), -abs(i%W-W//2))
            i = max(hits,key=score)
            wx, wy = rows[i]["x"], rows[i]["y"]
            writer.writerow([name,len(hits),wx,wy])
            panel = render_site(sample,seed,wx,wy,render,generation)
            panel.save(out/(name.lower()+".png"))
            sheet.paste(panel,(x,y+38))
            label(x,y+302,f"{wx:,}   /   {wy:,}",16,"#a5c2db")
            u,v = 34+scale*(i%W),88+scale*(i//W)
            draw.ellipse((u-13,v-13,u+13,v+13),fill="#101e2b",outline="white",width=2)
            label(u,v,str(b+1),16,anchor="mm")
    label(32,1803,"Native terrain previews    /    24 × 16 tiles each    /    Weather, actors and lighting omitted",16)
    sheet.save(out/"survey.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("seed", type=int, nargs="?", default=0)
    parser.add_argument("--generation", type=int, choices=(32,33,34), default=34)
    args = parser.parse_args()
    seed = args.seed
    out = ROOT/"build"/"atlas-survey"/f"g{args.generation}"/str(seed)
    out.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        survey(seed,out,Path(tmp),args.generation)
    print(out/"survey.png")
