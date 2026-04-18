/*
 * ╔══════════════════════════════════════════════════════════════════╗
 * ║   SCENE 4 : CALM  —  Sunrise, Lake, Morning Mist               ║
 * ║   Auto-animates: Night → Pre-dawn → Sunrise → Golden Morning   ║
 * ║   OpenGL + GLUT  |  Language: C                                 ║
 * ╠══════════════════════════════════════════════════════════════════╣
 * ║   Controlled by master main.c |  R → Restart sunrise           ║
 * ╚══════════════════════════════════════════════════════════════════╝
 */
#ifdef __APPLE__
  #include <GLUT/glut.h>
#else
  #include <GL/glut.h>
#endif
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include "scenes.h"

#define W  1200
#define H  700
#define PI 3.14159265f

static float T  = 0.0f;
/* sunrise progress 0→1  (0=pre-dawn, 1=full golden morning) */
static float SR = 0.0f;
/* sun height: starts below horizon (-0.15) → rises to 0.72 of H */
static float sunH = -0.15f;

/* ── lake constants ── */
#define LAKE_TOP  295
#define LAKE_BOT   55

/* ── stars (fade out as sun rises) ── */
#define NS 240
static float sx[NS],sy[NS],sr2[NS],sph[NS];

/* ── mist particles ── */
#define NM 36
static float mx[NM],my[NM],mw[NM],mh[NM],ma[NM],mvx[NM];

/* ── birds (appear after sunrise) ── */
#define NBR 8
typedef struct{ float x,y,vx,vy,wing,wsp; int active; }MBird;
static MBird bird[NBR];

/* ── dew sparkles on grass ── */
#define NDW 30
static float dwx[NDW],dwy[NDW],dwa[NDW],dwph[NDW];

/* ── helpers ── */
static float rf(float a,float b){return a+(b-a)*(rand()/(float)RAND_MAX);}
static float lf(float a,float b,float t){return a+(b-a)*t;}
static float cl(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static float ss(float t){t=cl(t,0,1);return t*t*(3-2*t);}

static void circ(float cx,float cy,float r,int n){
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for(int i=0;i<=n;i++){float a=2*PI*i/n; glVertex2f(cx+cosf(a)*r,cy+sinf(a)*r);}
    glEnd();
}
static void rect(float x,float y,float ww,float hh){
    glBegin(GL_QUADS);
    glVertex2f(x,y);glVertex2f(x+ww,y);glVertex2f(x+ww,y+hh);glVertex2f(x,y+hh);
    glEnd();
}
static void tri(float x1,float y1,float x2,float y2,float x3,float y3){
    glBegin(GL_TRIANGLES);
    glVertex2f(x1,y1);glVertex2f(x2,y2);glVertex2f(x3,y3);
    glEnd();
}
static void semiE(float cx,float cy,float rx,float ry,int n){
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for(int i=0;i<=n;i++){float a=PI*i/n; glVertex2f(cx+cosf(a)*rx,cy+sinf(a)*ry);}
    glEnd();
}

void calm_initAll(void){
    srand((unsigned)time(NULL));
    for(int i=0;i<NS;i++){
        sx[i]=rf(5,W-5); sy[i]=rf(H*0.40f,H-5);
        sr2[i]=rf(0.8f,2.2f); sph[i]=rf(0,2*PI);
    }
    for(int i=0;i<NM;i++){
        mx[i]=rf(-120,W+120); my[i]=rf(150,300);
        mw[i]=rf(130,260); mh[i]=rf(50,100);
        ma[i]=rf(0.08f,0.20f); mvx[i]=rf(0.15f,0.45f);
    }
    for(int i=0;i<NBR;i++){
        bird[i].x=rf(-300,W+300); bird[i].y=rf(400,580);
        bird[i].vx=rf(-1.2f,-0.4f); bird[i].vy=rf(-0.15f,0.15f);
        bird[i].wing=rf(0,2*PI); bird[i].wsp=rf(0.09f,0.16f);
        bird[i].active=0;
    }
    for(int i=0;i<NDW;i++){
        dwx[i]=rf(10,W-10); dwy[i]=rf(225,350);
        dwa[i]=rf(0.4f,0.9f); dwph[i]=rf(0,2*PI);
    }
}

/* ─── sky colors based on SR ─── */
static void getSkyColors(float *topR,float *topG,float *topB,
                         float *botR,float *botG,float *botB){
    /* control points */
    /* pre-dawn    */  float top0[3]={0.03f,0.03f,0.12f}, bot0[3]={0.05f,0.05f,0.18f};
    /* first light */  float top1[3]={0.12f,0.06f,0.22f}, bot1[3]={0.62f,0.22f,0.08f};
    /* sunrise     */  float top2[3]={0.40f,0.18f,0.08f}, bot2[3]={1.00f,0.55f,0.05f};
    /* gold morning*/  float top3[3]={0.38f,0.62f,0.92f}, bot3[3]={0.88f,0.68f,0.28f};

    float sr=SR;
    float *ta,*tb,*ba,*bb; float f;
    if(sr<0.25f){     ta=top0;tb=top1;ba=bot0;bb=bot1; f=sr/0.25f; }
    else if(sr<0.55f){ta=top1;tb=top2;ba=bot1;bb=bot2; f=(sr-0.25f)/0.30f; }
    else if(sr<0.80f){ta=top2;tb=top3;ba=bot2;bb=bot3; f=(sr-0.55f)/0.25f; }
    else              {ta=top3;tb=top3;ba=bot3;bb=bot3; f=0; }
    float fs=ss(f);
    *topR=lf(ta[0],tb[0],fs); *topG=lf(ta[1],tb[1],fs); *topB=lf(ta[2],tb[2],fs);
    *botR=lf(ba[0],bb[0],fs); *botG=lf(ba[1],bb[1],fs); *botB=lf(ba[2],bb[2],fs);
}

static void drawSky(void){
    float tR,tG,tB,bR,bG,bB;
    getSkyColors(&tR,&tG,&tB,&bR,&bG,&bB);
    glBegin(GL_QUADS);
    glColor3f(bR,bG,bB); glVertex2f(0,0);   glVertex2f(W,0);
    glColor3f(tR,tG,tB); glVertex2f(W,H);   glVertex2f(0,H);
    glEnd();
    /* horizon glow band */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    float hgA=cl(SR*2,0,1)*0.55f;
    float sunScreenY=(sunH>=0)?sunH*H:0;
    if(hgA>0.01f){
        float hgR=lf(0.80f,1.00f,SR), hgG=lf(0.28f,0.62f,SR), hgB=lf(0.05f,0.08f,SR);
        glBegin(GL_QUADS);
        glColor4f(hgR,hgG,hgB, hgA);
        glVertex2f(0,sunScreenY-5); glVertex2f(W,sunScreenY-5);
        glColor4f(hgR,hgG,hgB,0.0f);
        glVertex2f(W,sunScreenY+200); glVertex2f(0,sunScreenY+200);
        glEnd();
        /* below horizon */
        glBegin(GL_QUADS);
        glColor4f(hgR,hgG,hgB, hgA*0.5f);
        glVertex2f(0,sunScreenY-5); glVertex2f(W,sunScreenY-5);
        glColor4f(hgR,hgG,hgB,0.0f);
        glVertex2f(W,sunScreenY-80); glVertex2f(0,sunScreenY-80);
        glEnd();
    }
    glDisable(GL_BLEND);
}

/* ─── stars (fade with SR) ─── */
static void drawStars(void){
    float a=cl(1.0f-SR*2.5f,0,1); if(a<0.01f) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<NS;i++){
        float tw=0.55f+0.45f*sinf(T*1.8f+sph[i]);
        glColor4f(0.95f,0.96f,1.00f, a*tw);
        circ(sx[i],sy[i],sr2[i]*(0.8f+0.2f*tw),7);
    }
    glDisable(GL_BLEND);
}

/* ─── moon (fade with SR) ─── */
static void drawMoon(void){
    float a=cl(1.0f-SR*3.0f,0,1); if(a<0.01f) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    float moonX=980, moonY=620, mr=38;
    for(int g=5;g>=1;g--){
        glColor4f(0.78f,0.78f,0.65f, 0.04f*a);
        circ(moonX,moonY,mr+g*12,24);
    }
    glColor4f(0.95f,0.94f,0.84f, a);
    circ(moonX,moonY,mr,32);
    glColor4f(0.03f,0.03f,0.12f, a*0.72f);
    circ(moonX+mr*0.32f,moonY+mr*0.06f,mr*0.80f,28);
    glDisable(GL_BLEND);
}

/* ─── rising sun ─── */
static void drawSun(void){
    if(sunH<-0.08f) return;
    float sy2=sunH*H;
    float bright=cl((sunH+0.08f)/0.12f,0,1);
    float r2=44.0f+bright*8;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    /* large atmosphere glow */
    for(int g=12;g>=1;g--){
        float gr=lf(1.0f,0.95f,g/12.0f), gg=lf(0.55f,0.28f,g/12.0f), gb=lf(0.05f,0.02f,g/12.0f);
        glColor4f(gr,gg,gb, bright*0.05f);
        circ(W*0.5f,sy2,r2+g*22,28);
    }
    /* rays (appear after SR>0.5) */
    float rayA=cl((SR-0.50f)/0.25f,0,1)*bright;
    if(rayA>0.02f){
        glColor4f(1.0f,0.85f,0.22f, rayA*0.55f);
        glLineWidth(2.8f);
        for(int i=0;i<16;i++){
            float a=2*PI*i/16+T*0.22f;
            float r1=r2+6, r22=r2+(i%2==0?32:20);
            glBegin(GL_LINES);
            glVertex2f(W*0.5f+cosf(a)*r1,sy2+sinf(a)*r1);
            glVertex2f(W*0.5f+cosf(a)*r22,sy2+sinf(a)*r22);
            glEnd();
        }
        glLineWidth(1);
    }
    /* disk color: deep red → orange → yellow */
    float dr=lf(0.88f,1.00f,bright), dg=lf(0.18f,0.88f,bright), db=lf(0.02f,0.14f,bright);
    glColor4f(dr,dg,db,bright);
    circ(W*0.5f,sy2,r2,36);
    /* horizon clip (below LAKE_TOP seems under horizon line) */
    /* just dim below ground */
    glColor4f(0.10f,0.08f,0.06f, cl(1.0f-bright*2,0,1)*0.6f);
    circ(W*0.5f,sy2,r2,36);
    /* highlight */
    glColor4f(1.0f,1.0f,0.90f, bright*0.45f);
    circ(W*0.5f-r2*0.20f,sy2+r2*0.20f,r2*0.28f,14);
    glDisable(GL_BLEND);
}

/* ─── mountains ─── */
static void drawMountains(void){
    float mr=lf(0.06f,0.50f,ss(SR)), mg=lf(0.06f,0.44f,ss(SR)), mb=lf(0.12f,0.58f,ss(SR));
    float mr2[3]={ mr*1.05f, mr*0.90f, mr };
    float mg2[3]={ mg*0.95f, mg*0.88f, mg };
    float mb2[3]={ mb*1.10f, mb*0.95f, mb };
    typedef struct{ float x,w,h; }Mtn;
    Mtn m[]={
        {  0,350,340},{160,380,370},{440,360,345},
        {720,330,300},{960,290,315}
    };
    for(int i=0;i<5;i++){
        glColor3f(mr2[i%3],mg2[i%3],mb2[i%3]);
        tri(m[i].x,310, m[i].x+m[i].w*0.5f,310+m[i].h, m[i].x+m[i].w,310);
        /* snow */
        float sf=cl(SR,0,1);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.95f,0.97f,1.0f, sf*0.85f);
        float sh=m[i].h*0.22f, sw=m[i].w*0.22f;
        float px=m[i].x+m[i].w*0.5f, py=310+m[i].h;
        tri(px-sw,py-sh, px,py, px+sw,py-sh);
        glDisable(GL_BLEND);
    }
}

/* ─── green hills ─── */
static void drawHills(void){
    float gr=lf(0.12f,0.25f,ss(SR)), gg=lf(0.22f,0.62f,ss(SR)), gb=lf(0.08f,0.16f,ss(SR));
    glColor3f(gr*0.82f,gg*0.82f,gb*0.82f);
    semiE(180,310,280,90,24); semiE(720,310,270,82,24); semiE(1060,310,220,72,22);
    glColor3f(gr,gg,gb);
    rect(0,0,W,310);
}

/* ─── lake water with sunrise reflection ─── */
static void drawLake(void){
    /* base water color changes with SR */
    float wr=lf(0.03f,0.55f,ss(SR)), wg=lf(0.05f,0.40f,ss(SR)), wb=lf(0.18f,0.62f,ss(SR));
    /* sunrise reflected in water */
    float reflR=lf(0.20f,1.00f,ss(SR)), reflG=lf(0.08f,0.52f,ss(SR)), reflB=lf(0.06f,0.12f,ss(SR));

    glBegin(GL_QUADS);
    glColor3f(wr*1.05f,wg*1.05f,wb*1.05f);
    glVertex2f(0,LAKE_TOP); glVertex2f(W,LAKE_TOP);
    glColor3f(wr*0.65f,wg*0.65f,wb*0.70f);
    glVertex2f(W,LAKE_BOT);  glVertex2f(0,LAKE_BOT);
    glEnd();

    /* sun column reflection */
    if(SR>0.05f){
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        for(int i=0;i<16;i++){
            float fy=(float)i/16;
            float rw=8+i*9.0f+sinf(T*1.2f+i)*5;
            float ry=LAKE_BOT+(LAKE_TOP-LAKE_BOT)*fy;
            glColor4f(reflR,reflG,reflB, ss(SR)*0.55f*(1-fy*0.5f));
            rect(W*0.5f-rw*0.5f,ry,rw,(LAKE_TOP-LAKE_BOT)/17.0f);
        }
        glDisable(GL_BLEND);
    }

    /* shimmer lines */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<20;i++){
        float fy2=LAKE_BOT+(LAKE_TOP-LAKE_BOT)*(float)i/20;
        float ph=T*0.7f+i*0.55f;
        glColor4f(1.0f,1.0f,1.0f, (0.05f+0.04f*sinf(ph))*ss(SR)*0.8f);
        glLineWidth(1.2f);
        glBegin(GL_LINES);
        glVertex2f(80+sinf(ph)*8,fy2); glVertex2f(80+sinf(ph)*8+50+sinf(ph*0.7f)*15,fy2);
        glEnd();
        glBegin(GL_LINES);
        glVertex2f(500+sinf(ph*0.8f)*6,fy2); glVertex2f(500+sinf(ph*0.8f)*6+38+cosf(ph)*12,fy2);
        glEnd();
        glBegin(GL_LINES);
        glVertex2f(920-sinf(ph)*5,fy2); glVertex2f(920-sinf(ph)*5+44+sinf(ph*0.9f)*14,fy2);
        glEnd();
    }
    /* water surface wave */
    glColor4f(1,1,1,0.18f);
    glLineWidth(1.6f);
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<=W;i+=7){
        float wy=LAKE_TOP+sinf(T*0.9f+i*0.04f)*2.2f;
        glVertex2f((float)i,wy);
    }
    glEnd();
    glLineWidth(1);
    glDisable(GL_BLEND);
}

/* ─── mist ─── */
static void drawMist(void){
    float mistA=lf(0.28f,0.0f,ss(cl(SR-0.5f,0,0.5f)*2));
    if(mistA<0.01f) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<NM;i++){
        float fa=ma[i]*mistA;
        glColor4f(0.80f,0.82f,0.88f, fa);
        semiE(mx[i],my[i],mw[i],mh[i],22);
    }
    /* ground mist bank */
    glBegin(GL_QUADS);
    glColor4f(0.82f,0.84f,0.90f, mistA*0.40f);
    glVertex2f(0,225); glVertex2f(W,225);
    glColor4f(0.82f,0.84f,0.90f, 0.0f);
    glVertex2f(W,340); glVertex2f(0,340);
    glEnd();
    glDisable(GL_BLEND);
}

/* ─── trees ─── */
static void drawTree(float x,float y,float sc){
    float tr=lf(0.08f,0.18f,ss(SR)), tg=lf(0.18f,0.58f,ss(SR)), tb=lf(0.06f,0.12f,ss(SR));
    float bark=lf(0.18f,0.40f,ss(SR));
    glColor3f(bark*0.95f,bark*0.58f,bark*0.20f);
    rect(x-sc*0.08f,y,sc*0.16f,sc*0.68f);
    glColor3f(tr,tg,tb);
    circ(x,y+sc*0.88f,sc*0.36f,20);
    circ(x,y+sc*1.08f,sc*0.28f,18);
    circ(x,y+sc*1.24f,sc*0.20f,16);
    circ(x-sc*0.20f,y+sc*0.82f,sc*0.26f,16);
    circ(x+sc*0.20f,y+sc*0.82f,sc*0.26f,16);
    /* dew on leaves (early morning) */
    if(SR<0.65f){
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.70f,0.85f,1.0f, 0.35f*(1-SR));
        for(int i=0;i<5;i++){
            float a2=2*PI*i/5+T*0.2f;
            float dx=x+cosf(a2)*sc*0.28f, dy=y+sc*0.90f+sinf(a2)*sc*0.20f;
            circ(dx,dy,2.0f,8);
        }
        glDisable(GL_BLEND);
    }
}

/* ─── birds ─── */
static void drawBirds(void){
    float birdVis=cl((SR-0.55f)/0.20f,0,1);
    if(birdVis<0.02f) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.10f,0.10f,0.12f, birdVis);
    glLineWidth(2.4f);
    for(int i=0;i<NBR;i++){
        if(!bird[i].active) continue;
        float wh=sinf(bird[i].wing)*8.0f;
        glBegin(GL_LINE_STRIP);
        glVertex2f(bird[i].x-9,bird[i].y);
        glVertex2f(bird[i].x-3,bird[i].y+wh);
        glVertex2f(bird[i].x,  bird[i].y);
        glVertex2f(bird[i].x+3,bird[i].y+wh);
        glVertex2f(bird[i].x+9,bird[i].y);
        glEnd();
    }
    glLineWidth(1);
    glDisable(GL_BLEND);
}

/* ─── dew sparkles ─── */
static void drawDew(void){
    float dewA=cl(1.0f-SR*2.5f,0,1)*0.6f; if(dewA<0.02f) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<NDW;i++){
        float tw=0.5f+0.5f*sinf(T*2.2f+dwph[i]);
        glColor4f(0.80f,0.92f,1.0f, dewA*tw*dwa[i]);
        circ(dwx[i],dwy[i],1.8f,6);
    }
    glDisable(GL_BLEND);
}

/* ─── mosque/minaret silhouette (calm spiritual scene) ─── */
static void drawMosque(void){
    float mv=lf(0.06f,0.30f,ss(SR));
    float mr=lf(0.06f,0.30f,ss(SR));
    float mb=lf(0.10f,0.35f,ss(SR));
    glColor3f(mv,mr,mb);
    float bx=50, by=230;
    /* main dome building */
    rect(bx,by,110,120);
    /* dome */
    glBegin(GL_TRIANGLE_FAN); glVertex2f(bx+55,by+120);
    for(int i=0;i<=20;i++){float a=PI*i/20; glVertex2f(bx+55+cosf(a)*55,by+120+sinf(a)*42);}
    glEnd();
    /* minarets */
    rect(bx-12,by,12,148);
    tri(bx-12,by+148, bx-6,by+172, bx,by+148);
    rect(bx+110,by,12,148);
    tri(bx+110,by+148, bx+116,by+172, bx+122,by+148);
    /* small domes on minarets */
    glBegin(GL_TRIANGLE_FAN); glVertex2f(bx-6,by+172);
    for(int i=0;i<=14;i++){float a=PI*i/14; glVertex2f(bx-6+cosf(a)*8,by+172+sinf(a)*11);}
    glEnd();
    glBegin(GL_TRIANGLE_FAN); glVertex2f(bx+116,by+172);
    for(int i=0;i<=14;i++){float a=PI*i/14; glVertex2f(bx+116+cosf(a)*8,by+172+sinf(a)*11);}
    glEnd();
    /* door arches */
    glColor3f(mv*0.7f,mr*0.7f,mb*0.7f);
    rect(bx+40,by,30,55);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(bx+55,by+55);
    for(int i=0;i<=14;i++){float a=PI*i/14; glVertex2f(bx+55+cosf(a)*15,by+55+sinf(a)*15);}
    glEnd();
}

void calm_update(void){
    T+=0.018f;
    /* sun rises slowly */
    if(SR<1.0f){ SR+=0.0006f; SR=cl(SR,0,1); }
    /* sun height */
    sunH=lf(-0.18f,0.68f,ss(SR));
    /* mist drift */
    for(int i=0;i<NM;i++){
        mx[i]+=mvx[i];
        if(mx[i]>W+200){ mx[i]=-200; my[i]=rf(150,300); }
    }
    /* activate birds after sunrise */
    for(int i=0;i<NBR;i++){
        if(SR>0.55f&&!bird[i].active) bird[i].active=1;
        if(!bird[i].active) continue;
        bird[i].x+=bird[i].vx; bird[i].y+=bird[i].vy;
        bird[i].vy+=rf(-0.015f,0.015f);
        bird[i].vy=cl(bird[i].vy,-0.4f,0.4f);
        bird[i].wing+=bird[i].wsp;
        if(bird[i].x<-60){ bird[i].x=W+60; bird[i].y=rf(420,580); }
    }
    glutPostRedisplay();
}

void calm_display(void){
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    drawSky();
    drawStars();
    drawMoon();
    drawSun();
    drawMountains();
    drawHills();
    drawMosque();
    drawTree( 35,315,68); drawTree(110,310,58); drawTree(190,308,72);
    drawTree(890,310,65); drawTree(980,314,58); drawTree(1080,308,70);
    drawTree(310,370,52); drawTree(860,368,55);
    drawLake();
    drawMist();
    drawDew();
    drawBirds();
    /* vignette warm */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(lf(0.0f,0.55f,ss(SR)),lf(0.0f,0.30f,ss(SR)),lf(0.0f,0.02f,ss(SR)),0.08f);
    rect(0,0,W,H);
    /* phase label */
    const char *phases[]={"Pre-Dawn","First Light","Sunrise","Golden Morning"};
    int pi2=(SR<0.25f)?0:(SR<0.55f)?1:(SR<0.80f)?2:3;
    glColor4f(lf(0.05f,0.78f,ss(SR)),lf(0.05f,0.45f,ss(SR)),lf(0.15f,0.10f,ss(SR)),0.82f);
    rect(10,H-38,230,28);
    glColor3f(1,1,1);
    glRasterPos2f(18,H-18);
    char buf[64];
    sprintf(buf,"CALM SUNRISE - %s",phases[pi2]);
    const char *s=buf;
    while(*s) glutBitmapCharacter(GLUT_BITMAP_9_BY_15,*s++);
    glDisable(GL_BLEND);
    glutSwapBuffers();
}

void calm_keyboard(unsigned char k, int x, int y){
    (void)x; (void)y;
    // R to restart the sunrise animation
    if(k=='r'||k=='R'){ SR=0.0f; sunH=-0.18f; }
}
