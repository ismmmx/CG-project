#ifndef COMMONUI_H
#define COMMONUI_H

/* Shared drawing helpers and the header, navigation bar and buttons */
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <windows.h>
#include <GL/glut.h>
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265358979323846

void drawCircle(GLfloat cx, GLfloat cy, GLfloat r);
void renderBitmapString(GLfloat x, GLfloat y, void *font, const char *string);
void drawPlaceholder(const char *text);
void drawNavigation(void);
void drawHeaderText(void);

#endif
