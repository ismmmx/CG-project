/* Scene manager: chooses which scenario is drawn and updated */
#include "../headers/SceneManager.h"
#include "../headers/AudioManager.h"
#include "../headers/Village.h"
#include "../headers/City.h"
#include "../headers/Mountain.h"
#include "../headers/Riverside.h"
#include "../headers/Beach.h"

int currentScene = 4;
int paused = 0;
GLfloat speed = 1.2;

const char *sceneTitle(void)
{
    if (currentScene == 1) return "Village Scenery";
    if (currentScene == 2) return "City Scenery";
    if (currentScene == 3) return "Mountain Scenery";
    if (currentScene == 5) return "Beach Scenery";
    return "Riverside Scenery";
}

void drawCurrentScene(void)
{
    if (currentScene == 1) drawVillage();
    else if (currentScene == 2) drawCity();
    else if (currentScene == 3) drawMountain();
    else if (currentScene == 5) drawBeach();
    else drawRiverside();
}

/* Extra labels for the top bar (only the Riverside scene has them) */
void drawSceneHUD(void)
{
    if (currentScene == 4) drawRiversideHUD();
}

void updateCurrentScene(void)
{
    if (paused) return;
    if (currentScene == 4) updateRiverside();
}

/* Night sky colour for Riverside, sunset colour for the others */
void setSkyColour(void)
{
    if (currentScene == 4 && riversideIsNight()) glClearColor(0.05, 0.05, 0.20, 1.0);
    else glClearColor(0.93, 0.52, 0.26, 1.0);
}

void switchScene(int n)
{
    stopSound();
    currentScene = n;
    paused = 0;
    playSceneAmbient(n);
}

void startScene(void)
{
    if (paused)
    {
        paused = 0;
        playSceneAmbient(currentScene);
    }
}

void pauseScene(void)
{
    paused = 1;
    stopSound();
}

void restartCurrentScene(void)
{
    speed = 1.2;
    if (currentScene == 4) restartRiverside();
    startScene();
}
