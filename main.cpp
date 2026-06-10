#include <GL/freeglut.h>
#include <cmath>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <algorithm>
using namespace std;
const float PI = 3.14159265358979323846f;
struct Vec3 { float x, y, z; };
struct Crystal {
    Vec3 pos;
    bool collected;
    float rotation;
};

struct Building {
    float x, z;
    float w, h, d;
    float r, g, b;
};

struct Tree {
    float x, z;
    float scale;
};

float pedalAngle = 0.0f;
float steering = 0.0f;
#define RADIUS_WHEEL 1.0f
#define TUBE_WIDTH 0.08f
#define NUM_SPOKES 20
#define SPOKE_ANGLE 18

int winW = 1280;
int winH = 720;

bool keys[256] = {false};
bool specialKeys[256] = {false};

bool leftMouseDown = false;
bool rightMouseDown = false;
int lastMouseX = 0;
int lastMouseY = 0;

float roadHalfWidth = 8.0f;
float raceLength = 700.0f;

Vec3 cyclePos = {0.0f, 0.0f, 10.0f};
float cycleYaw = 0.0f;
float cycleSpeed = 0.0f;
float maxForwardSpeed = 48.0f;
float maxReverseSpeed = -12.0f;

int crystalsCollected = 0;

float bestZ = 10.0f;
float finishDistance = 700.0f;

float gameTime = 0.0f;
float globalTime = 0.0f;

bool paused = false;
bool raceWon = false;
bool raceOver = false;
bool nightMode = false;

int cameraMode = 0; // 0 = chase, 1 = hood, 2 = top, 3 = cinematic
float cameraYawOffset = 0.0f;
float cameraPitch = 18.0f;
float cameraDistance = 15.0f;

vector<Crystal> crystals;
vector<Building> buildings;
vector<Tree> trees;

float degToRad(float d) {
    return d * PI / 180.0f;
}

float clampValue(float v, float lo, float hi) {
    return max(lo, min(v, hi));
}

void ZCylinder(float radius,float length){
    GLUquadric* q = gluNewQuadric();
    gluCylinder(q,radius,radius,length,18,4);
    gluDeleteQuadric(q);
}

void drawTyre(){
    glColor3f(1,1,1);
    glutSolidTorus(0.06f,0.92f,8,30);

    glColor3f(1,1,0.5f);
    glPushMatrix();
    glTranslatef(0,0,-0.06f);
    ZCylinder(0.02f,0.12f);
    glPopMatrix();

    glColor3f(1,1,1);
    for(int i=0;i<NUM_SPOKES;i++){
        glPushMatrix();
        glRotatef(i*SPOKE_ANGLE,0,0,1);
        glBegin(GL_LINES);
        glVertex3f(0,0.02f,0);
        glVertex3f(0,0.86f,0);
        glEnd();
        glPopMatrix();
    }

    glColor3f(0,0,0);
    glutSolidTorus(TUBE_WIDTH,RADIUS_WHEEL,12,30);
}

void drawPremiumCycle(){
    glPushMatrix();
    // Scale down cycle to world
    glScalef(0.42f,0.42f,0.42f);

    // Rear wheel
    glPushMatrix();
    glTranslatef(-2.2f,1.0f,0.0f);
    glRotatef(-pedalAngle*2.0f,0,0,1);
    drawTyre();
    glPopMatrix();

    // Front wheel
    glPushMatrix();
    glTranslatef(2.2f,1.0f,0.0f);
    glRotatef(-pedalAngle*2.0f,0,0,1);
    drawTyre();
    glPopMatrix();

    // Frame
    glColor3f(0.95f,0.1f,0.1f);
    glBegin(GL_LINES);
    glVertex3f(-2.2f,1.0f,0); glVertex3f(0.0f,2.2f,0);
    glVertex3f(0.0f,2.2f,0); glVertex3f(1.2f,1.0f,0);
    glVertex3f(1.2f,1.0f,0); glVertex3f(-2.2f,1.0f,0);
    glVertex3f(0.0f,2.2f,0); glVertex3f(2.2f,1.0f,0);
    glEnd();

    // Handle
    glPushMatrix();
    glTranslatef(1.9f,2.2f,0);
    glRotatef(-steering,1,0,0);
    glBegin(GL_LINES);
    glVertex3f(0,0,0); glVertex3f(0.3f,-1.0f,0);
    glVertex3f(-0.6f,0,0.6f); glVertex3f(0.6f,0,-0.6f);
    glEnd();
    glPopMatrix();

    // Seat
    glColor3f(1,1,0);
    glPushMatrix();
    glTranslatef(-0.2f,2.5f,0);
    glScalef(1.2f,0.08f,0.35f);
    glutSolidCube(1.0f);
    glPopMatrix();
    glPopMatrix();
}
void drawPlayerCycle(){
    glPushMatrix();
    glTranslatef(cyclePos.x, cyclePos.y, cyclePos.z);
    glRotatef(-90.0f, 0, 1, 0);
    glScalef(5.0f, 5.0f, 5.0f);
    drawPremiumCycle();
    glPopMatrix();
}
float distance2D(float x1, float z1, float x2, float z2) {
    float dx = x1 - x2;
    float dz = z1 - z2;
    return sqrt(dx * dx + dz * dz);
}
string toText(float value, int precision = 1) {
    ostringstream ss;
    ss << fixed << setprecision(precision) << value;
    return ss.str();
}
string toTextInt(int value) {
    ostringstream ss;
    ss << value;
    return ss.str();
}
void drawBitmapText2D(float x, float y, const string& text) {
    glRasterPos2f(x, y);
    for (char c : text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, c);
    }
}
void drawCubeScaled(float sx, float sy, float sz) {
    glPushMatrix();
    glScalef(sx, sy, sz);
    glutSolidCube(1.0);
    glPopMatrix();
}
void drawCylinder(float radius, float height, int slices = 24) {
    GLUquadric* q = gluNewQuadric();
    gluQuadricNormals(q, GLU_SMOOTH);
    gluCylinder(q, radius, radius, height, slices, 1);
    gluDeleteQuadric(q);
}
void setMaterial(float r, float g, float b, float shininess = 35.0f) {
    GLfloat diffuse[] = {r, g, b, 1.0f};
    GLfloat specular[] = {0.45f, 0.45f, 0.45f, 1.0f};

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}

void generateWorld() {
    buildings.clear();
    trees.clear();
    for (float z = -120.0f; z <= finishDistance + 300.0f; z += 26.0f) {
        for (int side = 0; side < 2; side++) {
            Building b;
            b.w = 7.0f + rand() % 8;
            b.d = 8.0f + rand() % 10;
            b.h = 10.0f + rand() % 35;

            float offset = roadHalfWidth + 8.0f + b.w * 0.5f + (rand() % 6);
            b.x = side == 0 ? -offset : offset;
            b.z = z + (rand() % 10 - 5);

            b.r = 0.21f + (rand() % 54) / 100.0f;
            b.g = 0.21f + (rand() % 54) / 100.0f;
            b.b = 0.21f + (rand() % 54) / 100.0f;
            buildings.push_back(b);
        }
    }
    for (float z = -80.0f; z <= finishDistance + 200.0f; z += 22.0f) {
        trees.push_back({-roadHalfWidth - 4.2f, z + 4.0f, 0.85f + (rand() % 30) / 100.0f});
        trees.push_back({ roadHalfWidth + 4.2f, z + 14.0f, 0.85f + (rand() % 30) / 100.0f});
    }
}

void generateCrystals() {
    crystals.clear();
    float lanes[] = {-5.5f, -2.0f, 2.0f, 5.5f};
    for (float z = 50.0f; z < finishDistance; z += 35.0f) {
        Crystal c;
        c.pos.x = lanes[rand() % 4];
        c.pos.y = 1.0f;
        c.pos.z = z;
        c.collected = false;
        c.rotation = 0.0f;
        crystals.push_back(c);
    }
}

void resetGame() {
    cyclePos = {0.0f, 0.0f, 10.0f};
    cycleYaw = 0.0f;
    crystalsCollected = 0;
    bestZ = 10.0f;
    gameTime = 0.0f;
    globalTime = 0.0f;

    paused = false;
    raceWon = false;
    nightMode = false;

    cameraMode = 0;
    cameraYawOffset = 0.0f;
    cameraPitch = 18.0f;
    cameraDistance = 15.0f;
    generateWorld();
    generateCrystals();
}

void drawSky() {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glBegin(GL_QUADS);
    if (nightMode) {
        glColor3f(0.02f, 0.03f, 0.08f);
        glVertex3f(-500, 140, -500);
        glVertex3f( 500, 140, -500);
        glColor3f(0.04f, 0.05f, 0.13f);
        glVertex3f( 500, -10, -500);
        glVertex3f(-500, -10, -500);
    } else {
        glColor3f(0.30f, 0.65f, 0.95f);
        glVertex3f(-500, 140, -500);
        glVertex3f( 500, 140, -500);
        glColor3f(0.75f, 0.88f, 1.0f);
        glVertex3f( 500, -10, -500);
        glVertex3f(-500, -10, -500);
    }
    glEnd();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void drawGround() {
    setMaterial(0.08f, 0.30f, 0.10f, 18.0f);
    glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        glVertex3f(-180.0f, -0.02f, cyclePos.z - 250.0f);
        glVertex3f( 180.0f, -0.02f, cyclePos.z - 250.0f);
        glVertex3f( 180.0f, -0.02f, cyclePos.z + 520.0f);
        glVertex3f(-180.0f, -0.02f, cyclePos.z + 520.0f);
    glEnd();
}

void drawRoad() {
    setMaterial(0.10f, 0.10f, 0.115f, 20.0f);
    float startZ = cyclePos.z - 220.0f;
    float endZ = cyclePos.z + 560.0f;

    glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        glVertex3f(-roadHalfWidth, 0.01f, startZ);
        glVertex3f( roadHalfWidth, 0.01f, startZ);
        glVertex3f( roadHalfWidth, 0.01f, endZ);
        glVertex3f(-roadHalfWidth, 0.01f, endZ);
    glEnd();
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 1.0f, 1.0f);
    float segment = 14.0f;
    float base = std::floor(startZ / segment) * segment;
    for (float z = base; z < endZ; z += segment) {
        glBegin(GL_QUADS);
            glVertex3f(-0.10f, 0.04f, z);
            glVertex3f( 0.10f, 0.04f, z);
            glVertex3f( 0.10f, 0.04f, z + 7.0f);
            glVertex3f(-0.10f, 0.04f, z + 7.0f);
        glEnd();

        glBegin(GL_QUADS);
            glVertex3f(-4.0f, 0.04f, z);
            glVertex3f(-3.85f, 0.04f, z);
            glVertex3f(-3.85f, 0.04f, z + 7.0f);
            glVertex3f(-4.0f, 0.04f, z + 7.0f);
        glEnd();

        glBegin(GL_QUADS);
            glVertex3f(3.85f, 0.04f, z);
            glVertex3f(4.0f, 0.04f, z);
            glVertex3f(4.0f, 0.04f, z + 7.0f);
            glVertex3f(3.85f, 0.04f, z + 7.0f);
        glEnd();
    }
    glColor3f(1.0f, 0.85f, 0.15f);
    glBegin(GL_QUADS);
        glVertex3f(-roadHalfWidth + 0.20f, 0.045f, startZ);
        glVertex3f(-roadHalfWidth + 0.35f, 0.045f, startZ);
        glVertex3f(-roadHalfWidth + 0.35f, 0.045f, endZ);
        glVertex3f(-roadHalfWidth + 0.20f, 0.045f, endZ);

        glVertex3f(roadHalfWidth - 0.35f, 0.045f, startZ);
        glVertex3f(roadHalfWidth - 0.20f, 0.045f, startZ);
        glVertex3f(roadHalfWidth - 0.20f, 0.045f, endZ);
        glVertex3f(roadHalfWidth - 0.35f, 0.045f, endZ);
    glEnd();
    glEnable(GL_LIGHTING);
}

void drawFinishLine(float z) {
    glDisable(GL_LIGHTING);
    for (int i = 0; i < 16; i++) {
        float x1 = -roadHalfWidth + i * 1.0f;
        float x2 = x1 + 1.0f;
        if (i % 2 == 0) glColor3f(1, 1, 1);
        else glColor3f(0, 0, 0);
        glBegin(GL_QUADS);
            glVertex3f(x1, 0.06f, z);
            glVertex3f(x2, 0.06f, z);
            glVertex3f(x2, 0.06f, z + 3.0f);
            glVertex3f(x1, 0.06f, z + 3.0f);
        glEnd();
    }
    glEnable(GL_LIGHTING);
    setMaterial(0.15f, 0.15f, 0.18f, 30.0f);

    glPushMatrix();
    glTranslatef(-roadHalfWidth - 0.5f, 3.2f, z + 1.5f);
    drawCubeScaled(0.5f, 6.4f, 0.5f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(roadHalfWidth + 0.5f, 3.2f, z + 1.5f);
    drawCubeScaled(0.5f, 6.4f, 0.5f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 6.6f, z + 1.5f);
    setMaterial(0.80f, 0.05f, 0.10f, 45.0f);
    drawCubeScaled(roadHalfWidth * 2.0f + 2.0f, 0.5f, 0.5f);
    glPopMatrix();
}

void drawRaceMarkers() {
    drawFinishLine(0.0f);
    drawFinishLine(raceLength);
    drawFinishLine(raceLength * 2.0f);
    drawFinishLine(finishDistance);
}

void drawBuilding(const Building& b) {
    if (b.z < cyclePos.z - 170.0f || b.z > cyclePos.z + 420.0f) return;

    glPushMatrix();
    glTranslatef(b.x, b.h * 0.5f, b.z);

    setMaterial(b.r, b.g, b.b, 30.0f);
    drawCubeScaled(b.w, b.h, b.d);

    glDisable(GL_LIGHTING);
    float faceX = b.x < 0 ? b.w * 0.5f + 0.01f : -b.w * 0.5f - 0.01f;
    for (float y = -b.h * 0.5f + 2.0f; y < b.h * 0.5f - 1.5f; y += 3.0f) {
        for (float z = -b.d * 0.5f + 1.0f; z < b.d * 0.5f - 1.0f; z += 2.4f) {
            if (nightMode) glColor3f(1.0f, 0.85f, 0.35f);
            else glColor3f(0.25f, 0.38f, 0.55f);
            glBegin(GL_QUADS);
                glVertex3f(faceX, y, z);
                glVertex3f(faceX, y + 1.1f, z);
                glVertex3f(faceX, y + 1.1f, z + 1.0f);
                glVertex3f(faceX, y, z + 1.0f);
            glEnd();
        }
    }
    glEnable(GL_LIGHTING);
    glPopMatrix();
}
void drawBuildings() {
    for (const auto& b : buildings) {
        drawBuilding(b);
    }
}
void drawTree(const Tree& t) {
    if (t.z < cyclePos.z - 160.0f || t.z > cyclePos.z + 380.0f) return;

    glPushMatrix();
    glTranslatef(t.x, 0.0f, t.z);
    glScalef(t.scale, t.scale, t.scale);
    setMaterial(0.45f, 0.25f, 0.10f, 15.0f);

    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    drawCylinder(0.18f, 2.1f, 16);
    glPopMatrix();
    setMaterial(0.08f, 0.42f, 0.17f, 18.0f);

    glPushMatrix();
    glTranslatef(0, 2.8f, 0);
    glutSolidSphere(0.95, 18, 18);
    glTranslatef(0, 0.65f, 0);
    glutSolidSphere(0.70, 18, 18);
    glPopMatrix();
    glPopMatrix();
}
void drawTrees() {
    for (const auto& t : trees) {
        drawTree(t);
    }
}

void drawStreetLight(float x, float z) {
    if (z < cyclePos.z - 150.0f || z > cyclePos.z + 380.0f) return;
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    setMaterial(0.15f, 0.15f, 0.16f, 25.0f);

    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    drawCylinder(0.08f, 5.5f, 16);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(x < 0 ? 0.75f : -0.75f, 5.3f, 0);
    glRotatef(90, 0, 0, 1);
    drawCylinder(0.05f, 0.9f, 14);
    glPopMatrix();

    glDisable(GL_LIGHTING);
    glPushMatrix();
    glTranslatef(x < 0 ? 1.18f : -1.18f, 5.15f, 0);
    if (nightMode) {
        glColor3f(1.0f, 0.95f, 0.55f);
        glutSolidSphere(0.16, 16, 16);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(1.0f, 0.95f, 0.45f, 0.18f);
        glutSolidSphere(0.70, 18, 18);
        glDisable(GL_BLEND);
    } else {
        glColor3f(0.85f, 0.85f, 0.75f);
        glutSolidSphere(0.12, 16, 16);
    }
    glPopMatrix();
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

void drawStreetLights() {
    float startZ = floor((cyclePos.z - 130.0f) / 30.0f) * 30.0f;
    for (float z = startZ; z < cyclePos.z + 380.0f; z += 30.0f) {
        drawStreetLight(-roadHalfWidth - 1.3f, z);
        drawStreetLight( roadHalfWidth + 1.3f, z + 15.0f);
    }
}

void drawCrystal(const Crystal& c) {
    if (c.collected) return;
    glPushMatrix();

    glTranslatef(
        c.pos.x,
        c.pos.y + 0.25f * std::sin(globalTime * 3.0f),
        c.pos.z
    );

    glRotatef(c.rotation, 0, 1, 0);
    glScalef(0.9f, 0.9f, 0.9f);

    setMaterial(0.0f, 0.9f, 1.0f, 100.0f);
    glutSolidOctahedron();

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    glColor4f(0.0f, 0.8f, 1.0f, 0.20f);
    glutSolidSphere(1.1, 18, 18);

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);

    glPopMatrix();
}

void drawCrystals() {
    for (const auto& c : crystals) {
        drawCrystal(c);
    }
}

void setupLighting() {
    GLfloat ambient[4];
    if (nightMode) {
        ambient[0] = 0.06f; ambient[1] = 0.07f; ambient[2] = 0.11f; ambient[3] = 1.0f;
    } else {
        ambient[0] = 0.32f; ambient[1] = 0.32f; ambient[2] = 0.34f; ambient[3] = 1.0f;
    }
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    GLfloat sunPos[] = {-40.0f, 80.0f, cyclePos.z - 40.0f, 1.0f};

    GLfloat sunDiff[4];
    GLfloat sunSpec[4];

    if (nightMode) {
        sunDiff[0] = 0.25f; sunDiff[1] = 0.28f; sunDiff[2] = 0.38f; sunDiff[3] = 1.0f;
        sunSpec[0] = 0.35f; sunSpec[1] = 0.38f; sunSpec[2] = 0.50f; sunSpec[3] = 1.0f;
    } else {
        sunDiff[0] = 0.95f; sunDiff[1] = 0.95f; sunDiff[2] = 0.88f; sunDiff[3] = 1.0f;
        sunSpec[0] = 1.0f; sunSpec[1] = 1.0f; sunSpec[2] = 1.0f; sunSpec[3] = 1.0f;
    }

    glLightfv(GL_LIGHT0, GL_POSITION, sunPos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, sunDiff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, sunSpec);
    glEnable(GL_LIGHT0);

    if (nightMode) {
        float yaw = degToRad(cycleYaw);
        GLfloat headPos[] = {
            cyclePos.x + std::sin(yaw) * 1.9f,
            0.75f,
            cyclePos.z + std::cos(yaw) * 1.9f,
            1.0f
        };
        GLfloat headDir[] = {
            std::sin(yaw),
            -0.12f,
            std::cos(yaw)
        };
        GLfloat headDiff[] = {1.0f, 0.95f, 0.70f, 1.0f};
        glLightfv(GL_LIGHT1, GL_POSITION, headPos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, headDir);
        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 26.0f);
        glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 18.0f);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, headDiff);
        glLightfv(GL_LIGHT1, GL_SPECULAR, headDiff);
        glEnable(GL_LIGHT1);
    } else {
        glDisable(GL_LIGHT1);
    }
}

void updateCamera() {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float yaw = degToRad(cycleYaw + cameraYawOffset);
    float forwardX = std::sin(degToRad(cycleYaw));
    float forwardZ = std::cos(degToRad(cycleYaw));

    if (cameraMode == 0) {
        float pitch = degToRad(cameraPitch);

        float cx = cyclePos.x - std::sin(yaw) * cameraDistance;
        float cy = cyclePos.y + 4.2f + cameraDistance * std::sin(pitch);
        float cz = cyclePos.z - std::cos(yaw) * cameraDistance;

        gluLookAt(
            cx, cy, cz,
            cyclePos.x + forwardX * 8.0f,
            cyclePos.y + 1.2f,
            cyclePos.z + forwardZ * 8.0f,
            0, 1, 0
        );
    }
    else if (cameraMode == 1) {
        gluLookAt(
            cyclePos.x + forwardX * 0.8f,
            cyclePos.y + 1.55f,
            cyclePos.z + forwardZ * 0.8f,
            cyclePos.x + forwardX * 18.0f,
            cyclePos.y + 1.4f,
            cyclePos.z + forwardZ * 18.0f,
            0, 1, 0
        );
    }
    else if (cameraMode == 2) {
        gluLookAt(
            cyclePos.x,
            45.0f,
            cyclePos.z - 2.0f,
            cyclePos.x,
            0.0f,
            cyclePos.z + 10.0f,
            0, 0, -1
        );
    }
    else {
        float orbit = globalTime * 0.35f;

        gluLookAt(
            cyclePos.x + std::sin(orbit) * 22.0f,
            8.0f,
            cyclePos.z - 18.0f + std::cos(orbit) * 12.0f,
            cyclePos.x,
            1.2f,
            cyclePos.z + 8.0f,
            0, 1, 0
        );
    }
}

void drawHUD() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    gluOrtho2D(0, winW, 0, winH);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glColor3f(1.0f, 1.0f, 1.0f);

    float speedKmh = fabs(cycleSpeed) * 5.0f;
    int currentLap = 1;

    string camName = "Chase";
    if (cameraMode == 1) camName = "Hood";
    else if (cameraMode == 2) camName = "Top";
    else if (cameraMode == 3) camName = "Cinematic";

    drawBitmapText2D(18, winH - 25, "OpenGL FreeGLUT: 3D Bicycle Game");

    drawBitmapText2D(
        18,
        winH - 48,
        "Speed: " + toText(speedKmh, 0) + " km/h " +
        "    Crystals: " + toTextInt(crystalsCollected) +
        "    Camera: " + camName
    );

    float progress = clampValue(bestZ / finishDistance, 0.0f, 1.0f);
    glColor3f(0.2f, 0.2f, 0.25f);
    glBegin(GL_QUADS);
        glVertex2f(18, winH - 75);
        glVertex2f(318, winH - 75);
        glVertex2f(318, winH - 63);
        glVertex2f(18, winH - 63);
    glEnd();

    glColor3f(0.0f, 0.85f, 1.0f);
    glBegin(GL_QUADS);
        glVertex2f(18, winH - 75);
        glVertex2f(18 + 300 * progress, winH - 75);
        glVertex2f(18 + 300 * progress, winH - 63);
        glVertex2f(18, winH - 63);
    glEnd();

    glColor3f(1.0f, 1.0f, 1.0f);
    drawBitmapText2D(20, 40, "W/S: forward/backward    A/D: move left/right relative to cycle    Left/Right Arrow: turn");
    drawBitmapText2D(20, 60, "Mouse Left: rotate chase camera    Mouse Right/Wheel: zoom");

    if (paused && !raceWon) {
        glColor3f(1.0f, 0.9f, 0.25f);
        drawBitmapText2D(winW / 2 - 45, winH / 2, "PAUSED");
    }
    if (raceWon) {
        glColor3f(0.0f, 1.0f, 0.45f);
        drawBitmapText2D(winW / 2 - 90, winH / 2 + 15, "RACE COMPLETE");
        drawBitmapText2D(winW / 2 - 145, winH / 2 - 10, "Press R to restart.");
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void updatePlayercycle(float dt) {
    if (paused || raceWon || raceOver) return;

    float acceleration = 34.0f;
    float brakePower = 48.0f;
    float friction = 10.0f;
    float turnSpeed = 95.0f;
    float sideMoveSpeed = 9.0f;
    bool nitroActive = false;
    float currentMaxSpeed = nitroActive ? 70.0f : maxForwardSpeed;
    cycleSpeed = clampValue(cycleSpeed, maxReverseSpeed, currentMaxSpeed);

    if (keys['w'] || keys['W']) {
        cycleSpeed += acceleration * dt;
    }
    if (keys['s'] || keys['S']) {
        cycleSpeed -= brakePower * dt;
    }
    if (keys[' ']) {
        if (cycleSpeed > 0) cycleSpeed -= brakePower * 1.4f * dt;
        else if (cycleSpeed < 0) cycleSpeed += brakePower * 1.4f * dt;
    }
    if (!(keys['w'] || keys['W']) && !(keys['s'] || keys['S'])) {
        if (cycleSpeed > 0) {
            cycleSpeed -= friction * dt;
            if (cycleSpeed < 0) cycleSpeed = 0;
        } else if (cycleSpeed < 0) {
            cycleSpeed += friction * dt;
            if (cycleSpeed > 0) cycleSpeed = 0;
        }
    }
    cycleSpeed = clampValue(cycleSpeed, maxReverseSpeed, currentMaxSpeed);
    float speedFactor = clampValue(std::fabs(cycleSpeed) / maxForwardSpeed, 0.25f, 1.25f);
    if (specialKeys[GLUT_KEY_LEFT]) {
        cycleYaw += turnSpeed * speedFactor * dt;
    }
    if (specialKeys[GLUT_KEY_RIGHT]) {
        cycleYaw -= turnSpeed * speedFactor * dt;
    }
    float yaw = degToRad(cycleYaw);
    Vec3 forward = {
        sin(yaw),
        0.0f,
        cos(yaw)
    };
    Vec3 right = {
        cos(yaw),
        0.0f,
        sin(yaw)
    };
    cyclePos.x += forward.x * cycleSpeed * dt;
    cyclePos.z += forward.z * cycleSpeed * dt;
    float sideInput = 0.0f;

    if (keys['a'] || keys['A']) sideInput += 1.0f;
    if (keys['d'] || keys['D']) sideInput -= 1.0f;
    cyclePos.x += right.x * sideInput * sideMoveSpeed * dt;
    cyclePos.z += right.z * sideInput * sideMoveSpeed * dt;
    if (cyclePos.x < -roadHalfWidth + 1.0f) {
        cyclePos.x = -roadHalfWidth + 1.0f;
    }
    if (cyclePos.x > roadHalfWidth - 1.0f) {
        cyclePos.x = roadHalfWidth - 1.0f;
    }
    if (cyclePos.z < 0.0f) {
        cyclePos.z = 0.0f;
        cycleSpeed = max(0.0f, cycleSpeed);
    }
    if (cyclePos.z > bestZ) {
        bestZ = cyclePos.z;
    }
    if (bestZ >= finishDistance) {
        raceWon = true;
        cycleSpeed = 0.0f;
    }
}
void updateCrystals(float dt) {
    for (auto& c : crystals) {
        if (c.collected) continue;
        c.rotation += 120.0f * dt;
        if (c.rotation > 360.0f)
            c.rotation -= 360.0f;
        float d = distance2D(
            cyclePos.x,
            cyclePos.z,
            c.pos.x,
            c.pos.z
        );
        if (d < 2.0f) {
            c.collected = true;
            crystalsCollected++;
        }
    }
}

void updateGame(float dt) {
    if (!paused && !raceWon && !raceOver) {
        gameTime += dt;
    }
    globalTime += dt;
    updatePlayercycle(dt);
    updateCrystals(dt);}

void display() {
    if (nightMode) {
        glClearColor(0.02f, 0.025f, 0.06f, 1.0f);
    } else {
        glClearColor(0.55f, 0.78f, 0.96f, 1.0f);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)winW / (double)winH, 0.1, 900.0);
    updateCamera();
    setupLighting();
    drawSky();
    drawGround();
    drawRoad();
    drawRaceMarkers();
    drawBuildings();
    drawTrees();
    drawStreetLights();
    drawCrystals();
    drawPlayerCycle();
    drawHUD();
    glutSwapBuffers();
}

void idle() {
    static int previousTime = glutGet(GLUT_ELAPSED_TIME);
    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    float dt = (currentTime - previousTime) / 1000.0f;
    previousTime = currentTime;
    if (dt > 0.05f) dt = 0.05f;
    updateGame(dt);
    glutPostRedisplay();}

void keyboardDown(unsigned char key, int x, int y) {
    keys[key] = true;
    switch (key) {
        case 27:
            exit(0);
            break;
        case 'p':
        case 'P':
            if (!raceWon && !raceOver) {
                paused = !paused;
            }
            break;
        case 'c':
        case 'C':
            cameraMode = (cameraMode + 1) % 4;
            break;
        case 'n':
        case 'N':
            nightMode = !nightMode;
            break;
        case 'r':
        case 'R':
            resetGame();
            break;
    }
}
void keyboardUp(unsigned char key, int x, int y) {
    keys[key] = false;}
void specialDown(int key, int x, int y) {
    specialKeys[key] = true;}
void specialUp(int key, int x, int y) {
    specialKeys[key] = false;}

void mouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        leftMouseDown = (state == GLUT_DOWN);
    }
    if (button == GLUT_RIGHT_BUTTON) {
        rightMouseDown = (state == GLUT_DOWN);
    }
    if (button == 3 && state == GLUT_DOWN) {
        cameraDistance -= 1.0f;
        cameraDistance = clampValue(cameraDistance, 7.0f, 35.0f);
    }
    if (button == 4 && state == GLUT_DOWN) {
        cameraDistance += 1.0f;
        cameraDistance = clampValue(cameraDistance, 7.0f, 35.0f);
    }
    lastMouseX = x;
    lastMouseY = y;
}

void mouseMotion(int x, int y) {
    int dx = x - lastMouseX;
    int dy = y - lastMouseY;
    if (leftMouseDown && cameraMode == 0) {
        cameraYawOffset += dx * 0.35f;
        cameraPitch += dy * 0.22f;
        cameraPitch = clampValue(cameraPitch, -5.0f, 65.0f);
    }
    if (rightMouseDown && cameraMode == 0) {
        cameraDistance += dy * 0.06f;
        cameraDistance = clampValue(cameraDistance, 7.0f, 35.0f);
    }
    lastMouseX = x;
    lastMouseY = y;
}

void initOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

int main(int argc, char** argv) {
    srand((unsigned int)time(nullptr));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("OpenGL FreeGLUT: 3D Bicycle Game");
    initOpenGL();
    resetGame();
    glutDisplayFunc(display);
    glutIdleFunc(idle);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    glutMainLoop();
    return 0;
}
