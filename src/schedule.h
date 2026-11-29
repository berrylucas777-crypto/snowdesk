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
#include "drift.h"
static void startSnowBreak(double now){
    breakEnd=now+120;playing=dragging=0;building=-1;
    resetDrift(now);
}
static void advanceSchedule(double now){
    if(!sweepDue)sweepDue=now+600;
    if(now>=sweepDue){
        ground.mass=roof.mass=0;
        for(int i=0;i<64;i++)saved[i].mass=0;
        sweepDue=now+600;
    }

    if(breakEnd){
        if(now>=breakEnd){breakEnd=0;breakDue=breakMinutes?now+60*breakMinutes:0;}
    }else if(breakMinutes&&now>=breakDue){
        startSnowBreak(now);
    }
}
