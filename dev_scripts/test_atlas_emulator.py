#!/usr/bin/env python3
"""Build/run the mGBA key-driven Atlas smoke test against the current ELF/ROM.
Requires libmgba-dev and arm-none-eabi-nm. Output and test save stay in build/.
"""
from pathlib import Path
import argparse
import fcntl
import os
import shutil
import subprocess
R=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--rom',type=Path,default=R/'pokeemerald.gba')
parser.add_argument('--elf',type=Path,default=R/'pokeemerald.elf')
parser.add_argument('--save',type=Path,help='Copy a test save; never alter the supplied file')
parser.add_argument('--tour',choices=['group','cooperation','cooperation-water-fixture','pride-guard','pride-guard-fixture','pride-controlled','duel-controlled','rival-warning','rival-warning-fixture','rival-warning-response','rally','rally-fixture','rivalry','rivalry-escape','rivalry-coast','predation','predation-escape','land-food','berry-food','water-food','underwater','dive','aquatic','large-duel','large-forage','large','duel','social','forage','wildlife','population','planet','ford','crossing','crossing-ns','swim','opening','materials','caves','passes','cascades','floodplains','mesa','headwaters','coasts','rock-sand','karst','snowline','landmarks','canyons','wetlands','lakes','distributaries','rivers','forests','blooms','ice','corners','material-corners','hills','climb','taiga'],help='Run a focused native field tour; explicit controlled modes prepare disposable test inputs')
parser.add_argument('--group-rtc',type=int,help='test-only fixed RTC for natural group route')
parser.add_argument('--predation-rtc',type=int,help='test-only fixed RTC override for rivalry route (legacy option name)')
parser.add_argument('--underwater-rtc',type=int,help='test-only fixed RTC override for underwater route')
parser.add_argument('--wildlife-rtc',type=int,help='test-only fixed RTC override for the wildlife route')
parser.add_argument('--snapshot',type=Path,help='Dump the live journal after world entry instead of the full smoke test')
args=parser.parse_args()
# Historical CLI aliases remain supported.
if args.tour in ('rivalry','rivalry-escape'):args.tour=args.tour.replace('rivalry','predation')
if args.group_rtc is not None and (args.tour!='group' or args.group_rtc<=0):parser.error('--group-rtc requires group tour and positive milliseconds')
if args.predation_rtc is not None and (args.tour!='predation' or args.predation_rtc<=0):parser.error('--predation-rtc requires predation tour and positive milliseconds')
if args.underwater_rtc is not None and (args.tour!='underwater' or args.underwater_rtc<=0):parser.error('--underwater-rtc requires underwater tour and positive milliseconds')
if args.wildlife_rtc is not None and (args.tour!='wildlife' or args.wildlife_rtc<=0):parser.error('--wildlife-rtc requires the wildlife tour and positive milliseconds')
if args.tour and args.snapshot:parser.error('--tour and --snapshot are mutually exclusive')
if args.tour in ('group','cooperation','cooperation-water-fixture','pride-guard','pride-guard-fixture','pride-controlled','duel-controlled','rival-warning','rival-warning-fixture','rival-warning-response','rally','rally-fixture','rivalry-coast','predation','predation-escape','land-food','berry-food','water-food','underwater','dive','aquatic','large-duel','large-forage','large','opening','swim','wildlife','population','forage','social','duel') and args.save:parser.error('This tour requires a new game')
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
if args.tour in ('social','large','large-duel','large-forage','cooperation-water-fixture','pride-guard-fixture','rival-warning-fixture','pride-controlled','duel-controlled','rally-fixture'):
    # The greeting route depends on a particular pair in slots 2 and 1.
    # Keep this and the forced large-sheet fixtures land-only. Other
    # tours, including wildlife and aquatic, exercise the production mix.
    nm = subprocess.check_output(['arm-none-eabi-nm', '-S', str(args.elf)], text=True)
    def pool_symbol(name, size=None):
        rows = [line.split() for line in nm.splitlines() if line.endswith(' ' + name)]
        if len(rows) != 1 or (size is not None and int(rows[0][1], 16) != size):
            parser.error(f"Unexpected {name} layout")
        size = int(rows[0][1], 16)
        offset = int(rows[0][0], 16) - 0x08000000
        if offset < 0 or offset + size > rom.stat().st_size:
            parser.error(f"{name} outside ROM")
        return offset, size

    with rom.open('r+b') as f:
        f.seek(pool_symbol('sWaterPools', 56)[0])
        if args.tour == 'cooperation-water-fixture':
            import struct
            # Controlled fixture only: preserve invalid pool, alternate existing aquatic species.
            f.write(struct.pack('<28H',*([0]*4+[223,226,226,223]*6)))
            land_off,land_size=pool_symbol('sLandPools')
            f.seek(land_off)
            f.write(bytes(land_size))
            print('CONTROLLED FIXTURE: temporary water species pools substituted and land pools disabled; trust and actor state remain native',flush=True)
        else:
            f.write(bytes(56))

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
        if starts[0] != 0 or starts[-1] != size//2:
            parser.error("Unexpected land pool bounds")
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
        if starts[0] != 0 or starts[-1] != entries:
            parser.error("Unexpected land pool bounds")
        replacements = []
        pattern = ((1426,1375,208),(208,1375),(1426,),(208,))
        for h in range(10):
            row = starts[h*5:h*5+5]
            if row[0] != len(replacements) or any(a >= b for a,b in zip(row,row[1:])):
                parser.error("Invalid land pool spans")
            for tier, (begin,end) in enumerate(zip(row,row[1:])):
                choices = pattern[tier] if args.tour == 'large' else (74,) if args.tour == 'duel-controlled' else (321,)
                replacements.extend(choices[i % len(choices)] for i in range(end-begin))
        if len(replacements) != entries:
            parser.error("Incorrect fixture size")
        if args.tour in ('large-duel','large-forage'):
            args.tour = args.tour.split('-')[1]
        elif args.tour == 'duel-controlled':
            print('CONTROLLED HABITAT COPY: Geodude land pools, no water; native placement and encounter Initialize only, no HP or attack-result injection.',flush=True)
        f.seek(offset)
        f.write(struct.pack(f'<{entries}H', *replacements))
exe=out/'emulator'
subprocess.run([os.environ.get('CC','cc'),'-O2',str(R/'tests/atlas/emulator.c'),'-lmgba','-o',str(exe)],check=True)
option=[str(args.snapshot)] if args.snapshot else ['--'+args.tour] if args.tour else []
if args.group_rtc is not None:option=['--group-rtc='+str(args.group_rtc)]
if args.predation_rtc is not None:option=['--predation-rtc='+str(args.predation_rtc)]
if args.underwater_rtc is not None:option=['--underwater-rtc='+str(args.underwater_rtc)]
if args.wildlife_rtc is not None:option=['--wildlife-rtc='+str(args.wildlife_rtc)]
subprocess.run([str(exe),str(rom),str(symbols)]+option,cwd=R,check=True,timeout=600,pass_fds=(run_lock.fileno(),))
