// City Street View

#include <windows.h>
#include <mmsystem.h>
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265358979f

// fixed numbers of the scene: street length, lane heights and the zebra crossing positions.
const float TILE = 500.0f;                   // street repeats every 500 units
const float SKYT = 300.0f;                   // far buildings repeat every 300 units
const float LANE_Y[2] = { -54.0f, -75.0f };   // wheel bottom of upper / lower lane
const float PASS_OFFSET = 7.0f;              // how far a car moves sideways to pass

struct Crossing { float s, e, stop; };       // zebra start, zebra end, stop line
const Crossing CROSS[2] =
{
    {  243.0f,  261.0f,  241.0f },            // A : toys shop
    {  -47.0f,  -29.0f,  -49.0f }             // B : opposite the grocery store
};

//  Global state
// variables that change while the program runs (signal, rain, night mode, my car ...).
int   winW = 1200, winH = 640;
int   lightState = 2;                         // 0 red, 1 yellow, 2 green
float rainLevel = 0.0f, rainTarget = 0.0f;
float cloudShift = 0.0f, timeT = 0.0f;
float camX = 40.0f;                           // camera x, follows my car
float playerCruise = 0.55f;                   // speed set with UP / DOWN
bool  playerGo = true;                        // SPACE / left click
bool  playerCollided = false;                 // true after my car hits another car
bool  nightMode = false;                      // N : day / night
int   pedMsgTimer = 0;
bool  lightsOn = false;                       // L : lights of buildings and shops
int   hornTimer = 0;                          // pauses engine loop briefly after horn
bool  enginePlaying = false;                  // tracks whether looping engine sound is active

void display();
void displayNight();

void playHornSound()
{
    PlaySoundA("sounds/city/cityview_horn.wav", NULL, SND_FILENAME | SND_ASYNC);
    hornTimer = 45;
}

void updateEngineSound(bool moving)
{
    if (hornTimer > 0)
    {
        hornTimer--;
        return;
    }

    if (moving && !enginePlaying)
    {
        PlaySoundA("sounds/city/cityview_engine.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
        enginePlaying = true;
    }
    else if (!moving && enginePlaying)
    {
        PlaySoundA(NULL, 0, 0);
        enginePlaying = false;
    }
}

//  Small helpers
//  small functions used everywhere: mixf, fmn, fmx, frand, wrap400, scol, rect, circle,
//       ellipseLoop, vgrad, text, textWidthU.
// mixf : mixes two numbers, t = 0 gives a, t = 1 gives b.
//        Used by: scol, sky colours, cloud colours, pedestrian path (pedPos).
float mixf(float a, float b, float t) { return a + (b - a) * t; }
// fmn / fmx : smaller / bigger of two numbers.
//            Used by: updateCars, specialKeys, drawPed.
float fmn(float a, float b) { return a < b ? a : b; }
float fmx(float a, float b) { return a > b ? a : b; }
// frand : random number between a and b (uses rand()). Used by: initRain, updateRain.
float frand(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }
// wrap400 : keeps a number between -200 and 200 so the clouds come back again. Used by: drawClouds.
float wrap400(float v) { v = fmodf(v + 200.0f, 400.0f); if (v < 0.0f) v += 400.0f; return v - 200.0f; }

// scol : sets the colour with glColor3f. Greyer in rain (rainLevel) and darker at night (nightMode).
//        Uses: mixf. Used by: nearly every draw function.
void scol(float r, float g, float b)          // colour, a bit grey in rain and darker at night
{
    float l = (r + g + b) / 3.0f;
    float k = rainLevel * 0.45f;
    float d = (1.0f - 0.22f * rainLevel) * (nightMode ? 0.52f : 1.0f);
    glColor3f(mixf(r, l, k) * d, mixf(g, l, k) * d, mixf(b, l, k) * d);
}

// rect : draws a filled rectangle with GL_QUADS (like sample_scenario.cpp).
//        Used by: buildings, shops, road, signals, vehicles, HUD.
void rect(float x1, float y1, float x2, float y2)
{
    glBegin(GL_QUADS);
    glVertex2f(x1, y1); glVertex2f(x2, y1);
    glVertex2f(x2, y2); glVertex2f(x1, y2);
    glEnd();
}

// circle : draws a filled circle with GL_TRIANGLE_FAN and cos / sin (like Filled_Circle.cpp).
//          Used by: drawWheel, drawCloud, drawSunOrMoon, drawPerson, drawSignal.
void circle(float cx, float cy, float r)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 40; i++)
    {
        float a = i * 2.0f * PI / 40.0f;
        glVertex2f(cx + r * cosf(a), cy + r * sinf(a));
    }
    glEnd();
}

// ellipseLoop : draws only the outline of an ellipse with GL_LINE_LOOP (like Empty_Circle.cpp).
//               Used by: drawRain (the ripples on the road).
void ellipseLoop(float cx, float cy, float rx, float ry)
{
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 24; i++)
    {
        float a = i * 2.0f * PI / 24.0f;
        glVertex2f(cx + rx * cosf(a), cy + ry * sinf(a));
    }
    glEnd();
}

// vgrad : rectangle that changes colour from bottom to top (gradient). Used by: renderScene (sky).
void vgrad(float x1, float y1, float x2, float y2,
           float br, float bg, float bb, float tr, float tg, float tb)
{
    glBegin(GL_QUADS);
    glColor3f(br, bg, bb); glVertex2f(x1, y1); glVertex2f(x2, y1);
    glColor3f(tr, tg, tb); glVertex2f(x2, y2); glVertex2f(x1, y2);
    glEnd();
}

// text : writes a string on the screen with glRasterPos2f + glutBitmapCharacter (like sample_text.cpp).
//        Used by: drawHUD, drawShop.
void text(float x, float y, const char* s, void* font = GLUT_BITMAP_HELVETICA_12)
{
    glRasterPos2f(x, y);
    for (; *s; s++) glutBitmapCharacter(font, *s);
}

// textWidthU : width of a string in scene units (glutBitmapWidth), used to centre text.
//              Used by: drawShop, drawHUD.
float textWidthU(const char* s, void* font)
{
    int w = 0;
    for (; *s; s++) w += glutBitmapWidth(font, *s);
    return w * 300.0f / (float)winW;
}

// Cars (x is the world position)
//  the vehicles part. Functions: nearestCrossing, crosswalkBusy.
// Car : all data of one vehicle (position, lane, size, speeds, color, brake light ...).
struct Car
{
    float x;
    int   lane;       // 0 = upper lane, 1 = lower lane
    float w;          // length of the vehicle
    float base;       // normal speed of the other cars
    float v;          // current speed
    int   type;       // 0 car, 1 bus, 2 car with luggage
    float r, g, b;
    bool  brk;        // brake light on
    bool  hold;       // waiting at a red light
    bool  isPlayer;
    float yOff;       // sideways shift while passing my car
};

const float MAXV = 50.0f / 60.0f;       // 50 km/h speed limit
const int NCARS = 4;                    // 2 cars and 2 buses
const int PLAYER = 3;
// cars : the 4 vehicles: purple car, red bus (upper lane), white bus, my red car (lower lane).
Car cars[NCARS] =
{
    //   x     lane  w     base   v      type  r      g      b      brk    hold   player yOff
    {  -85.0f, 0, 32.0f, 0.70f, 0.70f, 0, 0.55f, 0.28f, 0.62f, false, false, false, 0.0f },  // purple car
    {   10.0f, 0, 46.0f, 0.55f, 0.55f, 1, 0.78f, 0.18f, 0.18f, false, false, false, 0.0f },  // red bus
    {   85.0f, 1, 46.0f, 0.55f, 0.55f, 1, 0.90f, 0.92f, 0.95f, false, false, false, 0.0f },  // white bus
    {    0.0f, 1, 32.0f, 0.55f, 0.55f, 2, 0.75f, 0.12f, 0.15f, false, false, true,  0.0f }   // YOUR red car
};

// nearestCrossing : finds the next zebra crossing in front of a vehicle and where it must stop.
//                   Uses: CROSS table, TILE. Used by: updateCars.
void nearestCrossing(float x, float dir, float hw, float* stopOut, int* ctOut, float* lastEndOut)
{
    // look for the next zebra crossing in front of the vehicle
    float rearP = dir * x - hw;
    float best = 1e9f, last = -1e9f;
    int kb = (int)floorf(x / TILE);
    for (int k = kb - 2; k <= kb + 2; k++)
        for (int t = 0; t < 2; t++)
        {
            float sx = k * TILE + CROSS[t].s, ex = k * TILE + CROSS[t].e;
            float ps, pe, pst;
            if (dir > 0) { ps = sx;  pe = ex;  pst = k * TILE + CROSS[t].stop; }
            else         { ps = -ex; pe = -sx; pst = -(ex + 2.0f); }
            if (pe > rearP) { if (ps < best) { best = ps; *stopOut = pst; *ctOut = t; } }
            else if (pe > last) last = pe;
        }
    *lastEndOut = last;
}

// true if any vehicle is on crossing t
// crosswalkBusy : true if any vehicle is standing on zebra crossing t.
//                 Used by: updatePed (the person waits until the crossing is free).
bool crosswalkBusy(int t)
{
    for (int i = 0; i < NCARS; i++)
    {
        float hw = cars[i].w * 0.5f;
        int k0 = (int)floorf(cars[i].x / TILE);
        for (int k = k0 - 1; k <= k0 + 1; k++)
        {
            float s = k * TILE + CROSS[t].s - 1.0f, e = k * TILE + CROSS[t].e + 1.0f;
            if (cars[i].x + hw > s && cars[i].x - hw < e) return true;
        }
    }
    return false;
}

//  Pedestrians
//  the two people who cross the road. Functions: setPath, initPeds, pedPos, pedOnRoad,
//       pedRequest, updatePed.
// Ped : data of one pedestrian (walking path, distance walked, moving or waiting).
struct Ped
{
    float p[3][2];
    float entry, len, dist, target, phase;
    bool  moving, holding;
};
Ped peds[2];

// setPath : gives a pedestrian a path with 3 points and calculates its length. Used by: initPeds.
void setPath(Ped& q, float x0, float y0, float x1, float y1, float x2, float y2)
{
    q.p[0][0] = x0; q.p[0][1] = y0; q.p[1][0] = x1; q.p[1][1] = y1; q.p[2][0] = x2; q.p[2][1] = y2;
    q.entry = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
    q.len   = q.entry + sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
    q.dist = 0.0f; q.target = 0.0f; q.phase = 0.0f; q.moving = false; q.holding = false;
}

// initPeds : sets the path of both pedestrians (one for each crossing). Uses: setPath. Called by: init.
void initPeds()
{
    setPath(peds[0],  238.0f, -44.0f,  252.0f, -44.0f,  252.0f, -77.0f);
    setPath(peds[1],  -22.0f, -78.0f,  -38.0f, -78.0f,  -38.0f, -44.0f);
}

// pedPos : gives the x, y position of a pedestrian after walking distance d. Uses: mixf. Used by: drawPed.
void pedPos(const Ped& q, float d, float* x, float* y)
{
    if (d <= q.entry)
    {
        float t = (q.entry > 0.0f) ? d / q.entry : 0.0f;
        *x = mixf(q.p[0][0], q.p[1][0], t); *y = mixf(q.p[0][1], q.p[1][1], t);
    }
    else
    {
        float t = (d - q.entry) / (q.len - q.entry);
        *x = mixf(q.p[1][0], q.p[2][0], t); *y = mixf(q.p[1][1], q.p[2][1], t);
    }
}

// pedOnRoad : true if the pedestrian is already on the road. Used by: updateCars (vehicles wait).
bool pedOnRoad(int t) { return peds[t].moving && peds[t].dist > peds[t].entry + 0.01f; }

// pedRequest : C key / right mouse click. Starts the crossing, but only when the light is red
//              (otherwise it shows the message). Called by: keyboard, mouse.
void pedRequest()
{
    bool wrong = false;
    for (int t = 0; t < 2; t++)
    {
        if (peds[t].moving) continue;
        if (lightState != 0) { wrong = true; continue; }
        peds[t].target = (peds[t].dist < peds[t].len * 0.5f) ? peds[t].len : 0.0f;
        peds[t].moving = true;
    }
    if (wrong) pedMsgTimer = 150;
}

// updatePed : moves a pedestrian a little every frame and waits at the kerb if a vehicle is on
//             the crossing. Uses: crosswalkBusy. Called by: update.
void updatePed(int t)
{
    Ped& q = peds[t];
    q.holding = false;
    if (!q.moving) return;
    float dir  = (q.target > q.dist) ? 1.0f : -1.0f;
    float next = q.dist + dir * 0.25f;

    if (dir > 0 && q.dist <= q.entry + 0.001f && next > q.entry && crosswalkBusy(t))
    { q.dist = q.entry; q.holding = true; return; }
    if (dir < 0 && q.dist >= q.len - 0.001f && crosswalkBusy(t))
    { q.holding = true; return; }

    q.dist = next;
    if ((dir > 0 && q.dist >= q.target) || (dir < 0 && q.dist <= q.target))
    { q.dist = q.target; q.moving = false; }
    q.phase += 0.35f;
}

//  Car update + collision check
//  traffic logic part. Functions: tryTeleport, checkPlayerCollision, updateCars.
// move a vehicle to the other side of the screen if there is free space
// tryTeleport : puts a vehicle on the other side of the screen if there is free space.
//               Used by: updateCars.
bool tryTeleport(int i, float newX)
{
    for (int j = 0; j < NCARS; j++)
    {
        if (j == i || cars[j].lane != cars[i].lane) continue;
        if (fabsf(cars[j].x - newX) < (cars[i].w + cars[j].w) * 0.5f + 12.0f) return false;
    }
    cars[i].x = newX;
    return true;
}

// true if my car touches another vehicle in the same lane
// checkPlayerCollision : true if my car touches another vehicle in the same lane
//                        (idea from sample_collision.cpp). Used by: updateCars.
bool checkPlayerCollision()
{
    const Car& pl = cars[PLAYER];
    float plHw = pl.w * 0.5f;
    for (int j = 0; j < NCARS; j++)
    {
        if (j == PLAYER || cars[j].lane != pl.lane) continue;
        if (fabsf(cars[j].yOff - pl.yOff) > 4.0f) continue;       // a car passing on the outer side is not a hit
        float jHw = cars[j].w * 0.5f;
        if (fabsf(cars[j].x - pl.x) < (plHw + jHw) * 0.90f) return true;
    }
    return false;
}

// updateCars : the traffic logic, runs every frame for every vehicle:
//   traffic light + stop line, zebra crossing, pedestrian, distance to the vehicle in front,
//   passing my car, speed change, moving, and the collision check.
//   Uses: nearestCrossing, pedOnRoad, fmn, fmx, tryTeleport, checkPlayerCollision. Called by: update.
void updateCars()
{
    bool pedBlock[2] = { pedOnRoad(0), pedOnRoad(1) };
    bool red = (lightState == 0);
    if (!red) for (int i = 0; i < NCARS; i++) cars[i].hold = false;

    for (int i = 0; i < NCARS; i++)
    {
        Car& c = cars[i];
        float dir = (c.lane == 0) ? -1.0f : 1.0f;
        float hw = c.w * 0.5f;
        float p = dir * c.x;
        float front = p + hw, rear = p - hw;

        float stopL = 0.0f, lastEnd = -1e9f; int ct = 0;
        nearestCrossing(c.x, dir, hw, &stopL, &ct, &lastEnd);

        // speed the vehicle wants to drive
        float base = c.isPlayer ? ((playerGo && !playerCollided) ? playerCruise : 0.0f) : c.base;
        float target = base;
        // yellow light: slow down
        if (lightState == 1) target = base * 0.4f;

        if (front <= stopL + 0.05f)
        {
            float d = stopL - front;
            if (red)
            {
                bool keepMoving = (rear - lastEnd < 60.0f) && !(c.isPlayer && (!playerGo || playerCollided));
                if (c.hold) target = 0.0f;
                else if (d > 25.0f) target = keepMoving ? fmx(base * 0.5f, 0.25f) : 0.0f;
                else { target = fmn(target, d * 0.08f); if (d < 0.25f) target = 0.0f; }
                if (c.v < 0.003f && target < 0.003f) c.hold = true;
            }
            else if (pedBlock[ct])
            {
                target = fmn(target, d * 0.08f);
                if (d < 0.25f) target = 0.0f;
            }
        }
        else if (red) target = fmx(base * 0.5f, 0.25f);
        else if (c.isPlayer && (!playerGo || playerCollided)) target = 0.25f;

        // the other vehicles drive around my car when it is slower
        bool passing = false;
        if (!c.isPlayer && c.lane == 1)
        {
            const Car& pl = cars[PLAYER];
            float dx = pl.x - c.x;
            float sh = (c.w + pl.w) * 0.5f;
            bool cond = (dx > -(sh + 12.0f)) && (dx < sh + 45.0f) && (c.base > pl.v + 0.02f);
            passing = cond && (!red || c.yOff > 0.5f);
        }
        float yT = passing ? PASS_OFFSET : 0.0f;
        float dy = yT - c.yOff;
        if (dy >  0.5f) dy =  0.5f;
        if (dy < -0.5f) dy = -0.5f;
        c.yOff += dy;

        // keep a distance to the vehicle in front
        float minGap = 1e9f;
        for (int j = 0; j < NCARS; j++)
        {
            if (j == i || cars[j].lane != c.lane) continue;
            if (passing && j == PLAYER) continue;
            if (c.isPlayer && cars[j].yOff > 1.0f) continue;
            float pj = dir * cars[j].x;
            if (pj <= p) continue;
            float gap = (pj - cars[j].w * 0.5f) - front;
            if (gap < minGap) minGap = gap;
        }
        if (minGap < 1e8f)
        {
            float lim = (minGap - 6.0f) * 0.08f;
            if (lim < 0.0f) lim = 0.0f;
            if (lim < target) target = lim;
        }

        if (c.isPlayer && playerCollided) target = 0.0f;

        c.brk = (target < c.v - 0.0005f) || (c.v < 0.003f) || (c.isPlayer && playerCollided);
        if (target < c.v) { c.v -= 0.10f;  if (c.v < target) c.v = target; }
        else              { c.v += 0.015f; if (c.v > target) c.v = target; }
        if (c.v < 0.003f && target < 0.003f) c.v = 0.0f;

        // move the vehicle
        c.x += dir * c.v;

        if (!c.isPlayer)
        {
            if (c.x - hw > camX + 230.0f)      tryTeleport(i, c.x - 460.0f);
            else if (c.x + hw < camX - 230.0f) tryTeleport(i, c.x + 460.0f);
        }
    }

    // stop my car when it hits another vehicle
    if (checkPlayerCollision())
    {
        playerCollided = true;
        playerGo = false;
        cars[PLAYER].v = 0.0f;
    }
}

//  Wheel rotation using glRotatef (rotation_2.cpp concept)
//  drawing the vehicles part. Functions: drawWheel, drawVehicle.
// drawWheel : tyre (2 circles) + 2 spokes that are turned with glPushMatrix, glTranslatef and glRotatef
//             (like rotation.cpp). Uses: circle, scol. Used by: drawVehicle.
void drawWheel(float cx, float cy, float ang)
{
    scol(0.08f, 0.08f, 0.08f); circle(cx, cy, 3.1f);
    scol(0.70f, 0.70f, 0.72f); circle(cx, cy, 1.9f);
    glLineWidth(1.0f);
    scol(0.25f, 0.25f, 0.25f);

    glPushMatrix();
    glTranslatef(cx, cy, 0.0f);
    // ang is in radians but glRotatef needs degrees
    glRotatef(ang * 180.0f / PI, 0.0f, 0.0f, 1.0f);
    glBegin(GL_LINES);
    glVertex2f(-1.9f, 0.0f); glVertex2f(1.9f, 0.0f);
    glVertex2f(0.0f, -1.9f); glVertex2f(0.0f, 1.9f);
    glEnd();
    glPopMatrix();
}

// drawVehicle : draws one car or bus: body with rect / GL_QUADS, windows, lights, headlight beam
//               (GL_TRIANGLES). glTranslatef moves it to its place, glScalef(dir, 1, 1) turns the
//               upper lane vehicles to the left (like scaling.cpp).
//               Uses: rect, circle, drawWheel, scol, fmx. Called by: renderScene.
void drawVehicle(const Car& c)
{
    float hw = c.w * 0.5f;
    float dir = (c.lane == 0) ? -1.0f : 1.0f;
    glPushMatrix();
    glTranslatef(c.x, LANE_Y[c.lane] + c.yOff, 0.0f);
    glScalef(dir, 1.0f, 1.0f);

    if (rainLevel > 0.05f || nightMode)
    {
        float beamAlpha = fmx(0.38f * rainLevel, nightMode ? 0.30f : 0.0f);
        glBegin(GL_TRIANGLES);
        glColor4f(1.0f, 0.95f, 0.6f, beamAlpha); glVertex2f(hw - 1.0f, 5.0f);
        glColor4f(1.0f, 0.95f, 0.6f, 0.0f);      glVertex2f(hw + 30.0f, 0.5f);
        glVertex2f(hw + 30.0f, 10.0f);
        glEnd();
    }

    float wheelX;
    if (c.type == 1)
    {
        scol(c.r, c.g, c.b);            rect(-hw, 2.0f, hw, 13.5f);
        scol(0.95f, 0.95f, 0.95f);      rect(-hw, 5.2f, hw, 6.0f);
        scol(c.r * 0.6f, c.g * 0.6f, c.b * 0.6f); rect(-hw, 13.5f, hw, 14.2f);
        scol(0.62f, 0.80f, 0.95f);
        for (float wx = -hw + 3.0f; wx + 4.5f < hw - 2.0f; wx += 6.5f) rect(wx, 8.0f, wx + 4.5f, 12.0f);
        wheelX = hw * 0.58f;
    }
    else
    {
        scol(c.r, c.g, c.b);
        rect(-hw, 2.5f, hw, 7.5f);
        glBegin(GL_QUADS);
        glVertex2f(-hw * 0.55f, 7.5f);  glVertex2f(hw * 0.50f, 7.5f);
        glVertex2f( hw * 0.30f, 12.0f); glVertex2f(-hw * 0.38f, 12.0f);
        glEnd();
        scol(0.62f, 0.80f, 0.95f);
        glBegin(GL_QUADS);
        glVertex2f(-hw * 0.48f, 7.9f);  glVertex2f(hw * 0.42f, 7.9f);
        glVertex2f( hw * 0.26f, 11.4f); glVertex2f(-hw * 0.33f, 11.4f);
        glEnd();
        scol(c.r, c.g, c.b);
        rect(-hw * 0.03f, 7.9f, hw * 0.03f, 11.4f);
        if (c.type == 2)
        {
            scol(0.55f, 0.35f, 0.15f); rect(-hw * 0.35f, 12.0f, hw * 0.05f, 15.0f);
            scol(0.90f, 0.65f, 0.15f); rect(hw * 0.10f, 12.0f, hw * 0.30f, 14.0f);
        }
        wheelX = hw * 0.55f;
    }

    float ang = -(dir * c.x) / 3.1f;
    drawWheel(-wheelX, 3.0f, ang);
    drawWheel( wheelX, 3.0f, ang);

    glColor3f(1.0f, 0.95f, 0.6f);  rect(hw - 1.4f, 4.2f, hw, 6.2f);
    if (c.brk) glColor3f(1.0f, 0.10f, 0.10f); else glColor3f(0.55f, 0.08f, 0.08f);
    rect(-hw, 4.2f, -hw + 1.2f, 6.2f);
    glPopMatrix();
}

//  Pedestrian drawing
// Part: drawing the people. Functions: drawPerson, drawPed.
// drawPerson : draws a person (legs, shirt, arms, head, umbrella when it rains) and swings the legs
//              while walking. Uses: glTranslatef, glScalef, rect, circle, scol. Used by: drawPed.
void drawPerson(float x, float y, float sc, float phase, bool walking)
{
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(sc, sc, 1.0f);
    float sw = walking ? sinf(phase) * 2.0f : 0.0f;

    glLineWidth(3.0f);
    scol(0.15f, 0.18f, 0.40f);
    glBegin(GL_LINES);
    glVertex2f(-1.0f, 6.5f); glVertex2f(-1.0f + sw, 0.0f);
    glVertex2f( 1.0f, 6.5f); glVertex2f( 1.0f - sw, 0.0f);
    glEnd();
    scol(0.90f, 0.30f, 0.20f);
    rect(-2.4f, 6.0f, 2.4f, 12.5f);
    glLineWidth(2.5f);
    scol(0.95f, 0.75f, 0.60f);
    glBegin(GL_LINES);
    glVertex2f(-2.4f, 12.0f); glVertex2f(-3.0f - sw * 0.5f, 7.5f);
    glVertex2f( 2.4f, 12.0f); glVertex2f( 3.0f + sw * 0.5f, 7.5f);
    glEnd();
    scol(0.20f, 0.12f, 0.08f); circle(0.0f, 14.6f, 2.2f);
    scol(0.95f, 0.75f, 0.60f); circle(0.0f, 14.0f, 1.9f);

    if (rainLevel > 0.4f)
    {
        glLineWidth(1.5f);
        glColor3f(0.2f, 0.2f, 0.2f);
        glBegin(GL_LINES); glVertex2f(3.0f, 7.5f); glVertex2f(3.0f, 19.0f); glEnd();
        glBegin(GL_TRIANGLE_FAN);
        glColor3f(0.85f, 0.15f, 0.20f);
        glVertex2f(3.0f, 19.0f);
        for (int i = 0; i <= 20; i++)
        {
            float a = PI * i / 20.0f;
            glVertex2f(3.0f + 7.0f * cosf(a), 19.0f + 4.5f * sinf(a));
        }
        glEnd();
    }
    glLineWidth(1.0f);
    glPopMatrix();
}

// drawPed : draws pedestrian t at its place on the path, a bit bigger when closer to the viewer.
//           Uses: pedPos, drawPerson, fmn, fmx. Called by: renderScene.
void drawPed(int t)
{
    const Ped& q = peds[t];
    float x, y;
    pedPos(q, q.dist, &x, &y);
    float k = fmn(1.0f, fmx(0.0f, (-44.0f - y) / 33.0f));
    drawPerson(x, y, 0.75f + 0.20f * k, q.phase, q.moving && !q.holding);
}

//  Traffic light
// Part: the two traffic lights. Function: drawSignal.
// drawSignal : draws a traffic light (pole, box, 3 lights). The active light glows.
//              Uses: rect, circle, lightState. Called by: renderScene (signal A and signal B).
void drawSignal(float x, float poleBottom, float boxBottom)
{
    scol(0.12f, 0.12f, 0.12f); rect(x - 0.6f, poleBottom, x + 0.6f, boxBottom + 0.5f);
    scol(0.08f, 0.08f, 0.08f); rect(x - 2.8f, boxBottom, x + 2.8f, boxBottom + 12.0f);

    float ys[3]     = { boxBottom + 9.2f, boxBottom + 6.0f, boxBottom + 2.8f };
    float lit[3][3] = { {1.0f, 0.15f, 0.15f}, {1.0f, 0.85f, 0.10f}, {0.15f, 1.0f, 0.25f} };
    for (int i = 0; i < 3; i++)
    {
        if (lightState == i)
        {
            glColor4f(lit[i][0], lit[i][1], lit[i][2], 0.30f);
            circle(x, ys[i], 3.6f);
            glColor3f(lit[i][0], lit[i][1], lit[i][2]);
        }
        else glColor3f(lit[i][0] * 0.25f, lit[i][1] * 0.25f, lit[i][2] * 0.25f);
        circle(x, ys[i], 1.4f);
    }
}

// Buildings, shops, sky
// Part: buildings, shops and everything in the sky.
//       Functions: drawBuilding, drawShop, drawCloud, drawClouds, drawSunOrMoon, drawBirds.
// Bld : data of one building (position, height, colour, number of window columns).
struct Bld { float x1, x2, top, r, g, b; int cols; };
const int NBLD = 12;
// blds : the 12 front buildings of one street block.
Bld blds[NBLD] =
{
    { -145.0f, -111.0f, 40.0f, 0.63f, 0.42f, 0.30f, 4 },
    {  -98.0f,  -69.0f, 19.0f, 0.68f, 0.47f, 0.34f, 3 },
    {  -55.0f,  -23.0f, 20.0f, 0.29f, 0.32f, 0.55f, 4 },
    {  -11.0f,   22.0f, 28.0f, 0.43f, 0.56f, 0.56f, 4 },
    {   40.0f,   72.0f, 26.0f, 0.55f, 0.38f, 0.50f, 4 },
    {   78.0f,  110.0f, 34.0f, 0.72f, 0.55f, 0.35f, 4 },
    {  116.0f,  148.0f, 22.0f, 0.35f, 0.50f, 0.40f, 4 },
    {  154.0f,  186.0f, 30.0f, 0.60f, 0.35f, 0.35f, 4 },
    {  192.0f,  224.0f, 18.0f, 0.45f, 0.45f, 0.60f, 3 },
    {  236.0f,  265.0f, 31.0f, 0.66f, 0.43f, 0.30f, 4 },
    {  280.0f,  310.0f, 24.0f, 0.66f, 0.43f, 0.30f, 4 },
    {  322.0f,  350.0f, 15.0f, 0.80f, 0.68f, 0.46f, 3 }
};

// drawBuilding : draws a building with roof edge and rows of windows. Windows glow when the lights
//                are on or at night. Uses: rect, scol. Called by: renderScene.
void drawBuilding(const Bld& b)
{
    scol(b.r, b.g, b.b);
    rect(b.x1, -40.0f, b.x2, b.top);
    scol(b.r * 0.55f, b.g * 0.55f, b.b * 0.55f);
    rect(b.x1 - 1.0f, b.top, b.x2 + 1.0f, b.top + 1.7f);

    float w = b.x2 - b.x1, m = w * 0.14f;
    float pitch = (w - 2.0f * m) / b.cols, ww = pitch * 0.55f;
    int row = 0;
    for (float y = -17.0f; y + 4.5f < b.top - 3.0f; y += 8.2f, row++)
        for (int i = 0; i < b.cols; i++)
        {
            float wx = b.x1 + m + i * pitch + (pitch - ww) * 0.5f;
            bool lit = (lightsOn || nightMode);// && (abs((int)b.x1 * 7 + row * 5 + i * 3) % 4 != 0);
            if (lit)
            {
                glColor4f(1.0f, 0.85f, 0.40f, 0.25f);
                rect(wx - 0.7f, y - 0.7f, wx + ww + 0.7f, y + 5.2f);
                glColor3f(1.0f, 0.88f, 0.45f);
            }
            else scol(0.62f, 0.80f, 0.95f);
            rect(wx, y, wx + ww, y + 4.5f);
        }
}

// Shop : data of one shop (position, awning colours, sign colour, name).
struct Shop { float x1, x2; float a1[3]; float a2[3]; float sign[3]; float txt[3]; const char* name; };
const int NSHOP = 15;
// shops : the 15 shops under the buildings.
Shop shops[NSHOP] =
{
    { -143.0f, -113.0f, {0.25f,0.45f,0.75f}, {1.0f,1.0f,1.0f}, {0.50f,0.15f,0.20f}, {1.0f,1.0f,1.0f}, "CAFE"    },
    {  -97.0f,  -71.0f, {0.80f,0.20f,0.20f}, {1.0f,1.0f,1.0f}, {0.80f,0.42f,0.20f}, {1.0f,1.0f,1.0f}, "BAKERY"  },
    {  -70.0f,  -54.0f, {0.55f,0.35f,0.20f}, {1.0f,1.0f,1.0f}, {0.45f,0.30f,0.20f}, {1.0f,1.0f,1.0f}, "COFFEE"  },
    {  -52.0f,  -25.0f, {0.85f,0.25f,0.20f}, {1.0f,1.0f,1.0f}, {0.10f,0.50f,0.35f}, {1.0f,1.0f,1.0f}, "GROCERY" },
    {   -9.0f,   20.0f, {0.15f,0.55f,0.55f}, {0.2f,0.65f,0.30f}, {0.35f,0.25f,0.22f}, {1.0f,1.0f,1.0f}, "BOOKSHOP"},
    {   22.0f,   36.0f, {0.85f,0.25f,0.20f}, {1.0f,1.0f,1.0f}, {0.90f,0.90f,0.90f}, {0.5f,0.2f,0.2f},   ""       },
    {   42.0f,   70.0f, {0.20f,0.60f,0.45f}, {1.0f,1.0f,1.0f}, {0.15f,0.50f,0.40f}, {1.0f,1.0f,1.0f}, "PHARMACY"},
    {   80.0f,  108.0f, {0.30f,0.30f,0.75f}, {0.95f,0.80f,0.25f}, {0.25f,0.25f,0.55f}, {1.0f,1.0f,1.0f}, "SHOES"  },
    {  118.0f,  146.0f, {0.85f,0.20f,0.15f}, {0.15f,0.60f,0.25f}, {0.80f,0.20f,0.15f}, {1.0f,1.0f,0.9f}, "PIZZA"  },
    {  156.0f,  184.0f, {0.15f,0.15f,0.15f}, {0.90f,0.90f,0.90f}, {0.20f,0.20f,0.25f}, {1.0f,1.0f,1.0f}, "BARBER" },
    {  194.0f,  222.0f, {0.95f,0.55f,0.15f}, {1.0f,1.0f,1.0f}, {0.60f,0.35f,0.15f}, {1.0f,1.0f,1.0f}, "MARKET"  },
    {  238.0f,  263.0f, {0.95f,0.60f,0.15f}, {0.2f,0.65f,0.30f}, {0.90f,0.70f,0.20f}, {0.30f,0.15f,0.05f}, "TOYS"   },
    {  265.0f,  282.0f, {0.20f,0.55f,0.30f}, {0.90f,0.45f,0.60f}, {0.15f,0.35f,0.20f}, {1.0f,1.0f,1.0f}, "FLOWERS" },
    {  283.0f,  307.0f, {0.85f,0.20f,0.20f}, {1.0f,1.0f,1.0f}, {0.85f,0.25f,0.20f}, {1.0f,0.95f,0.7f},  "GIFTS"   },
    {  324.0f,  349.0f, {0.85f,0.15f,0.20f}, {1.0f,1.0f,1.0f}, {0.95f,0.95f,0.95f}, {0.8f,0.1f,0.15f},  "Diner"   }
};

// drawShop : draws a shop: wall, windows, door, striped awning and the name sign.
//            Uses: rect, text, textWidthU, scol. Called by: renderScene.
void drawShop(const Shop& s)
{
    float w = s.x2 - s.x1;
    scol(0.88f, 0.84f, 0.76f); rect(s.x1, -40.0f, s.x2, -26.0f);
    if (lightsOn || nightMode)
    {
        glColor4f(1.0f, 0.85f, 0.40f, 0.25f);
        rect(s.x1 + w * 0.08f - 0.8f, -39.3f, s.x1 + w * 0.42f + 0.8f, -29.7f);
        rect(s.x1 + w * 0.58f - 0.8f, -39.3f, s.x1 + w * 0.92f + 0.8f, -29.7f);
        glColor3f(1.0f, 0.90f, 0.50f);
    }
    else scol(0.55f, 0.76f, 0.90f);
    rect(s.x1 + w * 0.08f, -38.5f, s.x1 + w * 0.42f, -30.5f);
    rect(s.x1 + w * 0.58f, -38.5f, s.x1 + w * 0.92f, -30.5f);
    scol(0.45f, 0.27f, 0.17f); rect(s.x1 + w * 0.44f, -40.0f, s.x1 + w * 0.56f, -31.0f);

    int n = (int)(w / 3.0f); if (n < 4) n = 4; if (n % 2) n++;
    float sw = w / n;
    for (int i = 0; i < n; i++)
    {
        if (i % 2 == 0) scol(s.a1[0], s.a1[1], s.a1[2]); else scol(s.a2[0], s.a2[1], s.a2[2]);
        rect(s.x1 + i * sw, -31.0f, s.x1 + (i + 1) * sw, -26.0f);
    }

    if (s.name[0])
    {
        void* f = GLUT_BITMAP_HELVETICA_10;
        float tw = textWidthU(s.name, f);
        float bw = tw + 2.0f; if (bw > w) bw = w;
        float cx = (s.x1 + s.x2) * 0.5f;
        scol(s.sign[0], s.sign[1], s.sign[2]);
        rect(cx - bw * 0.5f, -26.0f, cx + bw * 0.5f, -21.5f);
        glColor3f(s.txt[0], s.txt[1], s.txt[2]);
        text(cx - tw * 0.5f, -25.2f, s.name, f);
    }
}

// skyline : x1, x2 and height of the 11 far gray buildings (drawn in renderScene).
float skyline[11][3] =
{
    {-109,-95,41}, {-93,-79,28}, {-66,-55,25}, {-45,-33,37}, {-20,-10,6},
    {17,29,41}, {24,36,28}, {65,76,36}, {70,80,11}, {108,114,28}, {132,143,25}
};
// drawCloud : one cloud made of 4 circles and a rectangle. Uses: circle, rect, mixf. Used by: drawClouds.
void drawCloud(float cx, float cy, float s)
{
    float c = nightMode ? mixf(0.18f, 0.12f, rainLevel) : mixf(1.0f, 0.36f, rainLevel);
    glColor3f(c, c, nightMode ? mixf(0.28f, 0.16f, rainLevel) : mixf(1.0f, 0.40f, rainLevel));
    circle(cx - 12.0f * s, cy - 2.0f * s, 8.0f * s);
    circle(cx -  2.0f * s, cy + 3.0f * s, 11.0f * s);
    circle(cx + 10.0f * s, cy + 1.0f * s, 9.0f * s);
    circle(cx + 19.0f * s, cy - 3.0f * s, 6.0f * s);
    rect(cx - 12.0f * s, cy - 9.0f * s, cx + 19.0f * s, cy - 2.0f * s);
}
// drawClouds : draws all clouds, they move slowly (cloudShift) and fly in when the rain starts.
//              Uses: drawCloud, wrap400. Called by: renderScene.
void drawClouds()
{
    float cl[5][3] = { {-137,55,0.6f}, {-72,45,0.95f}, {-14,45,0.9f}, {94,50,0.8f}, {152,40,0.55f} };
    for (int i = 0; i < 5; i++)
        drawCloud(wrap400(cl[i][0] + cloudShift - camX * 0.15f), cl[i][1], cl[i][2]);

    float ex[4][4] = { {-110,63,0.9f,-1}, {30,64,1.0f,1}, {120,66,0.9f,1}, {-40,66,0.8f,-1} };
    for (int i = 0; i < 4; i++)
    {
        float cx = wrap400(ex[i][0] + cloudShift * 0.5f - camX * 0.15f) + (1.0f - rainLevel) * ex[i][3] * 260.0f;
        drawCloud(cx, ex[i][1], ex[i][2]);
    }
}
// drawSunOrMoon : sun with glow by day, small moon at night, hidden when it rains.
//                Uses: circle, GL_TRIANGLE_FAN. Called by: renderScene.
void drawSunOrMoon()
{
    float a = 1.0f - rainLevel;
    if (a < 0.01f) return;
    if (nightMode)
    {
        glColor4f(0.95f, 0.96f, 0.82f, 0.9f * a);
        circle(80.0f, 52.0f, 5.5f);
    }
    else
    {
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(1.0f, 1.0f, 0.9f, 0.55f * a); glVertex2f(80.0f, 50.0f);
        glColor4f(1.0f, 1.0f, 0.9f, 0.0f);
        for (int i = 0; i <= 40; i++)
        {
            float t = i * 2.0f * PI / 40.0f;
            glVertex2f(80.0f + 30.0f * cosf(t), 50.0f + 30.0f * sinf(t));
        }
        glEnd();
        glColor4f(1.0f, 0.86f, 0.42f, a);
        circle(80.0f, 50.0f, 7.0f);
    }
}

float birdX[5] = { -78.0f, -89.0f, -12.0f, 60.0f, 125.0f };
float birdY[5] = {  57.0f,  35.0f,  30.0f, 52.0f,  59.0f };

// drawBirds : 5 birds (GL_LINE_STRIP) that flap their wings, only by day without rain.
//             Called by: renderScene.
void drawBirds()
{
    if (nightMode) return;
    float a = 1.0f - rainLevel;
    if (a < 0.02f) return;
    glLineWidth(2.0f);
    glColor4f(0.15f, 0.15f, 0.20f, a);
    for (int i = 0; i < 5; i++)
    {
        float f = sinf(timeT * 0.25f + i) * 2.0f;
        glBegin(GL_LINE_STRIP);
        glVertex2f(birdX[i] - 4.0f, birdY[i] + f);
        glVertex2f(birdX[i],        birdY[i]);
        glVertex2f(birdX[i] + 4.0f, birdY[i] + f);
        glEnd();
    }
    glLineWidth(1.0f);
}
// Road
// Part: road and sidewalk. Functions: drawGround, drawTileRoad.
// drawGround : sidewalk, kerb, asphalt and the double yellow line. Uses: rect, scol. Called by: renderScene.
void drawGround()
{
    float x1 = camX - 170.0f, x2 = camX + 170.0f;
    scol(0.52f, 0.53f, 0.56f); rect(x1, -46.0f, x2, -40.0f);
    scol(0.75f, 0.75f, 0.75f); rect(x1, -46.4f, x2, -46.0f);
    scol(0.17f, 0.18f, 0.19f); rect(x1, -77.0f, x2, -46.4f);
    scol(0.62f, 0.63f, 0.65f); rect(x1, -80.0f, x2, -77.0f);
    scol(0.85f, 0.70f, 0.15f);
    rect(x1, -56.3f, x2, -55.8f);
    rect(x1, -57.2f, x2, -56.7f);
    scol(0.85f, 0.85f, 0.85f); rect(x1, -77.0f, x2, -76.5f);
}

// drawTileRoad : lane dashes, zebra crossings and stop lines of one street block.
//                Uses: rect, CROSS table. Called by: renderScene.
void drawTileRoad()
{
    scol(0.85f, 0.85f, 0.85f);
    for (int i = 0; i < 25; i++) rect(-150.0f + i * 20.0f, -66.3f, -140.0f + i * 20.0f, -65.7f);

    for (int t = 0; t < 2; t++)
    {
        scol(0.92f, 0.92f, 0.92f);
        for (float y = -47.5f; y > -76.0f; y -= 3.4f) rect(CROSS[t].s + 1.0f, y - 1.9f, CROSS[t].e - 1.0f, y);
        rect(CROSS[t].stop + 0.3f, -76.0f, CROSS[t].stop + 1.3f, -57.2f);
        rect(CROSS[t].e + 0.7f, -55.5f, CROSS[t].e + 1.7f, -46.8f);
    }
}

//  Rain
// Part: rain drops and ripples. Functions: initRain, updateRain, drawRain.
#define NDROPS 280
float dropX[NDROPS], dropY[NDROPS], dropSp[NDROPS], dropEnd[NDROPS];

struct Ripple { float x, y, age; };
Ripple ripples[50];
int ripIdx = 0;

// initRain : gives every drop a random start position and speed. Uses: frand. Called by: init.
void initRain()
{
    for (int i = 0; i < NDROPS; i++)
    {
        dropX[i] = frand(-140.0f, 200.0f);
        dropY[i] = frand(-60.0f, 90.0f);
        dropSp[i] = frand(1.6f, 2.8f);
        dropEnd[i] = frand(-79.0f, -30.0f);
    }
    for (int i = 0; i < 50; i++) ripples[i].age = 2.0f;
}

// updateRain : moves the drops down, makes a ripple when a drop hits the road and starts the drop
//              again at the top. Uses: frand. Called by: update.
void updateRain()
{
    if (rainLevel < 0.01f) return;
    for (int i = 0; i < NDROPS; i++)
    {
        dropY[i] -= dropSp[i];
        dropX[i] -= dropSp[i] * 0.25f;
        if (dropY[i] < dropEnd[i])
        {
            if (dropEnd[i] < -47.5f && dropEnd[i] > -76.0f && dropX[i] > -150.0f && dropX[i] < 150.0f)
            {
                ripples[ripIdx].x = dropX[i]; ripples[ripIdx].y = dropEnd[i]; ripples[ripIdx].age = 0.0f;
                ripIdx = (ripIdx + 1) % 50;
            }
            dropY[i] = frand(80.0f, 95.0f);
            dropX[i] = frand(-140.0f, 200.0f);
            dropSp[i] = frand(1.6f, 2.8f);
            dropEnd[i] = frand(-79.0f, -30.0f);
        }
    }
    for (int i = 0; i < 50; i++) if (ripples[i].age < 1.0f) ripples[i].age += 0.04f;
}

// drawRain : draws the drops (GL_LINES) and the ripples. Uses: ellipseLoop. Called by: renderScene.
void drawRain()
{
    if (rainLevel < 0.02f) return;
    glLineWidth(1.0f);
    glColor4f(0.80f, 0.86f, 0.95f, 0.55f * rainLevel);
    glBegin(GL_LINES);
    for (int i = 0; i < NDROPS; i++)
    {
        glVertex2f(dropX[i], dropY[i]);
        glVertex2f(dropX[i] + 1.2f, dropY[i] + 4.8f);
    }
    glEnd();
    for (int i = 0; i < 50; i++)
        if (ripples[i].age < 1.0f)
        {
            float rx = 0.8f + ripples[i].age * 3.2f;
            glColor4f(0.80f, 0.85f, 0.90f, (1.0f - ripples[i].age) * 0.7f * rainLevel);
            ellipseLoop(ripples[i].x, ripples[i].y, rx, rx * 0.35f);
        }
}

//  HUD
// Part: the text on top of the screen. Function: drawHUD.
// drawHUD : the text at the top: key list, signal, rain, lights, mode and speed of my car,
//           and the messages (wait for red). Uses: rect, text, textWidthU, sprintf.
void drawHUD()
{
    const char* names[3] = { "RED", "YELLOW", "GREEN" };
    glColor4f(0.0f, 0.0f, 0.0f, 0.5f);
    rect(-150, 62, 150, 80);
    glColor3f(1, 1, 1);
    text(-148, 76.0f, "[UP/DOWN] speed  [SPACE/LClick] stop/go  [N] day/night  [H] reset crash  [ESC] quit");
    text(-148, 71.2f, "[Q] RED  [W] YELLOW  [E] GREEN   [C / RClick] cross road   [R] rain   [L] lights");
    char buf[180];
    sprintf(buf, "Mode: %s  Signal: %s  Rain: %s  Lights: %s  Your car: %d km/h%s",
            nightMode ? "NIGHT" : "DAY", names[lightState],
            rainTarget > 0.5f ? "ON" : "OFF", (lightsOn || nightMode) ? "ON" : "OFF",
            (int)(cars[PLAYER].v * 60.0f + 0.5f),
            playerCollided ? "  (COLLISION - press H)" :
            (cars[PLAYER].hold ? "  (waiting at red light)" : (playerGo ? "" : "  (stopped)")));
    text(-148, 66.4f, buf);

    if (pedMsgTimer > 0)
    {
        const char* m = "Wait for the RED light to cross!";
        glColor3f(1.0f, 0.90f, 0.30f);
        text(-textWidthU(m, GLUT_BITMAP_HELVETICA_12) * 0.5f, 56.0f, m);
    }
}

// Display functions (switched via glutDisplayFunc)
// Part: the display functions. Functions: renderScene, display, displayNight.
// renderScene : draws the whole picture, the parameter says day or night. The steps are numbered inside.
//               Called by: display, displayNight.
void renderScene(bool night)
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    // 1. sky: colours for day or night, then the sky gradient (vgrad) and the sun or moon
    float st[3], sb[3];
    if (night)
    {
        st[0] = mixf(0.05f, 0.03f, rainLevel); st[1] = mixf(0.08f, 0.04f, rainLevel); st[2] = mixf(0.18f, 0.09f, rainLevel);
        sb[0] = mixf(0.14f, 0.08f, rainLevel); sb[1] = mixf(0.19f, 0.11f, rainLevel); sb[2] = mixf(0.32f, 0.16f, rainLevel);
    }
    else
    {
        st[0] = mixf(0.30f, 0.20f, rainLevel); st[1] = mixf(0.48f, 0.23f, rainLevel); st[2] = mixf(0.74f, 0.28f, rainLevel);
        sb[0] = mixf(0.58f, 0.46f, rainLevel); sb[1] = mixf(0.72f, 0.49f, rainLevel); sb[2] = mixf(0.89f, 0.55f, rainLevel);
    }
    vgrad(-150, -40, 150, 80, sb[0], sb[1], sb[2], st[0], st[1], st[2]);
    drawSunOrMoon();

    // 2. horizon band (lighter part of the sky near the buildings) and the birds
    float hz[3];
    if (night)
    {
        hz[0] = mixf(0.12f, 0.07f, rainLevel); hz[1] = mixf(0.14f, 0.08f, rainLevel); hz[2] = mixf(0.22f, 0.12f, rainLevel);
    }
    else
    {
        hz[0] = mixf(0.58f, 0.40f, rainLevel); hz[1] = mixf(0.62f, 0.43f, rainLevel); hz[2] = mixf(0.68f, 0.48f, rainLevel);
    }
    vgrad(-150, -40, 150, 14, hz[0], hz[1], hz[2],
          mixf(sb[0], st[0], 0.45f), mixf(sb[1], st[1], 0.45f), mixf(sb[2], st[2], 0.45f));
    drawBirds();

    // 3. far gray buildings from the skyline array, moved with glTranslatef at half the camera speed
    // far buildings move at half speed
    float eff = camX * 0.5f;
    int ks = (int)floorf(eff / SKYT);
    glPushMatrix();
    glTranslatef(-eff, 0.0f, 0.0f);
    for (int k = ks - 1; k <= ks + 1; k++)
        for (int i = 0; i < 11; i++)
        {
            scol(0.50f, 0.60f, 0.76f);
            rect(k * SKYT + skyline[i][0], -40.0f, k * SKYT + skyline[i][1], skyline[i][2]);
        }
    glPopMatrix();

    // 4. clouds
    drawClouds();

    // 5. street: everything from here moves with the camera (glTranslatef(-camX))
    int kc = (int)floorf(camX / TILE);
    glPushMatrix();
    glTranslatef(-camX, 0.0f, 0.0f);

    // front buildings and shops, drawn 3 times (block before, this block, block after) so the street repeats
    for (int k = kc - 1; k <= kc + 1; k++)
    {
        glPushMatrix();
        glTranslatef(k * TILE, 0.0f, 0.0f);
        for (int i = 0; i < NBLD;  i++) drawBuilding(blds[i]);
        for (int i = 0; i < NSHOP; i++) drawShop(shops[i]);
        glPopMatrix();
    }

    // road, sidewalk and yellow line
    drawGround();

    // zebra crossings, lane dashes, stop lines and signal A (also repeated for every block)
    for (int k = kc - 1; k <= kc + 1; k++)
    {
        glPushMatrix();
        glTranslatef(k * TILE, 0.0f, 0.0f);
        drawTileRoad();
        drawSignal(244.0f, -43.0f, 3.0f);
        glPopMatrix();
    }

    // vehicles: upper lane first, then the vehicles that are passing, then the rest of the lower lane
    for (int i = 0; i < NCARS; i++) if (cars[i].lane == 0) drawVehicle(cars[i]);
    for (int i = 0; i < NCARS; i++) if (cars[i].lane == 1 && cars[i].yOff > 0.5f) drawVehicle(cars[i]);
    for (int i = 0; i < NCARS; i++) if (cars[i].lane == 1 && cars[i].yOff <= 0.5f) drawVehicle(cars[i]);

    // pedestrians and signal B, drawn after the vehicles
    for (int k = kc - 1; k <= kc + 1; k++)
    {
        glPushMatrix();
        glTranslatef(k * TILE, 0.0f, 0.0f);
        drawPed(0);
        drawPed(1);
        drawSignal(-26.0f, -80.0f, -62.0f);
        glPopMatrix();
    }
    glPopMatrix();

    // 6. on top of the street: rain, a dark layer when it rains, then the HUD text
    drawRain();
    glColor4f(0.05f, 0.07f, 0.12f, 0.18f * rainLevel);
    rect(-150, -80, 150, 80);
    drawHUD();
    // show the finished picture (double buffer)
    glutSwapBuffers();
}

// display : the DAY display function (registered with glutDisplayFunc in main).
void display()
{
    renderScene(false);
}

// displayNight : the NIGHT display function. The N key switches between display and displayNight
//                with glutDisplayFunc (like multiple_display function_animation.cpp).
void displayNight()
{
    renderScene(true);
}

//  Timer / input
// Part: timer, keyboard, mouse, window and main. Functions: update, keyboard, specialKeys, mouse,
//       reshape, init, main.
// update : timer function, runs about every 16 ms: moves clouds, birds, rain, vehicles, pedestrians
//          and the camera, then asks for a new picture (glutPostRedisplay) and starts the timer again.
//          Uses: updateCars, updatePed, updateRain.
void update(int value)
{
    timeT += 1.0f;
    rainLevel += (rainTarget - rainLevel) * 0.03f;
    if (fabsf(rainTarget - rainLevel) < 0.003f) rainLevel = rainTarget;

    cloudShift += 0.03f;
    for (int i = 0; i < 5; i++) { birdX[i] += 0.12f; if (birdX[i] > 160.0f) birdX[i] = -160.0f; }
    if (pedMsgTimer > 0) pedMsgTimer--;

    updateCars();
    bool playerMoving = (cars[PLAYER].v > 0.02f) && !playerCollided;
    updateEngineSound(playerMoving);
    updatePed(0);
    updatePed(1);
    updateRain();

    // camera follows my car slowly
    camX += (cars[PLAYER].x + 40.0f - camX) * 0.12f;

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// keyboard : normal keys: Q W E signal, C cross, SPACE stop / go, R rain, L lights, N day / night,
//            H reset collision, ESC quit. Uses: pedRequest, glutDisplayFunc.
void keyboard(unsigned char key, int x, int y)
{
    switch (key)
    {
        case 'q': case 'Q': lightState = 0; break;       // red
        case 'w': case 'W': lightState = 1; break;       // yellow
        case 'e': case 'E': lightState = 2; break;       // green
        case 'c': case 'C': pedRequest(); break;
        case 'o': case 'O': playHornSound(); break;
        case ' ': if (!playerCollided) playerGo = !playerGo; break;
        case 'r': case 'R': rainTarget = (rainTarget > 0.5f) ? 0.0f : 1.0f; break;
        case 'l': case 'L': lightsOn = !lightsOn; break;
        case 'n': case 'N':
            nightMode = !nightMode;
            glutDisplayFunc(nightMode ? displayNight : display);
            glutPostRedisplay();
            break;
        case 'h': case 'H':
            playerCollided = false;
            playerGo = true;
            break;
        case 27: exit(0);
    }
}

// specialKeys : arrow keys. UP faster, DOWN slower (like animation_key.cpp).
void specialKeys(int key, int x, int y)
{
    if (key == GLUT_KEY_UP)   { playerCruise = fmn(MAXV, playerCruise + 5.0f / 60.0f); if (!playerCollided) playerGo = true; }
    if (key == GLUT_KEY_DOWN) { playerCruise = fmx(5.0f / 60.0f, playerCruise - 5.0f / 60.0f); }
}

// mouse : left click = SPACE, right click = C (like handleMouse in keyboard_special key_mouse.cpp).
void mouse(int button, int state, int x, int y)
{
    if (state != GLUT_DOWN) return;
    if (button == GLUT_LEFT_BUTTON && !playerCollided) playerGo = !playerGo;
    if (button == GLUT_RIGHT_BUTTON) pedRequest();
}

// reshape : keeps the picture at -150..150 / -80..80 when the window size changes (gluOrtho2D).
void reshape(int w, int h)
{
    if (h == 0) h = 1;
    winW = w; winH = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-150, 150, -80, 80);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// init : starts OpenGL settings (clear colour, blending, smooth lines) and the rain and pedestrians.
//        Uses: initRain, initPeds. Called by: main.
void init()
{
    glClearColor(0.5f, 0.7f, 0.9f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    initRain();
    initPeds();
}
// main : creates the window, registers all callback functions and starts the loop (glutMainLoop).
int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1200, 640);
    glutInitWindowPosition(40, 40);
    glutCreateWindow("City Street - Interactive");
        init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}
