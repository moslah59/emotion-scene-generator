/*
 * ╔══════════════════════════════════════════════════════════════════╗
 * ║   SCENE 1 : HAPPY  —  Cinematic Parallax Journey                 ║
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
#define WORLD_W 2400.0f  /* Double the screen width for seamless looping */

static float T = 0.0f;
static float camX = 0.0f; /* Camera moving forward */

/* ─── Helpers ─── */
static float rf(float a,float b){ return a+(b-a)*(rand()/(float)RAND_MAX); }
static float cl(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static void circ(float cx2,float cy2,float r,int n){
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx2,cy2);
    for(int i=0;i<=n;i++){ float a=2*PI*i/n; glVertex2f(cx2+cosf(a)*r,cy2+sinf(a)*r); }
    glEnd();
}
static void rect(float x,float y,float w,float h){
    glBegin(GL_QUADS);
    glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);
    glEnd();
}
static void tri(float x1,float y1,float x2,float y2,float x3,float y3){
    glBegin(GL_TRIANGLES);
    glVertex2f(x1,y1);glVertex2f(x2,y2);glVertex2f(x3,y3);
    glEnd();
}
static void semiE(float cx2,float cy2,float rx,float ry,int n){
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx2,cy2);
    for(int i=0;i<=n;i++){float a=PI*i/n; glVertex2f(cx2+cosf(a)*rx,cy2+sinf(a)*ry);}
    glEnd();
}

/* ─── Initialization ─── */
void happy_initAll(void){
    srand((unsigned)time(NULL));
}

/* ─── Static Background (Sky & Sun) ─── */
static void drawSkyAndSun(void){
    glBegin(GL_QUADS);
    glColor3f(0.60f,0.85f,0.98f); glVertex2f(0,150); glVertex2f(W,150);
    glColor3f(0.20f,0.55f,0.95f); glVertex2f(W,H);   glVertex2f(0,H);
    glEnd();

    /* Sun */
    float sx=180, sy=580, r=55;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int g=10;g>=1;g--){
        glColor4f(1.0f,0.95f,0.40f, 0.03f);
        circ(sx,sy,r+g*18,30);
    }
    /* Sun Rays */
    glColor4f(1.0f,0.95f,0.20f,0.5f);
    glLineWidth(3.0f);
    for(int i=0;i<20;i++){
        float a=2*PI*i/20 + T*0.2f;
        float r1=r+10, r2=r+(i%2==0?45:25);
        glBegin(GL_LINES);
        glVertex2f(sx+cosf(a)*r1,sy+sinf(a)*r1);
        glVertex2f(sx+cosf(a)*r2,sy+sinf(a)*r2);
        glEnd();
    }
    glLineWidth(1);
    /* Sun Disk */
    glColor3f(1.0f,0.98f,0.25f); circ(sx,sy,r,40);
    glColor4f(1.0f,1.0f,0.95f,0.70f); circ(sx-r*0.25f,sy+r*0.25f,r*0.35f,20);
    glDisable(GL_BLEND);
}

/* ─── Mountains (Far Background - Slow Parallax) ─── */
static void drawMountains(void){
    glColor3f(0.40f, 0.70f, 0.40f);
    semiE(300, 180, 450, 180, 30);
    semiE(1200, 180, 500, 150, 30);
    semiE(2000, 180, 400, 200, 30);

    glColor3f(0.35f, 0.65f, 0.35f);
    semiE(700, 180, 550, 130, 30);
    semiE(1600, 180, 450, 160, 30);
    semiE(2400, 180, 500, 140, 30);
}

/* ─── Clouds & Balloons ─── */
static void drawCloudsAndBalloons(void){
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    /* Clouds */
    float cx_arr[]={200, 600, 1100, 1500, 1900, 2300};
    float cy_arr[]={550, 620, 580, 640, 560, 600};
    for(int i=0; i<6; i++){
        float x = cx_arr[i], y = cy_arr[i], hr = 45;
        glColor4f(1.0f, 1.0f, 1.0f, 0.9f);
        circ(x, y, hr, 20);
        circ(x-35, y-10, hr*0.75f, 18); circ(x+35, y-10, hr*0.75f, 18);
        circ(x-60, y-20, hr*0.55f, 16); circ(x+60, y-20, hr*0.55f, 16);
        rect(x-90, y-hr, 180, hr);
    }

    /* Hot Air Balloons */
    float bx_arr[]={400, 1300, 2100};
    float by_arr[]={450, 520, 480};
    float bcol[][3]={{0.9f,0.2f,0.2f}, {0.2f,0.6f,0.9f}, {0.9f,0.6f,0.1f}};
    for(int i=0; i<3; i++){
        float x=bx_arr[i], y=by_arr[i] + sinf(T+i)*10.0f;
        glColor3f(bcol[i][0], bcol[i][1], bcol[i][2]);
        circ(x, y, 35, 20); // balloon
        tri(x-30, y-15, x+30, y-15, x, y-45);
        glColor3f(0.4f, 0.2f, 0.1f);
        rect(x-10, y-60, 20, 15); // basket
        glLineWidth(2);
        glBegin(GL_LINES);
        glVertex2f(x-10,y-45); glVertex2f(x-10,y-30);
        glVertex2f(x+10,y-45); glVertex2f(x+10,y-30);
        glEnd(); glLineWidth(1);
    }
    glDisable(GL_BLEND);
}

/* ─── River & Sailboats (Midground) ─── */
static void drawRiver(void){
    glBegin(GL_QUADS);
    glColor3f(0.20f, 0.65f, 0.90f); glVertex2f(0, 110); glVertex2f(WORLD_W, 110);
    glColor3f(0.40f, 0.85f, 0.98f); glVertex2f(WORLD_W, 180); glVertex2f(0, 180);
    glEnd();

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f, 1.0f, 1.0f, 0.4f);
    glLineWidth(2.0f);
    for(int i=0; i<80; i++){
        float wy = 115 + (i%20)*3.0f;
        float wx = (i*60) + sinf(T*1.5f + i)*15.0f;
        float wlen = 20.0f + sinf(T+i)*10.0f;
        glBegin(GL_LINES); glVertex2f(wx, wy); glVertex2f(wx+wlen, wy); glEnd();
    }
    glLineWidth(1);
    glDisable(GL_BLEND);

    /* Sailboats */
    float boatX[] = {300, 1200, 1800};
    float boatY[] = {140, 160, 130};
    for(int i=0; i<3; i++){
        float bx = boatX[i] + sinf(T*0.5f)*20.0f;
        float by = boatY[i] + sinf(T*2.0f+i)*3.0f;

        glColor3f(0.4f, 0.2f, 0.1f); // Hull
        semiE(bx, by, 40, 15, 16);
        glColor3f(0.1f, 0.1f, 0.1f); // Mast
        rect(bx-2, by, 4, 60);
        glColor3f(0.9f, 0.9f, 0.95f); // Sail
        tri(bx+2, by+10, bx+2, by+55, bx+40, by+10);
    }
}

/* ─── Beautiful Detailed Houses & Trees ─── */
static void drawDetailedTree(float x, float y, float sc){
    /* Shadow */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0,0,0,0.2f); semiE(x, y-5, sc*0.3f, sc*0.1f, 12);
    glDisable(GL_BLEND);

    /* Trunk */
    glColor3f(0.35f, 0.20f, 0.10f);
    rect(x-sc*0.08f, y, sc*0.16f, sc*0.6f);

    /* Leaves with Highlights/Shadows */
    glColor3f(0.15f, 0.55f, 0.15f); circ(x, y+sc*0.8f, sc*0.45f, 20); // Dark back
    glColor3f(0.20f, 0.70f, 0.20f); circ(x+sc*0.1f, y+sc*0.85f, sc*0.4f, 20); // Mid
    glColor3f(0.30f, 0.85f, 0.30f); circ(x-sc*0.15f, y+sc*0.95f, sc*0.3f, 16); // Highlight

    glColor3f(0.15f, 0.60f, 0.15f); circ(x-sc*0.3f, y+sc*0.6f, sc*0.35f, 16);
    glColor3f(0.25f, 0.75f, 0.20f); circ(x+sc*0.3f, y+sc*0.6f, sc*0.35f, 16);
}

static void drawHouse(float hx, float hy, int type){
    /* Shadow */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0,0,0,0.2f); rect(hx+10,hy-5,160,150);
    glDisable(GL_BLEND);

    if(type == 1){
        /* Blue-ish House */
        glColor3f(0.85f, 0.90f, 0.95f); rect(hx,hy,160,140);
        /* Roof */
        glColor3f(0.25f, 0.35f, 0.60f); tri(hx-20,hy+140, hx+80,hy+220, hx+180,hy+140);
        /* Door */
        glColor3f(0.4f, 0.2f, 0.1f); rect(hx+65,hy,30,60);
        glColor3f(0.9f, 0.8f, 0.2f); circ(hx+88,hy+30,4,8);
    } else {
        /* Yellow-ish House */
        glColor3f(0.95f, 0.90f, 0.75f); rect(hx,hy,140,130);
        /* Roof */
        glColor3f(0.80f, 0.30f, 0.20f); tri(hx-15,hy+130, hx+70,hy+200, hx+155,hy+130);
        /* Door */
        glColor3f(0.3f, 0.15f, 0.05f); rect(hx+20,hy,30,55);
        glColor3f(0.8f, 0.8f, 0.8f); circ(hx+43,hy+27,4,8);
    }

    /* Windows */
    glColor3f(0.5f, 0.8f, 0.95f);
    if(type==1) {
        rect(hx+20,hy+70,35,40); rect(hx+105,hy+70,35,40);
    } else {
        rect(hx+80,hy+60,40,40);
    }

    /* Chimney & Smoke */
    float cx = (type==1) ? hx+120 : hx+100;
    glColor3f(0.6f, 0.3f, 0.2f); rect(cx, hy+150, 20, 40);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int s=0;s<4;s++){
        float sy = hy+190 + s*20 + fmodf(T*25, 80);
        float sx2 = cx+10 + sinf(T*2.0f+s)*10;
        glColor4f(0.9f, 0.9f, 0.9f, 0.5f-s*0.12f);
        circ(sx2, sy, 8.0f+s*4, 16);
    }
    glDisable(GL_BLEND);
}

/* ─── Ground & Path (Foreground) ─── */
static void drawGroundAndPath(void){
    /* River Bank Grass */
    glColor3f(0.30f, 0.75f, 0.25f); rect(0, 70, WORLD_W, 40);

    /* Dirt Path */
    glColor3f(0.85f, 0.70f, 0.45f); rect(0, 25, WORLD_W, 45);

    /* Front Grass Edge */
    glColor3f(0.20f, 0.65f, 0.20f); rect(0, 0, WORLD_W, 25);

    /* Decorative Fences & Bushes along the path */
    for(int i=0; i<WORLD_W; i+=250){
        /* Wooden Fence */
        glColor3f(0.5f, 0.3f, 0.1f);
        for(int f=0; f<4; f++){
            rect(i + f*30, 70, 8, 30);
            tri(i + f*30-2, 100, i + f*30+10, 100, i + f*30+4, 110);
        }
        rect(i-10, 80, 130, 5); rect(i-10, 95, 130, 5);

        /* Bushes */
        glColor3f(0.15f, 0.60f, 0.15f);
        circ(i+180, 70, 25, 16); circ(i+210, 70, 30, 16); circ(i+240, 70, 20, 16);
    }
}

/* ─── Animated Walking Character & Dog (Centered on Screen) ─── */
static void drawWalkingCharacterAndDog(void){
    float px = W/2.0f - 100; // Fixed horizontally on screen
    float py = 35;
    float walk = T * 5.0f; // Walk cycle speed

    /* --- The Dog --- */
    float dogX = px + 80 + sinf(walk)*5.0f; // dog pulls slightly
    float dogY = py - 5;

    /* Dog Leash */
    glColor3f(0.1f, 0.1f, 0.1f); glLineWidth(2.0f);
    glBegin(GL_LINES); glVertex2f(px+15, py+35); glVertex2f(dogX-10, dogY+15); glEnd();
    glLineWidth(1);

    /* Dog Body & Animation */
    glColor3f(0.8f, 0.5f, 0.2f); // Golden retriever color
    rect(dogX-15, dogY+10, 30, 15); // body
    circ(dogX+18, dogY+25, 10, 12); // head
    glColor3f(0.1f, 0.1f, 0.1f); circ(dogX+25, dogY+28, 2, 6); // nose

    /* Wagging Tail */
    glLineWidth(4.0f); glColor3f(0.8f, 0.5f, 0.2f);
    glBegin(GL_LINES); glVertex2f(dogX-15, dogY+20); glVertex2f(dogX-25, dogY+25+sinf(T*15.0f)*8.0f); glEnd();
    glLineWidth(1);

    /* Dog Legs */
    float dL1 = sinf(walk*2.0f)*10, dL2 = sinf(walk*2.0f + PI)*10;
    glLineWidth(4.0f); glColor3f(0.7f, 0.4f, 0.15f);
    glBegin(GL_LINES);
    glVertex2f(dogX-10, dogY+10); glVertex2f(dogX-10+dL1, dogY); // Back L1
    glVertex2f(dogX+10, dogY+10); glVertex2f(dogX+10+dL2, dogY); // Front L1
    glColor3f(0.6f, 0.3f, 0.1f); // darker back legs
    glVertex2f(dogX-5, dogY+10);  glVertex2f(dogX-5+dL2, dogY);  // Back L2
    glVertex2f(dogX+5, dogY+10);  glVertex2f(dogX+5+dL1, dogY);  // Front L2
    glEnd(); glLineWidth(1);

    /* --- The Human --- */
    /* Legs */
    float hL1 = sinf(walk)*20, hL2 = sinf(walk + PI)*20;
    glColor3f(0.15f, 0.2f, 0.3f); glLineWidth(6.0f); // Blue jeans
    glBegin(GL_LINES);
    glVertex2f(px-5, py+30); glVertex2f(px-5+hL2, py+15); glVertex2f(px-5+hL2, py+15); glVertex2f(px-5+hL2*0.5f, py);
    glColor3f(0.2f, 0.25f, 0.4f);
    glVertex2f(px+5, py+30); glVertex2f(px+5+hL1, py+15); glVertex2f(px+5+hL1, py+15); glVertex2f(px+5+hL1*0.5f, py);
    glEnd();

    /* Torso */
    glColor3f(0.9f, 0.3f, 0.3f); // Red shirt
    rect(px-10, py+30, 20, 35);

    /* Head & Hair */
    glColor3f(0.95f, 0.8f, 0.6f); circ(px+5, py+75, 12, 16); // Face looking right
    glColor3f(0.2f, 0.1f, 0.05f); semiE(px+3, py+80, 13, 10, 16); // Hair

    /* Arms swinging */
    glColor3f(0.8f, 0.2f, 0.2f); glLineWidth(5.0f);
    glBegin(GL_LINES);
    glVertex2f(px, py+55); glVertex2f(px+hL2*0.8f, py+35); // Back arm
    glVertex2f(px, py+55); glVertex2f(px+15, py+35); // Front arm holding leash
    glEnd(); glLineWidth(1);
}

/* ─── Foreground Blur Layer (Extreme Depth) ─── */
static void drawForegroundBlur(void){
    /* These elements move extremely fast to create massive depth */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.1f, 0.5f, 0.1f, 0.85f); // Very dark green, slightly transparent to simulate focus blur

    for(int i=0; i<WORLD_W; i+=600){
        circ(i, -20, 150, 20); // Massive leaves passing the camera
        circ(i+100, -50, 200, 20);
    }
    glDisable(GL_BLEND);
}

/* ─── PARALLAX ENGINE ─── */
static void drawLayer(void (*drawFunc)(), float parallaxSpeed) {
    float offset = fmodf(camX * parallaxSpeed, WORLD_W);

    glPushMatrix();
    glTranslatef(-offset, 0, 0);
    drawFunc(); // Draw first time
    glTranslatef(WORLD_W, 0, 0);
    drawFunc(); // Draw second time immediately after to create seamless infinite loop
    glPopMatrix();
}

/* ─── Main Update & Display ─── */
void happy_update(void){
    T += 0.02f;
    camX += 3.5f; /* CAMERA SPEED: Controls how fast the world moves */
    glutPostRedisplay();
}

void happy_display(void){
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    /* 1. Static Sky & Sun */
    drawSkyAndSun();

    /* 2. Mountains (Slow parallax: 0.15) */
    drawLayer(drawMountains, 0.15f);

    /* 3. Clouds & Balloons (Parallax: 0.25) */
    drawLayer(drawCloudsAndBalloons, 0.25f);

    /* 4. River & Boats (Parallax: 0.4) */
    drawLayer(drawRiver, 0.4f);

    /* 5. Midground Houses & Trees (Parallax: 0.6) */
    /* We define a lambda-like wrapper block inside the layer engine by packing it */
    float offset = fmodf(camX * 0.6f, WORLD_W);
    glPushMatrix(); glTranslatef(-offset, 0, 0);
    drawDetailedTree(150, 110, 120); drawHouse(350, 110, 1); drawDetailedTree(600, 110, 90);
    drawHouse(1200, 110, 2); drawDetailedTree(1500, 110, 140); drawDetailedTree(2000, 110, 100);
    glTranslatef(WORLD_W, 0, 0);
    drawDetailedTree(150, 110, 120); drawHouse(350, 110, 1); drawDetailedTree(600, 110, 90);
    drawHouse(1200, 110, 2); drawDetailedTree(1500, 110, 140); drawDetailedTree(2000, 110, 100);
    glPopMatrix();

    /* 6. Ground, Path & Fences (Parallax: 1.0 - Matches Camera) */
    drawLayer(drawGroundAndPath, 1.0f);

    /* 7. The Walking Character (Static on screen) */
    drawWalkingCharacterAndDog();

    /* 8. Foreground Blur (Extreme Parallax: 1.8 - Moves faster than camera) */


    /* Cinematic Letterbox (Black bars top and bottom) */
    glColor3f(0.05f, 0.05f, 0.05f);
    rect(0, 0, W, 20); rect(0, H-40, W, 40);

    /* HUD */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f,1.0f,1.0f,0.9f);
    glRasterPos2f(20, H-25);
    const char *s="HAPPY SCENE - Cinematic Journey (Parallax Scrolling)";
    while(*s) glutBitmapCharacter(GLUT_BITMAP_9_BY_15,*s++);
    glDisable(GL_BLEND);

    glutSwapBuffers();
}

void happy_keyboard(unsigned char k, int x, int y){
    (void)k; (void)x; (void)y;
}
