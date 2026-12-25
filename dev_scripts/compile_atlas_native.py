"""Compile Atlas role families from this checkout's original Emerald graphics.
No external art, runtime conversion, or map/story import. IDs preserve Atlas's
existing terrain and grove semantics. Native primary animation references stay live.
"""
from pathlib import Path
import hashlib,json,struct
from PIL import Image,ImageDraw
R=Path(__file__).resolve().parents[1]
P=R/'data/tilesets/primary/general'
OUT=R/'build/atlas-native';OUT.mkdir(exist_ok=True)
ASSETS=R/'assets/atlas-native';ASSETS.mkdir(exist_ok=True)
tiles=Image.open(P/'tiles.png')
native=struct.unpack('<4096H',(P/'metatiles.bin').read_bytes())
palettes=[]
inputs=[P/'tiles.png',P/'metatiles.bin',P/'metatile_attributes.bin']
for i in range(16):
 f=P/f'palettes/{i:02d}.pal';inputs.append(f)
 palettes.append([tuple(int(v)//8 for v in s.split()) for s in f.read_text().splitlines()[3:19]])
def rgb(c):return tuple(v*255//31 for v in c)
def pixels(im):return list(im.get_flattened_data() if hasattr(im,'get_flattened_data') else im.getdata())
original=[list(p) for p in palettes]
# Derived native palette variants. No primary palette is modified.
palettes[6]=[(min(31,19+(r+g+b)//8),min(31,22+(r+g+b)//9),min(31,25+(r+g+b)//12)) for r,g,b in original[2]]
for bank,style in [(7,'sand'),(8,'rock'),(9,'snow')]:
 result=[]
 for r,g,b in original[3]:
  tone=(r+g+b)//3
  result.append((min(31,9+tone),min(31,7+tone),min(31,4+tone*3//4)) if style=='sand'
   else (tone,tone,tone) if style=='rock' else (min(31,15+tone//2),min(31,18+tone//2),min(31,21+tone//2)))
 palettes[bank]=result
def canonical(mask):
 c=mask&15
 for i,(a,b) in enumerate(((0,1),(1,2),(2,3),(3,0))):
  if mask&(1<<(i+4)) and c&(1<<a) and c&(1<<b):c|=1<<(i+4)
 return c
masks=sorted({canonical(m) for m in range(256)});assert len(masks)==47
lookup=[masks.index(canonical(m)) for m in range(256)]
raw=[bytes(32)];dedup={raw[0]:512};definitions=[];attrs=[];roles=[]
def meta(n):return list(native[n*8:n*8+8])
def flip(words,h=False,v=False):
 return [words[(i//4)*4+((i%4)^int(bool(h))^int(bool(v))*2)]^(1024 if h else 0)^(2048 if v else 0) for i in range(8)]
def remap(words,changes):return [(w&4095)|(changes.get(w>>12,w>>12)<<12) for w in words]
LAYER_COVERED=1 # global.fieldmap.h: bottom + middle backgrounds
LAYER_SPLIT=2   # bottom + top; foliage covers actors
def add(name,words,behavior=0,layer=LAYER_COVERED,source=None):
 assert len(words)==8
 definitions.extend(words);attrs.append((layer<<12)|behavior)
 roles.append(dict(id=511+len(attrs),role=name,source=source))
def pixel(word,x,y):
 n=word&1023;pal=word>>12
 if n<512:c=tiles.getpixel(((n%16)*8+(7-x if word&1024 else x),(n//16)*8+(7-y if word&2048 else y)))
 else:
  data=raw[n-512];xx=7-x if word&1024 else x;yy=7-y if word&2048 else y
  c=(data[yy*4+xx//2]>>(4*(xx%2)))&15
 return c,rgb(palettes[pal][c])
def render(words):
 im=Image.new('RGBA',(16,16))
 for i,w in enumerate(words):
  for y in range(8):
   for x in range(8):
    c,color=pixel(w,x,y)
    if not c:continue
    im.putpixel(((i%2)*8+x,((i%4)//2)*8+y),color+(255,))
 return im
# Each tuple is N/W, N/E, S/W, S/E plus its corresponding diagonal.
corners=[(0,3,3),(0,1,0),(2,3,2),(2,1,1)]
def kind(mask,a,b,d):
 return 4 if mask&(1<<a) and mask&(1<<b) and mask&(1<<(d+4)) else 3 if mask&(1<<a) and mask&(1<<b) else 2 if mask&(1<<a) else 1 if mask&(1<<b) else 0
def sand_edge(mask):
 words=[0]*8
 for q,(a,b,d) in enumerate(corners):
  vertical=bool(mask&(1<<a));horizontal=bool(mask&(1<<b))
  n=0x124 if vertical and horizontal else ([0x118,0x11A,0x128,0x12A][q] if not vertical and not horizontal else (0x120 if q%2==0 else 0x122) if vertical else (0x119 if q<2 else 0x129))
  src=meta(n);words[q]=src[q];words[q+4]=src[q+4]
 return words
for sea in range(2):
 for material in range(4):
  for mask in masks:
   if sea and material==3 and mask==255:
    add('sand_ground_edge_e',sand_edge(14),behavior=0x21,source='General 0x118..0x12A grass/sand quarters; reclaimed duplicate full-water role')
   else:add(f'{"ocean" if sea else "freshwater"}_{material}_{mask:02x}',meta(0x170 if sea else 0xA1)[:4]+[0]*4,0x15 if sea else 0x10,source='General pond/ocean 0xA1/0x170 with Atlas contour banks')
for ground,n,changes,behavior in [('grass',1,{},0),('sand',0x124,{},0x21),('snow',1,{2:6},0)]:
 for variant in range(4):add(f'{ground}_{variant}',remap(flip(meta(n),variant&1,variant&2),changes),behavior,source=n)
add('marsh_ground_cover',meta(0x15),behavior=0xF0,layer=0,source='General 0x15 native NORMAL layer and long-grass cover with MB_ATLAS_REEDS')
for mask in range(14):add(f'sand_ground_edge_{mask:01x}',sand_edge(mask),behavior=0x21,source='General 0x118..0x12A grass/sand quarters, cardinal topology')
# Assemble the entire native footprint before fitting the visible silhouette
# to Atlas. Rustboro City (6,55) and (26,26) include a shared crown row.
ground={color[:3] for color in pixels(render(meta(1))) if color[3]}
# Palette 2 index 15 joins adjacent trees. Omit the fringe on isolated crowns.
ground.add(rgb(original[2][15]))
def plant(rows,side,inset):
 im=Image.new('RGBA',(16*len(rows[0]),16*len(rows)))
 for y,row in enumerate(rows):
  for x,n in enumerate(row):im.paste(render(meta(n)),(16*x,16*y))
 im.putdata([p if p[:3] not in ground else (0,0,0,0) for p in pixels(im)])
 # Remove detached edge flecks left by the neighboring canopy.
 todo=[(im.width//2,im.height//2)]
 connected=set()
 while todo:
  x,y=todo.pop()
  if (x,y) in connected or not (0<=x<im.width and 0<=y<im.height):continue
  if not im.getpixel((x,y))[3]:continue
  connected.add((x,y))
  todo.extend([(x-1,y),(x+1,y),(x,y-1),(x,y+1)])
 assert connected
 im.putdata([p if (i%im.width,i//im.width) in connected else (0,0,0,0) for i,p in enumerate(pixels(im))])
 im=im.crop(im.getbbox())
 out=Image.new('RGBA',(side,side))
 out.paste(im.resize((side-2*inset,side-2),Image.Resampling.NEAREST),(inset,1))
 return out

tree=plant([(0x1CE,0x1CF),(0x1D4,0x1D5),(0x1E4,0x1E5)],48,2)
def subtile(im,bank):
 indices=[]
 for color in pixels(im):
  indices.append(0 if color[3]==0 else min(range(1,16),key=lambda i:sum((color[k]-rgb(palettes[bank][i])[k])**2 for k in range(3))))
 packed=bytes(indices[i]|indices[i+1]<<4 for i in range(0,64,2))
 if packed not in dedup:
  # Skip the two live flower strips regardless of the size of canopy art.
  if len(raw)==104:raw.extend([bytes(32)]*8)
  dedup[packed]=512+len(raw);raw.append(packed)
 return dedup[packed]|bank<<12
for y in range(3):
 for x in range(3):
  top=[subtile(tree.crop((x*16+(q%2)*8,y*16+(q//2)*8,x*16+(q%2)*8+8,y*16+(q//2)*8+8)),2) for q in range(4)]
  add(f'tree_{x}_{y}',meta(1)[:4]+top,layer=LAYER_SPLIT,source='General 0x1CE/1CF/1D4/1D5/1E4/1E5; footprint-preserving nearest scaling')
# Wall quarters are compiled after the bloom animation slots are allocated.
for snow in range(2):
 for mask in masks:add(f'mountain_{snow}_{mask:02x}',[0]*8,source='Atlas beveled contour over General ground')
# Reuse the original water-rock foreground as small walkable surface pebbles.
# Mask its blue water fringe, then reduce it; never copy the water behavior.
stone=render([0]*4+meta(0x13B)[4:])
stone.putdata([p if max(p[:3])-min(p[:3])<=40 else (0,0,0,0) for p in pixels(stone)])
stone=stone.resize((8,8),Image.Resampling.NEAREST)
for mirrored in range(2):
 overlay=Image.new('RGBA',(16,16));overlay.paste(stone.transpose(Image.Transpose.FLIP_LEFT_RIGHT) if mirrored else stone,(6 if mirrored else 2,4))
 top=[subtile(overlay.crop(((q%2)*8,(q//2)*8,(q%2)*8+8,(q//2)*8+8)),1) for q in range(4)]
 for snow in range(2):add(f'pass_{snow}_{mirrored}',remap(flip(meta(1),mirrored),{2:6} if snow else {})[:4]+top,source='General 0x13B rock foreground, reduced and normalized to walkable ground')
for mirrored in range(2):add(f'flowers_{mirrored}',flip(meta(4),mirrored),source=4)
# Atlas alone uses a primary catalogue clone. Reclaim unused building roles,
# preserving native primary graphics, palettes and animation tile bindings.
# Secondary water/grove IDs remain intact; other engine layouts keep General.
C=R/'data/tilesets/secondary/cave'
cave=Image.open(C/'tiles.png')
cave_words=struct.unpack('<'+'H'*((C/'metatiles.bin').stat().st_size//2),(C/'metatiles.bin').read_bytes())
cave_palette=[tuple(int(v)//8 for v in line.split()) for line in (C/'palettes/06.pal').read_text().splitlines()[3:19]]
inputs += [C/'tiles.png',C/'metatiles.bin',C/'palettes/06.pal']
def cave_floor(n):
 im=Image.new('RGBA',(16,16))
 for q,w in enumerate(cave_words[(n-512)*8:(n-511)*8]):
  if not w:continue
  assert w>>12==6 and (w&1023)>=512
  tile=(w&1023)-512
  for y in range(8):
   for x in range(8):
    index=cave.getpixel(((tile%16)*8+(7-x if w&1024 else x),(tile//16)*8+(7-y if w&2048 else y)))
    if q<4 or index:im.putpixel(((q%2)*8+x,((q%4)//2)*8+y),(*rgb(cave_palette[index]),255))
 return im
rock_floor=[]
for mirrored in range(4):
 im=cave_floor(0x201)
 if mirrored&1:im=im.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
 if mirrored&2:im=im.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
 rock_floor.append([subtile(im.crop(((q%2)*8,(q//2)*8,(q%2)*8+8,(q//2)*8+8)),8) for q in range(4)]+[0]*4)
primary=list(native)
primary_attrs=list(struct.unpack('<512H',(P/'metatile_attributes.bin').read_bytes()))
# Route 111 (1,134) pairs the narrow crown with its lower half. Fit the
# complete plant into one walkable detail tile with a clear grass margin.
shrub=plant([(0x00E,),(0x016,)],16,2)
leaves=[subtile(shrub.crop((x,y,x+8,y+8)),2) for y in (0,8) for x in (0,8)]
for variant in range(2):
 primary[(367+variant)*8:(368+variant)*8]=flip(meta(1)[:4]+leaves,variant,False)
 primary_attrs[367+variant]=0x0000
for i,words in enumerate(rock_floor):
 primary[(431+i)*8:(432+i)*8]=words;primary_attrs[431+i]=0x1000
# Atlas historically classifies primary 255 and 287 as unassigned. Reuse
# their existing clone slots for complete original 0xE0 boulder foregrounds.
# No new glyph/palette, original layouts unchanged; physical generation36
# alone emits these native solid roles, separately from small passive scree.
boulder_words=remap(meta(0xE0)[4:],{3:8})
for role,base in [(255,rock_floor[0][:4]),(287,meta(1)[:4])]:
 primary[role*8:(role+1)*8]=base+boulder_words;primary_attrs[role]=0x1000

# Ground transitions preserve native rounded sand-edge geometry. Only the
# material colors change; fully interior quarters keep the actual floor art.
used={pixel(w,x,y)[0] for w in rock_floor[0][:4] for y in range(8) for x in range(8)}
grays=sorted({palettes[8][i] for i in used if i},key=sum)
palettes[10]=list(original[5]);palettes[11]=list(original[5])
for i,shade in enumerate([grays[-1],grays[2*len(grays)//3],grays[len(grays)//3],grays[0]]):palettes[10][11+i]=shade
for i in range(4):palettes[11][11+i]=palettes[6][12+i]
for snow,first in [(False,482),(True,497)]:
 full=remap(meta(1),{2:6}) if snow else rock_floor[0]
 for mask in range(15):
  words=remap(sand_edge(mask),{5:11 if snow else 10})
  for q,(a,b,d) in enumerate(corners):
   if mask&(1<<a) and mask&(1<<b):words[q]=full[q];words[q+4]=full[q+4]
  primary[(first+mask)*8:(first+mask+1)*8]=words;primary_attrs[first+mask]=0x1000
# Rock/sand edges share the same native silhouette. Palette 12 is unused by
# the other Atlas roles and is loaded as a normal secondary terrain palette.
# Outside index 15 becomes the native sand floor's dominant color; interiors
# retain the textured Cave rock quarters. Only unused Atlas building roles change.
palettes[12]=list(palettes[10]);palettes[12][15]=original[5][12]
for mask in range(15):
 words=remap(sand_edge(mask),{5:12})
 for q,(a,b,d) in enumerate(corners):
  if mask&(1<<a) and mask&(1<<b):words[q]=rock_floor[0][q];words[q+4]=rock_floor[0][q+4]
 primary[(352+mask)*8:(353+mask)*8]=words;primary_attrs[352+mask]=0x1000
# Snowline edges retain native rock interiors and native snow texture outside.
# Palette12 indices1..4 are unused by rock/sand silhouettes (11..15 only).
# Compile the rounded silhouette once; no pixel conversion runs on the GBA.
for i in range(4):palettes[12][1+i]=palettes[6][12+i]
snow_ground=render(remap(meta(1),{2:6}))
for i in range(4):palettes[12][5+i]=original[5][11+i]
for mask in range(15):
 im=render(remap(sand_edge(mask),{5:10}))
 green=rgb(original[5][15])
 for y in range(16):
  for x in range(16):
   if im.getpixel((x,y))[:3]==green:im.putpixel((x,y),snow_ground.getpixel((x,y)))
 words=[]
 for q,(a,b,d) in enumerate(corners):
  if mask&(1<<a) and mask&(1<<b):words.append(rock_floor[0][q])
  else:words.append(subtile(im.crop(((q%2)*8,(q//2)*8,(q%2)*8+8,(q//2)*8+8)),12))
 words += [0]*4
 primary[(337+mask)*8:(338+mask)*8]=words;primary_attrs[337+mask]=0x1000
# Cold beaches use the same native rounded boundary with textured sand outside.
sand_ground=render(meta(0x124));snow_full=remap(meta(1),{2:6})
for mask in range(15):
 im=render(remap(sand_edge(mask),{5:11}));green=rgb(original[5][15])
 for y in range(16):
  for x in range(16):
   if im.getpixel((x,y))[:3]==green:im.putpixel((x,y),sand_ground.getpixel((x,y)))
 words=[]
 for q,(a,b,d) in enumerate(corners):
  if mask&(1<<a) and mask&(1<<b):words.append(snow_full[q])
  else:words.append(subtile(im.crop(((q%2)*8,(q//2)*8,(q%2)*8+8,(q//2)*8+8)),12))
 words += [0]*4
 primary[(322+mask)*8:(323+mask)*8]=words;primary_attrs[322+mask]=0x1000
# A second native broadleaf crown shares the exact existing 3x3 footprint.
alternate=plant([(0x1CE,0x1CF),(0x1D6,0x1D7),(0x1E6,0x1E7)],48,2)
for y in range(3):
 for x in range(3):
  top=[subtile(alternate.crop((x*16+(q%2)*8,y*16+(q//2)*8,x*16+(q%2)*8+8,y*16+(q//2)*8+8)),2) for q in range(4)]
  role=369+y*3+x
  primary[role*8:(role+1)*8]=meta(1)[:4]+top;primary_attrs[role]=0x2000
# Climate bloom variants use only audited spare entries 1..9 of terrain
# palettes 10/11; cliff/snow edges retain entries 11..15. Reindex the native
# flower's nine colors, keeping original pixel geometry and grass beneath.
# The shared glyph strip follows the original animation in the Atlas callback.
flower_indices=[2,3,4,9,11,12,13,14,15]
for bank,center,petal in [(10,(27,20,31),(21,8,25)),(11,(31,29,14),(27,19,3))]:
 for i,index in enumerate(flower_indices,1):palettes[bank][i]=center if index==9 else petal if index==11 else original[2][index]
 for mirrored in range(2):
  role=378+(bank-10)*2+mirrored
  top=[(bank<<12)|(616+4*mirrored+q) for q in range(4)]
  primary[role*8:(role+1)*8]=flip(meta(1)[:4]+top,mirrored);primary_attrs[role]=0x1000
flower_frames=[]
for frame in range(3):
 path=P/f'anim/flower/{frame}.png';inputs.append(path);im=Image.open(path)
 assert im.size==(16,16) and set(pixels(im))<=set(flower_indices)
 mapping={index:i for i,index in enumerate(flower_indices,1)}
 packed=[]
 for q in range(4):
  indices=[mapping[im.getpixel(((q%2)*8+x,(q//2)*8+y))] for y in range(8) for x in range(8)]
  packed.extend(indices[i]|indices[i+1]<<4 for i in range(0,64,2))
 flower_frames.append(bytes(packed))
if len(raw)<=104:raw.extend([bytes(32)]*(112-len(raw)))
assert len(raw)>=112 and not any(b''.join(raw[104:112]))
raw[104:112]=[flower_frames[0][i:i+32] for i in range(0,128,32)]*2
# Sparse surface fragments reuse the native rock silhouette with the existing
# derived snow palette. Water beneath retains its native animation/behavior.
ice=render([0]*4+meta(0x13B)[4:])
ice=ice.crop(ice.getbbox()).resize((10,7),Image.Resampling.NEAREST)
ice.putdata([(160+sum(p[:3])*90//765,190+sum(p[:3])*60//765,215+sum(p[:3])*40//765,p[3]) for p in pixels(ice)])
overlay=Image.new('RGBA',(16,16));overlay.paste(ice,(1,2));overlay.paste(ice.resize((4,4),Image.Resampling.NEAREST),(10,10))
for sea in range(2):
 im=overlay.transpose(Image.Transpose.FLIP_LEFT_RIGHT) if sea else overlay
 top=[subtile(im.crop(((q%2)*8,(q//2)*8,(q%2)*8+8,(q//2)*8+8)),6) for q in range(4)]
 role=382+sea;primary[role*8:(role+1)*8]=meta(0x170 if sea else 0xA1)[:4]+top
 primary_attrs[role]=0x1015 if sea else 0x1010
# Atlas-only spare primary roles 0x100..0x11E hold diagonal sand/grass
# notches. Existing cardinal words stay byte-identical. Use native pond inner
# corner alpha as the rounded silhouette, with native sand/grass colors.
notch_tiles=[]
for q in range(4):
 im=render(meta(0x124)).crop(((q%2)*8,(q//2)*8,(q%2)*8+8,(q//2)*8+8))
 w=meta(0xC0 if q%2==0 else 0xC2)[4+q%2]^(2048 if q>=2 else 0)
 for y in range(8):
  for x in range(8):
   if pixel(w,x,y)[0]:im.putpixel((x,y),(*rgb(original[5][15]),255))
 notch_tiles.append(subtile(im,5))
notch_masks=[m for m in masks if any(kind(m,a,b,d)==3 for a,b,d in corners)]
assert len(notch_masks)==31
notch_lookup=[notch_masks.index(canonical(m)) if canonical(m) in notch_masks else 255 for m in range(256)]
for i,m in enumerate(notch_masks):
 words=sand_edge(m)
 for q,(a,b,d) in enumerate(corners):
  if kind(m,a,b,d)==3:words[q]=notch_tiles[q];words[q+4]=0
 primary[(256+i)*8:(257+i)*8]=words;primary_attrs[256+i]=0x1021
# The same native inner-corner silhouette overlays full native rock/snow
# texture, sharing four transparent glyphs without quantizing either floor.
grass_notches=[]
for q in range(4):
 im=Image.new('RGBA',(8,8));w=meta(0xC0 if q%2==0 else 0xC2)[4+q%2]^(2048 if q>=2 else 0)
 for y in range(8):
  for x in range(8):
   if pixel(w,x,y)[0]:im.putpixel((x,y),(*rgb(original[5][15]),255))
 grass_notches.append(subtile(im,5))
for first,edge,full in [(192,482,rock_floor[0]),(224,497,remap(meta(1),{2:6}))]:
 for i,m in enumerate(notch_masks):
  cardinal=m&15;words=list(full) if cardinal==15 else primary[(edge+cardinal)*8:(edge+cardinal+1)*8]
  for q,(a,b,d) in enumerate(corners):
   if kind(m,a,b,d)==3:words[q+4]=grass_notches[q]
  primary[(first+i)*8:(first+i+1)*8]=words;primary_attrs[first+i]=0x1000
# Keep cave doors under Atlas interaction control. Do not inherit native
# warp scripts or ladder behavior. Use the existing General stone palette.
cave_roles=[meta(0x1B1)]
for n in (0x23E,0x228,0x254,0x213,0x20B,0x202,0x203,0x211,0x201,0x21D):
 im=cave_floor(n)
 cave_roles.append([subtile(im.crop(((q%2)*8,(q//2)*8,(q%2)*8+8,(q//2)*8+8)),3) for q in range(4)]+[0]*4)
for i,words in enumerate(cave_roles):
 primary[(175+i)*8:(176+i)*8]=words
 primary_attrs[175+i]=0x1000
# Each quadrant depends only on its two sides and shared diagonal. The
# outward distance field gives adjacent tiles the same profile at the seam.
def packed_tile(sample):
 return bytes(sample(x,y) | sample(x+1,y)<<4 for y in range(8) for x in range(0,8,2))

def wall_pixel(q,k,x,y):
 u=7-x if q&1 else x
 v=7-y if q&2 else y
 # Keep a taller face on the sunward (south) side. Small chips on the
 # lip taper to zero at each joint. Round the silhouette at convex ends.
 col=x+8*(q&1)
 row=y+8*(q>>1)
 depth=(7 if q&2 else 4)-(col in (2,3,9,13,14))
 width=5-(row in (3,4,10,14))
 if k==3:
  d=width*depth-u*depth-v*width
  d//=max(width,depth)
 elif k==2:d=width-u
 elif k==1:d=depth-v
 else:
  if u+v<3:return 0
  d=max(width-u,depth-v)
 if d<0:return 0
 # Sample the General stone face along the contour instead of stretching
 # the lower half of a corner across straight runs.
 side=k==2 or (k==0 and width-u>depth-v)
 along=row if side else col
 texture_y=min(15,d*2)
 texture=meta(0x79)[(texture_y//8)*2+along//8]
 shade=pixel(texture,along%8,texture_y%8)[0]
 if d==0:return 10 if shade<=12 else 11
 if d==1:return 13 if shade>=14 else 12
 if k!=3 and (u==0 if side else v==0):return 8
 return max(12,shade) if shade!=5 else 14

wall_first=512+len(raw)
for q in range(4):
 for k in range(4):
  raw.append(packed_tile(lambda x,y:wall_pixel(q,k,x,y)))

def contour(mask,base,bank):
 words=base[:4]
 for q,corner in enumerate(corners):
  k=kind(mask,*corner)
  words.append(0 if k==4 else (bank<<12)|(wall_first+q*4+k))
 return words

for i,mask in enumerate(masks):
 for start,ground,bank in [(924,meta(1),3),(971,remap(meta(1),{2:6}),9),
                           (384,rock_floor[0],8),(435,meta(0x124),7),
                           (128,meta(0x124),7),(64,cave_roles[2],3)]:
  dest=definitions if start>=512 else primary
  at=((start%512)+i)*8
  dest[at:at+8]=contour(mask,ground,bank)
  if start<512:primary_attrs[start+i]=0x1021 if bank==7 else 0x1000
# Keep the original two-pixel perimeter on rock variants. Mirroring a
# whole 0x228 tile breaks the interlocking stone outlines at the seams.
def cave_detail(role,x,y):
 if 114<=role<=116:
  w=cave_roles[2][(y//8)*2+x//8]
  shade=pixel(w,x%8,y%8)[0]
  if 2<=x<14 and 2<=y<14 and shade==13:
   if role==114 and y<8:return 14
   if role==115 and x<8:return 12
   if role==116 and x+y<19:return 14
  return shade
 # Sparse grit on the same clay as 0x211. No partial ledges on open cells.
 grit=(x*53+y*37+x*y*11+role*19)%101
 if role==185 and (x-9)**2+(y-7)**2<6:return 11 if y==8 else 13
 return 11 if grit<3 else 13 if grit>96 else 12

for role in (111,112,113,114,115,116,185):
 for q in range(4):
  primary[role*8+q]=(512+len(raw))|3<<12
  raw.append(packed_tile(lambda x,y:cave_detail(role,x+(q%2)*8,y+(q//2)*8)))
 primary[role*8+4:role*8+8]=[0]*4
 primary_attrs[role]=0x1000

# Four frames of flowing water. Index 9 is the exact surrounding pond
# color. Vertical streaks travel downstream, breaking into foam at the foot.
def flow(x,y,t):
 phase=(1,1,0,4,5,6,9,9,8,2,3,3,7,6,1,0)[x]
 if y>=48:
  v=y-48
  for cx,cy,r in [(3,6,3),(12,10,3),(9,4,2),(1,12,1)]:
   dx=(x-cx+8)%16-8
   dy=v-cy-((t+cx)%4)//2
   if dx*dx+dy*dy<=r*r:
    return 1 if dy<=-1 else 3 if dy==0 else 10
  return 9
 if y<7+phase//3:return 9
 if y<10+phase//3:return 10
 if y<32+(phase+t)%4:
  band=(y-3*t+phase)%12
  if x in (3,8,9,13):return 10 if band>3 else 4
  if x in (5,6,11):return 1 if band<5 else 2
  return 1 if band==0 else 2 if band<4 else 3
 crest=36+(0,1,1,2,1,0,0,1,2,2,1,0,-1,-1,0,0)[(x+t*2)%16]
 if y<crest+2:return 1
 if y<crest+4:return 2
 if y<crest+6:return 10
 return 9

flow_first=512+len(raw)
flow_frames=[]
for t in range(4):
 for row in range(8):
  for col in range(2):
   flow_frames.append(packed_tile(lambda x,y:flow(x+8*col,y+8*row,t)))
raw.extend(flow_frames[:16])
# Generation37 uses the same live 16-slot strip, not a second VRAM bank.
# The original bitmap bytes remain the historical initial frame. The modern
# callback uploads the reindexed native composition onto those same slots.
# Route119 maps 0xB3/0xB9 to the native six-glyph waterfall animation;
# its otherwise-unused 0xC1 basin art supplies the matching white foam.
# Pacifidlog route132 uses 0x263 for a westward sea current; rotate its
# paired glyph arrangement into Atlas's real southward river flow.
flow37_frames=[]
flow37_canvases=[]
flow50_frames=[]
flow50_canvases=[]
current_metas=R/'data/tilesets/secondary/pacifidlog/metatiles.bin'
inputs.append(current_metas)
assert struct.unpack_from('<4H',current_metas.read_bytes(),(0x28C-512)*16)==(0x43F2,0x43F3,0x43F3,0x43F2)
waterfall_ramp={8:10,14:9,13:4,12:3,11:2,2:1}
current_ramp={9:10,8:9,14:4,13:3,12:2,11:1}
for t in range(4):
 waterfall_path=P/f'anim/waterfall/{t}.png'
 current_path=R/f'data/tilesets/secondary/pacifidlog/anim/water_currents/{t*2}.png'
 inputs.extend((waterfall_path,current_path))
 waterfall=Image.open(waterfall_path)
 current=Image.open(current_path)
 assert waterfall.size==(8,48) and set(pixels(waterfall))==set(waterfall_ramp)
 assert current.size==(16,32) and set(pixels(current))<=set(current_ramp)
 def curtain(x,y):
  # A repeated waterfall face must read as a single vertical sheet, not
  # a repeated horizontal crest. Keep unequal-width streams and stagger
  # light streaks as the native shades travel downward. The period is
  # 15 pixels so first and last rows of every repeated face are identical.
  # Sample the source's rotating native wave texture across the stream
  # instead of repeating its horizontal lip silhouette in every face.
  columns=(10,4,3,2,3,4,10,9,4,3,2,3,4,10,10,10)
  offset=(1,1,0,4,5,6,9,9,8,2,3,3,7,6,1,0)
  band=(y-3*t+offset[x])%15
  base=columns[x]
  if base==2:return 1 if band<5 else 2
  if base==3:return 2 if band<4 else 3
  if base==4:return 3 if band<3 else 4
  if base==9:return 10 if band<3 else 9
  # Narrow dark gaps between falling ribbons carry sparse moving glints.
  native=waterfall_ramp[waterfall.getpixel((band%8,16+(x&15)))]
  return 4 if band<3 and native in (1,2,3) else base
 def water_pixel(x,y):
  u=x if x<8 else 15-x
  seam=curtain(x,0)
  if y==0 or y==47:return 9
  if y in (15,16,31,32):return seam
  if y<16:
   # Native horizontal lip transitions into the same downward streaks
   # before reaching its bottom: it appears once, not in every face row.
   if y<2:return 9
   if y<8:return waterfall_ramp[waterfall.getpixel((u,y))]
   if y>=11+((x+t)%3):return curtain(x,y-15)
   return 3 if y<10 else 4
  if y<32:return curtain(x,y-16)
  # Foam broadens at the foot then recedes toward the lower ordinary pool:
  # keep native white edges, shade the last few rows with a mirrored,
  # moving splash outline rather than a white bar across every channel.
  v=y-32
  end=11+(0,0,1,2,3,2,1,0)[(u+t)%8]
  if v>end+1:return 9
  if v==end+1:return 10
  if v==end:return 3
  c=waterfall_ramp[waterfall.getpixel((u,y))]
  if c==1 and v>2:
   # The source has a broad solid white base. Break it into coherent
   # native current-shaped foam strands, fading into the plunge pool.
   current_color=current_pixel(x,48+v)
   if v<end-3:return 1 if current_color in (2,3) else 2
   return 3 if current_color in (2,3,4) else 9
  return c
 def current_pixel(x,y):
  # 0x263 native 16x16 arrangement is [4,5;5,4] in a 16x32 strip.
  # Inverse anticlockwise rotation turns westward flow to south; no
  # separate palette or native forced-current behavior is introduced.
  v=(y-48)%15
  oldx=15-v;oldy=x
  tile=(oldx//8)^(oldy//8)
  c=current.getpixel((tile*8+(oldx&7),16+(oldy&7)))
  return current_ramp[c]
 def flow37(x,y):return water_pixel(x,y) if y<48 else current_pixel(x,y)
 for row in range(8):
  for col in range(2):
   flow37_frames.append(packed_tile(lambda x,y:flow37(x+8*col,y+8*row)))
 canvas=Image.new('RGB',(16,64));canvas.putdata([rgb(original[1][flow37(x,y)]) for y in range(64) for x in range(16)])
 flow37_canvases.append(canvas)
 # The actual native southward current 0x28C has diagonal repeated glyphs.
 # Use the south pair directly, not a rotated west pair. Keep the old animation
 # data for the 12 fall slots; no historical static or dynamic bytes change.
 # The current is placed against native shallow water (palette4 index6).
 # Reindex the 6 native current shades without introducing a magenta index.
 rapid_ramp={9:6,8:13,14:12,13:11,12:2,11:1}
 def rapid_body(slot,x,y):
  return rapid_ramp[current.getpixel((slot*8+x,8+y))]
 def rapid_edge(direction,x,y):
  # Feather a few pixels into the same real native shallow base tone.
  # The outline bends by one/two pixels; downstream motifs are not an
  # upside-down playback of the inlet and remain southward-running.
  inset=(2,3,3,4,4,3,2,2)[x]
  v=y if direction==0 else 7-y
  color=rapid_body(direction,x,y)
  if v<inset:return 6
  if v==inset:return 13 if color in (1,2,11,12) else 6
  return color
 flow50_frames.extend(flow37_frames[-16:-4])
 flow50_frames.extend(packed_tile(lambda x,y:rapid_body(slot,x,y)) for slot in range(2))
 flow50_frames.extend(packed_tile(lambda x,y:rapid_edge(direction,x,y)) for direction in range(2))
 # Physically descending three-row current, with the actual end motifs.
 def rapid50_preview(x,y):
  q=(x//8)^(y//8)
  if y<8:return rapid_edge(0,7-(x&7) if x>=8 else x&7,y)
  if y>=40:return rapid_edge(1,7-(x&7) if x>=8 else x&7,y&7)
  return rapid_body(q&1,x&7,y&7)
 picture=Image.new('RGB',(16,48))
 picture.putdata([rgb(original[4][rapid50_preview(x,y)]) for y in range(48) for x in range(16)])
 flow50_canvases.append(picture)
flow50_preview=Image.new('RGB',(4*16,48))
for t,canvas in enumerate(flow50_canvases):flow50_preview.paste(canvas,(t*16,0))
flow50_preview.resize((64*4,48*4),Image.Resampling.NEAREST).save(OUT/'rapid-generation50.png')
flow37_preview=Image.new('RGB',(4*16,64))
for t,canvas in enumerate(flow37_canvases):flow37_preview.paste(canvas,(t*16,0))
flow37_preview.resize((64*4,64*4),Image.Resampling.NEAREST).save(OUT/'flow-generation37.png')
# Give the shoreline a shallow shelf and broken reflections. Only spare
# entries of the derived cliff palettes are used. Grass shares bank 7 with
# sand, using its own turf and soil ramp. Leave animated water underneath.
for bank in (7,8,9):
 palettes[bank][1:4]=[(9,18,26),(17,26,30),(23,29,31)]
palettes[7][4:8]=[original[2][13],original[2][14],original[3][11],original[3][13]]
palettes[7][9]=original[3][14]
palettes[7][15]=original[5][12]
palettes[9][15]=palettes[6][13]

def shore_pixel(material,q,k,x,y):
 u=7-x if q&1 else x
 v=7-y if q&2 else y
 col=x+8*(q&1)
 row=y+8*(q>>1)
 # Signed distance in pixels from the wet edge. Both circular arcs
 # meet the straight runs at the same offset on the quadrant boundary.
 if k==0:d=round(((7-u)**2+(7-v)**2)**0.5)-3
 elif k==3:d=4-round((u*u+v*v)**0.5)
 elif k==1:d=4-v
 else:d=4-u
 side=k==2 or (k==0 and u<v) or (k==3 and u>v)
 along=row if side else col
 # Taper irregularities at the joints so adjacent cuts always meet.
 if k in (1,2):d+=along in (3,4,5,11,12)
 if d==-1:return 1
 if d==-2 and along in (3,4,5,9,14):return 3 if along in (4,9) else 2
 if d<0:return 0
 chip=along in (2,3,7,12,13)
 if material==0:
  if d>=3 or (d==2 and chip):return 5 if along in (3,7,13) and d==2 else 4
  return 9 if d==0 else 7 if d==1 or chip else 6
 if d>=3 and material!=2:return 15
 return (14,13,12,11,10)[min(4,d+int(chip and d>0))]

shore_first=512+len(raw)
for material in range(4):
 for q in range(4):
  for k in range(4):
   raw.append(packed_tile(lambda x,y:shore_pixel(material,q,k,x,y)))

def banks(mask,material):
 bank=(7,7,8,9)[material]
 return [0 if k==4 else (bank<<12)|(shore_first+16*material+4*q+k)
         for q,corner in enumerate(corners) for k in [kind(mask,*corner)]]

# The final ocean role is a reclaimed sand edge.
for role in range(8*47-1):
 definitions[role*8+4:role*8+8]=banks(masks[role%47],role//47%4)
for i in range(34):
 row=i if i<4 else (i-4)%3
 bank=banks((0x37,0xCD)[((i-4)//3)%2],(i-4)//6) if 4<=i<28 else [0]*4
 if i>=28:bank=banks(0x3F if i<31 else 0xCF,0)
 primary[(288+i)*8:(289+i)*8]=[0x1000|(flow_first+4*row+j) for j in range(4)]+bank
 primary_attrs[288+i]=0x1010
# Reuse unused slots in the Atlas primary clone, skipping tall grass.
# A pair gets 26 roles, enough for every single and double inset.
pair_ranges=[(2,11),(14,50),(117,11),(186,6)]
pair_slots=iter(first+i for first,count in pair_ranges for i in range(count))
pair_lookup=[]
for edge,full,outside,bank in [(352,rock_floor[0],sand_ground,5),
                               (337,rock_floor[0],snow_ground,6),
                               (322,snow_full,sand_ground,5)]:
 overlays=[]
 for q in range(4):
  im=Image.new('RGBA',(8,8))
  for y in range(8):
   for x in range(8):
    # A two-pixel inset meets the thin dry border without a sharp spur.
    if (7-x if q&1 else x)+(7-y if q&2 else y)<2:
     im.putpixel((x,y),outside.getpixel((x+8*(q%2),y+8*(q//2))))
  overlays.append(subtile(im,bank))
 assigned={}
 for m in notch_masks:
  cuts=[q for q,corner in enumerate(corners) if kind(m,*corner)==3]
  if len(cuts)>2:continue
  role=next(pair_slots)
  assigned[m]=role
  cardinal=m&15
  words=list(full) if cardinal==15 else primary[(edge+cardinal)*8:(edge+cardinal+1)*8]
  for q in cuts:words[q+4]=overlays[q]
  primary[role*8:role*8+8]=words
  primary_attrs[role]=0x1000
 assert len(assigned)==26
 for m in notch_masks:
  # Three or four diagonal cuts can only occur on a full interior.
  # Retain the opposing pair that actually touches the outer material.
  pair_lookup.append(assigned[m if m in assigned else (0xAF if not m&0x50 else 0x5F)])
assert next(pair_slots,None) is None
# Route 119 pairs General 0x015 with Fortree 0x208. Copy only the
# four required Fortree graphics, retaining their primary grass palette.
fortree=R/'data/tilesets/secondary/fortree'
inputs.extend([fortree/'metatiles.bin',fortree/'tiles.png'])
root_words=struct.unpack_from('<8H',(fortree/'metatiles.bin').read_bytes(),8*16)
root_tiles=Image.open(fortree/'tiles.png')
assert not any(root_words[4:])
for q,w in enumerate(root_words[:4]):
 n=(w&1023)-512
 assert n>=0 and w>>12==2
 primary[223*8+q]=(w&0xFC00)|(512+len(raw))
 raw.append(packed_tile(lambda x,y:root_tiles.getpixel((8*(n%16)+x,8*(n//16)+y))))
primary[223*8+4:224*8]=[0]*4
primary_attrs[223]=0x1000
# Walkable grades. Interpolate between the four cell centers, then
# paint a broken highlight on the high shoulder and shade the lower face.
# Endpoints depend only on the two samples along the shared edge.
def slope_pixel(mask,x,y,shades):
 a,b,c,d=[(mask>>i)&1 for i in range(4)]
 h=(a*(15-x)+b*x)*(15-y)+(c*(15-x)+d*x)*y
 grain=((x%15)*19+(y%15)*31+(x%15)*(y%15)*7)%17
 if h<12 or h>210:return 0
 if h>172:return shades[0] if grain<7 else 0
 if h>145:return shades[0] if grain<11 else 0
 if h>106:return shades[1] if grain<12 else 0
 if h>66:return shades[2] if grain<7 else shades[1]
 if h>44:return shades[1] if grain<10 else 0
 return shades[1] if grain<5 else 0

slope_words=[]
slope_tiles={}
for bank,shades in [(2,(12,14,15)),(7,(10,12,13)),(8,(9,11,12)),(9,(9,11,12))]:
 for mask in range(16):
  for q in range(4):
   # Reflect the corner heights into the NW quadrant. Hardware flips
   # restore their orientation, sharing the same dither across reflections.
   reflected=sum(((mask>>(i^q))&1)<<i for i in range(4))
   data=packed_tile(lambda x,y:slope_pixel(reflected,x,y,shades))
   if not any(data):
    slope_words.append(0)
    continue
   if data not in slope_tiles:
    slope_tiles[data]=512+len(raw)
    raw.append(data)
   slope_words.append((bank<<12)|(q<<10)|slope_tiles[data])
# Original 48px conifer. Build overlapping fans from the lowest boughs
# upward. Pixel clusters along each branch catch light from the upper left.
pine=Image.new('P',(48,48))
pen=ImageDraw.Draw(pine)
pen.ellipse((6,34,41,45),fill=14)
pen.ellipse((11,35,37,44),fill=15)
pen.polygon([(18,44),(21,38),(21,30),(27,30),(27,40),(30,44),(26,43),(25,45),(22,45),(22,43)],fill=8)
pen.rectangle((22,35,25,42),fill=6)
pen.line((22,38,22,42),fill=7)
for top,width,depth in [(19,21,20),(13,18,19),(8,14,16),(3,10,14),(1,6,10)]:
 for x in range(24-width,24+width):
  dx=abs(2*x-47)//2
  crest=top+(dx*(depth-5))//width
  fringe=top+depth-(dx*dx*5)//(width*width)-((dx+top//2)%5 in (2,3))*2
  for y in range(crest,fringe+1):
   lip=fringe-y
   needle=(y-crest+(dx%3))%5
   shade=3
   if lip<2 or dx==width-1:shade=4
   elif y-crest<2:shade=2 if x<25 else 15
   elif needle in (0,1) and lip>3:shade=2 if x<24 else 14
   elif lip>3 and x<24:shade=15
   if x<24 and y==crest and dx%4<2:shade=1
   pine.putpixel((x,y),shade)
# A continuous outline separates the silhouette from the grass below.
for y in range(1,47):
 for x in range(1,47):
  if not pine.getpixel((x,y)) and any(pine.getpixel((x+i,y+j)) in (1,2,3,15) for i,j in [(1,0),(-1,0),(0,1),(0,-1)]):
   pine.putpixel((x,y),4)
pine_words=[]
pine_tiles={}
for part in range(9):
 for q in range(4):
  sx=16*(part%3)+8*(q%2)
  sy=16*(part//3)+8*(q//2)
  data=packed_tile(lambda x,y:pine.getpixel((sx+x,sy+y)))
  if not any(data):
   pine_words.append(0)
   continue
  if data not in pine_tiles:
   pine_tiles[data]=512+len(raw)
   raw.append(data)
  pine_words.append((2<<12)|pine_tiles[data])
# Original ford stones. Bank 8 already holds the grey rock ramp and
# three water shades. Keep the frame transparent around each ripple.
ford_words=[]
for rows in [
 [
  '.....1111.....',
  '....DDDDDD....',
  '..D7997777D...',
  '.D997777BBBDE.',
  '.D77BB77BBCDE1',
  '1DBBBBBBCCDEE1',
  '1EDCCCCDDDEE12',
  '21EEDEEEEE112.',
  '.32111111123..',
  '...23..22.....',
 ],
 [
  '....111.......',
  '...DDDDDD.....',
  '..D997777DD...',
  '.D9777BB777D..',
  '1DB77BBBB7BDE1',
  '1EDBBBCCCCDEE1',
  '21EDDDDDEEEE12',
  '.21EEEEE11123.',
  '..3211112.....',
  '....22..3.....',
 ],
]:
 assert len(rows)==10 and all(len(row)==14 for row in rows)
 def ford_pixel(x,y):
  if not 1<=x<15 or not 4<=y<14:return 0
  return int(rows[y-4][x-1].replace('.','0'),16)
 for q in range(4):
  ford_words.append((8<<12)|(512+len(raw)))
  raw.append(packed_tile(lambda x,y:ford_pixel(x+8*(q%2),y+8*(q//2))))
# Four original 8x8 tiles. Mirror the top half, sharing the lower
# notched leaf between bare pads and the two flower palettes.
lily_tiles=[
 ['........','........','........','........','.....333','...33111','..311188','.3111882'],
 ['........','.......5','....5.54','....4554','...35444','..535446','..344466','.3115555'],
 ['31188222','32222222','32228822','.3222293','..33223.','....33..','........','........'],
 ['22888113','22222223','82222293','3322293.','..3323..','.....3..','........','........'],
]
lily_first=512+len(raw)
for rows in lily_tiles:
 assert len(rows)==8 and all(len(row)==8 for row in rows)
 raw.append(packed_tile(lambda x,y:int(rows[y][x].replace('.','0'),16)))
lily_words=[]
for top,bank in [(0,10),(1,10),(1,11)]:
 word=(bank<<12)|(lily_first+top)
 lily_words.extend([word,word^1024,(10<<12)|(lily_first+2),(10<<12)|(lily_first+3)])
# Reuse unreferenced secondary graphics after all static and animated
# bindings are final. A detail spans two neighboring 8px quarters.
used={w&1023 for w in primary+definitions+slope_words+pine_words+ford_words+lily_words}
used.update(range(616,624))
used.update(range(flow_first,flow_first+16))
slots=iter(n for n in range(513,512+len(raw)) if n not in used)
regional_words=[]
for bank,rows in [
 (1,['................','......dddd......','....dd1bb1dd....','...d1b1bb1b1d...','...dbcbccbcbd...','....dccddccd....','.....d1bb1d.....','......dddd......']),
 (2,['.......4........','...4...14..4....','...14.124.14....','....2412424..1..','..12432243.12...','...122333223....','.....433344.....','.......44.......']),
 (7,['........1.......','.......132......','....1..132..3...','...132.132.32...','...132.12132....','....12112121....','....89988999....','......8989......']),
 (9,['.....8..........','....9a8...8.....','....8b8..9a8....','..99.88.8b8.....','..ab8.8899.99...','....889ab88b....','.....88888......','......888.......'])]:
 assert len(rows)==8 and all(len(row)==16 for row in rows)
 for half in range(2):
  slot=next(slots)
  raw[slot-512]=packed_tile(lambda x,y:int(rows[y][x+8*half].replace('.','0'),16))
  regional_words.append((bank<<12)|slot)
# Single-quarter accents for forest edges and clearings. Reserve only
# graphics left over after the paired regional stamps have been assigned.
grove_words=[]
for bank,rows in [
 (1,['..eeee..','.e1ddde.','e11dd1de','eddd11de','eeeeeeee','..b12c..','..b12c..','.788887.']),
 (2,['......8.','..8..87.','..78858.','...85788','..8578..','.8578...','8758....','.88.....']),
 (5,['.....1..','....1d1.','..1..1..','.1d1....','..1...1.','.....1d1','......1.','........'])]:
 slot=next(slots)
 raw[slot-512]=packed_tile(lambda x,y:int(rows[y][x].replace('.','0'),16))
 grove_words.append((bank<<12)|slot)
# Mirror each half across a plain 16px floor. No new metatile roles.
biome_words=[]
for bank,rows in [
 (10,['.....33.','..333113','.3111223','31128232','.3328322','..383232','...33.32','.......3']),
 (7,['......a.','...a..b.','...b..c.','a..ca.da','.bc.dbda','...c.dcb','....c.ed','.....eed'])]:
 biome_words.append((bank<<12)|(512+len(raw)))
 raw.append(packed_tile(lambda x,y:int(rows[y][x].replace('.','0'),16)))
# Two walkable wetland plants. Each stamp owns all four quadrants.
marsh_words=[]
for bank,rows in [
 (2,[
 '................',
 '......8.........',
 '.....78.........',
 '.....78...8.....',
 '.....78..78.....',
 '......4..78.....',
 '...1..4..78..1..',
 '...12.4..4..12..',
 '....224..4..23..',
 '..1.234.14.23...',
 '...123412423..1.',
 '....1232243.12..',
 '.....23234323...',
 '......34343.....',
 '................',
 '................']),
 (10,[
 '................',
 '................',
 '........4.......',
 '.....4.45.44....',
 '.....544445.....',
 '......5655......',
 '....4544544.....',
 '.....55.355..1..',
 '...1....3...12..',
 '...12...3..12...',
 '....12..3.13....',
 '.....23.322..1..',
 '....112332122...',
 '......33333.....',
 '................',
 '................'])]:
 assert len(rows)==16 and all(len(row)==16 for row in rows)
 for q in range(4):
  marsh_words.append((bank<<12)|(512+len(raw)))
  raw.append(packed_tile(lambda x,y:int(rows[y+8*(q//2)][x+8*(q%2)].replace('.','0'),16)))
# Low branching coral and ribbon kelp on full sea tiles.
reef_words=[]
for bank,rows in [
 (1,[
 '................',
 '................',
 '................',
 '.......b.....b..',
 '...b..bc....bc..',
 '...c..cd..b.cd..',
 '..bcd..cd.cdc...',
 '...cdc.cd.cd....',
 '....dd.cddc.b...',
 '..b..cdcdd.dc...',
 '..ccdd.dcdd.....',
 '....dddddd......',
 '....a77777aa....',
 '......aaa.......',
 '................',
 '................']),
 (10,[
 '................',
 '................',
 '.........8......',
 '........89......',
 '....8...9.......',
 '....98..9..8....',
 '.....9..89.98...',
 '..8..29..9..9...',
 '..98..9.92.92...',
 '...98.299.92....',
 '....9929292.....',
 '.....22922......',
 '.....33333......',
 '................',
 '................',
 '................'])]:
 assert len(rows)==16 and all(len(row)==16 for row in rows)
 for q in range(4):
  reef_words.append((bank<<12)|(512+len(raw)))
  raw.append(packed_tile(lambda x,y:int(rows[y+8*(q//2)][x+8*(q%2)].replace('.','0'),16)))
# Dive-only 8x8 quarters. Blue ramps from General palette 4, with
# feathered sediment and sun flecks arranged in world space at draw time.
bed_words=[]
def bed_tile(bank,fn):
 bed_words.append((bank<<12)|(512+len(raw)))
 raw.append(packed_tile(fn))
for base,light,dark in [(9,8,10),(8,14,9),(14,13,8),(13,12,14)]:
 for v in range(4):
  def sediment(x,y):
   if v==1 and (x,y) in [(2,3),(3,3),(4,2),(5,2)]:return light
   if v==2 and (x,y) in [(3,4),(4,4),(6,2)]:return dark
   if v==3 and (x,y) in [(1,6),(2,6),(3,6),(4,5),(5,5)]:return dark
   if v==2 and (x,y) in [(3,3),(4,3)]:return light
   return base
  bed_tile(4,sediment)
# Mirrored upper-left bank quarters: north, west, both, diagonal only.
for mask in range(4):
 def bank_edge(x,y):
  d=[y-(x//3==1),x-(y//3==1),min(x,y,x+y-3),x+y+1][mask]
  return 10 if d<2 else 9 if d==2 else 8 if d==3 else 12 if d==4 else 13
 bed_tile(4,bank_edge)
# Hand-drawn rounded rocks, waving eelgrass, fan coral and a shell.
for bank,rows in [(4,[
 '................','................','................','.....9999.......',
 '....9cccc9......','...9ccbbcc9.....','..9ccccdcd89....','..9cdddd8889....',
 '..9dd88888999...','...9888899ccc9..','....99999ccdd89.','..99aaa99888889.',
 '.9dd9aaa999999..','.9889....aaa....','..99............','................']),
 (10,[
 '................','..........6.....','....6....67.....','....76...78.....',
 '....87..78...6..','.6...87.78..67..','.76..87.89..78..','..76..8789.78...',
 '...87.8789789...','...98.988989..7.','..7.9898899.78..','...7898999978...',
 '....99999999....','.....333333.....','......3333......','................']),
 (1,[
 '................','.......b........','...b...c....b...','...c...cd...c...',
 '.b.cd..cd..bc.b.','.c.cdb.cd..cd.c.','.ccccd.ccdccdcd.','..ddcd.ccdccdd..',
 '....cc.cccc.....','..b.dccccd..b...','..cccddccdccd...','...ddd.ccddd....',
 '......cccd......','....77777777....','.....888888.....','................']),
 (1,[
 '................','................','................','................',
 '................','................','......bbb.......','....bb1b1bb.....',
 '....c1bbb1c.....','....cbcbcbc.....','.....dcbcd......','......ddd.......',
 '......7777......','................','................','................'])]:
 assert len(rows)==16 and all(len(row)==16 for row in rows)
 for q in range(4):
  bed_tile(bank,lambda x,y:int(rows[y+8*(q//2)][x+8*(q%2)].replace('.','0'),16))
assert len(bed_words)==36
# Gen40 repopulates the same 36 dive-only glyphs at tileset load, never
# changes historical native/Atlas tile words or palette entries. Actual
# Emerald Underwater source provides sediment, stone, rounded rock,
# kelp and the actual six original underwater palette banks (6..11).
# They replace the matching BG banks ONLY while the Gen40 diver is active.
under=R/'data/tilesets/secondary/underwater'
under_tiles_path=under/'tiles.png'
under_meta_path=under/'metatiles.bin'
under_weed_path=under/'anim/seaweed/0.png'
inputs.extend([under_tiles_path,under_meta_path,under_weed_path])
under_palettes=[]
for bank in (6,7,8,9,10,11):
 path=under/f'palettes/{bank:02d}.pal'
 inputs.append(path)
 under_palettes.extend(tuple(int(v)//8 for v in line.split()) for line in path.read_text().splitlines()[3:19])
assert len(under_palettes)==96
under_tiles=Image.open(under_tiles_path)
under_meta=struct.unpack('<'+'H'*(under_meta_path.stat().st_size//2),under_meta_path.read_bytes())
under_weed=Image.open(under_weed_path)
assert under_tiles.size==(128,256) and under_weed.size==(16,16)
def under_words(role):
 return under_meta[(role-512)*8:(role-511)*8]
def under_pixel(word,x,y):
 n=word&511
 return under_tiles.getpixel((n%16*8+(7-x if word&1024 else x),n//16*8+(7-y if word&2048 else y)))
def under_role_pixel(role,q,x,y,layer=0):
 return under_pixel(under_words(role)[layer*4+q],x,y)
bed40_tiles=[]
bed40_words=[]
def bed40_tile(bank,fn):
 bed40_words.append((bank<<12)|(bed_words[len(bed40_words)]&1023))
 bed40_tiles.append(packed_tile(fn))
# Exact stock source floor quadrants and palette indices. Native
# banks 11/10/9 are the original shallow/middle/deep palette family;
# no land-sand, neutral-gray or salmon colors remain while submerged.
for role in (0x216,0x2A9,0x232):
 for q in range(4):
  bed40_tile(11,lambda x,y:under_role_pixel(role,q,x,y))
# The native Underwater cliff and sediment masks already contain connected
# textured rims. Resolve original two-plane words into one opaque native
# quarter and mirror on the actual runtime N/W/NW/diagonal boundary.
def under_composite(role,q,x,y):
 return under_role_pixel(role,q,x,y,1) or under_role_pixel(role,q,x,y)
# Walkable shelf transition source: 0x232/235/236 are the original lower
# seabed steps, not the bright blocked reef mass. Keep the exact native
# outline and source shades, but the terrain classifier decides collision.
for role,q in ((0x233,1),(0x232,0),(0x235,0),(0x236,0)):
 bed40_tile(11,lambda x,y:under_composite(role,q,x,y))
# Solid reef boundary source: native 0x220 (north lip), 0x212 (west
# side), 0x208 (outside corner), 0x206 (diagonal rock). Actual source
# glyphs, not a hand-drawn gray bevel.
for role,q in ((0x220,1),(0x212,0),(0x208,0),(0x206,0)):
 bed40_tile(11,lambda x,y:under_composite(role,q,x,y))
# Complete native rounded boulder from stock catalogue halves 296 and
# 297, fit into an actual solid Atlas rock footprint. Palette7 exact.
for q in range(4):
 def boulder40(x,y):
  sx=(x+8*(q&1))*2
  sy=y+8*(q>>1)
  role=0x296+sx//16; lx=sx%16
  return under_role_pixel(role,(sy//8)*2+lx//8,lx%8,sy%8,1)
 bed40_tile(7,boulder40)
# Original native seaweed frame zero and palette6. Index 8 is its
# dark open-water background, leave it transparent to show the floor.
# Preserve all other plant/outline source indices exactly.
for q in range(4):
 def weed40(x,y):
  c=under_weed.getpixel((x+8*(q&1),y+8*(q>>1)))
  return 0 if c==8 else c
 bed40_tile(6,weed40)
# Existing Atlas branch coral has no direct native Emerald equivalent.
# Preserve silhouette but map salmon/black colors into the original
# underwater lavender/cobalt ramp, preserving transparency.
coral40_ramp={0:0,7:14,8:13,11:10,12:11,13:12}
for i in range(28,32):
 source=raw[(bed_words[i]&1023)-512]
 def coral40(x,y):
  val=(source[y*4+x//2]>>(4*(x%2)))&15
  return coral40_ramp[val]
 bed40_tile(11,coral40)
# Filled real reef interiors use complete stock 0x213 two-plane art.
for q in range(4):
 bed40_tile(11,lambda x,y:under_composite(0x213,q,x,y))
assert len(bed40_words)==len(bed40_tiles)==36
assert [w&1023 for w in bed40_words]==[w&1023 for w in bed_words]
# Gen46 directional native seabed. Collapse duplicate flat quarter glyphs
# (216, 2A9 q2/q3 repeat their other halves) and reclaim those exact slots
# for directional faces. No extra VRAM, no surface catalogue mutations.
bed46_tiles=[]
bed46_words=[]
def bed46_tile(bank,blob):
 bed46_words.append((bank<<12)|(bed_words[len(bed46_words)]&1023))
 bed46_tiles.append(blob)
def bed46_role(bank,role,q,composite=False):
 sample=under_composite if composite else under_role_pixel
 bed46_tile(bank,packed_tile(lambda x,y:sample(role,q,x,y)))
# Authentic open sediment. All these source roles are traversable.
for role in (0x216,0x2A9):
 for q in (0,1):bed46_role(11,role,q)
bed46_role(9,0x256,0) # actual native flat abyss, not a dark cliff
# Optional smooth, walkable sediment trim sourced from open native floor
# transitions. Only actual low-relief shoulders may use these.
for role,q in ((0x279,0),(0x282,1),(0x278,0)):bed46_role(11,role,q)
# N/S faces deliberately have different shading and orientation. The
# stock rocky north lip remains bright; the exposed south face descends
# through real dark vertical strata. West/east use asymmetric native
# diagonals, preserving light direction instead of rotating random tiles.
for role,q in ((0x220,0),(0x220,1),(0x21B,0),(0x21B,1),
               (0x210,1),(0x211,0),(0x210,3),(0x211,2),
               (0x208,1),(0x209,0),(0x218,0),(0x219,1)):
 bed46_role(11,role,q,True)
# Preserve original rounded rock and custom coral from the existing
# strip. Native opaque seaweed frame is exactly source 0x201/0x281,
# including the dark background. It creates substantial continuous
# grass beds rather than a checkerboard of transparent wisps.
for i in range(20,24):bed46_tile(7,bed40_tiles[i])
for q in range(4):
 bed46_tile(6,packed_tile(lambda x,y:under_weed.getpixel((x+8*(q&1),y+8*(q>>1)))))
for i in range(28,36):bed46_tile(11,bed40_tiles[i])
assert len(bed46_words)==len(bed46_tiles)==36
assert [w&1023 for w in bed46_words]==[w&1023 for w in bed40_words]

# Mountain-only faces. The original shared contour stencil remains unchanged
# for caves, sandy ridges and dunes. A real south-facing blocking cell can
# show both the rock shoulder and its broad vertical front *inside the same
# metatile*, without drawing a false wall over neighboring walkable ground.
# General 0x79/0x7C (front) and 0x7B/0x7D (side) recur on Mt. Pyre's native
# mountain sides. Sample their vertical rock strata rather than inventing
# foreign terrain textures or stretching a single tiny bevel.
def mountain_stone(role, col, row):
 w=meta(role)[(row//8)*2+col//8]
 shade=pixel(w,col%8,row%8)[0]
 return shade if 10<=shade<=14 else 13 if shade==0 else 14

def mountain_front(col,row):
 # Continuous 11–12px south face. The slight irregular upper edge and
 # shadowed foot are visual only; the original tile footprint is retained.
 lip=4+(col in (2,3,9,13,14))
 if row<lip:return 0
 if row==lip:return 10 if col%5 else 11
 if row==lip+1:return 11 if col%4 else 12
 if row==15:return 8
 sy=min(15,(row-4)*15//11)
 return mountain_stone(0x79 if col<8 else 0x7C,col,sy)

def mountain_wall_pixel(q,k,x,y):
 u=7-x if q&1 else x
 v=7-y if q&2 else y
 col=x+8*(q&1)
 row=y+8*(q>>1)
 # North rim remains shallow, lateral rock walls are visibly thicker.
 # South corners use the broad face only where the actual south edge
 # is open, never a diagonal notch or an interior tile.
 front=bool(q&2) and k in (0,1)
 depth=8 if front else 3+(q&2!=0)
 width=5+(row not in (3,4,10,14))
 if k==3:
  d=(width*depth-u*depth-v*width)//max(width,depth)
 elif k==2:d=width-u
 elif k==1:d=depth-v
 else:
  if u+v<2:return 0
  d=max(width-u,depth-v)
 if d<0:return 0
 if front and (k==1 or depth-v>=width-u):
  return mountain_front(col,row)
 if d==0:return 10 if (row+col)%4 else 11
 if d==1:return 11 if (row+col)%3 else 12
 if k!=3 and (u==0 if k==2 or width-u>depth-v else v==0):return 8
 return mountain_stone(0x7D if q&1 else 0x7B,col,row)

def mountain_shoulder_pixel(q,k,x,y):
 col=x+8*(q&1)
 face=mountain_front(col,y)
 base=0 if k==4 else mountain_wall_pixel(q,k,x,y)
 if not face:return base
 # Keep the outer side outline when a front turns around a convex corner.
 if k in (0,2) and (x==7 if q&1 else x==0):return 8
 return face

mountain_face_first=512+len(raw)
for q in range(4):
 for k in range(4):
  raw.append(packed_tile(lambda x,y:mountain_wall_pixel(q,k,x,y)))
mountain_shoulder_first=512+len(raw)
for q in range(2):
 for k in range(5):
  raw.append(packed_tile(lambda x,y:mountain_shoulder_pixel(q,k,x,y)))

# A contact sheet records before/after for the same real mask geometry.
# This is provenance/visual review, not evidence of a physical GBA screen.
mountain_examples=[0x9B,0x0B,0x09,0x03,0x0F,0x0D]
mountain_compare=Image.new('RGB',(len(mountain_examples)*52,3*92),'#303238')
mountain_labels=ImageDraw.Draw(mountain_compare)
for row,(first,bank) in enumerate(((924,3),(384,8),(971,9))):
 table=definitions if first>=512 else primary
 for j,mask in enumerate(mountain_examples):
  at=((first%512)+lookup[mask])*8
  old=render(table[at:at+8]).resize((32,32),Image.Resampling.NEAREST)
  oldx=j*52
  mountain_compare.paste(old,(oldx,row*92),old)
  mountain_labels.text((oldx,row*92+32),f'{mask:02X} old',fill='white')
 for i,mask in enumerate(masks):
  at=((first%512)+i)*8
  for q,corner in enumerate(corners):
   k=kind(mask,*corner)
   if q<2 and not (mask&4):
    word=(bank<<12)|(mountain_shoulder_first+q*5+k)
   else:
    word=0 if k==4 else (bank<<12)|(mountain_face_first+q*4+k)
   table[at+4+q]=word
 for j,mask in enumerate(mountain_examples):
  at=((first%512)+lookup[mask])*8
  new=render(table[at:at+8]).resize((32,32),Image.Resampling.NEAREST)
  mountain_compare.paste(new,(j*52,row*92+46),new)
  mountain_labels.text((j*52,row*92+78),'new',fill='white')
mountain_compare.save(OUT/'mountain-face-comparison.png')

# Surface-only animated depth contour graphics. Existing native metatile
# roles, bed, reef, lily, mountain and animation strips stay allocated.
from atlas_water_art import depth_frames
depth_inputs=[P/f'anim/water/{i}.png' for i in range(8)]
inputs+=depth_inputs
surface_depth_first=512+len(raw)
surface_depth_frames=depth_frames(depth_inputs)
raw.extend(surface_depth_frames[0])
# Replace the rocky regional stamp's blue-looking legacy shape (its
# palette slots were reused by animated water) with two complete miniature
# native General 0xE0 boulders. The 16x8 passive patch has a clear margin,
# unlike importing the original full-size collidable boulder metatile.
# Walking attributes and the existing regional eligibility are unchanged.
boulder=Image.new('P',(16,16))
for q,w in enumerate(meta(0xE0)[4:]):
 assert w>>12==3
 for y in range(8):
  for x in range(8):
   boulder.putpixel((8*(q%2)+x,8*(q//2)+y),pixel(w,x,y)[0])
boulder=boulder.crop(boulder.getbbox())
scree=Image.new('P',(16,8))
scree.paste(boulder.resize((7,6),Image.Resampling.NEAREST),(1,1))
scree.paste(boulder.transpose(Image.Transpose.FLIP_LEFT_RIGHT).resize((5,4),Image.Resampling.NEAREST),(10,3))
mountain_scree_first=512+len(raw)
for q in range(2):
 raw.append(packed_tile(lambda x,y:scree.getpixel((x+q*8,y))))
 regional_words[4+q]=(8<<12)|(mountain_scree_first+q)
# Same physical four-cell slope stencil, a different highland presentation:
# paint a broad low-contrast shoulder rather than a bright dotted outline.
# Use the existing Emerald-derived grass and stone shades and keep the
# underlying rock texture visible. No extra contour intervals are emitted.
def highland_slope_pixel(mask,x,y,rock):
 a,b,c,d=[(mask>>i)&1 for i in range(4)]
 h=(a*(15-x)+b*x)*(15-y)+(c*(15-x)+d*x)*y
 if h<8 or h>202:return 0
 gx,gy=x%15,y%15
 grain=((gx//2)*19+(gy//2)*31+(gx//2)*(gy//2)*7)%17
 fine=(gx*11+gy*7+gx*gy*3)%11
 if h<50:coverage=4
 elif h<100:coverage=8
 elif h<150:coverage=10
 else:coverage=5
 if grain>=coverage or fine>=9:return 0
 if rock:return 13 if h<100 else 12
 # Native grass bank14 is a softer green than bank15's dark foliage.
 # Avoid a new artificial stripe across the terrace.
 return 14

highland_slope_first=512+len(raw)
highland_slope_words=[]
highland_tiles={}
for rock,bank in [(False,2),(True,8)]:
 for mask in range(16):
  for q in range(4):
   reflected=sum(((mask>>(i^q))&1)<<i for i in range(4))
   data=packed_tile(lambda x,y:highland_slope_pixel(reflected,x,y,rock))
   if not any(data):
    highland_slope_words.append(0)
    continue
   if data not in highland_tiles:
    highland_tiles[data]=512+len(raw)
    raw.append(data)
   highland_slope_words.append((bank<<12)|(q<<10)|highland_tiles[data])
highland_slope_count=512+len(raw)-highland_slope_first
assert highland_slope_count<=28

# Camera-only portal shadow. Extract the arch from the native General
# 0x1B1 dark aperture (palette 3 index 8), not its opaque brown frame,
# and extend its connected interior to the base of the actual cliff face.
# Neutral charcoal uses existing rock palette 8; the surrounding cliff
# (grass-covered, rock or snow) supplies the visible cap and jambs.
cave_arch=[]
for y in range(3,9):
 row=[]
 for x in range(16):
  w=meta(0x1B1)[(y//8)*2+x//8]
  if pixel(w,x%8,y%8)[0]==8:row.append(x)
 assert row==list(range(row[0],row[-1]+1))
 cave_arch.append((row[0],row[-1]))
def cave_shadow(x,y):
 # Native cap starts two pixels lower to fit the existing south face's
 # 4-5px cliff lip, and reaches the physical mouth's south threshold.
 if y<5:return 0
 left,right=cave_arch[min(y-5,len(cave_arch)-1)]
 return 8 if left<=x<=right else 0
cave_mouth_first=512+len(raw)
cave_mouth_words=[]
for q in range(4):
 raw.append(packed_tile(lambda x,y:cave_shadow(x+8*(q%2),y+8*(q//2))))
 cave_mouth_words.append((8<<12)|(cave_mouth_first+q))

# Generation 38: build a dressed stone arch from the same native aperture.
# The authored outdoor mouths (Route114 0x261, JaggedPass 0x25E) use
# General B0/B1/C0/C1 with matching rocky neighbors above and beside them.
# Atlas's physical single opening has to accommodate both jambs within its
# one blocked mouth cell; shrink the native 1B1 aperture horizontally and
# surround its silhouette with a chunky faceted stone frame. Color indices are
# the existing native-derived stone bank (8); never paint the approach.
frame_aperture={(x,y) for y in range(6,16) for x in range(3,13)
                if cave_shadow((x-3)*16//10,y-1)}
def cave_frame(x,y):
 if (x,y) in frame_aperture:return 8
 distance=min(abs(x-a)+abs(y-b) for a,b in frame_aperture)
 # The crown joins the upper cap where one was admitted. Fill the pale
 # native cliff lip across the central span with coarse shaded rock.
 if y<=2 and 2+y<=x<=13-y:
  texture=pixel(meta(0x7C)[y//8*2+x//8],x%8,y%8)[0]
  return 14 if (texture in (13,14) or 5<=x<=10) else 13
 if distance>4:return 0
 # This is a rocky mound, not a bright outline: upper facets take
 # light from the existing native 1B1 masonry texture, recessed sides
 # have irregular shadows, and stones fade into the surrounding cliff.
 texture=pixel(meta(0x1B1)[y//8*2+x//8],x%8,y%8)[0]
 if distance==1 and ((x+y)%5!=0 or x>8):return 14
 if y<=5:
  if x<=7:return {12:11,13:12,14:5}.get(texture,12)
  return {12:12,13:13,14:5}.get(texture,12)
 if x<=6:
  return {12:5,13:11,14:12}.get(texture,12)
 return {12:12,13:13,14:5}.get(texture,13)
cave_frame_first=512+len(raw)
cave_frame_words=[]
for q in range(4):
 raw.append(packed_tile(lambda x,y:cave_frame(x+8*(q%2),y+8*(q//2))))
 cave_frame_words.append((8<<12)|(cave_frame_first+q))

# Optional rock cap, rendered only when the terrain generator actually
# admitted a solid boulder immediately north of a verified cave mouth.
# Reuse the native General E0's rounded rock crown; the lower stone
# follows the native vertical cliff-face texture rather than the isolated
# boulder's concave base, so no strip of walkable-looking turf separates
# this blocked cell from its arch below. Reflect two glyphs to span one
# physical cell without consuming four additional secondary graphics.
def cave_cap_half(x,y):
 # Stretch the native boulder's upper/front facets to the entire cell
 # but omit its tapered foot. Native wall texture fills rare edge holes.
 sy=y*11//15
 tex=pixel(meta(0xE0)[4+sy//8*2+x//8],x%8,sy%8)[0]
 if not tex and y>=8:
  tex=pixel(meta(0x7C)[y//8*2+x//8],x%8,y%8)[0]
 if y>=12:
  face=pixel(meta(0x7C)[y//8*2+x//8],x%8,y%8)[0]
  return {12:12,13:13,14:14,5:14}.get(face,13)
 return {9:10,10:11,11:5,12:12,13:13,14:14,5:14}.get(tex,0)
cave_cap_first=512+len(raw)
for yoff in (0,8):
 raw.append(packed_tile(lambda x,y:cave_cap_half(x,y+yoff)))
cave_cap_words=[0x8000|cave_cap_first,0x8400|cave_cap_first,
                0x8000|(cave_cap_first+1),0x8400|(cave_cap_first+1)]

# Gen39 continuous cliff aperture: one mirrored upper-half glyph joins
# the verified native cliff crown; keep the old lower jambs intact.
wall_rim_rows=('00000000','00000DCC','0000DCBB','000DCBC5',
               '00DCCBEE','0DCCBEE8','0DCCEE88','0CCCE888')
wall_rim_first=512+len(raw)
raw.append(packed_tile(lambda x,y:int(wall_rim_rows[y][x],16)))
wall_rim_words=[0x8000|wall_rim_first,0x8400|wall_rim_first,*cave_frame_words[2:]]

# Static source-art comparison, same original physical mouth location
# and three representative cliff materials. Not an emulator screenshot.
cave_compare=Image.new('RGB',(3*198,326),'#303238')
label=ImageDraw.Draw(cave_compare)
for col,(first,floor,name) in enumerate([(924,888,'Grass/stone'),(384,431,'Rock'),(971,896,'Snow')]):
 def words_for(id):
  table=definitions if id>=512 else primary
  return table[(id%512)*8:(id%512+1)*8]
 cliff=words_for(first+lookup[0x9B]) # N/E/W and diagonals, open south
 floor_words=words_for(floor)
 for row in range(3):
  pic=Image.new('RGBA',(48,32))
  for x in range(3):
   pic.paste(render(cliff),(x*16,0))
   pic.paste(render(floor_words),(x*16,16))
  old_or_new=words_for(175) if row==0 else cliff+(cave_mouth_words if row==1 else cave_frame_words)
  pic.paste(render(old_or_new),(16,0))
  pic=pic.resize((192,128),Image.Resampling.NEAREST)
  # Display the exact 3x2 source cells at 3x, including approach.
  pic=pic.resize((144,96),Image.Resampling.NEAREST)
  x=col*198+4;y=row*108+14
  cave_compare.paste(pic,(x,y),pic)
  label.text((x,y-12),name+' '+('old','shadow','framed')[row],fill='white')
cave_compare.save(OUT/'cave-mouth-comparison.png')
# Compare the optional cap to a physically identical blocked native
# boulder; the lower arch and approach remain unchanged.
cave_cap_compare=Image.new('RGB',(330,170),'#303238')
cap_label=ImageDraw.Draw(cave_cap_compare)
for col,cap in enumerate([words_for(255),words_for(431)+cave_cap_words]):
 pic=Image.new('RGBA',(48,48))
 rock_cliff=words_for(384+lookup[0x9B])
 for x in range(3):
  for y in range(3):
   pic.paste(render(words_for(431)),(x*16,y*16))
  pic.paste(render(rock_cliff),(x*16,16))
 pic.paste(render(cap),(16,0))
 pic.paste(render(rock_cliff+cave_frame_words),(16,16))
 cap_label.text((col*165+4,1),('Isolated rock','Connected stone cap')[col],fill='white')
 pic=pic.resize((144,144),Image.Resampling.NEAREST)
 cave_cap_compare.paste(pic,(col*165+4,15),pic)
cave_cap_compare.save(OUT/'cave-cap-comparison.png')


assert len(attrs)==512 and len(raw)<=512
lines=['/* Generated by dev_scripts/compile_atlas_native.py from native Emerald assets. */','#include "global.h"','#include "atlas_tiles.h"']
def array(t,n,size,values):
 lines.append(f'const {t} {n}[{size}] = {{')
 for i in range(0,len(values),12):lines.append('    '+', '.join(f'0x{x:X}' for x in values[i:i+12])+',')
 lines.append('};')
lines.append(f'const u16 gAtlasFlowFirst = {flow_first};')
array('u32','gAtlasFlowFrames',512,struct.unpack('<512I',b''.join(flow_frames)))
array('u32','gAtlasFlowFrames37',512,struct.unpack('<512I',b''.join(flow37_frames)))
array('u32','gAtlasFlowFrames50',512,struct.unpack('<512I',b''.join(flow50_frames)))
lines.append(f'const u16 gAtlasSurfaceDepthFirst = {surface_depth_first};')
array('u32','gAtlasSurfaceDepthFrames',512,struct.unpack('<512I',b''.join(b''.join(frame) for frame in surface_depth_frames)))
packed=b''.join(raw);array('u32','gAtlasNatureTiles',4096,struct.unpack('<'+'I'*(len(packed)//4),packed))
array('u32','gAtlasBloomAnimFrames',96,struct.unpack('<96I',b''.join(flower_frames)))
# No nonblank Atlas graphic uses bank zero. Preserve the backdrop and
# match the base turf color at every bank boundary. Vary blades and leaves.
assert all(w >> 12 or not (w & 1023) for w in primary + definitions)
palettes[0] = list(original[2])
palettes[0][0] = original[0][0]
palettes[0][1:5] = [(28,31,14),(21,26,9),(12,19,4),(8,11,0)]
palettes[0][12] = (23,27,20)
palettes[0][14:16] = [(11,22,13),(8,22,8)]
lines.append('const u16 gAtlasNaturePalettes[16][16] = {')
for pal in palettes:lines.append('    {'+', '.join(f'0x{r|(g<<5)|(b<<10):04X}' for r,g,b in pal)+'},')
lines.append('};')
array('u16','gAtlasPineWords',36,pine_words)
array('u16','gAtlasFordWords',8,ford_words)
array('u16','gAtlasLilyWords',12,lily_words)
array('u16','gAtlasRegionalWords',8,regional_words)
array('u16','gAtlasGroveWords',3,grove_words)
array('u16','gAtlasBiomeWords',2,biome_words)
array('u16','gAtlasMarshWords',8,marsh_words)
array('u16','gAtlasReefWords',8,reef_words)
array('u16','gAtlasBedWords',36,bed_words)
array('u16','gAtlasBedWords40',36,bed40_words)
array('u32','gAtlasBedTiles40',288,struct.unpack('<288I',b''.join(bed40_tiles)))
array('u16','gAtlasBedWords46',36,bed46_words)
array('u32','gAtlasBedTiles46',288,struct.unpack('<288I',b''.join(bed46_tiles)))
array('u16','gAtlasUnderwaterPalettes40',96,[r|(g<<5)|(b<<10) for r,g,b in under_palettes])
array('u16','gAtlasSlopeWords',256,slope_words)
array('u16','gAtlasHighlandSlopeWords',128,highland_slope_words)
array('u16','gAtlasCaveMouthWords',4,cave_mouth_words)
array('u16','gAtlasCaveFrameWords',4,cave_frame_words)
array('u16','gAtlasCaveCapWords',4,cave_cap_words)
array('u16','gAtlasCaveWallRimWords',4,wall_rim_words)
array('u8','gAtlasPairNotch',93,pair_lookup)
array('u16','gAtlasPrimaryMetatiles',4096,primary);array('u16','gAtlasPrimaryAttributes',512,primary_attrs)
array('u16','gAtlasNatureMetatiles',4096,definitions);array('u16','gAtlasNatureAttributes',512,attrs);array('u8','gAtlasNatureMaskIndex',256,lookup);array('u8','gAtlasGroundNotchIndex',256,notch_lookup)
(R/'src/atlas_tiles_data.c').write_text('\n'.join(lines)+'\n')
(OUT/'roles.json').write_text(json.dumps(roles,indent=2)+'\n')
families=[dict(first=512+i*47,count=46 if i==7 else 47,role=f'water_{i//4}_{i%4}') for i in range(8)]
families += [dict(first=a,count=b,role=c) for a,b,c in [(887,1,'sand_ground_edge_north'),(888,4,'grass'),(892,4,'sand'),(896,4,'snow'),(900,1,'marsh_ground_cover'),(901,14,'sand_ground_edges'),(915,9,'grove'),(924,47,'mountains'),(971,47,'snow_mountains'),(1018,4,'passes'),(1022,2,'flowers')]]
families += [dict(first=384,count=47,role='primary_rock_cliffs'),dict(first=431,count=4,role='primary_rock_floor'),dict(first=435,count=47,role='primary_walkable_sand_ridges')]
families += [dict(first=role,count=1,role=name,source='General 0xE0 full boulder foreground, rock palette 8; generation36 solid obstacle') for role,name in [(255,'solid_rock_boulder'),(287,'solid_grass_boulder')]]
families += [dict(first=128,count=47,role='primary_lowland_sand_cliffs',source='Native sand ridge quarters, separate blocking terrain roles')]
families += [dict(first=192,count=31,role='primary_rock_inner_edges'),dict(first=224,count=31,role='primary_snow_inner_edges')]
families += [dict(first=256,count=31,role='primary_sand_inner_edges',source='General sand quarters and 0xC0/0xC2 inner-corner silhouettes')]
families += [dict(first=322,count=15,role='primary_snow_sand_edges')]
families += [dict(first=337,count=15,role='primary_rock_snow_edges')]
families += [dict(first=352,count=15,role='primary_rock_sand_edges')]
families += [dict(first=367,count=2,role='primary_leafy_undergrowth',source='General 0x00E/016 complete miniature on 0x001 grass; hardware flips, native NORMAL foreground and walkable ground')]
families += [dict(first=369,count=9,role='primary_alternate_broadleaf',source='General 0x1CE/1CF/1D6/1D7/1E6/1E7; existing 3x3 footprint and canopy layer')]
families += [dict(first=378,count=4,role='primary_climate_blooms',source='General 0x004/flower animation; shared reindexed purple/gold glyph strip')]
families += [dict(first=382,count=2,role='primary_surface_ice',source='General 0x13B silhouette, derived snow palette and native lake/sea water')]
families += [dict(first=482,count=15,role='primary_rock_ground_edges'),dict(first=497,count=15,role='primary_snow_ground_edges')]
families += [dict(first=288,count=34,role='primary_cascades',source='Atlas flow animation and General pond banks')]
families += [dict(first=175,count=len(cave_roles),role='primary_cave',source='General 0x1B1 mouth and Cave palette 06 terrain in General stone colors')]
families += [dict(first=64,count=47,role='cave_contours'),dict(first=111,count=6,role='cave_floor_and_rock_variants')]
families += [dict(first=first,count=count,role='primary_material_inner_edges',source='Two-pixel insets over rock and snow') for first,count in pair_ranges]
families.append(dict(first=highland_slope_first,count=highland_slope_count,role='highland_slope_graphics',source='Existing grass/stone palette; diffuse same four-cell physical grade stencil'))
families.append(dict(first=mountain_scree_first,count=2,role='mountain_scree_graphics',source='General 0xE0 complete transparent boulder, two small passive stones'))
families.append(dict(first=mountain_face_first,count=26,role='mountain_face_graphics',source='General 0x79/0x7C vertical front, 0x7B/0x7D side faces; dedicated mountain graphics only'))
families.append(dict(first=223,count=1,role='primary_marsh_root',source='Fortree 0x208 below General 0x015, walkable'))
families.append(dict(first=cave_mouth_first,count=4,role='cave_mouth_shadow_graphics',source='General 0x1B1 dark arch silhouette, neutral rock palette; camera-only over actual mountain cliff'))
families.append(dict(first=cave_frame_first,count=4,role='cave_mouth_stone_frame_graphics',minimum_generation=38,source='General 0x1B1 arch aperture narrowed and framed with existing neutral rock palette; outdoor stone cap and jambs inspired by authored Route114 and JaggedPass mouths; camera only'))
families.append(dict(first=cave_cap_first,count=2,role='cave_mouth_stone_cap_graphics',minimum_generation=38,source='General E0 native rounded boulder crown, 0x7C vertical face texture; reflected halves; camera-only over verified blocked cap north of cave'))
families.append(dict(first=wall_rim_first,count=1,role='cave_wall_rim_graphics',minimum_generation=39,source='General 0x1B1 rounded aperture/rim profile, mirrored upper half; existing gen38 lower jambs; preserves continuous cliff top'))
manifest=dict(source='Original Emerald assets in this Expansion checkout; not open-source artwork',inputs={str(p.relative_to(R)):hashlib.sha256(p.read_bytes()).hexdigest() for p in inputs},raw_tiles=len(raw),metatiles=len(attrs),families=families,animations=dict(flow=dict(first_tile=flow_first,tiles=16,frames=4,period_frames=8),blooms=dict(first_tile=616,tiles=8,frames=3,sequence=[0,1,0,2],phase_offsets=[0,2],period_frames=16)))
manifest['animations']['hydraulic37']=dict(first_tile=flow_first,tiles=16,frames=4,period_frames=8,minimum_generation=37,
 source='General waterfall 496–501 / Route119 0xB3 and 0xB9, Pacifidlog current 1012–1013 / Route132 0x263 rotated south; same historical VRAM slots, downward curtain with native pond-compatible shades')
# Gen39 directly references the existing General waterfall VRAM glyphs:
# exact source words, original bank4 palette and General callback schedule.
# The historical 16 secondary slots remain unchanged for rapids and older saves.
manifest['animations']['hydraulic39_native_fall']=dict(first_tile=496,tiles=6,frames=4,period_frames=16,
 minimum_generation=39,palette=4,source_metatiles=[0xB3,0xB9,0xC1],
 source='Exact General waterfall native animated glyphs 496–501, original palette4 and native metatile quadrant mirroring; no additional VRAM allocation; rapid retains hydraulic37 strip')
manifest['animations']['hydraulic50_rapid']=dict(first_tile=flow_first+12,tiles=4,frames=4,period_frames=8,minimum_generation=50,palette=4,
 roles=['current_a','current_b','inlet_feather','outlet_feather'],
 source='Native Pacifidlog SOUTHWARD_CURRENT 0x28C glyphs 1010/1011 and two-glyph arrangement, reindexed into native General shallow-water palette4; shaped ready-only endpoint feathers use shallow base index6. First twelve flow slots and earlier generations unchanged.')
manifest['underwater40']=dict(first_tile=bed_words[0]&1023,tiles=36,minimum_generation=40,
 roles=dict(sand=[0,4],silt=[4,4],stone=[8,4],shelf_edges=[12,4],solid_reef_edges=[16,4],solid_boulder=[20,4],seaweed=[24,4],coral=[28,4],solid_reef_interior=[32,4]),
 palette_banks=[6,7,8,9,10,11], source='Underwater 0x216/0x2A9/0x232 sediment, 0x232..236 native shelf, 0x206/0x208/0x212/0x213/0x220 reef, complete 0x296+0x297 native boulder, 0x201/0x281 native seaweed frame0; existing Atlas coral silhouette recolored to source palette11. Exact original palette banks6–11 while submerged; same 36 slots, Gen40 tileset load only.')
manifest['underwater46']=dict(first_tile=bed_words[0]&1023,tiles=36,minimum_generation=46,
 roles=dict(sand=[0,2],sediment=[2,2],abyss=[4,1],low_shelf=[5,3],solid_vertical_faces=[8,4],solid_side_faces=[12,4],solid_corners=[16,4],solid_boulder=[20,4],seaweed=[24,4],coral=[28,4],solid_interior=[32,4]),
 palette_banks=[6,7,8,9,10,11], source='Native flat open floors 0x216/0x2A9; real trench 0x256; open low shelves 0x278/0x279/0x282; cardinal directional cliff faces 0x220/0x21B/0x210/0x211/0x208/0x209/0x218/0x219 and bright core 0x213. Exact native 0x201/0x281 opaque seaweed frame0, historical coral/boulder overlays retained. Same 36 slots on gen46 map load; exact previous strips retained.')
manifest['animations']['surface_depth']=dict(first_tile=surface_depth_first,tiles=8,frames=8,period_frames=16,
 source='General animated water tiles 448,454,456; four feather masks between adjacent depth bands')
(ASSETS/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
sheet=Image.new('RGB',(16*40,32*44),'#303238');draw=ImageDraw.Draw(sheet)
for i in range(512):
 im=render(definitions[i*8:i*8+8]);x=i%16*40;y=i//16*44
 sheet.paste(im.resize((32,32),Image.Resampling.NEAREST),(x,y),im.resize((32,32),Image.Resampling.NEAREST));draw.text((x,y+32),f'{i+512:03X}',fill='white')
sheet.save(OUT/'native-role-catalog.png')
rock_sheet=Image.new('RGB',(16*40,4*44),'#303238');draw=ImageDraw.Draw(rock_sheet)
for i in range(51):
 im=render(primary[(384+i)*8:(385+i)*8]);x=i%16*40;y=i//16*44
 rock_sheet.paste(im.resize((32,32),Image.Resampling.NEAREST),(x,y));draw.text((x,y+32),f'{384+i:03X}',fill='white')
rock_sheet.save(OUT/'rock-role-catalog.png')
dune_sheet=Image.new('RGB',(16*40,3*44),'#303238');draw=ImageDraw.Draw(dune_sheet)
for i in range(47):
 im=render(primary[(435+i)*8:(436+i)*8]);x=i%16*40;y=i//16*44
 dune_sheet.paste(im.resize((32,32),Image.Resampling.NEAREST),(x,y));draw.text((x,y+32),f'{435+i:03X}',fill='white')
dune_sheet.save(OUT/'dune-role-catalog.png')
edge_sheet=Image.new('RGB',(16*40,2*44),'#303238');draw=ImageDraw.Draw(edge_sheet)
for i in range(30):
 im=render(primary[(482+i)*8:(483+i)*8]);x=i%15*40;y=i//15*44
 edge_sheet.paste(im.resize((32,32),Image.Resampling.NEAREST),(x,y));draw.text((x,y+32),f'{482+i:03X}',fill='white')
edge_sheet.save(OUT/'material-edge-catalog.png')
print(f'PASS native terrain catalogue: {len(raw)}/512 secondary graphic tiles, {len(attrs)}/512 metatiles; original inputs hashed')

pair_sheet=Image.new('RGB',(15*40,44),'#303238');draw=ImageDraw.Draw(pair_sheet)
for i in range(15):
 im=render(primary[(352+i)*8:(353+i)*8]);pair_sheet.paste(im.resize((32,32),Image.Resampling.NEAREST),(i*40,0));draw.text((i*40,32),f'{352+i:03X}',fill='white')
pair_sheet.save(OUT/'rock-sand-catalog.png')

snowline_sheet=Image.new('RGB',(15*40,44),'#303238');draw=ImageDraw.Draw(snowline_sheet)
for i in range(15):
 im=render(primary[(337+i)*8:(338+i)*8]);snowline_sheet.paste(im.resize((32,32),Image.Resampling.NEAREST),(i*40,0));draw.text((i*40,32),f'{337+i:03X}',fill='white')
snowline_sheet.save(OUT/'rock-snow-catalog.png')

cold_beach_sheet=Image.new('RGB',(15*40,44),'#303238');draw=ImageDraw.Draw(cold_beach_sheet)
for i in range(15):
 im=render(primary[(322+i)*8:(323+i)*8]);cold_beach_sheet.paste(im.resize((32,32),Image.Resampling.NEAREST),(i*40,0));draw.text((i*40,32),f'{322+i:03X}',fill='white')
cold_beach_sheet.save(OUT/'snow-sand-catalog.png')

notch_sheet=Image.new('RGB',(8*64,4*76),'#303238');draw=ImageDraw.Draw(notch_sheet)
for i,m in enumerate(notch_masks):
 im=render(primary[(256+i)*8:(257+i)*8]).resize((64,64),Image.Resampling.NEAREST);x=i%8*64;y=i//8*76
 notch_sheet.paste(im,(x,y));draw.text((x,y+64),f'{m:02X}',fill='white')
notch_sheet.save(OUT/'sand-inner-corners.png')

for first,name in [(192,'rock'),(224,'snow')]:
 sheet=Image.new('RGB',(8*64,4*76),'#303238');draw=ImageDraw.Draw(sheet)
 for i,m in enumerate(notch_masks):
  im=render(primary[(first+i)*8:(first+i+1)*8]).resize((64,64),Image.Resampling.NEAREST);x=i%8*64;y=i//8*76
  sheet.paste(im,(x,y));draw.text((x,y+64),f'{m:02X}',fill='white')
 sheet.save(OUT/f'{name}-inner-corners.png')

# Compare the previous cardinal rule (left) and the compiled corner lookup
# (right) on identical two-material fixtures, independent of seed selection.
fixture=['110001','110001','000011','001111']
directions=[(0,-1),(1,0),(0,1),(-1,0),(1,-1),(1,1),(-1,1),(-1,-1)]
def outer(x,y):
 return fixture[max(0,min(y,3))][max(0,min(x,5))]=='1'
comparison=Image.new('RGB',(196,200),'#182333')
for pair,(edge,inside,outside) in enumerate([(352,431,892),(337,431,896),(322,896,892)]):
 for y in range(4):
  for x in range(6):
   mask=sum(1<<i for i,(dx,dy) in enumerate(directions) if not outer(x+dx,y+dy))
   role=outside if outer(x,y) else inside if mask&15==15 else edge+(mask&15)
   for side in range(2):
    if side and not outer(x,y) and notch_lookup[mask]!=255:
     role=pair_lookup[31*pair+notch_lookup[mask]]
    table=primary if role<512 else definitions
    start=8*(role%512)
    comparison.paste(render(table[start:start+8]),(100*side+16*x,68*pair+16*y))
comparison.resize((784,800),Image.Resampling.NEAREST).save(OUT/'material-comparison.png')
