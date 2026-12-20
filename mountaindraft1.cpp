/* ======================================================================
   A Journey Through Five Landscapes  -  MOUNTAIN SCENERY (1:20 Scaled)
   ----------------------------------------------------------------------
   KEYBOARD  : r = RED light    (
               y = YELLOW light 
               g = GREEN light         
   ====================================================================== */
#include <GLUT/glut.h>   // GLUT, includes glu.h and gl.h
#include <math.h>        // for sin(), cos(), fabs()
#define PI 3.14159265358979323846

// Vehicles : starting x position (1:20 scale)
GLfloat busX       = 7.5f;    // white bus  (upper lane, moves right)
GLfloat redCarX    = 12.5f;   // red car    (lower lane, moves right)
GLfloat yellowCarX = 47.5f;   // yellow car (moves left)

GLfloat busSpeed       = 0.075f; // normal speed of each vehicle
GLfloat redCarSpeed    = 0.14f;
GLfloat yellowCarSpeed = 0.12f;

GLfloat wheelAngle = 0.0f;       // spinning angle of wheels (degrees)

// Clouds : start position, scale and drifting speed of 4 clouds
GLfloat cloudBaseX[4] = {7.0f, 16.0f, 27.5f, 44.5f};
GLfloat cloudBaseY[4] = {25.0f, 23.75f, 23.25f, 24.0f};
GLfloat cloudScale[4] = {1.2f, 0.9f, 1.0f, 1.1f};
GLfloat cloudSpeed[4] = {0.0075f, 0.005f, 0.009f, 0.006f};
GLfloat cloudShift[4] = {0.0f, 0.0f, 0.0f, 0.0f};

// Birds : start position, scale and flying speed of 4 birds
GLfloat birdBaseX[4] = {9.0f, 15.0f, 28.0f, 45.5f};
GLfloat birdBaseY[4] = {22.25f, 24.25f, 26.25f, 24.75f};
GLfloat birdScale[4] = {0.9f, 0.8f, 1.1f, 0.9f};
GLfloat birdShift[4] = {0.0f, 0.0f, 0.0f, 0.0f};
GLfloat birdSpeed    = 0.03f;
GLfloat wingAngle    = 0.0f;

/* ---------------------------------------------------------------------
   Traffic light state variables
   --------------------------------------------------------------------- */
#define LIGHT_RED    0
#define LIGHT_YELLOW 1
#define LIGHT_GREEN  2

int     lightState   = LIGHT_GREEN;
GLfloat targetFactor = 1.0f;
GLfloat lightFactor  = 1.0f;

/* Helper functions */
void renderBitmapString(float x, float y, float z, void *font, const char *string)
{
    const char *c;
    glRasterPos3f(x, y, z);
    for (c = string; *c != '\0'; c++)
    {
        glutBitmapCharacter(font, *c);
    }
}

void drawRect(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2)
{
    glBegin(GL_QUADS);
        glVertex2f(x1, y1);
        glVertex2f(x2, y1);
        glVertex2f(x2, y2);
        glVertex2f(x1, y2);
    glEnd();
}

void drawCircle(GLfloat cx, GLfloat cy, GLfloat rx, GLfloat ry, int segments)
{
    GLfloat twicePi = 2.0f * PI;
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= segments; i++)
        {
            glVertex2f(cx + (rx * cos(i * twicePi / segments)),
                       cy + (ry * sin(i * twicePi / segments)));
        }
    glEnd();
}

/*1. Sky and Sun*/
void drawSkyAndSun()
{
    glBegin(GL_QUADS);
        glColor3f(0.18f, 0.48f, 0.82f);      // top sky blue
        glVertex2f(0.0f, 30.0f);
        glVertex2f(50.0f, 30.0f);
        glColor3f(0.55f, 0.78f, 0.96f);      // horizon light blue
        glVertex2f(50.0f, 15.0f);
        glVertex2f(0.0f, 15.0f);
    glEnd();

    // Sun outer glow
    glColor4f(1.0f, 0.95f, 0.7f, 0.18f);
    drawCircle(40.0f, 25.5f, 2.75f, 2.75f, 40);

    // Sun inner glow
    glColor4f(1.0f, 0.95f, 0.7f, 0.4f);
    drawCircle(40.0f, 25.5f, 1.9f, 1.9f, 30);

    // Sun core
    glColor3f(1.0f, 0.98f, 0.85f);
    drawCircle(40.0f, 25.5f, 1.1f, 1.1f, 30);
}

/*2. Cloud : 4 overlapping ellipses*/
void drawCloud(GLfloat x, GLfloat y, GLfloat scale)
{
    glColor3f(0.95f, 0.96f, 0.98f);
    drawCircle(x,                 y,                 1.25f * scale, 0.9f * scale, 20);
    drawCircle(x + 1.0f * scale,  y + 0.4f * scale,  1.4f * scale,  1.1f * scale, 20);
    drawCircle(x + 2.25f * scale, y + 0.1f * scale,  1.2f * scale,  0.9f * scale, 20);
    drawCircle(x - 0.9f * scale,  y - 0.2f * scale,  0.9f * scale,  0.7f * scale, 20);
}

/*3. Flying bird : one line strip, wings flap up and down*/
void drawBird(GLfloat x, GLfloat y, GLfloat scale)
{
    GLfloat flap = sin(wingAngle + x) * 0.2f * scale;

    glColor3f(0.15f, 0.15f, 0.18f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_STRIP);
        glVertex2f(x - 0.75f * scale, y + 0.3f * scale + flap);
        glVertex2f(x - 0.3f * scale,  y + 0.1f * scale);
        glVertex2f(x,                 y - 0.1f * scale);
        glVertex2f(x + 0.3f * scale,  y + 0.1f * scale);
        glVertex2f(x + 0.75f * scale, y + 0.3f * scale + flap);
    glEnd();
}

/*  4. Snow capped mountain*/
void drawMountain(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2, GLfloat x3, GLfloat y3)
{
    // Main mountain body
    glBegin(GL_TRIANGLES);
        glColor3f(0.28f, 0.38f, 0.52f);
        glVertex2f(x1, y1);
        glColor3f(0.20f, 0.28f, 0.40f);
        glVertex2f(x2, y2);
        glVertex2f(x3, y3);
    glEnd();

    // Right shadow half
    glBegin(GL_TRIANGLES);
        glColor3f(0.20f, 0.28f, 0.40f);
        glVertex2f(x1, y1);
        glColor3f(0.13f, 0.19f, 0.30f);
        glVertex2f(x1, y2);
        glVertex2f(x3, y3);
    glEnd();

    // Snow cap : top 38% of the peak
    GLfloat snowRatio = 0.38f;
    GLfloat sxLeft  = x1 + (x2 - x1) * snowRatio;
    GLfloat syLeft  = y1 + (y2 - y1) * snowRatio;
    GLfloat sxRight = x1 + (x3 - x1) * snowRatio;
    GLfloat syRight = y1 + (y3 - y1) * snowRatio;
    GLfloat dx = sxRight - sxLeft;
    GLfloat dy = syRight - syLeft;

    glColor3f(0.94f, 0.96f, 0.99f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x1, y1);
        glVertex2f(sxLeft, syLeft);
        glVertex2f(sxLeft + dx * 0.25f, syLeft + dy * 0.25f - 0.6f);
        glVertex2f(sxLeft + dx * 0.50f, syLeft + dy * 0.50f - 0.15f);
        glVertex2f(sxLeft + dx * 0.75f, syLeft + dy * 0.75f - 0.7f);
        glVertex2f(sxRight, syRight);
    glEnd();
}

/* 5. Pine tree : trunk + 3 layers of leaves */
void drawPineTree(GLfloat x, GLfloat y, GLfloat scale)
{
    // Trunk
    glColor3f(0.28f, 0.18f, 0.10f);
    drawRect(x - 0.15f * scale, y, x + 0.15f * scale, y + 0.75f * scale);

    // 3 foliage triangles
    glColor3f(0.08f, 0.26f, 0.10f);
    for (int i = 0; i < 3; i++)
    {
        GLfloat layerY = y + (0.6f + i * 0.8f) * scale;
        GLfloat width  = (1.2f - i * 0.25f) * scale;
        GLfloat height = 1.4f * scale;

        glBegin(GL_TRIANGLES);
            glVertex2f(x, layerY + height);
            glVertex2f(x - width, layerY);
            glVertex2f(x + width, layerY);
        glEnd();
    }
}

/* 6. Rock : grey ellipse + lighter highlight */
void drawRock(GLfloat x, GLfloat y, GLfloat rx, GLfloat ry)
{
    glColor3f(0.45f, 0.44f, 0.42f);
    drawCircle(x, y, rx, ry, 10);
    glColor3f(0.58f, 0.57f, 0.55f);
    drawCircle(x - rx * 0.2f, y + ry * 0.2f, rx * 0.6f, ry * 0.5f, 8);
}

/* 7. Environment elements */
void drawEnvironment()
{
    // Distant meadow / foothills
    glColor3f(0.25f, 0.42f, 0.18f);
    drawRect(0.0f, 12.75f, 50.0f, 16.75f);

    // Upper roadside grass
    glColor3f(0.32f, 0.52f, 0.16f);
    drawRect(0.0f, 10.5f, 50.0f, 12.75f);

    // Metal guardrail
    glColor3f(0.75f, 0.77f, 0.80f);
    drawRect(0.0f, 10.65f, 50.0f, 10.9f);

    // Guardrail posts (40 posts spaced 1.25 units apart)
    glColor3f(0.45f, 0.47f, 0.50f);
    for (int i = 0; i < 40; i++)
    {
        GLfloat x = 0.5f + i * 1.25f;
        drawRect(x, 10.25f, x + 0.15f, 10.65f);
    }

    // Asphalt highway
    glColor3f(0.22f, 0.23f, 0.25f);
    drawRect(0.0f, 2.75f, 50.0f, 10.25f);

    // White edge lines
    glColor3f(0.9f, 0.9f, 0.9f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
        glVertex2f(0.0f, 9.9f);  glVertex2f(50.0f, 9.9f);
        glVertex2f(0.0f, 3.1f);  glVertex2f(50.0f, 3.1f);
    glEnd();

    // Double yellow center divider
    glColor3f(0.95f, 0.75f, 0.10f);
    glBegin(GL_LINES);
        glVertex2f(0.0f, 6.6f);  glVertex2f(50.0f, 6.6f);
        glVertex2f(0.0f, 6.4f);  glVertex2f(50.0f, 6.4f);
    glEnd();

    // Dashed white lane dividers (dash 1.5 long, step 3.25)
    glColor3f(0.9f, 0.9f, 0.9f);
    for (int i = 0; i < 16; i++)
    {
        GLfloat x = 1.0f + i * 3.25f;
        drawRect(x, 8.15f, x + 1.5f, 8.3f);   // upper lane dash
        drawRect(x, 4.7f,  x + 1.5f, 4.85f);  // lower lane dash
    }

    // Foreground grass strip
    glColor3f(0.28f, 0.48f, 0.14f);
    drawRect(0.0f, 0.0f, 50.0f, 2.75f);
}

/* 8. Vehicles : bus and cars */
void drawWheel(GLfloat x, GLfloat y, GLfloat r, GLfloat spin)
{
    glColor3f(0.1f, 0.1f, 0.1f);
    drawCircle(x, y, r, r, 16);
    glColor3f(0.75f, 0.75f, 0.78f);
    drawCircle(x, y, r * 0.5f, r * 0.5f, 12);

    glPushMatrix();
        glTranslatef(x, y, 0.0f);
        glRotatef(spin, 0.0f, 0.0f, 1.0f);
        glColor3f(0.35f, 0.35f, 0.38f);
        glLineWidth(1.5f);
        glBegin(GL_LINES);
            glVertex2f(-r * 0.5f, 0.0f);  glVertex2f(r * 0.5f, 0.0f);
            glVertex2f(0.0f, -r * 0.5f);  glVertex2f(0.0f, r * 0.5f);
        glEnd();
    glPopMatrix();
}

void drawBus(GLfloat x, GLfloat y, GLfloat spin)
{
    // Bus body
    glColor3f(0.92f, 0.93f, 0.95f);
    glBegin(GL_POLYGON);
        glVertex2f(x, y);
        glVertex2f(x + 8.25f, y);
        glVertex2f(x + 8.25f, y + 2.4f);
        glVertex2f(x + 7.9f,  y + 2.7f);
        glVertex2f(x + 0.25f, y + 2.7f);
        glVertex2f(x,         y + 2.4f);
    glEnd();

    // Roof AC box
    glColor3f(0.70f, 0.72f, 0.75f);
    drawRect(x + 3.0f, y + 2.7f, x + 5.5f, y + 2.9f);

    // Bottom stripe
    glColor3f(0.25f, 0.35f, 0.50f);
    drawRect(x, y + 0.25f, x + 8.25f, y + 0.6f);

    // 6 side windows
    glColor3f(0.18f, 0.24f, 0.32f);
    for (int i = 0; i < 6; i++)
    {
        GLfloat wx = x + 0.5f + i * 1.1f;
        drawRect(wx, y + 1.1f, wx + 0.9f, y + 2.2f);
    }

    // Front windshield
    glBegin(GL_QUADS);
        glVertex2f(x + 7.25f, y + 0.9f);
        glVertex2f(x + 8.15f, y + 0.9f);
        glVertex2f(x + 8.0f,  y + 2.3f);
        glVertex2f(x + 7.25f, y + 2.3f);
    glEnd();

    // Headlight and taillight
    glColor3f(1.0f, 0.95f, 0.6f);
    drawCircle(x + 8.1f, y + 0.75f, 0.175f, 0.175f, 10);
    glColor3f(0.85f, 0.1f, 0.1f);
    drawCircle(x + 0.15f, y + 0.75f, 0.15f, 0.15f, 10);

    // Wheels
    drawWheel(x + 1.75f, y, 0.55f, spin);
    drawWheel(x + 6.6f,  y, 0.55f, spin);
}

void drawCar(GLfloat x, GLfloat y, GLfloat r, GLfloat g, GLfloat b, bool facingRight, GLfloat spin)
{
    int dir = facingRight ? 1 : -1;
    GLfloat w = 4.25f * dir;

    // Lower body
    glColor3f(r, g, b);
    glBegin(GL_POLYGON);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + 0.8f);
        glVertex2f(x + 3.5f * dir, y + 1.0f);
        glVertex2f(x + 0.5f * dir, y + 1.0f);
        glVertex2f(x, y + 0.7f);
    glEnd();

    // Cabin / roof
    glBegin(GL_POLYGON);
        glVertex2f(x + 0.75f * dir, y + 1.0f);
        glVertex2f(x + 3.25f * dir, y + 1.0f);
        glVertex2f(x + 2.6f * dir,  y + 1.7f);
        glVertex2f(x + 1.25f * dir, y + 1.7f);
    glEnd();

    // Windows
    glColor3f(0.18f, 0.22f, 0.28f);
    glBegin(GL_POLYGON);
        glVertex2f(x + 1.0f * dir,  y + 1.05f);
        glVertex2f(x + 3.0f * dir,  y + 1.05f);
        glVertex2f(x + 2.5f * dir,  y + 1.55f);
        glVertex2f(x + 1.35f * dir, y + 1.55f);
    glEnd();

    // Headlight and taillight
    glColor3f(1.0f, 0.95f, 0.6f);
    drawCircle(x + 4.1f * dir, y + 0.55f, 0.125f, 0.125f, 8);
    glColor3f(0.85f, 0.1f, 0.1f);
    drawCircle(x + 0.15f * dir, y + 0.5f, 0.125f, 0.125f, 8);

    // Wheels
    drawWheel(x + 0.9f * dir,  y, 0.45f, spin);
    drawWheel(x + 3.35f * dir, y, 0.45f, spin);
}

/* 9. Traffic light (x,y = bottom of pole)*/
void drawLamp(GLfloat cx, GLfloat cy, GLfloat radius, GLfloat r, GLfloat g, GLfloat b, bool on)
{
    if (on)
    {
        glColor4f(r, g, b, 0.30f);
        drawCircle(cx, cy, radius * 1.8f, radius * 1.8f, 24);
        glColor3f(r, g, b);
    }
    else
    {
        glColor3f(r * 0.25f, g * 0.25f, b * 0.25f);
    }
    drawCircle(cx, cy, radius, radius, 20);
}

void drawTrafficLight(GLfloat x, GLfloat y)
{
    // Base plate and pole
    glColor3f(0.30f, 0.30f, 0.33f);
    drawRect(x - 0.3f, y, x + 0.3f, y + 0.15f);
    drawRect(x - 0.1f, y, x + 0.1f, y + 2.3f);

    // Black light box
    glColor3f(0.08f, 0.08f, 0.10f);
    drawRect(x - 0.55f, y + 2.3f, x + 0.55f, y + 5.2f);

    // Lamps: red (top), yellow (middle), green (bottom)
    drawLamp(x, y + 4.7f,  0.35f, 1.0f, 0.10f, 0.10f, lightState == LIGHT_RED);
    drawLamp(x, y + 3.85f, 0.35f, 1.0f, 0.85f, 0.10f, lightState == LIGHT_YELLOW);
    drawLamp(x, y + 3.0f,  0.35f, 0.10f, 0.90f, 0.20f, lightState == LIGHT_GREEN);
}

/* 10. Bus stop (x,y = bottom left corner of shelter) */
void drawBusStop(GLfloat x, GLfloat y)
{
    // Concrete platform
    glColor3f(0.62f, 0.62f, 0.60f);
    drawRect(x - 0.3f, y - 0.2f, x + 5.8f, y + 0.1f);

    // Glass back panel
    glColor4f(0.65f, 0.85f, 0.95f, 0.45f);
    drawRect(x + 0.3f, y + 0.1f, x + 5.2f, y + 2.3f);

    // Two posts
    glColor3f(0.25f, 0.27f, 0.30f);
    drawRect(x + 0.1f,  y + 0.1f, x + 0.35f, y + 2.6f);
    drawRect(x + 5.15f, y + 0.1f, x + 5.4f,  y + 2.6f);

    // Roof
    glColor3f(0.20f, 0.30f, 0.50f);
    glBegin(GL_POLYGON);
        glVertex2f(x - 0.3f, y + 2.5f);
        glVertex2f(x + 5.8f, y + 2.5f);
        glVertex2f(x + 5.5f, y + 2.9f);
        glVertex2f(x,        y + 2.9f);
    glEnd();

    // Wooden bench
    glColor3f(0.45f, 0.28f, 0.14f);
    drawRect(x + 1.0f,  y + 0.8f, x + 4.5f,  y + 1.05f);
    drawRect(x + 1.2f,  y + 0.3f, x + 1.35f, y + 0.8f);
    drawRect(x + 4.15f, y + 0.3f, x + 4.3f,  y + 0.8f);

    // Bus stop sign
    glColor3f(0.30f, 0.30f, 0.33f);
    drawRect(x + 6.4f, y, x + 6.55f, y + 2.4f);
    glColor3f(0.10f, 0.35f, 0.75f);
    drawRect(x + 5.8f, y + 2.3f, x + 7.2f, y + 3.1f);
    glColor3f(1.0f, 1.0f, 1.0f);
    renderBitmapString(x + 6.05f, y + 2.5f, 0.0f, GLUT_BITMAP_HELVETICA_12, "BUS");
}

/* display callback */
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // 1. Sky and sun
    drawSkyAndSun();

    // 2. Clouds
    for (int i = 0; i < 4; i++)
    {
        glPushMatrix();
            glTranslatef(cloudShift[i], 0.0f, 0.0f);
            drawCloud(cloudBaseX[i], cloudBaseY[i], cloudScale[i]);
        glPopMatrix();
    }

    // 3. Mountains (back to front)
    drawMountain(6.5f,  22.25f,  0.0f, 14.5f, 14.0f, 14.5f);
    drawMountain(15.5f, 23.25f,  7.0f, 14.5f, 24.0f, 14.5f);
    drawMountain(44.5f, 23.0f,  38.0f, 14.5f, 50.0f, 14.5f);
    drawMountain(31.0f, 24.75f, 20.5f, 14.5f, 42.0f, 14.5f);  // tallest peak

    // 4. Flying birds
    for (int i = 0; i < 4; i++)
    {
        glPushMatrix();
            glTranslatef(birdShift[i], 0.0f, 0.0f);
            drawBird(birdBaseX[i], birdBaseY[i], birdScale[i]);
        glPopMatrix();
    }

    // 5. Meadow, guardrail, highway and grass
    drawEnvironment();

    // 6. Pine forest : back row (21 trees) and front row (15 trees)
    for (int i = 0; i <= 20; i++)
    {
        GLfloat x = 1.0f + i * 2.4f;
        GLfloat scale = 0.85f + (i % 3) * 0.25f;
        drawPineTree(x, 13.25f, scale);
    }
    for (int i = 0; i <= 14; i++)
    {
        GLfloat x = 2.25f + i * 3.25f;
        GLfloat scale = 1.0f + (i % 2) * 0.35f;
        drawPineTree(x, 12.25f, scale);
    }

    // 7. Roadside rocks
    drawRock(4.5f,  11.6f, 1.1f,  0.6f);
    drawRock(10.5f, 11.4f, 0.7f,  0.45f);
    drawRock(25.5f, 11.6f, 1.25f, 0.7f);
    drawRock(34.0f, 11.5f, 0.8f,  0.5f);

    // 8. Moving vehicles
    glPushMatrix();
        glTranslatef(busX, 0.0f, 0.0f);
        drawBus(0.0f, 8.1f, -wheelAngle);
    glPopMatrix();

    glPushMatrix();
        glTranslatef(yellowCarX, 0.0f, 0.0f);
        drawCar(0.0f, 5.6f, 0.95f, 0.78f, 0.10f, false, wheelAngle);
    glPopMatrix();

    glPushMatrix();
        glTranslatef(redCarX, 0.0f, 0.0f);
        drawCar(0.0f, 4.1f, 0.82f, 0.12f, 0.15f, true, -wheelAngle);
    glPopMatrix();

    // 9. Foreground rocks
    drawRock(7.0f,  1.1f,  1.2f, 0.65f);
    drawRock(20.5f, 1.25f, 1.4f, 0.75f);
    drawRock(32.0f, 1.0f,  0.9f, 0.5f);
    drawRock(46.0f, 1.25f, 1.3f, 0.7f);

    // 10. Bus stop and traffic light
    drawBusStop(9.25f, 0.4f);
    drawTrafficLight(17.75f, 0.4f);

    glutSwapBuffers();
}

/* timer callback : move vehicles, clouds and birds */
void update(int value)
{
    lightFactor += (targetFactor - lightFactor) * 0.05f;
    if (fabs(targetFactor - lightFactor) < 0.005f)
        lightFactor = targetFactor;

    busX += busSpeed * lightFactor;
    if (busX > 51.0f) busX = -9.0f;

    redCarX += redCarSpeed * lightFactor;
    if (redCarX > 51.0f) redCarX = -5.0f;

    yellowCarX -= yellowCarSpeed * lightFactor;
    if (yellowCarX < -1.0f) yellowCarX = 55.0f;

    wheelAngle += 8.0f * lightFactor;

    for (int i = 0; i < 4; i++)
    {
        cloudShift[i] += cloudSpeed[i];
        if (cloudBaseX[i] + cloudShift[i] > 55.0f)
            cloudShift[i] = -cloudBaseX[i] - 7.5f;

        birdShift[i] += birdSpeed;
        if (birdBaseX[i] + birdShift[i] > 52.5f)
            birdShift[i] = -birdBaseX[i] - 2.5f;
    }
    wingAngle += 0.25f;

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

/* reshape callback : keep the 50 x 30 coordinate grid */
void reshape(int w, int h)
{
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 50.0, 0.0, 30.0);
    glMatrixMode(GL_MODELVIEW);
}

void handleKeypress(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 'r':
    case 'R':
        lightState   = LIGHT_RED;
        targetFactor = 0.0f;
        break;
    case 'y':
    case 'Y':
        lightState   = LIGHT_YELLOW;
        targetFactor = 0.4f;
        break;
    case 'g':
    case 'G':
        lightState   = LIGHT_GREEN;
        targetFactor = 1.0f;
        break;
    }
}

void initGL()
{
    glClearColor(0.5f, 0.8f, 1.0f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1000, 600);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Mountain Scenery (0-50 x 0-30) - Traffic Light (R / Y / G)");
    initGL();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(handleKeypress);
    glutTimerFunc(0, update, 0);
    glutMainLoop();
    return 0;
}