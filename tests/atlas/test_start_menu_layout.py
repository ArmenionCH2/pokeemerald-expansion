#!/usr/bin/env python3
"""Compile the actual menu allocation function against a recording host stub."""
from pathlib import Path
import os
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / 'src/menu.c').read_text()
function = re.search(r'^u8 AddStartMenuWindow\(.*?\n}', source, re.M | re.S)
assert function, 'production menu function missing'
harness = r'''
#include <stdint.h>
#include <assert.h>
typedef uint8_t u8;
typedef uint8_t bool8;
#define WINDOW_NONE 0xff
static u8 sStartMenuWindowId = WINDOW_NONE;
static unsigned last[7], calls;
static u8 AddWindowParameterized(unsigned bg, unsigned x, unsigned y,
                                 unsigned w, unsigned h, unsigned pal, unsigned base)
{
    unsigned args[] = {bg,x,y,w,h,pal,base};
    for (unsigned i=0;i<7;i++)last[i]=args[i];
    calls++;
    return 4;
}
''' + function.group(0) + r'''
int main(void)
{
    for (unsigned count=1; count<=9;count++) {
        sStartMenuWindowId=WINDOW_NONE;
        assert(AddStartMenuWindow(count,0)==4);
        assert(last[0]==0 && last[1]==22 && last[2]==1 && last[3]==7);
        assert(last[4]==2*count+2 && last[5]==15 && last[6]==0x139);
        unsigned before=calls;
        assert(AddStartMenuWindow(count,0)==4 && calls==before);
    }
    for (unsigned count=5;count<=6;count++) {
        sStartMenuWindowId=WINDOW_NONE;
        assert(AddStartMenuWindow(count,1)==4);
        assert(last[0]==0 && last[2]==1 && last[1]+last[3]==29 && last[5]==15);
        assert(last[3]*8>=8+63+4);
        assert(last[4]==2*count+2);
        assert(last[6]>=8 && last[6]+last[3]*last[4]<=0x107);
    }
}
'''
with tempfile.TemporaryDirectory() as temp:
    path = Path(temp) / 'allocation.c'
    exe = path.with_suffix('')
    path.write_text(harness)
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c99', '-Wall', '-Wextra',
                    '-Werror', '-fsanitize=undefined', str(path), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print('PASS actual menu allocation, 9 ordinary layouts and both Atlas layouts (host stub)')
