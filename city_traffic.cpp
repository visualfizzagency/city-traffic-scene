/*
 * ============================================================================
 *  Interactive 2D/3D City & Traffic Scene  (single-file OpenGL / GLUT program)
 * ============================================================================
 *  University project - 5-member team. Each member owns one section below.
 *
 *  Member 1 - Setup        : main(), reshape(), timer(), display()
 *  Member 2 - Road         : drawRoad(), incrementalLine()
 *  Member 3 - City         : drawBuildings(), drawTrees(), drawBox()
 *  Member 4 - Traffic      : drawVehicles(), drawTrafficLight(), moveCar1/2()
 *  Member 5 - Interaction  : keyboard(), day/night, drawHUD()
 *
 *  Controls (keyboard):
 *      1            Red signal    -> vehicles stop
 *      2            Yellow signal -> vehicles slow down and stop at the line
 *      3            Green signal  -> vehicles move
 *      p / Space    Pause / resume
 *      d            Day mode
 *      n            Night mode
 *      q / ESC      Quit
 *
 *  Build (Linux):
 *      g++ city_traffic.cpp -o city_traffic -lglut -lGLU -lGL
 *      ./city_traffic
 *  Build (Windows, MinGW + freeglut):
 *      g++ city_traffic.cpp -o city_traffic.exe -lfreeglut -lglu32 -lopengl32
 *  Build (macOS):
 *      g++ city_traffic.cpp -o city_traffic -framework OpenGL -framework GLUT
 * ============================================================================
 */

#include <GL/glut.h>     // GLUT + OpenGL + GLU
#include <cstdlib>       // exit()
#include <cstdio>        // sprintf()
#include <cmath>         // fabs()

/* ------------------------------------------------------------------ */
/*  Global state (shared by the whole scene)                          */
/* ------------------------------------------------------------------ */
enum Signal { RED, YELLOW, GREEN };

static Signal signalState = GREEN;   // traffic light starts green
static bool   paused      = false;   // p / Space toggles this
static bool   isNight     = false;   // d = day, n = night

static float car1Z = -32.0f;         // red car,  lane x = -3, drives toward +z
static float car2Z =  32.0f;         // blue car, lane x = +3, drives toward -z
static const float CAR_SPEED  = 0.18f;
static const float STOP_LINE  = 9.0f;   // stop lines are 9 units from centre

/* Forward declarations (each function is defined in its member's section) */
static void display();
static void timer(int);
static void reshape(int, int);
static void keyboard(unsigned char, int, int);
static void drawRoad();
static void drawBuildings();
static void drawTrees();
static void drawTrafficLight(float, float, float);
static void drawVehicles();
static void drawStreetLamps();
static void drawSunMoon();
static void drawHUD();
void moveCar1();
void moveCar2();

/* ------------------------------------------------------------------ */
/*  Member 1 - Setup                                                  */
/* ------------------------------------------------------------------ */

// Set the sky colour for the current day/night mode.
static void applySky() {
    if (isNight) glClearColor(0.04f, 0.05f, 0.12f, 1.0f);   // night sky
    else         glClearColor(0.53f, 0.81f, 0.92f, 1.0f);   // day sky
}

static void display();   // defined below (Member 1)

// Timer callback: moves the cars, redraws, re-arms itself (~60 fps).
static void timer(int) {
    if (!paused) {
        moveCar1();
        moveCar2();
    }
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

// Window resize: viewport + projection (glFrustum).
static void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)w / (float)h;
    glFrustum(-aspect, aspect, -1.0, 1.0, 2.0, 200.0);
    glMatrixMode(GL_MODELVIEW);
}

// Main render: camera + every draw function, then the HUD.
static void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    gluLookAt(0.0, 20.0, 40.0,     // camera: high, looking down the road
              0.0,  0.0, -2.0,     // look-at point (the intersection)
              0.0,  1.0,  0.0);    // up = +y

    drawRoad();
    drawBuildings();
    drawTrees();
    drawTrafficLight( 7.5f,  7.5f, 180.0f);   // corner light, faces -z traffic
    drawTrafficLight(-7.5f, -7.5f,   0.0f);   // corner light, faces +z traffic
    drawVehicles();
    drawStreetLamps();
    drawSunMoon();
    drawHUD();

    glutSwapBuffers();   // GLUT_DOUBLE: show the finished frame
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Interactive 2D/3D City & Traffic Scene");

    applySky();                    // background colour
    glEnable(GL_DEPTH_TEST);       // hidden-surface removal

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, timer, 0);   // first timer tick

    glutMainLoop();
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Member 2 - Road                                                   */
/* ------------------------------------------------------------------ */

// Incremental line scan-conversion (DDA).
// Shallow line : step x by 1, then y_{i+1} = y_i + m
// Steep line   : step y by 1, then x_{i+1} = x_i + 1/m
// (x, y) is a point on the ground plane: x -> world X, y -> world Z.
// Drawn with GL_POINTS, so the dashes of the lane lines are made of dots.
static void incrementalLine(float x0, float y0, float x1, float y1) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    glBegin(GL_POINTS);
    if (fabs(dx) >= fabs(dy)) {                 // shallow: step along x
        float m    = (dx != 0.0f) ? dy / dx : 0.0f;
        float step = (dx >= 0.0f) ? 1.0f : -1.0f;
        float y = y0;
        for (float x = x0; (step > 0.0f) ? (x <= x1) : (x >= x1); x += step) {
            glVertex3f(x, 0.06f, y);
            y = y + m;                          // y_{i+1} = y_i + m
        }
    } else {                                    // steep: step along y
        float invM = (dy != 0.0f) ? dx / dy : 0.0f;   // 1/m
        float step = (dy >= 0.0f) ? 1.0f : -1.0f;
        float x = x0;
        for (float y = y0; (step > 0.0f) ? (y <= y1) : (y >= y1); y += step) {
            glVertex3f(x, 0.06f, y);
            x = x + invM;                       // x_{i+1} = x_i + 1/m
        }
    }
    glEnd();
}

// Helper: one flat quad on the ground (y = height), corners (x0,z0)-(x1,z1).
static void groundQuad(float x0, float z0, float x1, float z1, float y) {
    glBegin(GL_QUADS);
    glVertex3f(x0, y, z0);
    glVertex3f(x1, y, z0);
    glVertex3f(x1, y, z1);
    glVertex3f(x0, y, z1);
    glEnd();
}

static void drawRoad() {
    // Grass ground
    if (isNight) glColor3ub(16, 34, 20);
    else         glColor3ub(96, 168, 84);
    groundQuad(-45, -45, 45, 45, 0.0f);

    // Asphalt: main road (along Z) and cross road (along X)
    glColor3ub(52, 52, 58);
    groundQuad(-6, -45, 6, 45, 0.02f);    // main road
    groundQuad(-45, -6, 45, 6, 0.02f);    // cross road

    // Sidewalks (light grey, slightly raised)
    glColor3ub(150, 150, 145);
    groundQuad( 6, -45,  9, 45, 0.04f);   // right of main road
    groundQuad(-9, -45, -6, 45, 0.04f);   // left of main road
    groundQuad(-45,  6, -9,  9, 0.04f);   // cross road, far side
    groundQuad(  9,  6, 45,  9, 0.04f);
    groundQuad(-45, -9, -9, -6, 0.04f);
    groundQuad(  9, -9, 45, -6, 0.04f);

    // Zebra crossings (white stripes, one stripe per quad)
    glColor3ub(235, 235, 230);
    for (float x = -5.4f; x < 5.4f; x += 1.2f) {
        groundQuad(x,  7.0f, x + 0.6f, 10.0f, 0.05f);   // north crossing
        groundQuad(x, -10.0f, x + 0.6f, -7.0f, 0.05f);  // south crossing
    }
    for (float z = -5.4f; z < 5.4f; z += 1.2f) {
        groundQuad( 7.0f, z, 10.0f, z + 0.6f, 0.05f);   // east crossing
        groundQuad(-10.0f, z, -7.0f, z + 0.6f, 0.05f);  // west crossing
    }

    // Solid edge lines of both roads (GL_LINES)
    glColor3ub(230, 230, 220);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex3f(-5.8f, 0.05f, -45.0f); glVertex3f(-5.8f, 0.05f, 45.0f);
    glVertex3f( 5.8f, 0.05f, -45.0f); glVertex3f( 5.8f, 0.05f, 45.0f);
    glVertex3f(-45.0f, 0.05f, -5.8f); glVertex3f(45.0f, 0.05f, -5.8f);
    glVertex3f(-45.0f, 0.05f,  5.8f); glVertex3f(45.0f, 0.05f,  5.8f);
    glEnd();
    glLineWidth(1.0f);

    // Dashed centre lines: 2-unit dashes, 2-unit gaps (incrementalLine)
    glColor3ub(240, 240, 230);
    glPointSize(5.0f);
    for (float z = -44.0f; z < -11.0f; z += 4.0f) incrementalLine(0, z, 0, z + 2);
    for (float z =  11.0f; z <  44.0f; z += 4.0f) incrementalLine(0, z, 0, z + 2);
    for (float x = -44.0f; x < -11.0f; x += 4.0f) incrementalLine(x, 0, x + 2, 0);
    for (float x =  11.0f; x <  44.0f; x += 4.0f) incrementalLine(x, 0, x + 2, 0);
    glPointSize(1.0f);

    // Stop lines in front of the intersection
    glColor3ub(240, 240, 240);
    groundQuad(-5.8f, -7.6f, -0.2f, -6.9f, 0.05f);   // car 1 lane
    groundQuad( 0.2f,   6.9f,  5.8f,  7.6f, 0.05f);  // car 2 lane
}

/* ------------------------------------------------------------------ */
/*  Member 3 - City (buildings & trees)                               */
/* ------------------------------------------------------------------ */

// Axis-aligned box centred at the origin (6 GL_QUADS faces).
// The caller sets the colour first and positions it with glTranslatef.
static void drawBox(float w, float h, float d) {
    float x = w / 2.0f, y = h / 2.0f, z = d / 2.0f;
    glBegin(GL_QUADS);
    glVertex3f(-x, -y,  z); glVertex3f( x, -y,  z);   // front (+z)
    glVertex3f( x,  y,  z); glVertex3f(-x,  y,  z);
    glVertex3f( x, -y, -z); glVertex3f(-x, -y, -z);   // back (-z)
    glVertex3f(-x,  y, -z); glVertex3f( x,  y, -z);
    glVertex3f(-x,  y,  z); glVertex3f( x,  y,  z);   // top (+y)
    glVertex3f( x,  y, -z); glVertex3f(-x,  y, -z);
    glVertex3f(-x, -y, -z); glVertex3f( x, -y, -z);   // bottom (-y)
    glVertex3f( x, -y,  z); glVertex3f(-x, -y,  z);
    glVertex3f( x, -y,  z); glVertex3f( x, -y, -z);   // right (+x)
    glVertex3f( x,  y, -z); glVertex3f( x,  y,  z);
    glVertex3f(-x, -y, -z); glVertex3f(-x, -y,  z);   // left (-x)
    glVertex3f(-x,  y,  z); glVertex3f(-x,  y, -z);
    glEnd();
}

// One building: coloured block + a grid of windows on the road-facing side
// + a door. At night some windows glow warm yellow.
static void drawBuilding(float bx, float bz, float w, float h, float d,
                         unsigned char r, unsigned char g, unsigned char b) {
    glColor3ub(r, g, b);
    glPushMatrix();
    glTranslatef(bx, h / 2.0f, bz);
    drawBox(w, h, d);
    glPopMatrix();

    // Road-facing wall (x = bx - w/2 for the right side, bx + w/2 for left)
    float faceX = (bx > 0.0f) ? (bx - w / 2.0f - 0.03f)
                              : (bx + w / 2.0f + 0.03f);
    int floors = (int)(h / 2.4f);
    int cols   = (int)(d / 2.0f);
    for (int f = 0; f < floors; f++) {
        for (int c = 0; c < cols; c++) {
            float wy = 1.6f + f * 2.4f;
            float wz = bz - d / 2.0f + 1.0f + c * 2.0f;
            if (f == 0 && fabs(wz - bz) < 1.5f) continue;  // leave room for the door
            if (isNight) {
                if ((f + c) % 3 == 0) glColor3ub(255, 214, 110);  // lit window
                else                  glColor3ub(30, 34, 44);    // dark window
            } else {
                glColor3ub(38, 58, 82);                          // daylight glass
            }
            glBegin(GL_QUADS);
            glVertex3f(faceX, wy,        wz - 0.55f);
            glVertex3f(faceX, wy,        wz + 0.55f);
            glVertex3f(faceX, wy + 1.2f, wz + 0.55f);
            glVertex3f(faceX, wy + 1.2f, wz - 0.55f);
            glEnd();
        }
    }
    // Door
    glColor3ub(40, 28, 20);
    glBegin(GL_QUADS);
    glVertex3f(faceX, 0.02f, bz - 0.7f);
    glVertex3f(faceX, 0.02f, bz + 0.7f);
    glVertex3f(faceX, 1.9f,  bz + 0.7f);
    glVertex3f(faceX, 1.9f,  bz - 0.7f);
    glEnd();
}

static void drawBuildings() {
    // Left row (x = -13) and right row (x = +13), varied heights/colours
    drawBuilding(-13, -32, 6, 10, 8, 180,  90,  60);
    drawBuilding(-13, -19, 6, 14, 8,  70, 110, 150);
    drawBuilding(-13,  13, 6,  8, 8, 150,  70,  90);
    drawBuilding(-13,  27, 6, 12, 8,  90, 140, 110);
    drawBuilding( 13, -32, 6, 12, 8, 200, 160,  60);
    drawBuilding( 13, -19, 6,  9, 8, 120,  80, 160);
    drawBuilding( 13,  13, 6, 15, 8,  60, 120, 130);
    drawBuilding( 13,  27, 6, 10, 8, 170, 110,  70);
    // Back row (x = +/-21)
    drawBuilding(-21, -25, 7, 16, 9, 140,  90, 140);
    drawBuilding(-21,  20, 7, 11, 9,  90,  90, 170);
    drawBuilding( 21, -25, 7, 13, 9, 170, 150,  90);
    drawBuilding( 21,  20, 7, 17, 9, 110, 170, 150);
}

// Pyramid made of 4 GL_TRIANGLES (used for tree foliage).
static void drawPyramid(float base, float height) {
    float b = base / 2.0f;
    glBegin(GL_TRIANGLES);
    glVertex3f(0, height, 0); glVertex3f(-b, 0,  b); glVertex3f( b, 0,  b);
    glVertex3f(0, height, 0); glVertex3f( b, 0,  b); glVertex3f( b, 0, -b);
    glVertex3f(0, height, 0); glVertex3f( b, 0, -b); glVertex3f(-b, 0, -b);
    glVertex3f(0, height, 0); glVertex3f(-b, 0, -b); glVertex3f(-b, 0,  b);
    glEnd();
}

// One tree: brown trunk (GL_QUADS box) + two green pyramids (GL_TRIANGLES).
static void drawTree(float x, float z, float s) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glScalef(s, s, s);
    glColor3ub(101, 67, 33);
    glPushMatrix(); glTranslatef(0, 0.6f, 0); drawBox(0.35f, 1.2f, 0.35f); glPopMatrix();
    glColor3ub(34, 139, 60);
    glPushMatrix(); glTranslatef(0, 1.1f, 0); drawPyramid(2.2f, 2.0f); glPopMatrix();
    glColor3ub(46, 160, 70);
    glPushMatrix(); glTranslatef(0, 2.4f, 0); drawPyramid(1.6f, 1.6f); glPopMatrix();
    glPopMatrix();
}

static void drawTrees() {
    float zs[] = { -38.0f, -26.0f, -14.0f, 12.0f, 24.0f, 36.0f };
    for (int i = 0; i < 6; i++) {
        drawTree(-7.8f, zs[i], 1.0f + 0.1f * (i % 3));   // left sidewalk
        drawTree( 7.8f, zs[i], 1.1f + 0.1f * (i % 2));   // right sidewalk
    }
}

/* ------------------------------------------------------------------ */
/*  Member 4 - Traffic (vehicles, traffic light, movement logic)      */
/* ------------------------------------------------------------------ */

// One car, built from boxes. Front of the car faces +z (local space).
static void drawCar(float x, float z, float angle,
                    unsigned char r, unsigned char g, unsigned char b) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(angle, 0.0f, 1.0f, 0.0f);

    // Body
    glColor3ub(r, g, b);
    glPushMatrix(); glTranslatef(0, 0.95f, 0); drawBox(2.2f, 0.7f, 4.4f); glPopMatrix();
    // Cabin (glass) + roof
    glColor3f(0.75f, 0.85f, 0.95f);
    glPushMatrix(); glTranslatef(0, 1.55f, -0.2f); drawBox(1.9f, 0.6f, 2.2f); glPopMatrix();
    glColor3ub(r, g, b);
    glPushMatrix(); glTranslatef(0, 1.88f, -0.2f); drawBox(1.9f, 0.08f, 2.2f); glPopMatrix();
    // Wheels
    glColor3ub(20, 20, 20);
    float wx[4] = { -1.05f, 1.05f, -1.05f, 1.05f };
    float wz[4] = {  1.45f, 1.45f, -1.45f, -1.45f };
    for (int i = 0; i < 4; i++) {
        glPushMatrix(); glTranslatef(wx[i], 0.35f, wz[i]);
        drawBox(0.25f, 0.7f, 0.7f); glPopMatrix();
    }
    // Headlights (front, +z) and tail lights (rear, -z)
    glColor3ub(255, 244, 160);
    glPushMatrix(); glTranslatef(-0.7f, 0.95f,  2.22f); drawBox(0.4f, 0.25f, 0.05f); glPopMatrix();
    glPushMatrix(); glTranslatef( 0.7f, 0.95f,  2.22f); drawBox(0.4f, 0.25f, 0.05f); glPopMatrix();
    glColor3ub(220, 30, 30);
    glPushMatrix(); glTranslatef(-0.7f, 0.95f, -2.22f); drawBox(0.4f, 0.25f, 0.05f); glPopMatrix();
    glPushMatrix(); glTranslatef( 0.7f, 0.95f, -2.22f); drawBox(0.4f, 0.25f, 0.05f); glPopMatrix();

    glPopMatrix();
}

static void drawVehicles() {
    drawCar(-3.0f, car1Z,   0.0f, 200,  40,  40);   // red car, drives +z
    drawCar( 3.0f, car2Z, 180.0f,  40,  90, 200);   // blue car, drives -z
    drawCar(20.0f,  0.0f,  90.0f, 230, 180,  30);   // parked yellow taxi
}

// One lamp of the traffic light: bright when on, dark grey when off.
static void drawLamp(float x, float y, float z, bool on,
                     float r, float g, float b) {
    glPushMatrix();
    glTranslatef(x, y, z + 0.32f);   // just in front of the head box
    if (on) glColor3f(r, g, b);
    else    glColor3f(0.12f, 0.12f, 0.12f);
    glutSolidSphere(0.32, 16, 16);
    glPopMatrix();
}

// Traffic signal post: pole + head box + Red / Yellow / Green lamps.
static void drawTrafficLight(float x, float z, float angle) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(angle, 0.0f, 1.0f, 0.0f);
    glColor3ub(40, 40, 40);
    glPushMatrix(); glTranslatef(0, 2.25f, 0); drawBox(0.25f, 4.5f, 0.25f); glPopMatrix();
    glColor3ub(25, 25, 25);
    glPushMatrix(); glTranslatef(0, 5.0f, 0); drawBox(1.0f, 2.4f, 0.6f); glPopMatrix();
    drawLamp(0, 5.75f, 0, signalState == RED,    1.0f, 0.0f, 0.0f);
    drawLamp(0, 5.00f, 0, signalState == YELLOW, 1.0f, 0.85f, 0.0f);
    drawLamp(0, 4.25f, 0, signalState == GREEN,  0.0f, 1.0f, 0.0f);
    glPopMatrix();
}

// Car 1: lane x = -3, drives toward +z, stop line at z = -STOP_LINE.
// Green: full speed. Red/Yellow: slow down near the line, hold exactly
// on it; a car already past the line keeps going.
void moveCar1() {
    if (signalState == GREEN)        { car1Z += CAR_SPEED; return; }
    if (car1Z >= -STOP_LINE)         { car1Z += CAR_SPEED; return; }
    float dist = -STOP_LINE - car1Z;                       // distance to line
    if (dist <= CAR_SPEED)           { car1Z = -STOP_LINE; return; }
    if (dist < 6.0f) car1Z += CAR_SPEED * 0.3f;            // crawl to the line
    else             car1Z += CAR_SPEED;
    if (car1Z >  42.0f) car1Z = -42.0f;                    // wrap around
}

// Car 2: lane x = +3, drives toward -z, stop line at z = +STOP_LINE.
void moveCar2() {
    if (signalState == GREEN)        { car2Z -= CAR_SPEED; return; }
    if (car2Z <= STOP_LINE)          { car2Z -= CAR_SPEED; return; }
    float dist = car2Z - STOP_LINE;
    if (dist <= CAR_SPEED)           { car2Z = STOP_LINE; return; }
    if (dist < 6.0f) car2Z -= CAR_SPEED * 0.3f;
    else             car2Z -= CAR_SPEED;
    if (car2Z < -42.0f) car2Z = 42.0f;                     // wrap around
}

// Street lamps (glow at night) and the sun / moon in the sky.
static void drawStreetLamps() {
    float xs[] = { -7.8f, 7.8f };
    float zs[] = { -20.0f, 20.0f };
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            glPushMatrix();
            glTranslatef(xs[i], 0.0f, zs[j]);
            glColor3ub(50, 50, 55);
            glPushMatrix(); glTranslatef(0, 2.5f, 0);
            drawBox(0.18f, 5.0f, 0.18f); glPopMatrix();
            if (isNight) glColor3f(1.0f, 0.90f, 0.60f);
            else         glColor3f(0.85f, 0.85f, 0.80f);
            glPushMatrix(); glTranslatef(0, 5.1f, 0);
            glutSolidSphere(0.28, 12, 12); glPopMatrix();
            glPopMatrix();
        }
    }
}

static void drawSunMoon() {
    glPushMatrix();
    glTranslatef(-26.0f, 30.0f, -34.0f);
    if (isNight) glColor3f(0.90f, 0.90f, 0.95f);   // moon
    else         glColor3f(1.00f, 0.85f, 0.20f);   // sun
    glutSolidSphere(2.5, 20, 20);
    glPopMatrix();
}

/* ------------------------------------------------------------------ */
/*  Member 5 - Interaction (keyboard, day/night, HUD)                 */
/* ------------------------------------------------------------------ */

// Bitmap text helper for the HUD (2D overlay coordinates).
static void drawText(float x, float y, const char* s) {
    glRasterPos2f(x, y);
    for (const char* c = s; *c; c++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
}

// Top bar + bottom hint line, drawn in a 2D orthographic overlay.
static void drawHUD() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 800, 0, 600, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);

    // Dark top bar
    glColor3ub(18, 18, 28);
    glBegin(GL_QUADS);
    glVertex2f(0, 556); glVertex2f(800, 556);
    glVertex2f(800, 600); glVertex2f(0, 600);
    glEnd();

    glColor3f(1.0f, 1.0f, 1.0f);
    drawText(12, 584, "Interactive 2D/3D City & Traffic Scene");
    char buf[160];
    const char* sig = (signalState == RED)    ? "RED"
                    : (signalState == YELLOW) ? "YELLOW" : "GREEN";
    const char* mv  = paused ? "PAUSED"
                    : (signalState == GREEN) ? "MOVING" : "STOPPED";
    sprintf(buf, "Signal: %s   |   Cars: %s   |   %s",
            sig, mv, isNight ? "Night" : "Day");
    drawText(12, 562, buf);
    drawText(12, 20, "1 Red   2 Yellow   3 Green   |   P / Space Pause"
                     "   |   D Day   N Night   |   Q Quit");

    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// Keyboard controls (glutKeyboardFunc).
static void keyboard(unsigned char key, int /*x*/, int /*y*/) {
    switch (key) {
        case '1': signalState = RED;    break;   // red: vehicles stop
        case '2': signalState = YELLOW; break;   // yellow: slow + stop
        case '3': signalState = GREEN;  break;   // green: vehicles move
        case 'p': case 'P': case ' ':            // pause / resume
            paused = !paused;
            break;
        case 'd': case 'D':                      // day mode
            isNight = false; applySky();
            break;
        case 'n': case 'N':                      // night mode
            isNight = true; applySky();
            break;
        case 'q': case 'Q': case 27:             // q or ESC: quit
            exit(0);
            break;
    }
    glutPostRedisplay();
}
