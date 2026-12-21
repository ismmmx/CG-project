/* Keyboard and mouse input for all scenarios */
#include "../headers/InputManager.h"
#include "../headers/SceneManager.h"
#include "../headers/AudioManager.h"
#include "../headers/Riverside.h"

void keyboardHandler(unsigned char key, int x, int y)
{
    if (key == ' ')
    {
        if (paused) startScene();
        else pauseScene();
    }
    if (key == 'r' || key == 'R') restartCurrentScene();
    if (key == 'f' || key == 'F') speed = 2.4;
    if (key == 's' || key == 'S') speed = 0.6;
    if (key == 27)
    {
        stopSound();
        exit(0);
    }
    if (currentScene == 4) keyRiverside(key);
    glutPostRedisplay();
}

/* Mouse y comes from the top of the window, so convert it to world y */
void mouseHandler(int button, int state, int x, int y)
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
                switchScene(i + 1);
        }
        if (wx >= 530.0 && wx <= 620.0 && wy >= 30.0 && wy <= 52.0)
            pauseScene();
        if (wx >= 635.0 && wx <= 725.0 && wy >= 30.0 && wy <= 52.0)
            startScene();
        if (wx >= 740.0 && wx <= 860.0 && wy >= 30.0 && wy <= 52.0)
            toggleRiversideNight();
    }
    glutPostRedisplay();
}
