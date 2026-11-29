// Each column stores deposited height. Neighboring columns share excess snow
// above the angle of repose. The visible foreground lip also has a damped spring.
enum { DriftCells=80, StormFlakes=440, LooseGrains=640 };
typedef struct {float h,bend,speed;} DriftCell;
typedef struct {float x,y,vx,vy,r;} Grain;
static DriftCell bank[DriftCells];
static Grain storm[StormFlakes],loose[LooseGrains];
static unsigned grainIndex;
static float gesture,previousX;
static int haveX;
static double simulationTime;
static int column(float x){
    return (int)fminf(DriftCells-1,fmaxf(0,x*DriftCells/fmaxf(W,1)));
}
static void resetFlake(Grain *g,int initial){
    g->x=random01()*W;g->r=.8f+2.8f*random01();
    g->y=initial?random01()*H:-g->r-random01()*15;
    g->vy=(.22f+.12f*g->r)*H;g->vx=(random01()-.4f)*35;
}
static void resetDrift(double now){
    memset(bank,0,sizeof(bank));memset(loose,0,sizeof(loose));
    for(int i=0;i<StormFlakes;i++)resetFlake(storm+i,1);
    simulationTime=now;haveX=0;gesture=0;
}
static void swipeSnow(float distance){gesture=fmaxf(-150,fminf(150,gesture+distance));}
static float frontY(int i){
    float cap=fminf(H,bank[i].h);
    return H-cap*(.23f+.036f*sinf(i*.128f)) +bank[i].bend;
}
static void dislodge(float x,float dx){
    if(fabsf(dx)<1)return;
    int center=column(x),direction=dx>0?1:-1;
    for(int i=center-7;i<=center+7;i++){
        if(i<0||i>=DriftCells)continue;
        float weight=1-abs(i-center)/8.f;
        bank[i].speed+=dx*weight*(i-center)*.7f;
        int neighbor=i+direction;
        if(neighbor>=0&&neighbor<DriftCells){
            float spill=fminf(bank[i].h*.04f,fabsf(dx)*weight*.12f);
            bank[i].h-=spill;bank[neighbor].h+=spill;
        }
    }
    int n=(int)fminf(44,fabsf(dx)*.85f);
    for(int j=0;j<n;j++){
        float px=x+(random01()-.5f)*78;
        float lip=frontY(column(px));
        loose[grainIndex++%LooseGrains]=(Grain){px,lip-2,dx*3+(random01()-.5f)*80,-22-random01()*70,1+random01()*3};
    }
}
static void evolveDrift(float dt){
    // A dense storm represents many flakes per visible particle.
    for(int i=0;i<StormFlakes;i++){
        Grain *g=storm+i;g->y+=g->vy*dt;g->x+=g->vx*dt;
        if(g->x<0)g->x+=W;if(g->x>=W)g->x-=W;
        int k=column(g->x);
        if(g->y>=fmaxf(0,H-bank[k].h)){
            float volume=H*(.002f+.004f*g->r)/fmaxf(1,StormFlakes/(float)DriftCells);
            bank[k].h=fminf(H+32,bank[k].h+volume);
            resetFlake(g,0);
        }
    }
    for(int i=0;i<DriftCells;i++){
        // Fine powder settles between visible flakes, including sheltered columns.
        bank[i].h=fminf(H+32,bank[i].h+H*.055f*dt);
        bank[i].speed+=(-68*bank[i].bend-7.5f*bank[i].speed)*dt;
        bank[i].bend+=bank[i].speed*dt;
        if(i+1<DriftCells){
            float diff=bank[i].h-bank[i+1].h;
            float flow=copysignf(fmaxf(0,fabsf(diff)-.48f*W/DriftCells),diff)*fminf(.45f,dt*8);
            bank[i].h-=flow;bank[i+1].h+=flow;
        }
    }
    for(int i=0;i<LooseGrains;i++){
        Grain *p=loose+i;if(!p->r)continue;
        p->x+=p->vx*dt;p->vy+=490*dt;p->vx*=expf(-1.4f*dt);p->y+=p->vy*dt;
        if(p->y>=H||p->x<0||p->x>=W)p->r=0;
    }
}
static uint32_t snowTint(int shade){
    return 0xff000000u|((uint32_t)(197+shade)<<16)|((213+shade*3/4)<<8)|(227+shade/2);
}
static void coverWithSnow(double now){
    float dt=fminf(.12f,fmaxf(0,now-simulationTime));simulationTime=now;
    if(haveX)swipeSnow(pointerX-previousX);
    previousX=pointerX;haveX=1;
    dislodge(pointerX,gesture);gesture=0;
    while(dt>.00001f){float step=fminf(dt,1.f/60);evolveDrift(step);dt-=step;}
    for(int x=0;x<W;x++){
        float u=(float)x*DriftCells/W;int k=(int)u,b=k+1<DriftCells?k+1:k;float t=u-k;
        float h=bank[k].h+(bank[b].h-bank[k].h)*t;
        int back=(int)(H-h);
        int mid=(int)(H-fminf(h,H)*(.56f+.05f*sinf(u*.105f))+.35f*(bank[k].bend*(1-t)+bank[b].bend*t));
        int front=(int)(frontY(k)+(frontY(b)-frontY(k))*t);
        int ridges[]={back,mid,front,H};
        for(int layer=0;layer<3;layer++){
            int start=ridges[layer],stop=ridges[layer+1];if(stop<=start)continue;
            int end=stop<H?stop:H;
            for(int y=start<0?0:start;y<end;y++){
                int d=y-start;
                int shade=(layer==0?27:layer==1?34:41)-((d*13)/(stop-start))+(d<4?8-d*2:0);
                pixels[y*W+x]=snowTint(shade);
            }
        }
    }
    // Incoming snow remains visible against both the desktop and the snowfield.
    for(int i=0;i<StormFlakes;i++){
        Grain g=storm[i];oval(g.x,g.y,g.r,g.r,0xffffff,.83f);
    }
    for(int i=0;i<LooseGrains;i++){
        Grain p=loose[i];if(!p.r)continue;
        oval(p.x+.7f,p.y+1,p.r,p.r,0x7893a8,.55f);
        oval(p.x,p.y,p.r,p.r,0xffffff,.96f);
    }
}
