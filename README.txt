A Journey Through Five Landscapes - Computer Graphics Project
Group 3 | CSE | Section C | Fall 2026-2027

Scenarios
  1 Mountain Highway     mountains, traffic light, bus and cars (no sound)
  2 Sea Beach            day/night, rain          sounds/beach/SEA_BEACH.mpeg (repeat)
  3 City Street          signals, crossings       sounds/city/cityview_engine.wav (repeat)
                         horn on the O key        sounds/city/cityview_horn.wav
  4 Riverside            river, mosque, desert    sounds/riverside/riverside_music.wav (repeat)
  5 Village Countryside  the boy's story          sounds/village/village.mp3

Screens
  Intro page opens first. Press ENTER (or click the button) to start.

Navigation (every scenario)
  Bottom bar, mouse click: < Back | Restart | Next > | Auto ON/OFF | 1 ... 5
  Keys: Right arrow or Tab = next, Left arrow or Backspace = back,
        Enter or F6 = restart, F1 to F5 = scenario 1 to 5, A = auto run on/off

Auto run
  After ENTER on the intro, scenarios run one after another: 1 -> 2 -> 3 -> 4 -> 5 -> 1 ...
  Each scenario runs for 30 seconds. The village moves on 4 seconds after its story ends.

Files
  main.cpp      the only file compiled by Code::Blocks (includes everything in scenes/)
  scenes/       one .cpp per scenario, included by main.cpp (do not add them to the build)
  sounds/       one folder per scenario, paths are relative to the project folder
  .gitignore    keeps build output (bin, obj) out of GitHub

Build (Code::Blocks, Windows)
  Linker settings: freeglut_static, opengl32, glu32, winmm, gdi32
  Run from the project folder so the sound paths resolve.
