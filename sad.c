/*
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║   SCENE 2 : SAD  —  "Someone Is Missing"                                 ║
 * ║   Cinematic Rain, Ripples, Memory & Melancholy                           ║
 * ║   OpenGL + GLUT  |  Language: C                                          ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ╚══════════════════════════════════════════════════════════════════════════╝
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

static float T = 0.0f;

/* ── rain drops ── */
#define NR 700
typedef struct { float x, y, vy, len, alpha; } Drop;
static Drop rain[NR];

/* ── puddles ── */
#define NP 5
static float pux[NP] = {250, 480, 650, 900, 1080};
static float puy[NP] = { 60,  50,  45,  55,   50};
static float puw[NP] = {140, 110, 150, 130,  100};

/* puddle ripples */
#define NPR 30
typedef struct { float x, y, r, alpha; int on; } Ripple;
static Ripple rip[NPR];
static float ripTimer = 0;

/* ── ground splash particles ── */
#define NSP 80
typedef struct { float x, y, vx, vy, alpha, life; int on; } Splash;
static Splash sp[NSP];
static float splashTimer = 0;

/* ── umbrella rain splash ── */
#define NUS 20
typedef struct { float ox, oy, vx, vy, alpha; int on; } USplash;
static USplash usp[NUS];

/* ── fog particles ── */
#define NFG 40
static float fgx[NFG], fgy[NFG], fgw[NFG], fgh[NFG], fga[NFG], fgvx[NFG];

/* ─── Human story state ─── */
typedef enum {
    STATE_WALKING_IN,   /* entering from right */
    STATE_APPROACHING,  /* near bench, slowing */
    STATE_SITTING,      /* stopped, looking at bench */
    STATE_PAUSED_BOLT,  /* frozen just after lightning */
    STATE_WALKING_OUT   /* leaving left */
} HumanState;

static float       hx          = 1300.0f;
static float       hwalk       = 0.0f;
static HumanState  hstate      = STATE_WALKING_IN;
static float       hstateTimer = 0.0f;
static float       hHeadDrop   = 0.0f;
static float       postBoltPause= 0.0f;

/* ─── Sitting Phase ─── */
typedef enum {
    PHASE_HEAD_DOWN,
    PHASE_GHOST_APPEAR,
    PHASE_INTERACT,
    PHASE_GHOST_FADE,
    PHASE_END
} SitPhase;

static SitPhase sitPhase = PHASE_HEAD_DOWN;
static float sitTimer = 0;

/* ── crow ── */
static float crowX     = 765.0f;
static float crowY     = 290.0f;
static float crowWing  = 0.0f;
static float crowJump  = 0.0f;
static int   crowReact = 0;
static float crowReactT= 0.0f;

/* ── lightning ── */
static float flashAlpha  = 0.0f;
static int   flashTimer  = 0;
#define NLT 8
static float ltx[NLT], lty[NLT];
static int   lightningJustFired = 0;

/* ── lamp flicker state ── */
static float lampFlicker  = 1.0f;
static int   lampDimmed   = 0;
static float lampDimTimer = 0.0f;

/* ─────────────── helpers ─────────────── */
static float rf(float a, float b) { return a + (b-a)*(rand()/(float)RAND_MAX); }
static float cl(float v, float lo, float hi) { return v<lo?lo:v>hi?hi:v; }

static void circ(float cx, float cy, float r, int n) {
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for(int i=0;i<=n;i++) { float a=2*PI*i/n; glVertex2f(cx+cosf(a)*r, cy+sinf(a)*r); }
    glEnd();
}
static void rect(float x, float y, float ww, float hh) {
    glBegin(GL_QUADS);
    glVertex2f(x,y); glVertex2f(x+ww,y); glVertex2f(x+ww,y+hh); glVertex2f(x,y+hh);
    glEnd();
}
static void tri(float x1,float y1,float x2,float y2,float x3,float y3) {
    glBegin(GL_TRIANGLES);
    glVertex2f(x1,y1); glVertex2f(x2,y2); glVertex2f(x3,y3);
    glEnd();
}
static void semiE(float cx, float cy, float rx, float ry, int n) {
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for(int i=0;i<=n;i++) { float a=PI*i/n; glVertex2f(cx+cosf(a)*rx, cy+sinf(a)*ry); }
    glEnd();
}

/* ─────────────── init ─────────────── */
void sad_initAll(void) {
    srand((unsigned)time(NULL));
    for(int i=0;i<NR;i++) {
        rain[i].x   = rf(0,W);   rain[i].y   = rf(0,H);
        rain[i].vy  = rf(18,32); rain[i].len = rf(20,40);
        rain[i].alpha = rf(0.3f,0.7f);
    }
    for(int i=0;i<NPR;i++) rip[i].on = 0;
    for(int i=0;i<NSP;i++) sp[i].on  = 0;
    for(int i=0;i<NUS;i++) usp[i].on = 0;
    for(int i=0;i<NFG;i++) {
        fgx[i]  = rf(-200,W+200); fgy[i]  = rf(50,300);
        fgw[i]  = rf(180,350);    fgh[i]  = rf(60,140);
        fga[i]  = rf(0.05f,0.15f);fgvx[i] = rf(0.3f,0.8f);
    }
    ltx[0]=600; lty[0]=H-20;
    for(int i=1;i<NLT;i++) { ltx[i]=ltx[i-1]+rf(-40,40); lty[i]=lty[i-1]-rf(60,100); }
}

/* ─────────────── sky & city background ─────────────── */
static void drawSkyAndCity(void) {
    glBegin(GL_QUADS);
    glColor3f(0.12f,0.14f,0.18f); glVertex2f(0,0);   glVertex2f(W,0);
    glColor3f(0.06f,0.08f,0.10f); glVertex2f(W,H);   glVertex2f(0,H);
    glEnd();

    glColor3f(0.08f,0.09f,0.12f);
    float bx[]={0,80,180,270,380,470,560,660,760,860,950,1060,1150};
    float bh[]={210,260,180,290,240,170,280,210,250,190,265,230,280};
    float bw[]={ 90, 90, 90,110,100, 90,110,100,100,100, 110, 110, 90};
    for(int i=0;i<13;i++) rect(bx[i],200,bw[i],bh[i]);

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<13;i++) {
        if(i%2==0) continue;
        for(int r=0;r<3;r++) {
            glColor4f(0.8f,0.7f,0.4f,0.15f);
            rect(bx[i]+30, 250+r*40, 15, 20);
        }
    }
    glDisable(GL_BLEND);
}

/* ─────────────── street & puddles ─────────────── */
static void drawGround(void) {
    glBegin(GL_QUADS);
    glColor3f(0.14f,0.15f,0.18f); glVertex2f(0,0);   glVertex2f(W,0);
    glColor3f(0.18f,0.19f,0.22f); glVertex2f(W,200);  glVertex2f(0,200);
    glEnd();
    glColor3f(0.22f,0.22f,0.25f); rect(0,195,W,12);
    glColor3f(0.15f,0.15f,0.18f); rect(0,190,W,5);
}

static void drawPuddles(void) {
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<NP;i++) {
        glColor4f(0.1f,0.12f,0.15f,0.85f);
        semiE(pux[i],puy[i],puw[i]*0.5f,12,20);

        float ref = 0.2f + flashAlpha*0.4f;
        glColor4f(0.3f,0.35f,0.45f,ref);
        semiE(pux[i],puy[i],puw[i]*0.4f,9,20);

        float dist = fabsf(pux[i]-250.0f);
        if(dist < 350) {
            float lampRef = (350-dist)/350.0f * 0.5f * lampFlicker;
            glColor4f(0.9f,0.7f,0.2f,lampRef);
            semiE(pux[i]-puw[i]*0.1f, puy[i], puw[i]*0.25f, 6, 20);
        }

        /* ── distorted human reflection in puddle nearest him ── */
        if(i==1 && hstate != STATE_WALKING_IN) {
            float rdx = pux[1] + (hx - pux[1])*0.3f;
            float waver = sinf(T*7.0f)*3.0f;
            glColor4f(0.2f,0.22f,0.28f, 0.38f + flashAlpha*0.2f);
            for(int seg=0;seg<5;seg++) {
                float sy = puy[1] - seg*2.5f;
                float sw = 6.0f - seg*0.8f;
                semiE(rdx + waver, sy, sw, 2.5f, 8);
            }
        }
    }

    glLineWidth(1.5f);
    for(int i=0;i<NPR;i++) {
        if(!rip[i].on) continue;
        glColor4f(0.7f,0.8f,0.9f, rip[i].alpha*0.6f);
        glBegin(GL_LINE_LOOP);
        for(int j=0;j<20;j++) {
            float a=2*PI*j/20;
            glVertex2f(rip[i].x+cosf(a)*rip[i].r, rip[i].y+sinf(a)*rip[i].r*0.3f);
        }
        glEnd();
    }
    glLineWidth(1);
    glDisable(GL_BLEND);
}

/* ─────────────── ground splash particles ─────────────── */
static void drawGroundSplash(void) {
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<NSP;i++) {
        if(!sp[i].on) continue;
        glColor4f(0.65f,0.75f,0.9f, sp[i].alpha);
        circ(sp[i].x, sp[i].y, 1.5f, 5);
    }
    glDisable(GL_BLEND);
}

/* ─────────────── streetlamp & bench ─────────────── */
static void drawStreetLamp(float x, float y) {
    glColor3f(0.08f,0.08f,0.1f);
    rect(x-5, y, 10, 260);
    rect(x-12, y, 24, 15);
    rect(x-20, y+250, 60, 12);

    float f = lampFlicker;
    glColor4f(1.0f,0.85f,0.3f, 0.9f*f);
    circ(x+20, y+245, 8, 12);

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int g=1;g<=8;g++) {
        glColor4f(1.0f,0.75f,0.2f, 0.06f*f);
        circ(x+20, y+245, g*18, 24);
    }
    glColor4f(1.0f,0.8f,0.3f, 0.12f*f);
    glBegin(GL_TRIANGLES);
    glVertex2f(x+20, y+240); glVertex2f(x-180, 0); glVertex2f(x+220, 0);
    glEnd();
    glDisable(GL_BLEND);
}

static void drawBench(float x, float y) {
    /* wet dark wood */
    glColor3f(0.10f,0.07f,0.04f);
    rect(x-20, y,    4, 20); rect(x+16, y,    4, 20);
    rect(x-25, y+20, 50, 5);
    rect(x-25, y+35, 50, 4); rect(x-25, y+42, 50, 4);
    rect(x-18, y+20, 4, 25); rect(x+14, y+20, 4, 25);

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(1.5f);
    glColor3f(0.08f,0.06f,0.03f);
    glBegin(GL_LINES);
    glVertex2f(x+8, y+35); glVertex2f(x+8, y+22);
    glVertex2f(x+16,y+35); glVertex2f(x+16,y+22);
    glEnd(); glLineWidth(1);

    glDisable(GL_BLEND);
}

/* ─────────────── bench umbrella with wind ─────────────── */
static void drawBenchUmbrella(float bx, float by) {
    /* Wind sway: gentle oscillation driven by T, plus a small rain-gust spike */
    float windBase  = sinf(T * 1.2f) * 4.0f + sinf(T * 2.7f) * 2.0f;
    float gustSpike = sinf(T * 8.0f) * 0.8f;   /* fast micro-flutter */
    float sway      = windBase + gustSpike;       /* total handle lean */

    /* HANDLE — lean follows sway */
    glColor3f(0.1f,0.1f,0.1f);
    glLineWidth(2.5f);
    glBegin(GL_LINES);
    glVertex2f(bx - 20,        by + 25);
    glVertex2f(bx - 10 + sway, by + 60);
    glEnd();
    glLineWidth(1);

    /* CANOPY — pivots around handle tip, tilts with sway */
    float canopyTilt = -20.0f + sway * 1.5f;   /* base tilt + wind influence */

    glPushMatrix();
    glTranslatef(bx - 10 + sway, by + 60, 0);
    glRotatef(canopyTilt, 0, 0, 1);

    glColor3f(0.05f, 0.05f, 0.08f);
    semiE(0, 0, 25, 10, 20);

    /* subtle canopy drip tips that jiggle */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for(int i = 0; i < 5; i++) {
        float ta = PI * i / 4.0f;
        float tx = cosf(ta) * 25.0f;
        float ty = sinf(ta) * 10.0f;
        float drip = sinf(T * 3.5f + i * 1.1f) * 1.5f;
        glColor4f(0.55f, 0.65f, 0.82f, 0.55f);
        circ(tx, ty + drip, 1.8f, 6);
    }
    glDisable(GL_BLEND);

    glPopMatrix();
}

/* ─────────────── dead tree & crow ─────────────── */
static void drawBareTree(float x, float y, float sc) {
    glColor3f(0.12f,0.10f,0.08f);
    rect(x-sc*0.06f, y, sc*0.12f, sc*0.65f);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex2f(x,y+sc*0.65f); glVertex2f(x-sc*0.35f,y+sc*0.95f);
    glVertex2f(x,y+sc*0.65f); glVertex2f(x+sc*0.3f, y+sc*0.85f);
    glEnd();
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(x-sc*0.35f,y+sc*0.95f); glVertex2f(x-sc*0.55f,y+sc*1.15f);
    glVertex2f(x-sc*0.35f,y+sc*0.95f); glVertex2f(x-sc*0.15f,y+sc*1.15f);
    glVertex2f(x+sc*0.3f, y+sc*0.85f); glVertex2f(x+sc*0.5f, y+sc*1.1f);
    glVertex2f(x,y+sc*0.5f);           glVertex2f(x-sc*0.25f,y+sc*0.75f);
    glEnd(); glLineWidth(1);
}

static void drawCrow(float x, float y) {
    float jy = y - crowJump;

    glColor3f(0.05f,0.05f,0.05f);
    circ(x, jy, 8, 12);
    tri(x+5, jy, x+25, jy-5, x+25, jy+2);
    circ(x-6, jy+6, 5, 10);
    tri(x-10, jy+7, x-16, jy+5, x-10, jy+3);

    if(crowReact) {
        float wa = crowWing * 18.0f;
        glPushMatrix();
        glTranslatef(x, jy, 0);
        glRotatef(wa, 0,0,1);
        glColor3f(0.06f,0.06f,0.06f);
        tri(-2,-2, -18,-12, -4, 4);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(x, jy, 0);
        glRotatef(-wa, 0,0,1);
        glColor3f(0.06f,0.06f,0.06f);
        tri(2,-2, 18,-12, 4, 4);
        glPopMatrix();
    }
}

/* ─────────────── ghost memory silhouette ─────────────── */
static void drawGhostGirl(float bx, float by)
{
    if(hstate != STATE_SITTING) return;

    float alpha = 0;

    if(sitPhase == PHASE_GHOST_APPEAR)
        alpha = cl(sitTimer / 1.5f, 0, 1);
    else if(sitPhase == PHASE_INTERACT)
        alpha = 1.0f;
    else if(sitPhase == PHASE_GHOST_FADE)
        alpha = 1.0f - cl(sitTimer / 2.0f, 0, 1);
    else return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float gx = hx - 38.0f;
    float gy = 180.0f;

    /* ── FEET anchor ── */
    glColor4f(0.63f, 0.72f, 0.94f, alpha * 0.28f);
    semiE(gx - 4, gy + 1, 3, 1.5f, 10);
    semiE(gx + 4, gy + 1, 3, 1.5f, 10);

    /* ── LEGS ── */
    glColor4f(0.67f, 0.76f, 0.96f, alpha * 0.35f);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex2f(gx - 4, gy + 6);   /* waist */
    glVertex2f(gx - 4, gy + 1);   /* ankle*/
    glVertex2f(gx + 4, gy + 6);
    glVertex2f(gx + 4, gy + 1);
    glEnd();
    glLineWidth(1.0f);

    /* ── SKIRT ── */
    glBegin(GL_POLYGON);
    glVertex2f(gx - 10, gy + 30);
    glVertex2f(gx + 10, gy + 30);
    glVertex2f(gx + 16, gy + 10);
    glVertex2f(gx,      gy + 4);
    glVertex2f(gx - 16, gy + 10);
    glEnd();

    /* ── TORSO ── */
    glColor4f(0.63f, 0.73f, 0.96f, alpha * 0.35f);
    rect(gx - 6, gy + 30, 12, 14);

    /* ── NECK ── */
    glColor4f(0.70f, 0.78f, 0.98f, alpha * 0.38f);
    rect(gx - 2, gy + 44, 4, 4);

    /* ── HEAD ── */
    glColor4f(0.75f, 0.83f, 1.0f, alpha * 0.55f);
    circ(gx, gy + 52, 7, 14);

    /* ── RIGHT ARM reaching toward man ── */
    if(sitPhase == PHASE_INTERACT)
    {
        float reach = 14.0f + sinf(T * 3.0f) * 2.0f;
        glColor4f(0.82f, 0.88f, 1.0f, alpha);
        glLineWidth(2.5f);
        glBegin(GL_LINES);
        glVertex2f(gx + 6,          gy + 40);
        glVertex2f(gx + 6 + reach,  gy + 38);
        glEnd();
        glLineWidth(1.0f);
        circ(gx + 6 + reach, gy + 38, 2.5f, 10);
    }
    else
    {
        glColor4f(0.70f, 0.80f, 0.98f, alpha * 0.38f);
        glLineWidth(2.5f);
        glBegin(GL_LINES);
        glVertex2f(gx + 6, gy + 40);
        glVertex2f(gx + 12, gy + 32);
        glEnd();
        glLineWidth(1.0f);
    }

    /* ── GLOW AURA ── */
    glColor4f(0.59f, 0.71f, 1.0f, alpha * 0.05f);
    for(int g = 1; g <= 3; g++)
        circ(gx, gy + 31, g * 12, 18);

    glDisable(GL_BLEND);
}

static void drawUmbrellaSplash(void) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    for(int i=0;i<NUS;i++) {
        if(!usp[i].on) continue;
        glColor4f(0.7f,0.8f,0.95f, usp[i].alpha);
        circ(usp[i].ox + usp[i].vx*2,
             usp[i].oy + usp[i].vy*2,
             1.2f, 5);
    }

    glDisable(GL_BLEND);
}

/* ─────────────── melancholic human ─────────────── */
static void drawSadHuman(float x, float y, float walk) {
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(0,0,0,0.25f);
    semiE(x, y-2, 20, 6, 16);

    float dk = 0.15f;

    int isWalking = (hstate == STATE_WALKING_IN || hstate == STATE_WALKING_OUT
                     || hstate == STATE_APPROACHING);
    float la = isWalking ? sinf(walk)*14 : 0;
    glColor3f(dk,dk,dk+0.05f); glLineWidth(4.5f);
    glBegin(GL_LINES);
    glVertex2f(x-2,y+20); glVertex2f(x-2+la, y);
    glVertex2f(x+2,y+20); glVertex2f(x+2-la, y);
    glEnd(); glLineWidth(1);

    float hunch = 12.0f + hHeadDrop * 10.0f;
    glPushMatrix();
    glTranslatef(x, y+20, 0);
    glRotatef(hunch, 0,0,1);
    glColor3f(dk,dk+0.02f,dk+0.05f); rect(-8, 0, 16, 25);
    float headAngle = hHeadDrop * 20.0f;
    glPushMatrix();
    glTranslatef(0, 25, 0);
    glRotatef(headAngle, 0,0,1);
    glColor3f(0.6f,0.45f,0.35f); circ(0, 7, 7, 12);
    glPopMatrix();
    glPopMatrix();

    glColor3f(0.1f,0.1f,0.1f); glLineWidth(2.5f);
    float tiltOff = hHeadDrop * 5.0f;
    glBegin(GL_LINES);
    glVertex2f(x+5, y+35); glVertex2f(x+15+tiltOff, y+75);
    glEnd(); glLineWidth(1);

    float ux = x + 15 + tiltOff;
    float uy = y + 75;
    glPushMatrix();
    glTranslatef(ux, uy, 0);
    glRotatef(-15 - hHeadDrop*5, 0,0,1);
    glColor3f(0.08f,0.08f,0.08f); semiE(0,0,32,12,20);
    glColor3f(0.05f,0.05f,0.05f);
    for(int i=0;i<8;i++) { float a2=PI*i/7; circ(cosf(a2)*32, sinf(a2)*12, 3, 8); }
    glPopMatrix();

    glDisable(GL_BLEND);

    drawUmbrellaSplash();
}

/* ─────────────── rain & fog ─────────────── */
static void drawRain(void) {
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(1.2f);
    for(int i=0;i<NR;i++) {
        glColor4f(0.6f,0.7f,0.85f, rain[i].alpha);
        glBegin(GL_LINES);
        glVertex2f(rain[i].x, rain[i].y);
        glVertex2f(rain[i].x - rain[i].len*0.15f, rain[i].y - rain[i].len);
        glEnd();
    }
    glLineWidth(1);
    glDisable(GL_BLEND);
}

static void drawFog(void) {
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<NFG;i++) {
        glColor4f(0.35f,0.38f,0.45f, fga[i]);
        semiE(fgx[i],fgy[i],fgw[i],fgh[i],24);
    }
    glDisable(GL_BLEND);
}

/* ─────────────── cinematic lightning ─────────────── */
static void makeLightning(void) {
    float bx = rf(300,900);
    ltx[0] = bx; lty[0] = H-20;
    for(int i=1;i<NLT;i++) {
        ltx[i] = ltx[i-1] + rf(-40,40);
        lty[i] = lty[i-1] - rf(60,100);
    }
}

static void drawLightning(void) {
    if(flashAlpha < 0.01f) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.85f,0.92f,1.0f, flashAlpha*0.35f);
    rect(0,0,W,H);
    glColor4f(0.9f,0.95f,1.0f, flashAlpha);
    glLineWidth(3.0f);
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<NLT;i++) glVertex2f(ltx[i],lty[i]);
    glEnd();
    glColor4f(0.6f,0.75f,1.0f, flashAlpha*0.3f);
    glLineWidth(12.0f);
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<NLT;i++) glVertex2f(ltx[i],lty[i]);
    glEnd(); glLineWidth(1);
    glDisable(GL_BLEND);
}


void sad_update(void) {
    T += 0.02f;
    lightningJustFired = 0;

    /* ── rain ── */
    for(int i=0;i<NR;i++) {
        rain[i].y -= rain[i].vy;
        rain[i].x -= rain[i].vy * 0.15f;
        if(rain[i].y < -rain[i].len) {
            rain[i].y = H+5; rain[i].x = rf(-100,W+100);
        }
    }

    /* ── fog drift ── */
    for(int i=0;i<NFG;i++) {
        fgx[i] -= fgvx[i];
        if(fgx[i] < -300) { fgx[i] = W+300; fgy[i] = rf(50,300); }
    }

    /* ── puddle ripples ── */
    ripTimer += 1.0f;
    if(ripTimer > 6) {
        ripTimer = 0;
        int p = rand()%NP;
        for(int i=0;i<NPR;i++) {
            if(!rip[i].on) {
                rip[i].x     = pux[p] + rf(-puw[p]*0.4f, puw[p]*0.4f);
                rip[i].y     = puy[p] + rf(-4,4);
                rip[i].r     = 1.0f; rip[i].alpha = 0.85f; rip[i].on = 1;
                break;
            }
        }
    }
    for(int i=0;i<NPR;i++) {
        if(rip[i].on) {
            rip[i].r     += 0.8f;
            rip[i].alpha -= 0.025f;
            if(rip[i].alpha <= 0) rip[i].on = 0;
        }
    }

    /* ── ground splash particles ── */
    splashTimer += 1.0f;
    if(splashTimer > 3) {
        splashTimer = 0;
        for(int i=0;i<NSP;i++) {
            if(!sp[i].on) {
                sp[i].x     = rf(0, W);
                sp[i].y     = rf(190, 207);
                sp[i].vx    = rf(-2.5f, 2.5f);
                sp[i].vy    = rf(1.0f, 3.5f);
                sp[i].alpha = rf(0.5f, 0.9f);
                sp[i].life  = 0;
                sp[i].on    = 1;
                break;
            }
        }
    }
    for(int i=0;i<NSP;i++) {
        if(sp[i].on) {
            sp[i].x    += sp[i].vx * 0.4f;
            sp[i].y    += sp[i].vy * 0.3f;
            sp[i].life += 1.0f;
            sp[i].alpha -= 0.045f;
            if(sp[i].alpha <= 0) sp[i].on = 0;
        }
    }

    /* ── umbrella splashes ── */
    if(hstate != STATE_SITTING) {
        if(rand()%4 == 0) {
            float ux = hx + 15;
            float uy = 180 + 75;
            for(int i=0;i<NUS;i++) {
                if(!usp[i].on) {
                    float ea = rf(0, PI);
                    usp[i].ox    = ux + cosf(ea)*32;
                    usp[i].oy    = uy + sinf(ea)*12;
                    usp[i].vx    = cosf(ea)*rf(1,3);
                    usp[i].vy    = sinf(ea)*rf(0.5f,2) - 1.0f;
                    usp[i].alpha = rf(0.6f, 0.9f);
                    usp[i].on    = 1;
                    break;
                }
            }
        }
    }
    for(int i=0;i<NUS;i++) {
        if(usp[i].on) {
            usp[i].ox    += usp[i].vx * 0.3f;
            usp[i].oy    -= usp[i].vy * 0.3f;
            usp[i].alpha -= 0.06f;
            if(usp[i].alpha <= 0) usp[i].on = 0;
        }
    }

    /* ────────── HUMAN STORY STATE MACHINE ────────── */
    if(postBoltPause > 0) {
        postBoltPause -= 1.0f;
        if(postBoltPause <= 0 && hstate == STATE_PAUSED_BOLT) {
            hstate      = STATE_SITTING;
            hstateTimer = 0;
        }
    }

    hstateTimer += 0.02f;

    switch(hstate) {
    case STATE_WALKING_IN:
        hwalk += 0.035f;
        hx    -= 0.9f;
        if(hx < 440) { hstate = STATE_APPROACHING; hstateTimer = 0; }
        break;

    case STATE_APPROACHING:
        hwalk += 0.018f;
        hx    -= 0.35f;
        if(hx < 380) {
            hstate     = STATE_SITTING;
            hstateTimer = 0;
        }
        break;

    case STATE_SITTING:

    sitTimer += 0.02f;

    switch(sitPhase){

    case PHASE_HEAD_DOWN:
        hHeadDrop = cl(sitTimer / 2.0f, 0, 1);
        if(sitTimer > 2.0f){
            sitPhase = PHASE_GHOST_APPEAR;
            sitTimer = 0;
        }
        break;

    case PHASE_GHOST_APPEAR:
        if(sitTimer > 1.5f){
            sitPhase = PHASE_INTERACT;
            sitTimer = 0;
        }
        break;

    case PHASE_INTERACT:
        if(sitTimer > 2.0f){
            sitPhase = PHASE_GHOST_FADE;
            sitTimer = 0;
        }
        break;

    case PHASE_GHOST_FADE:
        if(sitTimer > 2.0f){
            sitPhase = PHASE_END;
            sitTimer = 0;
        }
        break;

    case PHASE_END:
        hstate = STATE_WALKING_OUT;
        sitPhase = PHASE_HEAD_DOWN;
        sitTimer = 0;
        break;
    }

    break;

    case STATE_PAUSED_BOLT:
        break;

    case STATE_WALKING_OUT:
        hwalk += 0.038f;
        hx    -= 0.8f;
        if(hx < -180) {
            hx      = W + 150;
            hstate  = STATE_WALKING_IN;
            hstateTimer = 0;
            hHeadDrop   = 0;
        }
        break;
    }

    /* ── streetlamp flicker ── */
    if(lampDimmed) {
        lampDimTimer -= 1.0f;
        if(lampDimTimer <= 0) lampDimmed = 0;
        lampFlicker = 0.15f + rf(0,0.1f);
    } else {
        float base = 0.85f + 0.15f*sinf(T*12.0f);
        if(rand()%100 > 92) base *= 0.3f;
        lampFlicker = base;
    }
    if(flashAlpha > 0.3f) lampFlicker *= 0.4f + 0.6f*sinf(T*35.0f);

    /* ── lightning ── */
    if(flashAlpha > 0) flashAlpha -= 0.04f;
    flashAlpha = cl(flashAlpha, 0, 1);
    flashTimer++;
    if(flashTimer > 350 + rand()%250) {
        flashTimer         = 0;
        flashAlpha         = 1.0f;
        lightningJustFired = 1;
        makeLightning();

        lampDimmed   = 1;
        lampDimTimer = 45 + rand()%30;

        crowReact  = 1;
        crowReactT = 0;

        if(hstate == STATE_SITTING) {
            hstate       = STATE_PAUSED_BOLT;
            postBoltPause = 80 + rand()%40;
        }
    }

    if(crowReact) {
        crowReactT += 0.15f;
        crowWing    = sinf(crowReactT * 8.0f);
        crowJump    = fabsf(sinf(crowReactT * 4.0f)) * 10.0f;
        if(crowReactT > 2.5f) {
            crowReact = 0;
            crowWing  = 0;
            crowJump  = 0;
        }
    }

    glutPostRedisplay();
}

/* ═══════════════════════════════════════
   DISPLAY
   ═══════════════════════════════════════ */
void sad_display(void) {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    drawSkyAndCity();
    drawLightning();
    drawFog();

    drawGround();
    drawBench(380, 205);
    drawBenchUmbrella(380, 205);

    drawBareTree(150, 205, 80);
    drawBareTree(800, 200, 95);
    drawBareTree(1050, 205, 75);

    drawCrow(crowX, crowY);

    drawStreetLamp(250, 205);

    drawPuddles();
    drawGroundSplash();

    drawGhostGirl(380, 205);

    drawSadHuman(hx, 180, hwalk);
    drawRain();

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.02f,0.02f,0.05f,0.45f); rect(0,0,W,H);

    glColor4f(0.12f,0.15f,0.25f,0.85f); rect(10,H-38,340,28);
    glColor3f(0.8f,0.85f,1.0f);
    glRasterPos2f(18, H-18);
    const char *s = "SAD - Rainy Night & Melancholy";
    while(*s) glutBitmapCharacter(GLUT_BITMAP_9_BY_15, *s++);
    glDisable(GL_BLEND);

    glutSwapBuffers();
}

void sad_keyboard(unsigned char k, int x, int y) {
    (void)k; (void)x; (void)y;
}
