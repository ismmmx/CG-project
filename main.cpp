/* A Journey Through Five Landscapes
   Group 3, CSE, Section C, Fall 2026-2027

   Scenario order: 1 Mountain Highway, 2 Sea Beach, 3 City Street,
                   4 Riverside, 5 Village Countryside

   Keys
   Enter / Right arrow / Tab   next (on the intro: start)
   Left arrow / Backspace      back
   Enter on a scene, F6        restart scene
   F1 - F5                     scene 1 - 5
   A                           auto run on / off
   Mouse: bottom bar buttons, and the Continue button on the intro
*/

#ifndef SCENE_MS
#define SCENE_MS 30000      /* time for one scene in auto run (ms) */
#endif

#define FREEGLUT_STATIC
#include <windows.h>
#include <mmsystem.h>
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

/* Window size and name of each screen: 0 intro, 1 to 5 scenarios */
static const int sceneW[6] = {1000, 1000, 1280, 1200, 1000, 960};
static const int sceneH[6] = {640, 600, 720, 640, 525, 540};
static const char *sceneName[6] = {"Introduction", "Mountain Highway", "Sea Beach",
                                   "City Street", "Riverside", "Village Countryside"};

static int activeScene = 0;
static int winW = 1000;
static int winH = 640;
static bool autoOn = true;
static int sceneMs = 0;
static int endedMs = 0;

/* City sounds: the teammate's PlaySoundA calls are routed here.
   The horn plays on its own MCI channel, so the engine loop keeps running.
   The engine loop itself is started by city::enter with PlaySound. */
static BOOL gatedPlaySound(LPCSTR sound, HMODULE module, DWORD flags)
{
    (void)module; (void)flags;
    if (sound != NULL && strstr(sound, "horn") != NULL)
    {
        mciSendStringA("close cityhorn", NULL, 0, NULL);
        mciSendStringA("open \"sounds/city/cityview_horn.wav\" type waveaudio alias cityhorn", NULL, 0, NULL);
        mciSendStringA("play cityhorn from 0", NULL, 0, NULL);
    }
    return TRUE;
}

static void mci(const char *command)
{
    mciSendStringA(command, NULL, 0, NULL);
}

/* ---------- 1 Mountain Highway ---------- */
namespace mountain {
#undef PI
#define glutSwapBuffers() ((void)0)
#define main mountain_unused_main
#include "scenes/mountain.cpp"
#undef main
#undef glutSwapBuffers
#undef PI

void enter(void)
{
    lightState = LIGHT_GREEN;
    targetFactor = 1.0f;
    lightFactor = 1.0f;
    initGL();
}

void draw(void)
{
    display();
}
}

/* ---------- 2 Sea Beach ---------- */
namespace beach {
#undef PI
#define glutSwapBuffers() ((void)0)
#define main beach_unused_main
#include "scenes/beach.cpp"
#undef main
#undef glutSwapBuffers
#undef PI

void enter(void)
{
    initGL();
    mci("close beachsound");
    mci("open \"sounds/beach/SEA_BEACH.mpeg\" type mpegvideo alias beachsound");
    mci("play beachsound repeat");
}

void leave(void)
{
    mci("close beachsound");
}
}

/* ---------- 3 City Street ---------- */
namespace city {
#undef PI
#define glutDisplayFunc(f) ((void)0)
#define glutSwapBuffers() ((void)0)
#define PlaySoundA gatedPlaySound
#define main city_unused_main
#include "scenes/city.cpp"
#undef main
#undef PlaySoundA
#undef glutSwapBuffers
#undef glutDisplayFunc
#undef PI

void enter(void)
{
    init();
    enginePlaying = true;
    /* Engine loop: PlaySound loop, the same way as the riverside road sound */
    ::PlaySoundA("sounds/city/cityview_engine.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
}

void leave(void)
{
    ::PlaySoundA(NULL, 0, 0);
    mci("close cityhorn");
    enginePlaying = false;
    hornTimer = 0;
}

void draw(void)
{
    if (nightMode) displayNight();
    else display();
}
}

/* ---------- 4 Riverside ---------- */
namespace riverside {
#undef PI
#define glutSwapBuffers() ((void)0)
#define main riverside_unused_main
#include "scenes/riverside.cpp"
#undef main
#undef glutSwapBuffers
#undef PI
#undef GREEN
#undef YELLOW
#undef RED

void enter(void)
{
    paused = 0;
    started = 0;
    init();
    startScene();
}

void leave(void)
{
    stopSound();
}

void reshape(int w, int h)
{
    (void)w; (void)h;
    init();
}

void draw(void)
{
    display();
}
}

/* ---------- 5 Village Countryside ---------- */
namespace village {
#undef PI
#define main village_unused_main
#include "scenes/village.cpp"
#undef main
#undef PI

void enter(void)
{
    paused = false;
    resetScenario();
    sound();
}

void leave(void)
{
    mci("close villagesound");
}

void reshape(int w, int h)
{
    (void)w; (void)h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
}

void draw(void)
{
    display();
}
}

/* Reset the OpenGL settings so one scene does not change the next */
static void resetGL(void)
{
    glDisable(GL_BLEND);
    glDisable(GL_LINE_SMOOTH);
    glLineWidth(1.0f);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
}

static void enterScene(int n)
{
    switch (n)
    {
    case 1: mountain::enter(); break;
    case 2: beach::enter(); break;
    case 3: city::enter(); break;
    case 4: riverside::enter(); break;
    case 5: village::enter(); break;
    }
}

static void leaveScene(int n)
{
    switch (n)
    {
    case 2: beach::leave(); break;
    case 3: city::leave(); break;
    case 4: riverside::leave(); break;
    case 5: village::leave(); break;
    }
}

static void onReshape(int w, int h)
{
    if (h == 0) h = 1;
    winW = w;
    winH = h;
    glViewport(0, 0, w, h);
    switch (activeScene)
    {
    case 1: mountain::reshape(w, h); break;
    case 2: beach::reshape(w, h); break;
    case 3: city::reshape(w, h); break;
    case 4: riverside::reshape(w, h); break;
    case 5: village::reshape(w, h); break;
    }
}

static void setTitle(int n)
{
    static char title[160];
    sprintf(title, "A Journey Through Five Landscapes - %s", sceneName[n]);
    glutSetWindowTitle(title);
}

/* Change to screen n: stop the old one, resize the window, start the new one */
static void switchScene(int n)
{
    if (n < 0 || n > 5 || n == activeScene) return;

    leaveScene(activeScene);
    activeScene = n;
    sceneMs = 0;
    endedMs = 0;

    resetGL();
    setTitle(n);
    glutReshapeWindow(sceneW[n], sceneH[n]);
    if (n > 0) enterScene(n);
    onReshape(sceneW[n], sceneH[n]);
    glutPostRedisplay();
}

/* Restart the current scene from its first state */
static void restartScene(void)
{
    if (activeScene == 0) return;
    if (activeScene == 4)
    {
        riverside::restart();
        sceneMs = 0;
        return;
    }
    leaveScene(activeScene);
    resetGL();
    enterScene(activeScene);
    onReshape(sceneW[activeScene], sceneH[activeScene]);
    sceneMs = 0;
    endedMs = 0;
    glutPostRedisplay();
}

static int nextScene(void)
{
    if (activeScene == 0) return 1;
    return activeScene >= 5 ? 1 : activeScene + 1;
}

static int prevScene(void)
{
    if (activeScene <= 1) return 0;
    return activeScene - 1;
}

/* ---------- Bottom bar for every scenario ---------- */
/* Items: 0 Back, 1 Restart, 2 Next, 3 Auto, 4-8 scenario 1 to 5 */
static const int barWidth[9] = {70, 80, 70, 84, 112, 112, 112, 112, 112};
static const int barGap = 6;
static const int barHeight = 30;

static int barX(int i)
{
    int k;
    int total = 0;
    int x;
    for (k = 0; k < 9; k++) total += barWidth[k];
    total += 8 * barGap;
    x = (winW - total) / 2;
    for (k = 0; k < i; k++) x += barWidth[k] + barGap;
    return x;
}

static int barAt(int x, int y)
{
    int i;
    if (activeScene == 0) return -1;
    if (y < winH - barHeight) return -1;
    for (i = 0; i < 9; i++)
    {
        if (x >= barX(i) && x < barX(i) + barWidth[i]) return i;
    }
    return -1;
}

static void pressBar(int i)
{
    if (i == 0) switchScene(prevScene());
    if (i == 1) restartScene();
    if (i == 2) switchScene(nextScene());
    if (i == 3) autoOn = !autoOn;
    if (i >= 4) switchScene(i - 3);
}

/* Pixel coordinates with y from the top of the window */
static void beginPixels(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, winW, 0.0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static void endPixels(void)
{
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

static void fillRect(int x, int yTop, int w, int h, float r, float g, float b, float a)
{
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, winH - yTop);
    glVertex2f(x + w, winH - yTop);
    glVertex2f(x + w, winH - yTop - h);
    glVertex2f(x, winH - yTop - h);
    glEnd();
}

static void drawTextC(int x, int yTop, void *font, float r, float g, float b, const char *s)
{
    const char *p;
    glColor3f(r, g, b);
    glRasterPos2i(x, winH - yTop);
    for (p = s; *p; p++) glutBitmapCharacter(font, *p);
}

static void drawText(int x, int yTop, void *font, const char *s)
{
    drawTextC(x, yTop, font, 1.0f, 1.0f, 1.0f, s);
}

static void drawBottomBar(void)
{
    const char *label[9] = {"< Back", "Restart", "Next >", "", "1 Mountain", "2 Beach",
                            "3 City", "4 Riverside", "5 Village"};
    char autoText[16];
    int i;

    sprintf(autoText, "Auto: %s", autoOn ? "ON" : "OFF");
    label[3] = autoText;

    beginPixels();
    fillRect(0, winH - barHeight, winW, barHeight, 0.05f, 0.05f, 0.10f, 0.85f);
    for (i = 0; i < 9; i++)
    {
        int isCurrent = (i >= 4 && i - 3 == activeScene);
        if (isCurrent) fillRect(barX(i), winH - barHeight + 3, barWidth[i], barHeight - 6, 1.0f, 0.85f, 0.25f, 1.0f);
        else fillRect(barX(i), winH - barHeight + 3, barWidth[i], barHeight - 6, 0.20f, 0.32f, 0.55f, 1.0f);
        if (isCurrent) drawTextC(barX(i) + 6, winH - barHeight + 19, GLUT_BITMAP_HELVETICA_12, 0.0f, 0.0f, 0.0f, label[i]);
        else drawText(barX(i) + 6, winH - barHeight + 19, GLUT_BITMAP_HELVETICA_12, label[i]);
    }
    endPixels();
}

/* ---------- Intro page ---------- */
/* Continue button position (top-left origin) */
static const int introBtnX = 370;
static const int introBtnY = 540;
static const int introBtnW = 260;
static const int introBtnH = 40;

static void drawIntro(void)
{
    int i;
    const char *members[5][4] = {
        {"1", "GOLAM MOHAMMED OMI", "23-51642-2", "Mountain Highway"},
        {"2", "ISHMAM MUBTASIM", "23-51771-2", "Riverside"},
        {"3", "NILADRI BISWAS", "23-53431-3", "Sea Beach"},
        {"4", "KAZI RAYHAN AHMMED BIN FARUK", "23-54790-3", "Village Countryside"},
        {"5", "MD MASUDUR RAHMAN REDOY", "23-55252-3", "City Street"}
    };

    beginPixels();
    fillRect(0, 0, winW, winH, 0.06f, 0.09f, 0.18f, 1.0f);

    drawText(60, 40, GLUT_BITMAP_TIMES_ROMAN_24, "AMERICAN INTERNATIONAL UNIVERSITY-BANGLADESH (AIUB)");
    drawText(60, 70, GLUT_BITMAP_HELVETICA_18, "Department of Computer Science  |  Semester: Fall 2026-2027");
    drawText(60, 98, GLUT_BITMAP_HELVETICA_18, "Course Title: COMPUTER GRAPHICS");
    drawTextC(60, 126, GLUT_BITMAP_HELVETICA_18, 1.0f, 0.85f, 0.25f, "Task: Project - A Journey Through Five Landscapes");
    drawText(60, 152, GLUT_BITMAP_HELVETICA_12, "Group 3  |  Program: CSE  |  Section: C  |  Members: 5");

    /* Member table */
    fillRect(60, 170, 880, 24, 0.20f, 0.32f, 0.55f, 1.0f);
    drawText(70, 187, GLUT_BITMAP_HELVETICA_12, "No.");
    drawText(120, 187, GLUT_BITMAP_HELVETICA_12, "Name");
    drawText(420, 187, GLUT_BITMAP_HELVETICA_12, "Student ID");
    drawText(580, 187, GLUT_BITMAP_HELVETICA_12, "Scenario");
    for (i = 0; i < 5; i++)
    {
        int y = 194 + i * 26;
        if (i % 2 == 0) fillRect(60, y, 880, 26, 0.12f, 0.18f, 0.32f, 1.0f);
        else fillRect(60, y, 880, 26, 0.09f, 0.14f, 0.26f, 1.0f);
        drawText(70, y + 17, GLUT_BITMAP_HELVETICA_12, members[i][0]);
        drawText(120, y + 17, GLUT_BITMAP_HELVETICA_12, members[i][1]);
        drawText(420, y + 17, GLUT_BITMAP_HELVETICA_12, members[i][2]);
        drawText(580, y + 17, GLUT_BITMAP_HELVETICA_12, members[i][3]);
    }

    drawText(60, 360, GLUT_BITMAP_HELVETICA_18, "Submitted To:");
    drawText(60, 384, GLUT_BITMAP_HELVETICA_12, "Teacher: MAHFUJUR RAHMAN");
    drawText(60, 402, GLUT_BITMAP_HELVETICA_12, "Assistant Professor, Faculty");
    drawText(60, 420, GLUT_BITMAP_HELVETICA_12, "Department of Computer Science, AIUB");
    drawText(60, 438, GLUT_BITMAP_HELVETICA_12, "Mail: mahfuj@aiub.edu");
    drawText(60, 464, GLUT_BITMAP_HELVETICA_12, "Date of Submission: 21-12-2026");

    /* Continue button */
    fillRect(introBtnX, introBtnY, introBtnW, introBtnH, 0.95f, 0.60f, 0.15f, 1.0f);
    drawTextC(introBtnX + 22, introBtnY + 26, GLUT_BITMAP_HELVETICA_18, 0.0f, 0.0f, 0.0f, "Press ENTER to continue");

    drawText(60, 610, GLUT_BITMAP_HELVETICA_12, "Keys: Enter/Right = next  |  Left = back  |  Enter (in a scene) = restart  |  A = auto run on/off");
    endPixels();
}

static void onDisplay(void)
{
    switch (activeScene)
    {
    case 0: drawIntro(); break;
    case 1: mountain::draw(); break;
    case 2: beach::display(); break;
    case 3: city::draw(); break;
    case 4: riverside::draw(); break;
    case 5: village::draw(); break;
    }
    if (activeScene > 0) drawBottomBar();
    glutSwapBuffers();
}

static void onKeyboard(unsigned char key, int x, int y)
{
    if (activeScene == 0)
    {
        if (key == 13 || key == 9) switchScene(1);
        return;
    }

    if (key == 9) { switchScene(nextScene()); return; }    /* Tab */
    if (key == 8) { switchScene(prevScene()); return; }    /* Backspace */
    if (key == 13) { restartScene(); return; }             /* Enter */
    if (key == 'a' || key == 'A') { autoOn = !autoOn; return; }

    switch (activeScene)
    {
    case 1: mountain::handleKeypress(key, x, y); break;
    case 2: beach::keyboard(key, x, y); break;
    case 3: city::keyboard(key, x, y); break;
    case 4: riverside::keyboard(key, x, y); break;
    case 5: village::keyboard(key, x, y); break;
    }
}

static void onSpecial(int key, int x, int y)
{
    if (key >= GLUT_KEY_F1 && key <= GLUT_KEY_F5)
    {
        switchScene(key - GLUT_KEY_F1 + 1);
        return;
    }
    if (key == GLUT_KEY_F6) { restartScene(); return; }
    if (key == GLUT_KEY_RIGHT) { switchScene(nextScene()); return; }
    if (key == GLUT_KEY_LEFT) { switchScene(prevScene()); return; }

    if (activeScene == 2) beach::special(key, x, y);
    if (activeScene == 3) city::specialKeys(key, x, y);
}

static void onMouse(int button, int state, int x, int y)
{
    int b;

    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;

    if (activeScene == 0)
    {
        if (x >= introBtnX && x <= introBtnX + introBtnW && y >= introBtnY && y <= introBtnY + introBtnH)
            switchScene(1);
        return;
    }

    b = barAt(x, y);
    if (b >= 0)
    {
        pressBar(b);
        return;
    }

    if (activeScene == 3) city::mouse(button, state, x, y);
    if (activeScene == 4)
    {
        riverside::mouse(button, state, x, y);
        /* A click on the riverside scenario boxes opens that scene */
        if (riverside::scenario != 4)
        {
            int next = riverside::scenario;
            riverside::scenario = 4;
            switchScene(next);
        }
    }
}

/* Auto run: each scenario runs for SCENE_MS, the village ends with its story */
static void onAutoTick(int value)
{
    (void)value;
    if (autoOn && activeScene > 0)
    {
        sceneMs += 100;
        if (activeScene == 5 && village::scenarioEnded)
        {
            endedMs += 100;
            if (endedMs >= 4000) switchScene(nextScene());
        }
        else if (sceneMs >= SCENE_MS)
        {
            switchScene(nextScene());
        }
    }
    glutTimerFunc(100, onAutoTick, 0);
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowPosition(60, 40);
    glutInitWindowSize(sceneW[0], sceneH[0]);
    glutCreateWindow("A Journey Through Five Landscapes");

    glutDisplayFunc(onDisplay);
    glutReshapeFunc(onReshape);
    glutKeyboardFunc(onKeyboard);
    glutSpecialFunc(onSpecial);
    glutMouseFunc(onMouse);

    /* Timers start once for all scenes; only the active scene is drawn */
    glutTimerFunc(16, mountain::update, 0);
    glutTimerFunc(16, beach::timer, 0);
    glutTimerFunc(16, city::update, 0);
    glutTimerFunc(16, riverside::update, 0);
    glutTimerFunc(16, village::updateBird, 0);
    glutTimerFunc(16, village::updateScenario, 0);
    glutTimerFunc(100, onAutoTick, 0);

    /* Open the intro page first */
    activeScene = 0;
    resetGL();
    setTitle(0);
    onReshape(sceneW[0], sceneH[0]);

    glutMainLoop();
    return 0;
}
