/*
 * ╔══════════════════════════════════════════════════════════════════╗
 * ║   SCENE 3 : NIGHT  —  Beautiful Moon, City Glow, Cars & Buses  ║
 * ║   OpenGL + GLUT  |  Language: C                                 ║
 * ╠══════════════════════════════════════════════════════════════════╣
 * ║   Controlled by master main.c                                   ║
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

#define W 1200
#define H 700
#define PI 3.14159265f

static float T=0.0f;

/* ── stars ── */
#define NS 320
typedef struct{ float x,y,r,phase,twinkle; }Star;
static Star stars[NS];

/* ── shooting star ── */
static float shotX=0,shotY=H,shotVX=5.5f,shotVY=-3.0f;
static int shotActive=0;
static float shotTimer=0;

/* ── fireflies ── */
#define NFF 24
typedef struct{ float x,y,phase,spd; }Fly;
static Fly flies[NFF];

/* ── Multiple Vehicles (Cars & Buses) ── */
#define NV 4
typedef struct { float x, y, spd, wheelRot, r, g, b; int type; } Vehicle;
static Vehicle veh[NV];

/* ── city light glow oscillation ── */
static float cityGlow=0.6f;

/* ── helpers ── */
static float rf(float a,float b){return a+(b-a)*(rand()/(float)RAND_MAX);}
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

void night_initAll(void){
    srand((unsigned)time(NULL));
    for(int i=0;i<NS;i++){
        stars[i].x=rf(5,W-5); stars[i].y=rf(H*0.32f,H-5);
        stars[i].r=rf(0.8f,2.6f); stars[i].phase=rf(0,2*PI);
        stars[i].twinkle=rf(0.5f,1.0f);
    }
    for(int i=0;i<NFF;i++){
        flies[i].x=rf(50,W-50); flies[i].y=rf(130,310);
        flies[i].phase=rf(0,2*PI); flies[i].spd=rf(0.04f,0.09f);
    }
    shotTimer=rf(6,12);

    /* Setup Cars and Buses */
    for(int i=0; i<NV; i++){
        veh[i].x = rf(-800, W);
        veh[i].type = (i % 2 == 0) ? 0 : 1; // 0 = Car, 1 = Bus
        veh[i].spd = (veh[i].type == 0) ? rf(2.5f, 3.5f) : rf(1.2f, 1.8f); // Buses are slower
        veh[i].wheelRot = 0;

        if(veh[i].type == 0){ // Car colors (dark tones)
            veh[i].r = rf(0.1f, 0.3f); veh[i].g = rf(0.1f, 0.3f); veh[i].b = rf(0.2f, 0.4f);
            veh[i].y = 190; // Near lane
        } else { // Bus colors (slightly brighter)
            veh[i].r = rf(0.2f, 0.5f); veh[i].g = rf(0.2f, 0.4f); veh[i].b = rf(0.2f, 0.3f);
            veh[i].y = 205; // Far lane
        }
    }
}

/* ─── sky ─── */
static void drawSky(void){
    /* midnight deep sky */
    glBegin(GL_QUADS);
    glColor3f(0.02f,0.03f,0.10f); glVertex2f(0,0);   glVertex2f(W,0);
    glColor3f(0.00f,0.01f,0.06f); glVertex2f(W,H);   glVertex2f(0,H);
    glEnd();
    /* Milky Way band */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<80;i++){
        float bx=200+i*12.0f+sinf(i*0.4f)*18;
        float by=H*0.55f+cosf(i*0.3f)*60+sinf(i*0.15f)*30;
        glColor4f(0.60f,0.62f,0.80f, rf(0.03f,0.09f));
        circ(bx,by,rf(1.5f,4.5f),8);
    }
    glDisable(GL_BLEND);
}

/* ─── stars ─── */
static void drawStars(void){
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<NS;i++){
        float tw=stars[i].twinkle*(0.55f+0.45f*sinf(T*1.8f+stars[i].phase));
        glColor4f(0.95f,0.96f,1.00f, tw);
        float r=stars[i].r*(0.8f+0.2f*tw);
        circ(stars[i].x,stars[i].y,r,8);
        /* cross sparkle for big stars */
        if(stars[i].r>1.8f){
            glColor4f(1,1,0.95f, tw*0.4f);
            glLineWidth(1.2f);
            glBegin(GL_LINES);
            glVertex2f(stars[i].x-r*2.5f,stars[i].y);
            glVertex2f(stars[i].x+r*2.5f,stars[i].y);
            glVertex2f(stars[i].x,stars[i].y-r*2.5f);
            glVertex2f(stars[i].x,stars[i].y+r*2.5f);
            glEnd(); glLineWidth(1);
        }
    }
    glDisable(GL_BLEND);
}

/* ─── shooting star ─── */
static void drawShootingStar(void){
    if(!shotActive) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(2.5f);
    for(int i=0;i<12;i++){
        float t=i/12.0f;
        glColor4f(1.0f,1.0f,0.90f, (1-t)*0.85f);
        glBegin(GL_LINES);
        glVertex2f(shotX-i*12,shotY+i*7);
        glVertex2f(shotX-(i+1)*12,shotY+(i+1)*7);
        glEnd();
    }
    glLineWidth(1);
    circ(shotX,shotY,2.5f,10);
    glDisable(GL_BLEND);
}

/* ─── Beautiful Detailed Moon ─── */
static void drawMoon(void){
    float mx=950, my=600, mr=65; // Bigger moon
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    /* Huge atmospheric glow */
    for(int g=15;g>=1;g--){
        glColor4f(0.85f, 0.90f, 1.0f, 0.015f);
        circ(mx,my,mr+g*12,36);
    }
    /* Inner tight glow */
    glColor4f(0.95f,0.95f,1.0f,0.1f);
    circ(mx,my,mr+15,36);

    /* Main Moon Disk (Pale white/blue) */
    glColor3f(0.98f,0.98f,1.0f);
    circ(mx,my,mr,40);

    /* Craters & Dark Patches (Realistic texture hints) */
    glColor4f(0.85f,0.85f,0.88f,0.5f);
    circ(mx-18,my+15,mr*0.25f,16);
    circ(mx+25,my-15,mr*0.20f,14);
    circ(mx+10,my+25,mr*0.18f,12);
    circ(mx-25,my-25,mr*0.15f,10);
    circ(mx+35,my+10,mr*0.12f,10);

    /* Subtle highlight on the edge */
    glColor4f(1.0f,1.0f,1.0f,0.8f);
    circ(mx-mr*0.25f,my+mr*0.25f,mr*0.3f,16);

    glDisable(GL_BLEND);
}

/* ─── city skyline (night) ─── */
static void drawCity(void){
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    /* far silhouette */
    glColor3f(0.04f,0.05f,0.10f);
    float bx[]={0,75,165,260,370,455,545,640,740,840,935,1035,1120};
    float bh[]={200,260,190,300,240,175,280,215,255,195,268, 222, 195};
    float bw[]={ 80, 85, 85,100, 90, 85,100, 90, 95, 90, 95,  90,  80};
    for(int i=0;i<13;i++) rect(bx[i],230,bw[i],bh[i]);

    /* city ambient sky glow (light pollution) */
    glBegin(GL_QUADS);
    glColor4f(0.40f,0.22f,0.05f, 0.22f*cityGlow);
    glVertex2f(0,230); glVertex2f(W,230);
    glColor4f(0.0f,0.0f,0.0f,0.0f);
    glVertex2f(W,430); glVertex2f(0,430);
    glEnd();

    /* foreground buildings */
    typedef struct{ float x,y,w,h,r,g,b; int wc,wr; }Bld;
    Bld b[]={
        { 10,230,125,350, 0.08f,0.09f,0.14f, 3,8},
        {155,230,110,390, 0.06f,0.07f,0.12f, 2,10},
        {290,230, 95,300, 0.09f,0.10f,0.15f, 2,6},
        {420,230,120,360, 0.07f,0.08f,0.13f, 3,8},
        {570,230,100,310, 0.08f,0.09f,0.14f, 2,7},
        {705,230,130,370, 0.06f,0.07f,0.12f, 3,9},
        {860,230,115,330, 0.09f,0.10f,0.15f, 2,7},
        {1000,230,105,300,0.07f,0.08f,0.13f, 2,6},
    };
    int nb=8;
    for(int i=0;i<nb;i++){
        glColor3f(b[i].r,b[i].g,b[i].b);
        rect(b[i].x,b[i].y,b[i].w,b[i].h);
        /* windows */
        float ww=b[i].w/(b[i].wc*2.2f+1.0f);
        float wh2=ww*1.35f;
        float gx=(b[i].w-b[i].wc*ww)/(b[i].wc+1.0f);
        float gy2=b[i].h/(b[i].wr+1.2f);
        for(int c=0;c<b[i].wc;c++) for(int r=0;r<b[i].wr;r++){
            float wx2=b[i].x+gx*(c+1)+ww*c;
            float wy2=b[i].y+gy2*(r+0.6f);
            float on=((i*7+c*3+r*11)%5<3)?1.0f:0.2f;
            float flicker=1.0f+0.04f*sinf(T*12+i*2.3f+c+r);
            glColor4f(0.95f,0.80f,0.30f, cityGlow*on*flicker*0.55f);
            rect(wx2-1,wy2-1,ww+2,wh2+2);
            glColor3f(
                0.10f+(0.88f-0.10f)*cityGlow*on,
                0.10f+(0.72f-0.10f)*cityGlow*on,
                0.12f+(0.28f-0.12f)*cityGlow*on);
            rect(wx2,wy2,ww,wh2);
        }
        /* roof antenna */
        glColor3f(0.30f,0.32f,0.38f);
        rect(b[i].x+b[i].w*0.5f-1, b[i].y+b[i].h, 2, 18);
        /* blinking red light on tall buildings */
        if(b[i].h>340){
            float blink=0.5f+0.5f*sinf(T*1.8f+i);
            glColor4f(0.95f,0.10f,0.10f, blink*0.85f);
            circ(b[i].x+b[i].w*0.5f, b[i].y+b[i].h+18, 3.5f, 10);
        }
    }
    glDisable(GL_BLEND);
}

/* ─── STATIC road ─── */
static void drawRoad(void){
    glColor3f(0.10f,0.10f,0.12f); rect(0,0,W,230);
    /* wet road reflection */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.25f,0.18f,0.05f,0.18f*cityGlow); rect(0,0,W,230);
    /* kerb */
    glColor3f(0.28f,0.28f,0.32f); rect(0,225,W,8);

    /* STATIC road dashes (No fmodf animation here!) */
    glColor4f(0.80f,0.78f,0.15f,0.55f);
    for(int d=0;d<20;d++){
        float dx = d * 80.0f; // Fixed position
        rect(dx,100,44,5);
    }
    glDisable(GL_BLEND);
}

/* ─── street lamps ─── */
static void drawLamps(void){
    float lampX[]={95,240,420,600,780,960,1120};
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<7;i++){
        float lx=lampX[i];
        /* post */
        glColor3f(0.28f,0.28f,0.32f); rect(lx-3,225,6,105);
        glColor3f(0.28f,0.28f,0.32f); rect(lx-3,325,26,4);
        /* lamp head */
        glColor3f(0.42f,0.42f,0.46f); rect(lx+18,316,18,12);
        /* glow */
        for(int g=7;g>=1;g--){
            glColor4f(1.0f,0.84f,0.28f, 0.055f*cityGlow);
            circ(lx+27,327,g*10.0f,18);
        }
        glColor4f(1.0f,0.90f,0.38f, cityGlow*0.90f);
        rect(lx+20,317,14,10);
        /* ground light cone */
        glColor4f(1.0f,0.88f,0.30f, 0.06f*cityGlow);
        glBegin(GL_TRIANGLES);
        glVertex2f(lx+20,322); glVertex2f(lx+34,322); glVertex2f(lx+80,225);
        glEnd();
        /* reflection on wet road */
        for(int r=0;r<5;r++){
            float ry=140-r*22.0f;
            float rw=8+r*5.0f+sinf(T*1.5f+i+r)*3;
            glColor4f(1.0f,0.84f,0.28f, 0.04f*cityGlow*(1-r/5.0f));
            rect(lx+27-rw*0.5f,ry,rw,14);
        }
    }
    glDisable(GL_BLEND);
}

/* ─── Vehicles (Cars and Buses) ─── */
static void drawVehicles(void){
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    for(int i=0; i<NV; i++){
        float x = veh[i].x;
        float y = veh[i].y;
        float wRot = veh[i].wheelRot;

        if(veh[i].type == 0){
            // ================= CAR =================
            /* headlight beams */
            glColor4f(1.0f,0.98f,0.85f,0.08f); // Softened beam
            glBegin(GL_TRIANGLES);
            glVertex2f(x+80,y+16); glVertex2f(x+80,y+4); glVertex2f(x+400,y+35);
            glVertex2f(x+80,y+16); glVertex2f(x+80,y+4); glVertex2f(x+550,y+40);
            glEnd();
            /* shadow */
            glColor4f(0,0,0,0.3f);
            semiE(x, y-5, 90, 8, 16);

            /* body */
            glColor3f(veh[i].r, veh[i].g, veh[i].b); rect(x-80,y,160,30); // lower body
            glColor3f(veh[i].r*0.8f, veh[i].g*0.8f, veh[i].b*0.8f); rect(x-50,y+30,100,26); // cabin
            /* windows */
            glColor3f(0.18f,0.22f,0.32f);
            glBegin(GL_QUADS);
            glVertex2f(x-50,y+30);glVertex2f(x-50,y+56); glVertex2f(x-22,y+56);glVertex2f(x-10,y+30);
            glEnd();
            glBegin(GL_QUADS);
            glVertex2f(x+50,y+30);glVertex2f(x+50,y+56); glVertex2f(x+24,y+56);glVertex2f(x+12,y+30);
            glEnd();
            /* headlights */
            glColor4f(1.0f,0.98f,0.85f,0.95f); rect(x+66,y+8,14,10);
            for(int g=3;g>=1;g--){ glColor4f(1.0f,0.95f,0.70f, 0.08f); circ(x+73,y+13,g*8.0f,14); }
            /* taillights */
            glColor4f(0.90f,0.08f,0.08f,0.90f); rect(x-80,y+8,10,10);
            for(int g=3;g>=1;g--){ glColor4f(0.90f,0.08f,0.08f,0.08f); circ(x-75,y+13,g*6.0f,12); }

            /* wheels */
            glColor3f(0.08f,0.08f,0.08f); circ(x-48,y,20,20); circ(x+48,y,20,20);
            glColor3f(0.50f,0.50f,0.54f); circ(x-48,y,9.5f,14); circ(x+48,y,9.5f,14);
            glColor3f(0.38f,0.38f,0.42f); glLineWidth(2.0f);
            for(int k=0;k<6;k++){
                float a=wRot+k*PI/3.0f;
                glBegin(GL_LINES); glVertex2f(x-48,y); glVertex2f(x-48+cosf(a)*18,y+sinf(a)*18); glEnd();
                glBegin(GL_LINES); glVertex2f(x+48,y); glVertex2f(x+48+cosf(a)*18,y+sinf(a)*18); glEnd();
            }
            glLineWidth(1);

        } else {
            // ================= BUS =================
            /* headlight beams */
            glColor4f(1.0f,0.98f,0.85f,0.06f);
            glBegin(GL_TRIANGLES);
            glVertex2f(x+150,y+15); glVertex2f(x+150,y+5); glVertex2f(x+600,y+40);
            glEnd();
            /* shadow */
            glColor4f(0,0,0,0.3f); semiE(x, y-5, 160, 10, 16);

            /* body */
            glColor3f(veh[i].r, veh[i].g, veh[i].b);
            rect(x-150, y, 300, 80); // Long bus body

            /* passenger windows (glowing inside) */
            for(int w=0; w<7; w++){
                glColor4f(0.85f, 0.90f, 0.60f, 0.85f); // Lit window
                rect(x-140 + w*38, y+35, 28, 30);
                /* Silhouette of a passenger randomly */
                if((i+w)%3 == 0){
                    glColor4f(0.1f,0.1f,0.15f,0.9f);
                    circ(x-140 + w*38 + 14, y+45, 8, 10); // Head
                    rect(x-140 + w*38 + 4, y+35, 20, 10); // Shoulders
                }
            }
            /* Driver window */
            glColor4f(0.3f, 0.4f, 0.5f, 0.8f);
            rect(x+126, y+35, 24, 30);

            /* headlights */
            glColor4f(1.0f,0.98f,0.85f,0.95f); rect(x+140,y+5,10,12);
            for(int g=3;g>=1;g--){ glColor4f(1.0f,0.95f,0.70f, 0.08f); circ(x+145,y+11,g*10.0f,14); }
            /* taillights */
            glColor4f(0.90f,0.08f,0.08f,0.90f); rect(x-150,y+10,10,15);

            /* wheels */
            glColor3f(0.08f,0.08f,0.08f); circ(x-100,y,22,20); circ(x+100,y,22,20);
            glColor3f(0.40f,0.40f,0.44f); circ(x-100,y,10.0f,14); circ(x+100,y,10.0f,14);
            glColor3f(0.28f,0.28f,0.32f); glLineWidth(3.0f);
            for(int k=0;k<5;k++){
                float a=wRot+k*2.0f*PI/5.0f;
                glBegin(GL_LINES); glVertex2f(x-100,y); glVertex2f(x-100+cosf(a)*18,y+sinf(a)*18); glEnd();
                glBegin(GL_LINES); glVertex2f(x+100,y); glVertex2f(x+100+cosf(a)*18,y+sinf(a)*18); glEnd();
            }
            glLineWidth(1);
        }
    }
    glDisable(GL_BLEND);
}

/* ─── park / trees ─── */
static void drawPark(void){
    /* park strip */
    glColor3f(0.05f,0.10f,0.05f); rect(0,225,W,18);
    /* night trees silhouette */
    glColor3f(0.04f,0.07f,0.04f);
    float tx[]={70,180,320,470,680,830,980,1100};
    for(int i=0;i<8;i++){
        float x=tx[i],y=225,sc=55;
        rect(x-4,y,8,sc*0.6f);
        circ(x,y+sc*0.80f,sc*0.36f,18);
        circ(x,y+sc*1.00f,sc*0.28f,16);
        circ(x,y+sc*1.16f,sc*0.20f,14);
    }
}

/* ─── fireflies ─── */
static void drawFireflies(void){
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<NFF;i++){
        float glow=0.5f+0.5f*sinf(flies[i].phase*2.2f);
        glColor4f(0.62f,1.0f,0.48f, glow*0.25f);
        circ(flies[i].x,flies[i].y,7.0f,10);
        glColor4f(0.70f,1.0f,0.55f, glow*0.85f);
        circ(flies[i].x,flies[i].y,2.5f,8);
        /* trail */
        glColor4f(0.62f,1.0f,0.48f, glow*0.15f);
        glLineWidth(1.4f);
        glBegin(GL_LINES);
        glVertex2f(flies[i].x,flies[i].y);
        glVertex2f(flies[i].x-sinf(flies[i].phase*0.7f)*10,
                   flies[i].y-cosf(flies[i].phase*0.5f)*8);
        glEnd(); glLineWidth(1);
    }
    glDisable(GL_BLEND);
}

void night_update(void){
    T+=0.018f;
    cityGlow=0.55f+0.10f*sinf(T*0.3f);

    /* Vehicles Movement */
    for(int i=0; i<NV; i++){
        veh[i].x += veh[i].spd;
        veh[i].wheelRot -= veh[i].spd * 0.05f; // rotate wheels based on speed
        if(veh[i].x > W + 300) {
            veh[i].x = rf(-500, -200); // Reset position off-screen
        }
    }

    /* fireflies */
    for(int i=0;i<NFF;i++){
        flies[i].phase+=flies[i].spd;
        flies[i].x+=sinf(flies[i].phase*0.7f)*0.5f;
        flies[i].y+=cosf(flies[i].phase*0.5f)*0.4f;
        if(flies[i].x<50)    flies[i].x=50;
        if(flies[i].x>W-50)  flies[i].x=W-50;
        if(flies[i].y<130)   flies[i].y=130;
        if(flies[i].y>315)   flies[i].y=315;
    }
    /* shooting star */
    shotTimer-=0.018f;
    if(shotTimer<=0){
        shotTimer=rf(8,18);
        shotActive=1;
        shotX=rf(200,800); shotY=H-20;
    }
    if(shotActive){
        shotX+=shotVX*3.5f; shotY+=shotVY*3.5f;
        if(shotX>W+50||shotY>H+50||shotY<-50) shotActive=0;
    }
    glutPostRedisplay();
}

void night_display(void){
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    drawSky();
    drawStars();
    drawShootingStar();
    drawMoon();
    drawCity();
    drawRoad();
    drawPark();
    drawLamps();

    /* Draw multiple cars and buses */
    drawVehicles();

    drawFireflies();

    /* night atmosphere vignette */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.01f,0.02f,0.06f,0.22f); rect(0,0,W,H);

    /* HUD */
    glColor4f(0.06f,0.06f,0.18f,0.82f); rect(10,H-38,320,28);
    glColor3f(0.78f,0.85f,1.00f);
    glRasterPos2f(18,H-18);
    const char *s="NIGHT - City Under Stars & Traffic";
    while(*s) glutBitmapCharacter(GLUT_BITMAP_9_BY_15,*s++);
    glDisable(GL_BLEND);

    glutSwapBuffers();
}

void night_keyboard(unsigned char k, int x, int y){
    // Scene switches handled in main.c
    (void)k; (void)x; (void)y;
}
