/* Shared drawing helpers, header, navigation bar and buttons */
#include "../headers/CommonUI.h"
#include "../headers/SceneManager.h"

void drawCircle(GLfloat cx, GLfloat cy, GLfloat r)
{
    int i;
    glBegin(GL_POLYGON);
    for (i = 0; i < 16; i++)
        glVertex2f(cx + r * cos(i * 2.0 * PI / 16), cy + r * sin(i * 2.0 * PI / 16));
    glEnd();
}

void renderBitmapString(GLfloat x, GLfloat y, void *font, const char *string)
{
    const char *c;
    glRasterPos2f(x, y);
    for (c = string; *c != '\0'; c++)
        glutBitmapCharacter(font, *c);
}

/* Placeholder background for scenes that are not built yet */
void drawPlaceholder(const char *text)
{
    glColor3f(0.87, 0.74, 0.50);
    glBegin(GL_POLYGON);
    glVertex2f(0.0, 62.0);
    glVertex2f(1000.0, 62.0);
    glVertex2f(1000.0, 494.0);
    glVertex2f(0.0, 494.0);
    glEnd();
    glColor3f(0.10, 0.10, 0.10);
    renderBitmapString(200.0, 280.0, GLUT_BITMAP_HELVETICA_18, text);
}

/* Header, navigation bar and five yellow scenario boxes */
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
        if (currentScene == i + 1) glColor3f(1.0, 0.95, 0.40);
        else glColor3f(0.94, 0.75, 0.12);
        glBegin(GL_POLYGON);
        glVertex2f(left[i], 4.0);
        glVertex2f(right[i], 4.0);
        glVertex2f(right[i], 20.0);
        glVertex2f(left[i], 20.0);
        glEnd();
        if (currentScene == i + 1)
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

    /* Help text: one labelled row per group */
    glColor3f(1.0, 1.0, 1.0);
    renderBitmapString(25.0, 47.0, GLUT_BITMAP_HELVETICA_10, "SPACE: Play/Pause | R: Restart | F/S: Speed | N: Sky");
    renderBitmapString(25.0, 31.0, GLUT_BITMAP_HELVETICA_10, "1: Red | 2: Yellow | 3: Green | 0: Auto | H: Horn | ESC: Exit");

    /* PAUSE, START and DAY/NIGHT buttons */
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

/* Title and running status, shown in the top bar */
void drawHeaderText(void)
{
    char title[80];
    glColor3f(1.0, 1.0, 1.0);
    sprintf(title, "Scenario %d/5: %s", currentScene, sceneTitle());
    renderBitmapString(25.0, 503.0, GLUT_BITMAP_HELVETICA_18, title);
    if (paused) renderBitmapString(470.0, 503.0, GLUT_BITMAP_HELVETICA_18, "[PAUSED]");
    else renderBitmapString(470.0, 503.0, GLUT_BITMAP_HELVETICA_18, "[RUNNING]");
}
