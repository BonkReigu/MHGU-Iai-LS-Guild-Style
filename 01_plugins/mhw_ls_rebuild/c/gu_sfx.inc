/* GU footsteps and Long Sword swings for the World moves (Guild Style profile).
 * GU's own sound banks are remembered as the hunter uses them:
 *   step:   the latest running footstep (bank and row follow the ground surface)
 *   plant:  the latest footstep of a GU attack
 *   land:   the landing footstep of a backward fade slash
 *   weapon: the equipped Long Sword's own sound bank
 * These are layered on the World sounds, which always play. GU's footsteps are
 * added once a run step has been heard, swings once a weapon sound has. */
typedef struct {unsigned bank,row;} GuSound;
static GuSound gu_step,gu_plant,gu_land;
static unsigned gu_weapon,gu_sfx_actor,gu_sfx_area;
static GuSound gu_cloth[3]; /* the worn armor's rustle while running */
static unsigned gu_cloth_heard[3];
static GuSound gu_clank; /* the heavier armor sound GU plays partway through an attack */
/* Volume of the mod's own armor sounds: 1 is GU's level. GU's own are not touched. */
#define GU_ARMOR_VOLUME 2.0f
/* Clip frames before the same layer may play again. A new start cuts off the one
 * still playing, so closer cues are skipped. */
#define GU_ARMOR_GAP 15.f
static unsigned gu_armor_owner[4]; /* one voice owner per layer: 3 rustle, 1 heavy */
static unsigned gu_sfx_breaks; /* loading breaks when the banks were saved */

enum { G_STEP,G_PLANT,G_LAND,G_FADE,G_PRE,G_SWING,G_CLOTH,G_SETTLE,G_CLANK };
typedef struct {unsigned short source,frame,kind;} GuCue;
/* Swings sit 2-3 frames before each clip's hit event. */
static const GuCue gu_cues[]={
    /* Foresight Slash: dodge swing and landing, then the counter (hit 70) with the
     * single swing of the upward slash that follows a thrust, led ahead of the hit */
    {140,6,G_PRE},{140,20,G_LAND},{140,66,G_PLANT},{140,60,G_SWING},
    /* Spirit Thrust: silent back-step, two run steps (same frames as their dust),
     * then the thrust (hit 84) */
    {170,47,G_STEP},{170,71,G_STEP},
    {170,81,G_PRE},{170,82,G_SWING},{170,92,G_PLANT},
    /* Thrust links */
    {357,18,G_PLANT},{363,24,G_PLANT},{364,24,G_PLANT},{367,24,G_PLANT},
    /* Helm Breaker touch-down (hit 3) */
    {174,1,G_SWING},{174,2,G_PLANT},
    /* Special Sheathe */
    {306,21,G_PLANT},
    /* Iai Slash (hits 13 and 33) */
    {307,5,G_STEP},{307,10,G_PRE},{307,11,G_SWING},{307,24,G_STEP},{307,30,G_PRE},{307,31,G_SWING},
    /* Iai Spirit Slash (hit 17): one swing, the fade slash's */
    {308,9,G_PLANT},{308,9,G_FADE},{309,9,G_PLANT},{309,9,G_FADE},
    {310,9,G_PLANT},{310,9,G_FADE},{311,9,G_PLANT},{311,9,G_FADE},
    /* Armor rustle (foley) as the body moves */
    {140,60,G_CLOTH},{170,24,G_CLOTH},{170,82,G_CLOTH},
    {357,18,G_CLOTH},{363,24,G_CLOTH},{364,24,G_CLOTH},{367,24,G_CLOTH},
    {174,2,G_CLOTH},{306,21,G_CLOTH},{307,10,G_CLOTH},{307,30,G_CLOTH},
    {308,15,G_CLOTH},{309,15,G_CLOTH},{310,15,G_CLOTH},{311,15,G_CLOTH},
    /* ...and with each dodge, landing and step, as GU does */
    {140,6,G_CLOTH},{140,20,G_CLOTH},{170,47,G_CLOTH},{170,71,G_CLOTH},{307,5,G_CLOTH},{307,24,G_CLOTH},
    {308,4,G_CLOTH},{309,4,G_CLOTH},{310,4,G_CLOTH},{311,4,G_CLOTH},
    /* Heavier armor sound as the body recovers, about 25 frames after the swing */
    {140,85,G_CLANK},{170,108,G_CLANK},{174,26,G_CLANK},{306,34,G_CLANK},{307,56,G_CLANK},
    {308,40,G_CLANK},{309,40,G_CLANK},{310,40,G_CLANK},{311,40,G_CLANK},
    /* End sounds, while the clip is still playing: moves usually hand back to
     * GU well before the clip's last frame. */
    {140,145,G_SETTLE},{170,105,G_SETTLE},{174,90,G_SETTLE},{307,100,G_SETTLE},
    {308,135,G_SETTLE},{309,135,G_SETTLE},{310,135,G_SETTLE},{311,135,G_SETTLE},
};
#define GU_CUE_COUNT (sizeof(gu_cues)/sizeof(gu_cues[0]))

static unsigned gu_path_starts(unsigned bank,const char *prefix)
{
    if(!bank||word((void *)(uptr)bank,0)!=(u32)(main_base+0x1794210))return 0;
    const char *path=(const char *)(uptr)bank+8;
    while(*prefix)if(*path++!=*prefix++)return 0;
    return 1;
}
/* The Long Sword bank is named by number; "com" and "world" are not it. */
static unsigned gu_is_weapon(unsigned bank)
{
    if(!gu_path_starts(bank,"sound\\se\\pl\\wp\\swo\\"))return 0;
    char first=((const char *)(uptr)bank+8)[19];
    return first>='0'&&first<='9';
}
static unsigned gu_is_cloth(unsigned bank){return gu_path_starts(bank,"sound\\se\\pl\\arm\\");}
static unsigned gu_is_step(unsigned bank){return gu_path_starts(bank,"sound\\se\\pl\\fs\\");}

static void gu_sfx_boost(void *voice)
{
    static struct {unsigned serial;float base,set;} loud[128];
    void *manager=*(void **)(main_base+0x2126d8c);
    uptr owner=word(voice,0x14),first=(uptr)manager+64,at=(uptr)voice;
    if(owner<(uptr)gu_armor_owner||owner>=(uptr)(gu_armor_owner+4))return;
    if(!manager||at<first||(at-first)%2784||(at-first)/2784>=128)return;
    unsigned slot=(at-first)/2784,serial=word(voice,52)+1u;
    float now=real(voice,0x78);
    /* A new voice, or the game changed the volume: that value is the new base. */
    if(loud[slot].serial!=serial||now!=loud[slot].set){loud[slot].serial=serial;loud[slot].base=now;}
    loud[slot].set=loud[slot].base*GU_ARMOR_VOLUME;
    set_real(voice,0x78,loud[slot].set);
}
static void gu_sfx_capture(void *voice)
{
    gu_sfx_boost(voice);
    void *a=(void *)(uptr)world_audio_live_actor;
    if(!a)return;
    if(gu_sfx_actor!=world_audio_live_actor||gu_sfx_area!=world_audio_live_epoch||
       gu_sfx_breaks!=world_load_breaks){
        gu_step.bank=gu_plant.bank=gu_land.bank=gu_weapon=0;
        gu_cloth[0].bank=gu_cloth[1].bank=gu_cloth[2].bank=gu_clank.bank=0;
        gu_sfx_actor=world_audio_live_actor;gu_sfx_area=world_audio_live_epoch;
        gu_sfx_breaks=world_load_breaks;
    }
    /* This runs every frame a voice plays: judge each voice only when it starts,
     * or a step still ringing would be refiled under the next action. */
    static unsigned seen[128];
    void *manager=*(void **)(main_base+0x2126d8c);
    uptr first=(uptr)manager+64,at=(uptr)voice;
    if(!manager||at<first||(at-first)%2784||(at-first)/2784>=128)return;
    unsigned slot=(at-first)/2784,serial=word(voice,52);
    if(seen[slot]==serial+1u)return;
    seen[slot]=serial+1u;
    if(world.move)return;
    unsigned bank=word(voice,12),row=word(voice,16),motion=u16(a,MOTION);
    unsigned running=motion==3||motion==4||motion==0x503||motion==0x504;
    if(gu_is_cloth(bank)){
        /* Another object plays these, so take only ones right at the hunter. */
        float d2=0;
        for(unsigned k=0;k<3;++k){float d=real(voice,64+4*k)-real(a,0x40+4*k);d2+=d*d;}
        if(running&&d2<250.f*250.f){
            /* Keep the three layers heard most recently (some sets have three):
             * this bank's slot, else an empty one, else the oldest. */
            unsigned i=0;
            while(i<3&&gu_cloth[i].bank!=bank)++i;
            if(i==3)for(i=0;i<3&&gu_cloth[i].bank;++i){}
            if(i==3){
                i=0;
                for(unsigned k=1;k<3;++k)if(gu_cloth_heard[k]<gu_cloth_heard[i])i=k;
            }
            gu_cloth[i]=(GuSound){bank,row};gu_cloth_heard[i]=sample_sequence;
        }else if(gu_cloth[0].bank&&u16(a,STATE)==16&&d2<250.f*250.f){ /* rustle known first */
            /* An armor sound in an attack that is not part of the running rustle. */
            unsigned i=0;
            while(i<3&&gu_cloth[i].bank!=bank)++i;
            if(i==3)gu_clank=(GuSound){bank,row};
        }
        return;
    }
    if(word(voice,20)!=world_audio_live_actor)return; /* the hunter's own sounds only */
    if(gu_is_weapon(bank))gu_weapon=bank;
    else if(gu_is_step(bank)){
        if(motion==0x567)gu_land=(GuSound){bank,row};
        else if(u16(a,STATE)==16)gu_plant=(GuSound){bank,row};
        else if(motion==3||motion==4||motion==0x503||motion==0x504)gu_step=(GuSound){bank,row};
    }
}
static unsigned gu_sfx_current(void)
{
    return gu_sfx_actor==world_audio_live_actor&&gu_sfx_area==world_audio_live_epoch&&
           gu_sfx_breaks==world_load_breaks;
}
static void gu_sfx_emit(void *a,GuSound s,unsigned kind)
{
    void *sm=*(void **)(main_base+0x1896f5c);
    /* No check against the bank's entry count: footstep numbers follow the surface
     * (10-14 on stone, 281-282 on grille) and GU itself has just played this one. */
    if(!sm)return;
    float point[3]={real(a,0x40),real(a,0x44),real(a,0x48)};
    ((void (*)(void *,u32,void *,u32,void *,const float *,void *))(main_base+0x4ee980))
        (sm,byte(a,0x111a)?13:12,(void *)(uptr)s.bank,s.row,a,point,a);
    log_event("gu_sfx",kind,s.row,word((void *)(uptr)s.bank,0x68),(u32)real(a,FRAME));
}
static void gu_sfx_play(void *a,unsigned kind)
{
    /* Weapon bank rows seen on GU attacks; 7 is the backward fade slash's swing. */
    static const unsigned rows[]={0,0,0,7,4,1};
    GuSound s={gu_weapon,rows[kind]};
    unsigned foot=kind==G_STEP||kind==G_PLANT||kind==G_LAND;
    if(foot?!gu_is_step(gu_step.bank):!gu_is_weapon(gu_weapon))return;
    if(kind==G_STEP)s=gu_step;
    else if(kind==G_PLANT||kind==G_LAND){ /* same ground surface as the last run step */
        s=gu_plant.bank==gu_step.bank?gu_plant:gu_step;
        if(kind==G_LAND&&gu_land.bank==gu_step.bank)s=gu_land;
    }
    gu_sfx_emit(a,s,kind);
}
static void gu_sfx_armor(void *a,GuSound s,unsigned layer)
{
    /* Not gu_sfx_emit: armor rows started that way could not be heard. Use the
     * queue the Iai impact sounds use. */
    static struct {unsigned source;float frame;} last[4];
    void *manager=*(void **)(main_base+0x1896f38);
    if(!manager||!gu_is_cloth(s.bank))return;
    float frame=real(a,FRAME),since=frame-last[layer].frame;
    if(world.move&&last[layer].source==world.source&&since>=0&&since<GU_ARMOR_GAP)return;
    last[layer].source=world.move?world.source:0;last[layer].frame=frame;
    float pos[5]={real(a,0x40),real(a,0x44),real(a,0x48),0,0};
    typedef uptr (*Queue)(void *,void *,unsigned,uptr,const float *,int,int,int,uptr,uptr,int);
    ((Queue)(main_base+0xbf07c4))(manager,(void *)(uptr)s.bank,s.row,
                                  (uptr)&gu_armor_owner[layer],pos,0,1,1,0,0,0);
    log_event("gu_sfx",layer==3?G_CLANK:G_CLOTH,s.row,layer,(u32)frame);
}
static void gu_sfx_rustle(void *a)
{
    if(!gu_sfx_current())return;
    unsigned newest=0;
    for(unsigned i=0;i<3;++i)
        if(gu_cloth[i].bank&&gu_cloth_heard[i]>newest)newest=gu_cloth_heard[i];
    for(unsigned i=0;i<3;++i){
        /* A layer not heard lately belongs to armor that was taken off. */
        if(!gu_cloth[i].bank||newest-gu_cloth_heard[i]>600)continue;
        gu_sfx_armor(a,gu_cloth[i],i);
    }
}
static unsigned gu_cue_source; /* clip whose cues are running; 0 between moves */
static unsigned gu_end_played; /* this clip already played its end sounds */
/* Runs every update: end sounds for a move left before its end cue. GU often
 * stays in the attack state while recovering, so only rolls (own sound) are
 * skipped. */
static void gu_sfx_settle(void *a)
{
    static unsigned was_moving;
    if(world.move){was_moving=1;return;}
    gu_cue_source=0;
    if(!was_moving)return;
    was_moving=0;
    if(!gu_end_played&&u16(a,STATE)!=1)gu_sfx_rustle(a);
    gu_end_played=0;
}
static void gu_sfx_tick(void *a)
{
    static float previous;
    float frame=real(a,FRAME);
    if(gu_cue_source!=world.source||frame<previous){
        gu_cue_source=world.source;previous=world_entry_start-.5f;
        gu_end_played=0;
        /* Rustle as Foresight, Spirit Thrust or Special Sheathe begins. */
        if(world.source==140||world.source==170||world.source==306){
            gu_sfx_rustle(a);
        }
    }
    unsigned current=gu_sfx_current();
    for(unsigned i=0;i<GU_CUE_COUNT;++i)
        if(gu_cues[i].source==gu_cue_source&&previous<gu_cues[i].frame&&frame>=gu_cues[i].frame){
            if(gu_cues[i].kind==G_CLOTH)gu_sfx_rustle(a);
            else if(gu_cues[i].kind==G_SETTLE){gu_sfx_rustle(a);gu_end_played=1;}
            else if(gu_cues[i].kind==G_CLANK){if(current)gu_sfx_armor(a,gu_clank,3);}
            else if(current)gu_sfx_play(a,gu_cues[i].kind);
        }
    previous=frame;
}
