#!/usr/bin/env python3
"""Author and audit the two native Atlas pilot gait sheets. No interpolation/new inks.
Run from the project root: python3 dev_scripts/atlas_pose_art.py [--check].
The first 6 cels stay pixel-identical to the ordinary overworld actor."""
from pathlib import Path
from PIL import Image
import sys

# Keys: planted gather, open stride, braking contact, turned/banking stride.
# (width, height, forward lean, whole-body lift, lower-body spread).
STAGES = {
    'pikachu': ((1.08,.81,1,0,-1),(1.09,.93,-3,2,2),(.97,.94,-1,0,1),(1.02,.86,2,1,-1)),
    'zigzagoon': ((.91,.88,1,0,-1),(1.13,.87,-2,2,2),(1.02,.86,-1,0,1),(.90,1.03,2,1,-1)),
}

def sculpt(src, name, direction, phase):
    width,height,lean,lift,spread = STAGES[name][phase]
    out=Image.new('P',(32,32))
    west=direction==2
    for y in range(32):
        for x in range(32):
            # Sample backwards: eyes, cheeks and markings keep their palette
            # indices and there are no holes between the articulated regions.
            sy=(y-29+lift)/height+29
            high=max(0,min(1,(29-sy)/15))
            dx=lean*high if west else (lean if phase==3 else .35*lean)*high
            if west:
                if name=='pikachu':
                    # The long ear tips trail the head; the lightning tail
                    # counters the torso instead of stretching with the feet.
                    dx+=(0,3,1,-2)[phase]*max(0,min(1,(18-sy)/6))
                    if x>20:
                        sy+=(1,-2,1,0)[phase]*min(1,(x-20)/4)
                else:
                    # A running quadruped extends under the coat. Its raised
                    # brush counter-rotates; its forequarters lead the charge.
                    if x>21: sy+=(2,-3,1,-1)[phase]*min(1,(x-21)/6)
                    if x<12: sy+=(0,-1,1,0)[phase]*min(1,(12-x)/4)
            elif name=='pikachu' and sy<18:
                dx+=(1 if x>16 else -1)*max(0,(18-sy)/6)*(2,-1,0,-2)[phase]
            if sy>26:
                dx+=(1 if x>16 else -1)*spread*min(1,(sy-26)/3)
            sx=round((x-16-dx)/width+16); sy=round(sy)
            if 0<=sx<32 and 0<=sy<32: out.putpixel((x,y),src.getpixel((sx,sy)))
    return out

def build(name):
    original=Image.open(Path('graphics/pokemon')/name/'overworld.png')
    assert original.mode=='P' and original.size==(192,32)
    cels=[original.crop((n*32,0,n*32+32,32)) for n in range(6)]
    for phase in range(4):
        for direction in range(3):
            cel=sculpt(cels[direction*2+(phase==1)],name,direction,phase)
            changed=sum(a!=b for a,b in zip(cel.tobytes(),cels[direction*2].tobytes()))
            assert changed>=30 and cel.getbbox() and 0<=min(cel.tobytes())<=max(cel.tobytes())<16
            cels.append(cel)
    assert len({c.tobytes() for c in cels[6:]})==12
    sheet=Image.new('P',(32*len(cels),32)); sheet.putpalette(original.getpalette())
    for i,cel in enumerate(cels): sheet.paste(cel,(32*i,0))
    return sheet

if __name__=='__main__':
    for species in STAGES:
        sheet=build(species); path=Path('graphics/atlas/poses')/(species+'.png')
        if '--check' in sys.argv:
            old=Image.open(path)
            assert old.tobytes()==sheet.tobytes() and old.getpalette()==sheet.getpalette(), path
        else: sheet.save(path,bits=4,transparency=0)
        print(species, '6 source + 12 expressive cels, 32x32, indexed')
