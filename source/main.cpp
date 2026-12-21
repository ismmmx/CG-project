/* A Journey Through Five Landscapes - main entry point
   Keys: SPACE pause/start, R restart, F fast, S slow, ESC exit (scene keys are listed on screen).
   Mouse: yellow boxes choose the scenario, PAUSE / START / SUNSET-NIGHT buttons. */
#include "../headers/CommonUI.h"
#include "../headers/SceneManager.h"
#include "../headers/InputManager.h"
#include "../headers/AudioManager.h"

void display(void)
{
    setSkyColour();
    glClear(GL_COLOR_BUFFER_BIT);
    drawCurrentScene();
    drawNavigation();
    drawHeaderText();
    drawSceneHUD();
    glutSwapBuffers();
}

void update(int value)
{
    updateCurrentScene();
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void init(void)
{
    glClearColor(0.93, 0.52, 0.26, 1.0);
    glLineWidth(2.0);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 1000.0, 0.0, 525.0);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1000, 525);
    glutInitWindowPosition(100, 50);
    glutCreateWindow("A Journey Through Five Landscapes");
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboardHandler);
    glutMouseFunc(mouseHandler);
    glutTimerFunc(16, update, 0);
    startScene();
    glutMainLoop();
    return 0;
}
