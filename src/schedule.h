// Times are monotonic seconds. Only an explicit interval starts break scheduling.
static const int breakChoices[]={0,15,30,45,60};
static int breakMinutes;
static double breakDue,breakEnd,sweepDue;
static void scheduleBreak(int minutes,double now){
    breakMinutes=0;
    for(int i=1;i<5;i++)if(minutes==breakChoices[i])breakMinutes=minutes;
    breakEnd=0;
    breakDue=breakMinutes?now+60*breakMinutes:0;
}
static void advanceSchedule(double now){
    if(!sweepDue)sweepDue=now+600;
    if(now>=sweepDue){
        ground.mass=roof.mass=0;
        for(int i=0;i<64;i++)saved[i].mass=0;
        sweepDue=now+600;
    }
    if(!breakMinutes)return;
    if(breakEnd){
        if(now>=breakEnd){breakEnd=0;breakDue=now+60*breakMinutes;}
    }else if(now>=breakDue){
        breakEnd=now+120;playing=dragging=0;building=-1;
    }
}
// A snowbank rises for three seconds and reveals a softly shaded snowfield.
static void coverWithSnow(double now){
    float progress=fminf(1,(120-(breakEnd-now))/3.f);
    int center=(int)((1-progress)*(H+30)-30);
    // The undulating edge is only 38 pixels tall. Fill solid rows contiguously.
    for(int y=center+20<0?0:center+20;y<H;y++){
        unsigned shade=(unsigned)(12.f*(H-y)/H);
        uint32_t color=0xff000000u|((221+shade)<<16)|((233+shade)<<8)|(241+shade);
        for(int x=0;x<W;x++)pixels[y*W+x]=color;
    }
    if(center+20>0){
        for(int x=0;x<W;x++){
            int top=center+(int)(12*sinf(x*.011f)+7*cosf(x*.022f));
            for(int y=top<0?0:top;y<center+20&&y<H;y++)pixels[y*W+x]=0xffe9f3f9;
        }
    }
    for(int i=0;i<count;i+=3){
        Flake f=flakes[i];snowCrystal(f.x,f.y,4+f.r,ticks*.18f+f.phase,.94f);
    }
}
