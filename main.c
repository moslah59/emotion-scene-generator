#ifdef __APPLE__
  #include <GLUT/glut.h>
#else
  #include <GL/glut.h>
#endif
#include <stdlib.h>
#include <stdio.h>
#include "scenes.h"

#define W 1200
#define H 700

// Keyboard diye scene track korar jonno
int currentScene = 1;

void display(void) {
    switch(currentScene) {
        case 1: happy_display(); break;
        case 2: sad_display(); break;
        case 3: night_display(); break;
        case 4: calm_display(); break;
        case 5: stormy_display(); break;
    }
}

void update(void) {
    switch(currentScene) {
        case 1: happy_update(); break;
        case 2: sad_update(); break;
        case 3: night_update(); break;
        case 4: calm_update(); break;
        case 5: stormy_update(); break;
    }
}

void timer(int v) {
    update();
    glutTimerFunc(16, timer, 0);
}

void keyboard(unsigned char k, int x, int y) {
    if (k == 27) { // ESC press korle exit
        exit(0);
    }

    // Number keys press kore scene switch kora
    if (k >= '1' && k <= '5') {
        currentScene = k - '0';
        printf("Switched to Scene %d\n", currentScene);
        glutPostRedisplay();
        return;
    }

    // Specific scene er keyboard control (jemon Restart er jonno 'R')
    switch(currentScene) {
        case 1: happy_keyboard(k, x, y); break;
        case 2: sad_keyboard(k, x, y); break;
        case 3: night_keyboard(k, x, y); break;
        case 4: calm_keyboard(k, x, y); break;
        case 5: stormy_keyboard(k, x, y); break;
    }
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, W, 0, H);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(W, H);
    glutInitWindowPosition(60, 40);
    glutCreateWindow("MoodScape: Emotion-Driven Story-Based Scene Generator");

    glClearColor(0, 0, 0, 1);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    // Sob scene er initial setup ekbare kore neya
    happy_initAll();
    sad_initAll();
    night_initAll();
    calm_initAll();
    stormy_initAll();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, timer, 0);

    printf("==================================================\n");
    printf("MoodScape Loaded Successfully!\n");
    printf("Controls:\n");
    printf(" Press 1 : Happy Scene\n");
    printf(" Press 2 : Sad Scene\n");
    printf(" Press 3 : Night Scene\n");
    printf(" Press 4 : Calm Scene (Press 'R' to restart sunrise)\n");
    printf(" Press 5 : Stormy Scene (Press 'R' to restart storm)\n");
    printf(" Press ESC to Quit\n");
    printf("==================================================\n");

    glutMainLoop();
    return 0;
}
