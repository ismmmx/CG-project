/* Sound files live in the sounds folder. PlaySound plays .wav files only. */
#include "../headers/CommonUI.h"
#include "../headers/AudioManager.h"

void playSceneAmbient(int scene)
{
#ifdef _WIN32
    if (scene == 4)
        PlaySound("sounds/riverside_music.wav", NULL, SND_ASYNC | SND_FILENAME | SND_LOOP);
#endif
}

void playHorn(void)
{
#ifdef _WIN32
    PlaySound("sounds/riverside_horn.wav", NULL, SND_ASYNC | SND_FILENAME);
#endif
}

void stopSound(void)
{
#ifdef _WIN32
    PlaySound(NULL, NULL, 0);
#endif
}
