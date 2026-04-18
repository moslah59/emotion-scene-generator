#ifndef SCENES_H
#define SCENES_H

// 1: Happy
void happy_initAll(void);
void happy_display(void);
void happy_update(void);
void happy_keyboard(unsigned char k, int x, int y);

// 2: Sad
void sad_initAll(void);
void sad_display(void);
void sad_update(void);
void sad_keyboard(unsigned char k, int x, int y);

// 3: Night
void night_initAll(void);
void night_display(void);
void night_update(void);
void night_keyboard(unsigned char k, int x, int y);

// 4: Calm
void calm_initAll(void);
void calm_display(void);
void calm_update(void);
void calm_keyboard(unsigned char k, int x, int y);

// 5: Stormy
void stormy_initAll(void);
void stormy_display(void);
void stormy_update(void);
void stormy_keyboard(unsigned char k, int x, int y);

#endif
