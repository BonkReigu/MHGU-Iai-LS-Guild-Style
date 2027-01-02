/* World cFinishStepJump copies ActionParam4[0] (runtime 0x9f0):
 * vector +0x10, gravity +0x20, time rate +0x24. cFinishAirAttack
 * applies ActionParam4[1] at source trigger bit4, frame30 (runtime0xa20).
 * File offsets1476..1512 are retained in world_physics_source.json.
 * GU velocities use simulation frames; the native floor solver owns position.
 */
static NativeCall world_original_floor;
static unsigned world_air_owned,world_air_actor,world_air_epoch,world_down_applied;
static unsigned world_floor_depth,world_saved_mode,world_saved_tag;
/* Last position with floor underfoot during a World move, for ledges. */
static struct { unsigned actor,area; float x,y,z,floor; } world_footing;
static void world_footing_save(void *a)
{
    float y=real(a,0x44),floor=real(a,0x10f0);
    if(!(y-floor<=31.f&&floor-y<=31.f))return;
    world_footing.actor=(u32)(uptr)a;world_footing.area=byte(a,AREA);
    world_footing.x=real(a,0x40);world_footing.y=y;
    world_footing.z=real(a,0x48);world_footing.floor=floor;
}
/* GU wants to start an ordinary fall during a World move, which would cancel
 * it. Step down small drops; at a higher ledge stay on the edge. */
static unsigned world_ledge_hold(void *a)
{
    float y=real(a,0x44),floor=real(a,0x10f0),drop=y-floor;
    if(drop>0&&drop<=120){
        set_real(a,0x44,floor);
    }else if(drop>120&&world_footing.actor==(u32)(uptr)a&&world_footing.area==byte(a,AREA)){
        float dx=real(a,0x40)-world_footing.x,dz=real(a,0x48)-world_footing.z;
        if(dx*dx+dz*dz>200.f*200.f)return 0; /* stale position: never teleport */
        set_real(a,0x40,world_footing.x);set_real(a,0x48,world_footing.z);
        set_real(a,0x44,world_footing.y);set_real(a,0x10f0,world_footing.floor);
    }else return 0;
    set_real(a,0x1014,0);
    *(unsigned char *)((uptr)a+0x2505)=0;
    return 1;
}
static float world_saved_gravity;
static float world_rise_dx,world_rise_dz,world_rise_hold;
static unsigned world_air_sample;
static unsigned world_air_owner(void *a)
{
    return world_air_owned&&world_air_actor==(u32)(uptr)a&&world_air_epoch==byte(a,AREA);
}
static void world_zero_velocity(void *a)
{
    for(unsigned i=0;i<3;++i){put(a,0x1010+4*i,0);put(a,0x1020+4*i,0);}
}
static float world_sin(unsigned angle)
{
    int n=(int)(angle&65535u);if(n>32768)n-=65536;
    if(n>16384)n=32768-n;else if(n<-16384)n=-32768-n;
    float x=(float)n*(3.14159265358979323846f/32768.0f),t=x*x;
    return x*(1+t*(-1.0f/6+t*(1.0f/120+t*(-1.0f/5040+t*(1.0f/362880-t/39916800)))));
}
/* Rear Fade Slash -> Spirit Step. Capture the actual retreat at the branch,
 * including an early cancel or terrain limiting the hunter's movement. */
static struct {
    void *actor;
    unsigned area, phase, motion;
    float x, z, dir_x, dir_z, scale, last_frame;
} fade_step;
static void world_fade_bind(void *a,unsigned source,unsigned next_motion)
{
    if(source==103){
        unsigned yaw=u16(a,HEADING);
        fade_step.actor=a;fade_step.area=byte(a,AREA);fade_step.phase=1;
        fade_step.motion=next_motion;
        fade_step.x=real(a,0x40);fade_step.z=real(a,0x48);
        fade_step.dir_x=world_sin(yaw);fade_step.dir_z=world_sin(yaw+16384u);
        return;
    }
    if(source==110 && fade_step.phase==1 && fade_step.actor==a &&
       fade_step.area==byte(a,AREA) && u16(a,MOTION)==fade_step.motion){
        float retreat=(fade_step.x-real(a,0x40))*fade_step.dir_x+
                      (fade_step.z-real(a,0x48))*fade_step.dir_z;
        if(retreat<0.f)retreat=0.f;
        /* Clip 110 advances 179.745 on its forward axis. The stock
         * spirit-step handler adds a further 100 units over the lunge. */
        fade_step.scale=retreat*0.56f/(179.745f+100.f);
        fade_step.phase=2;fade_step.motion=next_motion;fade_step.last_frame=-1.f;
        return;
    }
    if(fade_step.actor==a)fade_step.phase=0;
}
static void world_fade_step_floor(void *a)
{
    if(fade_step.phase!=2 || fade_step.actor!=a)return;
    if(fade_step.area!=byte(a,AREA) || fade_step.motion!=u16(a,MOTION) ||
       u16(a,STATE)!=16 || !local_guild(a)){fade_step.phase=0;return;}
    float frame=real(a,FRAME);
    if(frame==fade_step.last_frame)return;
    fade_step.last_frame=frame;
    /* 1000/1008 are the native solver's previous X/Z. Adjust just the
     * forward movement proposed for this tick, before terrain resolution. */
    unsigned yaw=u16(a,HEADING);
    float dx=world_sin(yaw),dz=world_sin(yaw+16384u);
    float x=real(a,0x40),z=real(a,0x48);
    float forward=(x-real(a,0x1000))*dx+(z-real(a,0x1008))*dz;
    float correction=forward*(fade_step.scale-1.f);
    set_real(a,0x40,x+correction*dx);set_real(a,0x48,z+correction*dz);
}
static void world_physics_end(void *a)
{
    if(!world_air_owned)return;
    if(world_air_owner(a)){
        unsigned airborne=real(a,0x44)>real(a,0x10f0)+1;
        *(unsigned char *)((uptr)a+0x2505)=airborne?2:world_saved_mode;
        *(unsigned char *)((uptr)a+0x2ed3)=airborne?1:world_saved_tag;
        if(!airborne)world_zero_velocity(a);
        set_real(a,0x1024,airborne&&world_saved_gravity>=0?-.2272727f:world_saved_gravity);
    }
    world_air_owned=world_down_applied=0;
}
static void world_physics_begin(void *a,unsigned move,unsigned magnitude)
{
    if(move<W_RISE||move>W_DOWN){world_physics_end(a);return;}
    if(!world_air_owner(a)){
        world_air_owned=1;world_air_actor=(u32)(uptr)a;world_air_epoch=byte(a,AREA);
        world_saved_mode=byte(a,0x2505);world_saved_tag=byte(a,0x2ed3);
        world_saved_gravity=real(a,0x1024);
    }
    *(unsigned char *)((uptr)a+0x2505)=2;
    *(unsigned char *)((uptr)a+0x2ed3)=1;
    if(move==W_RISE){
        world_zero_velocity(a);
        /* Two live World runs: 16 updates at 0.02, ending at F0.32.
         * This timer begins at GU motion bind, after the hit request. */
        world_rise_hold=16.0f/60.0f;world_air_sample=sample_sequence;
        set_real(a,0x1010,world_rise_dx/60);set_real(a,0x1018,world_rise_dz/60);
    }else if(move==W_AIR){
        set_real(a,0x1014,1050.0f*1.3f/60.0f);
        set_real(a,0x1024,-1250.0f*1.3f*1.3f/3600.0f);
        float forward=magnitude>=50?200.0f*1.3f/60.0f:0;
        set_real(a,0x1010,world_sin(world.heading)*forward);
        set_real(a,0x1018,world_sin(world.heading+16384u)*forward);
        world_down_applied=0;
    }
}
static void world_physics_tick(void *a)
{
    if(!world_air_owner(a)||!world.move||!world_bound||u16(a,MOTION)!=0x500+world.slot||
       world.actor!=(u32)(uptr)a||world.epoch!=byte(a,AREA))return;
    *(unsigned char *)((uptr)a+0x2505)=2;
    *(unsigned char *)((uptr)a+0x2ed3)=1;
    if(world.move==W_RISE){
        if(world_air_sample!=sample_sequence){
            world_air_sample=sample_sequence;float dt=real(a,0x1c)/60;
            if(dt>0&&dt<.5f)world_rise_hold-=dt;
        }
        float speed=world_rise_hold>0.00001f?.02f:1;
        /* GU recalculates remaining blend from 10f4 / playback rate (53a0f8).
         * Keep interpolation in simulation frames during the 0.02x start. */
        if(real(a,0x4f4)>0)set_real(a,0x10f4,world_entry_blend*speed);
        set_real(a,0x50c,speed);set_real(a,0x14b0,speed);
    }
    if(world.move!=W_DOWN||real(a,FRAME)<30)return;
    unsigned initial=!world_down_applied;
    if(initial||(real(a,0x44)>real(a,0x10f0)+1&&real(a,0x1024)>=0)){
        /* Zeroed gravity can strand this private action above the native floor.
         * Restore only the owned airborne dive, retaining existing fall speed. */
        if(initial){put(a,0x1010,0);put(a,0x1018,0);world_down_applied=1;}
        if(initial||real(a,0x1014)>=0)set_real(a,0x1014,-3000.0f*1.5f/60.0f);
        set_real(a,0x1024,-1200.0f*1.5f*1.5f/3600.0f);
        log_event(initial?"world_dive":"world_dive_resume",(u32)(uptr)a,(u32)real(a,FRAME),word(a,0x44),word(a,0x10f0));
    }
}
static void sip_floor(void *a);
/* Running sheathe. GU keeps the full run speed from the first frame of the
 * sheathing clip. Ease the hunter's own movement back up instead: scale this
 * tick's proposed horizontal displacement, exactly as the fade-step
 * correction above does (1000/1008 = native previous X/Z, 40/48 = proposed).
 * Tune with the three values below. Animation, input and facing are untouched. */
#define RUN_SHEATH_START_SPEED 0.35f /* fraction of run speed right after sheathing */
#define RUN_SHEATH_HOLD_FRAME  14.f  /* stay at that speed until this clip frame */
#define RUN_SHEATH_FULL_FRAME  64.f  /* back to full run speed by this clip frame */
static float run_sheath_last_frame=-1.f;
static void run_sheath_floor(void *a)
{
    if(!local_guild(a)||!run_sheath_active(a)||u16(a,MOTION)!=0x500+RUN_SHEATH_BODY){
        run_sheath_last_frame=-1.f;return;
    }
    float frame=real(a,FRAME);
    if(frame==run_sheath_last_frame)return;
    run_sheath_last_frame=frame;
    float scale=1.f;
    if(frame<=RUN_SHEATH_HOLD_FRAME)scale=RUN_SHEATH_START_SPEED;
    else if(frame<RUN_SHEATH_FULL_FRAME){
        float t=(frame-RUN_SHEATH_HOLD_FRAME)/(RUN_SHEATH_FULL_FRAME-RUN_SHEATH_HOLD_FRAME);
        t=t*t*(3.f-2.f*t);
        scale=RUN_SHEATH_START_SPEED+(1.f-RUN_SHEATH_START_SPEED)*t;
    }
    if(scale>=1.f)return;
    float x=real(a,0x40),z=real(a,0x48);
    float dx=x-real(a,0x1000),dz=z-real(a,0x1008);
    /* Ignore teleports and other large jumps; only scale ordinary movement. */
    if(dx*dx+dz*dz>200.f*200.f)return;
    set_real(a,0x40,x+dx*(scale-1.f));set_real(a,0x48,z+dz*(scale-1.f));
}
static u32 world_floor(void *a,u32 b,u32 c,u32 d)
{
    if(a)sip_floor(a);
    if(a)run_sheath_floor(a);
    world_fade_step_floor(a);
    unsigned owned=local_guild(a)&&world.actor==(u32)(uptr)a&&world.move&&
        world.epoch==byte(a,AREA)&&(world_air_owner(a)||world.move==W_FORESIGHT);
    /* Footing is saved only after GU's floor query: before it, X/Z may already
     * be past a ledge. It is kept outside moves too, to cover a first frame. */
    unsigned local=local_guild(a)&&world.actor==(u32)(uptr)a&&world.epoch==byte(a,AREA);
    if(!owned){
        if(!local)return world_original_floor(a,b,c,d);
        if(world.move)++world_floor_depth;
        u32 held=world_original_floor(a,b,c,d);
        if(world.move)--world_floor_depth;
        world_footing_save(a);return held;
    }
    world_physics_tick(a);++world_floor_depth;
    u32 result=world_original_floor(a,b,c,d);
    --world_floor_depth;
    if(!world_air_owner(a))world_footing_save(a);
    return result;
}
