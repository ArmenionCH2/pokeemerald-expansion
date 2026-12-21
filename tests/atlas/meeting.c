// Host experiment. One round gives every actor one decision and advances
// timers by 12 field ticks. No native sprites, pathfinder, food or combat.
#include "behavior_fixture.h"
#include <stdlib.h>
_Static_assert(ATLAS_ACTOR_ROSTER_CAPACITY==10, "Build with ATLAS_MEETING_TEST");

static int GetCollisionInDirection(struct ObjectEvent *a, int dir)
{
    int x=a->currentCoords.x+sX[dir], y=a->currentCoords.y+sY[dir];
    if (x<0 || x>14 || y<0 || y>10) return 1;
    for (int j=0;j<=10;j++)
        if (gObjectEvents[j].active && gObjectEvents[j].currentCoords.x==x
         && gObjectEvents[j].currentCoords.y==y) return 1;
    return 0;
}

static const int start[][4]={
    {2,3,DIR_EAST,SPECIES_POOCHYENA},{5,3,DIR_WEST,SPECIES_ZIGZAGOON},
    {8,2,DIR_EAST,SPECIES_WINGULL},{11,2,DIR_WEST,SPECIES_AZURILL},
    {4,6,DIR_EAST,SPECIES_GEODUDE},{7,5,DIR_WEST,SPECIES_ARON},
    {10,6,DIR_EAST,SPECIES_RALTS},{13,6,DIR_WEST,SPECIES_AZUMARILL},
    {6,9,DIR_EAST,SPECIES_WOOPER},{9,9,DIR_WEST,SPECIES_SKITTY},
};

static int age(int n) { return n>12 ? n-12 : 0; }

int main(int argc,char **argv)
{
    assert(argc==5);
    int threatX=atoi(argv[1]), threatY=atoi(argv[2]), mute=atoi(argv[3]);
    for (unsigned i=0;i<10;i++)
    {
        unsigned n=i+1;
        roster.slots[i]=(struct AtlasActorAdmissionSlot){
            .generation=1,.state=ATLAS_ACTOR_LIVE,.localId=100+i,.bound=TRUE,
            .binding={.objectEventId=n,.spriteId=n}};
        assert(AtlasActor_MakeSpawnKey(&roster.slots[i].key,0,start[i][0],start[i][1],start[i][3],34));
        gObjectEvents[n]=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=n,
            .currentCoords={start[i][0],start[i][1]},.facingDirection=start[i][2]};
        gSprites[n].inUse=1;
        gSprites[n].data[0]=n;
        sWild.brains[i]=(struct Brain){.generation=1,.temper=i%3,.turn=3*i+atoi(argv[4]),.rest=(i==2 || i==3 || i>=8) ? 132 : 36+12*(i%7)};
    }
    for (int t=0;t<55;t++)
    {
        int present=t>=28 && t<34;
        gObjectEvents[0]=(struct ObjectEvent){.active=present,
            .currentCoords={present?threatX:30,present?threatY:30}};
        for (int j=0;j<12;j++) AtlasCalls_Tick(&sCalls);
        for (int i=0;i<10;i++)
        {
            struct Brain *b=&sWild.brains[i];
            struct ObjectEvent *a=&gObjectEvents[i+1];
            int x=a->currentCoords.x, y=a->currentCoords.y;
            if (present && x==threatX && y==threatY) return 2;
            b->rest=age(b->rest);
            b->fear=age(b->fear);
            b->sight=age(b->sight);
            sForage.actor[i].quiet=age(sForage.actor[i].quiet);
            emote[i]=0;
            unsigned inbox=0;
            for (int j=0;j<10;j++)
                if (AtlasCalls_Peek(&sCalls,AtlasField_Voice(j),AtlasField_Voice(i),ATLAS_CALL_ALARM)) inbox|=1u<<j;
            int px=gObjectEvents[0].currentCoords.x, py=gObjectEvents[0].currentCoords.y;
            Think(b,a,px-x,py-y,px,py);
            int heard=-1;
            for (int j=0;j<10;j++)
                if ((inbox&(1u<<j)) && !AtlasCalls_Peek(&sCalls,AtlasField_Voice(j),AtlasField_Voice(i),ATLAS_CALL_ALARM)
                 && Distance(gObjectEvents[j+1].currentCoords.x-x,gObjectEvents[j+1].currentCoords.y-y)<=5) heard=j;
            if (mute) memset(&sCalls,0,sizeof(sCalls));
            ObservePeers(i,a);
            u8 action;
            if (AtlasBehavior_Action(a,&action))
            {
                int dir=action&7;
                a->facingDirection=dir;
                if (action>=8)
                {
                    a->currentCoords.x+=sX[dir];
                    a->currentCoords.y+=sY[dir];
                }
            }
            int known=0;
            for (int j=0;j<10;j++) if (sRelations.dense[i][j].calm>=FAMILIAR) known|=1<<j;
            assert(t || !known);
            printf("%d %d %d %d %d %d %d %d %d %d\n",t,i,a->currentCoords.x,
                a->currentCoords.y,a->facingDirection,known,emote[i]==FOLLOWER_EMOTION_MUSIC+1,
                b->fear>0,heard,b->sight==120);
        }
    }
}
