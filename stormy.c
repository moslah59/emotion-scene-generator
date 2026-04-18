/*
 * ╔══════════════════════════════════════════════════════════════════╗
 * ║   SCENE 5 : STORMY  —  Cinematic Storm, Destruction & Rebirth    ║
 * ║   Phases: Calm → Sway/Wind → Break → Rain/Flood → Rebuild → Done ║
 * ║   OpenGL + GLUT  |  Language: C                                 ║
 * ╠══════════════════════════════════════════════════════════════════╣
 * ║   Controlled by master main.c | Auto-restarts on scene switch    ║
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

/* ── Window ── */
#define W  1200
#define H  700
#define PI 3.14159265f

/* ── Global Time ── */
static float T        = 0.0f;   /* animation clock, increments each frame  */
static float realTime = 0.0f;   /* seconds elapsed (30 s loop)              */
static int   lastDrawTime = 0;

static float stormPhase = 0.0f;   /* 0.0 → 6.0 continuous  */
static float windStr    = 0.0f;   /* 0 → 1                  */
static float skyDark    = 0.0f;   /* 0 → 1                  */
static float rainAlpha  = 0.0f;
static float floodLevel = 0.0f;   /* flood water height px   */
static float dustAlpha  = 1.0f;

/* ── Helpers ── */
static float rf(float a, float b){ return a + (b-a)*(rand()/(float)RAND_MAX); }
static float cl01(float v){ return v<0?0:v>1?1:v; }
static float clamp(float v, float lo, float hi){ return v<lo?lo:v>hi?hi:v; }
static float lerp(float a, float b, float t){ return a + (b-a)*t; }

static void drawRect(float x, float y, float w, float h){
    glBegin(GL_QUADS);
    glVertex2f(x,y); glVertex2f(x+w,y); glVertex2f(x+w,y+h); glVertex2f(x,y+h);
    glEnd();
}
static void drawTri(float x1,float y1,float x2,float y2,float x3,float y3){
    glBegin(GL_TRIANGLES);
    glVertex2f(x1,y1); glVertex2f(x2,y2); glVertex2f(x3,y3);
    glEnd();
}
static void drawCirc(float cx, float cy, float r, int n){
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for(int i=0;i<=n;i++){ float a=2*PI*i/n; glVertex2f(cx+cosf(a)*r, cy+sinf(a)*r); }
    glEnd();
}
static void gradRect(float x,float y,float w,float h,
                     float r1,float g1,float b1,
                     float r2,float g2,float b2){
    glBegin(GL_QUADS);
    glColor3f(r1,g1,b1); glVertex2f(x,y);     glVertex2f(x+w,y);
    glColor3f(r2,g2,b2); glVertex2f(x+w,y+h); glVertex2f(x,y+h);
    glEnd();
}

/* ════════════════════════════════
   CLOUDS  (10 clouds)
   ════════════════════════════════ */
#define NCLOUD 10
static float cloudX[NCLOUD], cloudY[NCLOUD], cloudW[NCLOUD], cloudSpd[NCLOUD];

static void initClouds(){
    for(int i=0;i<NCLOUD;i++){
        cloudX[i]   = rf(0, W);
        cloudY[i]   = rf(560, 660);
        cloudW[i]   = rf(80, 130);
        cloudSpd[i] = rf(0.4f, 1.0f);
    }
}
static void drawCloud(float cx, float cy, float r, float bright){
    glColor3f(bright, bright, bright);
    drawCirc(cx,       cy,       r,      20);
    drawCirc(cx-r*0.6f, cy-r*0.2f, r*0.7f, 16);
    drawCirc(cx+r*0.6f, cy-r*0.2f, r*0.7f, 16);
    /* solid base to hide the circle joints */
    glColor3f(bright*0.9f, bright*0.9f, bright*0.95f);
    drawRect(cx-r*1.25f, cy-r*0.8f, r*2.5f, r*0.8f);
}

/* ════════════════════════════════
   RAIN  (500 drops)
   ════════════════════════════════ */
#define NRAIN 500
typedef struct{ float x,y,spd,len,alpha; } Drop;
static Drop rain[NRAIN];

static void initRain(){
    for(int i=0;i<NRAIN;i++){
        rain[i].x     = rf(0, W);
        rain[i].y     = rf(0, H);
        rain[i].spd   = rf(20, 40);
        rain[i].len   = rf(15, 35);
        rain[i].alpha = rf(0.4f, 0.9f);
    }
}

/* ════════════════════════════════
   LIGHTNING
   ════════════════════════════════ */
static float boltX[2][10], boltY[2][10];
static float boltAlpha = 0.0f, flashWhite = 0.0f;
static float shakeX = 0.0f, shakeY = 0.0f;

static void makeBolt(int b){
    boltX[b][0] = rf(150, 1050);
    boltY[b][0] = H;
    for(int s=1;s<10;s++){
        boltX[b][s] = boltX[b][s-1] + rf(-40, 40);
        boltY[b][s] = boltY[b][s-1] - rf(40, 80);
    }
}

/* ════════════════════════════════
   DUST PARTICLES  (50)
   ════════════════════════════════ */
#define NDUST 50
static float dstX[NDUST], dstY[NDUST], dstSpd[NDUST], dstA[NDUST], dstPh[NDUST];

static void initDust(){
    for(int i=0;i<NDUST;i++){
        dstX[i]  = rf(0, W);
        dstY[i]  = rf(30, 280);
        dstSpd[i]= rf(2, 5);
        dstA[i]  = rf(0.3f, 0.7f);
        dstPh[i] = rf(0, 2*PI);
    }
}

/* ════════════════════════════════
   TREES  (10 trees)
   ════════════════════════════════
   Types: 0=Palm, 1=Coconut, 2=Mango, 3=Pine
   dmg:   0=NoDmg, 1=BranchBreak, 2=Uproot
*/
#define NTREE 10
static float treeX[NTREE]     = {70, 170, 300, 430, 560, 640, 760, 870, 1000, 1110};
static int   treeType[NTREE]  = {0,  1,   2,   3,   0,   1,   2,   3,   0,    1  };
/* 4 palm=0, 2 coconut=1, 2 mango=2, 2 pine=3 */
static int   treeDmg[NTREE]   = {0,  2,   1,   0,   2,   0,   1,   0,   0,    2  };
static float treeBend[NTREE];
static float treeBreakT[NTREE];
static int   treeBroke[NTREE];
static int   treePlanted[NTREE];

/* ════════════════════════════════
   BUILDINGS  (3 concrete + 2 huts)
   ════════════════════════════════ */
/* Concrete buildings (survive storm) */
static float bldX[3] = {120, 520, 920};

/* Huts */
static float hutX[2] = {340, 740};
static int   hutBroke[2];
static float hutRoofX[2], hutRoofY[2], hutRoofRot[2];

/* ════════════════════════════════
   FOOTBALL FIELD  (center-ish)
   ════════════════════════════════ */
#define FIELD_X  230.0f
#define FIELD_Y    0.0f
#define FIELD_W  740.0f
#define FIELD_H  170.0f

static int   goalBroke = 0;
static float goalRoofRot = 0.0f;   /* right goalpost tilts & flies */
static float goalRoofX   = 0.0f;
static float goalRoofY   = 0.0f;

/* ════════════════════════════════
   PEOPLE  (10)
   ════════════════════════════════
   state: 0=Walk, 1=Running, 2=Hidden, 3=GoRepair, 4=Working, 5=Normal
*/
#define NPERSON 10
typedef struct{
    float x, y, vx, walkCycle;
    int   state;
    float targetX;
    int   taskType;  /* 1=FixHut0, 2=FixHut1, 3=PlantTree, 4=ClearDebris */
    int   taskIdx;
} Person;
static Person people[NPERSON];

/* ════════════════════════════════
   BIRDS  (15)
   ════════════════════════════════ */
#define NBIRD 15
typedef struct{
    float x, y, vx, vy, flapT;
    int   fleeing;   /* 0=normal, 1=fleeing, 2=hiding, 3=returning */
} Bird;
static Bird birds[NBIRD];

/* ── Sky & Sun ── */
static void drawSky(){
    float clear = 0.0f;
    if(stormPhase > 4.0f) clear = cl01((stormPhase - 4.0f) / 2.0f);

    float tR, tG, tB, bR, bG, bB;
    if(stormPhase < 4.0f){
        tR = lerp(0.40f, 0.04f, skyDark);
        tG = lerp(0.62f, 0.06f, skyDark);
        tB = lerp(0.92f, 0.10f, skyDark);
        bR = lerp(0.60f, 0.08f, skyDark);
        bG = lerp(0.82f, 0.12f, skyDark);
        bB = lerp(0.95f, 0.18f, skyDark);
    } else {
        tR = lerp(0.04f, 0.40f, clear);
        tG = lerp(0.06f, 0.62f, clear);
        tB = lerp(0.10f, 0.92f, clear);
        bR = lerp(0.08f, 0.60f, clear);
        bG = lerp(0.12f, 0.82f, clear);
        bB = lerp(0.18f, 0.95f, clear);
    }
    gradRect(0, 0, W, H, bR,bG,bB, tR,tG,tB);

    /* Sun — visible in calm & recovery */
    float sunAlpha = 0.0f;
    if(stormPhase < 1.0f)       sunAlpha = 1.0f - stormPhase;
    else if(stormPhase > 4.0f)  sunAlpha = cl01((stormPhase - 4.0f) / 1.5f);

    if(sunAlpha > 0.01f){
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1.0f, 0.95f, 0.35f, sunAlpha); drawCirc(200, 610, 55, 30);
        glColor4f(1.0f, 1.0f, 0.8f, sunAlpha*0.35f); drawCirc(200, 610, 85, 30);
        glDisable(GL_BLEND);
    }
}

/* ── Mountain ── */
static void drawMountain(){
    float t = cl01(stormPhase / 2.0f);
    float mr = lerp(0.28f, 0.07f, t);
    float mg = lerp(0.48f, 0.09f, t);
    float mb = lerp(0.32f, 0.11f, t);
    if(stormPhase > 4.0f){
        float c = cl01((stormPhase-4.0f)/2.0f);
        mr = lerp(mr, 0.3f, c); mg = lerp(mg, 0.55f, c); mb = lerp(mb, 0.35f, c);
    }
    glColor3f(mr, mg, mb);
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(0,   230); glVertex2f(0,   410);
    glVertex2f(180, 230); glVertex2f(260, 420);
    glVertex2f(430, 230); glVertex2f(580, 390);
    glVertex2f(720, 230); glVertex2f(890, 430);
    glVertex2f(1040,230); glVertex2f(W,   380);
    glVertex2f(W,   230);
    glEnd();
}

/* ── Ground ── */
static void drawGround(){
    float gr = lerp(0.22f, 0.12f, skyDark);
    float gg = lerp(0.55f, 0.22f, skyDark);
    float gb = lerp(0.18f, 0.12f, skyDark);
    if(stormPhase > 4.0f){
        float c = cl01((stormPhase-4.0f)/2.0f);
        gr = lerp(gr, 0.30f, c);
        gg = lerp(gg, 0.65f, c);
        gb = lerp(gb, 0.22f, c);
    }
    /* Ground */
    glBegin(GL_QUADS);
    glColor3f(gr,  gg,  gb );  glVertex2f(0,0);   glVertex2f(W,0);
    glColor3f(gr*.8f,gg*.8f,gb*.8f); glVertex2f(W,230); glVertex2f(0,230);
    glEnd();
}

/* ── Football Field ── */
static void drawField(){
    float dk = 1.0f - skyDark*0.5f;

    /* Grass */
    glColor3f(0.15f*dk, 0.50f*dk, 0.15f*dk);
    drawRect(FIELD_X, FIELD_Y, FIELD_W, FIELD_H);
    /* Lines */
    glColor3f(0.85f*dk, 0.85f*dk, 0.85f*dk);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(FIELD_X+10, FIELD_Y+10); glVertex2f(FIELD_X+FIELD_W-10, FIELD_Y+10);
    glVertex2f(FIELD_X+FIELD_W-10, FIELD_Y+FIELD_H-10); glVertex2f(FIELD_X+10, FIELD_Y+FIELD_H-10);
    glEnd();
    /* Center circle */
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<30;i++){
        float a=2*PI*i/30;
        glVertex2f(FIELD_X+FIELD_W/2+cosf(a)*35, FIELD_Y+FIELD_H/2+sinf(a)*25);
    }
    glEnd();
    /* Center line */
    glBegin(GL_LINES);
    glVertex2f(FIELD_X+FIELD_W/2, FIELD_Y+10);
    glVertex2f(FIELD_X+FIELD_W/2, FIELD_Y+FIELD_H-10);
    glEnd();
    glLineWidth(1.0f);

    /* Left Goalpost */
    glColor3f(0.9f*dk, 0.9f*dk, 0.9f*dk);
    glLineWidth(4.0f);
    glBegin(GL_LINE_STRIP);
    glVertex2f(FIELD_X+10,  FIELD_Y+FIELD_H*0.25f);
    glVertex2f(FIELD_X-15,  FIELD_Y+FIELD_H*0.25f);
    glVertex2f(FIELD_X-15,  FIELD_Y+FIELD_H*0.75f);
    glVertex2f(FIELD_X+10,  FIELD_Y+FIELD_H*0.75f);
    glEnd();

    /* Right Goalpost — flies away during storm */
    glPushMatrix();
    glTranslatef(FIELD_X+FIELD_W + goalRoofX, FIELD_Y + goalRoofY, 0);
    glRotatef(goalRoofRot, 0, 0, 1);
    glBegin(GL_LINE_STRIP);
    glVertex2f(-10,  FIELD_H*0.25f);
    glVertex2f( 15,  FIELD_H*0.25f);
    glVertex2f( 15,  FIELD_H*0.75f);
    glVertex2f(-10,  FIELD_H*0.75f);
    glEnd();
    glLineWidth(1.0f);
    glPopMatrix();
}

/* ── Buildings ── */
static void drawBuildings(){
    float dk = 1.0f - skyDark*0.5f;

    /* 3 Concrete Buildings — survive storm */
    float bH[3] = {200, 240, 190};
    float bW[3] = {130, 160, 140};
    float bR[3] = {0.58f, 0.65f, 0.55f};
    float bG[3] = {0.62f, 0.60f, 0.65f};
    float bBc[3]= {0.68f, 0.55f, 0.60f};

    for(int i=0;i<3;i++){
        /* Wall */
        glColor3f(bR[i]*dk, bG[i]*dk, bBc[i]*dk);
        drawRect(bldX[i], 230, bW[i], bH[i]);
        /* Roof */
        glColor3f(0.35f*dk, 0.28f*dk, 0.22f*dk);
        drawTri(bldX[i]-8, 230+bH[i], bldX[i]+bW[i]/2, 230+bH[i]+50, bldX[i]+bW[i]+8, 230+bH[i]);
        /* Door */
        glColor3f(0.18f*dk, 0.12f*dk, 0.08f*dk);
        drawRect(bldX[i]+bW[i]/2-15, 230, 30, 50);
        /* Windows */
        glColor3f(0.60f*dk, 0.80f*dk, 0.90f*dk);
        drawRect(bldX[i]+15,       230+bH[i]-80, 28, 28);
        drawRect(bldX[i]+bW[i]-43, 230+bH[i]-80, 28, 28);
        if(bH[i]>200){
            drawRect(bldX[i]+15,       230+bH[i]-130, 28, 28);
            drawRect(bldX[i]+bW[i]-43, 230+bH[i]-130, 28, 28);
        }
    }

    /* 2 Huts */
    for(int h=0;h<2;h++){
        float hx = hutX[h];
        glPushMatrix(); glTranslatef(hx, 230, 0);

        if(hutBroke[h]){
            /* Collapsed rubble */
            glColor3f(0.42f*dk, 0.32f*dk, 0.22f*dk);
            glBegin(GL_TRIANGLE_STRIP);
            glVertex2f(0,0); glVertex2f(15,45); glVertex2f(35,0);
            glVertex2f(55,55); glVertex2f(75,0); glVertex2f(95,40); glVertex2f(110,0);
            glEnd();
        } else {
            /* Normal hut wall */
            glColor3f(0.62f*dk, 0.52f*dk, 0.40f*dk);
            drawRect(0, 0, 110, 75);
            /* Door */
            glColor3f(0.20f*dk, 0.12f*dk, 0.06f*dk);
            drawRect(38, 0, 28, 48);
        }
        glPopMatrix();

        /* Roof (blows off) */
        glPushMatrix();
        glTranslatef(hutX[h] + hutRoofX[h], 305 + hutRoofY[h], 0);
        glRotatef(hutRoofRot[h], 0, 0, 1);
        glColor3f((h==0?0.70f:0.45f)*dk, (h==0?0.25f:0.40f)*dk, (h==0?0.20f:0.45f)*dk);
        drawTri(-12, 0, 55, 42, 122, 0);
        glPopMatrix();
    }
}

/* ── Trees ── */
static void drawTree(int id, float x, float y, float sc){
    /* After replanting — show sapling */
    if(treePlanted[id]){
        glColor3f(0.28f, 0.18f, 0.10f);
        drawRect(x-3, y, 6, 18);
        glColor3f(0.20f, 0.75f, 0.20f);
        drawCirc(x, y+24, 14, 12);
        return;
    }

    float bend    = treeBend[id];
    float breakT  = treeBreakT[id];
    int   type    = treeType[id];
    int   dmg     = treeDmg[id];

    float lean    = sinf(bend) * sc * 0.85f;
    float rootRot = 0, drawY = y;

    if(dmg == 2 && breakT > 0){
        rootRot = breakT * -88.0f;
        drawY   = y - breakT * 6.0f;
    }

    glPushMatrix();
    glTranslatef(x, drawY, 0);
    glRotatef(rootRot, 0, 0, 1);

    float fR = lerp(0.15f, 0.05f, skyDark);
    float fG = lerp(0.62f, 0.18f, skyDark);
    float fB = lerp(0.15f, 0.05f, skyDark);

    if(type == 0 || type == 1){ /* Palm / Coconut */
        /* Trunk — curved */
        glColor3f(0.42f, 0.30f, 0.16f);
        glLineWidth(7.0f);
        glBegin(GL_LINE_STRIP);
        for(int j=0;j<=10;j++){
            float t2 = j/10.0f;
            glVertex2f(lean*(t2*t2), sc*0.85f*t2);
        }
        glEnd();
        float tipX = lean, tipY = sc*0.85f;
        /* Fronds */
        glColor3f(fR, fG, fB);
        glLineWidth(3.0f);
        for(int j=0;j<6;j++){
            float a = (PI/5.0f)*j + bend*1.2f;
            glBegin(GL_LINE_STRIP);
            glVertex2f(tipX, tipY);
            glVertex2f(tipX + cosf(a)*sc*0.42f, tipY + sinf(a)*sc*0.42f - windStr*sc*0.18f);
            glEnd();
        }
        /* Coconuts (type 1) */
        if(type == 1){
            glColor3f(0.40f, 0.28f, 0.10f);
            for(int j=0;j<3;j++) drawCirc(tipX + cosf(j*1.2f)*8, tipY - 8, 5, 8);
        }
    }
    else if(type == 2){ /* Mango */
        glColor3f(0.28f, 0.18f, 0.10f);
        glLineWidth(8.0f);
        float tipX = lean*0.6f, tipY = sc*0.65f;
        glBegin(GL_LINE_STRIP); glVertex2f(0,0); glVertex2f(lean*0.3f, sc*0.35f); glVertex2f(tipX, tipY); glEnd();
        /* Broken branch */
        float bX = tipX, bY = tipY, bRot = 0;
        if(dmg==1 && breakT>0){ bY -= breakT*(sc*1.0f); bX += breakT*45; bRot = breakT*85.0f; }
        glPushMatrix(); glTranslatef(bX, bY, 0); glRotatef(bRot, 0, 0, 1);
        glColor3f(fR, fG+0.08f, fB);
        drawCirc(0,       sc*0.12f, sc*0.38f, 16);
        drawCirc(-sc*0.22f, 0,       sc*0.28f, 12);
        drawCirc( sc*0.22f, 0,       sc*0.28f, 12);
        /* Mangoes */
        if(stormPhase < 2.0f || stormPhase > 4.5f){
            glColor3f(0.95f, 0.60f, 0.05f);
            drawCirc(0, sc*0.05f, 5, 8);
            drawCirc(-sc*0.12f, -0.05f*sc, 5, 8);
        }
        glPopMatrix();
    }
    else { /* Pine */
        glColor3f(0.28f, 0.18f, 0.10f);
        glLineWidth(6.0f);
        float tipX = lean*0.7f, tipY = sc*0.85f;
        glBegin(GL_LINES); glVertex2f(0,0); glVertex2f(tipX, tipY); glEnd();
        glColor3f(fR, fG*0.85f, fB);
        for(int j=1;j<=4;j++){
            float hh = sc*0.22f*j;
            float ww = sc*0.38f*(5-j)/4.0f;
            float cx2 = (tipX/tipY)*hh;
            drawTri(cx2-ww, hh, cx2+ww, hh, tipX, tipY);
        }
    }
    glLineWidth(1.0f);
    glPopMatrix();
}

/* ── People ── */
static void drawPeople(){
    for(int i=0;i<NPERSON;i++){
        if(people[i].state == 2) continue; /* hidden inside */

        float px = people[i].x;
        float wk = people[i].walkCycle;
        int   st = people[i].state;

        glPushMatrix();
        glTranslatef(px, 230, 0);

        if(st == 1) glRotatef(people[i].vx < 0 ? -18 : 18, 0, 0, 1);
        if(st == 4 && people[i].taskType < 3) glRotatef(sinf(T*10.0f)*18.0f, 0,0,1);

        /* Legs */
        float la = sinf(wk) * (st==1?28:(st==4?0:12));
        glColor3f(0.12f, 0.12f, 0.20f);
        glLineWidth(4.0f);
        glBegin(GL_LINES);
        glVertex2f(0,18); glVertex2f( la*0.4f, 0);
        glVertex2f(0,18); glVertex2f(-la*0.4f, 0);
        glEnd();

        /* Body */
        float bodyR = (i%4==0)?0.85f:(i%4==1)?0.20f:(i%4==2)?0.95f:0.30f;
        float bodyB = (i%4==0)?0.20f:(i%4==1)?0.85f:(i%4==2)?0.30f:0.90f;
        glColor3f(bodyR, 0.42f, bodyB);
        drawRect(-6, 18, 12, 22);

        /* Head */
        glColor3f(0.88f, 0.72f, 0.58f);
        drawCirc(0, 46, 8, 12);

        /* Tool during repair */
        if(st == 4){
            glColor3f(0.45f, 0.45f, 0.45f);
            glLineWidth(3.0f);
            if(people[i].taskType < 3){
                /* Hammer */
                glBegin(GL_LINES); glVertex2f(0,34); glVertex2f(14,44); glEnd();
                glColor3f(0.1f,0.1f,0.1f); drawCirc(14, 44, 4, 6);
            } else {
                /* Shovel */
                glBegin(GL_LINES); glVertex2f(0,28); glVertex2f(14,10); glEnd();
                glColor3f(0.3f,0.3f,0.3f); drawTri(10,10, 18,10, 14,2);
            }
        }
        glPopMatrix();
    }
    glLineWidth(1.0f);
}

/* ── Birds ── */
static void drawBirds(){
    for(int i=0;i<NBIRD;i++){
        if(birds[i].fleeing == 2) continue; /* hiding off-screen */

        float bx = birds[i].x;
        float by = birds[i].y;
        float ft = birds[i].flapT;

        float wingA = sinf(ft * 8.0f) * 12.0f;

        glColor3f(0.10f, 0.08f, 0.08f);
        glLineWidth(2.0f);
        /* Simple V-wing bird */
        glBegin(GL_LINE_STRIP);
        glVertex2f(bx - 10, by + wingA*0.5f);
        glVertex2f(bx,      by);
        glVertex2f(bx + 10, by + wingA*0.5f);
        glEnd();
        glLineWidth(1.0f);
    }
}

/* ── Weather ── */
static void drawWeather(){
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    /* Dust */
    if(windStr > 0.1f && dustAlpha > 0.01f){
        for(int i=0;i<NDUST;i++){
            float pulse = 0.5f + 0.5f*sinf(T*2.0f + dstPh[i]);
            glColor4f(0.62f, 0.52f, 0.38f, dstA[i]*pulse*windStr*dustAlpha);
            drawCirc(dstX[i], dstY[i], 4.0f + pulse*4.0f, 8);
        }
    }

    /* Rain */
    if(rainAlpha > 0.01f){
        float ang = -0.1f - windStr*0.4f;
        glLineWidth(2.0f);
        for(int i=0;i<NRAIN;i++){
            glColor4f(0.65f, 0.78f, 0.95f, rain[i].alpha * rainAlpha);
            glBegin(GL_LINES);
            glVertex2f(rain[i].x, rain[i].y);
            glVertex2f(rain[i].x + rain[i].len*ang, rain[i].y - rain[i].len);
            glEnd();
        }
        glLineWidth(1.0f);
    }

    /* Flood water */
    if(floodLevel > 0.5f){
        float t2 = cl01((stormPhase - 3.0f));
        glColor4f(lerp(0.28f,0.15f,t2), lerp(0.22f,0.38f,t2), lerp(0.12f,0.48f,t2), 0.88f);
        drawRect(0, 0, W, floodLevel);
        /* Ripples */
        glColor4f(1.0f, 1.0f, 1.0f, 0.28f);
        glLineWidth(2.0f);
        for(int i=0;i<18;i++){
            float wy = rf(4, floodLevel-4);
            float wx = fmodf(i*80.0f + T*80.0f, W + 160) - 80;
            glBegin(GL_LINES); glVertex2f(wx, wy); glVertex2f(wx+50, wy); glEnd();
        }
        glLineWidth(1.0f);
    }

    glDisable(GL_BLEND);
}

/* ── Lightning ── */
static void drawLightning(){
    if(boltAlpha < 0.01f) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.90f, 0.95f, 1.0f, flashWhite*0.38f); drawRect(0,0,W,H);
    for(int b=0;b<2;b++){
        glColor4f(0.75f, 0.88f, 1.0f, boltAlpha*0.28f);
        glLineWidth(9.0f);
        glBegin(GL_LINE_STRIP);
        for(int s=0;s<10;s++) glVertex2f(boltX[b][s], boltY[b][s]);
        glEnd();
        glColor4f(1.0f, 1.0f, 1.0f, boltAlpha);
        glLineWidth(3.0f);
        glBegin(GL_LINE_STRIP);
        for(int s=0;s<10;s++) glVertex2f(boltX[b][s], boltY[b][s]);
        glEnd();
    }
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
}

/* ══════════════════════════════════════════════════════════════════
   INIT
   ══════════════════════════════════════════════════════════════════ */
void stormy_initAll(void){
    srand((unsigned)time(NULL));

    T = 0.0f; realTime = 0.0f; stormPhase = 0.0f;
    windStr = 0.0f; skyDark = 0.0f;
    rainAlpha = 0.0f; floodLevel = 0.0f; dustAlpha = 1.0f;
    boltAlpha = 0.0f; flashWhite = 0.0f;
    shakeX = 0.0f; shakeY = 0.0f;
    goalBroke = 0; goalRoofRot = 0.0f; goalRoofX = 0.0f; goalRoofY = 0.0f;

    for(int i=0;i<2;i++){
        hutBroke[i] = 0;
        hutRoofX[i] = 0; hutRoofY[i] = 0; hutRoofRot[i] = 0;
    }
    for(int i=0;i<NTREE;i++){
        treeBend[i] = 0; treeBreakT[i] = 0;
        treeBroke[i] = 0; treePlanted[i] = 0;
    }

    initClouds();
    initRain();
    initDust();

    /* People start scattered outside buildings */
    for(int i=0;i<NPERSON;i++){
        people[i].x         = 200 + i*85 + rf(-40,40);
        people[i].y         = 230;
        people[i].vx        = (i%2==0 ? 0.7f : -0.7f);
        people[i].walkCycle = rf(0, PI);
        people[i].state     = 0;
        /* Alternate target buildings */
        if(i < 4)       people[i].targetX = bldX[0] + 50;
        else if(i < 7)  people[i].targetX = bldX[1] + 70;
        else            people[i].targetX = bldX[2] + 55;
        people[i].taskType  = 0;
        people[i].taskIdx   = 0;
    }

    /* Birds spread across upper sky */
    for(int i=0;i<NBIRD;i++){
        birds[i].x       = rf(50, W-50);
        birds[i].y       = rf(480, 640);
        birds[i].vx      = rf(-1.2f, 1.2f);
        birds[i].vy      = rf(-0.3f, 0.3f);
        birds[i].flapT   = rf(0, PI);
        birds[i].fleeing = 0;
    }

    lastDrawTime = glutGet(GLUT_ELAPSED_TIME);
}

/* ══════════════════════════════════════════════════════════════════
   UPDATE  — called every frame (~60 fps)
   realTime advances and maps to stormPhase 0..6 over 30 seconds
   ══════════════════════════════════════════════════════════════════ */
void stormy_update(void){
    T        += 0.025f;
    realTime += 0.033f;        /* ~30fps gives 1s per 30 frames     */

    /* 30 s loop */
    if(realTime > 30.0f) {
        stormy_initAll();
        return;
    }

    /*
     * Map realTime → stormPhase (0..6)
     * 0-4s : 0..1   calm
     * 4-8s : 1..2   wind rises
     * 8-14s: 2..3   destruction
     * 14-20s: 3..4   storm peak + flood
     * 20-25s: 4..5   clearing
     * 25-30s: 5..6   normal life
     */
    if     (realTime <  4.0f) stormPhase = realTime / 4.0f;
    else if(realTime <  8.0f) stormPhase = 1.0f + (realTime - 4.0f)  / 4.0f;
    else if(realTime < 14.0f) stormPhase = 2.0f + (realTime - 8.0f)  / 6.0f;
    else if(realTime < 20.0f) stormPhase = 3.0f + (realTime - 14.0f) / 6.0f;
    else if(realTime < 25.0f) stormPhase = 4.0f + (realTime - 20.0f) / 5.0f;
    else                      stormPhase = 5.0f + (realTime - 25.0f) / 5.0f;

    stormPhase = clamp(stormPhase, 0.0f, 6.0f);

    /* ── Wind ── */
    float targetWind = 0.0f;
    if(stormPhase > 1.0f && stormPhase < 4.0f)
        targetWind = clamp((stormPhase - 1.0f) / 1.5f, 0.2f, 1.0f);
    windStr = lerp(windStr, targetWind, 0.025f);

    /* ── Sky Darkness ── */
    float targetDark = 0.0f;
    if(stormPhase > 1.0f && stormPhase < 4.0f)
        targetDark = clamp((stormPhase - 1.0f) / 2.0f, 0.0f, 1.0f);
    skyDark = lerp(skyDark, targetDark, 0.02f);

    /* ── Dust ── */
    if(stormPhase > 2.2f) dustAlpha -= 0.015f;
    dustAlpha = cl01(dustAlpha);
    for(int i=0;i<NDUST;i++){
        dstX[i] += dstSpd[i] * windStr * 3.0f;
        if(dstX[i] > W + 50) dstX[i] = -50;
    }

    /* ── Rain ── */
    float targetRain = (stormPhase > 2.0f && stormPhase < 4.2f) ? 1.0f : 0.0f;
    rainAlpha = lerp(rainAlpha, targetRain, 0.025f);
    if(rainAlpha > 0.01f){
        for(int i=0;i<NRAIN;i++){
            rain[i].y -= rain[i].spd * (1.0f + windStr*0.5f);
            rain[i].x += windStr * 7.0f;
            if(rain[i].y < -rain[i].len){ rain[i].y = H+5; rain[i].x = rf(-100, W+100); }
        }
    }

    /* ── Flood ── */
    if(stormPhase > 2.5f && stormPhase < 3.8f){
        if(floodLevel < 80.0f) floodLevel += 0.08f;
    } else if(stormPhase >= 3.8f){
        if(floodLevel > 0.0f)  floodLevel -= 0.05f;
        if(floodLevel < 0.0f)  floodLevel = 0.0f;
    }

    /* ── Clouds ── */
    float cspd = 1.0f + windStr * 7.0f;
    for(int i=0;i<NCLOUD;i++){
        cloudX[i] -= cloudSpd[i] * cspd;
        if(cloudX[i] < -cloudW[i]*2) cloudX[i] = W + cloudW[i];
    }

    /* ── Trees: Sway & Break ── */
    for(int i=0;i<NTREE;i++){
        float sway = windStr * 0.45f * sinf(T * 7.0f + i * 0.8f);
        treeBend[i] = lerp(treeBend[i], windStr*0.45f + sway, 0.12f);

        if(stormPhase > 1.5f && stormPhase < 3.2f && treeDmg[i] > 0 && !treeBroke[i]){
            if(rand()%120 == 0) treeBroke[i] = 1;
        }
        if(treeBroke[i]) treeBreakT[i] = clamp(treeBreakT[i] + 0.035f, 0, 1.0f);
    }

    /* ── Huts Break ── */
    if(stormPhase > 1.5f && stormPhase < 3.2f){
        if(!hutBroke[0] && rand()%80  == 0) hutBroke[0] = 1;
        if(!hutBroke[1] && rand()%110 == 0) hutBroke[1] = 1;
    }
    for(int h=0;h<2;h++){
        if(hutBroke[h] && stormPhase < 4.2f){
            hutRoofX[h] += windStr * 5.5f;
            if(hutRoofY[h] > -78.0f){ hutRoofY[h] -= 4.5f; hutRoofRot[h] -= 4.5f; }
        }
    }

    /* ── Goalpost Breaks ── */
    if(!goalBroke && stormPhase > 1.8f && stormPhase < 3.0f && rand()%200 == 0)
        goalBroke = 1;
    if(goalBroke && stormPhase < 4.5f){
        goalRoofX += windStr * 4.0f;
        goalRoofY += 1.5f;
        goalRoofRot += windStr * 5.0f;
    }

    /* ── Lightning ── */
    if(boltAlpha > 0){ boltAlpha -= 0.055f; flashWhite -= 0.09f; }
    boltAlpha = cl01(boltAlpha); flashWhite = cl01(flashWhite);

    if(stormPhase > 1.8f && stormPhase < 3.8f){
        int chance = (int)(150 - (stormPhase - 1.8f) * 35);
        if(chance < 20) chance = 20;
        if(rand() % chance == 0){
            boltAlpha = 1.0f; flashWhite = 1.0f;
            makeBolt(0); makeBolt(1);
        }
    }

    /* ── Camera Shake ── */
    if(boltAlpha > 0.5f && stormPhase > 1.8f && stormPhase < 3.8f){
        shakeX = rf(-6, 6); shakeY = rf(-5, 5);
    } else { shakeX *= 0.75f; shakeY *= 0.75f; }

    /* ── People AI ── */
    for(int i=0;i<NPERSON;i++){
        /* Phase 1+: Run and hide */
        if(stormPhase >= 1.0f && stormPhase < 4.2f && people[i].state == 0){
            people[i].state = 1;
            people[i].vx = (people[i].x < people[i].targetX) ? 4.8f : -4.8f;
        }
        if(people[i].state == 1){
            if(fabsf(people[i].x - people[i].targetX) < 10.0f)
                people[i].state = 2;
        }
        /* Phase 4+: Come out, repair */
        else if(people[i].state == 2 && stormPhase > 4.0f){
            people[i].state = 3;
            /* Assign repair tasks */
            if(i < 2 && hutBroke[i]){
                people[i].targetX = hutX[i] + 50;
                people[i].taskType = i + 1;    /* 1=hut0, 2=hut1 */
            } else {
                people[i].taskType = 3;        /* Plant tree / clear debris */
                for(int t=0;t<NTREE;t++){
                    if(treeBroke[t] && !treePlanted[t]){
                        people[i].targetX = treeX[t] + 20;
                        people[i].taskIdx = t;
                        break;
                    }
                }
            }
            people[i].vx = (people[i].x < people[i].targetX) ? 1.6f : -1.6f;
        }
        else if(people[i].state == 3){
            if(fabsf(people[i].x - people[i].targetX) < 6.0f)
                people[i].state = 4;
        }
        else if(people[i].state == 4){
            /* Repair huts */
            if(people[i].taskType == 1 && hutBroke[0]){
                hutRoofX[0] = lerp(hutRoofX[0], 0.0f, 0.05f);
                hutRoofY[0] = lerp(hutRoofY[0], 0.0f, 0.05f);
                hutRoofRot[0] = lerp(hutRoofRot[0], 0.0f, 0.05f);
                if(fabsf(hutRoofX[0]) < 1.0f) hutBroke[0] = 0;
            }
            else if(people[i].taskType == 2 && hutBroke[1]){
                hutRoofX[1] = lerp(hutRoofX[1], 0.0f, 0.05f);
                hutRoofY[1] = lerp(hutRoofY[1], 0.0f, 0.05f);
                hutRoofRot[1] = lerp(hutRoofRot[1], 0.0f, 0.05f);
                if(fabsf(hutRoofX[1]) < 1.0f) hutBroke[1] = 0;
            }
            else if(people[i].taskType == 3){
                treePlanted[people[i].taskIdx] = 1;
            }
            /* Phase 5: Back to normal */
            if(stormPhase > 5.0f){
                people[i].state = 5;
                people[i].vx = (rand()%2==0) ? 0.9f : -0.9f;
            }
        }

        /* Normal walking */
        if(people[i].state == 0 || people[i].state == 5){
            if(people[i].x < 20 || people[i].x > W-20) people[i].vx *= -1;
        }
        if(people[i].state != 2 && people[i].state != 4)
            people[i].x += people[i].vx;
        people[i].walkCycle += (people[i].state == 1 ? 0.38f : 0.09f);
    }

    /* ── Birds AI ── */
    for(int i=0;i<NBIRD;i++){
        birds[i].flapT += 0.06f;

        if(stormPhase >= 1.0f && stormPhase < 4.5f && birds[i].fleeing == 0){
            birds[i].fleeing = 1;
            birds[i].vx = rf(3.0f, 6.0f) * (i%2==0 ? 1 : -1);
            birds[i].vy = rf(2.0f, 4.0f);
        }
        if(birds[i].fleeing == 1){
            birds[i].x += birds[i].vx;
            birds[i].y += birds[i].vy;
            if(birds[i].x < -30 || birds[i].x > W+30 || birds[i].y > H+30)
                birds[i].fleeing = 2;
        }
        if(stormPhase > 4.5f && birds[i].fleeing == 2){
            birds[i].fleeing = 3;
            birds[i].x = (i%2==0) ? -30.0f : W+30.0f;
            birds[i].y = rf(480, 640);
            birds[i].vx = (birds[i].x < 0) ? rf(0.8f,1.8f) : -rf(0.8f,1.8f);
            birds[i].vy = rf(-0.2f, 0.2f);
        }
        if(birds[i].fleeing == 3){
            birds[i].x += birds[i].vx;
            birds[i].y += birds[i].vy + sinf(birds[i].flapT)*0.4f;
            birds[i].x = clamp(birds[i].x, 30, W-30);
            birds[i].y = clamp(birds[i].y, 440, 660);
        }
        if(birds[i].fleeing == 0){
            birds[i].x += birds[i].vx * 0.5f;
            birds[i].y += sinf(birds[i].flapT*0.5f)*0.8f;
            if(birds[i].x < 30 || birds[i].x > W-30) birds[i].vx *= -1;
        }
    }

    glutPostRedisplay();
}

/* ══════════════════════════════════════════════════════════════════
   DISPLAY
   ══════════════════════════════════════════════════════════════════ */
void stormy_display(void){
    /* Auto-reset if tab was switched away (gap > 800 ms) */
    int now = glutGet(GLUT_ELAPSED_TIME);
    if(lastDrawTime != 0 && (now - lastDrawTime) > 800)
        stormy_initAll();
    lastDrawTime = now;

    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    glTranslatef(shakeX, shakeY, 0);

    /* ── Draw Order: Back → Front ── */
    drawSky();

    /* Clouds */
    float cBright = lerp(0.95f, 0.25f, skyDark);
    if(stormPhase > 4.0f) cBright = lerp(0.25f, 0.95f, cl01((stormPhase-4.0f)/2.0f));
    for(int i=0;i<NCLOUD;i++)
        drawCloud(cloudX[i], cloudY[i], cloudW[i]*0.55f, cBright);

    drawMountain();
    drawLightning();
    drawGround();
    drawField();
    drawBuildings();

    for(int i=0;i<NTREE;i++) drawTree(i, treeX[i], 230, 62 + (i%3)*6.0f);

    drawPeople();
    drawBirds();
    drawWeather();

    /* ── Overall Darkness Overlay ── */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float darkA = skyDark * 0.42f;
    if(stormPhase > 4.0f) darkA = lerp(0.42f, 0.0f, cl01((stormPhase-4.0f)/1.5f));
    glColor4f(0.01f, 0.01f, 0.03f, darkA);
    drawRect(0, 0, W, H);

    /* ── HUD: Phase Label ── */
    const char *phases[] = {
        "0/6 Calm Day",
        "1/6 Winds Rising — People Running!",
        "2/6 Storm Hits — Destruction!",
        "3/6 VIOLENT STORM  Lightning & Flood",
        "4/6 Storm Clears — Rebuilding Begins",
        "5/6 All Clear — Back to Normal Life",
        "6/6 Peaceful Day Restored"
    };
    int pi = (int)stormPhase; if(pi > 6) pi = 6;

    glColor4f(0.10f, 0.10f, 0.20f, 0.88f);
    drawRect(8, H-40, 500, 32);
    glColor3f(1.0f, 1.0f, 1.0f);
    char buf[128];
    sprintf(buf, "PHASE %s  [%.1fs / 30s]", phases[pi], realTime);
    glRasterPos2f(16, H-20);
    const char *s = buf;
    while(*s) glutBitmapCharacter(GLUT_BITMAP_9_BY_15, *s++);

    glDisable(GL_BLEND);

    glTranslatef(-shakeX, -shakeY, 0);
    glutSwapBuffers();
}

/* ── Keyboard ── */
void stormy_keyboard(unsigned char k, int x, int y){
    (void)x; (void)y;
    if(k == 'r' || k == 'R') stormy_initAll();
}
