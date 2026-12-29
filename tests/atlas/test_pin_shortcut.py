#!/usr/bin/env python3
"""Compile actual field shortcut admission against a tiny host recording stub.
Native item inventory is not injected. Rejected admission must leave request
state clear so the original registered-item/mount input remains available.
"""
from pathlib import Path
import os, subprocess, tempfile
root=Path(__file__).resolve().parents[2]
source=(root/'src/atlas_location.c').read_text()
start=source.index('bool8 AtlasLocation_RequestGuide(void)')
end=source.index('\n// The map owns its own windows here;', start)
program=r'''
#include <stdbool.h>
#include <assert.h>
#include <stdio.h>
typedef bool bool8;
#define TRUE true
#define FALSE false
#define ITEM_NONE 0
#define ATLAS_PIN_NONE 255
struct {int registeredItem;} save1, *gSaveBlock1Ptr;
struct {int atlas;} save3, *gSaveBlock3Ptr;
static bool world, mount, selected;
static bool8 sGuideRequested;
static bool AtlasWorld_IsActive(void){return world;}
static bool AtlasMount_Active(void){return mount;}
static unsigned AtlasMapNav_Selected(int *state){assert(state==&save3.atlas);return selected?0:ATLAS_PIN_NONE;}
'''+source[start:end]+r'''
int main(void){
 for(unsigned i=0;i<64;i++){
    world=i&1; mount=i&2; selected=i&4;
    save1.registeredItem=(i&8)?1:ITEM_NONE;
    gSaveBlock1Ptr=(i&16)?&save1:0;gSaveBlock3Ptr=(i&32)?&save3:0;
    sGuideRequested=false;
    bool allowed=world && !mount && selected && !save1.registeredItem && gSaveBlock1Ptr && gSaveBlock3Ptr;
    assert(AtlasLocation_RequestGuide()==allowed);
    assert(sGuideRequested==allowed);
 }
 puts("PASS actual guide shortcut admission: 64 world, valid save, mount, registered item and active-pin combinations");
}
'''
with tempfile.TemporaryDirectory() as temp:
    exe=Path(temp)/'test'
    subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Wextra','-Werror','-x','c','-','-o',str(exe)],input=program,text=True,check=True)
    subprocess.run([str(exe)],check=True)
