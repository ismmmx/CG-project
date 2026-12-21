/* Riverside Scenery (Scenario 4 of A Journey Through Five Landscapes).
   The window is 1000 x 525 units, with the origin at the bottom-left corner.
   Keys and mouse buttons are listed on the screen at the bottom.
   The road sound (riverside_music.wav) loops all the time while this scenario is open. */

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#define FREEGLUT_STATIC
#include <windows.h>
#include <GL/glut.h>
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265358979323846

/* Road sound: PlaySound loop, it runs all the time while this scenario is open */
void playAmbient(void)
{
#ifdef _WIN32
    PlaySound("sounds/riverside/riverside_music.wav", NULL, SND_ASYNC | SND_FILENAME | SND_LOOP | SND_NODEFAULT);
#endif
}

/* Stop the road sound (used when another scenario opens) */
void stopSound(void)
{
#ifdef _WIN32
    PlaySound(NULL, NULL, 0);
#endif
}

/* Traffic light states */
#define GREEN 0
#define YELLOW 1
#define RED 2

GLfloat redCarX = 204.0;   /* left edge of the red car, moves right on the lower lane */
GLfloat blueCarX = 800.0;  /* left edge of the blue car, moves left on the upper lane */
GLfloat boatX = 0.0;
GLfloat camelX = 0.0;
GLfloat birdX = 0.0;
GLfloat speed = 1.2;   /* normal 1.2, fast 2.4, slow 0.6 */
int frame = 0;
int paused = 0;
int started = 0;
int night = 0;
int scenario = 4;
int lightManual = 0;
int manualLower = GREEN;

/* Draw a filled circle made of 16 straight sides */
void drawCircle(GLfloat cx, GLfloat cy, GLfloat r)
{
    int i;
    glBegin(GL_POLYGON);
    for (i = 0; i < 16; i++)
        glVertex2f(cx + r * cos(i * 2.0 * PI / 16), cy + r * sin(i * 2.0 * PI / 16));
    glEnd();
}

/* Draw a text string at (x, y) one character at a time */
void renderBitmapString(GLfloat x, GLfloat y, void *font, const char *string)
{
    const char *c;
    glRasterPos2f(x, y);
    for (c = string; *c != '\0'; c++)
        glutBitmapCharacter(font, *c);
}

int lowerState(int t)
{
    int p = t % 600;
    if (p < 300) return GREEN;
    if (p < 360) return YELLOW;
    return RED;
}

int upperState(int t)
{
    int p = t % 600;
    if (p < 360) return RED;
    if (p < 540) return GREEN;
    return YELLOW;
}

/* Lower lane light: automatic cycle, or manual keys 1/2/3 */
int lowerNow(void)
{
    if (lightManual) return manualLower;
    return lowerState(frame);
}

/* Upper lane light is the opposite of the lower lane */
int upperNow(void)
{
    if (lightManual)
    {
        if (manualLower == RED) return GREEN;
        return RED;
    }
    return upperState(frame);
}

/* Car going right: stops before its stop line (front at stopX) on red or yellow */
int canMoveRight(int state, GLfloat front, GLfloat stopX)
{
    if (state == GREEN) return 1;
    if (front > stopX) return 1;
    if (front + speed > stopX) return 0;
    return 1;
}

/* Car going left: stops before its stop line (front at stopX) on red or yellow */
int canMoveLeft(int state, GLfloat front, GLfloat stopX)
{
    if (state == GREEN) return 1;
    if (front < stopX) return 1;
    if (front - speed < stopX) return 0;
    return 1;
}

void drawLamp(GLfloat cx, GLfloat cy, int lampColour, int on)
{
    if (on && lampColour == RED) glColor3f(1.0, 0.15, 0.10);
    else if (on && lampColour == YELLOW) glColor3f(1.0, 0.85, 0.10);
    else if (on && lampColour == GREEN) glColor3f(0.10, 1.0, 0.25);
    else glColor3f(0.25, 0.25, 0.25);
    drawCircle(cx, cy, 4.0);
}

/* Small white dots in the night sky */
void drawStars(void)
{
    glPointSize(2.0);
    glColor3f(1.0, 1.0, 1.0);
    glBegin(GL_POINTS);
    glVertex2f(60.0, 470.0);
    glVertex2f(140.0, 430.0);
    glVertex2f(210.0, 488.0);
    glVertex2f(290.0, 400.0);
    glVertex2f(360.0, 470.0);
    glVertex2f(430.0, 430.0);
    glVertex2f(510.0, 490.0);
    glVertex2f(580.0, 455.0);
    glVertex2f(760.0, 470.0);
    glVertex2f(830.0, 430.0);
    glVertex2f(900.0, 488.0);
    glVertex2f(960.0, 455.0);
    glVertex2f(120.0, 400.0);
    glVertex2f(470.0, 400.0);
    glVertex2f(690.0, 490.0);
    glVertex2f(930.0, 400.0);
    glEnd();
}

/* Draw the sky details, river, hills, ground, mosque, palm trees and road */
void drawScenery(void)
{
    /* Stars appear only at night */
    if (night) drawStars();

    /* Sand strip between the river and the road */
    if (night) glColor3f(0.40, 0.33, 0.22);
    else glColor3f(0.87, 0.74, 0.50);
    glBegin(GL_QUADS);
    glVertex2f(0.0, 165.0);
    glVertex2f(1000.0, 165.0);
    glVertex2f(1000.0, 185.0);
    glVertex2f(0.0, 185.0);
    glEnd();

    /* River: blue in the day, darker at night */
    if (night) glColor3f(0.08, 0.18, 0.35);
    else glColor3f(0.25, 0.55, 0.75);
    glBegin(GL_QUADS);
    glVertex2f(0.0, 185.0);
    glVertex2f(1000.0, 185.0);
    glVertex2f(1000.0, 245.0);
    glVertex2f(0.0, 245.0);
    glEnd();

    /* Sun in the day, silver moon at night (same outline and position) */
    if (night)
    {
        glColor3f(0.90, 0.92, 0.95);
        glBegin(GL_POLYGON);
            glVertex2f(692.0, 420.0);
            glVertex2f(690.0, 428.0);
            glVertex2f(685.0, 435.0);
            glVertex2f(677.0, 441.0);
            glVertex2f(666.0, 446.0);
            glVertex2f(653.0, 449.0);
            glVertex2f(640.0, 450.0);
            glVertex2f(627.0, 449.0);
            glVertex2f(614.0, 446.0);
            glVertex2f(603.0, 441.0);
            glVertex2f(595.0, 435.0);
            glVertex2f(590.0, 428.0);
            glVertex2f(588.0, 420.0);
            glVertex2f(590.0, 412.0);
            glVertex2f(595.0, 405.0);
            glVertex2f(603.0, 399.0);
            glVertex2f(614.0, 394.0);
            glVertex2f(627.0, 391.0);
            glVertex2f(640.0, 390.0);
            glVertex2f(653.0, 391.0);
            glVertex2f(666.0, 394.0);
            glVertex2f(677.0, 399.0);
            glVertex2f(685.0, 405.0);
            glVertex2f(690.0, 412.0);
        glEnd();
    }
    else
    {
        glColor3f(1.00, 0.91, 0.62);
        glBegin(GL_POLYGON);
            glVertex2f(692.0, 420.0);
            glVertex2f(690.0, 428.0);
            glVertex2f(685.0, 435.0);
            glVertex2f(677.0, 441.0);
            glVertex2f(666.0, 446.0);
            glVertex2f(653.0, 449.0);
            glVertex2f(640.0, 450.0);
            glVertex2f(627.0, 449.0);
            glVertex2f(614.0, 446.0);
            glVertex2f(603.0, 441.0);
            glVertex2f(595.0, 435.0);
            glVertex2f(590.0, 428.0);
            glVertex2f(588.0, 420.0);
            glVertex2f(590.0, 412.0);
            glVertex2f(595.0, 405.0);
            glVertex2f(603.0, 399.0);
            glVertex2f(614.0, 394.0);
            glVertex2f(627.0, 391.0);
            glVertex2f(640.0, 390.0);
            glVertex2f(653.0, 391.0);
            glVertex2f(666.0, 394.0);
            glVertex2f(677.0, 399.0);
            glVertex2f(685.0, 405.0);
            glVertex2f(690.0, 412.0);
        glEnd();
    }

    /* Far hill (brownish) and near hill (olive). Darker colours at night. */
    if (night)
    {
    glColor3f(0.22, 0.14, 0.22);
    glBegin(GL_POLYGON);
        glVertex2f(0.0, 300.0);
        glVertex2f(90.0, 350.0);
        glVertex2f(180.0, 315.0);
        glVertex2f(270.0, 365.0);
        glVertex2f(360.0, 320.0);
        glVertex2f(450.0, 370.0);
        glVertex2f(540.0, 325.0);
        glVertex2f(630.0, 360.0);
        glVertex2f(720.0, 320.0);
        glVertex2f(810.0, 355.0);
        glVertex2f(900.0, 315.0);
        glVertex2f(1000.0, 345.0);
        glVertex2f(1000.0, 245.0);
        glVertex2f(0.0, 245.0);
    glEnd();
    glColor3f(0.14, 0.20, 0.14);
    glBegin(GL_POLYGON);
        glVertex2f(0.0, 275.0);
        glVertex2f(120.0, 305.0);
        glVertex2f(230.0, 262.0);
        glVertex2f(330.0, 300.0);
        glVertex2f(450.0, 262.0);
        glVertex2f(560.0, 296.0);
        glVertex2f(680.0, 262.0);
        glVertex2f(790.0, 292.0);
        glVertex2f(900.0, 262.0);
        glVertex2f(1000.0, 290.0);
        glVertex2f(1000.0, 245.0);
        glVertex2f(0.0, 245.0);
    glEnd();
    }
    else
    {
    glColor3f(0.62, 0.40, 0.36);
    glBegin(GL_POLYGON);
        glVertex2f(0.0, 300.0);
        glVertex2f(90.0, 350.0);
        glVertex2f(180.0, 315.0);
        glVertex2f(270.0, 365.0);
        glVertex2f(360.0, 320.0);
        glVertex2f(450.0, 370.0);
        glVertex2f(540.0, 325.0);
        glVertex2f(630.0, 360.0);
        glVertex2f(720.0, 320.0);
        glVertex2f(810.0, 355.0);
        glVertex2f(900.0, 315.0);
        glVertex2f(1000.0, 345.0);
        glVertex2f(1000.0, 245.0);
        glVertex2f(0.0, 245.0);
    glEnd();
    glColor3f(0.52, 0.58, 0.34);
    glBegin(GL_POLYGON);
        glVertex2f(0.0, 275.0);
        glVertex2f(120.0, 305.0);
        glVertex2f(230.0, 262.0);
        glVertex2f(330.0, 300.0);
        glVertex2f(450.0, 262.0);
        glVertex2f(560.0, 296.0);
        glVertex2f(680.0, 262.0);
        glVertex2f(790.0, 292.0);
        glVertex2f(900.0, 262.0);
        glVertex2f(1000.0, 290.0);
        glVertex2f(1000.0, 245.0);
        glVertex2f(0.0, 245.0);
    glEnd();
    }

    /* Desert ground in front of the hills */
    if (night) glColor3f(0.40, 0.33, 0.22);
    else glColor3f(0.87, 0.74, 0.50);
    glBegin(GL_QUADS);
    glVertex2f(0.0, 245.0);
    glVertex2f(1000.0, 245.0);
    glVertex2f(1000.0, 270.0);
    glVertex2f(0.0, 270.0);
    glEnd();

    /* Road, lane lines and zebra crossing */
    glColor3f(0.20, 0.21, 0.24);
    glBegin(GL_POLYGON);
        glVertex2f(0.0, 62.0);
        glVertex2f(1000.0, 62.0);
        glVertex2f(1000.0, 170.0);
        glVertex2f(0.0, 170.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_LINE_STRIP);
        glVertex2f(0.0, 74.0);
        glVertex2f(1000.0, 74.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_LINE_STRIP);
        glVertex2f(0.0, 169.0);
        glVertex2f(1000.0, 169.0);
    glEnd();
    glColor3f(0.94, 0.75, 0.12);
    glBegin(GL_LINE_STRIP);
        glVertex2f(0.0, 119.0);
        glVertex2f(1000.0, 119.0);
    glEnd();
    glColor3f(0.94, 0.75, 0.12);
    glBegin(GL_LINE_STRIP);
        glVertex2f(0.0, 123.0);
        glVertex2f(1000.0, 123.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(110.0, 145.0);
        glVertex2f(179.0, 145.0);
        glVertex2f(179.0, 148.0);
        glVertex2f(110.0, 148.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(240.0, 145.0);
        glVertex2f(309.0, 145.0);
        glVertex2f(309.0, 148.0);
        glVertex2f(240.0, 148.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(370.0, 145.0);
        glVertex2f(439.0, 145.0);
        glVertex2f(439.0, 148.0);
        glVertex2f(370.0, 148.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(500.0, 145.0);
        glVertex2f(569.0, 145.0);
        glVertex2f(569.0, 148.0);
        glVertex2f(500.0, 148.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(630.0, 145.0);
        glVertex2f(699.0, 145.0);
        glVertex2f(699.0, 148.0);
        glVertex2f(630.0, 148.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(760.0, 145.0);
        glVertex2f(829.0, 145.0);
        glVertex2f(829.0, 148.0);
        glVertex2f(760.0, 148.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(890.0, 145.0);
        glVertex2f(959.0, 145.0);
        glVertex2f(959.0, 148.0);
        glVertex2f(890.0, 148.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(110.0, 96.0);
        glVertex2f(179.0, 96.0);
        glVertex2f(179.0, 99.0);
        glVertex2f(110.0, 99.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(240.0, 96.0);
        glVertex2f(309.0, 96.0);
        glVertex2f(309.0, 99.0);
        glVertex2f(240.0, 99.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(370.0, 96.0);
        glVertex2f(439.0, 96.0);
        glVertex2f(439.0, 99.0);
        glVertex2f(370.0, 99.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(500.0, 96.0);
        glVertex2f(569.0, 96.0);
        glVertex2f(569.0, 99.0);
        glVertex2f(500.0, 99.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(630.0, 96.0);
        glVertex2f(699.0, 96.0);
        glVertex2f(699.0, 99.0);
        glVertex2f(630.0, 99.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(760.0, 96.0);
        glVertex2f(829.0, 96.0);
        glVertex2f(829.0, 99.0);
        glVertex2f(760.0, 99.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(890.0, 96.0);
        glVertex2f(959.0, 96.0);
        glVertex2f(959.0, 99.0);
        glVertex2f(890.0, 99.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(456.0, 159.0);
        glVertex2f(543.0, 159.0);
        glVertex2f(543.0, 165.0);
        glVertex2f(456.0, 165.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(456.0, 148.0);
        glVertex2f(543.0, 148.0);
        glVertex2f(543.0, 153.0);
        glVertex2f(456.0, 153.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(456.0, 137.0);
        glVertex2f(543.0, 137.0);
        glVertex2f(543.0, 142.0);
        glVertex2f(456.0, 142.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(456.0, 126.0);
        glVertex2f(543.0, 126.0);
        glVertex2f(543.0, 131.0);
        glVertex2f(456.0, 131.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(456.0, 111.0);
        glVertex2f(543.0, 111.0);
        glVertex2f(543.0, 116.0);
        glVertex2f(456.0, 116.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(456.0, 100.0);
        glVertex2f(543.0, 100.0);
        glVertex2f(543.0, 105.0);
        glVertex2f(456.0, 105.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(456.0, 89.0);
        glVertex2f(543.0, 89.0);
        glVertex2f(543.0, 94.0);
        glVertex2f(456.0, 94.0);
    glEnd();
    glColor3f(0.96, 0.96, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(456.0, 78.0);
        glVertex2f(543.0, 78.0);
        glVertex2f(543.0, 83.0);
        glVertex2f(456.0, 83.0);
    glEnd();
    glColor3f(0.10, 0.55, 0.30);
    glBegin(GL_POLYGON);
        glVertex2f(800.0, 300.0);
        glVertex2f(799.0, 310.0);
        glVertex2f(795.0, 320.0);
        glVertex2f(788.0, 328.0);
        glVertex2f(780.0, 335.0);
        glVertex2f(770.0, 339.0);
        glVertex2f(760.0, 340.0);
        glVertex2f(750.0, 339.0);
        glVertex2f(740.0, 335.0);
        glVertex2f(732.0, 328.0);
        glVertex2f(725.0, 320.0);
        glVertex2f(721.0, 310.0);
        glVertex2f(720.0, 300.0);
    glEnd();
    glColor3f(0.10, 0.55, 0.30);
    glBegin(GL_POLYGON);
        glVertex2f(674.0, 360.0);
        glVertex2f(688.0, 360.0);
        glVertex2f(681.0, 382.0);
    glEnd();
    glColor3f(0.10, 0.55, 0.30);
    glBegin(GL_POLYGON);
        glVertex2f(832.0, 360.0);
        glVertex2f(846.0, 360.0);
        glVertex2f(839.0, 382.0);
    glEnd();
    glColor3f(0.35, 0.22, 0.10);
    glBegin(GL_LINE_STRIP);
        glVertex2f(25.0, 250.0);
        glVertex2f(35.0, 380.0);
    glEnd();
    glColor3f(0.10, 0.45, 0.20);
    glBegin(GL_LINE_STRIP);
        glVertex2f(-10.0, 368.0);
        glVertex2f(35.0, 380.0);
        glVertex2f(80.0, 368.0);
    glEnd();
    glColor3f(0.10, 0.45, 0.20);
    glBegin(GL_LINE_STRIP);
        glVertex2f(5.0, 400.0);
        glVertex2f(35.0, 380.0);
        glVertex2f(65.0, 400.0);
    glEnd();
    glColor3f(0.35, 0.22, 0.10);
    glBegin(GL_LINE_STRIP);
        glVertex2f(75.0, 250.0);
        glVertex2f(80.0, 372.0);
    glEnd();
    glColor3f(0.10, 0.45, 0.20);
    glBegin(GL_LINE_STRIP);
        glVertex2f(35.0, 360.0);
        glVertex2f(80.0, 372.0);
        glVertex2f(125.0, 360.0);
    glEnd();
    glColor3f(0.10, 0.45, 0.20);
    glBegin(GL_LINE_STRIP);
        glVertex2f(50.0, 392.0);
        glVertex2f(80.0, 372.0);
        glVertex2f(110.0, 392.0);
    glEnd();
    glColor3f(0.35, 0.22, 0.10);
    glBegin(GL_LINE_STRIP);
        glVertex2f(900.0, 250.0);
        glVertex2f(910.0, 382.0);
    glEnd();
    glColor3f(0.10, 0.45, 0.20);
    glBegin(GL_LINE_STRIP);
        glVertex2f(865.0, 370.0);
        glVertex2f(910.0, 382.0);
        glVertex2f(955.0, 370.0);
    glEnd();
    glColor3f(0.10, 0.45, 0.20);
    glBegin(GL_LINE_STRIP);
        glVertex2f(880.0, 402.0);
        glVertex2f(910.0, 382.0);
        glVertex2f(940.0, 402.0);
    glEnd();
    glColor3f(0.35, 0.22, 0.10);
    glBegin(GL_LINE_STRIP);
        glVertex2f(960.0, 250.0);
        glVertex2f(965.0, 376.0);
    glEnd();
    glColor3f(0.10, 0.45, 0.20);
    glBegin(GL_LINE_STRIP);
        glVertex2f(920.0, 364.0);
        glVertex2f(965.0, 376.0);
        glVertex2f(1010.0, 364.0);
    glEnd();
    glColor3f(0.10, 0.45, 0.20);
    glBegin(GL_LINE_STRIP);
        glVertex2f(935.0, 396.0);
        glVertex2f(965.0, 376.0);
        glVertex2f(995.0, 396.0);
    glEnd();

    /* Mosque walls and minarets: cream in the day, cool gray at night */
    if (night)
    {
    glColor3f(0.75, 0.78, 0.85);
    glBegin(GL_POLYGON);
        glVertex2f(700.0, 265.0);
        glVertex2f(820.0, 265.0);
        glVertex2f(820.0, 300.0);
        glVertex2f(700.0, 300.0);
    glEnd();
    glColor3f(0.75, 0.78, 0.85);
    glBegin(GL_POLYGON);
        glVertex2f(676.0, 265.0);
        glVertex2f(686.0, 265.0);
        glVertex2f(686.0, 360.0);
        glVertex2f(676.0, 360.0);
    glEnd();
    glColor3f(0.75, 0.78, 0.85);
    glBegin(GL_POLYGON);
        glVertex2f(834.0, 265.0);
        glVertex2f(844.0, 265.0);
        glVertex2f(844.0, 360.0);
        glVertex2f(834.0, 360.0);
    glEnd();
    }
    else
    {
    glColor3f(0.96, 0.93, 0.84);
    glBegin(GL_POLYGON);
        glVertex2f(700.0, 265.0);
        glVertex2f(820.0, 265.0);
        glVertex2f(820.0, 300.0);
        glVertex2f(700.0, 300.0);
    glEnd();
    glColor3f(0.96, 0.93, 0.84);
    glBegin(GL_POLYGON);
        glVertex2f(676.0, 265.0);
        glVertex2f(686.0, 265.0);
        glVertex2f(686.0, 360.0);
        glVertex2f(676.0, 360.0);
    glEnd();
    glColor3f(0.96, 0.93, 0.84);
    glBegin(GL_POLYGON);
        glVertex2f(834.0, 265.0);
        glVertex2f(844.0, 265.0);
        glVertex2f(844.0, 360.0);
        glVertex2f(834.0, 360.0);
    glEnd();
    }

    /* Mosque windows: dark in the day, glowing yellow at night */
    if (night) glColor3f(1.0, 0.9, 0.3);
    else glColor3f(0.15, 0.15, 0.15);
    {
        glBegin(GL_QUADS);
        glVertex2f(710.0, 275.0); glVertex2f(720.0, 275.0); glVertex2f(720.0, 287.0); glVertex2f(710.0, 287.0);
        glVertex2f(735.0, 275.0); glVertex2f(745.0, 275.0); glVertex2f(745.0, 287.0); glVertex2f(735.0, 287.0);
        glVertex2f(760.0, 275.0); glVertex2f(770.0, 275.0); glVertex2f(770.0, 287.0); glVertex2f(760.0, 287.0);
        glVertex2f(785.0, 275.0); glVertex2f(795.0, 275.0); glVertex2f(795.0, 287.0); glVertex2f(785.0, 287.0);
        glEnd();
    }
}

/* Boat moves across the river using boatX */
void drawBoat(void)
{
    glPushMatrix();
    glTranslatef(boatX, 0.0, 0.0);
    glColor3f(0.55, 0.30, 0.12);
    glBegin(GL_POLYGON);
        glVertex2f(360.0, 212.0);
        glVertex2f(520.0, 212.0);
        glVertex2f(502.0, 198.0);
        glVertex2f(378.0, 198.0);
    glEnd();
    glColor3f(0.05, 0.05, 0.05);
    glBegin(GL_LINE_STRIP);
        glVertex2f(440.0, 212.0);
        glVertex2f(440.0, 240.0);
    glEnd();
    glColor3f(0.97, 0.97, 0.97);
    glBegin(GL_POLYGON);
        glVertex2f(440.0, 240.0);
        glVertex2f(440.0, 216.0);
        glVertex2f(466.0, 216.0);
    glEnd();
    glColor3f(0.85, 0.95, 1.00);
    glBegin(GL_LINE_STRIP);
        glVertex2f(330.0, 190.0);
        glVertex2f(370.0, 190.0);
    glEnd();
    glColor3f(0.85, 0.95, 1.00);
    glBegin(GL_LINE_STRIP);
        glVertex2f(530.0, 188.0);
        glVertex2f(575.0, 188.0);
    glEnd();
    glPopMatrix();
}

/* Camels walk on the desert using camelX */
void drawCamels(void)
{
    glPushMatrix();
    glTranslatef(camelX, 0.0, 0.0);
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_POLYGON);
        glVertex2f(128.0, 258.0);
        glVertex2f(128.0, 272.0);
        glVertex2f(146.0, 272.0);
        glVertex2f(148.0, 278.0);
        glVertex2f(154.0, 272.0);
        glVertex2f(168.0, 272.0);
        glVertex2f(170.0, 258.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_POLYGON);
        glVertex2f(166.0, 270.0);
        glVertex2f(170.0, 284.0);
        glVertex2f(178.0, 286.0);
        glVertex2f(180.0, 280.0);
        glVertex2f(174.0, 278.0);
        glVertex2f(170.0, 264.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(132.0, 258.0);
        glVertex2f(132.0, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(142.0, 258.0);
        glVertex2f(142.0, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(160.0, 258.0);
        glVertex2f(160.0, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(168.0, 258.0);
        glVertex2f(168.0, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_POLYGON);
        glVertex2f(190.8, 258.8);
        glVertex2f(190.8, 274.2);
        glVertex2f(210.6, 274.2);
        glVertex2f(212.8, 280.8);
        glVertex2f(219.4, 274.2);
        glVertex2f(234.8, 274.2);
        glVertex2f(237.0, 258.8);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_POLYGON);
        glVertex2f(232.6, 272.0);
        glVertex2f(237.0, 287.4);
        glVertex2f(245.8, 289.6);
        glVertex2f(248.0, 283.0);
        glVertex2f(241.4, 280.8);
        glVertex2f(237.0, 265.4);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(195.2, 258.8);
        glVertex2f(195.2, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(206.2, 258.8);
        glVertex2f(206.2, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(226.0, 258.8);
        glVertex2f(226.0, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(234.8, 258.8);
        glVertex2f(234.8, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_POLYGON);
        glVertex2f(263.5, 256.0);
        glVertex2f(263.5, 266.5);
        glVertex2f(277.0, 266.5);
        glVertex2f(278.5, 271.0);
        glVertex2f(283.0, 266.5);
        glVertex2f(293.5, 266.5);
        glVertex2f(295.0, 256.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_POLYGON);
        glVertex2f(292.0, 265.0);
        glVertex2f(295.0, 275.5);
        glVertex2f(301.0, 277.0);
        glVertex2f(302.5, 272.5);
        glVertex2f(298.0, 271.0);
        glVertex2f(295.0, 260.5);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(266.5, 256.0);
        glVertex2f(266.5, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(274.0, 256.0);
        glVertex2f(274.0, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(287.5, 256.0);
        glVertex2f(287.5, 250.0);
    glEnd();
    glColor3f(0.45, 0.30, 0.15);
    glBegin(GL_LINE_STRIP);
        glVertex2f(293.5, 256.0);
        glVertex2f(293.5, 250.0);
    glEnd();
    glPopMatrix();
}

/* Birds fly across the sky using birdX */
void drawBirds(void)
{
    glPushMatrix();
    glTranslatef(birdX, 0.0, 0.0);
    glColor3f(0.10, 0.08, 0.12);
    glBegin(GL_LINE_STRIP);
        glVertex2f(370.0, 460.0);
        glVertex2f(380.0, 466.0);
        glVertex2f(390.0, 460.0);
    glEnd();
    glColor3f(0.10, 0.08, 0.12);
    glBegin(GL_LINE_STRIP);
        glVertex2f(420.0, 480.0);
        glVertex2f(428.0, 486.0);
        glVertex2f(436.0, 480.0);
    glEnd();
    glPopMatrix();
}

/* Red car on the lower lane, moving to the right */
void drawRedCar(void)
{
    glPushMatrix();
    glTranslatef(redCarX - 204.0, 0.0, 0.0);
    glColor3f(0.85, 0.10, 0.10);
    glBegin(GL_POLYGON);
    glVertex2f(204.0, 102.0);
    glVertex2f(364.0, 102.0);
    glVertex2f(364.0, 116.0);
    glVertex2f(328.0, 116.0);
    glVertex2f(316.0, 124.0);
    glVertex2f(254.0, 124.0);
    glVertex2f(242.0, 116.0);
    glVertex2f(204.0, 116.0);
    glEnd();
    if (night)
    {
        glColor3f(1.0, 0.95, 0.30);
        glBegin(GL_POLYGON);
        glVertex2f(364.0, 102.0);
        glVertex2f(400.0, 94.0);
        glVertex2f(400.0, 122.0);
        glVertex2f(364.0, 116.0);
        glEnd();
    }
    glColor3f(0.10, 0.10, 0.10);
    drawCircle(242.0, 100.0, 8.0);
    drawCircle(326.0, 100.0, 8.0);
    glPopMatrix();
}

/* Blue car on the upper lane, moving to the left.
   The car is mirrored around x = 761 so that its front faces left. */
void drawBlueCar(void)
{
    glPushMatrix();
    glTranslatef(blueCarX - 681.0, 0.0, 0.0);
    glTranslatef(761.0, 0.0, 0.0);
    glScalef(-1.0, 1.0, 1.0);
    glTranslatef(-761.0, 0.0, 0.0);
    glColor3f(0.10, 0.30, 0.80);
    glBegin(GL_POLYGON);
    glVertex2f(681.0, 157.0);
    glVertex2f(841.0, 157.0);
    glVertex2f(841.0, 171.0);
    glVertex2f(805.0, 171.0);
    glVertex2f(793.0, 179.0);
    glVertex2f(731.0, 179.0);
    glVertex2f(719.0, 171.0);
    glVertex2f(681.0, 171.0);
    glEnd();
    if (night)
    {
        glColor3f(1.0, 0.95, 0.30);
        glBegin(GL_POLYGON);
        glVertex2f(841.0, 157.0);
        glVertex2f(877.0, 149.0);
        glVertex2f(877.0, 179.0);
        glVertex2f(841.0, 171.0);
        glEnd();
    }
    glColor3f(0.10, 0.10, 0.10);
    drawCircle(719.0, 155.0, 8.0);
    drawCircle(803.0, 155.0, 8.0);
    glPopMatrix();
}

/* Traffic lights are drawn last so that cars and the boat pass behind them */
void drawLights(void)
{
    int lower = lowerNow();
    int upper = upperNow();

    glColor3f(0.25, 0.25, 0.27);
    glBegin(GL_POLYGON);
        glVertex2f(551.0, 170.0);
        glVertex2f(555.0, 170.0);
        glVertex2f(555.0, 222.0);
        glVertex2f(551.0, 222.0);
    glEnd();
    glColor3f(0.25, 0.25, 0.27);
    glBegin(GL_POLYGON);
        glVertex2f(444.0, 62.0);
        glVertex2f(448.0, 62.0);
        glVertex2f(448.0, 106.0);
        glVertex2f(444.0, 106.0);
    glEnd();

    /* Lower lane light */
    glColor3f(0.08, 0.08, 0.09);
    glBegin(GL_POLYGON);
    glVertex2f(438.0, 106.0);
    glVertex2f(454.0, 106.0);
    glVertex2f(454.0, 143.0);
    glVertex2f(438.0, 143.0);
    glEnd();
    drawLamp(446.0, 137.0, RED, lower == RED);
    drawLamp(446.0, 125.0, YELLOW, lower == YELLOW);
    drawLamp(446.0, 112.0, GREEN, lower == GREEN);

    /* Upper lane light */
    glColor3f(0.08, 0.08, 0.09);
    glBegin(GL_POLYGON);
    glVertex2f(545.0, 222.0);
    glVertex2f(561.0, 222.0);
    glVertex2f(561.0, 262.0);
    glVertex2f(545.0, 262.0);
    glEnd();
    drawLamp(553.0, 254.0, RED, upper == RED);
    drawLamp(553.0, 243.0, YELLOW, upper == YELLOW);
    drawLamp(553.0, 231.0, GREEN, upper == GREEN);
}

/* Placeholder screen for scenarios that are not built yet */
void drawComingSoon(void)
{
    glColor3f(0.87, 0.74, 0.50);
    glBegin(GL_POLYGON);
    glVertex2f(0.0, 62.0);
    glVertex2f(1000.0, 62.0);
    glVertex2f(1000.0, 494.0);
    glVertex2f(0.0, 494.0);
    glEnd();
    glColor3f(0.10, 0.10, 0.10);
    renderBitmapString(380.0, 280.0, GLUT_BITMAP_HELVETICA_18, "This scenario will be added by the team member.");
}

/* Top bar, bottom navigation bar, five scenario boxes and the three buttons */
void drawNavigation(void)
{
    int i;
    char label[20];
    GLfloat left[5] = {25.0, 215.0, 405.0, 595.0, 785.0};
    GLfloat right[5] = {211.0, 401.0, 591.0, 781.0, 971.0};

    glColor3f(0.10, 0.29, 0.42);
    glBegin(GL_POLYGON);
    glVertex2f(0.0, 494.0);
    glVertex2f(1000.0, 494.0);
    glVertex2f(1000.0, 525.0);
    glVertex2f(0.0, 525.0);
    glEnd();

    glColor3f(0.14, 0.59, 0.91);
    glBegin(GL_POLYGON);
    glVertex2f(0.0, 0.0);
    glVertex2f(1000.0, 0.0);
    glVertex2f(1000.0, 62.0);
    glVertex2f(0.0, 62.0);
    glEnd();

    /* Scenario boxes */
    for (i = 0; i < 5; i++)
    {
        if (scenario == i + 1) glColor3f(1.0, 0.95, 0.40);
        else glColor3f(0.94, 0.75, 0.12);
        glBegin(GL_POLYGON);
        glVertex2f(left[i], 4.0);
        glVertex2f(right[i], 4.0);
        glVertex2f(right[i], 20.0);
        glVertex2f(left[i], 20.0);
        glEnd();
        if (scenario == i + 1)
        {
            glColor3f(1.0, 1.0, 1.0);
            glBegin(GL_LINE_LOOP);
            glVertex2f(left[i], 4.0);
            glVertex2f(right[i], 4.0);
            glVertex2f(right[i], 20.0);
            glVertex2f(left[i], 20.0);
            glEnd();
        }
        glColor3f(0.10, 0.10, 0.10);
        sprintf(label, "Scenario %d", i + 1);
        renderBitmapString(left[i] + 60.0, 8.0, GLUT_BITMAP_HELVETICA_12, label);
    }

    /* Two lines of key help */
    glColor3f(1.0, 1.0, 1.0);
    renderBitmapString(25.0, 47.0, GLUT_BITMAP_HELVETICA_10, "SPACE: Play/Pause | R: Restart | F/S: Speed | N: Sky");
    renderBitmapString(25.0, 31.0, GLUT_BITMAP_HELVETICA_10, "1: Red | 2: Yellow | 3: Green | 0: Auto | ESC: Exit");

    /* PAUSE, START and SUNSET/NIGHT buttons */
    glColor3f(0.90, 0.30, 0.25);
    glBegin(GL_POLYGON);
    glVertex2f(530.0, 30.0);
    glVertex2f(620.0, 30.0);
    glVertex2f(620.0, 52.0);
    glVertex2f(530.0, 52.0);
    glEnd();
    glColor3f(0.10, 0.10, 0.10);
    renderBitmapString(550.0, 37.0, GLUT_BITMAP_HELVETICA_12, "PAUSE");

    glColor3f(0.25, 0.75, 0.35);
    glBegin(GL_POLYGON);
    glVertex2f(635.0, 30.0);
    glVertex2f(725.0, 30.0);
    glVertex2f(725.0, 52.0);
    glVertex2f(635.0, 52.0);
    glEnd();
    glColor3f(0.10, 0.10, 0.10);
    renderBitmapString(655.0, 37.0, GLUT_BITMAP_HELVETICA_12, "START");

    glColor3f(0.60, 0.45, 0.85);
    glBegin(GL_POLYGON);
    glVertex2f(740.0, 30.0);
    glVertex2f(860.0, 30.0);
    glVertex2f(860.0, 52.0);
    glVertex2f(740.0, 52.0);
    glEnd();
    glColor3f(0.10, 0.10, 0.10);
    renderBitmapString(748.0, 37.0, GLUT_BITMAP_HELVETICA_12, "SUNSET/NIGHT");
}

/* Scenario title and the status labels in the top bar */
void drawHeaderText(void)
{
    char title[80];
    glColor3f(1.0, 1.0, 1.0);
    sprintf(title, "Scenario %d/5: Riverside Scenery", scenario);
    renderBitmapString(25.0, 503.0, GLUT_BITMAP_HELVETICA_18, title);
    if (paused) renderBitmapString(470.0, 503.0, GLUT_BITMAP_HELVETICA_18, "[PAUSED]");
    else renderBitmapString(470.0, 503.0, GLUT_BITMAP_HELVETICA_18, "[RUNNING]");
    if (night) renderBitmapString(640.0, 503.0, GLUT_BITMAP_HELVETICA_12, "Sky: NIGHT");
    else renderBitmapString(640.0, 503.0, GLUT_BITMAP_HELVETICA_12, "Sky: SUNSET");
    if (lightManual) renderBitmapString(800.0, 503.0, GLUT_BITMAP_HELVETICA_12, "Light: MANUAL");
    else renderBitmapString(800.0, 503.0, GLUT_BITMAP_HELVETICA_12, "Light: AUTO");
}

/* Draw one frame: sky, scenery, navigation bar and top bar */
void display(void)
{
    if (night) glClearColor(0.05, 0.05, 0.20, 1.0);
    else glClearColor(0.93, 0.52, 0.26, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);
    if (scenario == 4)
    {
        /* Draw the Riverside scene from back to front */
        drawScenery();
        drawBoat();
        if (!night) drawCamels();
        drawBirds();
        drawLights();
        drawRedCar();
        drawBlueCar();
    }
    else
    {
        drawComingSoon();
    }
    drawNavigation();
    drawHeaderText();
    glutSwapBuffers();
}

/* Timer callback: moves the objects and asks for a redraw every 16 ms */
void update(int value)
{
    int lower = lowerNow();
    int upper = upperNow();

    /* Objects move only when the scene is not paused */
    if (!paused)
    {
        frame++;

        /* Red car: lower lane, moves right, stop line at x = 436 (front) */
        if (canMoveRight(lower, redCarX + 160.0, 436.0))
            redCarX += speed;
        if (redCarX > 1000.0)
            redCarX = -170.0;

        /* Blue car: upper lane, moves left, stop line at x = 543 (front) */
        if (canMoveLeft(upper, blueCarX, 543.0))
            blueCarX -= speed;
        if (blueCarX < -170.0)
            blueCarX = 1000.0;

        /* Boat floats across the river */
        boatX += 0.8 * speed / 1.2;
        if (boatX > 640.0)
            boatX = -1000.0;

        /* Camels walk on the desert */
        camelX += 0.3 * speed / 1.2;
        if (camelX > 700.0)
            camelX = -700.0;

        /* Birds fly across the sky */
        birdX += 0.6 * speed / 1.2;
        if (birdX > 600.0)
            birdX = -600.0;
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

/* Start or resume the scene; the road sound starts once and keeps running */
void startScene(void)
{
    paused = 0;
    if (!started)
    {
        started = 1;
        playAmbient();
    }
}

/* Pause the scene (the road sound keeps running) */
void pauseScene(void)
{
    paused = 1;
}

/* Put every object back to its first position and turn the lights to automatic */
void restart(void)
{
    redCarX = 204.0;
    blueCarX = 800.0;
    boatX = 0.0;
    camelX = 0.0;
    birdX = 0.0;
    frame = 0;
    speed = 1.2;
    lightManual = 0;
    manualLower = GREEN;
    startScene();
}

/* Keyboard controls: space, R, F, S, lights 1/2/3/0, N night, ESC exit */
void keyboard(unsigned char key, int x, int y)
{
    if (key == ' ')
    {
        if (paused) startScene();
        else pauseScene();
    }
    if (key == 'r' || key == 'R') restart();
    if (key == 'f' || key == 'F') speed = 2.4;
    if (key == 's' || key == 'S') speed = 0.6;
    if (key == '1') { lightManual = 1; manualLower = RED; }
    if (key == '2') { lightManual = 1; manualLower = YELLOW; }
    if (key == '3') { lightManual = 1; manualLower = GREEN; }
    if (key == '0') lightManual = 0;
    if (key == 'n' || key == 'N') night = !night;
    if (key == 27) { stopSound(); exit(0); }
    glutPostRedisplay();
}

/* Mouse y comes from the top of the window, so convert it to world y */
void mouse(int button, int state, int x, int y)
{
    GLfloat wx = x;
    GLfloat wy = 525.0 - y;
    int i;
    GLfloat left[5] = {25.0, 215.0, 405.0, 595.0, 785.0};
    GLfloat right[5] = {211.0, 401.0, 591.0, 781.0, 971.0};

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
    {
        for (i = 0; i < 5; i++)
        {
            if (wx >= left[i] && wx <= right[i] && wy >= 4.0 && wy <= 20.0)
                scenario = i + 1;
        }
        if (wx >= 530.0 && wx <= 620.0 && wy >= 30.0 && wy <= 52.0)
            pauseScene();
        if (wx >= 635.0 && wx <= 725.0 && wy >= 30.0 && wy <= 52.0)
            startScene();
        if (wx >= 740.0 && wx <= 860.0 && wy >= 30.0 && wy <= 52.0)
            night = !night;
    }
    glutPostRedisplay();
}

/* Set the background colour, line width and the 2D drawing area */
void init(void)
{
    glClearColor(0.93, 0.52, 0.26, 1.0);
    glLineWidth(2.0);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 1000.0, 0.0, 525.0);
    glMatrixMode(GL_MODELVIEW);
}
