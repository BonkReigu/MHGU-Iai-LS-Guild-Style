/* Debug only (ML_GU_FX_LOG=1): logs each sound voice that starts near the local
 * hunter, so GU's own footstep and swing sounds can be identified.
 *   sfxbank:  bank pointer, type offset
 *   sfxname:  bank pointer, 12 characters of the bank path per line
 *   sfxprobe: row, (motion<<16)|World source, (frame<<16)|(World move<<8)|owned, bank
 * "owned" is 1 when the voice's object is the hunter. */
static unsigned gu_is_cloth(unsigned bank); /* gu_sfx.inc */
static void gu_sfx_probe(void *voice)
{
    static unsigned seen[128],banks[48],bank_count,lines;
    void *a=(void *)(uptr)world_audio_live_actor,*manager=*(void **)(main_base+0x2126d8c);
    uptr first=(uptr)manager+64,at=(uptr)voice;
    if(!a||!manager||lines>=2000||at<first||(at-first)%2784||(at-first)/2784>=128)return;
    unsigned slot=(at-first)/2784,serial=word(voice,52),bank=word(voice,12),row=word(voice,16);
    /* Follow armor voices over their life, to see whether the mod's rustle is
     * turned down or cut off early compared with GU's own:
     *   sfxlife: row, (voice serial<<16)|updates, dry gain, owner */
    static unsigned life_serial[128],life_age[128],life_lines;
    if(gu_is_cloth(bank)&&life_lines<1500){
        if(life_serial[slot]!=serial+1u){life_serial[slot]=serial+1u;life_age[slot]=0;}
        unsigned age=++life_age[slot];
        if(age==2||age==6||age==12||age==24||age==48){
            ++life_lines;
            log_event("sfxlife",row,(serial<<16)|age,word(voice,0x78),word(voice,0x14));
        }
    }
    if(!bank||seen[slot]==serial+1u)return;
    float d2=0;
    for(unsigned k=0;k<3;++k){float d=real(voice,64+4*k)-real(a,0x40+4*k);d2+=d*d;}
    if(!(d2<1000.f*1000.f))return;
    seen[slot]=serial+1u;++lines;
    unsigned i=0;while(i<bank_count&&banks[i]!=bank)++i;
    if(i==bank_count&&bank_count<48){
        banks[bank_count++]=bank;
        /* Type offset first: 1794210 is the request type the World bank uses.
         * Other types are listed too, without reading a name from them. */
        u32 type=word((void *)(uptr)bank,0)-(u32)main_base;
        log_event("sfxbank",bank,type,0,0);
        if(type==0x1794210){
            const char *path=(const char *)(uptr)bank+8;
            unsigned n=0;
            while(n<64&&path[n])++n;
            for(unsigned at_=0;at_<n;at_+=12){
                unsigned t[3]={0};
                for(unsigned k=0;k<12&&at_+k<n;++k)t[k/4]|=(unsigned)(unsigned char)path[at_+k]<<(8*(k%4));
                log_event("sfxname",bank,t[0],t[1],t[2]);
            }
        }
    }
    /* Armor voices: dry and send gain (float bits) and owner, to compare GU's
     * own rustle with the one the mod starts. */
    if(gu_is_cloth(bank))log_event("sfxgain",row,word(voice,0x78),word(voice,0x8c),word(voice,0x14));
    log_event("sfxprobe",row,((u32)u16(a,MOTION)<<16)|(world.move?world.source:0),
              ((u32)(int)real(a,FRAME)<<16)|((u32)world.move<<8)|(word(voice,20)==world_audio_live_actor),bank);
}
