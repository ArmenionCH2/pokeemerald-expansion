"""Validate native provenance, hardware bounds, animation bindings and regeneration.
This checks asset data, not emulator frame performance or visual quality.
"""
from pathlib import Path
import hashlib,json,re,shutil,struct,subprocess,sys,tempfile
from PIL import Image
R=Path(__file__).resolve().parents[2]
manifest=json.loads((R/'assets/atlas-native/manifest.json').read_text())
assert not (R/'assets/punyworld').exists()
assert not (R/'dev_scripts/compile_atlas_nature.py').exists()
for path,digest in manifest['inputs'].items():
    assert path=='data/tilesets/secondary/pacifidlog/metatiles.bin' or path.startswith(('data/tilesets/primary/general/','data/tilesets/secondary/cave/','data/tilesets/secondary/fortree/','data/tilesets/secondary/pacifidlog/anim/water_currents/','data/tilesets/secondary/underwater/'))
    assert hashlib.sha256((R/path).read_bytes()).hexdigest()==digest
source=(R/'src/atlas_tiles_data.c').read_text()
def array(name):
    text=re.search(r'\b'+name+r'\[[^;=]+\]\s*=\s*\{(.*?)\};',source,re.S)[1]
    return [int(v,16) for v in re.findall(r'0x[0-9a-fA-F]+',text)]
metatiles=array('gAtlasNatureMetatiles');attrs=array('gAtlasNatureAttributes')
assert len(metatiles)==4096 and len(attrs)==512 and manifest['metatiles']==512
assert all((w&1023)<512+manifest['raw_tiles'] and (w>>12)<13 for w in metatiles)
primary=array('gAtlasPrimaryMetatiles');primary_attrs=array('gAtlasPrimaryAttributes')
assert len(primary)==4096 and len(primary_attrs)==512
assert all((w&1023)<512+manifest['raw_tiles'] and (w>>12)<13 for w in primary)
# Frozen released physical metadata and every unaffected native metatile
# word. New mountain faces may replace the foreground of the three named
# mountain families; no accidental changes to cave/sand/water/ground roles.
def words_digest(words,fmt='H'):
    return hashlib.sha256(struct.pack('<'+fmt*len(words),*words)).hexdigest()
assert words_digest(attrs)=='fe4e86cae5c7ebeedc6ce17c792ae4ef1e1b851cf56b60315fa1debf403f5fb5'
assert words_digest(metatiles[:(924-512)*8]+metatiles[(1018-512)*8:])=='506586091c7253710ac05a7abda852b6de7e6b9968e8af6a5dd53d1615f7d042'
native=struct.unpack('<4096H',(R/'data/tilesets/primary/general/metatiles.bin').read_bytes())
native_attrs=struct.unpack('<512H',(R/'data/tilesets/primary/general/metatile_attributes.bin').read_bytes())
# Preserve the exact historical digest outside the two previously unused slots.
# Reinsert their original (never emitted) General words for comparison.
legacy_primary=list(primary)
legacy_attrs=list(primary_attrs)
for role in (255,287):
    legacy_primary[role*8:role*8+8]=native[role*8:role*8+8]
    legacy_attrs[role]=native_attrs[role]
assert words_digest(legacy_attrs)=='7fe23e28cf0ed60946ca709ec5ee2abe88863413bfbfebd092c810f9c4d1554d'
assert words_digest(legacy_primary[:384*8]+legacy_primary[431*8:])=='f0458f6b40c318a557a58650404eb0dd1bc67a70ba2301374629b57c32581026'

flow=manifest['animations']['flow']['first_tile']
pair_roles=array('gAtlasPairNotch')
assert len(pair_roles)==93
assert set(pair_roles)==set(range(2,13))|set(range(14,64))|set(range(117,128))|set(range(186,192))
for role in range(512):
    if role in (255,287):
        assert primary_attrs[role]==0x1000
        base=primary[431*8:431*8+4] if role==255 else native[8:12]
        assert primary[role*8:role*8+4]==list(base)
        assert primary[role*8+4:role*8+8]==[(w&0xFFF)|0x8000 for w in native[0xE0*8+4:0xE0*8+8]]
        continue
    if role==223:
        assert primary_attrs[role]==0x1000
        continue
    if role in pair_roles:
        assert primary_attrs[role]==0x1000
        continue
    if 64<=role<117:
        assert primary_attrs[role]==0x1000
        continue
    if 175<=role<186:
        words=primary[role*8:(role+1)*8]
        assert primary_attrs[role]==0x1000
        if role==175: assert words==list(native[433*8:434*8])
        else: assert all(w>>12==3 and (w&1023)>=512 for w in words[:4])
        continue
    if 288<=role<322:
        words=primary[role*8:(role+1)*8]
        row=role-288 if role<=291 else (role-292)%3
        assert words[:4]==[0x1000+flow+row*4+i for i in range(4)]
        assert sum(bool(w) for w in words[4:])==(2 if role>=292 else 0)
        assert primary_attrs[role]==0x1010
        continue
    if 128<=role<175 or 192<=role<223 or 224<=role<255 or 256<=role<287 or 322<=role<512:continue
    assert primary[role*8:(role+1)*8]==list(native[role*8:(role+1)*8])
    assert primary_attrs[role]==native_attrs[role]
assert all(primary_attrs[i]==0x1000 for i in range(322,367))
assert all(primary_attrs[i]==0x1021 for i in range(256,287))
for i in range(47):
    assert primary[(128+i)*8:(129+i)*8]==primary[(435+i)*8:(436+i)*8]
    assert primary_attrs[128+i]==0x1021
assert all(primary_attrs[i]==0x1000 for first in [192,224] for i in range(first,first+31))
assert primary_attrs[367:369]==[0,0]
assert primary[367*8:367*8+4]==list(native[8:12])
assert primary[368*8:369*8]==[primary[367*8+(i^1)]^1024 for i in range(8)]
assert all(primary_attrs[i]==0x2000 for i in range(369,378))
assert all(primary_attrs[i]==0x1000 for i in range(378,382))
for role,original,behavior in [(382,0xA1,0x1010),(383,0x170,0x1015)]:
    words=primary[role*8:(role+1)*8]
    assert words[:4]==list(native[original*8:original*8+4])
    assert primary_attrs[role]==behavior
    assert all(w>>12==6 and ((w&1023)==512 or (w&1023)>=624) for w in words[4:])
    assert any((w&1023)>=624 for w in words[4:])
assert all(primary[i*8:i*8+4]==list(native[8:12]) for i in range(369,378))
# All 256 neighbor configurations, including diagonal-only notches.
# The cave and sand families retain the original five quarter shapes.
# Rock/green/snow mountains use a dedicated face/shoulder family; the
# upper shoulder continuation is authorized only by a missing south edge.
indices=array('gAtlasNatureMaskIndex')
assert len(indices)==256 and set(indices)==set(range(47))
mountain=next(f for f in manifest['families'] if f['role']=='mountain_face_graphics')
assert mountain['count']==26 and mountain['first']>=950
mountain_first=mountain['first']
shapes=[{} for _ in range(4)]
mountain_roles=set()
for mask,i in enumerate(indices):
    for first,bank,base in [(64,3,177),(128,7,892),(384,8,431),(435,7,892),(924,3,888),(971,9,896)]:
        table=metatiles if first>=512 else primary
        start=(first%512+i)*8
        words=table[start:start+8]
        ground=metatiles if base>=512 else primary
        assert words[:4]==ground[(base%512)*8:(base%512)*8+4]
        for q,(a,b,d) in enumerate([(0,3,7),(0,1,4),(2,3,6),(2,1,5)]):
            sides=(bool(mask&(1<<a)),bool(mask&(1<<b)))
            key=sides+(all(sides) and bool(mask&(1<<d)),)
            w=words[4+q]
            if first in (384,924,971):
                # Independently classify the two cardinal contacts and the
                # joining diagonal: both+diagonal interior, both/no diagonal
                # notch, one side edge, neither corner.
                aPresent,bPresent=sides
                k=(4 if key[2] else 3) if all(sides) else 2 if aPresent else 1 if bPresent else 0
                if q<2 and not (mask&4):
                    expected=(bank<<12)|(mountain_first+16+q*5+k)
                else:
                    expected=0 if k==4 else (bank<<12)|(mountain_first+q*4+k)
                assert w==expected
                mountain_roles.add((first,i))
            else:
                if all(key):assert w==0
                else:assert w>>12==bank and 624<=w%1024<flow
                assert shapes[q].setdefault(key,w%1024)==w%1024
assert all(len(set(v.values()))==5 for v in shapes)
assert len(mountain_roles)==3*47
for table in (primary,metatiles):
    for i,w in enumerate(table):
        if flow<=w%1024<flow+16:assert table is primary and 288<=i//8<322

# The only newly used palette belongs to rock/sand edges. Existing terrain and
# native animation references retain all original palette words.
assert not any(w>>12==12 for w in metatiles)
assert not any(w>>12==12 for i,w in enumerate(primary) if not 322*8<=i<367*8 and i//8 not in pair_roles)
pals=array('gAtlasNaturePalettes')
assert words_digest(pals)=='808ad20672bd144d4934b8bcd0723eafc73f995b2c689888ce9c307a57a3184b'
# Only Atlas uses bank zero for the alternate vegetation palette.
assert all(w >> 12 or not (w & 1023) for w in primary + metatiles)
assert {i for i in range(16) if pals[i] != pals[32+i]} == {1,2,3,4,12,14,15}
for bank in range(1,6):
    palette_path = R/f'data/tilesets/primary/general/palettes/{bank:02d}.pal'
    for i, line in enumerate(palette_path.read_text().splitlines()[3:19]):
        r,g,b = (int(v)//8 for v in line.split())
        assert pals[bank*16+i] == r | (g << 5) | (b << 10)
# Spare low entries must remain unreferenced by all pre-existing roles. New
# blossoms change only the native petal/center colors; grass and leaves match.
native_tiles=Image.open(R/'data/tilesets/primary/general/tiles.png')
raw=b''.join(struct.pack('<I',n) for n in array('gAtlasNatureTiles'))
assert hashlib.sha256(raw[:438*32]).hexdigest()=='1b77aeb328b25d31dbd1c45ed1a19af63332d77638d7666a837587201e8de55f'
motion=b''.join(struct.pack('<I',n) for n in array('gAtlasFlowFrames'))
assert len(motion)==2048 and raw[(flow-512)*32:(flow-512)*32+512]==motion[:512]
for role in range(4):
    assert len({motion[i+role*128:i+role*128+128] for i in range(0,2048,512)})==4
for i in range(0,2048,512):
    for row in (0,47,48,63):
        for col in range(2):
            off=i+(row//8*2+col)*32+row%8*4
            assert motion[off:off+4]==bytes([0x99])*4
# The modern same-slot flow table is independent of historical bytes. Native
# Route119 and Route132 establish authored glyph selection, not that Atlas
# reproduces their maps or forces a native current. Verify source reindex,
# direction and seams, all animated roles and a matched old graphics budget.
new_motion=b''.join(struct.pack('<I',n) for n in array('gAtlasFlowFrames37'))
hydraulic=manifest['animations']['hydraulic37']
assert len(new_motion)==len(motion)==2048 and new_motion!=motion
assert hydraulic['first_tile']==flow and hydraulic['tiles']==16 and hydraulic['frames']==4
assert hydraulic['minimum_generation']==37 and hydraulic['period_frames']==8 and manifest['raw_tiles']==512
assert native[0xB3*8:0xB3*8+4]==(0x41F0,0x45F0,0x41F1,0x45F1)
assert native[0xB9*8:0xB9*8+4]==(0x41F2,0x45F2,0x41F3,0x45F3)
assert native[0xC1*8:0xC1*8+4]==(0x41F4,0x45F4,0x41F5,0x45F5)
# Gen39 refers directly to the unchanged native General animation bank,
# not the historical rotated/reindexed secondary strip. Verify all four
# original frames are authentic horizontal waves, all used indices blue
# or gray/white in the existing unchanged bank4 palette.
native_fall=manifest['animations']['hydraulic39_native_fall']
assert native_fall['first_tile']==496 and native_fall['tiles']==6 and native_fall['frames']==4
assert native_fall['period_frames']==16 and native_fall['palette']==4 and native_fall['minimum_generation']==39
assert native_fall['source_metatiles']==[0xB3,0xB9,0xC1]
native_frames=[]
for t in range(4):
    im=Image.open(R/f'data/tilesets/primary/general/anim/waterfall/{t}.png')
    assert im.size==(8,48)
    used=set(im.getdata())
    assert used=={2,8,11,12,13,14}
    for color in used:
        rgb=pals[4*16+color]
        r,g,b=((rgb>>shift)&31 for shift in (0,5,10))
        assert b>=g>=r
    # Native horizontal bands vary as rows, not vertical curtains.
    assert sum(len({im.getpixel((x,y)) for x in range(8)})==1 for y in range(48))>=24
    native_frames.append(im.tobytes())
assert len(set(native_frames))==4

current_native=(R/'data/tilesets/secondary/pacifidlog/metatiles.bin').read_bytes()
assert struct.unpack_from('<4H',current_native,(0x263-512)*16)==(0x43F4,0x43F5,0x43F5,0x43F4)
for route,w,h,roles_at_site in [('Route119',40,140,{0xB3,0xB9}),('Route132',80,40,{0x263})]:
    layout=struct.unpack('<'+str(w*h)+'H',(R/f'data/layouts/{route}/map.bin').read_bytes())
    assert roles_at_site<={entry&1023 for entry in layout}
def modern_pixel(frame,x,y):
    offset=frame*512+(y//8*2+x//8)*32+(y%8)*4+(x%8)//2
    return (new_motion[offset]>>(4*(x%2)))&15
for role in range(4):
    assert len({new_motion[t*512+role*128:t*512+(role+1)*128] for t in range(4)})==4
for t in range(4):
    waterfall_source=Image.open(R/f'data/tilesets/primary/general/anim/waterfall/{t}.png')
    current=Image.open(R/f'data/tilesets/secondary/pacifidlog/anim/water_currents/{2*t}.png')
    palette={8:10,14:9,13:4,12:3,11:2,2:1}
    current_palette={9:10,8:9,14:4,13:3,12:2,11:1}
    for x in range(16):
        assert modern_pixel(t,x,0)==modern_pixel(t,x,47)==9
        assert len({modern_pixel(t,x,y) for y in (15,16,31,32)})==1
        assert modern_pixel(t,x,48)==modern_pixel(t,x,63)
        sx=min(x,15-x)
        for y in range(2,8):
            assert modern_pixel(t,x,y)==palette[waterfall_source.getpixel((sx,y))]
        # The connected face no longer repeats a horizontal lip every 16
        # pixels. Each bright ribbon persists down the full repeated face;
        # dark streams stay distinct, even as the glints descend.
        shades={modern_pixel(t,x,y) for y in range(16,32)}
        base=(10,4,3,2,3,4,10,9,4,3,2,3,4,10,10,10)[x]
        bright={2:{1,2},3:{2,3},4:{3,4},9:{9,10},10:{4,10}}[base]
        assert shades<=bright
        if base in (2,3,4,9):assert shades==bright
        for y in range(16):
            # Independent native [4,5;5,4] arrangement, then anticlockwise
            # rotation into actual Atlas south-flowing channels.
            ix=15-(y%15);iy=x
            qx,qy=ix//8,iy//8
            native_glyph=(4,5,5,4)[2*qy+qx]
            px=(native_glyph%2)*8+ix%8;py=(native_glyph//2)*8+iy%8
            assert modern_pixel(t,x,y+48)==current_palette[current.getpixel((px,py))]
    assert set(modern_pixel(t,x,y) for x in range(16) for y in range(64))<={1,2,3,4,9,10}
    # No broad feature ends in transparent pixels or native sea blue.
    # A visible plunge basin has falling highlights and blue receding area.
    foam={modern_pixel(t,x,y) for x in range(16) for y in range(34,47)}
    assert 9 in foam and (1 in foam or 2 in foam) and 3 in foam
# Gen50 replaces only the four current glyphs in the existing upload.
# Slots 0..11 retain the exact earlier bytes; ordinary waterfalls use the
# native primary bank independently. The body must be the authentic
# SOUTHWARD_CURRENT pair (not a rotated westward animation).
rapid50=b''.join(struct.pack('<I',n) for n in array('gAtlasFlowFrames50'))
assert len(rapid50)==len(new_motion)==2048
rapid_manifest=manifest['animations']['hydraulic50_rapid']
assert rapid_manifest['first_tile']==flow+12 and rapid_manifest['tiles']==4
assert rapid_manifest['frames']==4 and rapid_manifest['period_frames']==8
assert rapid_manifest['minimum_generation']==50 and rapid_manifest['palette']==4
assert struct.unpack_from('<4H',current_native,(0x28C-512)*16)==(0x43F2,0x43F3,0x43F3,0x43F2)
def rapid50_pixel(t,slot,x,y):
    off=t*512+(12+slot)*32+y*4+x//2
    return (rapid50[off]>>(4*(x%2)))&15
rapid_ramp={9:6,8:13,14:12,13:11,12:2,11:1}
for value in set(rapid_ramp.values()):
    rgb=pals[4*16+value];r,g,b=((rgb>>shift)&31 for shift in (0,5,10))
    assert b>=g>=r
for t in range(4):
    assert rapid50[t*512:t*512+384]==new_motion[t*512:t*512+384]
    current=Image.open(R/f'data/tilesets/secondary/pacifidlog/anim/water_currents/{2*t}.png')
    for slot in range(2):
        for y in range(8):
            for x in range(8):
                assert rapid50_pixel(t,slot,x,y)==rapid_ramp[current.getpixel((slot*8+x,8+y))]
    for direction in range(2):
        for x in range(8):
            assert rapid50_pixel(t,2+direction,x,7*direction)==6 # genuine shallow seam
            for y in range(8):
                color=rapid50_pixel(t,2+direction,x,y)
                assert color in rapid_ramp.values()
                v=y if direction==0 else 7-y
                inset=(2,3,3,4,4,3,2,2)[x]
                if v<inset: assert color==6
                elif v==inset: assert color in (6,13)
                else: assert color==rapid50_pixel(t,direction,x,y)
assert len({rapid50[t*512+384:t*512+448] for t in range(4)})==4
assert len({rapid50[t*512+448:(t+1)*512] for t in range(4)})==4
assert raw[:32]==bytes(32) # transparent quadrant shared by sparse overlays
frames=b''.join(struct.pack('<I',n) for n in array('gAtlasBloomAnimFrames'))
assert len(frames)==384 and frames[:128]==raw[104*32:108*32]==raw[108*32:112*32]
lookup={index:i for i,index in enumerate([2,3,4,9,11,12,13,14,15],1)}
for frame in range(3):
    im=Image.open(R/f'data/tilesets/primary/general/anim/flower/{frame}.png');expected=bytearray()
    for q in range(4):
        values=[lookup[im.getpixel(((q%2)*8+x,(q//2)*8+y))] for y in range(8) for x in range(8)]
        expected.extend(values[i]|values[i+1]<<4 for i in range(0,64,2))
    assert frames[frame*128:(frame+1)*128]==bytes(expected)
assert len({frames[i*128:(i+1)*128] for i in range(3)})==3
for role in range(512):
    if 378<=role<382:continue
    assert all(not 616<=(w&1023)<624 for w in primary[role*8:(role+1)*8])
assert all(not 616<=(w&1023)<624 for w in metatiles)
headers=(R/'src/data/tilesets/headers.h').read_text()
assert '.callback = InitTilesetAnim_AtlasGeneral' in re.search(r'gTileset_AtlasPrimary\s*=\s*\{(.*?)\};',headers,re.S)[1]

def index_at(w,x,y):
    tile=w&1023;x=7-x if w&1024 else x;y=7-y if w&2048 else y
    if tile<512:return native_tiles.getpixel(((tile%16)*8+x,(tile//16)*8+y))
    value=raw[(tile-512)*32+y*4+x//2];return (value>>(4*(x%2)))&15
# New strata must stay inside their metatile; all actual south-facing
# silhouettes join at the upper/lower quarter seam without isolated pixels.
# Separate inward corner notches may be disconnected by design.
for graphic in range(mountain_first,mountain_first+26):
    occupied={(x,y) for y in range(8) for x in range(8) if index_at(graphic,x,y)}
    assert occupied
    flood=[occupied.pop()]
    while flood:
        x,y=flood.pop()
        for p in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
            if p in occupied:occupied.remove(p);flood.append(p)
    assert not occupied,(graphic,'isolated mountain foreground fragment')
for mask,i in enumerate(indices):
    if mask&4:continue
    for first,table in ((384,primary),(924,metatiles),(971,metatiles)):
        words=table[((first%512)+i)*8+4:((first%512)+i+1)*8]
        def painted(x,y):
            word=words[x//8+2*(y//8)]
            return word and index_at(word,x%8,y%8)
        assert all(painted(x,y) for x in range(2,14) for y in (7,8,15))
        assert all(painted(x,15)==8 for x in range(2,14))
# Animated camera-only depth words are separate from every static metatile
# and its existing animation. Independently replay each native indexed source
# pixel and assert the feather mask preserves the inner deep-water core.
depth_anim=manifest['animations']['surface_depth']
depth_first=depth_anim['first_tile']
assert depth_anim['tiles']==8 and depth_anim['frames']==8 and depth_anim['period_frames']==16
assert int(re.search(r'gAtlasSurfaceDepthFirst\s*=\s*(\d+)',source)[1])==depth_first
assert depth_first>=950 and depth_first+8<=512+manifest['raw_tiles']
assert not (set(range(depth_first,depth_first+8)) & ({w&1023 for w in primary+metatiles}|set(range(mountain_first,mountain_first+26))))
depth_frames=struct.pack('<512I',*array('gAtlasSurfaceDepthFrames'))
assert len(depth_frames)==8*8*32
assert raw[(depth_first-512)*32:(depth_first-512+8)*32]==depth_frames[:8*32]
assert len({depth_frames[i:i+256] for i in range(0,len(depth_frames),256)})>1
for phase in range(8):
    with Image.open(R/f'data/tilesets/primary/general/anim/water/{phase}.png') as source_water:
        assert source_water.mode=='P'
        def source_pixel(tile,x,y):
            n=tile-432
            return source_water.getpixel(((n%(source_water.width//8))*8+x,(n//(source_water.width//8))*8+y))
        for tier,(low,high) in enumerate(((448,454),(454,456))):
            for motif in range(4):
                for y in range(8):
                    for x in range(8):
                        packed=depth_frames[phase*256+(tier*4+motif)*32+y*4+x//2]
                        actual=(packed>>(4*(x%2)))&15
                        # Same native palette index from one of the two
                        # original animated surfaces; no new transparent hole.
                        shallow=source_pixel(low,x,y)
                        deep=source_pixel(high,x,y)
                        assert actual and actual in (shallow,deep)
                        if x>=4 and y>=4:assert actual==deep
                        if motif==0 and y==0:assert actual==shallow
                        if motif==1 and x==0:assert actual==shallow
                        if motif==2 and (x==0 or y==0):assert actual==shallow
                        if motif==3 and x+y<3:assert actual==shallow
                        if motif==3 and x+y>=4:assert actual==deep
anims=(R/'src/tileset_anims.c').read_text()
assert re.search(r'if \(timer % 16 == 1\)\s*AppendTilesetAnimToBuffer\(\(const u16 \*\)\(gAtlasSurfaceDepthFrames \+ \(timer / 16 % 8\) \* 64\)',anims)
# Slopes use graphics only, no new metatile IDs. All masks sharing two
# endpoints must paint exactly the same pixels along their common edge.
slope_words=array('gAtlasSlopeWords')
assert len(slope_words)==256 and manifest['raw_tiles']<=512
assert words_digest(slope_words)=='9dbc4a652e2f76aff737c204c843bea9c1d64809ce10b6aee3122bd932f843fb'
used_graphics={w&1023 for w in primary+metatiles}
# Reconstruct the foreground from all nine metatiles, including hardware flips.
pine=array('gAtlasPineWords')
assert len(pine)==36
reserved=used_graphics | {w&1023 for w in slope_words}
assert all(not w or (w>>12==2 and 512<=(w&1023)<512+manifest['raw_tiles']
                     and w&1023 not in reserved) for w in pine)
pixels=set()
for y in range(48):
    for x in range(48):
        part=x//16+3*(y//16)
        w=pine[4*part+x//8%2+2*(y//8%2)]
        if w and index_at(w,x%8,y%8):pixels.add((x,y))
assert {x//16+3*(y//16) for x,y in pixels}==set(range(9))
pending=[pixels.pop()]
while pending:
    x,y=pending.pop()
    for point in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
        if point in pixels:
            pixels.remove(point)
            pending.append(point)
assert not pixels, 'disconnected pine pixels'
# A ford occupies only a transparent overlay. The full freshwater role
# has no bank art. Partial masks retain their own foreground beneath it.
ford=array('gAtlasFordWords')
assert len(ford)==8 and len({w&1023 for w in ford})==8
occupied=reserved | {w&1023 for w in pine}
assert all(w>>12==8 and 512<=(w&1023)<512+manifest['raw_tiles']
           and (w&1023) not in occupied for w in ford)
assert attrs[46]==0x1010 and metatiles[46*8+4:47*8]==[0]*4
lily=array('gAtlasLilyWords')
assert len(lily)==12 and len({w&1023 for w in lily})==4
assert all(512<=(w&1023)<512+manifest['raw_tiles']
           and (w&1023) not in occupied | {f&1023 for f in ford} for w in lily)
assert [w>>12 for w in lily]==[10]*8+[11,11,10,10]
for first in (0,4,8):
    assert lily[first]^1024==lily[first+1]
    assert lily[first+2:first+4]==lily[2:4]
regional=array("gAtlasRegionalWords")
claimed=reserved | {w&1023 for w in pine+ford+lily} | set(range(flow,flow+16)) | set(range(616,624))
assert [w>>12 for w in regional]==[1,1,2,2,8,8,9,9]
scree=next(f for f in manifest['families'] if f['role']=='mountain_scree_graphics')
assert scree['count']==2 and [w&1023 for w in regional[4:6]]==list(range(scree['first'],scree['first']+2))
stone={(x,y) for x in range(16) for y in range(8) if index_at(regional[4+x//8],x%8,y)}
assert all(1<=x<15 and 1<=y<7 for x,y in stone)
components=[]
while stone:
    first_pixel=stone.pop()
    pending=[first_pixel];piece={first_pixel}
    while pending:
        x,y=pending.pop()
        for p in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
            if p in stone:stone.remove(p);pending.append(p);piece.add(p)
    components.append(piece)
assert len(components)==2
boxes=sorted((min(x for x,y in c),max(x for x,y in c),min(y for x,y in c),max(y for x,y in c)) for c in components)
assert boxes[0][0]>=1 and boxes[0][1]<=7 and boxes[1][0]>=10 and boxes[1][1]<=14
assert len({w&1023 for w in regional})==8
assert all(512<(w&1023)<512+manifest["raw_tiles"] and (w&1023) not in claimed for w in regional)
grove=array("gAtlasGroveWords")
assert [w>>12 for w in grove]==[1,2,5] and len({w&1023 for w in grove})==3
assert all(512<(w&1023)<512+manifest["raw_tiles"] and (w&1023) not in claimed | {r&1023 for r in regional} for w in grove)
biome=array("gAtlasBiomeWords")
assert [w>>12 for w in biome]==[10,7] and len({w&1023 for w in biome})==2
assert all(512<(w&1023)<512+manifest["raw_tiles"] and (w&1023) not in claimed | {r&1023 for r in regional+grove} for w in biome)
# The reflected corner mask must address the same graphics as its NW view.
for m in range(4):
    for mask in range(16):
        for q in range(4):
            reflected=sum(((mask>>(i^q))&1)<<i for i in range(4))
            nw=slope_words[m*64+reflected*4]
            assert slope_words[m*64+mask*4+q]==(nw|(q<<10) if nw else 0)
assert len({w&1023 for w in slope_words if w})<=48

marsh=array('gAtlasMarshWords')
reef=array('gAtlasReefWords')
bed=array('gAtlasBedWords')
assert [w>>12 for w in bed]==[4]*24+[10]*4+[1]*8
# Bed graphics predate the appended mountain/depth overlays. Do not tie
# their stable IDs to whichever compiler block happens to be last.
assert [w&1023 for w in bed]==list(range(914,950))
assert words_digest(bed)=='c2f1c4b8a76ad765b2ad5a2f7a518b1e5098b0c46b3b9799be8254a7bcc88b06'
# Entire 512-glyph released Gen39 bank stays byte-exact. Gen40 supplies
# only an alternate strip at map load, with no new slots or palette edits.
assert hashlib.sha256(raw).hexdigest()=='254e9c5f4d24769ba204be2252660c4640ccb4c46ef79c6db9dc95197303957b'
modern_bed=array('gAtlasBedWords40')
modern_pixels=struct.pack('<288I',*array('gAtlasBedTiles40'))
modern_manifest=manifest['underwater40']
assert modern_manifest['first_tile']==914 and modern_manifest['tiles']==36 and modern_manifest['minimum_generation']==40
assert [w&1023 for w in modern_bed]==list(range(914,950))
assert [w>>12 for w in modern_bed]==[11]*20+[7]*4+[6]*4+[11]*8
assert len(modern_pixels)==36*32 and manifest['raw_tiles']==512
def bed40_index(q,x,y):
    return (modern_pixels[q*32+y*4+x//2]>>(4*(x%2)))&15
# No blank pixels in floor/shelf or actual solid reef formations.
for q in [*range(20),*range(32,36)]:
    assert all(bed40_index(q,x,y) for y in range(8) for x in range(8))
# Stock original underwater floor and plant/stone silhouettes, complete
# native blocks rather than scattered hand-drawn fragments.
under_path=R/'data/tilesets/secondary/underwater'
under_tiles=Image.open(under_path/'tiles.png')
under_native=(under_path/'metatiles.bin').read_bytes()
def under_source_pixel(role,q,x,y,layer=0):
    word=struct.unpack_from('<H',under_native,(role-512)*16+(layer*4+q)*2)[0]
    n=word&511
    return under_tiles.getpixel((n%16*8+(7-x if word&1024 else x),n//16*8+(7-y if word&2048 else y)))
# All six native palette banks are copied bit-for-bit. The bank numbers
# exactly match the original underwater tileset, not surface variants.
under_palettes=array('gAtlasUnderwaterPalettes40')
assert modern_manifest['palette_banks']==list(range(6,12))
assert len(under_palettes)==96
for bank in range(6,12):
    for i,line in enumerate((under_path/'palettes'/f'{bank:02d}.pal').read_text().splitlines()[3:19]):
        r,g,b=(int(v)//8 for v in line.split())
        assert under_palettes[(bank-6)*16+i]==r|(g<<5)|(b<<10)
# Native layout grammar: these are actual packed source-map entries, not
# guessed roles from a contact sheet. The two animated kelp roles occupy
# large connected traversable beds in shallower routes and neither appears
# in either deep route. Open violet sediment and dark trench floor are
# distinct from the bright solid raised rock and its directional borders.
under_layouts=json.loads((R/'data/layouts/layouts.json').read_text())['layouts']
under_role_counts={}
for route,kelp_count,largest_bed in ((124,406,167),(126,635,233),(127,0,0),(128,0,0)):
    layout=next(x for x in under_layouts if x['name']==f'Underwater_Route{route}_Layout')
    width,height=layout['width'],layout['height']
    entries=struct.unpack('<'+'H'*(width*height),(R/layout['blockdata_filepath']).read_bytes())
    kelp=set()
    for i,entry in enumerate(entries):
        role=entry&1023; blocked=bool(entry&0xc00)
        counts=under_role_counts.setdefault(role,[0,0]);counts[blocked]+=1
        if role in (0x201,0x281):
            assert not blocked
            kelp.add((i%width,i//width))
    assert len(kelp)==kelp_count
    largest=0
    while kelp:
        component=[kelp.pop()]
        for x,y in component:
            for neighbor in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                if neighbor in kelp:
                    kelp.remove(neighbor);component.append(neighbor)
        largest=max(largest,len(component))
    assert largest==largest_bed
assert under_role_counts[0x216]==[986,0]   # smooth marine floor
assert under_role_counts[0x2a9]==[385,0]   # alternate clean floor
assert under_role_counts[0x256]==[115,0]   # dark trench floor
assert under_role_counts[0x213]==[7,13643] # raised stone plateau
assert under_role_counts[0x215]==[0,684]   # directional stone bank
assert under_role_counts[0x217]==[0,1238]
assert under_role_counts[0x232]==[11,0]    # transition, not generic fill
for role,words in ((0x201,[0x83f0,0x83f1,0x83f2,0x83f3]),
                   (0x281,[0x63f0,0x63f1,0x63f2,0x63f3]),
                   (0x216,[0xb2d8,0xb2d9,0xb2d9,0xb2d8]),
                   (0x2a9,[0xb222,0xb223,0xb223,0xb222]),
                   (0x256,[0x92dc]*4)):
    assert list(struct.unpack_from('<4H',under_native,(role-512)*16))==words
for i,role in enumerate((0x216,0x2a9,0x232)):
    for q in range(4):
        for y in range(8):
            for x in range(8):
                assert bed40_index(4*i+q,x,y)==under_source_pixel(role,q,x,y)
for i,(role,q) in enumerate(((0x233,1),(0x232,0),(0x235,0),(0x236,0),
                            (0x220,1),(0x212,0),(0x208,0),(0x206,0))):
    for y in range(8):
        for x in range(8):
            assert bed40_index(12+i,x,y)==(under_source_pixel(role,q,x,y,1) or under_source_pixel(role,q,x,y))
weed=Image.open(under_path/'anim/seaweed/0.png')
coral40_ramp={0:0,7:14,8:13,11:10,12:11,13:12}
for q in range(4):
    for y in range(8):
        for x in range(8):
            c=weed.getpixel((x+8*(q&1),y+8*(q>>1)))
            assert bed40_index(24+q,x,y)==(c if c!=8 else 0)
            sx=(x+8*(q&1))*2; sy=y+8*(q>>1); lx=sx%16
            assert bed40_index(20+q,x,y)==under_source_pixel(0x296+sx//16,(sy//8)*2+lx//8,lx%8,sy%8,1)
            old=(raw[(914+28+q-512)*32+y*4+x//2]>>(4*(x%2)))&15
            assert bed40_index(28+q,x,y)==coral40_ramp[old]
            assert bed40_index(32+q,x,y)==(under_source_pixel(0x213,q,x,y,1) or under_source_pixel(0x213,q,x,y))
for first in (20,24,28):
    colors={bed40_index(first+q,x,y) for q in range(4) for y in range(8) for x in range(8)}
    assert 0 in colors and len(colors)>=4
# Gen46 is a separately loaded strip with the exact same 36 VRAM slots.
# Open native floors, lower shoulders and real directional rock faces are
# independently source-checked; historical Gen40 and the ordinary bank
# above remain frozen. Opaque kelp uses the complete source frame.
polish_bed=array('gAtlasBedWords46')
polish_pixels=struct.pack('<288I',*array('gAtlasBedTiles46'))
polish_manifest=manifest['underwater46']
assert polish_manifest['first_tile']==914 and polish_manifest['tiles']==36 and polish_manifest['minimum_generation']==46
assert polish_manifest['palette_banks']==list(range(6,12))
assert [w&1023 for w in polish_bed]==list(range(914,950))
assert [w>>12 for w in polish_bed]==[11]*4+[9]+[11]*15+[7]*4+[6]*4+[11]*8
assert len(polish_pixels)==len(modern_pixels)==36*32
assert polish_pixels!=modern_pixels

def polish_index(q,x,y):
    return (polish_pixels[q*32+y*4+x//2]>>(4*(x%2)))&15
polish_floor=((0x216,0),(0x216,1),(0x2a9,0),(0x2a9,1),(0x256,0),
              (0x279,0),(0x282,1),(0x278,0))
polish_walls=((0x220,0),(0x220,1),(0x21b,0),(0x21b,1),
              (0x210,1),(0x211,0),(0x210,3),(0x211,2),
              (0x208,1),(0x209,0),(0x218,0),(0x219,1))
for i,(role,q) in enumerate(polish_floor+polish_walls):
    for y in range(8):
        for x in range(8):
            expected=under_source_pixel(role,q,x,y)
            if i>=len(polish_floor):
                expected=under_source_pixel(role,q,x,y,1) or expected
            assert polish_index(i,x,y)==expected
for q in range(4):
    for y in range(8):
        for x in range(8):
            assert polish_index(24+q,x,y)==weed.getpixel((x+8*(q&1),y+8*(q>>1)))
for a,b in ((20,24),(28,36)):
    assert polish_pixels[32*a:32*b]==modern_pixels[32*a:32*b]
# All actual original underwater layouts corroborate the new low shelf and
# directional cliff selection, rather than merely checking visual similarity.
all_under_counts={}
for layout in under_layouts:
    if not layout['name'].startswith('Underwater_'):
        continue
    for entry, in struct.iter_unpack('<H',(R/layout['blockdata_filepath']).read_bytes()):
        counts=all_under_counts.setdefault(entry&1023,[0,0]);counts[bool(entry&0xc00)]+=1
for role,_ in polish_floor:
    count=all_under_counts[role]
    assert count[0]>0 and count[1]==0
for role,_ in polish_walls:
    count=all_under_counts[role]
    assert count[0]==0 and count[1]>0
# The dedicated strip is not referenced by any static metatile or other
# overlay family; ordinary surface/cave rendering cannot see the swap.
bed_ids=set(range(914,950))
other_words=primary+metatiles
for name in ('gAtlasPineWords','gAtlasFordWords','gAtlasLilyWords','gAtlasRegionalWords',
             'gAtlasGroveWords','gAtlasBiomeWords','gAtlasMarshWords','gAtlasReefWords',
             'gAtlasSlopeWords','gAtlasHighlandSlopeWords','gAtlasCaveMouthWords',
             'gAtlasCaveFrameWords','gAtlasCaveCapWords','gAtlasCaveWallRimWords'):
    other_words+=array(name)
assert not bed_ids & {w&1023 for w in other_words}
assert not bed_ids & set(range(flow,flow+16))
assert not bed_ids & set(range(depth_first,depth_first+8))

assert [w>>12 for w in marsh+reef]==[2]*4+[10]*4+[1]*4+[10]*4
assert len({w&1023 for w in marsh+reef})==16
claimed.update(w&1023 for w in regional+grove+biome)
assert all(512<(w&1023)<512+manifest['raw_tiles'] and (w&1023) not in claimed for w in marsh+reef)
assert attrs[234]==0x1015 and metatiles[234*8+4:235*8]==[0]*4
footprints=[]
for first in (0,4):
    stone={}
    for y in range(16):
        for x in range(16):
            color=index_at(ford[first+x//8+2*(y//8)],x%8,y%8)
            if color:
                assert 1<=x<=14 and 4<=y<=13
                stone[x,y]=color
    assert {1,2,3,7,9,11,12,13,14}==set(stone.values())
    assert all(stone[x,y]>=7 for y in range(7,10) for x in range(5,11))
    footprints.append(stone)
assert footprints[0]!=footprints[1]
for material,bank in enumerate([2,7,8,9]):
    edges={}
    for mask in range(16):
        first=material*64+mask*4
        words=slope_words[first:first+4]
        assert all(not w or (w>>12==bank and 512<=(w&1023)<512+manifest['raw_tiles']
                             and w&1023 not in used_graphics) for w in words)
        def at(x,y):
            w=words[x//8+2*(y//8)]
            return index_at(w,x%8,y%8) if w else 0
        for a,b,axis,line in [(0,1,0,[at(i,0) for i in range(16)]),
                              (2,3,0,[at(i,15) for i in range(16)]),
                              (0,2,1,[at(0,i) for i in range(16)]),
                              (1,3,1,[at(15,i) for i in range(16)])]:
            key=(axis,(mask>>a)&1,(mask>>b)&1)
            assert edges.setdefault(key,line)==line
            assert any(line)==(key[1]!=key[2])

# Highland relief retains the same four-center stencil. Its two new
# material strips must contain only native muted shades, share reflected
# glyphs, preserve completely flat patches, and connect at common edges.
highland=array('gAtlasHighlandSlopeWords')
highland_manifest=next(f for f in manifest['families'] if f['role']=='highland_slope_graphics')
assert len(highland)==128 and 0<highland_manifest['count']<=28
highland_ids=set(range(highland_manifest['first'],highland_manifest['first']+highland_manifest['count']))
assert {w&1023 for w in highland if w}==highland_ids
old_graphics=used_graphics|{w&1023 for w in slope_words+pine+ford+lily+regional+grove+biome+marsh+reef+bed}
assert not highland_ids & (old_graphics|set(range(depth_first,depth_first+8)))
for material,bank in enumerate((2,8)):
    edges={}
    for mask in range(16):
        words=highland[material*64+mask*4:material*64+mask*4+4]
        if mask in (0,15):assert words==[0]*4
        else:assert any(words)
        for q,w in enumerate(words):
            reflected=sum(((mask>>(i^q))&1)<<i for i in range(4))
            nw=highland[material*64+reflected*4]
            assert w==(nw|(q<<10) if nw else 0)
            if not w:continue
            assert w>>12==bank
            painted={index_at(w,x,y) for x in range(8) for y in range(8)}-{0}
            assert painted and painted.issubset({14} if material==0 else {12,13})
        def at(x,y):
            w=words[x//8+2*(y//8)]
            return index_at(w,x%8,y%8) if w else 0
        for a,b,axis,line in [(0,1,0,[at(i,0) for i in range(16)]),
                              (2,3,0,[at(i,15) for i in range(16)]),
                              (0,2,1,[at(0,i) for i in range(16)]),
                              (1,3,1,[at(15,i) for i in range(16)])]:
            key=(axis,(mask>>a)&1,(mask>>b)&1)
            assert edges.setdefault(key,line)==line,('highland seam',material,mask,key)
            assert any(line)==(key[1]!=key[2])
# Portal art is four transparent appended glyphs, not a metatile change.
assert hashlib.sha256(raw[:501*32]).hexdigest()=='9716b83895797ab3fc05c374fb4481fa098e970a6b2b594ecbbfcac16a103fc9'
# Frozen primary words above independently preserve default mouth ID/flags.
cave_shadow=array('gAtlasCaveMouthWords')
cave_manifest=next(f for f in manifest['families'] if f['role']=='cave_mouth_shadow_graphics')
cave_ids={w&1023 for w in cave_shadow}
assert len(cave_shadow)==4 and cave_manifest['count']==4
assert cave_ids==set(range(cave_manifest['first'],cave_manifest['first']+4))
assert cave_manifest['first']+4==512+505
assert not cave_ids & (highland_ids|old_graphics|set(range(depth_first,depth_first+8)))
assert all(w>>12==8 and not w&0xC00 for w in cave_shadow)
for y in range(16):
    original_y=min(8,y-2)
    for x in range(16):
        expected=y>=5 and index_at(native[0x1B1*8+original_y//8*2+x//8],x%8,original_y%8)==8
        assert index_at(cave_shadow[y//8*2+x//8],x%8,y%8)==(8 if expected else 0)
# The original arch opens downward, with cap, two jambs and a threshold.
assert all(not index_at(cave_shadow[q],0 if q%2==0 else 7,y) for q in range(4) for y in range(8))
assert any(index_at(cave_shadow[2],x,7) for x in range(8)) and any(index_at(cave_shadow[3],x,7) for x in range(8))
aperture={(x,y) for x in range(16) for y in range(16)
          if index_at(cave_shadow[y//8*2+x//8],x%8,y%8)}
assert aperture and max(y for x,y in aperture)==15
flood=[aperture.pop()]
while flood:
    x,y=flood.pop()
    for point in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
        if point in aperture:
            aperture.remove(point)
            flood.append(point)
assert not aperture, 'disconnected cave aperture'

# Exclusive gen38 art appends four glyphs after all historical graphics;
# neither historical aperture nor any other secondary pixels have changed.
assert hashlib.sha256(raw[:505*32]).hexdigest()=='f13e534913052233906c1c378363090b4b723bb8ebcf74b041c831ce637e84c6'
frame=array('gAtlasCaveFrameWords')
frame_role=next(f for f in manifest['families'] if f['role']=='cave_mouth_stone_frame_graphics')
assert frame_role['minimum_generation']==38 and frame_role['count']==4
assert len(frame)==4 and all(w>>12==8 and not w&0xC00 for w in frame)
frame_ids={w&1023 for w in frame}
assert frame_ids==set(range(1017,1021)) and frame_role['first']==1017
assert frame_role['first']+4==512+509
assert not frame_ids & cave_ids
def frame_pixel(x,y):
    return index_at(frame[y//8*2+x//8],x%8,y%8)
dark={(x,y) for y in range(16) for x in range(16) if frame_pixel(x,y)==8}
expected={(x,y) for y in range(6,16) for x in range(3,13)
          if index_at(cave_shadow[(y-1)//8*2+((x-3)*16//10)//8],((x-3)*16//10)%8,(y-1)%8)==8}
assert dark==expected
# Solid multi-tone cap with a connected aperture and robust shaded jambs.
assert len({frame_pixel(x,y) for y in range(16) for x in range(16)})>=6
assert all(frame_pixel(x,0)==0 for x in (0,1,14,15))
assert all(frame_pixel(x,y) in (13,14) for y in range(3) for x in range(4,12))
for y in range(6,16):
    interior=sorted(x for x,yy in dark if yy==y)
    assert interior==list(range(interior[0],interior[-1]+1))
    assert all(frame_pixel(x,y) not in (0,8) for x in (interior[0]-2,interior[0]-1,interior[-1]+1,interior[-1]+2))
assert all(frame_pixel(7,y) not in (0,8) for y in (2,3,4,5))
assert any((x,15) in dark for x in range(16))
# Optional cap uses two new native-derived mirrored half-glyphs. Freeze
# the entire previous 509 glyphs, including the established framed arch.
assert hashlib.sha256(raw[:509*32]).hexdigest()=='c421c134a1ebc316daada493d5ea0fbeb656cb7648b19ed238429e40121e6b82'
cap=array('gAtlasCaveCapWords')
cap_role=next(f for f in manifest['families'] if f['role']=='cave_mouth_stone_cap_graphics')
assert cap_role['minimum_generation']==38 and cap_role['count']==2
assert cap_role['first']==1021 and cap_role['first']+2==512+511
assert cap==[0x83FD,0x87FD,0x83FE,0x87FE]
def cap_at(x,y):
    return index_at(cap[y//8*2+x//8],x%8,y%8)
assert all(cap_at(x,y)==cap_at(15-x,y) for y in range(16) for x in range(16))
assert all(cap_at(x,15)!=0 for x in range(16))
assert all(cap_at(x,y)!=0 for y in range(8,16) for x in range(16))
assert any(cap_at(x,0)==0 for x in range(16)) and any(cap_at(x,0)!=0 for x in range(16))
assert len({cap_at(x,y) for y in range(16) for x in range(16)})>=5
# Gen39 uses the final previously unused glyph. Freeze all 511 previous
# secondary glyphs; earlier terrain and cave animation bytes remain exact.
assert hashlib.sha256(raw[:511*32]).hexdigest()=='ef0a20cdeb5832e2f085331c4750a47eba8c34f22c464bc51fab88d378218e2b'
rim=array('gAtlasCaveWallRimWords')
rim_role=next(f for f in manifest['families'] if f['role']=='cave_wall_rim_graphics')
assert rim_role['minimum_generation']==39 and rim_role['count']==1 and rim_role['first']==1023
assert rim==[0x83FF,0x87FF,*frame[2:]]
assert rim_role['first']+1==512+manifest['raw_tiles']
rim_rows=('00000000','00000DCC','0000DCBB','000DCBC5','00DCCBEE','0DCCBEE8','0DCCEE88','0CCCE888')
for y,line in enumerate(rim_rows):
    for x,c in enumerate(line):
        assert index_at(rim[0],x,y)==index_at(rim[1],7-x,y)==int(c,16)
# Native outdoor cave examples establish the authored tile family and
# surrounding blocked rock; do not infer a portal from isolated floor art.
for tileset,role,bank in [('fallarbor',0x261,11),('lavaridge',0x25E,10)]:
    words=struct.unpack_from('<8H',(R/f'data/tilesets/secondary/{tileset}/metatiles.bin').read_bytes(),(role-512)*16)
    assert words[:4]==tuple((bank<<12)|glyph for glyph in (0xB0,0xB1,0xC0,0xC1))

# Gen45's ordinary cave aperture can reuse General's original full-height
# two-metatile motif without a new secondary graphic. Prove both the real
# authored rock/walkable-floor neighbors and the resident native glyphs;
# the Atlas map retains its own collision, elevation and portal identity.
cave_layouts={l['name']:l for l in json.loads((R/'data/layouts/layouts.json').read_text())['layouts']}
for name,x,y,top in [('Route116',47,8,0x09F),('Route116',65,10,0x09F),
                      ('Route106',48,16,0x064),('EverGrandeCity',18,41,0x09F),
                      ('EverGrandeCity',18,27,0x09F)]:
    layout=cave_layouts[name+'_Layout']
    w,h=layout['width'],layout['height']
    entries=struct.unpack_from(f'<{w*h}H',(R/layout['blockdata_filepath']).read_bytes())
    at=lambda dx,dy:entries[(y+dy)*w+x+dx]
    assert at(0,0)&1023==0x0A7 and at(0,-1)&1023==top
    assert at(0,-1)&0xC00 and at(-1,0)&0xC00 and at(1,0)&0xC00
    assert not at(0,1)&0xC00 and not at(0,0)&0xC00
    assert any(ev['x']==x and ev['y']==y for ev in json.loads((R/f'data/maps/{name}/map.json').read_text())['warp_events'])
for role,words in [(0x09F,[0x3097,0x3098,0x30A0,0x30A1]),
                   (0x064,[0x3082,0x3083,0x30A0,0x30A1]),
                   (0x0A7,[0x30B0,0x30B1,0x30C0,0x30C1])]:
    assert native[role*8:role*8+8]==tuple(words+[0]*4)
    assert all((word&1023)<432 and word>>12==3 for word in words)
    # All aperture pixels are opaque, resident, nonanimated primary glyphs.
    for word in words:
        assert all(index_at(word,x,y)>0 for x in range(8) for y in range(8))
for crown in (0x09F,0x064):
    # The connected dark opening crosses the exact metatile border. A
    # padded base takes the opening to the ordinary ground threshold.
    rows=[{x for x in range(16)
           if index_at(native[role*8+((y//8)*2+x//8)],x%8,y%8)==8}
          for role in (crown,0x0A7) for y in range(16)]
    assert all(not row for row in rows[:11])
    assert rows[11]==set(range(4,12))
    assert rows[15]==rows[16]==set(range(1,15))
    assert all(row for row in rows[11:30]) and not rows[31]
    assert all(a&b for a,b in zip(rows[11:29],rows[12:30]))
atlas_primary_header=re.search(r'gTileset_AtlasPrimary\s*=\s*\{(.*?)\};',headers,re.S)[1]
assert '.tiles = gTilesetTiles_General' in atlas_primary_header
assert '.palettes = gAtlasNaturePalettes' in atlas_primary_header
# Native palette 3 provides the original exterior rock color and dark
# door contour. Atlas preserves that exact 5-bit bank; no replacement
# palette or visual asset RAM needs to be allocated.
palette3=[tuple(int(v)//8 for v in line.split()) for line in
          (R/'data/tilesets/primary/general/palettes/03.pal').read_text().splitlines()[3:19]]
assert array('gAtlasNaturePalettes')[48:64]==[r|(g<<5)|(b<<10) for r,g,b in palette3]

# Reconstruct each foreground from its compiled words, including hardware
# flips. A complete plant has grass around its perimeter, a tapered crown,
# a dark trunk at its foot and one continuous silhouette.
for start,side in [(915,48),(369,48),(367,16),(368,16)]:
    table=metatiles if start>=512 else primary
    shape=set()
    trunk=set()
    for y in range(side):
        for x in range(side):
            role=start%512+y//16*(side//16)+x//16
            q=(y%16//8)*2+x%16//8
            w=table[role*8+4+q]
            assert w>>12==2
            color=index_at(w,x%8,y%8)
            if color:
                assert color in (1,2,3,4,6,8)
                assert 0<x<side-1 and 0<y<side-1
                shape.add((x,y))
                if color in (6,8):trunk.add((x,y))
    assert 0<sum(y==1 for x,y in shape)<side//2
    assert any(y>=side*4//5 for x,y in trunk)
    todo=[shape.pop()]
    while todo:
        x,y=todo.pop()
        for point in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
            if point in shape:
                shape.remove(point)
                todo.append(point)
    assert not shape, (start,shape)

# Verify the complete root against the actual secondary tile indices,
# including the primary palette and layer. No Fortree slot is live in Atlas.
fortree=R/'data/tilesets/secondary/fortree'
root=struct.unpack_from('<8H',(fortree/'metatiles.bin').read_bytes(),8*16)
source_tiles=Image.open(fortree/'tiles.png')
assert not any(primary[223*8+4:224*8])
for q,w in enumerate(root[:4]):
    actual=primary[223*8+q]
    assert actual>>12==w>>12==2
    n=(w&1023)-512
    for y in range(8):
        for x in range(8):
            assert index_at(actual,x,y)==source_tiles.getpixel((8*(n%16)+x,8*(n//16)+y))

# All shore families keep the live bottom and share one contour per
# orientation and topology. A fully open quadrant has no bank pixels.
for material,bank in enumerate((7,7,8,9)):
    quarters=[{} for _ in range(4)]
    for mask,index in enumerate(indices):
        for sea,base in enumerate((0xA1,0x170)):
            role=(sea*4+material)*47+index
            if role==375:continue
            words=metatiles[role*8:role*8+8]
            assert words[:4]==list(native[base*8:base*8+4])
            assert attrs[role]==(0x1015 if sea else 0x1010)
            for q,(a,b,d) in enumerate([(0,3,7),(0,1,4),(2,3,6),(2,1,5)]):
                sides=(bool(mask&(1<<a)),bool(mask&(1<<b)))
                key=sides+(all(sides) and bool(mask&(1<<d)),)
                w=words[4+q]
                assert quarters[q].setdefault(key,w)==w
                if all(key):assert w==0
                else:assert w>>12==bank and flow+16<=w%1024<flow+80
    for quarter in quarters:
        assert len(set(quarter.values()))==5
        for w in set(quarter.values())-{0}:
            colors={index_at(w,x,y) for y in range(8) for x in range(8)}
            assert 0 in colors and 1 in colors and max(colors)>3

for role in [111,112,113,114,115,116,185]:
    for y in range(16):
        for x in range(16):
            q=y//8*2+x//8
            color=index_at(primary[role*8+q],x%8,y%8)
            if role in [111,112,113,185]:assert color in (11,12,13)
            elif min(x,y,15-x,15-y)<2:
                assert color==index_at(primary[177*8+q],x%8,y%8)
for role in range(512):
    if 378<=role<382:continue
    for w in primary[role*8:(role+1)*8]:
        if w>>12 in [10,11]:assert all(index_at(w,x,y)==0 or index_at(w,x,y)>=11 for y in range(8) for x in range(8))
for role in [382,383]:
    words=primary[role*8+4:(role+1)*8]
    colors=[index_at(w,x,y) for w in words for y in range(8) for x in range(8)]
    assert 50<=sum(bool(i) for i in colors)<=100 # solid fragments, not a hollow outline
    assert len(set(colors)-{0})>=2

def visible_color(words,x,y):
    q=(y//8)*2+x//8;color=0
    for w in [words[q],words[q+4]]:
        i=index_at(w,x%8,y%8)
        if i:color=pals[(w>>12)*16+i]
    return color
for w in metatiles:
    if w>>12 in [10,11]:assert all(index_at(w,x,y)==0 or index_at(w,x,y)>=11 for y in range(8) for x in range(8))
for role in range(378,382):
    center,petal=((27,20,31),(21,8,25)) if role<380 else ((31,29,14),(27,19,3))
    center=center[0]|center[1]<<5|center[2]<<10;petal=petal[0]|petal[1]<<5|petal[2]<<10
    for y in range(16):
        for x in range(16):
            old=visible_color(native[4*8:5*8],15-x if role&1 else x,y)
            expected=center if old==pals[2*16+9] else petal if old==pals[2*16+11] else old
            assert visible_color(primary[role*8:(role+1)*8],x,y)==expected

# Every corner role must be reachable and change only its intended quadrant.
notch_lookup=array('gAtlasGroundNotchIndex')
assert len(notch_lookup)==256 and set(notch_lookup)==set(range(31))|{255}
for mask,index in enumerate(notch_lookup):
    missing=[bool(mask&(1<<q) and mask&(1<<((q+1)%4)) and not mask&(1<<(q+4))) for q in range(4)]
    assert (index!=255)==any(missing)
    if index==255:continue
    words=primary[(256+index)*8:(257+index)*8];cardinal=mask&15
    oldrole=892 if cardinal==15 else 887 if cardinal==14 else 901+cardinal
    oldwords=metatiles[(oldrole-512)*8:(oldrole-511)*8]
    # Runtime bit order NE,SE,SW,NW differs from image NW,NE,SW,SE.
    for q,diagonal in enumerate([3,0,2,1]):
        if not missing[diagonal]:
            assert [words[q],words[q+4]]==[oldwords[q],oldwords[q+4]]
            continue
        inner=native[(0xC0 if q%2==0 else 0xC2)*8+4+q%2]^(2048 if q>=2 else 0)
        for y in range(8):
            for x in range(8):
                xx=(q%2)*8+x;yy=(q//2)*8+y
                expected=pals[5*16+15] if index_at(inner,x,y) else visible_color(native[0x124*8:0x125*8],xx,yy)
                assert visible_color(words,xx,yy)==expected

# Rock/snow retain exact native interior pixels; only the grass mask overlays.
for first,edge,floorrole in [(192,482,431),(224,497,896)]:
    for mask,index in enumerate(notch_lookup):
        if index==255:continue
        cardinal=mask&15;oldrole=floorrole if cardinal==15 else edge+cardinal
        oldwords=metatiles[(oldrole-512)*8:(oldrole-511)*8] if oldrole>=512 else primary[oldrole*8:(oldrole+1)*8];words=primary[(first+index)*8:(first+index+1)*8]
        assert words[:4]==oldwords[:4]
        for q,(a,b,diagonal) in enumerate([(0,3,3),(0,1,0),(2,3,2),(2,1,1)]):
            missing=mask&(1<<a) and mask&(1<<b) and not mask&(1<<(diagonal+4))
            if not missing:assert words[q+4]==oldwords[q+4]
            inner=native[(0xC0 if q%2==0 else 0xC2)*8+4+q%2]^(2048 if q>=2 else 0)
            for y in range(8):
                for x in range(8):
                    xx=(q%2)*8+x;yy=(q//2)*8+y
                    expected=pals[5*16+15] if missing and index_at(inner,x,y) else visible_color(oldwords,xx,yy)
                    assert visible_color(words,xx,yy)==expected

# Each dry pair changes just the requested diagonal quadrants. When
# three or four are missing, the two retained insets must be opposite.
for pair,(base,edge,bank) in enumerate([(431,352,5),(431,337,6),(896,322,5)]):
    for mask,index in enumerate(notch_lookup):
        if index==255:continue
        role=pair_roles[pair*31+index]
        words=primary[role*8:role*8+8]
        old=base if mask&15==15 else edge+(mask&15)
        start=(old%512)*8
        before=(metatiles if old>=512 else primary)[start:start+8]
        assert before[:4]==words[:4]
        cuts=set()
        changed=set()
        for q,(a,b,d) in enumerate([(0,3,7),(0,1,4),(2,3,6),(2,1,5)]):
            if mask&(1<<a) and mask&(1<<b) and not mask&(1<<d):cuts.add(q)
            if before[q+4]==words[q+4]:continue
            changed.add(q)
            assert words[q+4]>>12==bank
            for y in range(8):
                for x in range(8):
                    distance=(7-x if q&1 else x)+(7-y if q&2 else y)
                    assert (distance<2)==bool(index_at(words[q+4],x,y)), (pair,role,q,x,y,distance)
        assert changed<=cuts and len(changed)==min(2,len(cuts))
        if len(cuts)>2:assert changed in ({0,3},{1,2})

assert pals[12*16+1:12*16+5]==pals[6*16+12:6*16+16]
assert pals[12*16+5:12*16+9]==pals[5*16+11:5*16+15]
assert pals[12*16+15]==pals[5*16+12] # dominant native sand floor outside
assert pals[12*16+11:12*16+15]==pals[10*16+11:10*16+15] # rock inside
for mask in range(15):
    assert any(w>>12==12 for w in primary[(352+mask)*8:(353+mask)*8])
assert all(primary_attrs[i]==0x1000 for i in range(384,435))
assert all(primary_attrs[i]==0x1021 for i in range(435,482))
assert all(primary_attrs[i]==0x1000 for i in range(482,512))
assert (R/'data/layouts/layouts.json').read_text().count('gTileset_AtlasPrimary')==1
for role,original in [(888,1),(892,0x124),(558,0xA1),(746,0x170),(1022,4),(900,0x15)]:
    assert metatiles[(role-512)*8:(role-511)*8]==list(native[original*8:(original+1)*8])
assert attrs[900-512]==0xF0 and attrs[900-512]>>12==native_attrs[0x15]>>12
for role in [887,*range(901,915)]:
    assert attrs[role-512]==attrs[892-512]==0x1021
assert any((w&1023)!=0 for w in metatiles[(887-512)*8:(888-512)*8])
assert (R/'data/layouts/layouts.json').read_text().count('gTileset_AtlasNative')==1
assert 'gTileset_AtlasNature' not in (R/'src/data/tilesets/headers.h').read_text()
# Exercise the real normal and heap-assisted map load functions in a
# source-extraction harness. Verify copy ordering, path coverage, exact
# size/address, and both historical and non-Atlas tileset exclusion.
fieldmap_source=(R/'src/fieldmap.c').read_text()
def load_function(name):
    match=re.search(r'^(?:static )?void '+name+r'\([^\n]*\)\n\{',fieldmap_source,re.M)
    assert match,name
    p=match.end();depth=1
    while depth:
        if fieldmap_source[p]=='{':depth+=1
        elif fieldmap_source[p]=='}':depth-=1
        p+=1
    return fieldmap_source[match.start():p]
load_harness=r'''
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
typedef uint16_t u16; typedef uint32_t u32;
#include "atlas_bed_art.h"
extern const u16 gAtlasFlowFirst;
extern const u32 gAtlasFlowFrames50[512];
#define TILE_SIZE_4BPP 32
struct Tileset {bool isCompressed; const void *tiles;};
struct MapLayout {const struct Tileset *primaryTileset,*secondaryTileset;};
static const u32 primaryTiles[4096]={0}, oldTiles[4096]={0}, otherTiles[4096]={0};
static const struct Tileset primary={false,primaryTiles},regular={false,otherTiles};
const struct Tileset gTileset_AtlasNative={false,oldTiles};
static unsigned generation,count,submerged; typedef uint8_t bool8;
static u16 gPlttBufferUnfaded[512],gPlttBufferFaded[512];
static bool8 AtlasSwim_Submerged(void){return submerged;}
static unsigned GetNumPalsInPrimary(const struct MapLayout* map){(void)map;return 6;}
#define NUM_PALS_TOTAL 13
#define PLTT_SIZE_4BPP 32
static void CpuCopy16(const void *src,void *dest,unsigned size){__builtin_memcpy(dest,src,size);}
static void LoadPalette(const void *src,unsigned offset,unsigned size){
 CpuCopy16(src,&gPlttBufferUnfaded[offset],size);
 CpuCopy16(src,&gPlttBufferFaded[offset],size);
}
static void LoadTilesetPalette(const struct Tileset* tileset,unsigned offset,unsigned size,bool8 skipFaded,unsigned numPalsInPrimary){
 (void)tileset; (void)numPalsInPrimary;
 for(unsigned i=offset;i<offset+size/2;i++){
  gPlttBufferUnfaded[i]=0x1234;
  if(!skipFaded)gPlttBufferFaded[i]=0x1234;
 }
}
static struct Request {const void *src; unsigned size,dest;} requests[8];
u16 AtlasWorld_Generation(void){return generation;}
static unsigned GetNumTilesInPrimary(const struct MapLayout* map){(void)map;return 512;}
#define NUM_TILES_TOTAL 1024
static u16 LoadBgTiles(u32 bg,const void* src,u16 size,u16 dest)
{assert(bg==2 && count<8);requests[count++]=(struct Request){src,size,dest};return count-1;}
static void DecompressAndCopyTileDataToVram(unsigned bg,const void* src,unsigned size,unsigned dest,unsigned mode)
{(void)bg;(void)src;(void)size;(void)dest;(void)mode;assert(false);}
static void DecompressAndLoadBgGfxUsingHeap(unsigned bg,const void* src,unsigned size,unsigned dest,unsigned mode)
{(void)bg;(void)src;(void)size;(void)dest;(void)mode;assert(false);}
'''
load_harness+='\n'.join(load_function(name) for name in ('LoadAtlasBed40','CopyTilesetToVram','CopyTilesetToVramUsingHeap',
                     'CopySecondaryTilesetToVram','CopySecondaryTilesetToVramUsingHeap','CopyMapTilesetsToVram','LoadSecondaryTilesetPalette'))
load_harness+=r'''
int main(void)
{
 const struct MapLayout atlas={&primary,&gTileset_AtlasNative}, ordinary={&primary,&regular};
 for(generation=39;generation<=50;generation++)for(unsigned target=0;target<2;target++)
 for(unsigned path=0;path<3;path++)
 {
  const struct MapLayout *layout=target?&atlas:&ordinary;count=0;
  if(path==0)CopySecondaryTilesetToVram(layout);
  else if(path==1)CopySecondaryTilesetToVramUsingHeap(layout);
  else CopyMapTilesetsToVram(layout);
  unsigned secondary=(path==2), patch=(target && generation>=40);
  unsigned rapid=target && generation>=50;
  assert(count==secondary+1+patch+rapid);
  if(secondary)assert(requests[0].src==primaryTiles && requests[0].size==16384 && requests[0].dest==0);
  assert(requests[secondary].src==(target?oldTiles:otherTiles) && requests[secondary].size==16384 && requests[secondary].dest==512);
  if(patch)assert(requests[secondary+1].src==(generation>=46?gAtlasBedTiles46:gAtlasBedTiles40)
                  && requests[secondary+1].size==1152 && requests[secondary+1].dest==914);
  if(rapid)assert(requests[secondary+1+patch].src==gAtlasFlowFrames50+96
                  && requests[secondary+1+patch].size==128
                  && requests[secondary+1+patch].dest==(unsigned)gAtlasFlowFirst+12);
 }
 for(generation=39;generation<=50;generation++)for(unsigned target=0;target<2;target++)
 for(submerged=0;submerged<2;submerged++)for(unsigned skip=0;skip<2;skip++)
 {
  for(unsigned i=0;i<512;i++)gPlttBufferUnfaded[i]=gPlttBufferFaded[i]=0x7777;
  LoadSecondaryTilesetPalette(target?&atlas:&ordinary,skip);
  unsigned swap=target && generation>=40 && submerged;
  for(unsigned i=0;i<512;i++)
  {
   unsigned secondary=i>=96 && i<208,bed=i>=96 && i<192;
   unsigned want=bed && swap?gAtlasUnderwaterPalettes40[i-96]:secondary?0x1234:0x7777;
   assert(gPlttBufferUnfaded[i]==want);
   assert(gPlttBufferFaded[i]==(skip?0x7777:want));
  }
 }
}
'''
with tempfile.TemporaryDirectory(prefix='atlas-native-bed-load-') as directory:
    test=Path(directory)/'test.c';exe=Path(directory)/'test'
    test.write_text(load_harness)
    subprocess.run(['cc','-std=c99','-Wall','-Wextra','-Werror','-I'+str(R/'tests/atlas/mocks'),
                    '-I'+str(R/'include'),str(test),str(R/'src/atlas_tiles_data.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)

# Run the compiler in an isolated source fixture, never rewriting a live build.
with tempfile.TemporaryDirectory(prefix='atlas-native-art-') as directory:
    stage=Path(directory)
    for d in ['dev_scripts','src','assets','build']:(stage/d).mkdir()
    for path in manifest['inputs']:
        dest=stage/path;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(R/path,dest)
    for helper in ('compile_atlas_native.py','atlas_water_art.py'):
        shutil.copy2(R/'dev_scripts'/helper,stage/'dev_scripts'/helper)
    subprocess.run([sys.executable,str(stage/'dev_scripts/compile_atlas_native.py')],check=True,stdout=subprocess.PIPE)
    for path in ['src/atlas_tiles_data.c','assets/atlas-native/manifest.json']:
        assert (stage/path).read_bytes()==(R/path).read_bytes(),path
print('PASS native asset provenance, primary references, animated water/flowers, 4bpp bounds and byte-exact isolated regeneration')
