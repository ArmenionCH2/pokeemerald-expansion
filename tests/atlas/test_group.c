#include "global.h"
#include "atlas_group.h"
#include "constants/species.h"
#include <assert.h>
#include <stdio.h>

static const s8 sx[]={0,0,0,-1,1},sy[]={0,1,-1,0,0};
static unsigned D(int x,int y){return (x<0?-x:x)+(y<0?-y:y);}
static struct AtlasGroupView View(void)
{
    return (struct AtlasGroupView){.id={.slot=0,.generation=1},.rank=100,.layer=ATLAS_LAYER_SURFACE,.type=ATLAS_GROUP_PACK,.legal=30,.ready=TRUE};
}
static struct AtlasGroupPeer Peer(unsigned slot,u32 rank,int x,int y)
{
    return (struct AtlasGroupPeer){.id={.slot=slot,.generation=slot+1},.rank=rank,.dx=x,.dy=y,
        .layer=ATLAS_LAYER_SURFACE,.flags=ATLAS_GROUP_VISIBLE|ATLAS_GROUP_COMPATIBLE|ATLAS_GROUP_FAMILIAR};
}
static struct AtlasGroupDecision Check(struct AtlasGroupView *v,struct AtlasGroupPeer *p,unsigned n,unsigned action,unsigned slot)
{
    struct AtlasGroupDecision a=AtlasGroup_Choose(v,p,n);
    assert(a.action==action);
    if (!action) assert(!a.direction && !a.guide.generation);
    else assert(a.direction>=1 && a.direction<=4 && (v->legal&(1u<<a.direction)) && a.guide.slot==slot && a.guide.generation==slot+1);
    return a;
}
static void MixedRoles(void)
{
    assert(AtlasGroup_InterSpeciesRole(SPECIES_REMORAID,SPECIES_MANTINE)==ATLAS_GROUP_ROLE_FOLLOWER);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_MANTINE,SPECIES_REMORAID)==ATLAS_GROUP_ROLE_LEADER);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_LITLEO,SPECIES_PYROAR)==ATLAS_GROUP_ROLE_FOLLOWER);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_PYROAR,SPECIES_LITLEO)==ATLAS_GROUP_ROLE_LEADER);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_POLIWHIRL,SPECIES_POLITOED)==ATLAS_GROUP_ROLE_FOLLOWER);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_POLITOED,SPECIES_POLIWHIRL)==ATLAS_GROUP_ROLE_LEADER);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_POLIWAG,SPECIES_POLITOED)==ATLAS_GROUP_ROLE_NONE);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_POLITOED,SPECIES_POLIWAG)==ATLAS_GROUP_ROLE_NONE);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_POLIWRATH,SPECIES_POLITOED)==ATLAS_GROUP_ROLE_NONE);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_POLITOED,SPECIES_POLIWRATH)==ATLAS_GROUP_ROLE_NONE);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_MANTINE,SPECIES_GOLDEEN)==ATLAS_GROUP_ROLE_NONE);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_LITLEO,SPECIES_LITLEO)==ATLAS_GROUP_ROLE_NONE);
    assert(AtlasGroup_InterSpeciesRole(SPECIES_PYROAR,SPECIES_POOCHYENA)==ATLAS_GROUP_ROLE_NONE);
    assert(AtlasGroup_CooperationType(SPECIES_REMORAID)==ATLAS_GROUP_SCHOOL);
    assert(AtlasGroup_CooperationType(SPECIES_MANTINE)==ATLAS_GROUP_SCHOOL);
    assert(AtlasGroup_CooperationType(SPECIES_LITLEO)==ATLAS_GROUP_PACK);
    assert(AtlasGroup_CooperationType(SPECIES_PYROAR)==ATLAS_GROUP_PACK);
    assert(AtlasGroup_CooperationType(SPECIES_POLIWHIRL)==ATLAS_GROUP_PACK);
    assert(AtlasGroup_CooperationType(SPECIES_POLITOED)==ATLAS_GROUP_PACK);
    assert(AtlasGroup_CooperationType(SPECIES_POLIWAG)==ATLAS_GROUP_SOLITARY);
    assert(AtlasGroup_CooperationType(SPECIES_POLIWRATH)==ATLAS_GROUP_SOLITARY);
    assert(AtlasGroup_CooperationType(SPECIES_PIKACHU)==ATLAS_GROUP_SOLITARY);
    unsigned directed=0;
    for(unsigned a=0;a<=NUM_SPECIES;a++)for(unsigned b=0;b<=NUM_SPECIES;b++)
    {
        enum AtlasGroupRole expected=ATLAS_GROUP_ROLE_NONE;
        if((a==SPECIES_REMORAID&&b==SPECIES_MANTINE)||(a==SPECIES_LITLEO&&b==SPECIES_PYROAR)
         ||(a==SPECIES_POLIWHIRL&&b==SPECIES_POLITOED))
            expected=ATLAS_GROUP_ROLE_FOLLOWER;
        else if((a==SPECIES_MANTINE&&b==SPECIES_REMORAID)||(a==SPECIES_PYROAR&&b==SPECIES_LITLEO)
              ||(a==SPECIES_POLITOED&&b==SPECIES_POLIWHIRL))
            expected=ATLAS_GROUP_ROLE_LEADER;
        assert(AtlasGroup_InterSpeciesRole(a,b)==expected);
        directed+=expected!=ATLAS_GROUP_ROLE_NONE;
    }
    assert(directed==6);
    unsigned styled=0;
    for(unsigned species=0;species<=NUM_SPECIES;species++)
    {
        u8 expected=ATLAS_GROUP_SOLITARY;
        if(species==SPECIES_REMORAID || species==SPECIES_MANTINE)expected=ATLAS_GROUP_SCHOOL;
        else if(species==SPECIES_LITLEO || species==SPECIES_PYROAR
             || species==SPECIES_POLIWHIRL || species==SPECIES_POLITOED)expected=ATLAS_GROUP_PACK;
        assert(AtlasGroup_CooperationType(species)==expected);
        styled+=expected!=ATLAS_GROUP_SOLITARY;
    }
    assert(styled==6);
    printf("PASS %u species pairs, %u directed roles, %u mixed-style species\n",
           (NUM_SPECIES+1u)*(NUM_SPECIES+1u),directed,styled);
    for(unsigned i=0;i<2;i++)
    {
        struct AtlasGroupView v=View();
        if(i){v.type=ATLAS_GROUP_SCHOOL;v.layer=ATLAS_LAYER_UNDERWATER;}
        struct AtlasGroupPeer p[2]={Peer(1,200,4,0),Peer(2,10,0,4)};
        p[0].layer=p[1].layer=v.layer;
        p[0].flags=ATLAS_GROUP_VISIBLE|ATLAS_GROUP_COMPATIBLE|ATLAS_GROUP_INNATE_GUIDE;
        Check(&v,p,1,ATLAS_GROUP_NONE,0); // permitted species alone is not friendship
        p[0].flags|=ATLAS_GROUP_FAMILIAR;
        // A directed guide is eligible regardless of individual rank; a true
        // guide takes priority over a generic lower-ranked familiar peer.
        assert(Check(&v,p,2,ATLAS_GROUP_COHERE,1).direction==4);
        // An unfamiliar or busy subordinate in the path still prevents
        // crowding. It is only observed, never an unauthorized guide.
        p[1].dx=2;p[1].dy=0;p[1].flags=ATLAS_GROUP_VISIBLE|ATLAS_GROUP_COMPATIBLE
            |ATLAS_GROUP_INNATE_FOLLOWER|ATLAS_GROUP_BUSY;
        Check(&v,p,2,ATLAS_GROUP_NONE,0);
        p[0].dx=2;p[0].heading=2;p[0].flags|=ATLAS_GROUP_MOVING;
        assert(Check(&v,p,1,ATLAS_GROUP_ALIGN,1).direction==2);
        p[0].dx=5;Check(&v,p,1,ATLAS_GROUP_NONE,0);
        p[0].dx=4;p[0].flags|=ATLAS_GROUP_BUSY;Check(&v,p,1,ATLAS_GROUP_NONE,0);
        p[0].flags&=~ATLAS_GROUP_BUSY;p[0].flags|=ATLAS_GROUP_WARY;Check(&v,p,1,ATLAS_GROUP_NONE,0);
        p[0].flags&=~ATLAS_GROUP_WARY;p[0].layer=!v.layer;Check(&v,p,1,ATLAS_GROUP_NONE,0);
        p[0].layer=v.layer;p[0].flags&=~ATLAS_GROUP_VISIBLE;Check(&v,p,1,ATLAS_GROUP_NONE,0);
        p[0].flags|=ATLAS_GROUP_VISIBLE;p[0].id.generation=0;Check(&v,p,1,ATLAS_GROUP_NONE,0);
        p[0].id.generation=2;p[0].flags|=ATLAS_GROUP_INNATE_FOLLOWER;Check(&v,p,1,ATLAS_GROUP_NONE,0);
        // The reverse role never follows a subordinate, but can preserve
        // personal space. Rank cannot inadvertently grant reverse guidance.
        p[0].flags&=~ATLAS_GROUP_INNATE_GUIDE;p[0].rank=1;Check(&v,p,1,ATLAS_GROUP_NONE,0);
        p[0].dx=1;Check(&v,p,1,ATLAS_GROUP_SEPARATE,1);
        p[0].flags&=~ATLAS_GROUP_FAMILIAR;Check(&v,p,1,ATLAS_GROUP_NONE,0);
    }
}

int main(void)
{
    MixedRoles();
    struct AtlasActorSpawnKey k={.worldSeed=17,.worldX=100,.worldY=-20,.species=5,.generationVersion=34};
    u32 rank=AtlasGroup_Rank(&k);assert(rank==AtlasGroup_Rank(&k));k.worldY++;assert(AtlasGroup_Rank(&k)!=rank);
    struct AtlasGroupView v=View();
    struct AtlasGroupPeer p[2]={Peer(1,10,4,0),Peer(2,200,2,0)};
    assert(Check(&v,p,1,ATLAS_GROUP_COHERE,1).direction==4);
    p[1].flags=ATLAS_GROUP_VISIBLE|ATLAS_GROUP_COMPATIBLE|ATLAS_GROUP_BUSY|ATLAS_GROUP_WARY;
    Check(&v,p,2,0,0);
    p[1].flags=ATLAS_GROUP_VISIBLE;assert(Check(&v,p,2,ATLAS_GROUP_COHERE,1).direction==4);
    p[1]=Peer(2,200,-1,0);p[0]=Peer(1,10,1,0);
    unsigned sep=Check(&v,p,2,ATLAS_GROUP_SEPARATE,1).direction;assert(sep==1||sep==2);
    v.legal=24;Check(&v,p,2,0,0);v.legal=30;
    p[0]=Peer(1,200,1,0);Check(&v,p,1,ATLAS_GROUP_SEPARATE,1);
    p[0].dx=4;Check(&v,p,1,0,0);p[0].rank=v.rank;Check(&v,p,1,0,0);
    p[0]=Peer(1,10,3,0);v.type=ATLAS_GROUP_HERD;Check(&v,p,1,0,0);
    p[0].flags|=ATLAS_GROUP_MOVING;p[0].heading=4;assert(Check(&v,p,1,ATLAS_GROUP_ALIGN,1).direction==4);
    p[0].heading=3;assert(Check(&v,p,1,ATLAS_GROUP_ALIGN,1).direction==3);
    p[1]=Peer(2,200,-2,0);p[1].flags&=~ATLAS_GROUP_FAMILIAR;Check(&v,p,2,0,0);
    v.type=ATLAS_GROUP_PACK;p[0].dx=2;p[0].heading=4;Check(&v,p,1,0,0);
    p[0].heading=2;assert(Check(&v,p,1,ATLAS_GROUP_ALIGN,1).direction==2);
    p[0].flags&=~ATLAS_GROUP_FAMILIAR;Check(&v,p,1,0,0);
    p[0]=Peer(1,10,4,0);p[0].flags|=ATLAS_GROUP_WARY;Check(&v,p,1,0,0);
    p[0]=Peer(1,10,4,0);p[0].flags|=ATLAS_GROUP_BUSY;Check(&v,p,1,0,0);
    p[0]=Peer(1,10,4,0);p[0].flags&=~ATLAS_GROUP_VISIBLE;Check(&v,p,1,0,0);
    p[0]=Peer(1,10,4,0);p[0].layer=ATLAS_LAYER_UNDERWATER;Check(&v,p,1,0,0);
    v.layer=ATLAS_LAYER_UNDERWATER;v.type=ATLAS_GROUP_SCHOOL;Check(&v,p,1,ATLAS_GROUP_COHERE,1);
    v=View();p[0]=Peer(1,10,4,0);p[1]=p[0];p[1].dx=-2;p[1].id.generation++;Check(&v,p,2,0,0);
    p[0]=Peer(1,10,4,0);p[0].id.generation=0;Check(&v,p,1,0,0);
    p[0]=Peer(1,10,5,0);Check(&v,p,1,0,0);
    p[0]=Peer(1,10,4,0);v.ready=FALSE;Check(&v,p,1,0,0);
    v=View();v.type=ATLAS_GROUP_SOLITARY;Check(&v,p,1,0,0);
    v=View();Check(&v,p,ATLAS_GROUP_MAX_PEERS+1,0,0);Check(&v,NULL,1,0,0);
    v.legal=31;Check(&v,p,1,0,0);
    unsigned trials=0;
    for(unsigned type=ATLAS_GROUP_HERD;type<=ATLAS_GROUP_SCHOOL;type++)
    for(int x=-4;x<=4;x++)for(int y=-4;y<=4;y++)
    for(int ox=-2;ox<=2;ox++)for(int oy=-2;oy<=2;oy++)
    for(unsigned legal=0;legal<=30;legal+=2)
    {
        v=View();v.type=type;v.legal=legal;v.turn=legal/2;
        p[0]=Peer(1,10,x,y);p[1]=Peer(2,200,ox,oy);
        p[0].flags|=ATLAS_GROUP_MOVING;p[0].heading=1+((legal/2)&3u);
        p[1].flags&=~ATLAS_GROUP_FAMILIAR;
        struct AtlasGroupDecision a=AtlasGroup_Choose(&v,p,2);trials++;
        if(!a.action){assert(!a.direction&&!a.guide.generation);continue;}
        assert(a.guide.slot==1&&a.guide.generation==2&&a.direction>=1&&a.direction<=4&&(legal&(1u<<a.direction)));
        for(unsigned i=0;i<2;i++)
        {
            unsigned old=D(p[i].dx,p[i].dy);if(!old||old>ATLAS_GROUP_RANGE)continue;
            unsigned next=D(p[i].dx-sx[a.direction],p[i].dy-sy[a.direction]);assert(old<2?next>old:next>=2);
        }
        if(a.action==ATLAS_GROUP_SEPARATE)assert(D(x,y)==1);
        else if(a.action==ATLAS_GROUP_COHERE)assert(D(x-sx[a.direction],y-sy[a.direction])<D(x,y));
        else assert(a.action==ATLAS_GROUP_ALIGN&&a.direction==p[0].heading);
    }
    const unsigned ranks[]={30,10,20};const int x[]={0,2,4};
    for(unsigned i=0;i<3;i++)
    {
        v=View();v.id.slot=i;v.id.generation=i+1;v.rank=ranks[i];unsigned n=0;
        for(unsigned j=0;j<3;j++)if(i!=j){p[n]=Peer(j,ranks[j],x[j]-x[i],0);p[n].flags|=ATLAS_GROUP_MOVING;p[n++].heading=1;}
        struct AtlasGroupDecision a=AtlasGroup_Choose(&v,p,2);
        if(a.action==ATLAS_GROUP_ALIGN||a.action==ATLAS_GROUP_COHERE)assert(ranks[a.guide.slot]<ranks[i]);
        struct AtlasGroupPeer tmp=p[0];p[0]=p[1];p[1]=tmp;
        struct AtlasGroupDecision b=AtlasGroup_Choose(&v,p,2);
        assert(a.action==b.action&&a.direction==b.direction&&a.guide.slot==b.guide.slot&&a.guide.generation==b.guide.generation);
    }
    printf("PASS %u local group spacing properties, rank monotonicity, visible heading, directed mixed roles and refusal gates\n",trials);
}
