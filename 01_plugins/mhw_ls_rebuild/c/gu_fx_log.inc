#if ML_GU_FX_LOG || ML_GU_SPLASH
/* Hooks GU's native effect spawner for the local hunter.
 *  - remembers GU's own effect requests (handle, group, attachment and terrain data)
 *    so World moves can replay the same stock effects;
 *  - with ML_GU_FX_LOG also logs every stock effect (id, clip, frame).
 * Effects live in separate banks, each with its own handle:
 *   weapon ground effects (ids 0x60-0x7f), the blade trails (0x00-0x09, not used here),
 *   common ground effects (ids 0xc0-0x110 except 0xfd: steps, roll, fade splash, ...), and
 *   idle/breath effects (0xfd, 0x136 ...) that must never be mixed with the others.
 * If a specific effect has not been played yet this session, the most recent request of the
 * same bank is reused with the wanted id; weapon ground effects fall back to GU's heavy
 * common ground dust, so a World move always has something to play. */
static unsigned gu_bank_common(unsigned uid){return uid>=0xc0&&uid<=0x110&&uid!=0xfd;}
static uptr (*gu_fx_original)(void *,void *,u32,u32,void *,uptr);
static unsigned gu_fx_state,gu_fx_count;
/* 0 thrust ground stab, 1 fade splash (big), 2 fade splash, 3 step dust, 4 roll dust,
 * 5/6 left/right footstep, 7 any ground-hit stab, 8 Run-in slash ground whirl,
 * 9 Run-in slash trail (unused), 10 overhead slash ground hit, 11 trip impact (unused),
 * 12 Spirit Blade II step-back ground effect, 13 any weapon-bank, 14 any common-bank */
#define GU_SPLASH_N 15
static const unsigned gu_splash_ids[GU_SPLASH_N]={0x65,0xd3,0xd2,0xd5,0xcb,0xfb,0xfc,0x65,0x6a,0xd,0x64,0xcf,0x104,0,0};
static struct {void *handle; u32 group; unsigned valid; unsigned char request[0x110] __attribute__((aligned(16)));} gu_splash_cap[GU_SPLASH_N];
static void *gu_splash_manager;
static unsigned gu_splash_own; /* set while the mod spawns, so its requests are not saved */
static const float *gu_splash_origin; /* optional fixed spawn point (world-space requests) */
static unsigned gu_req_dumps[3];
static void gu_splash_store(unsigned i,void *handle,u32 group,void *request)
{
    for(unsigned k=0;k<0x110;k+=4)put(gu_splash_cap[i].request,k,word(request,k));
    gu_splash_cap[i].handle=handle;gu_splash_cap[i].group=group;gu_splash_cap[i].valid=1;
}
#if ML_GU_FX_LOG
/* Discovery: where does the game keep the effect-bank handle it passes to the spawner?
 * Logs every field in the hunter, its weapon and the effect manager that holds the handle. */
static void gu_find_handle(void *a,void *handle,unsigned bank)
{
    static unsigned done[2];
    if(done[bank])return;
    done[bank]=1;
    u32 value=(u32)(uptr)handle;
    log_event("fxprobe_handle",bank,value,word(handle,0),word(handle,4));
    void *weapon=(void *)(uptr)word(a,0x23a0);
    void *manager=*(void **)(main_base+0x18509e8);
    unsigned hits=0;
    for(unsigned k=0;k<0x3400&&hits<8;k+=4)
        if(word(a,k)==value){log_event("fxprobe_hfind",bank,0,k,0);++hits;}
    hits=0;
    if(weapon)for(unsigned k=0;k<0x400&&hits<8;k+=4)
        if(word(weapon,k)==value){log_event("fxprobe_hfind",bank,1,k,0);++hits;}
    hits=0;
    if(manager)for(unsigned k=0;k<0x300&&hits<8;k+=4)
        if(word(manager,k)==value){log_event("fxprobe_hfind",bank,2,k,0);++hits;}
}
#endif
static uptr gu_fx_hook(void *a,void *handle,u32 group,u32 uid,void *request,uptr extra)
{
    /* Copy before the native call: it may consume the request. */
    if(!gu_splash_own && a && request && handle && word(a,0x13cc) && uid<0x2000 && local_guild(a) &&
       (uid<0x80?word(a,0x3304):gu_bank_common(uid)?word(a,0x1358):0)==(u32)(uptr)handle){
        /* Only the hunter's own banks: GU also spawns effects for other characters, whose
         * requests use other handles and must never be replayed on this hunter. */
        void *manager=*(void **)(main_base+0x18509e8);
        if(manager!=gu_splash_manager){ /* new area/quest: old handles are stale */
            for(unsigned i=0;i<GU_SPLASH_N;++i)gu_splash_cap[i].valid=0;
            gu_splash_manager=manager;
        }
        unsigned slot=u16(a,MOTION)-0x500;
        for(unsigned i=0;i<13;++i){
            if(uid!=gu_splash_ids[i])continue;
            if(i==0&&slot!=105)continue; /* the thrust's own ground stab */
            if((i==8||i==9)&&slot!=130)continue;
            if(i==10&&slot!=101)continue;
            gu_splash_store(i,handle,group,request);
#if ML_GU_FX_LOG
            {
                unsigned d=i==0?0:i==3?1:i==5?2:3;
                if(d<3&&gu_req_dumps[d]<3){
                    ++gu_req_dumps[d];
                    log_event("fxprobe_reqhdr",uid,i,u16(a,MOTION),word(a,0x3310));
                    for(unsigned k=0;k<0x110;k+=16)
                        log_event("fxprobe_req",word(request,k),word(request,k+4),word(request,k+8),word(request,k+12));
                }
            }
#endif
        }
        if(uid>=0x60&&uid<0x80){
            gu_splash_store(13,handle,group,request);
#if ML_GU_FX_LOG
            gu_find_handle(a,handle,0);
#endif
        }else if(gu_bank_common(uid)){
            gu_splash_store(14,handle,group,request);
#if ML_GU_FX_LOG
            gu_find_handle(a,handle,1);
#endif
        }
    }
    uptr result=gu_fx_original(a,handle,group,uid,request,extra);
#if ML_GU_FX_LOG
    if(a && word(a,0x13cc) && uid<0x2000 && gu_fx_count<700){
        ++gu_fx_count;
        u32 frame=(u32)(int)real(a,FRAME);
        log_event("fxprobe",uid,(group<<16)|u16(a,MOTION),((u32)u16(a,STATE)<<16)|u16(a,ACTION),
                  (frame<<16)|((u32)(uptr)handle&0xffffu));
    }
#endif
    return result;
}
/* Replays a captured GU effect request on the hunter. GU's own request carries the
 * terrain/colour data and attachment, so it is reused as captured. */
/* The game keeps its effect-bank handles in the hunter: common effects at +0x1358, weapon
 * effects at +0x3304 (found with the handle probe). GU always passes group 1. */
static unsigned gu_handle_ok(void *handle)
{
    void *manager=*(void **)(main_base+0x18509e8);
    return handle && manager && word(handle,0)==(u32)(main_base+0x17527f8) &&
           word(handle,4)<word(manager,0x5c);
}
/* Builds the effect request from scratch (attached to the hunter, like GU's own), so a
 * World move never has to wait for GU to play that effect first. */
static unsigned gu_splash_synth(void *a,unsigned uid)
{
    unsigned weapon=uid<0x80;
    if(!a||(!weapon&&!gu_bank_common(uid)))return 0;
    void *handle=(void *)(uptr)word(a,weapon?0x3304:0x1358);
    if(!gu_handle_ok(handle)){
        log_event("gu_synth_fail",uid,(u32)(uptr)handle,handle?word(handle,0):0,handle?word(handle,4):0);
        return 0;
    }
    unsigned char request[0x110] __attribute__((aligned(16)));
    ((void (*)(void *))(main_base+0x40b10))(request);
    unsigned w12=0,w228=weapon?6:0;
    unsigned src=weapon?(gu_splash_cap[13].valid?13:gu_splash_cap[7].valid?7:gu_splash_cap[0].valid?0:15)
                       :(gu_splash_cap[14].valid?14:15);
    if(src<GU_SPLASH_N){ /* carry over GU's latest terrain-related words */
        w12=word(gu_splash_cap[src].request,12);
        w228=word(gu_splash_cap[src].request,228);
    }else if(weapon&&gu_splash_cap[14].valid){
        w12=word(gu_splash_cap[14].request,12);
    }
    /* Words that were identical in every GU request captured so far (scale 1.0, colours,
     * -1 markers, static pointers). init normally sets them; this makes sure. */
    static const unsigned base[][2]={{0,0x01931504u},{16,0x01952510u},{28,2u},{64,0x3f800000u},
        {68,0x3f800000u},{72,0x3f800000u},{80,0xffffffffu},{84,0x04030000u},{92,0x00060003u},
        {104,0xffffffffu},{108,0xffffffffu},{120,0x44610000u},{128,0xff000000u},{136,0x3f000000u},
        {148,0xff000000u},{152,0x3f800000u},{156,0x3f800000u},{164,0x00010000u},{172,0xffffffffu},
        {176,0xffffffffu},{180,0xffffffffu},{184,0xffffffffu},{188,0x3f800000u},{224,0x0073b7e0u},
        {236,0x0073b728u},{252,0x0073b75cu},{268,0x0051d1c8u}};
    for(unsigned k=0;k<sizeof(base)/sizeof(base[0]);++k)put(request,base[k][0],base[k][1]);
    put(request,8,2);put(request,12,w12);
    /* World-space at the hunter's feet. Without a position the effect appears
     * at the middle of the area. */
    put(request,20,1);
    for(unsigned k=0;k<3;++k)set_real(request,32+4*k,gu_splash_origin?gu_splash_origin[k]:real(a,0x40+4*k));
    put(request,44,0);
    put(request,228,w228);put(request,256,w228);
    uptr *vt=*(uptr **)a;
    gu_splash_own=1;
    uptr effect=((uptr (*)(void *,void *,u32,u32,void *,uptr))vt[0x138/4])(a,handle,1,uid,request,word(a,0x3310));
    gu_splash_own=0;
    ((void (*)(void *))(main_base+0x40b50))(request);
    log_event("gu_splash",uid,0x1000|(u32)(effect!=0),u16(a,MOTION),(u32)(real(a,FRAME)*100));
    if(!effect)log_event("gu_synth_zero",uid,(u32)(uptr)handle,word(request,0),word(request,16));
    return effect!=0;
}
static unsigned gu_splash_spawn(void *a,unsigned index,unsigned uid)
{
    if(!a)return 0;
    /* A captured GU request of exactly this effect, still valid for this hunter's bank. */
    unsigned weapon=uid<0x80;
    u32 expected=weapon?word(a,0x3304):gu_bank_common(uid)?word(a,0x1358):0;
    if(*(void **)(main_base+0x18509e8)!=gu_splash_manager)return gu_splash_synth(a,uid);
    if(index>=13||!gu_splash_cap[index].valid||(u32)(uptr)gu_splash_cap[index].handle!=expected){
        /* Not played yet here: reuse the latest request of the same bank (it has
         * this area's terrain colour) with the wanted id. */
        index=weapon?13:14;
        if(!gu_splash_cap[index].valid||(u32)(uptr)gu_splash_cap[index].handle!=expected)
            return gu_splash_synth(a,uid); /* otherwise build the request from scratch */
    }
    unsigned char request[0x110] __attribute__((aligned(16)));
    for(unsigned k=0;k<0x110;k+=4)put(request,k,word(gu_splash_cap[index].request,k));
    if(word(request,20)&1){ /* world-space request: put it at the hunter's feet */
        for(unsigned k=0;k<3;++k)set_real(request,32+4*k,gu_splash_origin?gu_splash_origin[k]:real(a,0x40+4*k));
        put(request,44,0);
    }
    uptr *vt=*(uptr **)a;
    gu_splash_own=1;
    uptr effect=((uptr (*)(void *,void *,u32,u32,void *,uptr))vt[0x138/4])
        (a,gu_splash_cap[index].handle,gu_splash_cap[index].group,uid,request,word(a,0x3310));
    gu_splash_own=0;
    log_event("gu_splash",uid,(u32)(effect!=0)|(word(request,20)<<8),u16(a,MOTION),(u32)(real(a,FRAME)*100));
    return effect!=0;
}
static unsigned gu_splash_play(void *a,unsigned index)
{
    return index<13?gu_splash_spawn(a,index,gu_splash_ids[index]):0;
}
static void gu_fx_log_tick(void *a)
{
    /* Saved GU requests hold data from the area they were played in. The effect
     * manager can survive a quest change, so also drop them after a loading
     * break or an area change. */
    static void *seen_actor;
    static unsigned seen_area,seen_sample;
    if(a!=seen_actor||byte(a,AREA)!=seen_area||sample_sequence-seen_sample>8){
        for(unsigned i=0;i<GU_SPLASH_N;++i)gu_splash_cap[i].valid=0;
        ++world_load_breaks; /* saved sound banks are dropped too */
    }
    seen_actor=a;seen_area=byte(a,AREA);seen_sample=sample_sequence;
#if ML_GU_SPLASH && WORLD_AUDIO_WEAPON
    gu_sfx_settle(a);
#endif
    if(gu_fx_state || !word(a,0x13cc))return;
    gu_fx_state=1;
    uptr *vt=*(uptr **)a;
    uptr fn=vt?vt[0x138/4]:0;
    u32 first=(fn>=main_base&&!(fn&3))?word((void *)fn,0):0;
    if(fn<main_base||fn>=main_base+0x2200000u||(fn&3)||
       !((first&0xffff0000u)==0xe92d0000u||(first&0xffbf0000u)==0xed2d0000u)){
        log_event("fxprobe_refused",(u32)fn,first,0,0);
        return;
    }
    forge_hook_create((void *)fn,(void *)gu_fx_hook,(void **)&gu_fx_original);
    log_event("fxprobe_ready",(u32)fn,(u32)(fn-main_base),first,0);
}
#endif
