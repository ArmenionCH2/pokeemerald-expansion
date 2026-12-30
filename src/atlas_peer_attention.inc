// Private policy for the field adapter. The tactical six-tile ray, close bonds,
// native actor budget and encounter admission are deliberately separate.
// A safe flank, if present, comes only from firsthand injury sight.
struct PeerCue { u8 kind,bearing,distance,safeFlank; };
struct PeerObserver { s16 x,y; u8 face,layer,unknown; };

static bool PeerOpaque(int dx,int dy,void *context)
{
    struct PeerObserver *o=context;
    unsigned tile=AtlasStream_SightTile(gBackupMapLayout.map,o->x+dx,o->y+dy,o->layer==ATLAS_LAYER_UNDERWATER);
    if (tile==ATLAS_OPTIC_UNKNOWN) o->unknown=1;
    return tile<ATLAS_OPTIC_OPEN;
}

static bool NativeStep(const struct ObjectEvent *a)
{
    return a->singleMovementActive && (a->currentCoords.x!=a->previousCoords.x || a->currentCoords.y!=a->previousCoords.y);
}

static bool LocalSound(int x,int y,int dx,int dy,int reach)
{
    if (Distance(dx,dy)>reach) return FALSE;
    struct PeerObserver o={x,y,0,AtlasSwim_Submerged()?ATLAS_LAYER_UNDERWATER:ATLAS_LAYER_SURFACE,0};
    // An unloaded tile is absence of evidence, not a known wall that sound
    // can cross. Check the origin separately: the ray starts after it.
    if (AtlasStream_SightTile(gBackupMapLayout.map,x,y,o.layer==ATLAS_LAYER_UNDERWATER)==ATLAS_OPTIC_UNKNOWN) return FALSE;
    return (!dx && !dy) || (AtlasSight_LocalSound(dx,dy,reach,PeerOpaque,&o) && !o.unknown);
}

static bool HearNativeStep(const struct ObjectEvent *a,int dx,int dy,bool running)
{
    return (dx || dy) && LocalSound(a->currentCoords.x,a->currentCoords.y,dx,dy,running?5:2);
}

// 1 = visible display; 2 = actual warning or short impact window that carries
// sound. Mere membership or another creature's combat target emits nothing.
static unsigned DisplayOf(unsigned i)
{
    struct AtlasDuel *d=AtlasField_Encounter(i);
    if (!d || !d->active) return 0;
    for (unsigned k=0;k<2;k++)
    {
        if (d->pair[k].slot!=i || d->pair[k].generation!=sWild.brains[i].generation) continue;
        const struct AtlasAction *a=&d->action[k];
        if (a->phase==DUEL_WARNING || (a->phase==DUEL_RECOVERY && a->remaining<=ATLAS_RECOVERY
             && a->remaining>ATLAS_RECOVERY-12 && !a->missed)) return 2;
        if (a->phase==DUEL_WINDUP || a->phase==DUEL_STAGGER) return 1;
    }
    return 0;
}

static void SamplePeer(struct PeerCue *best,struct PeerObserver *o,int x,int y,bool moving,unsigned display)
{
    int dx=x-o->x,dy=y-o->y;
    if (!AtlasSight_InRange(dx,dy)) return;
    unsigned target=AtlasStream_SightTile(gBackupMapLayout.map,x,y,o->layer==ATLAS_LAYER_UNDERWATER);
    if (target==ATLAS_OPTIC_UNKNOWN
     || AtlasStream_SightTile(gBackupMapLayout.map,o->x,o->y,o->layer==ATLAS_LAYER_UNDERWATER)==ATLAS_OPTIC_UNKNOWN) return;
    o->unknown=0;
    unsigned kind=PEER_NONE, d=Distance(dx,dy);
    unsigned visibility=AtlasField_Visibility(o->layer);
    if ((unsigned)(dx*dx+dy*dy)<=visibility*visibility && AtlasSight_Evidence(dx,dy,sX[o->face],sY[o->face],moving||display,target==ATLAS_OPTIC_COVER,PeerOpaque,o))
        kind=display?PEER_SEEN_CLASH:PEER_SEEN;
    else if (display==2 && !o->unknown && AtlasSight_Clash(dx,dy,PeerOpaque,o) && !o->unknown)
        kind=PEER_HEARD_CLASH;
    if (kind && (kind>best->kind || (kind==best->kind && d<best->distance)))
        *best=(struct PeerCue){kind,Toward(dx,dy),kind==PEER_HEARD_CLASH?0:d,0};
}

static unsigned SurveyPeers(struct PeerMind *m,struct PeerObserver *o,unsigned self,
          const struct AtlasTrack *track,struct AtlasRoam *pool,s32 wx,s32 wy,unsigned time)
{
    if (!o->face || o->face>DIR_EAST) return PEER_NONE;
    struct PeerCue cue={0};
    // Default roster = 3; a 10-actor QA configuration still bounds this pass.
    for (unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        if (i==self) continue;
        const struct ObjectEvent *a=AtlasBehavior_Owner(i,sWild.brains[i].generation);
        if (!a || !sWild.brains[i].generation) continue;
        unsigned display=DisplayOf(i);
        if (m->ttl && (m->kind>=PEER_SEEN_CLASH || (!display && m->kind>=PEER_SEEN))) continue;
        SamplePeer(&cue,o,a->currentCoords.x,a->currentCoords.y,NativeStep(a),display);
    }
    // Rotating bounded candidates from actual registered residents, not every
    // species, unseen generated tiles, or a second copy of any live actor.
    if (pool && pool->count && pool->count<=ATLAS_TRACKS && !m->ttl && cue.kind<=PEER_SEEN)
    {
        for (unsigned n=0;n<4 && n<pool->count;n++)
        {
            if (m->cursor>=pool->count) m->cursor=0;
            const struct AtlasTrack *other=&pool->tracks[m->cursor++];
            if (other==track || other->live || !other->species || other->layer!=o->layer) continue;
            int dx=AtlasRoam_Delta(other->x,wx),dy=other->y-wy;
            if (!AtlasSight_InRange(dx,dy)) continue;
            SamplePeer(&cue,o,o->x+dx,o->y+dy,FALSE,0);
            break; // At most one detached ray, even if this candidate is hidden.
        }
    }
    if (!cue.kind || (m->ttl && cue.kind<=m->kind)) return PEER_NONE;
    m->kind=cue.kind;m->bearing=cue.bearing;m->distance=cue.distance;m->ttl=time;
    return cue.kind;
}

static unsigned NativeNoticed(unsigned i,struct ObjectEvent *a,s32 wx,s32 wy)
{
    struct PeerObserver o={a->currentCoords.x,a->currentCoords.y,a->facingDirection,
                           AtlasSwim_Submerged()?ATLAS_LAYER_UNDERWATER:ATLAS_LAYER_SURFACE,0};
    if (AtlasField_Encounter(i) || sWild.brains[i].fear) return PEER_NONE;
    return SurveyPeers(&sNearMind[i],&o,i,NULL,sSensingPool,AtlasRoam_X(wx),wy,150);
}

// A frightened response to *firsthand*, nearby conflict is different
// from an unfamiliar noise or a distant silhouette. The same rule controls
// priority and the existing give-room action; hunger does not erase it.
static bool CloseClashNeedsRoom(const struct Brain *b,const struct PeerMind *m,unsigned kind)
{
    return kind==PEER_SEEN_CLASH && b->temper==AR_TIMID && m->distance && m->distance<=5;
}

static bool NoticeAction(unsigned i,struct ObjectEvent *a,unsigned kind)
{
    struct Brain *b=&sWild.brains[i];
    struct PeerMind *m=&sNearMind[i];
    // A mere silhouette earns a glance, not a target. No icon on routine
    // sightings; an engaged or already-oriented animal can continue foraging.
    if (kind==PEER_SEEN && (a->facingDirection==m->bearing || (b->temper==AR_BOLD && b->rest))) return FALSE;
    unsigned dir=m->bearing;
    bool walk=FALSE;
    bool room=CloseClashNeedsRoom(b,m,kind);
    if (room)
    {
        unsigned away=dir==DIR_NORTH?DIR_SOUTH:dir==DIR_SOUTH?DIR_NORTH:dir==DIR_EAST?DIR_WEST:DIR_EAST;
        if (AtlasField_Legal(a,away)) { dir=away;walk=TRUE; }
        // The observer gives one beat of attention rather than claiming a
        // berry from an old plan. Stock, appetite and prior bonds remain.
        sForage.actor[i].interest=0;
    }
    if (kind>=PEER_HEARD_CLASH)
        AtlasField_React(b,room || kind==PEER_HEARD_CLASH?FOLLOWER_EMOTION_SURPRISE:FOLLOWER_EMOTION_CURIOUS);
    AtlasIntent_Offer(&b->intent,INTENT_ALERT,dir,walk);
    b->rest=kind==PEER_SEEN?12:24;
    return TRUE;
}

static void ObserveDetached(struct AtlasRoam *pool,struct AtlasTrack *t,int x,int y)
{
    if (!pool->count || pool->count>ATLAS_TRACKS || t<pool->tracks || t>=pool->tracks+pool->count) return;
    unsigned id=t-pool->tracks;
    struct DetachedMind *stored=&sFieldMind[id];
    struct PeerMind m={.cursor=stored->cursor,.ttl=stored->flags>>5,.kind=(stored->flags>>3)&3,
                        .bearing=stored->flags&7};
    if (m.ttl && !--m.ttl) m.kind=PEER_NONE;
    stored->flags=m.bearing|(m.kind<<3)|(m.ttl<<5);
    if ((unsigned)x>=35 || (unsigned)y>=34 || t->layer!=(unsigned)AtlasSwim_Submerged()) return;
    struct AtlasActorSpawnKey key=AtlasRoam_Key(pool,t);
    if (AtlasDuel_Health(&key).hp<=ATLAS_FIELD_INJURY) return;
    struct PeerObserver o={x,y,m.bearing?m.bearing:1+((id+t->turn)&3),t->layer,0};
    if (!m.bearing) m.bearing=o.face;
    unsigned response=SurveyPeers(&m,&o,ATLAS_ACTOR_ROSTER_CAPACITY,t,pool,t->x,t->y,4);
    stored->cursor=m.cursor;stored->flags=m.bearing|(m.kind<<3)|(m.ttl<<5);
    if (response>=PEER_HEARD_CLASH)
    {
        t->mealRest=FALSE; // a fresh clash, not continued postmeal attention
        if (t->wait<60) t->wait=60; // orient for one extra poll; no move, encounter or injury invented
    }
}
