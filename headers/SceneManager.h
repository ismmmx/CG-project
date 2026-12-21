#ifndef SCENEMANAGER_H
#define SCENEMANAGER_H

/* Keeps track of the current scenario and calls the right scene */
#include "CommonUI.h"

extern int currentScene;      /* 1 to 5 */
extern int paused;            /* 1 when paused */
extern GLfloat speed;         /* normal 1.2, fast 2.4, slow 0.6 */

const char *sceneTitle(void);
void drawCurrentScene(void);
void drawSceneHUD(void);
void updateCurrentScene(void);
void setSkyColour(void);
void switchScene(int n);
void startScene(void);
void pauseScene(void);
void restartCurrentScene(void);

#endif
