/* Natural habitat qualification on the unmodified production ROM.
 * Existing GEO/debug travel and direction keys only; no actor injection,
 * habitat fixture switch, or direct field-state writes. */
static int habitatObservation(unsigned mode)
{
    bool penguin=mode==1, woodland=mode==2;
    uint32_t seed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    assert(seed==(penguin?2928217779u:1704718496u));
    assert(core->busRead8(core,symbol("sAtlasHabitatFixtureMode"))==0);
    layerMap=symbol("gBackupMapLayout");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    uint32_t savePointer=symbol("gSaveBlock1Ptr"),oamTable=symbol("sOamTables_32x32"),fade=symbol("gPaletteFade");
    const unsigned locs[]={18,4,4,39,49};
    const int goals[][2]={{13352442,1915159},{24510878,1063970},{33678606,1063998},{1815350,9150271},{19620053,6171038}};
    unsigned bestDist=99;
    bool movedFromBirth=false;
    for (unsigned loc=woodland?4:penguin?3:0;loc<(woodland?5:penguin?4:3);loc++)
    {
        // The weighted regional pool moved our original penguin birth.
        // The third ordinary Ice Shore search is a verified replacement;
        // each menu action uses the production destination finder.
        if(penguin){foodGeo(39);foodGeo(39);}
        foodGeo(locs[loc]);
        uint32_t r=symbol("gAtlasGeoResult");
        printf("Actual geo %u: %d,%d\n",locs[loc],(int32_t)core->busRead32(core,r),(int32_t)core->busRead32(core,r+4));
        unsigned key=0;
        for(unsigned t=0;t<6000;t++)
        {
            uint32_t save=core->busRead32(core,savePointer);
            int pxWorld=huntX((int16_t)core->busRead16(core,save)+7),pyWorld=huntY((int16_t)core->busRead16(core,save+2)+7);
            if(t%32==0)key=huntRouteKey(save,goals[loc][0],goals[loc][1]);
            frames(t%32<8?key:0,1);
            if(core->busRead8(core,symbol("sWildlifeUpdating"))||core->busRead8(core,symbol("sAtlasCameraUpdating")))continue;
            struct ActorView v=actors();
            uint32_t player=objectsAddr+0x24*core->busRead8(core,symbol("gPlayerAvatar")+5);
            unsigned px=core->busRead16(core,player+0x10),py=core->busRead16(core,player+0x12);
            uint32_t map=core->busRead32(core,layerMap+8);
            // Location labels can temporarily cover a correct OAM sprite.
            // Wait for the ordinary gameplay task to finish, not a forced reset.
            bool popup=false;
            uint32_t tasks=symbol("gTasks"),popupFn=symbol("Task_MapNamePopUpWindow");
            for(unsigned task=0;task<16;task++){
                uint32_t entry=tasks+40*task;
                if(core->busRead8(core,entry+4)&&core->busRead32(core,entry)==(popupFn|1)){popup=true;break;}
            }
            if(popup)continue;
            for(unsigned i=0;i<3;i++)if(v.mask&(1u<<i))
            {
                uint32_t slot=rosterAddr+28*i;
                unsigned species=core->busRead16(core,slot+12);
                if(woodland ? species!=SPECIES_PACHIRISU : penguin ? species!=SPECIES_PIPLUP&&species!=SPECIES_PRINPLUP&&species!=SPECIES_EMPOLEON
                           : species!=SPECIES_SANDYGAST&&species!=SPECIES_PALOSSAND&&species!=SPECIES_WIGLETT)continue;
                uint32_t wx=core->busRead32(core,slot+4)&((1u<<27)-1),wy=core->busRead32(core,slot+8);
                // Host terrain/selector witnesses on this seed define exact
                // candidate birthplaces. Require the native key to match.
                unsigned expectedTile=0;
                if(species==SPECIES_SANDYGAST && wx==13352439 && wy==1915156)expectedTile=894;
                if(species==SPECIES_WIGLETT && wx==33678609 && wy==1064000)expectedTile=892;
                if(species==SPECIES_PIPLUP && wx==1815349 && wy==9150269)expectedTile=892;
                if(species==SPECIES_PACHIRISU && wx==19620052 && wy==6171036)expectedTile=888;
                if(!expectedTile)continue;
                unsigned x=v.x[i],y=v.y[i];
                if(x>=35||y>=34) continue;
                unsigned tile=core->busRead16(core,map+2*(35*y+x));
                if((uint32_t)huntX(x)==wx && (uint32_t)huntY(y)==wy)
                    assert((tile&1023)==expectedTile && !(tile&0xc00));
                unsigned sprite=spritesAddr+0x44*core->busRead8(core,slot+21);
                unsigned a0=core->busRead16(core,sprite),a1=core->busRead16(core,sprite+2),a2=core->busRead16(core,sprite+4);
                if((core->busRead8(core,sprite+0x3e)&4)||(core->busRead8(core,sprite+0x3f)&4)||(core->busRead32(core,fade+12)&0x80000000u))continue;
                int sx=a1&511,sy=a0&255;
                if(sx>=256)sx-=512;if(sy>=160)sy-=256;
                if(sx<0||sy<0||sx+32>240||sy+32>160)continue;
                if((a0&0x0300)!=0||(a0&0x0c00)==0x0800||(a0&0x2000))continue;
                if(!presentationOam(sprite,oamTable,a0,a1,a2))continue;
                uint32_t object=objectsAddr+0x24*core->busRead8(core,slot+20);
                if(!movedFromBirth && (huntX(x)!=(int32_t)wx || huntY(y)!=(int32_t)wy)
                     && core->busRead16(core,object+0x14)==x && core->busRead16(core,object+0x16)==y)
                {
                    movedFromBirth=true;
                    printf("PASS settled native motion from birth: species=%u key=(%u,%d) occupied=(%d,%d) generation=%u frame=%u\n",
                           species,wx,(int32_t)wy,huntX(x),huntY(y),v.generation[i],elapsedFrames);
                    if(penguin)shot("build/atlas-emulator/penguin-motion.ppm");
                }
                unsigned d=abs((int)x-(int)px)+abs((int)y-(int)py);
                if(d>bestDist || (d==bestDist && t%120))continue;
                bestDist=d;
                printf("Natural target species=%u born %u,%d occupied world %d,%d current tile=%u actor %u,%u player %d,%d generation %u hardware OAM visible\n",species,wx,(int32_t)wy,huntX(x),huntY(y),tile&1023,x,y,pxWorld,pyWorld,v.generation[i]);
                shot(woodland?"build/atlas-emulator/woodland-habitat.ppm":penguin?"build/atlas-emulator/penguin-habitat.ppm":"build/atlas-emulator/sand-habitat.ppm");
                if(d<=5 && t>=900 && (!penguin || movedFromBirth)){puts("PASS observed natural visible habitat species with verified native graphics binding and hardware OAM on unmodified ROM");return 0;}
            }
            if(t%300==0){printf("Frame %u player %d,%d liveMask=%u species=",t,pxWorld,pyWorld,v.mask);for(unsigned i=0;i<3;i++)if(v.mask&(1u<<i))printf("%u ",core->busRead16(core,rosterAddr+28*i+12));puts("");}
            if(bestDist<99&&t>=1800&&(!penguin||movedFromBirth)){puts("PASS observed natural visible habitat species on unmodified ROM, screenshot saved");return 0;}
        }
    }
    return bestDist<99&&(!penguin||movedFromBirth)?0:3;
}
