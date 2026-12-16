#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cstdlib>
#include <cstdio>
#include <cmath>
#define PI 3.1415926f


GLfloat position = 0.0f;
GLfloat speed = 0.05f; // Adjust with UP / DOWN arrow keys





void display() {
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
        //left
        glVertex2f(-1.20f,  0.00f);
        glVertex2f(-0.80f,  0.40f);
        glVertex2f(-0.40f,  0.00f);

        // center
        glVertex2f(-0.50f,  0.05f);
        glVertex2f( 0.00f,  0.40f);
        glVertex2f( 0.30f,  0.05f);
    glEnd();

    // Back Mountains Shadow
    glColor3f(0.08f, 0.36f, 0.13f);
    glBegin(GL_TRIANGLES);
        // left
        glVertex2f(-0.80f,  0.40f);
        glVertex2f(-0.40f,  0.00f);
        glVertex2f(-0.80f,  0.00f);

        //center
        glVertex2f( 0.00f,  0.40f);
        glVertex2f( 0.30f,  0.05f);
        glVertex2f( 0.00f,  0.05f);
    glEnd();

    // 2. Front Mountain
    glColor3f(0.24f, 0.68f, 0.28f);
    glBegin(GL_TRIANGLES);
        // left
        glVertex2f(-1.00f,  0.00f);
        glVertex2f(-0.30f,  0.40f);
        glVertex2f( 0.00f,  0.00f);

        // center
        glVertex2f(-0.10f,  0.00f);
        glVertex2f( 0.30f,  0.40f);
        glVertex2f( 0.80f,  0.00f);

        // right
        glVertex2f( 0.20f,  0.00f);
        glVertex2f( 0.79f,  0.40f);
        glVertex2f( 1.40f,  0.00f);
    glEnd();

        // Front Mountains Shadow
        glColor3f(0.08f, 0.36f, 0.13f);
        glBegin(GL_TRIANGLES);
        // left shadow
        glVertex2f(-0.30f,  0.40f);
        glVertex2f( 0.00f,  0.00f);
        glVertex2f(-0.30f,  0.00f);

        // center shadow
        glVertex2f( 0.30f,  0.40f);
        glVertex2f( 0.80f,  0.00f);
        glVertex2f( 0.30f,  0.00f);

        // right shadow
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
        glColor3f(0.42f, 0.20f, 0.08f);
        glBegin(GL_QUADS);
        glVertex2f(0.25f, -0.285f);
        glVertex2f(0.25f, -0.12f);
        glVertex2f(0.32f, -0.12f);
        glVertex2f(0.32f, -0.27f);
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

        // Vertical Rectangular Post
        glBegin(GL_QUADS);
        glVertex2f(x,          -0.36f); // Bottom-left
        glVertex2f(x + 0.01f,  -0.36f); // Bottom-right
        glVertex2f(x + 0.01f,  -0.28f); // Top-right
        glVertex2f(x,          -0.28f); // Top-left
        glEnd();

        //upper tip
        glBegin(GL_TRIANGLES);
        glVertex2f(x,          -0.28f); // Left shoulder
        glVertex2f(x + 0.01f,  -0.28f); // Right shoulder
        glVertex2f(x + 0.005f, -0.27f); // Center point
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
        // Left leaf
        glColor3f(0.14f, 0.58f, 0.22f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.015f, -0.40f); // Base left
        glVertex2f(x + 0.005f, -0.40f); // Base right
        glVertex2f(x - 0.022f, -0.34f); // Pointed tip
        glEnd();

        // Right leaf
        glColor3f(0.08f, 0.36f, 0.13f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.002f, -0.40f);
        glVertex2f(x + 0.018f, -0.40f);
        glVertex2f(x + 0.024f, -0.325f);
        glEnd();
        }

      for (float x = -0.96f; x < -0.20f; x += 0.10f) {
        // Left leaf
        glColor3f(0.14f, 0.58f, 0.22f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.015f, -0.20f);
        glVertex2f(x + 0.005f, -0.20f);
        glVertex2f(x - 0.022f, -0.15f);
        glEnd();

        // Right leaf
        glColor3f(0.08f, 0.36f, 0.13f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.002f, -0.20f);
        glVertex2f(x + 0.018f, -0.20f);
        glVertex2f(x + 0.024f, -0.15f);
        glEnd();
    }

    for (float x = 0.40f; x < 1.0f; x += 0.10f) {
        // Left leaf
        glColor3f(0.14f, 0.58f, 0.22f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.015f, -0.20f);
        glVertex2f(x + 0.005f, -0.20f);
        glVertex2f(x - 0.022f, -0.15f);
        glEnd();

        // Right leaf
        glColor3f(0.08f, 0.36f, 0.13f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.002f, -0.20f);
        glVertex2f(x + 0.018f, -0.20f);
        glVertex2f(x + 0.024f, -0.15f);
        glEnd();
    }


        for (float x = 0.40f; x < 1.0f; x += 0.10f) {
        // Left leaf
        glColor3f(0.14f, 0.58f, 0.22f);
        glBegin(GL_TRIANGLES);
        glVertex2f(x - 0.015f, -0.20f);
        glVertex2f(x + 0.005f, -0.20f);
        glVertex2f(x - 0.022f, -0.15f);
        glEnd();

        // Right leaf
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



















        glFlush();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(960, 540);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Mountain Scenery - Car Movement");
    glutDisplayFunc(display);
    glutMainLoop();
    return 0;
}
