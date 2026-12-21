#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <cstring>
#define PI 3.1415926f

// Reference used: moving_animations.cpp (glutTimerFunc, position update,
// glutPostRedisplay, glPushMatrix, glTranslatef, glPopMatrix)
GLfloat birdX = 0.0f;
GLfloat birdSpeed = 0.02f;
GLfloat wingPhase = 0.0f;
GLfloat wingFlap = 0.0f;

// Scenario phases (0 = door opens, 1 = human exits door, 2 = human boards car, 3 = car drives)
int phase = 0;
GLfloat doorOpen = 0.0f;
GLfloat humanProgress = 0.0f;
bool humanVisible = true;
GLfloat legPhase = 0.0f;
int holdFrames = 0;

// Car starts parked beside the house (local x is -0.70..-0.26, so +0.72f sits beside the house)
GLfloat carX = -0.2f;
GLfloat carSpeed = 0.010f;

// NEW: global pause flag (toggled by SPACE bar)
bool paused = false;
// NEW: end-of-scenario blink state
bool scenarioEnded = false;
int  blinkCounter  = 0;
bool blinkOn       = true;

// Smoothstep easing: t in [0,1] -> smooth 0..1 (ease-in-out)
float smoothstep(float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

// NEW: bitmap text helper
void renderBitmapString(float x, float y, float z, void *font, const char *string) {
    const char *c;
    glRasterPos3f(x, y, z);
    for (c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }
}

// CHANGED: respect `paused`
void updateBird(int value) {
    if (!paused) {
        birdX += birdSpeed;
        if (birdX > 1.30f) {
            birdX = -1.30f;
        }

        wingPhase += 0.22f;
        wingFlap = sin(wingPhase) * 0.045f;
    }
    glutPostRedisplay();
    glutTimerFunc(16, updateBird, 0);
}

void updateHuman() {
    if (phase == 0) {
        doorOpen += 0.04f;
        if (doorOpen >= 1.0f) {
            doorOpen = 1.0f;
            humanProgress = 0.0f;
            phase = 1;
        }
    } else if (phase == 1) {
        humanProgress += 0.01f;
        legPhase += 0.10f;
        if (humanProgress > 0.35f && doorOpen > 0.0f) {
            doorOpen -= 0.08f;
            if (doorOpen < 0.0f) {
                doorOpen = 0.0f;
            }
        }
        if (humanProgress >= 1.0f) {
            humanProgress = 0.0f;
            phase = 2;                  // no hold — go straight to boarding
        }
    } else if (phase == 2) {
        humanProgress += 0.004f;        // slower so visual speed matches phase 1
        legPhase += 0.05f;
        if (humanProgress >= 1.0f) {
            humanProgress = 1.0f;
            humanVisible = false;
            phase = 3;
        }
    }
}

void updateCar() {
    if (phase == 3 && !scenarioEnded) {
        carX += carSpeed;

        if (carX > 1.75f) {
            scenarioEnded = true;
            blinkCounter  = 0;
            blinkOn       = true;      // start visible
        }
    }

    // One-shot blink: normal -> black -> normal -> black (permanent)
    if (scenarioEnded) {
        blinkCounter++;

        if (blinkCounter == 6)  blinkOn = false;   // ~100ms → BLACK
        if (blinkCounter == 12) blinkOn = true;    // ~200ms → normal
        if (blinkCounter == 18) blinkOn = false;   // ~300ms → BLACK forever
        // after 18, no more toggles → blinkOn stays false → scene stays black
    }
}
// CHANGED: respect `paused`
void updateScenario(int value) {
    if (!paused) {
        updateHuman();
        updateCar();
    }
    glutPostRedisplay();
    glutTimerFunc(16, updateScenario, 0);
}

//restart
void resetScenario() {
    phase = 0;
    doorOpen = 0.0f;
    humanProgress = 0.0f;
    humanVisible = true;
    legPhase = 0.0f;
    holdFrames = 0;
    carX = -0.2f;
    scenarioEnded = false;
    blinkCounter  = 0;
    blinkOn       = true;
    glutPostRedisplay();
}

// CHANGED: SPACE toggles pause
void keyboard(unsigned char key, int x, int y) {
    if (key == '1') {
        resetScenario();
    }
    if (key == ' ') {          // SPACE bar -> pause / resume
        paused = !paused;
        glutPostRedisplay();
    }
}

// Plays the village sound once (MCI, mp3)
void sound()
{
#ifdef _WIN32
    mciSendStringA("close villagesound", NULL, 0, NULL);
    mciSendStringA("open \"sounds/village/village.mp3\" type mpegvideo alias villagesound", NULL, 0, NULL);
    mciSendStringA("play villagesound", NULL, 0, NULL);
#endif
}

void display() {
    // Blackout phase: draw solid black and skip the scene
    if (scenarioEnded && !blinkOn) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);   // pure black
        glClear(GL_COLOR_BUFFER_BIT);
        glFlush();
        return;
    }

    glClearColor(0.14f, 0.58f, 0.89f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // 1. Road
    glColor3f(0.18f, 0.20f, 0.23f);
    glBegin(GL_QUADS);
    glVertex2f(-1.0f, -0.40f);
    glVertex2f( 1.0f, -0.40f);
    glVertex2f( 1.0f, -1.0f);
    glVertex2f(-1.0f, -1.0f);
    glEnd();

    // White upper & lower road borders
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(-1.0f, -0.43f);
    glVertex2f( 1.0f, -0.43f);
    glVertex2f( 1.0f, -0.44f);
    glVertex2f(-1.0f, -0.44f);
    glEnd();

    glBegin(GL_QUADS);
    glVertex2f(-1.0f, -0.96f);
    glVertex2f( 1.0f, -0.96f);
    glVertex2f( 1.0f, -0.97f);
    glVertex2f(-1.0f, -0.97f);
    glEnd();

    // White dashed center road stripes
    for (float x = -0.90f; x < 1.0f; x += 0.25f) {
        glBegin(GL_QUADS);
        glVertex2f(x,         -0.69f);
        glVertex2f(x + 0.12f, -0.69f);
        glVertex2f(x + 0.12f, -0.71f);
        glVertex2f(x,         -0.71f);
        glEnd();
    }

//Car
    glPushMatrix();
    glTranslatef(carX, 0.0f, 0.0f);

    // Car Upper Body
    glColor3f(0.90f, 0.20f, 0.20f);
    glBegin(GL_QUADS);
    glVertex2f( -0.66f, -0.59f);
    glVertex2f( -0.60f,-0.48f);
    glVertex2f( -0.40f, -0.48f);
    glVertex2f(-0.32f, -0.59f);
    glEnd();

    // Car Window
    glColor3f(0.75f, 0.90f, 0.98f);
    glBegin(GL_QUADS);
    glVertex2f(-0.62f, -0.56f);
    glVertex2f(-0.59f, -0.50f );
    glVertex2f(-0.50f, -0.50f);
    glVertex2f(-0.50f, -0.56f);
    glEnd();

    // Car Window
    glColor3f(0.75f, 0.90f, 0.98f);
    glBegin(GL_QUADS);
    glVertex2f(-0.49f, -0.50f);
    glVertex2f(-0.41f, -0.50f);
    glVertex2f(-0.36f, -0.56f);
    glVertex2f(-0.49f, -0.56f);
    glEnd();

    // Car Lower Body
    glColor3f(0.90f, 0.20f, 0.20f);
    glBegin(GL_QUADS);
    glVertex2f(-0.70f, -0.56f);
    glVertex2f(-0.26f, -0.56f);
    glVertex2f(-0.26f, -0.68f);
    glVertex2f(-0.70f, -0.68f);
    glEnd();

    //headlight
     glColor3f(1.0f, 0.85f, 0.25f);
     glBegin(GL_QUADS);
     glVertex2f( -0.26f, -0.58f);
     glVertex2f( -0.26f, -0.62f);
     glVertex2f( -0.27f, -0.62f);
     glVertex2f( -0.27f, -0.58f);
     glEnd();

     //Taillight
     glColor3f(0.65f, 0.05f, 0.05f);
     glBegin(GL_QUADS);
     glVertex2f(-0.70f, -0.56f);
     glVertex2f(-0.68f, -0.56f);
     glVertex2f(-0.68f, -0.62f);
     glVertex2f(-0.70f, -0.62f);
     glEnd();

    int i;
    int triangleAmount = 100;
    GLfloat radius = 0.05f;
    GLfloat twicePi = 2.0f * PI;

    // Rear Wheel - Tire
    GLfloat x1 = -0.60f;
    GLfloat y1 = -0.69f;
    glColor3f(0.08f, 0.08f, 0.08f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x1, y1);
        for (i = 0; i <= triangleAmount; i++) {
            glVertex2f(x1 + (radius * cos(i * twicePi / triangleAmount)),
                       y1 + (radius * sin(i * twicePi / triangleAmount)));
        }
    glEnd();

    // Rear Wheel - Rim
    glColor3f(0.75f, 0.75f, 0.75f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x1, y1);
        for (i = 0; i <= triangleAmount; i++) {
            glVertex2f(x1 + ((radius * 0.5f) * cos(i * twicePi / triangleAmount)),
                       y1 + ((radius * 0.5f) * sin(i * twicePi / triangleAmount)));
        }
    glEnd();

    // Front Wheel - Tire
    GLfloat x2 = -0.38f;
    GLfloat y2 = -0.69f;
    glColor3f(0.08f, 0.08f, 0.08f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x2, y2);
        for (i = 0; i <= triangleAmount; i++) {
            glVertex2f(x2 + (radius * cos(i * twicePi / triangleAmount)),
                       y2 + (radius * sin(i * twicePi / triangleAmount)));
        }
    glEnd();

    // Front Wheel - Rim
    glColor3f(0.75f, 0.75f, 0.75f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x2, y2);
        for (i = 0; i <= triangleAmount; i++) {
            glVertex2f(x2 + ((radius * 0.5f) * cos(i * twicePi / triangleAmount)),
                       y2 + ((radius * 0.5f) * sin(i * twicePi / triangleAmount)));
        }
    glEnd();
    glPopMatrix();

    //Sun
    GLfloat x3 = 0.8f;
    GLfloat y3 = 0.80f;
    glColor3f(0.55f, 0.85f, 0.45f); //Outer Circle
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x3, y3);
        for (i = 0; i <= triangleAmount; i++) {
            glVertex2f(x3 + (3*radius * cos(i * twicePi / triangleAmount)),
                       y3 + (3*radius * sin(i * twicePi / triangleAmount)));
        }
    glEnd();

    // Inner circle
    glColor3f(1.0f, 0.90f, 0.05f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x3, y3);
        for (i = 0; i <= triangleAmount; i++) {
            glVertex2f(x3 + ((4*radius * 0.5f) * cos(i * twicePi / triangleAmount)),
                       y3 + ((4*radius * 0.5f) * sin(i * twicePi / triangleAmount)));
        }
    glEnd();

    //Grean Space
     glColor3f(0.38f, 0.74f, 0.42f);
     glBegin(GL_QUADS);
     glVertex2f(-1.0f,  0.0f);
     glVertex2f(1.0f,   0.0f);
     glVertex2f(1.0f,  -0.40f);
     glVertex2f(-1.0f, -0.40f);
     glEnd();

    // Back Mountains
    glColor3f(0.18f, 0.62f, 0.24f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-1.20f,  0.00f);
    glVertex2f(-0.80f,  0.40f);
    glVertex2f(-0.40f,  0.00f);
    glVertex2f(-0.50f,  0.05f);
    glVertex2f( 0.00f,  0.40f);
    glVertex2f( 0.30f,  0.05f);
    glEnd();

    // Back Mountains Shadow
    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.80f,  0.40f);
    glVertex2f(-0.40f,  0.00f);
    glVertex2f(-0.80f,  0.00f);
    glVertex2f( 0.00f,  0.40f);
    glVertex2f( 0.30f,  0.05f);
    glVertex2f( 0.00f,  0.05f);
    glEnd();

    // 2. Front Mountain
    glColor3f(0.24f, 0.68f, 0.28f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-1.00f,  0.00f);
    glVertex2f(-0.30f,  0.40f);
    glVertex2f( 0.00f,  0.00f);
    glVertex2f(-0.10f,  0.00f);
    glVertex2f( 0.30f,  0.40f);
    glVertex2f( 0.80f,  0.00f);
    glVertex2f( 0.20f,  0.00f);
    glVertex2f( 0.79f,  0.40f);
    glVertex2f( 1.40f,  0.00f);
    glEnd();

    // Front Mountains Shadow
    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.30f,  0.40f);
    glVertex2f( 0.00f,  0.00f);
    glVertex2f(-0.30f,  0.00f);
    glVertex2f( 0.30f,  0.40f);
    glVertex2f( 0.80f,  0.00f);
    glVertex2f( 0.30f,  0.00f);
    glVertex2f( 0.79f,  0.40f);
    glVertex2f( 1.40f,  0.00f);
    glVertex2f( 0.79f,  0.00f);
    glEnd();

    //House
    //Roof
    glColor3f(0.58f, 0.25f, 0.12f);
    glBegin(GL_QUADS);
    glVertex2f(-0.16f, -0.06f);
    glVertex2f(-0.00f,  0.10f);
    glVertex2f(0.30f,   0.10f);
    glVertex2f(0.16f, -0.06f);
    glEnd();

    glColor3f(0.58f, 0.25f, 0.12f);
    glBegin(GL_QUADS);
    glVertex2f(0.28f, 0.10f);
    glVertex2f(0.32f, 0.10f);
    glVertex2f(0.40f, -0.06f);
    glVertex2f(0.36f, -0.06f);
    glEnd();

    //Window Wall
    glColor3f(0.93f, 0.84f, 0.63f);
    glBegin(GL_QUADS);
    glVertex2f(-0.14f, -0.06f);
    glVertex2f( 0.16f, -0.06f);
    glVertex2f( 0.16f, -0.30f);
    glVertex2f(-0.14f, -0.30f);
    glEnd();

    //door Wall
    glColor3f(0.92f, 0.78f, 0.56f);
    glBegin(GL_POLYGON);
    glVertex2f( 0.16f, -0.06f);
    glVertex2f( 0.30f,  0.10f);
    glVertex2f( 0.38f, -0.06f);
    glVertex2f( 0.38f, -0.26f);
    glVertex2f( 0.16f, -0.30f);
    glEnd();

    //door
    if (doorOpen > 0.0f) {
        glColor3f(0.10f, 0.07f, 0.05f);
        glBegin(GL_QUADS);
        glVertex2f(0.25f, -0.285f);
        glVertex2f(0.25f, -0.12f);
        glVertex2f(0.32f, -0.12f);
        glVertex2f(0.32f, -0.27f);
        glEnd();
    }
    float dw = 0.07f * (1.0f - 0.85f * doorOpen);
    glColor3f(0.42f, 0.20f, 0.08f);
    glBegin(GL_QUADS);
    glVertex2f(0.25f,      -0.285f);
    glVertex2f(0.25f,      -0.12f);
    glVertex2f(0.25f + dw, -0.12f);
    glVertex2f(0.25f + dw, -0.27f);
    glEnd();

    //Window outer
    glColor3f(0.55f, 0.30f, 0.14f);
    glBegin(GL_QUADS);
    glVertex2f(-0.08f, -0.15f);
    glVertex2f( 0.08f, -0.15f);
    glVertex2f( 0.08f, -0.26f);
    glVertex2f(-0.08f, -0.26f);
    glEnd();

    //Window inner
    glColor3f(0.96f, 0.93f, 0.86f);
    glBegin(GL_QUADS);
    glVertex2f(-0.06f, -0.17f);
    glVertex2f( 0.06f, -0.17f);
    glVertex2f( 0.06f, -0.24f);
    glVertex2f(-0.06f, -0.24f);
    glEnd();

    //window horizontal bar
    glColor3f(0.55f, 0.30f, 0.14f);
    glBegin(GL_QUADS);
    glVertex2f(-0.01f, -0.17f);
    glVertex2f( 0.01f, -0.17f);
    glVertex2f( 0.01f, -0.24f);
    glVertex2f(-0.01f, -0.24f);
    glEnd();

    //Window Vertical bar
    glColor3f(0.55f, 0.30f, 0.14f);
    glBegin(GL_QUADS);
    glVertex2f(-0.06f, -0.20f);
    glVertex2f( 0.06f, -0.20f);
    glVertex2f( 0.06f, -0.21f);
    glVertex2f(-0.06f, -0.21f);
    glEnd();

    //house baricate
    glColor3f(0.98f, 0.99f, 0.98f);
    for (float x = -0.20f; x <= 0.15f; x += 0.02f) {
        glBegin(GL_QUADS);
        glVertex2f(x,          -0.36f);
        glVertex2f(x + 0.01f,  -0.36f);
        glVertex2f(x + 0.01f,  -0.28f);
        glVertex2f(x,          -0.28f);
        glEnd();

        glBegin(GL_TRIANGLES);
        glVertex2f(x,          -0.28f);
        glVertex2f(x + 0.01f,  -0.28f);
        glVertex2f(x + 0.005f, -0.27f);
        glEnd();
    }

    //vertical bar of baricate
    glColor3f(0.98f, 0.99f, 0.98f);
    glBegin(GL_QUADS);
    glVertex2f(-0.22f, -0.30f);
    glVertex2f(0.16f,  -0.30f);
    glVertex2f(0.16f,  -0.31f);
    glVertex2f(-0.22f, -0.31f);
    glEnd();

    glColor3f(0.98f, 0.99f, 0.98f);
    glBegin(GL_QUADS);
    glVertex2f(-0.22f, -0.33f);
    glVertex2f(0.16f,  -0.33f);
    glVertex2f(0.16f,  -0.34f);
    glVertex2f(-0.22f, -0.34f);
    glEnd();

    //Grass Drawing
    for (float x = -0.96f; x < 1.0f; x += 0.20f) {
        glColor3f(0.14f, 0.58f, 0.22f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.015f, -0.40f);
        glVertex2f(x + 0.005f, -0.40f);
        glVertex2f(x - 0.022f, -0.34f);
        glEnd();

        glColor3f(0.08f, 0.36f, 0.13f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.002f, -0.40f);
        glVertex2f(x + 0.018f, -0.40f);
        glVertex2f(x + 0.024f, -0.325f);
        glEnd();
    }

    for (float x = -0.96f; x < -0.20f; x += 0.10f) {
        glColor3f(0.14f, 0.58f, 0.22f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.015f, -0.20f);
        glVertex2f(x + 0.005f, -0.20f);
        glVertex2f(x - 0.022f, -0.15f);
        glEnd();

        glColor3f(0.08f, 0.36f, 0.13f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.002f, -0.20f);
        glVertex2f(x + 0.018f, -0.20f);
        glVertex2f(x + 0.024f, -0.15f);
        glEnd();
    }

    for (float x = 0.40f; x < 1.0f; x += 0.10f) {
        glColor3f(0.14f, 0.58f, 0.22f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.015f, -0.20f);
        glVertex2f(x + 0.005f, -0.20f);
        glVertex2f(x - 0.022f, -0.15f);
        glEnd();

        glColor3f(0.08f, 0.36f, 0.13f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.002f, -0.20f);
        glVertex2f(x + 0.018f, -0.20f);
        glVertex2f(x + 0.024f, -0.15f);
        glEnd();
    }

    for (float x = 0.40f; x < 1.0f; x += 0.10f) {
        glColor3f(0.14f, 0.58f, 0.22f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.015f, -0.20f);
        glVertex2f(x + 0.005f, -0.20f);
        glVertex2f(x - 0.022f, -0.15f);
        glEnd();

        glColor3f(0.08f, 0.36f, 0.13f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.002f, -0.20f);
        glVertex2f(x + 0.018f, -0.20f);
        glVertex2f(x + 0.024f, -0.15f);
        glEnd();
    }

    // Windmill body
    glColor3f(0.76f, 0.56f, 0.28f);
    glBegin(GL_QUADS);
    glVertex2f(-0.80f, -0.12f);
    glVertex2f(-0.70f,  0.14f);
    glVertex2f(-0.60f,  0.14f);
    glVertex2f(-0.50f, -0.12f);
    glEnd();

    // Roof
    glColor3f(0.45f, 0.25f, 0.08f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.72f,  0.14f);
    glVertex2f(-0.64f,  0.24f);
    glVertex2f(-0.58f,  0.14f);
    glEnd();

    // Upper Window
    glColor3f(0.36f, 0.20f, 0.07f);
    glBegin(GL_QUADS);
    glVertex2f(-0.69f,  0.12f);
    glVertex2f(-0.62f,  0.12f);
    glVertex2f(-0.62f,  0.04f);
    glVertex2f(-0.69f,  0.04f);
    glEnd();

    // Door
    glColor3f(0.36f, 0.20f, 0.07f);
    glBegin(GL_QUADS);
    glVertex2f(-0.69f, -0.02f);
    glVertex2f(-0.62f, -0.02f);
    glVertex2f(-0.62f, -0.12f);
    glVertex2f(-0.69f, -0.12f);
    glEnd();

    // Blade 1: Upper right
    glColor3f(0.55f, 0.35f, 0.14f);
    glBegin(GL_QUADS);
    glVertex2f(-0.63f, 0.16f);
    glVertex2f(-0.81f, 0.30f);
    glVertex2f(-0.85f, 0.28f);
    glVertex2f(-0.67f, 0.14f);
    glEnd();

    // Blade 2: Upper left
    glColor3f(0.55f, 0.35f, 0.14f);
    glBegin(GL_QUADS);
    glVertex2f(-0.63f, 0.14f);
    glVertex2f(-0.45f, 0.28f);
    glVertex2f(-0.49f, 0.30f);
    glVertex2f(-0.67f, 0.16f);
    glEnd();

    // Blade 3: Lower left
    glColor3f(0.55f, 0.35f, 0.14f);
    glBegin(GL_QUADS);
    glVertex2f(-0.67f, 0.14f);
    glVertex2f(-0.49f, 0.00f);
    glVertex2f(-0.45f, 0.02f);
    glVertex2f(-0.63f, 0.16f);
    glEnd();

    // Blade 4: Lower right
    glColor3f(0.55f, 0.35f, 0.14f);
    glBegin(GL_QUADS);
    glVertex2f(-0.67f, 0.16f);
    glVertex2f(-0.85f, 0.02f);
    glVertex2f(-0.81f, 0.00f);
    glVertex2f(-0.63f, 0.14f);
    glEnd();

    // Square Center
    glColor3f(0.85f, 0.65f, 0.35f);
    glBegin(GL_QUADS);
    glVertex2f(-0.62f, 0.14f);
    glVertex2f(-0.66f, 0.14f);
    glVertex2f(-0.66f, 0.18f);
    glVertex2f(-0.62f, 0.18f);
    glEnd();

    //tree
    glColor3f(0.85f, 0.65f, 0.35f);
    glBegin(GL_QUADS);
    glVertex2f(-0.40f, -0.30f);
    glVertex2f(-0.40f, -0.24f);
    glVertex2f(-0.36f, -0.24f);
    glVertex2f(-0.36f, -0.30f);
    glEnd();

    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.48f, -0.24f);
    glVertex2f(-0.38f, -0.10f);
    glVertex2f(-0.28f, -0.24f);
    glEnd();

    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.46f, -0.14f);
    glVertex2f(-0.38f,  0.04f);
    glVertex2f(-0.30f, -0.14f);
    glEnd();

    // Tree 2
    glColor3f(0.85f, 0.65f, 0.35f);
    glBegin(GL_QUADS);
    glVertex2f(0.78f, -0.26f);
    glVertex2f(0.78f, -0.20f);
    glVertex2f(0.82f, -0.20f);
    glVertex2f(0.82f, -0.26f);
    glEnd();

    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(0.70f, -0.20f);
    glVertex2f(0.80f, -0.06f);
    glVertex2f(0.90f, -0.20f);
    glEnd();

    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(0.72f, -0.10f);
    glVertex2f(0.80f,  0.08f);
    glVertex2f(0.88f, -0.10f);
    glEnd();

    // Tree 3
    glColor3f(0.85f, 0.65f, 0.35f);
    glBegin(GL_QUADS);
    glVertex2f(0.623f, -0.271f);
    glVertex2f(0.623f, -0.220f);
    glVertex2f(0.657f, -0.220f);
    glVertex2f(0.657f, -0.271f);
    glEnd();

    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(0.555f, -0.220f);
    glVertex2f(0.640f, -0.101f);
    glVertex2f(0.725f, -0.220f);
    glEnd();

    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(0.572f, -0.135f);
    glVertex2f(0.640f,  0.018f);
    glVertex2f(0.708f, -0.135f);
    glEnd();

    // Tree 4
    glColor3f(0.85f, 0.65f, 0.35f);
    glBegin(GL_QUADS);
    glVertex2f(0.902f, -0.284f);
    glVertex2f(0.902f, -0.230f);
    glVertex2f(0.938f, -0.230f);
    glVertex2f(0.938f, -0.284f);
    glEnd();

    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(0.830f, -0.230f);
    glVertex2f(0.920f, -0.104f);
    glVertex2f(1.010f, -0.230f);
    glEnd();

    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
    glVertex2f(0.848f, -0.140f);
    glVertex2f(0.920f,  0.022f);
    glVertex2f(0.992f, -0.140f);
    glEnd();

    // Street Light
    // Base
    glColor3f(0.24f, 0.25f, 0.26f);
    glBegin(GL_QUADS);
    glVertex2f(-0.90f, -0.40f);
    glVertex2f(-0.90f, -0.30f);
    glVertex2f(-0.94f, -0.30f);
    glVertex2f(-0.94f, -0.40f);
    glEnd();

    // Main vertical pole
    glColor3f(0.35f, 0.36f, 0.37f);
    glBegin(GL_QUADS);
    glVertex2f(-0.93f, -0.30f);
    glVertex2f(-0.93f, -0.08f);
    glVertex2f(-0.91f,  -0.08f);
    glVertex2f(-0.91f,  -0.30f);
    glEnd();

    // Angled support arm
    glColor3f(0.35f, 0.36f, 0.37f);
    glBegin(GL_QUADS);
    glVertex2f(-0.91f, -0.10f);
    glVertex2f(-0.86f, -0.08f);
    glVertex2f(-0.86f, -0.10f);
    glVertex2f(-0.91f, -0.14f);
    glEnd();

    // Lamp holder
    glColor3f(0.22f, 0.23f, 0.24f);
    glBegin(GL_QUADS);
    glVertex2f(-0.86f,  -0.07f);
    glVertex2f(-0.78f,  -0.07f);
    glVertex2f(-0.78f,  -0.12f);
    glVertex2f(-0.86f, -0.12f);
    glEnd();

    // bulb
    glColor3f(0.98f, 0.89f, 0.56f);
    glBegin(GL_QUADS);
    glVertex2f(-0.85f,  -0.12f);
    glVertex2f(-0.79f,  -0.12f);
    glVertex2f(-0.79f,  -0.14f);
    glVertex2f(-0.85f,  -0.14f);
    glEnd();

    // Street Light Right side
    // Base
    glColor3f(0.24f, 0.25f, 0.26f);
    glBegin(GL_QUADS);
    glVertex2f(0.90f, -0.40f);
    glVertex2f(0.90f, -0.30f);
    glVertex2f(0.94f, -0.30f);
    glVertex2f(0.94f, -0.40f);
    glEnd();

    // Main vertical pole
    glColor3f(0.35f, 0.36f, 0.37f);
    glBegin(GL_QUADS);
    glVertex2f(0.93f, -0.30f);
    glVertex2f(0.93f, -0.08f);
    glVertex2f(0.91f,  -0.08f);
    glVertex2f(0.91f,  -0.30f);
    glEnd();

    // Angled support arm
    glColor3f(0.35f, 0.36f, 0.37f);
    glBegin(GL_QUADS);
    glVertex2f(0.91f, -0.10f);
    glVertex2f(0.86f, -0.08f);
    glVertex2f(0.86f, -0.10f);
    glVertex2f(0.91f, -0.14f);
    glEnd();

    // Lamp holder
    glColor3f(0.22f, 0.23f, 0.24f);
    glBegin(GL_QUADS);
    glVertex2f(0.86f,  -0.07f);
    glVertex2f(0.78f,  -0.07f);
    glVertex2f(0.78f,  -0.12f);
    glVertex2f(0.86f, -0.12f);
    glEnd();

    // bulb
    glColor3f(0.98f, 0.89f, 0.56f);
    glBegin(GL_QUADS);
    glVertex2f(0.85f,  -0.12f);
    glVertex2f(0.79f,  -0.12f);
    glVertex2f(0.79f,  -0.14f);
    glVertex2f(0.85f,  -0.14f);
    glEnd();

    // ---- BIRDS ----
    glPushMatrix();
    glTranslatef(birdX, 0.0f, 0.0f);

    // Left Bird
    glColor3f(0.14f, 0.16f, 0.20f);
    glBegin(GL_QUADS);
    glVertex2f(-0.54f, 0.58f);
    glVertex2f(-0.54f, 0.62f);
    glVertex2f(-0.56f, 0.62f);
    glVertex2f(-0.56f, 0.58f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.56f, 0.615f);
    glVertex2f(-0.66f, 0.62f + wingFlap);
    glVertex2f(-0.56f, 0.590f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.54f, 0.615f);
    glVertex2f(-0.46f, 0.62f + wingFlap);
    glVertex2f(-0.54f, 0.590f);
    glEnd();

    // Right Bird
    float rightBirdFlap = sin(wingPhase - 0.5f) * 0.045f;
    glColor3f(0.14f, 0.16f, 0.20f);
    glBegin(GL_QUADS);
    glVertex2f(-0.34f, 0.58f);
    glVertex2f(-0.34f, 0.62f);
    glVertex2f(-0.32f, 0.62f);
    glVertex2f(-0.32f, 0.58f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.34f, 0.615f);
    glVertex2f(-0.44f, 0.62f + rightBirdFlap);
    glVertex2f(-0.34f, 0.590f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.32f, 0.615f);
    glVertex2f(-0.26f, 0.62f + rightBirdFlap);
    glVertex2f(-0.32f, 0.590f);
    glEnd();
    glPopMatrix();

    // ---- HUMAN ----
    if (humanVisible && phase != 0) {
        float doorX = 0.285f, doorY = -0.20f;
        float yardX = 0.23f,  yardY = -0.34f;
        float targetX = -0.55f,  targetY = -0.44f;

        // ease the progress for natural acceleration/deceleration
        float e = smoothstep(humanProgress);

        float hx = doorX;
        float hy = doorY;
        float hs = 0.48f;
        float legSwing = 0.0f;
        if (phase == 1 || phase == 2) {
            legSwing = sin(legPhase) * 0.30f;
        }

            if (phase == 1) {
            hx = doorX + (yardX - doorX) * e;
            hy = doorY + (yardY - doorY) * e;
            hs = hs;
        } else if (phase == 2) {
            hx = yardX + (targetX - yardX) * e;
            hy = yardY + (targetY - yardY) * e;
            hs = hs;
        }

        glPushMatrix();
        glTranslatef(hx, hy, 0.0f);
        glScalef(hs, hs, 1.0f);
        glTranslatef(-0.555f, 0.30f, 0.0f);

        //human
        glColor3f(0.99f, 0.82f, 0.69f);
        glBegin(GL_QUADS);
        glVertex2f(0.50f, -0.10f);
        glVertex2f(0.60f, -0.10f);
        glVertex2f(0.58f, -0.20f);
        glVertex2f(0.52f, -0.20f);
        glEnd();

        //hair
        glColor3f(0.24f, 0.12f, 0.03f);
        glBegin(GL_QUADS);
        glVertex2f(0.50f, -0.08f);
        glVertex2f(0.60f, -0.08f);
        glVertex2f(0.60f, -0.10f);
        glVertex2f(0.50f, -0.10f);
        glEnd();

        glColor3f(0.24f, 0.12f, 0.03f);
        glBegin(GL_TRIANGLES);
        glVertex2f(0.50f, -0.08f);
        glVertex2f(0.52f, -0.06f );
        glVertex2f(0.54f, -0.08f);
        glEnd();

        glBegin(GL_TRIANGLES);
        glVertex2f(0.54f, -0.08f);
        glVertex2f(0.56f, -0.06f );
        glVertex2f(0.58f, -0.08f);
        glEnd();

        glBegin(GL_TRIANGLES);
        glVertex2f(0.58f, -0.08f);
        glVertex2f(0.59f, -0.06f );
        glVertex2f(0.60f, -0.08f);
        glEnd();

        //eye
        glColor3f(0.24f, 0.12f, 0.03f);
        glBegin(GL_QUADS);
        glVertex2f(0.51f, -0.11f);
        glVertex2f(0.54f, -0.11f);
        glVertex2f(0.54f, -0.13f);
        glVertex2f(0.51f, -0.13f);
        glEnd();

        glColor3f(0.24f, 0.12f, 0.03f);
        glBegin(GL_QUADS);
        glVertex2f(0.56f, -0.11f);
        glVertex2f(0.59f, -0.11f);
        glVertex2f(0.59f, -0.13f);
        glVertex2f(0.56f, -0.13f);
        glEnd();

        //throat
        glColor3f(0.99f, 0.82f, 0.69f);
        glBegin(GL_QUADS);
        glVertex2f(0.53f, -0.20f);
        glVertex2f(0.57f, -0.20f);
        glVertex2f(0.57f, -0.24f);
        glVertex2f(0.53f, -0.24f);
        glEnd();

        //tshirt
        glColor3f(0.98f, 0.74f, 0.02f);
        glBegin(GL_QUADS);
        glVertex2f(0.48f, -0.24f);
        glVertex2f(0.62f, -0.24f);
        glVertex2f(0.60f, -0.36f);
        glVertex2f(0.50f, -0.36f);
        glEnd();

        //Hand
        glColor3f(0.99f, 0.82f, 0.69f);
        glBegin(GL_QUADS);
        glVertex2f(0.47f, -0.27f);
        glVertex2f(0.47f, -0.36f);
        glVertex2f(0.49f, -0.36f);
        glVertex2f(0.49f, -0.27f);
        glEnd();

        glColor3f(0.99f, 0.82f, 0.69f);
        glBegin(GL_QUADS);
        glVertex2f(0.61f, -0.27f);
        glVertex2f(0.61f, -0.36f);
        glVertex2f(0.63f, -0.36f);
        glVertex2f(0.63f, -0.27f);
        glEnd();

        glBegin(GL_TRIANGLES);
        glVertex2f(0.49f, -0.36f);
        glVertex2f(0.47f, -0.36f);
        glVertex2f(0.49f, -0.38f);
        glEnd();

        glBegin(GL_TRIANGLES);
        glVertex2f(0.61f, -0.36f);
        glVertex2f(0.63f, -0.36f);
        glVertex2f(0.61f, -0.38f);
        glEnd();

        //tshirt sleeves
        glColor3f(0.98f, 0.74f, 0.02f);
        glBegin(GL_QUADS);
        glVertex2f(0.48f, -0.24f);
        glVertex2f(0.46f, -0.28f);
        glVertex2f(0.48f, -0.30f);
        glVertex2f(0.49f, -0.28f);
        glEnd();

        glColor3f(0.98f, 0.74f, 0.02f);
        glBegin(GL_QUADS);
        glVertex2f(0.62f, -0.24f);
        glVertex2f(0.64f, -0.28f);
        glVertex2f(0.62f, -0.30f);
        glVertex2f(0.61f, -0.28f);
        glEnd();

        glPushMatrix();
        glTranslatef(0.52f, -0.36f, 0.0f);
        glScalef(1.0f, 1.0f + legSwing, 1.0f);
        glTranslatef(-0.52f, 0.36f, 0.0f);

        //pant
        glColor3f(0.11f, 0.33f, 0.68f);
        glBegin(GL_QUADS);
        glVertex2f(0.50f, -0.36f);
        glVertex2f(0.50f, -0.50f);
        glVertex2f(0.54f, -0.50f);
        glVertex2f(0.54f, -0.36f);
        glEnd();

        //shoe
        glColor3f(0.90f, 0.10f, 0.15f);
        glBegin(GL_QUADS);
        glVertex2f(0.54f, -0.50f);
        glVertex2f(0.48f, -0.50f);
        glVertex2f(0.48f, -0.53f);
        glVertex2f(0.54f, -0.53f);
        glEnd();
        glPopMatrix();

        glPushMatrix();
        glTranslatef(0.58f, -0.36f, 0.0f);
        glScalef(1.0f, 1.0f - legSwing, 1.0f);
        glTranslatef(-0.58f, 0.36f, 0.0f);

        glColor3f(0.11f, 0.33f, 0.68f);
        glBegin(GL_QUADS);
        glVertex2f(0.56f, -0.36f);
        glVertex2f(0.56f, -0.50f);
        glVertex2f(0.60f, -0.50f);
        glVertex2f(0.60f, -0.36f);
        glEnd();

        glColor3f(0.90f, 0.10f, 0.15f);
        glBegin(GL_QUADS);
        glVertex2f(0.56f, -0.50f);
        glVertex2f(0.62f, -0.50f);
        glVertex2f(0.62f, -0.53f);
        glVertex2f(0.56f, -0.53f);
        glEnd();
        glPopMatrix();

        glPopMatrix();
    }




    //  TEXT
    glColor3f(1.0f, 1.0f, 1.0f);
    renderBitmapString(-0.95f, 0.93f, 0.0f,GLUT_BITMAP_HELVETICA_18,
                       "A Boy Comes Out of His Village House and Gets Into The Parked Car.");
    glColor3f(1.0f, 1.0f, 1.0f);
    renderBitmapString(-0.96f, 0.85f, 0.0f,GLUT_BITMAP_HELVETICA_18,
                       " SPACE = Pause/Resume | 1 = Reset");

       if (paused) {
        glColor3f(1.0f, 1.0f, 1.0f);
        renderBitmapString(0.0f, 0.0f, 0.0f,GLUT_BITMAP_HELVETICA_18,"PAUSED | |");
    }

    // ---- END-OF-SCENARIO BLINK ----
    if (scenarioEnded && blinkOn) {
        glColor3f(1.0f, 0.20f, 0.20f);
        renderBitmapString(-0.22f, -0.20f, 0.0f,GLUT_BITMAP_HELVETICA_18,
                           "*** SCENARIO END ***");
    }

    glFlush();
    }

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(960, 540);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Village");
    glutDisplayFunc(display);
    glutTimerFunc(16, updateBird, 0);
    glutTimerFunc(16, updateScenario, 0);
    glutKeyboardFunc(keyboard);
    sound();

    glutMainLoop();
    return 0;
}
