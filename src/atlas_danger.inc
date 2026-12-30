// No threat grid or universal danger radius. These routines run only while a
// recent native blow has actually left a resident injured or unconscious.
void AtlasField_InjuryCue(unsigned victim,unsigned opponent,unsigned helper,bool conscious)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || victim>=ATLAS_ACTOR_ROSTER_CAPACITY || opponent>=ATLAS_ACTOR_ROSTER_CAPACITY || victim==opponent) return;
    const struct AtlasActorAdmissionSlot *v=&r->slots[victim],*enemy=&r->slots[opponent];
    const struct ObjectEvent *a=AtlasBehavior_Owner(victim,v->generation),*p=&gObjectEvents[gPlayerAvatar.objectEventId];
    if (!a || !AtlasBehavior_Owner(opponent,enemy->generation) || v->key.layer!=enemy->key.layer) return;
    unsigned hp=AtlasDuel_Health(&v->key).hp;
    if (hp>ATLAS_FIELD_INJURY || conscious!=(hp!=0)) return;
    // Simultaneous trading hits are ONE incident and never re-arm listeners.
    if (sDanger.age && ((AtlasActor_SpawnKeyEquals(&sDanger.victim,&v->key) && AtlasActor_SpawnKeyEquals(&sDanger.opponent,&enemy->key))
        || (AtlasActor_SpawnKeyEquals(&sDanger.victim,&enemy->key) && AtlasActor_SpawnKeyEquals(&sDanger.opponent,&v->key)))) return;
    s32 px,py;AtlasWorld_GetPosition(&px,&py);
    ClearDanger();
    sDanger.victim=v->key;sDanger.opponent=enemy->key;sDanger.generation=v->generation;sDanger.slot=victim;
    sDanger.x=AtlasRoam_X(px+a->currentCoords.x-p->currentCoords.x);
    sDanger.y=py+a->currentCoords.y-p->currentCoords.y;
    if (helper<ATLAS_ACTOR_ROSTER_CAPACITY && helper!=victim && helper!=opponent
     && AtlasBehavior_Owner(helper,r->slots[helper].generation)) sDanger.helper=r->slots[helper].key;
    sDanger.age=DANGER_WINDOW;sDanger.voiced=conscious;
}

static bool AudibleDanger(struct PeerObserver *o,int dx,int dy,unsigned reach)
{
    if ((unsigned)Distance(dx,dy)>reach || !AtlasSight_InRange(dx,dy)) return FALSE;
    if (AtlasStream_SightTile(gBackupMapLayout.map,o->x+dx,o->y+dy,o->layer==ATLAS_LAYER_UNDERWATER)==ATLAS_OPTIC_UNKNOWN) return FALSE;
    o->unknown=0;
    return AtlasSight_Clash(dx,dy,PeerOpaque,o) && !o->unknown;
}

static struct PeerCue SenseDanger(struct PeerObserver *o,const struct AtlasActorSpawnKey *self,s32 wx,s32 wy,unsigned previous)
{
    struct PeerCue none={0};
    if (!sDanger.age || previous>=DANGER_SIGHT || o->layer!=sDanger.victim.layer || !o->face || o->face>DIR_EAST
        || AtlasActor_SpawnKeyEquals(self,&sDanger.victim) || AtlasActor_SpawnKeyEquals(self,&sDanger.opponent)
        || (sDanger.helper.species && AtlasActor_SpawnKeyEquals(self,&sDanger.helper))
        || AtlasStream_SightTile(gBackupMapLayout.map,o->x,o->y,o->layer==ATLAS_LAYER_UNDERWATER)==ATLAS_OPTIC_UNKNOWN) return none;
    const struct ObjectEvent *v=AtlasBehavior_Owner(sDanger.slot,sDanger.generation);
    if (v)
    {
        int dx=v->currentCoords.x-o->x,dy=v->currentCoords.y-o->y;
        unsigned d=Distance(dx,dy);
        // Spot a silhouette farther than you can recognize a serious wound.
        if (d && d<=12 && d<=AtlasField_Visibility(o->layer))
        {
            unsigned tile=AtlasStream_SightTile(gBackupMapLayout.map,v->currentCoords.x,v->currentCoords.y,o->layer==ATLAS_LAYER_UNDERWATER);
            o->unknown=0;
            unsigned hp=AtlasDuel_Health(&sDanger.victim).hp;
            if (tile!=ATLAS_OPTIC_UNKNOWN && hp<=ATLAS_FIELD_INJURY
             && AtlasSight_Evidence(dx,dy,sX[o->face],sY[o->face],hp && NativeStep(v),tile==ATLAS_OPTIC_COVER,PeerOpaque,o)
             && !o->unknown)
            {
                unsigned bearing=Toward(dx,dy);
                // Only a clear sighting can say which side of an oblique
                // approach is safer. Do not reconstruct a caller's location.
                u8 flank=bearing<=DIR_NORTH ? (dx<0?DIR_EAST:dx>0?DIR_WEST:0)
                                            : (dy<0?DIR_SOUTH:dy>0?DIR_NORTH:0);
                return (struct PeerCue){DANGER_SIGHT,bearing,d,flank};
            }
        }
    }
    int dx=AtlasRoam_Delta(sDanger.x,wx),dy=sDanger.y-wy;
    if (previous<DANGER_CRY && sDanger.voiced && sDanger.age>DANGER_WINDOW-DANGER_CALL_WINDOW && AudibleDanger(o,dx,dy,16))
        return (struct PeerCue){DANGER_CRY,Toward(dx,dy),0,0};
    dx=AtlasRoam_Delta(sDanger.relayX,wx);dy=sDanger.relayY-wy;
    if (!previous && sDanger.relayAge && AudibleDanger(o,dx,dy,10))
        return (struct PeerCue){DANGER_RELAY,Toward(dx,dy),0,0};
    return none;
}

static void WitnessCall(unsigned cue,s32 wx,s32 wy)
{
    if (cue!=DANGER_SIGHT || sDanger.relayed) return;
    sDanger.relayed=TRUE;sDanger.relayAge=DANGER_RELAY_WINDOW;
    sDanger.relayX=AtlasRoam_X(wx);sDanger.relayY=wy;
}

static bool NeedsRoom(struct PeerCue cue,unsigned temper,unsigned hp,bool familiar)
{
    // A relayed warning never identifies a victim or makes a stranger run.
    if (cue.kind==DANGER_RELAY) return FALSE;
    if (hp<=ATLAS_FIELD_INJURY) return FALSE; // retain the existing care/withdrawal policy
    return temper==AR_TIMID || (cue.kind==DANGER_SIGHT && cue.distance<=4
                      && !familiar && (temper!=AR_BOLD || hp<ATLAS_FIELD_MAX_HP));
}

static u8 OppositeBearing(u8 dir)
{ return dir==DIR_EAST?DIR_WEST:dir==DIR_WEST?DIR_EAST:dir==DIR_NORTH?DIR_SOUTH:DIR_NORTH; }

// One response per evidence grade, not a continuing chase or a path search.
// Prefer straight back. For a visible source, a side step is allowed only
// if it increases distance as well. A cry has no lateral precision.
static u8 RoomOption(struct PeerCue cue,unsigned attempt,const struct AtlasActorSpawnKey *key)
{
    if (!attempt) return OppositeBearing(cue.bearing);
    if (cue.kind!=DANGER_SIGHT) return DIR_NONE;
    if (cue.safeFlank) return attempt==1 ? cue.safeFlank : DIR_NONE;
    // Axial sight: both flanks open space. Stable birthplace preference
    // helps independently scheduled neighbours avoid all choosing one side.
    bool flip=(key->worldX^key->worldY^key->worldSeed)&1;
    return (cue.bearing<=DIR_NORTH?DIR_WEST:DIR_SOUTH)+((attempt==2)^flip);
}

static bool DangerNative(unsigned i,struct ObjectEvent *a,s32 wx,s32 wy)
{
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    if (!r || sRetreat[i].remaining || AtlasField_Encounter(i)) return FALSE;
    struct Brain *b=&sWild.brains[i];struct DangerMind *m=&sDangerNative[i];
    struct PeerObserver o={a->currentCoords.x,a->currentCoords.y,a->facingDirection,r->slots[i].key.layer,0};
    struct PeerCue cue=SenseDanger(&o,&r->slots[i].key,AtlasRoam_X(wx),wy,m->cue);
    if (!cue.kind) return FALSE;
    // Only a verified direct witness knows whom it saw. Borrow no relationship
    // from an unknown call; no target acquisition, bond change, or forced rescue.
    bool familiar=cue.kind==DANGER_SIGHT && !AtlasField_Wary(i,sDanger.slot) && AtlasField_Calm(i,sDanger.slot)>=FAMILIAR;
    m->cue=cue.kind;u8 dir=cue.bearing;bool walk=FALSE;
    m->reaction=DANGER_WATCH;
    if (NeedsRoom(cue,b->temper,AtlasDuel_Health(&r->slots[i].key).hp,familiar))
    {
        m->reaction=DANGER_BRACE;
        for (unsigned n=0;n<3;n++) {
            u8 choice=RoomOption(cue,n,&r->slots[i].key);
            if (!choice) break;
            if (WildlifeFreeStep(a,choice)) { dir=choice;walk=TRUE;m->reaction=DANGER_GIVE_ROOM;break; }
        }
    }
    WitnessCall(cue.kind,wx,wy);
    AtlasField_React(b,m->reaction==DANGER_WATCH && cue.kind==DANGER_SIGHT?FOLLOWER_EMOTION_PENSIVE:FOLLOWER_EMOTION_SURPRISE);
    sForage.actor[i].interest=0;
    AtlasIntent_Offer(&b->intent,walk?INTENT_FLEE:INTENT_ALERT,dir,walk);
    b->rest=walk?24:32;
    return TRUE;
}

static bool DangerDetached(struct AtlasRoam *pool,struct AtlasTrack *t,int x,int y,const struct AtlasBonds *history,AtlasRoamPermit permit,void *context)
{
    if (!pool || pool->count>ATLAS_TRACKS || t<pool->tracks || t>=pool->tracks+pool->count || t->live
        || !permit || (unsigned)x>=35 || (unsigned)y>=34 || t->layer!=(unsigned)AtlasSwim_Submerged()
        || AtlasRoam_ExcursionActive(pool,t)) return FALSE;
    unsigned id=t-pool->tracks;
    struct AtlasActorSpawnKey key=AtlasRoam_Key(pool,t);
    unsigned hp=AtlasDuel_Health(&key).hp;
    if (hp<=ATLAS_FIELD_INJURY) return FALSE;
    u8 face=sFieldMind[id].flags&7;
    struct PeerObserver o={x,y,face?face:1+((id+t->turn)&3),t->layer,0};
    struct PeerCue cue=SenseDanger(&o,&key,t->x,t->y,sFieldMind[id].danger);
    if (!cue.kind) return FALSE;
    WitnessCall(cue.kind,t->x,t->y);
    sFieldMind[id].danger=cue.kind;
    bool familiar=FALSE;
    // Directed earned history only after recognizing the actual casualty.
    // Read at most the fixed bond cache once, never allocate or invent a bond.
    if (cue.kind==DANGER_SIGHT && history && history->bound[sDanger.slot]) {
        unsigned patient=history->bound[sDanger.slot];
        if (patient<=pool->count) {
            struct AtlasActorSpawnKey exact=AtlasRoam_Key(pool,&pool->tracks[patient-1]);
            if (AtlasActor_SpawnKeyEquals(&exact,&sDanger.victim))
                for (unsigned j=0;j<ATLAS_BOND_LIMIT;j++) {
                    const struct AtlasBond *bond=&history->entries[j];
                    if (bond->observer==id+1 && bond->peer==patient && !bond->memory.wary && bond->memory.calm>=FAMILIAR)
                    { familiar=TRUE;break; }
                }
        }
    }
    unsigned dir=cue.bearing;
    if (NeedsRoom(cue,ResidentTemper(&key,ResidentHash(&key)),hp,familiar))
    {
        // Never consume a return trail. Revalidate the actual terrain,
        // leash and current occupancy for each candidate before moving.
        for (unsigned n=0;!t->steps && n<3;n++) {
            unsigned d=RoomOption(cue,n,&key);
            if (!d) break;
            s32 nx=AtlasRoam_X(t->x+sX[d]),ny=t->y+sY[d];
            if (ny>=-ATLAS_WORLD_HALF_HEIGHT && ny<ATLAS_WORLD_HALF_HEIGHT
             && AtlasRoam_InRange(pool,t,nx,ny) && permit(t,nx,ny,FALSE,context)
             && !AtlasRoam_OccupiedLayer(pool,nx,ny,t->layer)) { t->x=nx;t->y=ny;dir=d;break; }
        }
    }
    AtlasBehavior_RecordFacing(id+1,dir);
    AtlasOrchard_Appetite(&sOrchard,id+1,&key,ATLAS_TRACKS); // interrupt one activity, not the hunger clock
    t->mealRest=FALSE; // this decision now owns the ordinary detached hold
    if (t->wait<ATLAS_TRACKS) t->wait=ATLAS_TRACKS;
    return TRUE;
}
