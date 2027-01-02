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
static unsigned gu_sfx_breaks; /* loading breaks when the banks were saved */

enum { G_STEP,G_PLANT,G_LAND,G_FADE,G_PRE,G_SWING };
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
static unsigned gu_is_step(unsigned bank){return gu_path_starts(bank,"sound\\se\\pl\\fs\\");}

static void gu_sfx_capture(void *voice)
{
    void *a=(void *)(uptr)world_audio_live_actor;
    if(!a)return;
    if(gu_sfx_actor!=world_audio_live_actor||gu_sfx_area!=world_audio_live_epoch||
       gu_sfx_breaks!=world_load_breaks){
        gu_step.bank=gu_plant.bank=gu_land.bank=gu_weapon=0;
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
static unsigned gu_cue_source; /* clip whose cues are running; 0 between moves */
/* Runs every update: forget the clip's cues once the move is over. */
static void gu_sfx_settle(void *a)
{
    (void)a;
    if(!world.move)gu_cue_source=0;
}
static void gu_sfx_tick(void *a)
{
    static float previous;
    float frame=real(a,FRAME);
    if(gu_cue_source!=world.source||frame<previous){
        gu_cue_source=world.source;previous=world_entry_start-.5f;
    }
    unsigned current=gu_sfx_current();
    for(unsigned i=0;i<GU_CUE_COUNT;++i)
        if(gu_cues[i].source==gu_cue_source&&previous<gu_cues[i].frame&&frame>=gu_cues[i].frame){
            if(current)gu_sfx_play(a,gu_cues[i].kind);
        }
    previous=frame;
}
