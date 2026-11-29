// Snowdesk. Coordinates are logical pixels from the primary display's top left.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef struct { float x,y,r,speed,phase; } Flake;
typedef struct { int left,right,y,id; float mass; float brushed[64],flex[64],velocity[64]; } Ledge;
typedef struct { float u,size; int id,parts; } Figure;
static uint32_t *pixels;
static int W,H,level=1,lights=1,paused,playing,dragging,count,balls;
static int building=-1;
static float spin,windX,windY,windImpulse,pointerX,pointerY;
static int pointerKnown;
static float ticks,dragX,dragY,ballSize;
static Ledge ground,roof;
static Flake flakes[520];
static Figure figures[64];
static float random01(void){return (float)rand()/(float)RAND_MAX;}
static void seedSnow(int w,int h){
    W=w;H=h;ground=(Ledge){0,w,h,0,2};
    for(int i=0;i<520;i++)flakes[i]=(Flake){random01()*w,random01()*h,.7f+2.1f*random01(),26+random01()*66,random01()*6.28f};
}
static void blend(int x,int y,unsigned c,float a){
    if((unsigned)x>=(unsigned)W||(unsigned)y>=(unsigned)H||a<=0)return;
    int k=(int)(255*fminf(1,a)),rev=255-k;
    uint32_t *p=pixels+y*W+x,d=*p;
    unsigned b=((c&255)*k+(d&255)*rev)/255,g=(((c>>8)&255)*k+((d>>8)&255)*rev)/255;
    unsigned r=(((c>>16)&255)*k+((d>>16)&255)*rev)/255;
    *p=((unsigned)(k+(d>>24)*rev/255)<<24)|(r<<16)|(g<<8)|b;
}
static void oval(float x,float y,float rx,float ry,unsigned c,float a){
    for(int j=(int)floorf(y-ry-1);j<=y+ry+1;j++){
        float v=(j+.5f-y)/ry;
        if(fabsf(v)>=1)continue;
        float width=rx*sqrtf(1-v*v);
        for(int i=(int)floorf(x-width);i<=x+width;i++)
            blend(i,j,c,a*fminf(1,fminf(i+1-(x-width),x+width-i)));
    }
}
static void ledge(Ledge s,int festive){
    if(s.right<=s.left)return;
    unsigned bulbs[]={0xfc496c,0xffbc47,0x41ce8c,0x56b8ff,0xe167c2};
    for(int x=s.left;x<s.right;x++){
        int local=x-s.left;
        int cell=(int)((float)local*64/(s.right-s.left));
        float u=(float)local*64/(s.right-s.left)-cell;
        float shift=s.flex[cell]*(1-u)+s.flex[cell<63?cell+1:cell]*u;
        float h=fmaxf(0,s.mass-s.brushed[cell])*(.68f+.17f*sinf((local-shift)*.063f)+.15f*cosf((local-shift)*.113f));
        if(h>0)h=fmaxf(.1f,h+shift*.24f);
        for(int j=0;j<(int)ceilf(h);j++)blend(x,s.y-1-j,j<2?0xd1e6f3:0xf7fcff,fminf(1,h-j));
        if(festive&&lights){
            int y=s.y+3+(int)(2*sinf(local*.055f));
            blend(x,y,0x29463f,.8f);
            if(local%19==9){unsigned c=bulbs[(local/19)%5];oval(x,y+4,5,6,c,.14f+.09f*sinf(ticks*2+local*.17f));oval(x,y+3,2.3,3.4,c,.94);oval(x-.5,y+2,1,1,0xffffff,.8);}
        }
    }
}
static void sphere(float x,float y,float r){
    oval(x,y,r,r,0xc2dce7,1);oval(x-.07*r,y-.08*r,.92*r,.91*r,0xeaf4f6,1);
    oval(x-.21*r,y-.24*r,.59*r,.54*r,0xfafcfa,.65);
}
static void figure(float x,float y,float r,int parts){
    sphere(x,y-r,r);if(parts<2)return;
    sphere(x,y-r*2.55,r*.84);if(parts<3)return;
    sphere(x,y-r*3.92,r*.9);
    oval(x+r*.32,y-r*2.76,r*.15,r*.43,0xc83039,1);oval(x,y-r*3.2,r*.77,r*.16,0xef4144,1);
    for(int i=-1;i<=1;i+=2){oval(x+i*r*.31,y-r*4.07,r*.085,r*.10,0x30363d,1);oval(x+i*r*.50,y-r*3.84,r*.13,r*.07,0xf4afac,.8);}
    oval(x+r*.16,y-r*3.86,r*.22,r*.09,0xf39a38,1);
    for(int i=0;i<2;i++)oval(x,y-r*(2.35+i*.3),r*.071,r*.071,0x43505b,1);
}

typedef struct { float x,y,vx,vy,r; } Powder;
static Powder powder[2000];
static unsigned nextPowder;
static void puff(float x,float y,float vx,float vy,float r){
    powder[nextPowder++%2000]=(Powder){x,y,vx,vy,r};
}
static void shed(Ledge ledge){
    if(ledge.mass<.1f)return;
    int amount=(int)fminf(720,(ledge.right-ledge.left)*ledge.mass/9);
    for(int i=0;i<amount;i++){
        float x=ledge.left+random01()*(ledge.right-ledge.left);
        puff(x,ledge.y-random01()*ledge.mass,(random01()-.5f)*100,-random01()*65,1+random01()*2.4f);
    }
}
// Keep a covered window's accumulation until that window actually disappears.
static Ledge saved[64];
static unsigned saveIndex;
static void lostLedge(Ledge s){
    shed(s);
    for(int i=0;i<balls;i++){
        if(figures[i].id!=s.id)continue;
        float x=s.left+figures[i].u*(s.right-s.left);
        for(int n=0;n<45;n++)puff(x+(random01()-.5f)*figures[i].size,s.y-random01()*figures[i].size*3,
                                   (random01()-.5f)*100,-random01()*55,2+random01()*3);
        if(building==i)building=-1;
        if(i!=balls-1&&building==balls-1)building=i;
        figures[i--]=figures[--balls];
    }
}
static void updateRoof(Ledge next,int (*visible)(int)){
    for(int i=0;i<64;i++)if(saved[i].id>0&&!visible(saved[i].id)){
        lostLedge(saved[i]);saved[i]=(Ledge){0};
    }
    if(roof.id==next.id){roof.left=next.left;roof.right=next.right;roof.y=next.y;return;}
    if(roof.id>0){
        if(visible(roof.id))saved[saveIndex++%64]=roof;
        else lostLedge(roof);
    }
    for(int i=0;i<64;i++)if(next.id>0&&saved[i].id==next.id){
        next.mass=saved[i].mass;memcpy(next.brushed,saved[i].brushed,sizeof(next.brushed));saved[i]=(Ledge){0};break;
    }
    roof=next;
}
static void shakeLedge(Ledge *ledge,float x,float y,float dx){
    if(ledge->mass<.2f||fabsf(dx)<4||fabsf(y-ledge->y)>42||x<ledge->left||x>=ledge->right)return;
    int cell=(int)((x-ledge->left)*64/(ledge->right-ledge->left));
    float impulse=fmaxf(-75,fminf(75,dx*2));
    for(int i=cell-3;i<=cell+3;i++){
        if(i<0||i>=64)continue;
        ledge->velocity[i]+=impulse*(1-abs(i-cell)*.25f);
    }
    float removed=fminf(ledge->mass-ledge->brushed[cell],fabsf(dx)*.018f);
    if(removed<=0)return;
    ledge->brushed[cell]+=removed;
    int n=(int)ceilf(removed*4);
    for(int j=0;j<n;j++)puff(x+(random01()-.5f)*18,ledge->y-2,impulse+(random01()-.5f)*40,-12-random01()*45,1+random01()*1.6f);
}
static void settleLedge(Ledge *s,float dt){
    for(int i=0;i<64;i++){
        s->velocity[i]+=(-60*s->flex[i]-7*s->velocity[i])*dt;
        s->flex[i]+=s->velocity[i]*dt;
    }
}
static void breeze(float x,float y,float dt){
    if(pointerKnown&&dt>0){
        float dx=x-pointerX,dy=y-pointerY;
        shakeLedge(&roof,x,y,dx);shakeLedge(&ground,x,y,dx);
        if(hypotf(dx,dy)>3){
            windX=x;windY=y;windImpulse=fmaxf(-300,fminf(300,dx/dt*.35f));
        }
    }
    pointerKnown=1;pointerX=x;pointerY=y;
}
static void snowCrystal(float x,float y,float r,float angle,float opacity){
    for(int arm=0;arm<6;arm++){
        float a=angle+arm*1.047198f;
        for(int j=1;j<=r;j++)oval(x+j*cosf(a),y+j*sinf(a),.75,.75,0xf0faff,opacity);
        for(int side=-1;side<=1;side+=2)oval(x+r*.62f*cosf(a)+cosf(a+side),y+r*.62f*sinf(a)+sinf(a+side),.8,.8,0xffffff,opacity);
    }
}
typedef struct {float x,y,vx,vy,r;} Throw;
static Throw throws[20];
static unsigned tossIndex;
static float rollDistance;
static void toss(float x,float y){
    float from=x>W*.5f?x-160:x+160;
    float start=ground.y-8,travel=.72f;
    throws[tossIndex++%20]=(Throw){from,start,(x-from)/travel,(y-start)/travel-580*travel*.5f,8};
}
static void clearSnow(void){
    memset(throws,0,sizeof(throws));
    memset(ground.brushed,0,sizeof(ground.brushed));memset(roof.brushed,0,sizeof(roof.brushed));
    balls=0;building=-1;dragging=0;ground.mass=roof.mass=0;
    for(int i=0;i<64;i++)saved[i].mass=0;
    memset(powder,0,sizeof(powder));
}
static int nearSnow(float x,float y){
    return fabsf(y-ground.y)<48||(roof.id>0&&x>=roof.left&&x<=roof.right&&fabsf(y-roof.y)<48);
}
static void beginRoll(float x,float y){
    dragging=playing=1;dragX=x;dragY=y;ballSize=8;spin=0;rollDistance=0;
}
static void roll(float x,float y){
    if(dragging){
        float distance=hypotf(x-dragX,y-dragY);
        rollDistance+=distance;
        Ledge *bank=fabsf(y-ground.y)<48?&ground:&roof;
        if(x>=bank->left&&x<bank->right&&fabsf(y-bank->y)<48){
            int bucket=(int)((x-bank->left)*64/(bank->right-bank->left));
            bank->brushed[bucket]=fminf(bank->mass,bank->brushed[bucket]+distance*.16f);
        }
        ballSize=fminf(33,ballSize+distance*.053f);
        spin+=(x-dragX)/ballSize;
        for(int i=0;i<(int)fminf(16,distance*.3f);i++)
            puff(x+(random01()-.5f)*ballSize,y+ballSize*.7f,(random01()-.5f)*75,-random01()*60,.7f+random01()*1.6f);
    }
    dragX=x;dragY=y;
}
static float snapTime,startX,startY,startRadius;
static int nearestBase(float x,float y){
    int best=-1;float closest=140;
    for(int i=0;i<balls;i++){
        Figure f=figures[i];Ledge s=f.id==0?ground:roof;
        if(f.parts>=3||f.id!=s.id)continue;
        float dx=x-(s.left+f.u*(s.right-s.left)),dy=y-(s.y-f.size*(f.parts==1?2.55f:3.92f));
        float d=hypotf(dx,dy);
        if(d<closest){closest=d;best=i;}
    }
    return best;
}
static void finishRoll(float x,float y){
    if(!dragging)return;
    roll(x,y);if(rollDistance<4){toss(x,y);dragging=0;return;}
    int target=nearestBase(x,y);
    if(target>=0){
        building=target;
        if(++figures[target].parts==3)playing=0;
    }else{
        Ledge s=(roof.id>0&&x>=roof.left&&x<roof.right&&y<=roof.y+24)?roof:ground;
        if(balls==64){memmove(figures,figures+1,63*sizeof(Figure));balls--;}
        building=balls++;
        figures[building]=(Figure){fmaxf(0,fminf(1,(x-s.left)/fmaxf(1,s.right-s.left))),ballSize,s.id,1};
    }
    startX=x;startY=y;startRadius=ballSize;snapTime=.34f;dragging=0;
}
static void render(float dt){
    memset(pixels,0,(size_t)W*H*4);float motion=dt;if(paused)dt=0;ticks+=dt;windImpulse*=expf(-dt*3);
    count=(int)fminf(520,fmaxf(45,(float)W*H/(level==0?12000:level==1?5700:2500)));
    for(int i=0;i<count;i++){
        Flake *f=flakes+i;float old=f->y;
        float influence=fmaxf(0,1-hypotf(f->x-windX,f->y-windY)/145);
        f->x+=windImpulse*influence*dt;f->y+=(f->speed-fabsf(windImpulse)*.4f*influence)*dt;f->x+=(9+13*sinf(ticks*.7f+f->phase))*dt;
        if(f->x>=W)f->x-=W;if(f->x<0)f->x+=W;
        Ledge *target=(f->x>=roof.left&&f->x<roof.right&&old<roof.y&&f->y>=roof.y)?&roof:(f->y>=ground.y?&ground:NULL);
        if(target){int cell=(int)((f->x-target->left)*64/fmaxf(1,target->right-target->left));if(cell>=0&&cell<64)target->brushed[cell]=fmaxf(0,target->brushed[cell]-.4f);target->mass=fminf(10,target->mass+.12f);f->x=random01()*W;f->y=-4;}
        if(i%17==0){snowCrystal(f->x,f->y,3+f->r,ticks*.45f+f->phase,.78f);continue;}
        if(f->r>2)oval(f->x,f->y,f->r*1.45,f->r*1.45,0xe7f4ff,.11);
        oval(f->x,f->y,f->r,f->r,0xf6fbff,.28f+f->r*.21f);
    }
    settleLedge(&ground,dt);settleLedge(&roof,dt);
    ledge(ground,0);ledge(roof,1);

    for(int i=0;i<20;i++){
        Throw *b=throws+i;if(b->r<=0)continue;
        float oldY=b->y;b->x+=b->vx*motion;b->vy+=580*motion;b->y+=b->vy*motion;
        Ledge *hit=(roof.id>0&&b->x>=roof.left&&b->x<roof.right&&oldY<roof.y&&b->y>=roof.y)?&roof:(b->y>=ground.y?&ground:NULL);
        if(hit){
            for(int n=0;n<50;n++)puff(b->x,hit->y-2,(random01()-.5f)*190,-35-random01()*135,.8f+random01()*2.7f);
            hit->mass=fminf(12,hit->mass+.3f);b->r=0;
        }else sphere(b->x,b->y,b->r);
    }
    for(int i=0;i<2000;i++){
        Powder *p=powder+i;if(p->r<=0)continue;
        p->x+=p->vx*dt;p->vy+=275*dt;p->y+=p->vy*dt;
        if(p->y>=ground.y){p->r=0;ground.mass=fminf(12,ground.mass+.015f);continue;}
        oval(p->x,p->y,p->r,p->r,0xebf7ff,.84f);
    }
    snapTime=fmaxf(0,snapTime-motion);
    for(int i=0;i<balls;i++){
        Figure f=figures[i];Ledge s=f.id==0?ground:roof;if(s.id!=f.id)continue;
        float x=s.left+f.u*(s.right-s.left),y=s.y-s.mass*.65f;
        if(i==building&&snapTime>0){
            if(f.parts>1)figure(x,y,f.size,f.parts-1);
            float t=1-snapTime/.34f;
            float targetY=y-f.size*(f.parts==1?1:f.parts==2?2.55f:3.92f);
            sphere(startX+(x-startX)*t,startY+(targetY-startY)*t*t,startRadius+(f.size*(f.parts==2?.84f:f.parts==3?.9f:1)-startRadius)*t);
        }else{
            figure(x,y,f.size,f.parts);
            if(f.parts==3&&lights){ // Knit cap with a bobbing white pom-pom.
                oval(x,y-f.size*4.59f,f.size*.78f,f.size*.43f,0xc52d40,1);
                oval(x,y-f.size*4.44f,f.size*.83f,f.size*.12f,0xfff6ec,1);
                oval(x+f.size*.48f,y-f.size*4.92f,f.size*.17f,f.size*.17f,0xfff9ec,1);
            }
        }
    }
    if(dragging){
        sphere(dragX,dragY,ballSize);
        snowCrystal(dragX+cosf(spin)*ballSize*.35f,dragY+sinf(spin)*ballSize*.35f,ballSize*.31f,spin,.95f);
        int target=nearestBase(dragX,dragY);
        if(target>=0){Figure f=figures[target];Ledge s=f.id==0?ground:roof;
            snowCrystal(s.left+f.u*(s.right-s.left),s.y-f.size*(f.parts==1?2.55f:3.92f),6,ticks,.9f);}
    }
}
