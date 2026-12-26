#!/usr/bin/env python3
"""Build/run the mGBA key-driven Atlas smoke test against the current ELF/ROM.
Requires libmgba-dev and arm-none-eabi-nm. Output and test save stay in build/.
"""
from pathlib import Path
import argparse
import csv
import re
import struct
import fcntl
import os
import shutil
import subprocess
R=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--rom',type=Path,default=R/'pokeemerald.gba')
parser.add_argument('--elf',type=Path,default=R/'pokeemerald.elf')
parser.add_argument('--save',type=Path,help='Copy a test save; never alter the supplied file')
parser.add_argument('--tour',choices=['group','cooperation','cooperation-water-fixture','pride-guard','pride-guard-fixture','pride-controlled','duel-controlled','tactics-controlled','close-footwork-controlled','water-motion-controlled','thunder-shock-controlled','ember-controlled','razor-leaf-controlled','rival-warning','rival-warning-fixture','rival-warning-response','rally','rally-fixture','rivalry','rivalry-escape','rivalry-coast','predation','predation-escape','land-food','berry-food','water-food','underwater','dive','aquatic','large-duel','large-forage','large','duel','social','forage','wildlife','perception','territory-survey','territory-fixture','population','planet','ford','crossing','crossing-ns','swim','opening','materials','caves','passes','cascades','floodplains','mesa','headwaters','coasts','rock-sand','karst','snowline','landmarks','canyons','wetlands','lakes','distributaries','rivers','forests','blooms','ice','corners','material-corners','hills','climb','taiga','map-revamp','map-v2-continue-fixture','habitat-sand','habitat-penguin','habitat-woodland','river-marill','roster500-water','habitat-volcano','transport-ground','transport-ramp','transport-water','transport-dive','transport-sky','transport-sky-water','transport-spatial','terrain-land-visual','terrain-water-visual','mountain-cave-visual','terrain-transitions','hydraulic-visual','rock-frames-visual','linked-terrain-visual','seabed-visual','waterfall-visual','gorge-visual','elevated-waterfall-visual','cave-landform-visual','underwater-polish-visual','deep-ocean-visual','deep-ocean-restore','mountain-landform-visual','mountain-landform-pair','mountain-biome-visual','water-polish-visual','coast-morphology-visual','beach-vegetation-visual','grove-visual','terrain54-visual'],help='Run a focused native field tour; explicit controlled modes prepare disposable test inputs')
parser.add_argument('--smoke-rtc',type=int,help='fixed RTC for reproducible full new-game smoke; no tour/save/snapshot')
parser.add_argument('--group-rtc',type=int,help='test-only fixed RTC for natural group route')
parser.add_argument('--predation-rtc',type=int,help='test-only fixed RTC override for rivalry route (legacy option name)')
parser.add_argument('--underwater-rtc',type=int,help='test-only fixed RTC override for underwater route')
parser.add_argument('--territory-site',type=int,choices=(17,36,37,38),help='Reach one real destination through the game menu before the natural territory survey')
parser.add_argument('--wildlife-rtc',type=int,help='test-only fixed RTC override for the wildlife route')
parser.add_argument('--land-food-rtc',type=int,help='test-only fixed RTC override for natural land food route')
parser.add_argument('--generation',type=int,choices=[34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53],help='Explicit historical New Game replay in a verified disposable ROM copy')
parser.add_argument('--legacy150',action='store_true',help='replay the prior 150-species roster in a disposable new-game ROM copy')
parser.add_argument('--snapshot',type=Path,help='Dump the live journal after world entry instead of the full smoke test')
parser.add_argument('--field-mirror',action='store_true',help='Use two genuine same-species native casters, instead of the ordinary Bidoof challenger, in a learned-move fixture')
args=parser.parse_args()
# All use the normal wildlife New Game/RTC pipeline. Perception and survey
# use controller input only; the separately named fixture arranges test inputs.
water_motion=args.tour=='water-motion-controlled'
close_footwork=args.tour=='close-footwork-controlled'
# (native species number, field move number); the fixture changes only births.
repertoire={'thunder-shock-controlled':(179,3),'ember-controlled':(324,4),
            'razor-leaf-controlled':(152,5)}.get(args.tour)
if args.field_mirror and not repertoire: parser.error('--field-mirror requires a learned-move controlled tour')
tactics_fixture=args.tour=='tactics-controlled' or water_motion or close_footwork or bool(repertoire)
if tactics_fixture: args.tour='duel-controlled'
perception=args.tour=='perception'
territory_survey=args.tour=='territory-survey'
territory_fixture=args.tour=='territory-fixture'
if args.territory_site and not territory_survey: parser.error('--territory-site requires --tour territory-survey')
if (territory_survey or territory_fixture) and (args.legacy150 or args.generation): parser.error('Territory observations require the production New Game policy')
if perception or territory_survey or territory_fixture: args.tour='wildlife'
if args.generation and args.save:parser.error('Historical replay is only for New Game')
if args.tour=='mountain-cave-visual' and args.generation!=35:parser.error('The generation-35 mountain visual witness requires --generation 35')
if args.tour=='terrain-transitions' and args.generation not in (35,36):parser.error('The ground-transition witness requires --generation 35 or 36')
if args.tour=='hydraulic-visual' and args.generation not in (36,37):parser.error('The hydraulic witness compares generations 36 and 37')
if args.tour=='rock-frames-visual' and args.generation not in (37,38):parser.error('The rocky frame witness compares generations 37 and 38')
if args.tour=='linked-terrain-visual' and args.generation not in (38,39):parser.error('The linked cliff witness compares generations 38 and 39')
if args.tour=='seabed-visual' and args.generation not in (39,40):parser.error('The seabed witness compares generations 39 and 40')
if args.tour=='waterfall-visual' and args.generation!=41:parser.error('The ordinary waterfall witness requires generation 41')
if args.tour=='gorge-visual' and args.generation!=42:parser.error('The gorge witness requires historical generation 42')
if args.tour=='underwater-polish-visual' and args.generation not in (45,46):parser.error('The underwater polish witness requires historical generation 45 or 46')
if args.tour=='deep-ocean-visual' and args.generation != 47:parser.error('The natural deep ocean witness requires historical generation 47')
if args.tour in ('mountain-landform-visual','mountain-landform-pair') and args.generation not in (47,48):parser.error('The mountain landform witness requires historical generation 47 or 48')
if args.tour=='mountain-biome-visual' and args.generation not in (48,49):parser.error('The mountain biome witness compares historical generations 48 and 49')
if args.tour=='water-polish-visual' and args.generation not in (49,50):parser.error('The water polish witness compares historical generations 49 and 50')
if args.tour=='coast-morphology-visual' and args.generation not in (50,51):parser.error('The coast morphology witness compares generations 50 and 51')
if args.tour=='beach-vegetation-visual' and args.generation not in (51,52):parser.error('The beach vegetation witness compares historical generations 51 and 52')
if args.tour=='grove-visual' and args.generation not in (52,53):parser.error('The grove witness compares historical generations 52 and 53')
if args.tour in ('transport-ramp','transport-water','transport-dive','transport-sky','transport-sky-water','transport-spatial') and args.generation is not None:parser.error('The native mounted transport witness requires current Generation 54')
if args.tour=='terrain54-visual' and (args.generation not in (None,53) or args.save or args.legacy150):parser.error('The final terrain witness compares current 54 and historical 53 new games')
if args.tour=='deep-ocean-restore' and (not args.save or args.generation is not None or args.legacy150):parser.error('The native deep restore witness requires a copied actual Gen47 save, not a patched new game')
if args.tour=='cave-landform-visual' and args.generation not in (None,44,45):parser.error('The cave landform witness requires current generation or historical generation 44/45')
if args.tour=='elevated-waterfall-visual' and args.generation not in (None,43,44):parser.error('The elevated waterfall witness requires current generation or historical generation 43/44')
# Historical CLI aliases remain supported.
if args.smoke_rtc is not None and (args.smoke_rtc<=0 or args.tour or args.save or args.snapshot or args.legacy150):parser.error('--smoke-rtc requires full new-game smoke and positive milliseconds')
if args.tour in ('rivalry','rivalry-escape'):args.tour=args.tour.replace('rivalry','predation')
if args.group_rtc is not None and (args.tour!='group' or args.group_rtc<=0):parser.error('--group-rtc requires group tour and positive milliseconds')
if args.predation_rtc is not None and (args.tour!='predation' or args.predation_rtc<=0):parser.error('--predation-rtc requires predation tour and positive milliseconds')
if args.underwater_rtc is not None and (args.tour!='underwater' or args.underwater_rtc<=0):parser.error('--underwater-rtc requires underwater tour and positive milliseconds')
if args.wildlife_rtc is not None and (args.tour!='wildlife' or args.wildlife_rtc<=0):parser.error('--wildlife-rtc requires the wildlife tour and positive milliseconds')
if args.land_food_rtc is not None and (args.tour!='land-food' or args.land_food_rtc<=0):parser.error('--land-food-rtc requires land-food tour and positive milliseconds')
if args.tour and args.snapshot:parser.error('--tour and --snapshot are mutually exclusive')
if args.legacy150 and (args.save or args.snapshot or not args.tour):parser.error('--legacy150 requires a new-game tour')
if args.legacy150 and args.tour in ('habitat-sand','habitat-penguin','habitat-woodland','river-marill','roster500-water','habitat-volcano','transport-ground','transport-ramp','transport-water','transport-dive','transport-sky','transport-sky-water','transport-spatial','terrain-land-visual','terrain-water-visual','mountain-cave-visual','terrain-transitions','hydraulic-visual','rock-frames-visual','linked-terrain-visual','seabed-visual','waterfall-visual','gorge-visual','elevated-waterfall-visual','cave-landform-visual','underwater-polish-visual','deep-ocean-visual','mountain-landform-visual','mountain-landform-pair','mountain-biome-visual','water-polish-visual','coast-morphology-visual','beach-vegetation-visual','grove-visual'):parser.error('Natural habitat tours require the unmodified production roster')
if args.tour in ('group','cooperation','cooperation-water-fixture','pride-guard','pride-guard-fixture','pride-controlled','duel-controlled','rival-warning','rival-warning-fixture','rival-warning-response','rally','rally-fixture','rivalry-coast','predation','predation-escape','land-food','berry-food','water-food','underwater','dive','aquatic','large-duel','large-forage','large','opening','swim','wildlife','population','forage','social','duel','map-revamp','map-v2-continue-fixture','habitat-sand','habitat-penguin','habitat-woodland','river-marill','roster500-water','habitat-volcano','transport-ground','transport-ramp','transport-water','transport-dive','transport-sky','transport-sky-water','transport-spatial','terrain-land-visual','terrain-water-visual','mountain-cave-visual','terrain-transitions','hydraulic-visual','rock-frames-visual','linked-terrain-visual','seabed-visual','waterfall-visual','gorge-visual','elevated-waterfall-visual','cave-landform-visual','underwater-polish-visual','deep-ocean-visual','mountain-landform-visual','mountain-landform-pair','mountain-biome-visual','water-polish-visual','coast-morphology-visual','beach-vegetation-visual','grove-visual') and args.save:parser.error('This tour requires a new game')
out=R/'build/atlas-emulator';out.mkdir(parents=True,exist_ok=True)
# The native core maps the test ROM/save. Never overwrite them while another
# check is still running, even if its controlling Python process exits first.
run_lock=(out/'.run.lock').open('a')
try:
    fcntl.flock(run_lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
except BlockingIOError:
    parser.exit(2,'Another Atlas emulator check is running; wait for it to finish.\n')
# The emulator reads the linked ARM layout, not host structure alignment.
# Run the compile-only contract if the ARM compiler is installed. Prebuilt
# ROM/ELF users may still run the harness with only binutils and libmGBA.
if shutil.which('arm-none-eabi-gcc'):
    subprocess.run(['arm-none-eabi-gcc','-mthumb','-mthumb-interwork','-mabi=apcs-gnu',
                    '-mtune=arm7tdmi','-march=armv4t','-DMODERN=1','-DTESTING=0',
                    '-DEMERALD','-std=gnu17','-iquote','include','-fsyntax-only',
                    'tests/atlas/emulator_abi.c'],cwd=R,check=True)
    print('PASS ARM emulator observer ABI contract',flush=True)
else:
    print('ARM compiler unavailable; compile-only observer ABI check skipped',flush=True)
rom=out/'atlas.gba'
shutil.copyfile(args.rom,rom)
save_data=args.save.read_bytes() if args.save else None
# Remove only this harness's previous save, not a developer/player save.
(out/'atlas.sav').unlink(missing_ok=True)
if save_data is not None:(out/'atlas.sav').write_bytes(save_data)
symbols=out/'symbols.txt'
symbols.write_bytes(subprocess.check_output(['arm-none-eabi-nm',str(args.elf)]))
pair_verified=False
if args.generation is not None:
    from atlas_fixture_policy import verify_pair
    try:
        verify_pair(R, rom, args.elf)
        pair_verified=True
        sized = subprocess.check_output(['arm-none-eabi-nm','-S',str(args.elf)],text=True)
        rows=[l.split() for l in sized.splitlines() if l.endswith(' sAtlasNewGameGeneration')]
        if len(rows)!=1 or len(rows[0])!=4:raise ValueError('Missing verified New Game generation marker')
        addr,size,kind,_=rows[0]; offset=int(addr,16)-0x08000000
        if int(size,16)!=1 or kind.lower()!='r' or not 0<=offset<rom.stat().st_size:raise ValueError('Invalid read-only New Game generation marker')
        with rom.open('r+b') as stream:
            stream.seek(offset)
            if stream.read(1)!=bytes([54]):raise ValueError('Expected production generation 54 marker')
            stream.seek(offset);stream.write(bytes([args.generation]))
        print(f'HISTORICAL GENERATION {args.generation} NEW GAME ONLY: verified disposable ROM, unchanged production terrain generation 54',flush=True)
    except (ValueError,OSError,subprocess.CalledProcessError) as error:
        parser.error(str(error))
fixed_habitat_tours=('pride-guard-fixture','rival-warning-fixture','pride-controlled','rally-fixture')
land_water_patch_tours=('social','large','large-duel','large-forage','cooperation-water-fixture','duel-controlled')+fixed_habitat_tours
if args.legacy150 or args.tour in land_water_patch_tours:
    from atlas_fixture_policy import activate_fixture, fixture_offset, historical_water_members, verify_pair
    nm = subprocess.check_output(['arm-none-eabi-nm', '-S', str(args.elf)], text=True)
    try:
        habitat_fixture_offset = fixture_offset(rom, nm)
        if habitat_fixture_offset is not None and not pair_verified:
            verify_pair(R, rom, args.elf)
        activate_fixture(rom, habitat_fixture_offset)
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        parser.error(str(error))
    if habitat_fixture_offset is not None:
        print("CONTROLLED HABITAT POLICY: legacy birth classifier in disposable ROM; no active ecological-range claim", flush=True)
    def pool_symbol(name, size=None):
        rows = [line.split() for line in nm.splitlines() if line.endswith(' ' + name)]
        if len(rows) != 1 or (size is not None and int(rows[0][1], 16) != size):
            parser.error(f"Unexpected {name} layout")
        size = int(rows[0][1], 16)
        offset = int(rows[0][0], 16) - 0x08000000
        if rows[0][2].lower() != "r" or offset < 0 or offset + size > rom.stat().st_size:
            parser.error(f"{name} outside ROM")
        return offset, size

    if repertoire and repertoire[1]==3:
        # Audit real production tables, not the test-only birth replacements.
        with args.rom.open('rb') as original:
            repertoire_roster=set()
            for name in ('sLandPools','sWaterPools'):
                offset,size=pool_symbol(name)
                original.seek(offset)
                repertoire_roster.update(struct.unpack(f'<{size//2}H',original.read(size)))
            if 0 in repertoire_roster or len(repertoire_roster)!=500:
                parser.error('Unexpected production field move audit roster')
    # Historical forecast routes are inputs, not current production spawns.
    # Keep the original 150 selector span lengths in disposable copies for
    # tests with fixed indices or an explicitly requested historical replay.
    if args.legacy150 or args.tour in fixed_habitat_tours:
        import atlas_habitats
        source=(R/'include/constants/species.h').read_text()
        ids={n:int(v) for n,v in re.findall(r"^\s*SPECIES_(\w+)\s*=\s*(\d+)\s*,",source,re.M)}
        for name,target in re.findall(r"^\s*SPECIES_(\w+)\s*=\s*SPECIES_(\w+)\s*,",source,re.M):
            if target in ids:ids[name]=ids[target]
        legacy=[]
        for path in (atlas_habitats.SOURCE,atlas_habitats.EXPANSION_SOURCE):
            with path.open() as stream:legacy.extend(csv.DictReader(stream))
        values=[];legacy_starts=[]
        for habitat in atlas_habitats.HABITATS:
            legacy_starts.append(len(values))
            for tier in atlas_habitats.TIERS:
                values.extend(ids[r['species']] for r in legacy if r['habitat']==habitat and r['rarity']==tier)
                legacy_starts.append(len(values))
        offset,size=pool_symbol('sLandPools')
        spans,span_size=pool_symbol('sLandPoolStarts',100)
        if len(values)!=126 or len(set(values))!=126 or len(legacy_starts)!=50 or size//2<126 or size%2:
            parser.error('Unexpected legacy 150 roster layout')
        with rom.open('r+b') as f:
            f.seek(offset);f.write(struct.pack(f'<{size//2}H',*(values+[0]*(size//2-len(values)))))
            f.seek(spans);f.write(struct.pack('<50H',*legacy_starts))
        print('CONTROLLED LEGACY150 COPY: prior land selector spans; production roster untouched',flush=True)
# Expanded water tables retain their old tier member first. Historical
# fixtures replay the old one-per-tier selector, with no production mutation.
if args.legacy150 or args.tour in land_water_patch_tours:
    water_off,water_size=pool_symbol('sWaterPools')
    expanded=any(x.endswith(' sWaterPoolStarts') for x in nm.splitlines())
    if expanded:
        start_off,_=pool_symbol('sWaterPoolStarts',70)
        if water_size%2:parser.error('Odd water pool size')
        with rom.open('rb') as f:
            f.seek(start_off);water_starts=struct.unpack('<35H',f.read(70))
            f.seek(water_off);water_old=struct.unpack(f'<{water_size//2}H',f.read(water_size))
        if water_starts[:5]!=(0,)*5 or water_starts[-1]!=len(water_old) or not all(water_old):
            parser.error('Unexpected expanded water pool layout')
        old24=[];historical_starts=[0]*5
        for h in range(1,7):
            row=water_starts[5*h:5*h+5]
            if row[0]!=water_starts[5*h-1] or any(a>=b for a,b in zip(row,row[1:])):
                parser.error('Invalid expanded water rarity spans')
            historical_starts.extend(range(len(old24),len(old24)+5))
            old24.extend(water_old[row[t]] for t in range(4))
        # Reconstruct the pinned historical members explicitly; calibrated
        # active water rows need not have their old first-tier member.
        try:
            pinned=historical_water_members(R)
        except ValueError as error:
            parser.error(str(error))
        if habitat_fixture_offset is None:
            widths=[water_starts[5*h+t+1]-water_starts[5*h+t] for h in range(1,7) for t in range(4)]
            if old24!=pinned or len(set(widths))!=1 or widths[0] not in (1,2):
                parser.error('Missing fixture marker and water pools are not a known historical layout')
        else:
            # Preserve compatibility with the released 400 and 500 active
            # rosters. Validate exact species membership, not just a byte
            # size. Historical fixtures still replay only the pinned 24.
            import atlas_water_habitats
            from atlas_range_families import species_ids
            ids = species_ids()
            old_members = {ids[r["species"]] for r in atlas_water_habitats.rows(legacy=True)}
            active_members = {ids[r["species"]] for r in atlas_water_habitats.rows()}
            actual = set(water_old)
            if len(actual) != len(water_old) or actual not in (old_members,active_members):
                parser.error('Unexpected calibrated aquatic roster')
        old24=pinned
        if args.legacy150 or args.tour=='cooperation-water-fixture':
            values=([223,226,226,223]*6 if args.tour=='cooperation-water-fixture' else old24)
            with rom.open('r+b') as f:
                f.seek(water_off);f.write(struct.pack(f'<{water_size//2}H',*(values+[0]*(water_size//2-24))))
                f.seek(start_off);f.write(struct.pack('<35H',*historical_starts))
    elif water_size!=56 or habitat_fixture_offset is not None:
        parser.error('Unexpected legacy water pool layout')
    else:
        with rom.open('rb') as f:
            f.seek(water_off)
            old_fixed=struct.unpack('<28H',f.read(56))
        if list(old_fixed)!=[0]*4+historical_water_members(R):
            parser.error('Unexpected historical fixed aquatic members')
    if args.tour in land_water_patch_tours:
        with rom.open('r+b') as f:
            if args.tour == 'cooperation-water-fixture':
                if not expanded:
                    f.seek(water_off);f.write(struct.pack('<28H',*([0]*4+[223,226,226,223]*6)))
                land_off,land_size=pool_symbol('sLandPools')
                f.seek(land_off);f.write(bytes(land_size))
                print('CONTROLLED FIXTURE: temporary water species pools substituted and land pools disabled; trust and actor state remain native',flush=True)
            else:
                f.seek(water_off);f.write(bytes(water_size))

if args.tour in ('pride-guard-fixture','rival-warning-fixture','pride-controlled','rally-fixture'):
    # Substitute only deterministic habitat species entries of the disposable
    # copy. Native selection, spawn cadence, world tiles, temperament,
    # familiarity, combat and movement are not patched.
    import struct
    offset, size = pool_symbol('sLandPools')
    spans, span_size = pool_symbol('sLandPoolStarts',100)
    if size % 2:
        parser.error("Odd land pool size")
    with rom.open('r+b') as f:
        f.seek(spans)
        starts = struct.unpack('<50H',f.read(span_size))
        if starts[0] != 0 or starts[-1] != 126 or starts[-1] > size//2:
            parser.error("Unexpected legacy land pool bounds")
        for h in range(10):
            row=starts[h*5:h*5+5]
            if any(a>=b for a,b in zip(row,row[1:])) or (h and row[0]!=starts[(h-1)*5+4]):
                parser.error("Invalid land pool spans")
        if args.tour in ('pride-guard-fixture','pride-controlled'):
            # A source-only terrain/selector forecast on seed 2928217779
            # identified these three ordinary savanna indices in one player
            # window near a reachable flower, without modifying geography.
            # Suppress unrelated cohorts so they cannot consume the 3 slots.
            if starts[15:20] != (41,46,50,52,54):
                parser.error("Pride fixture needs the original savanna pool spans")
            replacements=[0]*(size//2)
            replacements[41],replacements[43],replacements[50]=668,667,74
        elif args.tour == 'rally-fixture':
            # Two source-forecast wetland windows on seed 2928217779 have
            # exactly two eligible dry births. Preserve selection machinery,
            # terrain, native actor identities, and learned relationships.
            if starts[35:40] != (90,94,98,100,102):
                parser.error("Rally fixture needs original wetland pool spans")
            replacements=[0]*(size//2)
            replacements[92]=186
            replacements[94]=replacements[95]=61
        else:
            # Two dry candidate windows on seed 1704718496 place a Pidgey
            # near a peaceful Hoppip with Poochyena initially farther away.
            # They still have to perceive one another and learn recognition.
            if starts[:5] != (0,5,9,11,13):
                parser.error("Rival warning fixture needs original grassland pool spans")
            replacements=[0]*(size//2)
            replacements[6]=16
            replacements[0]=replacements[5]=187
            replacements[4]=replacements[7]=261
        f.seek(offset)
        f.write(struct.pack(f'<{size//2}H',*replacements))
    print('CONTROLLED HABITAT COPY: temporary land pool substitutions, water disabled; no trust or actor state changes in ROM copy',flush=True)
    if args.tour=='pride-controlled':
        print('CONTROLLED INPUT SCENE: native actor placement, real flower anchor, partial incoming attack. Requires naturally earned familiarity and original bold temperament. No guard or damage outcome injection.',flush=True)

if args.tour in ('large','large-duel','large-forage','duel-controlled'):
    # Stress only the harness copy. Keep native object creation, movement,
    # graphics loading and resource allocation intact.
    import struct
    offset, size = pool_symbol('sLandPools')
    spans, span_size = pool_symbol('sLandPoolStarts', 100)
    if size % 2:
        parser.error("Odd land pool size")
    with rom.open('r+b') as f:
        f.seek(spans)
        starts = struct.unpack('<50H', f.read(span_size))
        entries = size // 2
        if starts[0] != 0 or starts[-1] > entries or starts[-1]<1:
            parser.error("Unexpected land pool bounds")
        replacements = []
        pattern = ((1426,1375,208),(208,1375),(1426,),(208,))
        for h in range(10):
            row = starts[h*5:h*5+5]
            if row[0] != len(replacements) or any(a >= b for a,b in zip(row,row[1:])):
                parser.error("Invalid land pool spans")
            for tier, (begin,end) in enumerate(zip(row,row[1:])):
                choices = pattern[tier] if args.tour == 'large' else (repertoire[0],repertoire[0] if args.field_mirror else 399) if repertoire else (278,263) if water_motion else (25,263) if close_footwork else (74,263) if tactics_fixture else (74,) if args.tour == 'duel-controlled' else (321,)
                replacements.extend(choices[i % len(choices)] for i in range(end-begin))
        if len(replacements) != starts[-1]:
            parser.error("Incorrect fixture size")
        replacements.extend([0]*(entries-len(replacements)))
        if args.tour in ('large-duel','large-forage'):
            args.tour = args.tour.split('-')[1]
        elif args.tour == 'duel-controlled':
            print('CONTROLLED HABITAT COPY:', f'two species {repertoire[0]}' if args.field_mirror else f'species {repertoire[0]} and Bidoof' if repertoire else 'mixed Wingull and Zigzagoon' if water_motion else 'mixed Pikachu and Zigzagoon' if close_footwork else 'mixed Geodude and Zigzagoon' if tactics_fixture else 'Geodude', 'land pools, no water; native placement and encounter Initialize only, no HP or attack-result injection.',flush=True)
        f.seek(offset)
        f.write(struct.pack(f'<{entries}H', *replacements))
exe=out/'emulator'
subprocess.run([os.environ.get('CC','cc'),'-O2',str(R/'tests/atlas/emulator.c'),'-lmgba','-o',str(exe)],check=True)
option=[str(args.snapshot)] if args.snapshot else ['--'+args.tour] if args.tour else []
if args.smoke_rtc is not None:option=['--smoke-rtc='+str(args.smoke_rtc)]
if args.group_rtc is not None:option=['--group-rtc='+str(args.group_rtc)]
if args.predation_rtc is not None:option=['--predation-rtc='+str(args.predation_rtc)]
if args.underwater_rtc is not None:option=['--underwater-rtc='+str(args.underwater_rtc)]
if args.wildlife_rtc is not None:option=['--wildlife-rtc='+str(args.wildlife_rtc)]
# The old fixed route missed alternative meals with the 300 roster. Keep
# the historical baseline route and use a verified natural seed for the
# expanded roster; an explicit RTC can replay either route without mutation.
if args.tour=='land-food':
    rtc=args.land_food_rtc if args.land_food_rtc is not None else (1744718405000 if args.legacy150 else 1744718479000)
    option=['--land-food-rtc='+str(rtc)]
observer_env=os.environ.copy()
observer_env.pop('ATLAS_LEARNED_MOVE',None)
observer_env.pop('ATLAS_FIELD_MIRROR',None)
if args.field_mirror: observer_env['ATLAS_FIELD_MIRROR']='1'
if repertoire: observer_env['ATLAS_LEARNED_MOVE']=str(repertoire[1])
observer_env.pop('ATLAS_REPERTOIRE_CENSUS',None)
if repertoire and repertoire[1]==3:
    observer_env['ATLAS_REPERTOIRE_CENSUS']=','.join(map(str,sorted(repertoire_roster)))
observer_env.pop('ATLAS_WATER_MOTION',None)
if water_motion: observer_env['ATLAS_WATER_MOTION']='1'
observer_env.pop('ATLAS_CLOSE_FOOTWORK',None)
if close_footwork: observer_env['ATLAS_CLOSE_FOOTWORK']='1'
observer_env.pop('ATLAS_TACTICS_FIXTURE',None)
if tactics_fixture: observer_env['ATLAS_TACTICS_FIXTURE']='1'
observer_env.pop('ATLAS_PERCEPTION_TOUR',None)
if perception: observer_env['ATLAS_PERCEPTION_TOUR']='1'
observer_env.pop('ATLAS_TERRITORY_SURVEY',None)
if territory_survey: observer_env['ATLAS_TERRITORY_SURVEY']='1'
observer_env.pop('ATLAS_TERRITORY_SITE',None)
if args.territory_site: observer_env['ATLAS_TERRITORY_SITE']=str(args.territory_site)
observer_env.pop('ATLAS_TERRITORY_FIXTURE',None)
if territory_fixture: observer_env['ATLAS_TERRITORY_FIXTURE']='1'
# The supplied external save carries its own generation. New Game must
# explicitly prove it used the selected current or historical generation.
observer_env.pop('ATLAS_EXPECT_GENERATION',None)
observer_env.pop('ATLAS_RESTORE_JOURNAL',None)
if args.tour=='deep-ocean-restore':
    # Reassemble the validated-format Atlas journal from the copied actual
    # flash sectors; this is a read-only compatibility receipt, not a save
    # mutation or hand-authored fixture. The native game independently
    # validates and loads its real flash save before the observer runs.
    slots=[]
    for begin in (0,14):
        chunks={}
        for i in range(begin,begin+14):
            sector=save_data[i*4096:(i+1)*4096]
            if len(sector)!=4096:continue
            sid,_,signature,counter=struct.unpack_from('<HHII',sector,4084)
            if signature==0x08012025 and sid<14:
                chunks.setdefault(counter,{})[sid]=sector
        slots.extend((counter,rows) for counter,rows in chunks.items() if len(rows)==14)
    if not slots:parser.error('No complete signed save slot for actual deep restore audit')
    counter,rows=max(slots,key=lambda x:x[0])
    atlas=b''.join(rows[i][3968:4084] for i in range(14))
    if len(atlas)<1456 or struct.unpack_from('<I',atlas)[0]!=0x41544c53 or struct.unpack_from('<H',atlas,12)[0]!=3:
        parser.error('The copied deep restore save has no supported Atlas v3 journal')
    # The known bad generation was saved underwater with an actual active
    # synthetic native wildlife object. Prove this receipt exists in the
    # original flash save before testing whether Continue drops it.
    objects=rows[1][0xa30:0xa30+16*36]
    orphan=0
    for i in range(16):
        obj=objects[i*36:(i+1)*36]
        gfx=int.from_bytes(obj[4:6],'big')
        orphan+=bool(obj[0]&1 and 100<=obj[8]<=102 and gfx&0x4000)
    if not orphan:parser.error('Deep restore witness lacks a previously saved active transient Atlas wildlife object')
    print(f'ACTUAL COPIED DEEP SAVE: signed slot counter {counter}, {orphan} saved transient native wildlife record(s); exact journal preserved',flush=True)
    observer_env['ATLAS_RESTORE_JOURNAL']=atlas[16:1456].hex()
if args.save is None:observer_env['ATLAS_EXPECT_GENERATION']=str(args.generation or 54)
subprocess.run([str(exe),str(rom),str(symbols)]+option,cwd=R,check=True,timeout=600,pass_fds=(run_lock.fileno(),),env=observer_env)
