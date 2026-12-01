/*
 * ==============================================================================
 * PROYEK AKHIR PRAKTIKUM GRAFIKA KOMPUTER
 * JUDUL: Abyss Explorer: Deep Sea Adventure
 *
 * TIM PENGEMBANG:
 * 1. Frito Radestya S.        (241401030) - Pemodelan 3D & Pencahayaan (Kapal, Peti, Spotlight)
 * 2. Muhammad Al Farel Azhar (241401009) - Navigasi & Biota Laut (Ikan, Karang, Batu, Gelembung)
 *
 * S-1 Ilmu Komputer - Universitas Sumatera Utara
 * Dosen Pengampu: Herriance, S.T., M.Kom.
 * ==============================================================================
 */

#define _CRT_SECURE_NO_WARNINGS
#include <freeglut.h>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <cstring>

// Definisi Konstanta Matematika & Batas Sungai Samudra
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

const float DEG2RAD = M_PI / 180.0f;
const float RAD2DEG = 180.0f / M_PI;

const float OCEAN_CEILING   =  10.0f;
const float OCEAN_FLOOR     = -22.0f;
const float RIVER_START_Z   =  22.0f;  // Titik awal ekspedisi di Hulu Sungai Bawah Laut
const float RIVER_HEADWALL  =  35.0f;  // Batas tebing hulu di belakang kapal
const float MAX_HULL_HP     = 100.0f;  // Kapasitas penuh ketahanan lambung kapal selam

// ==============================================================================
// STRUKTUR DATA, STATE PERMAINAN & SISTEM UI/UX
// ==============================================================================

enum GameState {
    STATE_MENU = 0,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAMEOVER
};

enum ModalType {
    MODAL_NONE = 0,
    MODAL_CONTROLS,
    MODAL_CREDITS
};

enum TextAlign {
    ALIGN_LEFT = 0,
    ALIGN_CENTER,
    ALIGN_RIGHT
};

struct Color4 {
    float r, g, b, a;
};

struct UIButtonRect {
    int   id;
    float x, y, w, h;
};

// Kapal Selam (Submarine) State
struct Submarine {
    float x, y, z;          // Posisi di alur sungai bawah laut
    float yaw;              // Rotasi hadap (kiri/kanan)
    float pitch;            // Rotasi menukik / mendongak
    float roll;             // Kemiringan lateral manual (Q/E)
    float bankRoll;         // Kemiringan dinamis saat berbelok
    float speed;            // Kecepatan gerak
    float propAngle;        // Rotasi sudut baling-baling
    float scale;            // Skala lokal kapal (PageUp / PageDown)
    float hullIntegrity;    // Ketahanan lambung kapal selam (0.0 - 100.0)
    float hullDisplayLag;   // Efek bar trauma putih/merah tertunda saat kena damage
    bool  spotlightOn;      // Status lampu sorot (F1)
    bool  isBoosting;       // Status tombol Space
} sub;

// Partikel Gelembung 3D
struct Bubble {
    float x, y, z;
    float vx, vy, vz;
    float size;
    float maxScale;
    float wobblePhase;
    float rotAngle;         // Sudut rotasi 3D partikel (glRotatef)
    float rotSpeed;         // Kecepatan rotasi partikel
    float rotAxisX;         // Komponen sumbu rotasi X
    float rotAxisY;         // Komponen sumbu rotasi Y
    float rotAxisZ;         // Komponen sumbu rotasi Z
    bool  active;
};
const int MAX_BUBBLES = 140;
Bubble bubbles[MAX_BUBBLES];

// Partikel Garis Arus Sungai Bawah Laut (Visualisasi Aliran Eksplorasi)
struct CurrentStreak {
    float z;
    float lateralFrac;      // -0.75 .. +0.75 dari lebar sungai
    float y;
    float speed;
    float length;
};
const int NUM_STREAKS = 42;
CurrentStreak riverStreaks[NUM_STREAKS];

// Biota Laut: Ikan Patroli Sungai
struct Fish {
    float centerX, centerY, centerZ;
    float radiusX, radiusZ;
    float currentAngle;
    float speed;
    float vertAmplitude;
    float vertSpeed;
    float tailWagPhase;
    float colorR, colorG, colorB;
    float sizeScale;
    float posX, posY, posZ;
    float yaw;
};
const int NUM_FISH = 12;
Fish schoolOfFish[NUM_FISH];

// Biota Laut: Terumbu Karang di Sepanjang Alur Sungai
struct Coral {
    float x, y, z;
    float lateralFrac;
    float heightScale;
    float rotY;
    float colorR, colorG, colorB;
};
const int NUM_CORALS = 16;
Coral corals[NUM_CORALS];

// Palet 8 Warna Terumbu Karang Sesuai Rancangan Proposal
const float CORAL_PALETTE[8][3] = {
    { 0.95f, 0.35f, 0.45f }, // Merah Muda
    { 0.20f, 0.85f, 0.70f }, // Cyan
    { 0.95f, 0.60f, 0.15f }, // Jingga Emas
    { 0.75f, 0.25f, 0.90f }, // Violet
    { 0.25f, 0.90f, 0.40f }, // Hijau Neon
    { 0.95f, 0.40f, 0.60f }, // Magenta
    { 0.85f, 0.80f, 0.20f }, // Kuning Terang
    { 0.30f, 0.65f, 0.95f }  // Biru Laut
};

// Formasi Batu Tebing & Batu Rintangan Dasar Sungai
struct SeaRock {
    float x, y, z;
    float sideSign;         // -1 tebing kiri, +1 tebing kanan, 0 batu rintangan tengah sungai
    float channelOffset;
    float rotX, rotY, rotZ;
    float scaleX, scaleY, scaleZ;
    bool  isHazard;
};
const int NUM_ROCKS = 40;
SeaRock rocks[NUM_ROCKS];

// Peti Harta Karun (Treasure Chest)
struct TreasureChest {
    float x, y, z;
    float spinAngle;
    float pulseTime;
    bool  collected;
} chest;

// Status & Pengaturan Kamera
enum CameraMode { CAM_CHASE, CAM_ORBIT };
CameraMode currentCamMode = CAM_CHASE;
float orbitYaw    = 45.0f;
float orbitPitch  = 22.0f;
float orbitDist   = 16.5f;
float chaseZoom   = 1.0f;

// Smooth Camera & Screen Shake State
bool  camInitialized = false;
float camPosX = 0.0f, camPosY = -6.0f, camPosZ = 30.0f;
float camLookX = 0.0f, camLookY = -10.0f, camLookZ = 10.0f;
float screenShakeTimer = 0.0f;
float screenShakeMag   = 0.0f;

// Proyeksi 3D ke 2D untuk Penanda Target Peti Harta Karun
bool  chestOnScreen = false;
float chestScreenX  = 0.0f;
float chestScreenY  = 0.0f;

// Pengaturan Skala Global & Biota
float globalScale     = 1.0f;  // Kontrol tombol + dan -
float marineLifeScale = 1.0f;  // Kontrol Home dan End
float envRotation     = 0.0f;  // Kontrol Q / E untuk rotasi batu & roll
float scaleHighlightTimer = 0.0f;

// Game Mechanics, Eksplorasi Sungai & Telemetri
GameState currentState       = STATE_MENU;
ModalType activeModal        = MODAL_NONE;
int   menuSelectedIndex      = 0;
int   pauseSelectedIndex     = 0;
int   gameOverSelectedIndex  = 0;
bool  cinematicHudHidden     = false;

int   treasuresCollected     = 0;
float maxDistanceExplored    = 0.0f;  // Jarak terjauh menelusuri sungai (meter)
bool  fishCollisionAlert     = false;
int   fishCollisionCount     = 0;
float collisionPenaltyTimer  = 0.0f;
float collisionCooldownTimer = 0.0f;
float wallDamageCooldown     = 0.0f;
float damageFlashTimer       = 0.0f;
bool  isPenalized            = false;
char  gameOverReason[96]     = "Ketahanan lambung habis akibat benturan beruntun";

float globalAnimTime  = 0.0f;
float sessionPlayTime = 0.0f;
float sonarSweepAngle = 0.0f;

// Efek Notifikasi / Toast Banner Modern
char  toastMessage[128] = "";
float toastTimer        = 0.0f;
float toastDuration     = 2.5f;
Color4 toastAccent      = { 0.18f, 0.90f, 1.0f, 1.0f };
float pickupFlashTimer  = 0.0f;

// Input State (Continuous Smooth Control + Mouse UX)
bool  normalKeyState[256]  = { false };
bool  specialKeyState[256] = { false };
float mouseUIX = -1000.0f;
float mouseUIY = -1000.0f;
bool  mouseDraggingOrbit = false;
int   lastMouseRawX = 0;
int   lastMouseRawY = 0;
int   hoveredButtonId = -1;
std::vector<UIButtonRect> activeButtons;

// ID Tombol Interaktif UI
enum UIButtonID {
    BTN_MENU_PLAY = 100,
    BTN_MENU_CONTROLS,
    BTN_MENU_CREDITS,
    BTN_MENU_EXIT,

    BTN_PAUSE_RESUME = 200,
    BTN_PAUSE_RESET,
    BTN_PAUSE_CONTROLS,
    BTN_PAUSE_MAINMENU,
    BTN_PAUSE_EXIT,

    BTN_GAMEOVER_RETRY = 250,
    BTN_GAMEOVER_MAINMENU,
    BTN_GAMEOVER_EXIT,

    BTN_MODAL_CLOSE = 300,

    BTN_HUD_PAUSE = 400,
    BTN_HUD_CONTROLS,
    BTN_HUD_CREDITS,
    BTN_HUD_SPOTLIGHT,
    BTN_HUD_CAMERA
};

// Window Properties
int windowWidth  = 1280;
int windowHeight = 720;

// ==============================================================================
// PALET WARNA DESAIN GRAFIS (DEEP ABYSSAL SCI-FI UI PALETTE)
// ==============================================================================
const Color4 COL_PANEL_TOP    = { 0.024f, 0.090f, 0.165f, 0.88f };
const Color4 COL_PANEL_BOT    = { 0.012f, 0.048f, 0.098f, 0.92f };
const Color4 COL_CYAN_NEON    = { 0.160f, 0.890f, 1.000f, 1.00f };
const Color4 COL_CYAN_DIM     = { 0.100f, 0.480f, 0.650f, 0.65f };
const Color4 COL_GOLD_BRIGHT  = { 1.000f, 0.820f, 0.220f, 1.00f };
const Color4 COL_EMERALD      = { 0.180f, 0.950f, 0.580f, 1.00f };
const Color4 COL_CRIMSON      = { 1.000f, 0.240f, 0.300f, 1.00f };
const Color4 COL_AMBER        = { 1.000f, 0.600f, 0.160f, 1.00f };
const Color4 COL_TEXT_MAIN    = { 0.930f, 0.970f, 1.000f, 1.00f };
const Color4 COL_TEXT_MUTED   = { 0.580f, 0.730f, 0.840f, 1.00f };

// ==============================================================================
// FUNGSI MATEMATIKA ALUR SUNGAI BAWAH LAUT (WINDING RIVER CANYON TOPOLOGY)
// ==============================================================================

float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

float lerpf(float a, float b, float t) {
    return a + (b - a) * clampf(t, 0.0f, 1.0f);
}

// Titik Tengah Alur Sungai Berkelok S-Curve Sepanjang Sumbu -Z
float getRiverCenterX(float z) {
    return 26.0f * sinf(z * 0.025f) + 11.5f * sinf(z * 0.056f + 1.1f);
}

// Turunan dX/dZ untuk menghitung arah tangen arus sungai
float getRiverSlopeX(float z) {
    return 26.0f * 0.025f * cosf(z * 0.025f) + 11.5f * 0.056f * cosf(z * 0.056f + 1.1f);
}

// Setengah Lebar Dasar Sungai (Menyempit di Jeram Ngarai, Melebar di Laguna Karang)
float getRiverHalfWidth(float z) {
    return 14.2f + 3.0f * sinf(z * 0.042f + 0.7f);
}

// Kedalaman Dasar Sungai pada Posisi Z
float getRiverFloorY(float z) {
    return OCEAN_FLOOR + 1.1f * sinf(z * 0.085f);
}

// Arah Yaw Mengikuti Aliran Hilir Sungai (-Z)
float getRiverDownstreamYaw(float z) {
    float dx = getRiverCenterX(z - 2.0f) - getRiverCenterX(z);
    float yaw = atan2f(dx, -2.0f) * RAD2DEG;
    if (yaw < 0.0f) yaw += 360.0f;
    return yaw;
}

// Nama Zona Eksplorasi Berdasarkan Jarak Jelajah Sungai
const char* getRiverZoneName(float distMeters) {
    if (distMeters < 110.0f) return "ZONA 1: HULU SUNGAI KARANG";
    if (distMeters < 260.0f) return "ZONA 2: JERAM NGARAI SEMPIT";
    if (distMeters < 450.0f) return "ZONA 3: ARUS BIOLUMINESCENT";
    return "ZONA 4: PALUNG SUNGAI ABYSSAL";
}

void triggerToast(const char* msg, Color4 accent, float duration = 2.4f) {
    snprintf(toastMessage, sizeof(toastMessage), "%s", msg);
    toastAccent   = accent;
    toastDuration = duration;
    toastTimer    = duration;
}

void triggerCameraShake(float magnitude, float duration) {
    if (magnitude > screenShakeMag || screenShakeTimer <= 0.0f) {
        screenShakeMag = magnitude;
    }
    if (duration > screenShakeTimer) {
        screenShakeTimer = duration;
    }
}

bool isPointInRect(float px, float py, float rx, float ry, float rw, float rh) {
    return (px >= rx && px <= rx + rw && py >= ry && py <= ry + rh);
}

void registerButton(int id, float x, float y, float w, float h) {
    UIButtonRect b = { id, x, y, w, h };
    activeButtons.push_back(b);
    if (isPointInRect(mouseUIX, mouseUIY, x, y, w, h)) {
        hoveredButtonId = id;
    }
}

// ==============================================================================
// PENEMPATAN PROSEDURAL OBJEK SEPANJANG ALUR SUNGAI & DAMAGE HANDLER
// ==============================================================================

void clearInputStates() {
    memset(normalKeyState, 0, sizeof(normalKeyState));
    memset(specialKeyState, 0, sizeof(specialKeyState));
    sub.isBoosting = false;
}

void placeCoralAtZ(int idx, float z) {
    corals[idx].z = z;
    float cX = getRiverCenterX(z);
    float hW = getRiverHalfWidth(z);
    corals[idx].x = cX + corals[idx].lateralFrac * (hW * 0.75f);
    corals[idx].y = getRiverFloorY(z);
}

void placeRockAtZ(int idx, float z) {
    rocks[idx].z = z;
    float cX = getRiverCenterX(z);
    float hW = getRiverHalfWidth(z);
    float fY = getRiverFloorY(z);

    if (rocks[idx].isHazard) {
        // Batu Rintangan di Dalam Alur Sungai (Bisa ditabrak bila menyelam rendah!)
        rocks[idx].x = cX + rocks[idx].channelOffset * (hW * 0.52f);
        rocks[idx].y = fY + 1.6f;
    } else {
        // Batu Tebing Kiri & Kanan Sungai
        rocks[idx].x = cX + rocks[idx].sideSign * (hW + 0.6f + fabsf(rocks[idx].channelOffset) * 2.2f);
        rocks[idx].y = fY + 2.2f + ((idx % 3) * 2.8f);
    }
}

void placeFishAtZ(int idx, float z) {
    schoolOfFish[idx].centerZ = z;
    schoolOfFish[idx].centerX = getRiverCenterX(z);
    float hW = getRiverHalfWidth(z);
    schoolOfFish[idx].radiusX = clampf(hW * 0.55f, 5.5f, 9.8f);
    schoolOfFish[idx].radiusZ = 4.5f + (idx % 3) * 1.8f;
    schoolOfFish[idx].centerY = -14.5f + (idx % 4) * 2.6f;
}

// Menempatkan Peti Harta Karun Lebih Jauh ke Hilir Sungai (Mendorong Eksplorasi!)
void spawnNextRiverTreasure(bool firstSpawn) {
    float stepDist = firstSpawn ? 44.0f : (52.0f + (rand() % 28));
    chest.z = sub.z - stepDist;
    float cX = getRiverCenterX(chest.z);
    float hW = getRiverHalfWidth(chest.z);
    float randFrac = ((rand() % 100) / 100.0f - 0.5f) * 1.1f; // -0.55 .. +0.55 lebar sungai
    chest.x = cX + randFrac * hW;
    chest.y = getRiverFloorY(chest.z) + 1.2f;
    chest.spinAngle = 0.0f;
    chest.pulseTime = 0.0f;
    chest.collected = false;
}

// Fungsi Terpusat Kerusakan Ketahanan Kapal Selam (Hull Integrity Damage)
void applySubmarineDamage(float amount, const char* alertText, const char* fatalReason) {
    if (currentState != STATE_PLAYING) return;

    sub.hullIntegrity -= amount;
    damageFlashTimer = 0.70f;
    triggerCameraShake(0.55f + amount * 0.02f, 0.42f);

    if (sub.hullIntegrity <= 0.0f) {
        sub.hullIntegrity = 0.0f;
        sub.speed = 0.0f;
        clearInputStates();
        snprintf(gameOverReason, sizeof(gameOverReason), "%s", fatalReason);
        gameOverSelectedIndex = 0;
        currentState = STATE_GAMEOVER;
    } else {
        triggerToast(alertText, COL_CRIMSON, 2.3f);
    }
}

void initGame() {
    // Reset Kapal Selam di Hulu Sungai Menghadap Hilir
    sub.z = RIVER_START_Z;
    sub.x = getRiverCenterX(sub.z);
    sub.y = -10.5f;
    sub.yaw = getRiverDownstreamYaw(sub.z);
    sub.pitch = 0.0f;
    sub.roll = 0.0f;
    sub.bankRoll = 0.0f;
    sub.speed = 0.0f;
    sub.propAngle = 0.0f;
    sub.scale = 1.0f;
    sub.hullIntegrity  = MAX_HULL_HP;
    sub.hullDisplayLag = MAX_HULL_HP;
    sub.spotlightOn = true;
    sub.isBoosting = false;

    // Reset Skala
    globalScale = 1.0f;
    marineLifeScale = 1.0f;
    envRotation = 0.0f;
    scaleHighlightTimer = 0.0f;

    // Reset Skor, Eksplorasi & Kamera
    treasuresCollected     = 0;
    maxDistanceExplored    = 0.0f;
    fishCollisionCount     = 0;
    fishCollisionAlert     = false;
    isPenalized            = false;
    collisionPenaltyTimer  = 0.0f;
    collisionCooldownTimer = 0.0f;
    wallDamageCooldown     = 0.0f;
    damageFlashTimer       = 0.0f;
    screenShakeTimer       = 0.0f;
    sessionPlayTime        = 0.0f;
    pickupFlashTimer       = 0.0f;
    toastTimer             = 0.0f;

    currentCamMode = CAM_CHASE;
    orbitYaw   = sub.yaw + 180.0f;
    orbitPitch = 22.0f;
    orbitDist  = 16.5f;
    chaseZoom  = 1.0f;
    camInitialized = false;

    clearInputStates();

    // Tempatkan Peti Pertama di Hilir Sungai
    spawnNextRiverTreasure(true);

    // Inisialisasi Partikel Gelembung Mengikuti Koridor Sungai
    for (int i = 0; i < MAX_BUBBLES; i++) {
        float bz = sub.z + 25.0f - (rand() % 1300) / 10.0f;
        float cX = getRiverCenterX(bz);
        float hW = getRiverHalfWidth(bz);
        bubbles[i].z = bz;
        bubbles[i].x = cX + (((rand() % 200) / 100.0f) - 1.0f) * hW;
        bubbles[i].y = OCEAN_FLOOR + ((rand() % 1000) / 30.0f);
        bubbles[i].vx = ((rand() % 100) - 50) / 5000.0f;
        bubbles[i].vy = 0.05f + (rand() % 100) / 1200.0f;
        bubbles[i].vz = -0.015f - (rand() % 50) / 4000.0f; // Sedikit terbawa arus hilir sungai
        bubbles[i].size = 0.11f + (rand() % 100) / 520.0f;
        bubbles[i].maxScale = 1.6f + (rand() % 100) / 100.0f;
        bubbles[i].wobblePhase = (rand() % 360) * DEG2RAD;
        bubbles[i].rotAngle = (float)(rand() % 360);
        bubbles[i].rotSpeed = 45.0f + (rand() % 75);
        bubbles[i].rotAxisX = 0.3f + (rand() % 100) / 140.0f;
        bubbles[i].rotAxisY = 0.6f + (rand() % 100) / 120.0f;
        bubbles[i].rotAxisZ = 0.2f + (rand() % 100) / 150.0f;
        bubbles[i].active = true;
    }

    // Inisialisasi Garis Aliran Arus Sungai (Flow Streaks)
    for (int i = 0; i < NUM_STREAKS; i++) {
        riverStreaks[i].z = sub.z + 20.0f - (i * 3.6f);
        riverStreaks[i].lateralFrac = (((i * 37) % 100) / 50.0f - 1.0f) * 0.72f;
        riverStreaks[i].y = -18.0f + (i % 6) * 3.8f;
        riverStreaks[i].speed = 5.5f + (i % 4) * 1.6f;
        riverStreaks[i].length = 2.8f + (i % 3) * 1.2f;
    }

    // Inisialisasi Terumbu Karang Sepanjang Sungai (16 Rumpun, 8 Warna Proposal)
    for (int i = 0; i < NUM_CORALS; i++) {
        int cIdx = i % 8;
        corals[i].colorR = CORAL_PALETTE[cIdx][0];
        corals[i].colorG = CORAL_PALETTE[cIdx][1];
        corals[i].colorB = CORAL_PALETTE[cIdx][2];
        corals[i].heightScale = 0.95f + (i % 5) * 0.14f;
        corals[i].rotY = (float)(i * 45);
        corals[i].lateralFrac = ((i % 2 == 0) ? -1.0f : 1.0f) * (0.32f + (i % 4) * 0.15f);
        placeCoralAtZ(i, RIVER_START_Z + 10.0f - i * 11.0f);
    }

    // Inisialisasi Kawanan Ikan Patroli di Sepanjang Kelokan Sungai
    for (int i = 0; i < NUM_FISH; i++) {
        schoolOfFish[i].currentAngle = (i * 55.0f) * DEG2RAD;
        schoolOfFish[i].speed = 0.018f + (i % 4) * 0.004f;
        schoolOfFish[i].vertAmplitude = 1.1f + (i % 3) * 0.35f;
        schoolOfFish[i].vertSpeed = 1.5f + (i % 3) * 0.4f;
        schoolOfFish[i].tailWagPhase = (float)(i * 40);
        schoolOfFish[i].sizeScale = 0.90f + (i % 3) * 0.12f;

        if (i % 3 == 0) {
            schoolOfFish[i].colorR = 0.15f; schoolOfFish[i].colorG = 0.72f; schoolOfFish[i].colorB = 1.00f;
        } else if (i % 3 == 1) {
            schoolOfFish[i].colorR = 1.00f; schoolOfFish[i].colorG = 0.50f; schoolOfFish[i].colorB = 0.14f;
        } else {
            schoolOfFish[i].colorR = 0.88f; schoolOfFish[i].colorG = 0.22f; schoolOfFish[i].colorB = 0.75f;
        }
        placeFishAtZ(i, RIVER_START_Z - 14.0f - i * 14.0f);
    }

    // Inisialisasi Batu Tebing Sungai & Batu Rintangan Dasar Sungai
    for (int i = 0; i < NUM_ROCKS; i++) {
        rocks[i].isHazard = (i % 5 == 2); // Setiap batu ke-5 menjadi rintangan di dasar alur sungai!
        rocks[i].sideSign = (i % 2 == 0) ? -1.0f : 1.0f;
        rocks[i].channelOffset = (((i * 29) % 100) / 50.0f - 1.0f);
        rocks[i].rotX = (float)(rand() % 45);
        rocks[i].rotY = (float)(rand() % 360);
        rocks[i].rotZ = (float)(rand() % 45);
        if (rocks[i].isHazard) {
            rocks[i].scaleX = 1.9f + (rand() % 90) / 100.0f;
            rocks[i].scaleY = 2.1f + (rand() % 110) / 100.0f;
            rocks[i].scaleZ = 1.9f + (rand() % 90) / 100.0f;
        } else {
            rocks[i].scaleX = 2.6f + (rand() % 180) / 100.0f;
            rocks[i].scaleY = 3.5f + (rand() % 280) / 100.0f;
            rocks[i].scaleZ = 2.4f + (rand() % 180) / 100.0f;
        }
        placeRockAtZ(i, RIVER_START_Z + 22.0f - i * 4.4f);
    }
}

void initOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

    // Kabut Sungai Laut Dalam (Membuat tikungan sungai di kejauhan tampak misterius!)
    glEnable(GL_FOG);
    GLfloat fogColor[4] = { 0.012f, 0.068f, 0.145f, 1.0f };
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_DENSITY, 0.021f);
    glHint(GL_FOG_HINT, GL_NICEST);
    glClearColor(fogColor[0], fogColor[1], fogColor[2], 1.0f);

    // GL_LIGHT0: Cahaya Permukaan Sungai Samudra
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    GLfloat light0_ambient[]  = { 0.10f, 0.18f, 0.27f, 1.0f };
    GLfloat light0_diffuse[]  = { 0.30f, 0.58f, 0.74f, 1.0f };
    GLfloat light0_specular[] = { 0.42f, 0.70f, 0.82f, 1.0f };
    GLfloat light0_pos[]      = { 10.0f, 42.0f, 15.0f, 0.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT,  light0_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  light0_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0_specular);
    glLightfv(GL_LIGHT0, GL_POSITION, light0_pos);

    // GL_LIGHT1: Lampu Sorot Kapal Selam (Menyorot Tebing Sungai Berkelok)
    glEnable(GL_LIGHT1);
    GLfloat light1_ambient[]  = { 0.05f, 0.05f, 0.05f, 1.0f };
    GLfloat light1_diffuse[]  = { 1.00f, 0.98f, 0.88f, 1.0f };
    GLfloat light1_specular[] = { 1.00f, 1.00f, 0.95f, 1.0f };

    glLightfv(GL_LIGHT1, GL_AMBIENT,  light1_ambient);
    glLightfv(GL_LIGHT1, GL_DIFFUSE,  light1_diffuse);
    glLightfv(GL_LIGHT1, GL_SPECULAR, light1_specular);

    glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 34.0f);
    glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 22.0f);
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.013f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.0009f);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

// ==============================================================================
// PEMODELAN 5 OBJEK 3D PRIMITIF GLUT & MEDAN SUNGAI NGARAI BAWAH LAUT
// ==============================================================================

void setMaterial(float ar, float ag, float ab,
                 float dr, float dg, float db,
                 float sr, float sg, float sb, float shininess) {
    GLfloat amb[]  = { ar, ag, ab, 1.0f };
    GLfloat diff[] = { dr, dg, db, 1.0f };
    GLfloat spec[] = { sr, sg, sb, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diff);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}

// OBJEK 1: KAPAL SELAM PENELITI (Dengan Indikator Visual Kerusakan Lambung!)
void drawSubmarine() {
    glPushMatrix();

    bool hullCritical = (sub.hullIntegrity < 35.0f);
    bool justDamaged  = (damageFlashTimer > 0.35f);

    // 1. LAMBUNG UTAMA (glutSolidSphere) - Berkedip kemerahan saat baru tertabrak
    setMaterial(0.35f, 0.25f, 0.05f, 0.96f, 0.74f, 0.10f, 0.90f, 0.90f, 0.82f, 72.0f);
    if (justDamaged) {
        glColor3f(1.0f, 0.32f, 0.28f);
    } else {
        glColor3f(0.97f, 0.74f, 0.09f);
    }
    glPushMatrix();
        glScalef(1.15f, 1.15f, 2.6f);
        glutSolidSphere(1.0, 32, 32);
    glPopMatrix();

    // Sabuk Pelindung Lambung
    setMaterial(0.08f, 0.10f, 0.12f, 0.18f, 0.22f, 0.26f, 0.6f, 0.6f, 0.6f, 48.0f);
    glColor3f(0.18f, 0.22f, 0.26f);
    glPushMatrix();
        glTranslatef(0.0f, -0.55f, 0.0f);
        glScalef(1.55f, 0.12f, 3.6f);
        glutSolidCube(1.0);
    glPopMatrix();

    // 2. KOKPIT / JENDELA OBSERVASI DEPAN (glutSolidSphere)
    setMaterial(0.1f, 0.35f, 0.45f, 0.3f, 0.80f, 0.98f, 1.0f, 1.0f, 1.0f, 108.0f);
    glColor3f(hullCritical ? 0.95f : 0.35f, hullCritical ? 0.45f : 0.88f, hullCritical ? 0.45f : 1.0f);
    glPushMatrix();
        glTranslatef(0.0f, 0.1f, 2.2f);
        glScalef(0.76f, 0.76f, 0.66f);
        glutSolidSphere(0.7, 24, 24);
    glPopMatrix();

    // Jendela Samping Kiri & Kanan
    setMaterial(0.2f, 0.2f, 0.2f, 0.3f, 0.75f, 0.95f, 0.9f, 0.9f, 0.9f, 80.0f);
    glColor3f(0.42f, 0.86f, 0.98f);
    for (int side = -1; side <= 1; side += 2) {
        for (float zOff = -0.7f; zOff <= 0.8f; zOff += 0.7f) {
            glPushMatrix();
                glTranslatef(side * 1.05f, 0.2f, zOff);
                glScalef(0.2f, 0.35f, 0.35f);
                glutSolidSphere(0.5, 16, 16);
            glPopMatrix();
        }
    }

    // 3. DEK & MENARA OBSERVASI (glutSolidCube)
    setMaterial(0.25f, 0.20f, 0.05f, 0.88f, 0.62f, 0.06f, 0.6f, 0.6f, 0.6f, 36.0f);
    glColor3f(0.88f, 0.62f, 0.06f);
    glPushMatrix();
        glTranslatef(0.0f, 1.15f, 0.2f);
        glScalef(0.65f, 0.95f, 1.6f);
        glutSolidCube(1.0);
    glPopMatrix();

    // 4. PERISKOP (glutSolidCube)
    setMaterial(0.1f, 0.1f, 0.1f, 0.25f, 0.26f, 0.30f, 0.8f, 0.8f, 0.8f, 56.0f);
    glColor3f(0.25f, 0.26f, 0.30f);
    glPushMatrix();
        glTranslatef(0.0f, 1.95f, 0.5f);
        glPushMatrix();
            glScalef(0.12f, 0.9f, 0.12f);
            glutSolidCube(1.0);
        glPopMatrix();
        glTranslatef(0.0f, 0.45f, 0.12f);
        glScalef(0.22f, 0.16f, 0.36f);
        glutSolidCube(1.0);
    glPopMatrix();

    // Lampu Strobe Darurat (Berkedip sangat cepat jika Ketahanan Kritis!)
    float strobeFreq = hullCritical ? 18.0f : 6.0f;
    float strobePulse = 0.5f + 0.5f * sinf(globalAnimTime * strobeFreq);
    glPushMatrix();
        glTranslatef(0.0f, 2.52f, 0.5f);
        glDisable(GL_LIGHTING);
        glColor3f(0.55f + 0.45f * strobePulse, 0.10f, 0.12f);
        glutSolidSphere(hullCritical ? (0.13 + 0.05 * strobePulse) : (0.10 + 0.02 * strobePulse), 12, 12);
        glEnable(GL_LIGHTING);
    glPopMatrix();

    // 5. SIRIP KEMUDI & SAYAP SELAM (glutSolidCube)
    setMaterial(0.3f, 0.2f, 0.05f, 0.9f, 0.65f, 0.08f, 0.5f, 0.5f, 0.5f, 32.0f);
    glColor3f(0.9f, 0.65f, 0.08f);
    glPushMatrix();
        glTranslatef(0.0f, -0.1f, 0.2f);
        glScalef(2.65f, 0.08f, 0.78f);
        glutSolidCube(1.0);
    glPopMatrix();
    glPushMatrix();
        glTranslatef(0.0f, 0.7f, -2.2f);
        glScalef(0.1f, 1.15f, 0.82f);
        glutSolidCube(1.0);
    glPopMatrix();

    // 6. MONCONG LAMPU SOROT DEPAN (glutSolidCone)
    setMaterial(0.2f, 0.2f, 0.2f, 0.3f, 0.32f, 0.38f, 0.9f, 0.9f, 0.9f, 64.0f);
    glColor3f(0.32f, 0.34f, 0.38f);
    glPushMatrix();
        glTranslatef(0.0f, -0.45f, 2.2f);
        glutSolidCone(0.38, 0.6, 16, 16);
        glDisable(GL_LIGHTING);
        if (sub.spotlightOn) {
            glColor3f(1.0f, 0.99f, 0.86f);
        } else {
            glColor3f(0.30f, 0.32f, 0.30f);
        }
        glTranslatef(0.0f, 0.0f, 0.45f);
        glutSolidSphere(0.22, 16, 16);
        glEnable(GL_LIGHTING);
    glPopMatrix();

    // Efek Berkas Sinar Sorot Volumetrik
    if (sub.spotlightOn) {
        glPushMatrix();
            glDepthMask(GL_FALSE);
            glDisable(GL_LIGHTING);
            glTranslatef(0.0f, -0.45f, 2.7f);
            glColor4f(1.0f, 0.98f, 0.82f, 0.13f);
            glutSolidCone(4.2, 18.0, 22, 16);
            glColor4f(0.75f, 0.96f, 1.0f, 0.07f);
            glutSolidCone(2.2, 14.0, 18, 12);
            glEnable(GL_LIGHTING);
            glDepthMask(GL_TRUE);
        glPopMatrix();
    }

    // 7. BALING-BALING BELAKANG DENGAN ISOLASI MATRIKS (glPushMatrix)
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, -2.65f);
        glRotatef(sub.propAngle, 0.0f, 0.0f, 1.0f);

        setMaterial(0.2f, 0.2f, 0.2f, 0.5f, 0.5f, 0.55f, 0.8f, 0.8f, 0.8f, 64.0f);
        glColor3f(0.45f, 0.46f, 0.50f);
        glutSolidSphere(0.22, 16, 16);

        glColor3f(0.88f, 0.76f, 0.26f);
        for (int b = 0; b < 4; b++) {
            glPushMatrix();
                glRotatef(b * 90.0f, 0.0f, 0.0f, 1.0f);
                glTranslatef(0.0f, 0.46f, 0.0f);
                glRotatef(22.0f, 1.0f, 0.0f, 0.0f);
                glScalef(0.18f, 0.76f, 0.04f);
                glutSolidCube(1.0);
            glPopMatrix();
        }
    glPopMatrix();

    // Pendaran Thruster saat Boost
    if (sub.isBoosting) {
        glPushMatrix();
            glDepthMask(GL_FALSE);
            glDisable(GL_LIGHTING);
            glTranslatef(0.0f, 0.0f, -2.85f);
            glColor4f(0.20f, 0.92f, 1.0f, 0.45f);
            glutSolidSphere(0.48, 16, 16);
            glEnable(GL_LIGHTING);
            glDepthMask(GL_TRUE);
        glPopMatrix();
    }

    glPopMatrix();
}

// OBJEK 2: IKAN PATROLI SUNGAI
void drawFish(const Fish& f) {
    glPushMatrix();
        glTranslatef(f.posX, f.posY, f.posZ);
        glRotatef(f.yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
        glScalef(f.sizeScale * marineLifeScale * globalScale,
                 f.sizeScale * marineLifeScale * globalScale,
                 f.sizeScale * marineLifeScale * globalScale);

        setMaterial(0.1f, 0.2f, 0.3f, f.colorR, f.colorG, f.colorB, 0.75f, 0.75f, 0.85f, 52.0f);
        glColor3f(f.colorR, f.colorG, f.colorB);
        glPushMatrix();
            glScalef(0.45f, 0.70f, 1.45f);
            glutSolidSphere(1.0, 20, 20);
        glPopMatrix();

        setMaterial(0.8f, 0.8f, 0.8f, 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 64.0f);
        glColor3f(1.0f, 1.0f, 1.0f);
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
                glTranslatef(side * 0.42f, 0.20f, 0.85f);
                glutSolidSphere(0.14, 12, 12);
                glColor3f(0.02f, 0.02f, 0.02f);
                glTranslatef(side * 0.04f, 0.0f, 0.07f);
                glutSolidSphere(0.08, 10, 10);
                glColor3f(1.0f, 1.0f, 1.0f);
            glPopMatrix();
        }

        glColor3f(f.colorR * 0.82f, f.colorG * 0.82f, f.colorB * 0.82f);
        glPushMatrix();
            glTranslatef(0.0f, 0.85f, -0.1f);
            glRotatef(-25.0f, 1.0f, 0.0f, 0.0f);
            glScalef(0.06f, 0.55f, 0.95f);
            glutSolidCube(1.0);
        glPopMatrix();

        float finFlap = sinf(globalAnimTime * 8.0f + f.tailWagPhase) * 18.0f;
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
                glTranslatef(side * 0.42f, -0.1f, 0.3f);
                glRotatef(side * (35.0f + finFlap), 0.0f, 0.0f, 1.0f);
                glRotatef(-15.0f, 1.0f, 0.0f, 0.0f);
                glScalef(0.45f, 0.06f, 0.50f);
                glutSolidCube(1.0);
            glPopMatrix();
        }

        float tailWag = sinf(globalAnimTime * 9.0f + f.tailWagPhase) * 26.0f;
        glPushMatrix();
            glTranslatef(0.0f, 0.0f, -1.35f);
            glRotatef(tailWag, 0.0f, 1.0f, 0.0f);

            glPushMatrix();
                glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
                glutSolidCone(0.35, 0.8, 14, 14);
            glPopMatrix();

            glTranslatef(0.0f, 0.0f, -0.75f);
            glRotatef(tailWag * 0.4f, 0.0f, 1.0f, 0.0f);
            glScalef(0.08f, 0.95f, 0.65f);
            glutSolidCube(1.0);
        glPopMatrix();

    glPopMatrix();
}

// OBJEK 3: TERUMBU KARANG SUNGAI BAWAH LAUT
void drawCoral(const Coral& c, int index) {
    glPushMatrix();
        glTranslatef(c.x, c.y, c.z);
        glRotatef(c.rotY, 0.0f, 1.0f, 0.0f);

        float currentSway = sinf(globalAnimTime * 2.4f + index * 0.85f) * 5.0f;
        glRotatef(currentSway, 0.0f, 0.0f, 1.0f);

        glScalef(marineLifeScale * globalScale,
                 c.heightScale * marineLifeScale * globalScale,
                 marineLifeScale * globalScale);

        setMaterial(0.2f, 0.15f, 0.15f, c.colorR * 0.7f, c.colorG * 0.7f, c.colorB * 0.7f, 0.3f, 0.3f, 0.3f, 16.0f);
        glColor3f(c.colorR * 0.75f, c.colorG * 0.75f, c.colorB * 0.75f);
        glPushMatrix();
            glScalef(1.8f, 0.85f, 1.8f);
            glutSolidSphere(1.2, 16, 16);
        glPopMatrix();

        setMaterial(0.2f, 0.1f, 0.2f, c.colorR, c.colorG, c.colorB, 0.6f, 0.6f, 0.6f, 32.0f);
        glColor3f(c.colorR, c.colorG, c.colorB);

        glPushMatrix();
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            glutSolidCone(0.55, 3.8, 12, 12);
            glTranslatef(0.0f, 0.0f, 3.8f);
            glutSolidSphere(0.42, 12, 12);
        glPopMatrix();

        for (int branch = 0; branch < 5; branch++) {
            float angle = branch * 72.0f;
            glPushMatrix();
                glRotatef(angle, 0.0f, 1.0f, 0.0f);
                glRotatef(28.0f + (branch % 2) * 12.0f, 1.0f, 0.0f, 0.0f);
                glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
                glutSolidCone(0.38, 2.8 + (branch % 3) * 0.4f, 10, 10);
                glTranslatef(0.0f, 0.0f, 2.8f);
                glutSolidSphere(0.32, 10, 10);
            glPopMatrix();
        }
    glPopMatrix();
}

// OBJEK 4: BATU TEBING & BATU RINTANGAN SUNGAI (glutSolidDodecahedron)
void drawRock(const SeaRock& r) {
    glPushMatrix();
        glTranslatef(r.x, r.y, r.z);
        // Rotasi lokal merespons tombol Q / E tanpa merusak dinding alur sungai
        glRotatef(envRotation, 0.0f, 1.0f, 0.0f);
        glRotatef(r.rotX, 1.0f, 0.0f, 0.0f);
        glRotatef(r.rotY, 0.0f, 1.0f, 0.0f);
        glRotatef(r.rotZ, 0.0f, 0.0f, 1.0f);

        glScalef(r.scaleX * globalScale,
                 r.scaleY * globalScale,
                 r.scaleZ * globalScale);

        if (r.isHazard) {
            // Batu Rintangan Tengah Sungai sedikit kemerahan-cokelat vulkanik agar kontras
            setMaterial(0.16f, 0.14f, 0.14f, 0.42f, 0.36f, 0.34f, 0.30f, 0.28f, 0.28f, 16.0f);
            glColor3f(0.44f, 0.38f, 0.36f);
        } else {
            setMaterial(0.10f, 0.14f, 0.18f, 0.28f, 0.36f, 0.42f, 0.22f, 0.26f, 0.30f, 12.0f);
            glColor3f(0.30f, 0.38f, 0.44f);
        }
        glutSolidDodecahedron();
    glPopMatrix();
}

// OBJEK 5: PETI HARTA KARUN EMAS (+ Bonus Repair Kit Lambung!)
void drawTreasureChest() {
    glPushMatrix();
        glTranslatef(chest.x, chest.y, chest.z);

        // Cincin Sonar Emas di Dasar Sungai
        glPushMatrix();
            glDepthMask(GL_FALSE);
            glDisable(GL_LIGHTING);
            float ringPhase = fmodf(globalAnimTime * 0.85f, 1.0f);
            float ringR = (1.4f + ringPhase * 4.0f) * globalScale;
            float ringAlpha = (1.0f - ringPhase) * 0.58f;
            glColor4f(1.0f, 0.84f, 0.24f, ringAlpha);
            glLineWidth(2.2f);
            glBegin(GL_LINE_LOOP);
            for (int k = 0; k < 36; k++) {
                float a = (k / 36.0f) * 2.0f * M_PI;
                glVertex3f(cosf(a) * ringR, -0.75f, sinf(a) * ringR);
            }
            glEnd();
            glLineWidth(1.0f);
            glEnable(GL_LIGHTING);
            glDepthMask(GL_TRUE);
        glPopMatrix();

        glRotatef(chest.spinAngle, 0.0f, 1.0f, 0.0f);
        float pulseScale = (1.0f + 0.08f * sinf(chest.pulseTime * 4.0f)) * globalScale;
        glScalef(pulseScale, pulseScale, pulseScale);

        setMaterial(0.3f, 0.15f, 0.05f, 0.58f, 0.29f, 0.10f, 0.4f, 0.3f, 0.2f, 24.0f);
        glColor3f(0.58f, 0.29f, 0.10f);
        glPushMatrix();
            glScalef(1.8f, 1.1f, 1.2f);
            glutSolidCube(1.0);
        glPopMatrix();

        setMaterial(0.35f, 0.18f, 0.08f, 0.66f, 0.33f, 0.12f, 0.5f, 0.4f, 0.3f, 24.0f);
        glColor3f(0.64f, 0.32f, 0.12f);
        glPushMatrix();
            glTranslatef(0.0f, 0.65f, 0.0f);
            glScalef(1.85f, 0.45f, 1.25f);
            glutSolidCube(1.0);
        glPopMatrix();

        setMaterial(0.35f, 0.28f, 0.05f, 0.98f, 0.84f, 0.16f, 0.95f, 0.90f, 0.65f, 88.0f);
        glColor3f(0.98f, 0.84f, 0.18f);
        glPushMatrix();
            glTranslatef(0.0f, 0.15f, 0.62f);
            glutSolidSphere(0.24, 16, 16);
        glPopMatrix();

        for (int sx = -1; sx <= 1; sx += 2) {
            for (int sz = -1; sz <= 1; sz += 2) {
                glPushMatrix();
                    glTranslatef(sx * 0.9f, 0.55f, sz * 0.6f);
                    glutSolidSphere(0.12, 10, 10);
                glPopMatrix();
            }
        }

        // Pilar Suar Cahaya Emas Vertikal agar Mudah Ditemukan di Tikungan Sungai
        glPushMatrix();
            glDepthMask(GL_FALSE);
            glDisable(GL_LIGHTING);
            float auraAlpha = 0.34f * (0.5f + 0.5f * sinf(chest.pulseTime * 5.0f));
            glColor4f(1.0f, 0.86f, 0.25f, auraAlpha);
            glTranslatef(0.0f, 0.7f, 0.0f);
            glutSolidSphere(0.95, 16, 16);

            glBegin(GL_QUAD_STRIP);
            for (int k = 0; k <= 16; k++) {
                float a = (k / 16.0f) * 2.0f * M_PI;
                float cx = cosf(a) * 0.70f;
                float cz = sinf(a) * 0.70f;
                glColor4f(1.0f, 0.85f, 0.25f, 0.18f);
                glVertex3f(cx, -0.5f, cz);
                glColor4f(1.0f, 0.92f, 0.45f, 0.0f);
                glVertex3f(cx * 2.0f, 12.0f, cz * 2.0f);
            }
            glEnd();
            glEnable(GL_LIGHTING);
            glDepthMask(GL_TRUE);
        glPopMatrix();

    glPopMatrix();
}

// PARTIKEL GELEMBUNG 3D
void drawBubbles() {
    glDepthMask(GL_FALSE);
    setMaterial(0.2f, 0.4f, 0.6f, 0.7f, 0.85f, 1.0f, 0.95f, 0.95f, 1.0f, 96.0f);

    for (int i = 0; i < MAX_BUBBLES; i++) {
        if (!bubbles[i].active) continue;
        glPushMatrix();
            float wobbleX = sinf(globalAnimTime * 3.0f + bubbles[i].wobblePhase) * 0.25f;
            float wobbleZ = cosf(globalAnimTime * 3.0f + bubbles[i].wobblePhase) * 0.25f;
            glTranslatef(bubbles[i].x + wobbleX, bubbles[i].y, bubbles[i].z + wobbleZ);
            glRotatef(bubbles[i].rotAngle, bubbles[i].rotAxisX, bubbles[i].rotAxisY, bubbles[i].rotAxisZ);

            float depthFactor = (bubbles[i].y - OCEAN_FLOOR) / (OCEAN_CEILING - OCEAN_FLOOR);
            if (depthFactor < 0.0f) depthFactor = 0.0f;
            float currentBubbleScale = (1.0f + depthFactor * bubbles[i].maxScale) * globalScale;
            glScalef(currentBubbleScale, currentBubbleScale, currentBubbleScale);

            glColor4f(0.75f, 0.92f, 1.0f, 0.38f);
            glutSolidSphere(bubbles[i].size, 12, 12);

            glPushMatrix();
                glTranslatef(bubbles[i].size * 0.45f, bubbles[i].size * 0.50f, bubbles[i].size * 0.35f);
                glColor4f(1.0f, 1.0f, 1.0f, 0.82f);
                glutSolidSphere(bubbles[i].size * 0.24f, 8, 8);
            glPopMatrix();
        glPopMatrix();
    }
    glDepthMask(GL_TRUE);
}

// ==============================================================================
// MEDAN 3D NGARAI SUNGAI BAWAH LAUT BERKELOK (WINDING RIVER CANYON TERRAIN)
// ==============================================================================

// Helper menghitung titik penampang melintang sungai pada stasiun s (-8 .. +8)
void evalRiverCrossVertex(float z, int s, float& outX, float& outY, float& outNx, float& outNy, float& outNz,
                          float& outR, float& outG, float& outB) {
    float cX     = getRiverCenterX(z);
    float slopeX = getRiverSlopeX(z);
    float halfW  = getRiverHalfWidth(z);
    float floorY = getRiverFloorY(z);
    float crag   = sinf(z * 0.32f + s * 1.7f) * 1.15f + cosf(z * 0.17f - s * 0.9f) * 0.75f;

    if (s >= -3 && s <= 3) {
        // Dasar Alur Sungai Berpasir dengan Efek Caustics Mengalir ke Hilir
        float frac = s / 3.5f; // -0.85 .. +0.85
        outX = cX + frac * halfW;
        float thalwegDip = (1.0f - frac * frac) * 1.1f;
        float ripple = sinf(outX * 0.28f + z * 0.22f) * 0.42f;
        outY = floorY - thalwegDip + ripple;
        outNx = -frac * 0.15f;
        outNy = 0.98f;
        outNz = 0.0f;

        // Caustics bergerak mengikuti arus sungai (-Z)
        float flowCaustics = 0.5f + 0.5f * sinf(outX * 0.45f + (z + globalAnimTime * 5.2f) * 0.38f);
        float centerGlow   = (1.0f - fabsf(frac)) * 0.06f;
        outR = 0.09f + flowCaustics * 0.06f;
        outG = 0.24f + flowCaustics * 0.10f + centerGlow;
        outB = 0.31f + flowCaustics * 0.09f + centerGlow;
    } else {
        // Dinding Tebing Ngarai Kiri (s < -3) & Kanan (s > 3)
        float sign = (s < 0) ? -1.0f : 1.0f;
        int   step = abs(s) - 3; // 1..5
        float wallOffsets[6] = { 0.0f, 0.0f, 2.3f, 5.8f, 11.5f, 24.0f };
        float wallHeights[6] = { 0.0f, floorY + 2.2f, -11.5f, -2.0f, 6.8f, 9.2f };

        outX = cX + sign * (halfW + wallOffsets[step]) + crag * 0.45f;
        outY = wallHeights[step] + crag * (step >= 2 ? 1.1f : 0.4f);

        // Normal menghadap ke tengah alur sungai agar tersorot lampu kapal selam!
        if (step <= 3) {
            outNx = -sign * 0.85f;
            outNy = 0.45f;
            outNz = sign * slopeX * 0.28f;
        } else {
            outNx = -sign * 0.35f;
            outNy = 0.92f;
            outNz = 0.0f;
        }

        // Warna Lapisan Batuan Tebing Ngarai Bawah Laut
        float strata = 0.5f + 0.5f * sinf(outY * 0.65f + z * 0.12f);
        outR = 0.07f + strata * 0.05f;
        outG = 0.14f + strata * 0.08f;
        outB = 0.22f + strata * 0.09f;
    }
}

void drawRiverCanyonTerrain() {
    setMaterial(0.08f, 0.15f, 0.22f, 0.22f, 0.38f, 0.45f, 0.18f, 0.26f, 0.32f, 12.0f);

    const float STEP_Z = 2.5f;
    float zMax = floorf((sub.z + 55.0f) / STEP_Z) * STEP_Z;
    if (zMax > RIVER_HEADWALL + 2.5f) zMax = RIVER_HEADWALL + 2.5f;
    float zMin = floorf((sub.z - 105.0f) / STEP_Z) * STEP_Z;

    // Render penampang melintang sungai dari zMax menuju zMin
    for (float z = zMax; z > zMin; z -= STEP_Z) {
        float zNext = z - STEP_Z;
        glBegin(GL_QUAD_STRIP);
        for (int s = -8; s <= 8; s++) {
            float x1, y1, nx1, ny1, nz1, r1, g1, b1;
            float x2, y2, nx2, ny2, nz2, r2, g2, b2;
            evalRiverCrossVertex(z,     s, x1, y1, nx1, ny1, nz1, r1, g1, b1);
            evalRiverCrossVertex(zNext, s, x2, y2, nx2, ny2, nz2, r2, g2, b2);

            glColor3f(r1, g1, b1);
            glNormal3f(nx1, ny1, nz1);
            glVertex3f(x1, y1, z);

            glColor3f(r2, g2, b2);
            glNormal3f(nx2, ny2, nz2);
            glVertex3f(x2, y2, zNext);
        }
        glEnd();
    }

    // Dinding Tebing Penutup Hulu Sungai (Headwater Rock Wall di z = RIVER_HEADWALL + 2.5f)
    if (sub.z > -45.0f) {
        float hz = RIVER_HEADWALL + 2.5f;
        float hcX = getRiverCenterX(hz);
        float hhW = getRiverHalfWidth(hz) + 12.0f;
        glBegin(GL_QUAD_STRIP);
        for (int k = -8; k <= 8; k++) {
            float kx = hcX + (k / 8.0f) * hhW;
            float rockBump = sinf(k * 1.3f) * 1.8f;
            glNormal3f(0.0f, 0.2f, -1.0f);
            glColor3f(0.08f, 0.15f, 0.22f);
            glVertex3f(kx, OCEAN_FLOOR - 2.0f, hz + rockBump);
            glColor3f(0.11f, 0.21f, 0.30f);
            glVertex3f(kx, OCEAN_CEILING + 2.0f, hz - 3.0f + rockBump);
        }
        glEnd();
    }
}

// Efek Atmosfer Sungai: Kanopi Air, Sinar Matahari Mengikuti Sungai, & Garis Arus Hilir
void drawUnderwaterAtmosphere() {
    glDepthMask(GL_FALSE);
    glDisable(GL_LIGHTING);

    float subCenter = getRiverCenterX(sub.z);

    // 1. Kanopi Permukaan Sungai di Atas
    glBegin(GL_QUADS);
        glColor4f(0.12f, 0.54f, 0.70f, 0.18f);
        glVertex3f(subCenter - 75.0f, OCEAN_CEILING + 3.0f, sub.z + 65.0f);
        glVertex3f(subCenter + 75.0f, OCEAN_CEILING + 3.0f, sub.z + 65.0f);
        glVertex3f(subCenter + 75.0f, OCEAN_CEILING + 3.0f, sub.z - 110.0f);
        glVertex3f(subCenter - 75.0f, OCEAN_CEILING + 3.0f, sub.z - 110.0f);
    glEnd();

    // 2. Pilar Sinar Matahari (Volumetric God-Rays) Berjejer di Sepanjang Alur Sungai
    float rayBaseZ = floorf(sub.z / 24.0f) * 24.0f;
    for (int r = -3; r <= 1; r++) {
        float rz = rayBaseZ + r * 24.0f;
        if (rz > RIVER_HEADWALL) continue;
        float sway = sinf(globalAnimTime * 0.7f + rz * 0.1f) * 2.2f;
        float rx = getRiverCenterX(rz) + sinf(rz * 0.3f) * 4.5f + sway;
        float shimmer = 0.036f + 0.020f * sinf(globalAnimTime * 1.5f + r * 1.9f);

        glBegin(GL_QUAD_STRIP);
        for (int s = 0; s <= 12; s++) {
            float a = (s / 12.0f) * 2.0f * M_PI;
            glColor4f(0.35f, 0.88f, 1.0f, shimmer);
            glVertex3f(rx + cosf(a) * 2.6f, OCEAN_CEILING + 2.8f, rz + sinf(a) * 2.6f);
            glColor4f(0.10f, 0.55f, 0.75f, 0.0f);
            glVertex3f(rx + 3.2f + cosf(a) * 6.8f, OCEAN_FLOOR + 2.0f, rz + 2.0f + sinf(a) * 6.8f);
        }
        glEnd();
    }

    // 3. Partikel Garis Aliran Arus Sungai (River Current Flow Lines)
    glLineWidth(1.6f);
    glBegin(GL_LINES);
    for (int i = 0; i < NUM_STREAKS; i++) {
        float z1 = riverStreaks[i].z;
        float z2 = z1 - riverStreaks[i].length;
        float hw1 = getRiverHalfWidth(z1);
        float hw2 = getRiverHalfWidth(z2);
        float x1 = getRiverCenterX(z1) + riverStreaks[i].lateralFrac * hw1;
        float x2 = getRiverCenterX(z2) + riverStreaks[i].lateralFrac * hw2;

        glColor4f(0.35f, 0.92f, 1.0f, 0.0f);
        glVertex3f(x1, riverStreaks[i].y, z1);
        glColor4f(0.40f, 0.95f, 1.0f, 0.24f);
        glVertex3f(x2, riverStreaks[i].y, z2);
    }
    glEnd();
    glLineWidth(1.0f);

    glEnable(GL_LIGHTING);
    glDepthMask(GL_TRUE);
}

// ==============================================================================
// ENGINE UI/UX GRAFIS VEKTOR 2D MODERN (GAME DESIGN SYSTEM)
// ==============================================================================

void setCol(const Color4& c, float alphaMul = 1.0f) {
    glColor4f(c.r, c.g, c.b, c.a * alphaMul);
}

void drawChamferPanel(float x, float y, float w, float h, float cut,
                      const Color4& topCol, const Color4& botCol,
                      const Color4& borderCol, float borderWidth = 1.5f, bool shadow = true) {
    if (cut > h * 0.45f) cut = h * 0.45f;
    if (cut > w * 0.45f) cut = w * 0.45f;

    if (shadow) {
        float sx = x + 3.0f;
        float sy = y - 4.0f;
        glColor4f(0.0f, 0.01f, 0.03f, 0.45f * topCol.a);
        glBegin(GL_POLYGON);
            glVertex2f(sx + cut, sy + h);
            glVertex2f(sx + w,   sy + h);
            glVertex2f(sx + w,   sy + cut);
            glVertex2f(sx + w - cut, sy);
            glVertex2f(sx,       sy);
            glVertex2f(sx,       sy + h - cut);
        glEnd();
    }

    glBegin(GL_POLYGON);
        setCol(topCol); glVertex2f(x + cut, y + h);
        setCol(topCol); glVertex2f(x + w,   y + h);
        setCol(botCol); glVertex2f(x + w,   y + cut);
        setCol(botCol); glVertex2f(x + w - cut, y);
        setCol(botCol); glVertex2f(x,       y);
        setCol(topCol); glVertex2f(x,       y + h - cut);
    glEnd();

    glColor4f(0.65f, 0.95f, 1.0f, 0.10f * topCol.a);
    glBegin(GL_LINES);
        glVertex2f(x + cut + 2.0f, y + h - 1.5f);
        glVertex2f(x + w - 2.0f,   y + h - 1.5f);
    glEnd();

    if (borderWidth > 0.0f && borderCol.a > 0.01f) {
        glLineWidth(borderWidth);
        setCol(borderCol);
        glBegin(GL_LINE_LOOP);
            glVertex2f(x + cut, y + h);
            glVertex2f(x + w,   y + h);
            glVertex2f(x + w,   y + cut);
            glVertex2f(x + w - cut, y);
            glVertex2f(x,       y);
            glVertex2f(x,       y + h - cut);
        glEnd();
        glLineWidth(1.0f);
    }
}

void drawCornerAccents(float x, float y, float w, float h, float len, const Color4& col, float lw = 2.2f) {
    glLineWidth(lw);
    setCol(col);
    glBegin(GL_LINES);
        glVertex2f(x, y + len); glVertex2f(x, y);
        glVertex2f(x, y);       glVertex2f(x + len, y);
        glVertex2f(x + w - len, y + h); glVertex2f(x + w, y + h);
        glVertex2f(x + w, y + h);       glVertex2f(x + w, y + h - len);
    glEnd();
    glLineWidth(1.0f);
}

void drawPill(float x, float y, float w, float h, const Color4& fillCol, const Color4& borderCol, float bw = 1.3f) {
    if (w <= 1.0f) return;
    float r = h * 0.5f;
    if (w < h) r = w * 0.5f;
    float cxL = x + r;
    float cxR = x + w - r;
    float cy  = y + r;
    const int SEG = 12;

    setCol(fillCol);
    glBegin(GL_POLYGON);
    for (int i = 0; i <= SEG; i++) {
        float a = M_PI * 0.5f + (i / (float)SEG) * M_PI;
        glVertex2f(cxL + cosf(a) * r, cy + sinf(a) * r);
    }
    for (int i = 0; i <= SEG; i++) {
        float a = -M_PI * 0.5f + (i / (float)SEG) * M_PI;
        glVertex2f(cxR + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();

    if (bw > 0.0f && borderCol.a > 0.01f) {
        glLineWidth(bw);
        setCol(borderCol);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i <= SEG; i++) {
            float a = M_PI * 0.5f + (i / (float)SEG) * M_PI;
            glVertex2f(cxL + cosf(a) * r, cy + sinf(a) * r);
        }
        for (int i = 0; i <= SEG; i++) {
            float a = -M_PI * 0.5f + (i / (float)SEG) * M_PI;
            glVertex2f(cxR + cosf(a) * r, cy + sinf(a) * r);
        }
        glEnd();
        glLineWidth(1.0f);
    }
}

void drawFilledCircle(float cx, float cy, float r, const Color4& col, int seg = 28) {
    setCol(col);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= seg; i++) {
        float a = (i / (float)seg) * 2.0f * M_PI;
        glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();
}

void drawCircleStroke(float cx, float cy, float r, const Color4& col, float lw = 1.5f, int seg = 36) {
    glLineWidth(lw);
    setCol(col);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < seg; i++) {
        float a = (i / (float)seg) * 2.0f * M_PI;
        glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();
    glLineWidth(1.0f);
}

int getBitmapTextWidth(void* font, const char* str) {
    return glutBitmapLength(font, (const unsigned char*)str);
}

void drawShadowText(float x, float y, void* font, const Color4& col, const char* str, TextAlign align = ALIGN_LEFT) {
    float drawX = x;
    if (align != ALIGN_LEFT) {
        int tw = getBitmapTextWidth(font, str);
        if (align == ALIGN_CENTER) drawX = x - tw * 0.5f;
        else if (align == ALIGN_RIGHT) drawX = x - (float)tw;
    }

    glColor4f(0.0f, 0.02f, 0.05f, 0.85f * col.a);
    glRasterPos2f(drawX + 1.0f, y - 1.0f);
    for (const char* c = str; *c; c++) {
        glutBitmapCharacter(font, (unsigned char)*c);
    }

    setCol(col);
    glRasterPos2f(drawX, y);
    for (const char* c = str; *c; c++) {
        glutBitmapCharacter(font, (unsigned char)*c);
    }
}

void drawVectorText(float x, float y, float scale, float lineWidth, const Color4& col,
                    const char* str, TextAlign align = ALIGN_LEFT, float glowStrength = 0.35f) {
    float rawLen = glutStrokeLengthf(GLUT_STROKE_ROMAN, (const unsigned char*)str);
    float totalW = rawLen * scale;
    float startX = x;
    if (align == ALIGN_CENTER) startX = x - totalW * 0.5f;
    else if (align == ALIGN_RIGHT) startX = x - totalW;

    if (glowStrength > 0.01f) {
        glPushMatrix();
            glTranslatef(startX + 1.5f, y - 1.5f, 0.0f);
            glScalef(scale, scale, 1.0f);
            glLineWidth(lineWidth + 2.6f);
            glColor4f(col.r * 0.35f, col.g * 0.55f, col.b * 0.75f, glowStrength * col.a);
            for (const char* c = str; *c; c++) {
                glutStrokeCharacter(GLUT_STROKE_ROMAN, (unsigned char)*c);
            }
        glPopMatrix();
    }

    glPushMatrix();
        glTranslatef(startX, y, 0.0f);
        glScalef(scale, scale, 1.0f);
        glLineWidth(lineWidth);
        setCol(col);
        for (const char* c = str; *c; c++) {
            glutStrokeCharacter(GLUT_STROKE_ROMAN, (unsigned char)*c);
        }
    glPopMatrix();
    glLineWidth(1.0f);
}

float drawKeycap(float x, float y, float h, const char* label, bool highlighted = false) {
    int tw = getBitmapTextWidth(GLUT_BITMAP_HELVETICA_10, label);
    float w = (float)tw + 14.0f;
    if (w < h + 4.0f) w = h + 4.0f;

    Color4 bevel = highlighted ? Color4{ 0.08f, 0.45f, 0.62f, 0.95f } : Color4{ 0.04f, 0.12f, 0.22f, 0.95f };
    Color4 face  = highlighted ? Color4{ 0.12f, 0.58f, 0.78f, 0.95f } : Color4{ 0.08f, 0.20f, 0.34f, 0.95f };
    Color4 bord  = highlighted ? COL_GOLD_BRIGHT : Color4{ 0.28f, 0.72f, 0.92f, 0.80f };

    setCol(bevel);
    glBegin(GL_QUADS);
        glVertex2f(x,     y - 2.0f);
        glVertex2f(x + w, y - 2.0f);
        glVertex2f(x + w, y + h - 2.0f);
        glVertex2f(x,     y + h - 2.0f);
    glEnd();

    setCol(face);
    glBegin(GL_QUADS);
        glVertex2f(x,     y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x,     y + h);
    glEnd();

    glLineWidth(1.2f);
    setCol(bord);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x,     y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x,     y + h);
    glEnd();
    glLineWidth(1.0f);

    drawShadowText(x + w * 0.5f, y + h * 0.5f - 4.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MAIN, label, ALIGN_CENTER);
    return w;
}

// Ikon Perisai Ketahanan Lambung Kapal Selam (Shield Icon)
void drawShieldIcon2D(float cx, float cy, float s, const Color4& col) {
    setCol(col, 0.28f);
    glBegin(GL_POLYGON);
        glVertex2f(cx,            cy + s);
        glVertex2f(cx + s * 0.85f, cy + s * 0.55f);
        glVertex2f(cx + s * 0.70f, cy - s * 0.35f);
        glVertex2f(cx,            cy - s);
        glVertex2f(cx - s * 0.70f, cy - s * 0.35f);
        glVertex2f(cx - s * 0.85f, cy + s * 0.55f);
    glEnd();

    glLineWidth(1.8f);
    setCol(col);
    glBegin(GL_LINE_LOOP);
        glVertex2f(cx,            cy + s);
        glVertex2f(cx + s * 0.85f, cy + s * 0.55f);
        glVertex2f(cx + s * 0.70f, cy - s * 0.35f);
        glVertex2f(cx,            cy - s);
        glVertex2f(cx - s * 0.70f, cy - s * 0.35f);
        glVertex2f(cx - s * 0.85f, cy + s * 0.55f);
    glEnd();

    // Tanda plus di dalam perisai
    glBegin(GL_LINES);
        glVertex2f(cx - s * 0.35f, cy + s * 0.05f); glVertex2f(cx + s * 0.35f, cy + s * 0.05f);
        glVertex2f(cx, cy - s * 0.30f);             glVertex2f(cx, cy + s * 0.40f);
    glEnd();
    glLineWidth(1.0f);
}

void drawTreasureIcon2D(float cx, float cy, float s, float pulse) {
    drawFilledCircle(cx, cy, s * (1.25f + 0.12f * pulse), Color4{ 1.0f, 0.82f, 0.18f, 0.18f }, 20);

    glColor4f(0.68f, 0.36f, 0.12f, 1.0f);
    glBegin(GL_QUADS);
        glVertex2f(cx - s * 0.85f, cy - s * 0.65f);
        glVertex2f(cx + s * 0.85f, cy - s * 0.65f);
        glVertex2f(cx + s * 0.85f, cy + s * 0.15f);
        glVertex2f(cx - s * 0.85f, cy + s * 0.15f);
    glEnd();

    glColor4f(0.82f, 0.45f, 0.15f, 1.0f);
    glBegin(GL_POLYGON);
        glVertex2f(cx - s * 0.90f, cy + s * 0.18f);
        glVertex2f(cx + s * 0.90f, cy + s * 0.18f);
        glVertex2f(cx + s * 0.72f, cy + s * 0.68f);
        glVertex2f(cx - s * 0.72f, cy + s * 0.68f);
    glEnd();

    glLineWidth(2.0f);
    setCol(COL_GOLD_BRIGHT);
    glBegin(GL_LINE_LOOP);
        glVertex2f(cx - s * 0.85f, cy - s * 0.65f);
        glVertex2f(cx + s * 0.85f, cy - s * 0.65f);
        glVertex2f(cx + s * 0.85f, cy + s * 0.15f);
        glVertex2f(cx - s * 0.85f, cy + s * 0.15f);
    glEnd();
    glBegin(GL_LINE_LOOP);
        glVertex2f(cx - s * 0.90f, cy + s * 0.18f);
        glVertex2f(cx + s * 0.90f, cy + s * 0.18f);
        glVertex2f(cx + s * 0.72f, cy + s * 0.68f);
        glVertex2f(cx - s * 0.72f, cy + s * 0.68f);
    glEnd();
    glLineWidth(1.0f);

    drawFilledCircle(cx, cy + s * 0.14f, s * 0.24f, COL_GOLD_BRIGHT, 12);
}

void drawSubmarineLogoEmblem(float cx, float cy, float r) {
    float pulse = 0.5f + 0.5f * sinf(globalAnimTime * 2.5f);
    drawFilledCircle(cx, cy, r, Color4{ 0.03f, 0.14f, 0.25f, 0.90f }, 36);
    drawCircleStroke(cx, cy, r, COL_CYAN_NEON, 2.0f, 36);
    drawCircleStroke(cx, cy, r * (0.76f + 0.06f * pulse), Color4{ 0.16f, 0.89f, 1.0f, 0.35f }, 1.2f, 32);

    drawPill(cx - r * 0.52f, cy - r * 0.20f, r * 1.04f, r * 0.40f, COL_GOLD_BRIGHT, Color4{ 1.0f, 0.95f, 0.6f, 0.9f }, 1.2f);
    glColor4f(0.92f, 0.68f, 0.12f, 1.0f);
    glBegin(GL_QUADS);
        glVertex2f(cx - r * 0.16f, cy + r * 0.18f);
        glVertex2f(cx + r * 0.14f, cy + r * 0.18f);
        glVertex2f(cx + r * 0.10f, cy + r * 0.42f);
        glVertex2f(cx - r * 0.12f, cy + r * 0.42f);
    glEnd();
    glLineWidth(2.2f);
    glBegin(GL_LINES);
        glVertex2f(cx, cy + r * 0.42f);
        glVertex2f(cx, cy + r * 0.58f);
        glVertex2f(cx, cy + r * 0.58f);
        glVertex2f(cx + r * 0.12f, cy + r * 0.58f);
    glEnd();
    glLineWidth(1.0f);
    drawFilledCircle(cx + r * 0.30f, cy, r * 0.13f, COL_CYAN_NEON, 14);
}

void drawMenuButton(int id, float x, float y, float w, float h,
                    const char* title, const char* subtitle, bool selectedByKey) {
    registerButton(id, x, y, w, h);
    bool hovered = (hoveredButtonId == id) || selectedByKey;

    float slideOffset = hovered ? 10.0f : 0.0f;
    float bx = x + slideOffset;

    Color4 topC = hovered ? Color4{ 0.06f, 0.26f, 0.42f, 0.95f } : Color4{ 0.025f, 0.10f, 0.19f, 0.86f };
    Color4 botC = hovered ? Color4{ 0.03f, 0.15f, 0.28f, 0.95f } : Color4{ 0.015f, 0.055f, 0.11f, 0.90f };
    Color4 brdC = hovered ? COL_CYAN_NEON : COL_CYAN_DIM;

    drawChamferPanel(bx, y, w, h, 11.0f, topC, botC, brdC, hovered ? 2.2f : 1.2f, true);

    Color4 barCol = hovered ? COL_GOLD_BRIGHT : COL_CYAN_NEON;
    setCol(barCol, hovered ? 1.0f : 0.65f);
    glBegin(GL_QUADS);
        glVertex2f(bx + 6.0f,  y + 8.0f);
        glVertex2f(bx + 11.0f, y + 8.0f);
        glVertex2f(bx + 11.0f, y + h - 8.0f);
        glVertex2f(bx + 6.0f,  y + h - 8.0f);
    glEnd();

    if (subtitle && subtitle[0] != '\0') {
        drawShadowText(bx + 24.0f, y + h - 22.0f, GLUT_BITMAP_HELVETICA_18,
                       hovered ? COL_GOLD_BRIGHT : COL_TEXT_MAIN, title, ALIGN_LEFT);
        drawShadowText(bx + 24.0f, y + 11.0f, GLUT_BITMAP_HELVETICA_12,
                       hovered ? COL_TEXT_MAIN : COL_TEXT_MUTED, subtitle, ALIGN_LEFT);
    } else {
        drawShadowText(bx + 24.0f, y + h * 0.5f - 6.0f, GLUT_BITMAP_HELVETICA_18,
                       hovered ? COL_GOLD_BRIGHT : COL_TEXT_MAIN, title, ALIGN_LEFT);
    }

    if (hovered) {
        drawShadowText(bx + w - 20.0f, y + h * 0.5f - 6.0f, GLUT_BITMAP_HELVETICA_18,
                       COL_CYAN_NEON, ">>", ALIGN_RIGHT);
    }
}

// ==============================================================================
// KOMPONEN HUD GAMEPLAY MODERN (HULL BAR, RIVER SONAR, COMPASS, ZONA EKSPLORASI)
// ==============================================================================

void drawVisorFrameAndVFX(float fW, float fH) {
    float vigH = 65.0f;
    glBegin(GL_QUADS);
        glColor4f(0.0f, 0.03f, 0.07f, 0.42f); glVertex2f(0.0f, fH); glVertex2f(fW, fH);
        glColor4f(0.0f, 0.03f, 0.07f, 0.0f);  glVertex2f(fW, fH - vigH); glVertex2f(0.0f, fH - vigH);
        glColor4f(0.0f, 0.02f, 0.06f, 0.48f); glVertex2f(0.0f, 0.0f); glVertex2f(fW, 0.0f);
        glColor4f(0.0f, 0.02f, 0.06f, 0.0f);  glVertex2f(fW, vigH); glVertex2f(0.0f, vigH);
    glEnd();

    // Garis Kecepatan saat TURBO BOOST
    if (sub.isBoosting && currentState == STATE_PLAYING) {
        float pulse = 0.5f + 0.5f * sinf(globalAnimTime * 18.0f);
        glLineWidth(1.8f);
        glBegin(GL_LINES);
        for (int i = 0; i < 20; i++) {
            float angle = (i / 20.0f) * 2.0f * M_PI + sinf(globalAnimTime * 4.0f + i) * 0.05f;
            float rIn  = fH * (0.44f + (i % 3) * 0.05f);
            float rOut = fW * 0.65f;
            glColor4f(0.20f, 0.92f, 1.0f, 0.0f);
            glVertex2f(fW * 0.5f + cosf(angle) * rIn,  fH * 0.5f + sinf(angle) * rIn);
            glColor4f(0.20f, 0.95f, 1.0f, 0.18f + 0.10f * pulse);
            glVertex2f(fW * 0.5f + cosf(angle) * rOut, fH * 0.5f + sinf(angle) * rOut);
        }
        glEnd();
        glLineWidth(1.0f);
    }

    // Vignette Merah saat Terkena Kerusakan atau Lambung Kritis (<30%)
    bool criticalHull = (sub.hullIntegrity > 0.0f && sub.hullIntegrity < 30.0f);
    if (damageFlashTimer > 0.0f || isPenalized || criticalHull) {
        float warnAlpha = 0.0f;
        if (damageFlashTimer > 0.0f) {
            warnAlpha = clampf(damageFlashTimer / 0.7f, 0.0f, 1.0f) * 0.45f;
        } else if (criticalHull) {
            warnAlpha = 0.14f + 0.14f * (0.5f + 0.5f * sinf(globalAnimTime * 10.0f));
        } else {
            warnAlpha = 0.22f;
        }
        float bw = 110.0f;
        glBegin(GL_QUADS);
            glColor4f(1.0f, 0.10f, 0.15f, warnAlpha); glVertex2f(0, 0); glVertex2f(fW, 0);
            glColor4f(1.0f, 0.10f, 0.15f, 0.0f);      glVertex2f(fW, bw); glVertex2f(0, bw);

            glColor4f(1.0f, 0.10f, 0.15f, warnAlpha); glVertex2f(0, fH); glVertex2f(fW, fH);
            glColor4f(1.0f, 0.10f, 0.15f, 0.0f);      glVertex2f(fW, fH - bw); glVertex2f(0, fH - bw);

            glColor4f(1.0f, 0.10f, 0.15f, warnAlpha); glVertex2f(0, 0); glVertex2f(0, fH);
            glColor4f(1.0f, 0.10f, 0.15f, 0.0f);      glVertex2f(bw, fH); glVertex2f(bw, 0);

            glColor4f(1.0f, 0.10f, 0.15f, warnAlpha); glVertex2f(fW, 0); glVertex2f(fW, fH);
            glColor4f(1.0f, 0.10f, 0.15f, 0.0f);      glVertex2f(fW - bw, fH); glVertex2f(fW - bw, 0);
        glEnd();
    }

    if (pickupFlashTimer > 0.0f) {
        float a = clampf(pickupFlashTimer / 1.2f, 0.0f, 1.0f) * 0.22f;
        glColor4f(1.0f, 0.86f, 0.25f, a);
        glBegin(GL_QUADS);
            glVertex2f(0, 0); glVertex2f(fW, 0);
            glVertex2f(fW, fH); glVertex2f(0, fH);
        glEnd();
    }
}

void drawTargetReticle2D(float fW, float fH) {
    float dx = chest.x - sub.x;
    float dy = chest.y - sub.y;
    float dz = chest.z - sub.z;
    float dist = sqrtf(dx * dx + dy * dy + dz * dz);

    if (!chestOnScreen || dist < 4.0f) return;

    float rx = clampf(chestScreenX, 90.0f, fW - 90.0f);
    float ry = clampf(chestScreenY, 165.0f, fH - 95.0f);
    if (fabsf(rx - chestScreenX) > 5.0f || fabsf(ry - chestScreenY) > 5.0f) return;

    float pulse = 0.5f + 0.5f * sinf(globalAnimTime * 5.0f);
    float s = 13.0f + 2.5f * pulse;

    glLineWidth(2.0f);
    glColor4f(1.0f, 0.85f, 0.22f, 0.92f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(rx,     ry + s);
        glVertex2f(rx + s, ry);
        glVertex2f(rx,     ry - s);
        glVertex2f(rx - s, ry);
    glEnd();
    drawFilledCircle(rx, ry, 3.2f, COL_GOLD_BRIGHT, 10);
    glLineWidth(1.0f);

    char tag[48];
    snprintf(tag, sizeof(tag), "PETI HARTA [%.0fm]", dist);
    int tw = getBitmapTextWidth(GLUT_BITMAP_HELVETICA_10, tag);
    drawPill(rx - tw * 0.5f - 8.0f, ry + s + 5.0f, (float)tw + 16.0f, 18.0f,
             Color4{ 0.02f, 0.08f, 0.15f, 0.82f }, Color4{ 1.0f, 0.82f, 0.22f, 0.75f }, 1.0f);
    drawShadowText(rx, ry + s + 10.0f, GLUT_BITMAP_HELVETICA_10, COL_GOLD_BRIGHT, tag, ALIGN_CENTER);
}

void drawCompassBar(float fW, float fH) {
    float cw = 360.0f;
    float ch = 42.0f;
    float cx = fW * 0.5f;
    float x  = cx - cw * 0.5f;
    float y  = fH - 56.0f;

    drawChamferPanel(x, y, cw, ch, 9.0f, COL_PANEL_TOP, COL_PANEL_BOT, COL_CYAN_DIM, 1.4f, true);

    float heading = fmodf(360.0f - fmodf(sub.yaw, 360.0f), 360.0f);
    if (heading < 0.0f) heading += 360.0f;

    const float fovDeg = 75.0f;
    float pxPerDeg = (cw - 28.0f) / (fovDeg * 2.0f);

    int baseTick = ((int)(heading - fovDeg) / 15) * 15 - 15;
    for (int deg = baseTick; deg <= (int)(heading + fovDeg) + 15; deg += 15) {
        float diff = (float)deg - heading;
        while (diff < -180.0f) diff += 360.0f;
        while (diff >  180.0f) diff -= 360.0f;
        if (fabsf(diff) > fovDeg) continue;

        float tx = cx + diff * pxPerDeg;
        int normDeg = ((deg % 360) + 360) % 360;

        bool isMajor = (normDeg % 45 == 0);
        glLineWidth(isMajor ? 1.8f : 1.0f);
        glColor4f(0.35f, 0.85f, 1.0f, isMajor ? 0.85f : 0.40f);
        glBegin(GL_LINES);
            glVertex2f(tx, y + 4.0f);
            glVertex2f(tx, y + (isMajor ? 13.0f : 9.0f));
        glEnd();

        if (isMajor) {
            const char* dirLabel = "";
            if (normDeg == 0)   dirLabel = "N";
            else if (normDeg == 45)  dirLabel = "NE";
            else if (normDeg == 90)  dirLabel = "E";
            else if (normDeg == 135) dirLabel = "SE";
            else if (normDeg == 180) dirLabel = "S";
            else if (normDeg == 225) dirLabel = "SW";
            else if (normDeg == 270) dirLabel = "W";
            else if (normDeg == 315) dirLabel = "NW";

            Color4 lc = (normDeg == 180) ? COL_CYAN_NEON : COL_TEXT_MAIN;
            drawShadowText(tx, y + 20.0f, GLUT_BITMAP_HELVETICA_12, lc, dirLabel, ALIGN_CENTER);
        }
    }
    glLineWidth(1.0f);

    // Penanda Arah Peti Harta Karun Emas pada Kompas
    float dx = chest.x - sub.x;
    float dz = chest.z - sub.z;
    float targetYaw = atan2f(dx, dz) * RAD2DEG;
    float relAngle = sub.yaw - targetYaw;
    while (relAngle < -180.0f) relAngle += 360.0f;
    while (relAngle >  180.0f) relAngle -= 360.0f;

    float clampedRel = clampf(relAngle, -fovDeg + 4.0f, fovDeg - 4.0f);
    float wx = cx + clampedRel * pxPerDeg;
    float wy = y + ch - 7.0f;
    glColor4f(1.0f, 0.84f, 0.20f, 1.0f);
    glBegin(GL_POLYGON);
        glVertex2f(wx,        wy + 5.0f);
        glVertex2f(wx + 5.5f, wy);
        glVertex2f(wx,        wy - 5.0f);
        glVertex2f(wx - 5.5f, wy);
    glEnd();

    glColor4f(0.16f, 0.90f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
        glVertex2f(cx - 5.0f, y + ch + 3.0f);
        glVertex2f(cx + 5.0f, y + ch + 3.0f);
        glVertex2f(cx,        y + ch - 4.0f);
    glEnd();

    // Badge Nama Zona Eksplorasi Sungai di Bawah Kompas!
    const char* zoneTxt = getRiverZoneName(maxDistanceExplored);
    int zTw = getBitmapTextWidth(GLUT_BITMAP_HELVETICA_10, zoneTxt);
    float zPw = (float)zTw + 26.0f;
    drawPill(cx - zPw * 0.5f, y - 22.0f, zPw, 18.0f,
             Color4{ 0.02f, 0.09f, 0.17f, 0.92f }, COL_CYAN_DIM, 1.0f);
    drawShadowText(cx, y - 17.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON, zoneTxt, ALIGN_CENTER);
}

void drawTopLeftQuickBar(float fH) {
    float y = fH - 46.0f;
    float x = 22.0f;

    struct QuickItem { int id; float w; const char* label; };
    QuickItem items[3] = {
        { BTN_HUD_PAUSE,    98.0f,  "[ESC] MENU"    },
        { BTN_HUD_CONTROLS, 108.0f, "[H] KONTROL"   },
        { BTN_HUD_CREDITS,  96.0f,  "[TAB] INFO"    }
    };

    for (int i = 0; i < 3; i++) {
        registerButton(items[i].id, x, y, items[i].w, 28.0f);
        bool hov = (hoveredButtonId == items[i].id);
        drawPill(x, y, items[i].w, 28.0f,
                 hov ? Color4{ 0.08f, 0.30f, 0.48f, 0.95f } : COL_PANEL_TOP,
                 hov ? COL_CYAN_NEON : COL_CYAN_DIM, hov ? 1.8f : 1.2f);
        drawShadowText(x + items[i].w * 0.5f, y + 9.0f, GLUT_BITMAP_HELVETICA_12,
                       hov ? COL_GOLD_BRIGHT : COL_TEXT_MAIN, items[i].label, ALIGN_CENTER);
        x += items[i].w + 8.0f;
    }
}

// Kartu Objektif, Skor Peti & Jarak Eksplorasi Sungai (Kanan-Atas)
void drawObjectiveCard(float fW, float fH) {
    float w = 286.0f;
    float h = 92.0f;
    float x = fW - w - 22.0f;
    float y = fH - h - 16.0f;

    float pulse = 0.5f + 0.5f * sinf(globalAnimTime * 4.0f);
    Color4 brd = (pickupFlashTimer > 0.0f) ? COL_GOLD_BRIGHT : Color4{ 0.85f, 0.68f, 0.20f, 0.72f };
    drawChamferPanel(x, y, w, h, 12.0f, COL_PANEL_TOP, COL_PANEL_BOT, brd, 1.6f, true);
    drawCornerAccents(x, y, w, h, 14.0f, COL_GOLD_BRIGHT, 2.0f);

    drawTreasureIcon2D(x + 38.0f, y + h * 0.5f + 4.0f, 20.0f, pulse);

    // Baris atas: Jarak Jelajah Sungai
    char expBuf[64];
    snprintf(expBuf, sizeof(expBuf), "JELAJAH SUNGAI: %.0f m", maxDistanceExplored);
    drawShadowText(x + 74.0f, y + h - 20.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON, expBuf, ALIGN_LEFT);

    // Angka Peti Terkumpul
    char scoreStr[32];
    snprintf(scoreStr, sizeof(scoreStr), "%02d", treasuresCollected);
    drawVectorText(x + 74.0f, y + 38.0f, 0.22f, 2.5f, COL_GOLD_BRIGHT, scoreStr, ALIGN_LEFT, 0.40f);
    drawShadowText(x + 116.0f, y + 42.0f, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MAIN, "PETI HARTA", ALIGN_LEFT);

    // Jarak ke Target Peti Berikutnya di Hilir
    float dx = chest.x - sub.x;
    float dy = chest.y - sub.y;
    float dz = chest.z - sub.z;
    float dist = sqrtf(dx * dx + dy * dy + dz * dz);
    float prox = 1.0f - clampf((dist - 4.0f) / 72.0f, 0.0f, 1.0f);

    float bx = x + 74.0f;
    float by = y + 12.0f;
    float bw = w - 88.0f;
    drawPill(bx, by, bw, 7.0f, Color4{ 0.04f, 0.14f, 0.24f, 0.90f }, Color4{ 0.2f, 0.5f, 0.7f, 0.4f }, 1.0f);
    if (prox > 0.03f) {
        drawPill(bx, by, bw * prox, 7.0f, (dist < 12.0f) ? COL_GOLD_BRIGHT : COL_CYAN_NEON, Color4{0,0,0,0}, 0.0f);
    }

    char distStr[48];
    snprintf(distStr, sizeof(distStr), "Target: %.0fm", dist);
    drawShadowText(x + w - 14.0f, y + 23.0f, GLUT_BITMAP_HELVETICA_10,
                   (dist < 12.0f) ? COL_GOLD_BRIGHT : COL_TEXT_MUTED, distStr, ALIGN_RIGHT);
}

void drawDepthGauge(float fH) {
    float w = 66.0f;
    float h = 210.0f;
    float x = 22.0f;
    float y = fH * 0.5f - h * 0.5f + 22.0f;

    drawChamferPanel(x, y, w, h, 8.0f, COL_PANEL_TOP, COL_PANEL_BOT, COL_CYAN_DIM, 1.3f, true);
    drawShadowText(x + w * 0.5f, y + h - 16.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON, "DEPTH", ALIGN_CENTER);

    float barX = x + 14.0f;
    float barY = y + 28.0f;
    float barH = h - 54.0f;

    glBegin(GL_QUADS);
        glColor4f(0.20f, 0.92f, 1.0f, 0.85f); glVertex2f(barX, barY + barH); glVertex2f(barX + 8.0f, barY + barH);
        glColor4f(0.06f, 0.28f, 0.72f, 0.85f); glVertex2f(barX + 8.0f, barY); glVertex2f(barX, barY);
    glEnd();

    for (int t = 0; t <= 6; t++) {
        float ty = barY + (t / 6.0f) * barH;
        glColor4f(0.6f, 0.85f, 1.0f, 0.55f);
        glBegin(GL_LINES);
            glVertex2f(barX + 10.0f, ty);
            glVertex2f(barX + (t % 2 == 0 ? 18.0f : 14.0f), ty);
        glEnd();
    }

    float normY = clampf((sub.y - (OCEAN_FLOOR + 2.0f)) / (OCEAN_CEILING - (OCEAN_FLOOR + 2.0f)), 0.0f, 1.0f);
    float ptrY = barY + normY * barH;

    glColor4f(1.0f, 0.84f, 0.22f, 1.0f);
    glBegin(GL_TRIANGLES);
        glVertex2f(barX - 6.0f, ptrY + 5.0f);
        glVertex2f(barX - 6.0f, ptrY - 5.0f);
        glVertex2f(barX + 2.0f, ptrY);
    glEnd();

    float depthMeters = OCEAN_CEILING - sub.y;
    char dBuf[24];
    snprintf(dBuf, sizeof(dBuf), "%.1fm", depthMeters);
    drawShadowText(x + w - 6.0f, ptrY - 4.0f, GLUT_BITMAP_HELVETICA_10, COL_GOLD_BRIGHT, dBuf, ALIGN_RIGHT);
    drawShadowText(x + w * 0.5f, y + 9.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED, "DASAR", ALIGN_CENTER);
}

// Radar Sonar Melingkar yang Menggambar Dinding Alur Sungai Berkelok secara Live!
void drawSonarRadar() {
    float r  = 74.0f;
    float cx = 22.0f + r + 6.0f;
    float cy = 22.0f + r + 14.0f;

    drawFilledCircle(cx, cy, r + 5.0f, Color4{ 0.01f, 0.05f, 0.10f, 0.92f }, 44);
    drawFilledCircle(cx, cy, r,        Color4{ 0.02f, 0.11f, 0.18f, 0.90f }, 44);

    drawCircleStroke(cx, cy, r * 0.36f, Color4{ 0.15f, 0.70f, 0.85f, 0.22f }, 1.0f, 32);
    drawCircleStroke(cx, cy, r * 0.70f, Color4{ 0.15f, 0.70f, 0.85f, 0.25f }, 1.0f, 36);

    float fwdX = sinf(sub.yaw * DEG2RAD);
    float fwdZ = cosf(sub.yaw * DEG2RAD);
    float rgtX = -cosf(sub.yaw * DEG2RAD);
    float rgtZ =  sinf(sub.yaw * DEG2RAD);
    const float maxRange = 54.0f;

    // 1. Gambar Garis Tebing Kiri & Kanan Sungai Berkelok pada Layar Sonar!
    for (int bank = -1; bank <= 1; bank += 2) {
        glLineWidth(2.0f);
        glColor4f(0.18f, 0.88f, 0.98f, 0.72f);
        glBegin(GL_LINE_STRIP);
        for (float dz = -52.0f; dz <= 52.0f; dz += 3.0f) {
            float wz = sub.z + dz;
            if (wz > RIVER_HEADWALL + 2.0f) continue;
            float wx = getRiverCenterX(wz) + bank * getRiverHalfWidth(wz);
            float relX = wx - sub.x;
            float relZ = wz - sub.z;

            float lx = (relX * rgtX + relZ * rgtZ) / maxRange;
            float ly = (relX * fwdX + relZ * fwdZ) / maxRange;
            float d  = sqrtf(lx * lx + ly * ly);
            if (d <= 0.96f) {
                glVertex2f(cx + lx * r, cy + ly * r);
            } else {
                glEnd();
                glBegin(GL_LINE_STRIP);
            }
        }
        glEnd();
    }
    glLineWidth(1.0f);

    // 2. Kerucut Sorot Lampu Kapal Selam
    if (sub.spotlightOn) {
        glBegin(GL_TRIANGLE_FAN);
            glColor4f(1.0f, 0.96f, 0.75f, 0.20f);
            glVertex2f(cx, cy);
            glColor4f(1.0f, 0.96f, 0.75f, 0.0f);
            for (int k = -4; k <= 4; k++) {
                float a = M_PI * 0.5f + (k / 4.0f) * (28.0f * DEG2RAD);
                glVertex2f(cx + cosf(a) * r * 0.70f, cy + sinf(a) * r * 0.70f);
            }
        glEnd();
    }

    // 3. Sapuan Radar Berputar
    glBegin(GL_TRIANGLE_FAN);
        glColor4f(0.16f, 0.95f, 0.75f, 0.24f);
        glVertex2f(cx, cy);
        for (int s = 0; s <= 12; s++) {
            float a = (sonarSweepAngle - s * 3.2f) * DEG2RAD;
            float fade = (1.0f - s / 12.0f) * 0.20f;
            glColor4f(0.16f, 0.95f, 0.75f, fade);
            glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
        }
    glEnd();
    float sweepRad = sonarSweepAngle * DEG2RAD;
    glLineWidth(1.6f);
    glColor4f(0.28f, 1.0f, 0.82f, 0.85f);
    glBegin(GL_LINES);
        glVertex2f(cx, cy);
        glVertex2f(cx + cosf(sweepRad) * r, cy + sinf(sweepRad) * r);
    glEnd();
    glLineWidth(1.0f);

    // 4. Batu Rintangan Tengah Sungai
    for (int i = 0; i < NUM_ROCKS; i++) {
        if (!rocks[i].isHazard) continue;
        float wx = rocks[i].x - sub.x;
        float wz = rocks[i].z - sub.z;
        float lx = (wx * rgtX + wz * rgtZ) / maxRange;
        float ly = (wx * fwdX + wz * fwdZ) / maxRange;
        if (lx * lx + ly * ly <= 0.90f) {
            drawFilledCircle(cx + lx * r, cy + ly * r, 2.3f, Color4{ 0.65f, 0.72f, 0.78f, 0.70f }, 8);
        }
    }

    // 5. Ikan Patroli Sungai (Merah bila dekat!)
    for (int i = 0; i < NUM_FISH; i++) {
        float wx = schoolOfFish[i].posX - sub.x;
        float wz = schoolOfFish[i].posZ - sub.z;
        float lx = (wx * rgtX + wz * rgtZ) / maxRange;
        float ly = (wx * fwdX + wz * fwdZ) / maxRange;
        float d  = sqrtf(lx * lx + ly * ly);
        if (d <= 0.94f) {
            bool danger = (d * maxRange < 7.0f);
            drawFilledCircle(cx + lx * r, cy + ly * r, danger ? 3.8f : 3.0f,
                             danger ? COL_CRIMSON : COL_AMBER, 10);
        }
    }

    // 6. Peti Harta Karun Emas (Diklem di tepi radar jika masih jauh di tikungan depan!)
    {
        float wx = chest.x - sub.x;
        float wz = chest.z - sub.z;
        float lx = (wx * rgtX + wz * rgtZ) / maxRange;
        float ly = (wx * fwdX + wz * fwdZ) / maxRange;
        float d  = sqrtf(lx * lx + ly * ly);
        if (d > 0.90f) {
            lx = (lx / d) * 0.90f;
            ly = (ly / d) * 0.90f;
        }
        float tx = cx + lx * r;
        float ty = cy + ly * r;
        float tp = 0.5f + 0.5f * sinf(globalAnimTime * 6.0f);
        drawFilledCircle(tx, ty, 6.5f + 2.5f * tp, Color4{ 1.0f, 0.85f, 0.20f, 0.30f }, 14);
        drawFilledCircle(tx, ty, 4.2f, COL_GOLD_BRIGHT, 12);
    }

    // Simbol Kapal Selam di Pusat
    glColor4f(0.95f, 0.98f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
        glVertex2f(cx,        cy + 5.5f);
        glVertex2f(cx - 4.2f, cy - 4.5f);
        glVertex2f(cx + 4.2f, cy - 4.5f);
    glEnd();

    drawCircleStroke(cx, cy, r, COL_CYAN_NEON, 1.8f, 44);
    drawCircleStroke(cx, cy, r + 4.5f, COL_CYAN_DIM, 1.0f, 44);

    drawPill(cx - 58.0f, 14.0f, 116.0f, 18.0f, COL_PANEL_BOT, COL_CYAN_DIM, 1.0f);
    drawShadowText(cx, 19.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON, "SONAR SUNGAI [54m]", ALIGN_CENTER);
}

// Kluster Kokpit 2-Tingkat Tengah-Bawah (DILENGKAPI BAR KETAHANAN KAPAL SELAM!)
void drawCockpitCluster(float fW) {
    float w = 500.0f;
    float h = 152.0f;
    float x = fW * 0.5f - w * 0.5f;
    float y = 16.0f;

    bool hullCritical = (sub.hullIntegrity < 30.0f);
    Color4 borderC = (damageFlashTimer > 0.0f || hullCritical) ? COL_CRIMSON :
                     (sub.isBoosting ? COL_CYAN_NEON : COL_CYAN_DIM);

    drawChamferPanel(x, y, w, h, 14.0f, COL_PANEL_TOP, COL_PANEL_BOT, borderC,
                     (damageFlashTimer > 0.0f || hullCritical) ? 2.2f : 1.5f, true);
    drawCornerAccents(x, y, w, h, 16.0f, borderC, 2.0f);

    // =========================================================================
    // TINGKAT ATAS: BAR KETAHANAN KAPAL SELAM (SUBMARINE HULL INTEGRITY BAR)
    // =========================================================================
    float hullRatio = clampf(sub.hullIntegrity / MAX_HULL_HP, 0.0f, 1.0f);
    float lagRatio  = clampf(sub.hullDisplayLag / MAX_HULL_HP, 0.0f, 1.0f);

    Color4 hullColor = COL_EMERALD;
    const char* hullStateTxt = "KONDISI PRIMA";
    if (hullRatio <= 0.30f) {
        hullColor = COL_CRIMSON;
        hullStateTxt = "KRITIS - BAHAYA HANCUR!";
    } else if (hullRatio <= 0.60f) {
        hullColor = COL_AMBER;
        hullStateTxt = "WASPADA - LAMBUNG RETAK";
    }

    float hTopY = y + h - 20.0f;
    drawShieldIcon2D(x + 26.0f, hTopY - 8.0f, 10.0f, hullColor);
    drawShadowText(x + 42.0f, hTopY - 4.0f, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MAIN,
                   "KETAHANAN KAPAL SELAM", ALIGN_LEFT);

    char hpPctBuf[48];
    snprintf(hpPctBuf, sizeof(hpPctBuf), "%s  |  %.0f%%", hullStateTxt, ceilf(sub.hullIntegrity));
    drawShadowText(x + w - 20.0f, hTopY - 4.0f, GLUT_BITMAP_HELVETICA_12, hullColor, hpPctBuf, ALIGN_RIGHT);

    // Track Bar Ketahanan Berlapis (Latar Gelap -> Bar Trauma Tertunda -> Bar Aktif)
    float hbX = x + 42.0f;
    float hbY = hTopY - 22.0f;
    float hbW = w - 62.0f;
    float hbH = 12.0f;

    drawPill(hbX, hbY, hbW, hbH, Color4{ 0.04f, 0.10f, 0.18f, 0.95f }, Color4{ 0.25f, 0.55f, 0.72f, 0.55f }, 1.2f);

    // Bar Trauma Putih/Merah Muda saat baru terkena benturan ikan/tebing
    if (lagRatio > hullRatio + 0.005f) {
        drawPill(hbX, hbY, hbW * lagRatio, hbH, Color4{ 1.0f, 0.55f, 0.45f, 0.85f }, Color4{0,0,0,0}, 0.0f);
    }
    // Bar Ketahanan Inti
    if (hullRatio > 0.005f) {
        float pulseAlpha = hullCritical ? (0.70f + 0.30f * sinf(globalAnimTime * 14.0f)) : 1.0f;
        Color4 activeFill = { hullColor.r, hullColor.g, hullColor.b, pulseAlpha };
        drawPill(hbX, hbY, hbW * hullRatio, hbH, activeFill, Color4{0,0,0,0}, 0.0f);
    }

    // Garis sekat tipis di bawah seksi Hull Bar
    glColor4f(0.18f, 0.65f, 0.85f, 0.25f);
    glBegin(GL_LINES);
        glVertex2f(x + 18.0f, hbY - 6.0f);
        glVertex2f(x + w - 18.0f, hbY - 6.0f);
    glEnd();

    // =========================================================================
    // TINGKAT TENGAH: SPEEDOMETER DIGITAL & 16-SEGMENT THRUST / BOOST BAR
    // =========================================================================
    float knots = fabsf(sub.speed) * 28.0f;
    char spdBuf[24];
    snprintf(spdBuf, sizeof(spdBuf), "%04.1f", knots);
    drawShadowText(x + 20.0f, y + 88.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED, "KECEPATAN", ALIGN_LEFT);
    drawVectorText(x + 20.0f, y + 63.0f, 0.18f, 2.2f,
                   sub.isBoosting ? COL_CYAN_NEON : COL_TEXT_MAIN, spdBuf, ALIGN_LEFT, 0.30f);
    drawShadowText(x + 94.0f, y + 65.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON,
                   sub.speed < -0.02f ? "KTS [REV]" : "KNOTS", ALIGN_LEFT);

    float barStartX = x + 168.0f;
    float barY      = y + 63.0f;
    float ratio     = clampf(fabsf(sub.speed) / 1.25f, 0.0f, 1.0f);
    const int SEGS  = 16;
    float segW      = 15.0f;
    float segGap    = 4.0f;
    float skew      = 4.0f;

    const char* propTitle = isPenalized ? "BENTURAN IKAN! (-70% DAYA DORONG)" :
                            (sub.isBoosting ? "TURBO BOOST AKTIF [SPACE]" : "DAYA DORONG PROPULSI");
    Color4 propCol = isPenalized ? COL_CRIMSON : (sub.isBoosting ? COL_GOLD_BRIGHT : COL_TEXT_MUTED);
    drawShadowText(barStartX, y + 88.0f, GLUT_BITMAP_HELVETICA_10, propCol, propTitle, ALIGN_LEFT);

    int activeSegs = (int)ceilf(ratio * SEGS);
    for (int s = 0; s < SEGS; s++) {
        float sx = barStartX + s * (segW + segGap);
        bool lit = (s < activeSegs);
        Color4 sc = !lit ? Color4{ 0.06f, 0.16f, 0.26f, 0.70f } :
                    (isPenalized ? COL_CRIMSON : (s >= 11 ? COL_GOLD_BRIGHT : COL_CYAN_NEON));
        setCol(sc);
        glBegin(GL_QUADS);
            glVertex2f(sx,               barY);
            glVertex2f(sx + segW,        barY);
            glVertex2f(sx + segW + skew, barY + 15.0f);
            glVertex2f(sx + skew,        barY + 15.0f);
        glEnd();
    }

    // =========================================================================
    // TINGKAT BAWAH: PIL SISTEM INTERAKTIF & STRIP SKALA GEOMETRI
    // =========================================================================
    float rowY = y + 31.0f;

    // 1) Spotlight Toggle Pill (F1)
    float p1X = x + 18.0f, p1W = 140.0f;
    registerButton(BTN_HUD_SPOTLIGHT, p1X, rowY, p1W, 23.0f);
    bool hovSpot = (hoveredButtonId == BTN_HUD_SPOTLIGHT);
    drawPill(p1X, rowY, p1W, 23.0f,
             hovSpot ? Color4{ 0.08f, 0.28f, 0.38f, 0.95f } : Color4{ 0.03f, 0.12f, 0.20f, 0.90f },
             sub.spotlightOn ? COL_EMERALD : Color4{ 0.55f, 0.40f, 0.35f, 0.7f }, 1.3f);
    drawFilledCircle(p1X + 13.0f, rowY + 11.5f, 4.0f, sub.spotlightOn ? COL_EMERALD : COL_CRIMSON, 10);
    drawShadowText(p1X + 24.0f, rowY + 7.0f, GLUT_BITMAP_HELVETICA_10,
                   sub.spotlightOn ? COL_EMERALD : COL_TEXT_MUTED,
                   sub.spotlightOn ? "[F1] SOROT: ON" : "[F1] SOROT: OFF", ALIGN_LEFT);

    // 2) Camera Mode Toggle Pill (C)
    float p2X = p1X + p1W + 8.0f, p2W = 152.0f;
    registerButton(BTN_HUD_CAMERA, p2X, rowY, p2W, 23.0f);
    bool hovCam = (hoveredButtonId == BTN_HUD_CAMERA);
    drawPill(p2X, rowY, p2W, 23.0f,
             hovCam ? Color4{ 0.08f, 0.28f, 0.42f, 0.95f } : Color4{ 0.03f, 0.12f, 0.20f, 0.90f },
             COL_CYAN_DIM, 1.3f);
    drawShadowText(p2X + p2W * 0.5f, rowY + 7.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON,
                   currentCamMode == CAM_CHASE ? "[C] CAM: CHASE 3D" : "[C] CAM: ORBIT 360", ALIGN_CENTER);

    // 3) Riwayat Benturan Biota
    float p3X = p2X + p2W + 8.0f, p3W = w - (p3X - x) - 18.0f;
    char hitBuf[48];
    snprintf(hitBuf, sizeof(hitBuf), "Benturan Ikan: %dx", fishCollisionCount);
    Color4 hitCol = isPenalized ? COL_CRIMSON : (fishCollisionCount > 0 ? COL_AMBER : COL_EMERALD);
    drawPill(p3X, rowY, p3W, 23.0f, Color4{ 0.03f, 0.11f, 0.19f, 0.90f }, hitCol, 1.2f);
    drawShadowText(p3X + p3W * 0.5f, rowY + 7.0f, GLUT_BITMAP_HELVETICA_10, hitCol, hitBuf, ALIGN_CENTER);

    // Strip Skala Transformasi 3D
    char scaleStr[128];
    snprintf(scaleStr, sizeof(scaleStr),
             "SKALA 3D  |  Global [+/-]: %.2fx   |   Kapal [PgUp/Dn]: %.2fx   |   Biota [Home/End]: %.2fx",
             globalScale, sub.scale, marineLifeScale);
    Color4 scCol = (scaleHighlightTimer > 0.0f) ? COL_GOLD_BRIGHT : COL_TEXT_MUTED;
    drawShadowText(x + w * 0.5f, y + 10.0f, GLUT_BITMAP_HELVETICA_10, scCol, scaleStr, ALIGN_CENTER);
}

void drawQuickControlsHint(float fW) {
    float w = 250.0f;
    float h = 114.0f;
    float x = fW - w - 22.0f;
    float y = 16.0f;

    drawChamferPanel(x, y, w, h, 10.0f, COL_PANEL_TOP, COL_PANEL_BOT, COL_CYAN_DIM, 1.2f, true);
    drawShadowText(x + 14.0f, y + h - 18.0f, GLUT_BITMAP_HELVETICA_10, COL_GOLD_BRIGHT,
                   "PANDUAN RINGKAS", ALIGN_LEFT);
    drawShadowText(x + w - 12.0f, y + h - 18.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "[F2] HUD", ALIGN_RIGHT);

    float r1Y = y + 68.0f;
    float kw = drawKeycap(x + 14.0f, r1Y, 16.0f, "ARROWS");
    drawShadowText(x + 20.0f + kw, r1Y + 4.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MAIN, "Susuri Sungai", ALIGN_LEFT);

    float r2Y = y + 46.0f;
    float kw2 = drawKeycap(x + 14.0f, r2Y, 16.0f, "WASD");
    drawShadowText(x + 20.0f + kw2, r2Y + 4.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MAIN, "Selam & Geser", ALIGN_LEFT);

    float r3Y = y + 24.0f;
    float kw3 = drawKeycap(x + 14.0f, r3Y, 16.0f, "SPACE", sub.isBoosting);
    drawShadowText(x + 20.0f + kw3, r3Y + 4.0f, GLUT_BITMAP_HELVETICA_10,
                   sub.isBoosting ? COL_CYAN_NEON : COL_TEXT_MAIN, "Turbo Boost", ALIGN_LEFT);

    drawShadowText(x + 14.0f, y + 7.0f, GLUT_BITMAP_HELVETICA_10, COL_AMBER,
                   "Peti Emas = +12% Perbaikan!", ALIGN_LEFT);
}

void drawToastBanner(float fW, float fH) {
    if (toastTimer <= 0.0f) return;

    float progress = toastTimer / toastDuration;
    float alpha = 1.0f;
    if (progress > 0.88f) alpha = (1.0f - progress) / 0.12f;
    else if (progress < 0.22f) alpha = progress / 0.22f;
    alpha = clampf(alpha, 0.0f, 1.0f);

    int tw = getBitmapTextWidth(GLUT_BITMAP_HELVETICA_12, toastMessage);
    float bw = (float)tw + 48.0f;
    if (bw < 240.0f) bw = 240.0f;
    float bh = 34.0f;
    float bx = fW * 0.5f - bw * 0.5f;
    float by = fH - 122.0f + (1.0f - alpha) * 8.0f;

    Color4 bgTop = { 0.03f, 0.13f, 0.24f, 0.92f * alpha };
    Color4 bgBot = { 0.02f, 0.07f, 0.14f, 0.95f * alpha };
    Color4 brd   = { toastAccent.r, toastAccent.g, toastAccent.b, alpha };
    Color4 txt   = { 0.96f, 0.98f, 1.0f, alpha };

    drawChamferPanel(bx, by, bw, bh, 8.0f, bgTop, bgBot, brd, 1.8f, true);
    drawShadowText(fW * 0.5f, by + 12.0f, GLUT_BITMAP_HELVETICA_12, txt, toastMessage, ALIGN_CENTER);
}

// ==============================================================================
// LAYAR MENU UTAMA, MENU JEDA, LAYAR GAME OVER, DAN MODAL INFORMASI
// ==============================================================================

void drawMainMenuOverlay(float fW, float fH) {
    glBegin(GL_QUADS);
        glColor4f(0.008f, 0.032f, 0.075f, 0.92f); glVertex2f(0.0f, 0.0f);
        glColor4f(0.010f, 0.045f, 0.105f, 0.72f); glVertex2f(fW * 0.52f, 0.0f);
        glColor4f(0.010f, 0.045f, 0.105f, 0.72f); glVertex2f(fW * 0.52f, fH);
        glColor4f(0.008f, 0.032f, 0.075f, 0.92f); glVertex2f(0.0f, fH);

        glColor4f(0.010f, 0.045f, 0.105f, 0.72f); glVertex2f(fW * 0.52f, 0.0f);
        glColor4f(0.010f, 0.045f, 0.105f, 0.05f); glVertex2f(fW, 0.0f);
        glColor4f(0.010f, 0.045f, 0.105f, 0.05f); glVertex2f(fW, fH);
        glColor4f(0.010f, 0.045f, 0.105f, 0.72f); glVertex2f(fW * 0.52f, fH);
    glEnd();

    float leftX = 68.0f;
    float logoTopY = fH - 125.0f;

    drawSubmarineLogoEmblem(leftX + 36.0f, logoTopY + 12.0f, 36.0f);

    drawVectorText(leftX + 88.0f, logoTopY + 18.0f, 0.34f, 3.2f, COL_TEXT_MAIN,
                   "ABYSS", ALIGN_LEFT, 0.45f);
    drawVectorText(leftX + 252.0f, logoTopY + 18.0f, 0.34f, 3.2f, COL_CYAN_NEON,
                   "EXPLORER", ALIGN_LEFT, 0.55f);

    drawShadowText(leftX + 90.0f, logoTopY - 8.0f, GLUT_BITMAP_HELVETICA_12, COL_GOLD_BRIGHT,
                   "EKSPLORASI NGARAI SUNGAI BAWAH LAUT  |  3D SURVIVAL", ALIGN_LEFT);

    glLineWidth(1.5f);
    glBegin(GL_LINES);
        glColor4f(0.16f, 0.89f, 1.0f, 0.85f); glVertex2f(leftX, logoTopY - 28.0f);
        glColor4f(0.16f, 0.89f, 1.0f, 0.0f);  glVertex2f(leftX + 460.0f, logoTopY - 28.0f);
    glEnd();
    glLineWidth(1.0f);

    float btnW = 405.0f;
    float btnH = 56.0f;
    float gap  = 14.0f;
    float startY = logoTopY - 104.0f;

    drawMenuButton(BTN_MENU_PLAY, leftX, startY, btnW, btnH,
                   "MULAI EKSPEDISI SUNGAI", "Susuri kelokan ngarai, jaga lambung kapal, & buru harta!",
                   (activeModal == MODAL_NONE && menuSelectedIndex == 0));

    drawMenuButton(BTN_MENU_CONTROLS, leftX, startY - (btnH + gap), btnW, btnH,
                   "PANDUAN KONTROL & SKALA", "Navigasi kapal selam, kamera 360, & transformasi 3D",
                   (activeModal == MODAL_NONE && menuSelectedIndex == 1));

    drawMenuButton(BTN_MENU_CREDITS, leftX, startY - 2.0f * (btnH + gap), btnW, btnH,
                   "TIM PENGEMBANG & PROYEK", "Identitas mahasiswa USU & spesifikasi objek GLUT",
                   (activeModal == MODAL_NONE && menuSelectedIndex == 2));

    drawMenuButton(BTN_MENU_EXIT, leftX, startY - 3.0f * (btnH + gap), btnW, btnH,
                   "KELUAR PERMAINAN", "Tutup aplikasi simulasi",
                   (activeModal == MODAL_NONE && menuSelectedIndex == 3));

    drawShadowText(leftX + 6.0f, 76.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "Navigasi: Klik Mouse  atau  [Panah Atas/Bawah] + [ENTER]   |   [F11] Layar Penuh", ALIGN_LEFT);

    float footH = 44.0f;
    drawChamferPanel(24.0f, 16.0f, fW - 48.0f, footH, 8.0f,
                     Color4{ 0.02f, 0.08f, 0.15f, 0.84f }, Color4{ 0.01f, 0.05f, 0.10f, 0.88f },
                     COL_CYAN_DIM, 1.0f, false);
    drawShadowText(42.0f, 41.0f, GLUT_BITMAP_HELVETICA_12, COL_CYAN_NEON,
                   "Proyek Akhir Praktikum Grafika Komputer  -  S-1 Ilmu Komputer Universitas Sumatera Utara", ALIGN_LEFT);
    drawShadowText(42.0f, 24.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MAIN,
                   "Tim: 1. Frito Radestya S. (241401030)   |   2. Muhammad Al Farel Azhar (241401009)", ALIGN_LEFT);
    drawShadowText(fW - 42.0f, 32.0f, GLUT_BITMAP_HELVETICA_12, COL_GOLD_BRIGHT,
                   "Dosen Pengampu: Herriance, S.T., M.Kom.", ALIGN_RIGHT);
}

void drawPauseOverlay(float fW, float fH) {
    glColor4f(0.005f, 0.025f, 0.055f, 0.72f);
    glBegin(GL_QUADS);
        glVertex2f(0, 0); glVertex2f(fW, 0);
        glVertex2f(fW, fH); glVertex2f(0, fH);
    glEnd();

    float pw = 460.0f;
    float ph = 425.0f;
    float px = fW * 0.5f - pw * 0.5f;
    float py = fH * 0.5f - ph * 0.5f;

    drawChamferPanel(px, py, pw, ph, 16.0f, COL_PANEL_TOP, COL_PANEL_BOT, COL_CYAN_NEON, 2.0f, true);
    drawCornerAccents(px, py, pw, ph, 22.0f, COL_GOLD_BRIGHT, 2.5f);

    drawVectorText(fW * 0.5f, py + ph - 44.0f, 0.22f, 2.6f, COL_CYAN_NEON,
                   "EKSPEDISI DIJEDA", ALIGN_CENTER, 0.40f);

    char statLine[112];
    snprintf(statLine, sizeof(statLine), "Ketahanan: %.0f%%   |   Jelajah: %.0fm   |   Peti: %d",
             ceilf(sub.hullIntegrity), maxDistanceExplored, treasuresCollected);
    drawShadowText(fW * 0.5f, py + ph - 68.0f, GLUT_BITMAP_HELVETICA_12, COL_GOLD_BRIGHT, statLine, ALIGN_CENTER);

    float bw = pw - 64.0f;
    float bh = 46.0f;
    float gap = 11.0f;
    float bx = px + 32.0f;
    float startY = py + ph - 134.0f;

    drawMenuButton(BTN_PAUSE_RESUME,   bx, startY,                  bw, bh, "LANJUTKAN EKSPEDISI [ENTER / P]", "", pauseSelectedIndex == 0);
    drawMenuButton(BTN_PAUSE_RESET,    bx, startY - (bh + gap),     bw, bh, "ULANGI DARI HULU SUNGAI [R]",     "", pauseSelectedIndex == 1);
    drawMenuButton(BTN_PAUSE_CONTROLS, bx, startY - 2*(bh + gap),   bw, bh, "PANDUAN KONTROL & SKALA [H]",     "", pauseSelectedIndex == 2);
    drawMenuButton(BTN_PAUSE_MAINMENU, bx, startY - 3*(bh + gap),   bw, bh, "KEMBALI KE MENU UTAMA [M]",       "", pauseSelectedIndex == 3);
    drawMenuButton(BTN_PAUSE_EXIT,     bx, startY - 4*(bh + gap),   bw, bh, "KELUAR DARI PERMAINAN [Q]",       "", pauseSelectedIndex == 4);
}

// Layar Dramatis Saat Ketahanan Kapal Selam Habis (GAME OVER OVERLAY)
void drawGameOverOverlay(float fW, float fH) {
    glColor4f(0.08f, 0.01f, 0.02f, 0.78f);
    glBegin(GL_QUADS);
        glVertex2f(0, 0); glVertex2f(fW, 0);
        glVertex2f(fW, fH); glVertex2f(0, fH);
    glEnd();

    float pw = 510.0f;
    float ph = 415.0f;
    float px = fW * 0.5f - pw * 0.5f;
    float py = fH * 0.5f - ph * 0.5f;

    drawChamferPanel(px, py, pw, ph, 18.0f,
                     Color4{ 0.14f, 0.03f, 0.05f, 0.94f }, Color4{ 0.06f, 0.015f, 0.03f, 0.96f },
                     COL_CRIMSON, 2.4f, true);
    drawCornerAccents(px, py, pw, ph, 24.0f, COL_GOLD_BRIGHT, 2.6f);

    drawVectorText(fW * 0.5f, py + ph - 48.0f, 0.23f, 2.8f, COL_CRIMSON,
                   "KAPAL SELAM RUSAK", ALIGN_CENTER, 0.45f);
    drawShadowText(fW * 0.5f, py + ph - 72.0f, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MAIN,
                   gameOverReason, ALIGN_CENTER);

    // Kotak Ringkasan Pencapaian Ekspedisi
    float sbX = px + 34.0f;
    float sbY = py + ph - 182.0f;
    float sbW = pw - 68.0f;
    float sbH = 92.0f;
    drawChamferPanel(sbX, sbY, sbW, sbH, 10.0f,
                     Color4{ 0.03f, 0.09f, 0.15f, 0.90f }, Color4{ 0.02f, 0.05f, 0.10f, 0.92f },
                     COL_CYAN_DIM, 1.2f, false);

    char line1[96], line2[96], line3[96];
    snprintf(line1, sizeof(line1), "Peti Harta Karun Terkumpul : %d Peti", treasuresCollected);
    snprintf(line2, sizeof(line2), "Jarak Sungai Dijelajahi    : %.1f meter (%s)",
             maxDistanceExplored, getRiverZoneName(maxDistanceExplored));
    snprintf(line3, sizeof(line3), "Waktu Bertahan & Benturan  : %.0f detik  |  %d Benturan Ikan",
             sessionPlayTime, fishCollisionCount);

    drawShadowText(sbX + 18.0f, sbY + 66.0f, GLUT_BITMAP_HELVETICA_12, COL_GOLD_BRIGHT, line1, ALIGN_LEFT);
    drawShadowText(sbX + 18.0f, sbY + 41.0f, GLUT_BITMAP_HELVETICA_12, COL_CYAN_NEON,   line2, ALIGN_LEFT);
    drawShadowText(sbX + 18.0f, sbY + 16.0f, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MUTED,  line3, ALIGN_LEFT);

    float bw = pw - 68.0f;
    float bh = 48.0f;
    float gap = 12.0f;
    float bx = px + 34.0f;
    float startY = py + 150.0f;

    drawMenuButton(BTN_GAMEOVER_RETRY,    bx, startY,                bw, bh, "COBA LAGI EKSPEDISI [ENTER / R]", "", gameOverSelectedIndex == 0);
    drawMenuButton(BTN_GAMEOVER_MAINMENU, bx, startY - (bh + gap),   bw, bh, "KEMBALI KE MENU UTAMA [M]",       "", gameOverSelectedIndex == 1);
    drawMenuButton(BTN_GAMEOVER_EXIT,     bx, startY - 2*(bh + gap), bw, bh, "KELUAR DARI PERMAINAN [Q]",       "", gameOverSelectedIndex == 2);
}

void drawControlsModal(float fW, float fH) {
    glColor4f(0.005f, 0.020f, 0.048f, 0.80f);
    glBegin(GL_QUADS);
        glVertex2f(0, 0); glVertex2f(fW, 0);
        glVertex2f(fW, fH); glVertex2f(0, fH);
    glEnd();

    float mw = 790.0f;
    float mh = 480.0f;
    if (mw > fW - 40.0f) mw = fW - 40.0f;
    float mx = fW * 0.5f - mw * 0.5f;
    float my = fH * 0.5f - mh * 0.5f;

    drawChamferPanel(mx, my, mw, mh, 18.0f, COL_PANEL_TOP, COL_PANEL_BOT, COL_CYAN_NEON, 2.0f, true);
    drawCornerAccents(mx, my, mw, mh, 24.0f, COL_GOLD_BRIGHT, 2.4f);

    drawVectorText(fW * 0.5f, my + mh - 42.0f, 0.20f, 2.4f, COL_CYAN_NEON,
                   "PANDUAN KONTROL & MEKANIK SURVIVAL", ALIGN_CENTER, 0.40f);
    drawShadowText(fW * 0.5f, my + mh - 64.0f, GLUT_BITMAP_HELVETICA_12, COL_GOLD_BRIGHT,
                   "Hindari senggolan ikan (-18% Ketahanan) & tebing sungai! Ambil Peti Emas (+12% Perbaikan)", ALIGN_CENTER);

    float col1X = mx + 34.0f;
    float col2X = mx + mw * 0.52f;
    float topRowY = my + mh - 106.0f;
    float rowStep = 38.0f;

    drawShadowText(col1X, topRowY, GLUT_BITMAP_HELVETICA_12, COL_CYAN_NEON,
                   "NAVIGASI MENELUSURI SUNGAI", ALIGN_LEFT);

    struct KeyRow { const char* key; const char* desc; };
    KeyRow leftRows[6] = {
        { "PANAH ATAS / BAWAH",  "Maju & Mundur Propulsi Kapal" },
        { "PANAH KIRI / KANAN",  "Belok Mengikuti Kelokan Sungai (Yaw)" },
        { "W / S",               "Naik & Turun Kedalaman (Depth Pitch)" },
        { "A / D",               "Geser Samping Menghindari Ikan (Strafe)" },
        { "Q / E",               "Miring Kapal (Roll) & Rotasi Batu" },
        { "SPACE (TAHAN)",       "Turbo Boost & Semburan Gelembung" }
    };

    for (int i = 0; i < 6; i++) {
        float ry = topRowY - 32.0f - i * rowStep;
        float kw = drawKeycap(col1X, ry, 20.0f, leftRows[i].key, i == 5);
        drawShadowText(col1X + kw + 12.0f, ry + 5.0f, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MAIN, leftRows[i].desc, ALIGN_LEFT);
    }

    drawShadowText(col2X, topRowY, GLUT_BITMAP_HELVETICA_12, COL_CYAN_NEON,
                   "KAMERA, PENCAHAYAAN & SKALA OBJEK", ALIGN_LEFT);

    KeyRow rightRows[7] = {
        { "F1",              "Nyalakan / Padamkan Lampu Sorot" },
        { "C",               "Ganti Kamera (Chase / Orbit 360)" },
        { "I / J / K / L",   "Putar Kamera Orbit 360 (atau Drag Mouse)" },
        { "SCROLL MOUSE",    "Perbesar / Perkecil Jarak Kamera" },
        { "PGUP / PGDN",     "Skala Geometri Kapal Selam" },
        { "HOME / END",      "Skala Biota Laut (Ikan & Karang)" },
        { "+ / -   |   R",   "Skala Global Dunia 3D  |  Reset Misi" }
    };

    for (int i = 0; i < 7; i++) {
        float ry = topRowY - 32.0f - i * 34.0f;
        float kw = drawKeycap(col2X, ry, 20.0f, rightRows[i].key);
        drawShadowText(col2X + kw + 12.0f, ry + 5.0f, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MAIN, rightRows[i].desc, ALIGN_LEFT);
    }

    float closeW = 240.0f, closeH = 38.0f;
    float closeX = fW * 0.5f - closeW * 0.5f;
    float closeY = my + 22.0f;
    registerButton(BTN_MODAL_CLOSE, closeX, closeY, closeW, closeH);
    bool hov = (hoveredButtonId == BTN_MODAL_CLOSE);
    drawPill(closeX, closeY, closeW, closeH,
             hov ? Color4{ 0.12f, 0.45f, 0.65f, 0.96f } : Color4{ 0.05f, 0.22f, 0.36f, 0.92f },
             hov ? COL_GOLD_BRIGHT : COL_CYAN_NEON, 1.8f);
    drawShadowText(fW * 0.5f, closeY + 13.0f, GLUT_BITMAP_HELVETICA_12,
                   hov ? COL_GOLD_BRIGHT : COL_TEXT_MAIN, "TUTUP PANDUAN [ESC / H]", ALIGN_CENTER);
}

void drawCreditsModal(float fW, float fH) {
    glColor4f(0.005f, 0.020f, 0.048f, 0.82f);
    glBegin(GL_QUADS);
        glVertex2f(0, 0); glVertex2f(fW, 0);
        glVertex2f(fW, fH); glVertex2f(0, fH);
    glEnd();

    float mw = 760.0f;
    float mh = 440.0f;
    if (mw > fW - 40.0f) mw = fW - 40.0f;
    float mx = fW * 0.5f - mw * 0.5f;
    float my = fH * 0.5f - mh * 0.5f;

    drawChamferPanel(mx, my, mw, mh, 18.0f, COL_PANEL_TOP, COL_PANEL_BOT, COL_GOLD_BRIGHT, 2.0f, true);
    drawCornerAccents(mx, my, mw, mh, 24.0f, COL_CYAN_NEON, 2.4f);

    drawVectorText(fW * 0.5f, my + mh - 44.0f, 0.20f, 2.4f, COL_GOLD_BRIGHT,
                   "TIM PENGEMBANG & ARSITEKTUR PROYEK", ALIGN_CENTER, 0.40f);
    drawShadowText(fW * 0.5f, my + mh - 68.0f, GLUT_BITMAP_HELVETICA_12, COL_CYAN_NEON,
                   "Proyek Akhir Praktikum Grafika Komputer  |  S-1 Ilmu Komputer Universitas Sumatera Utara", ALIGN_CENTER);
    drawShadowText(fW * 0.5f, my + mh - 88.0f, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MAIN,
                   "Dosen Pengampu: Herriance, S.T., M.Kom.", ALIGN_CENTER);

    float cardW = (mw - 76.0f) * 0.5f;
    float cardH = 195.0f;
    float cardY = my + 112.0f;

    float c1X = mx + 28.0f;
    drawChamferPanel(c1X, cardY, cardW, cardH, 12.0f,
                     Color4{ 0.04f, 0.14f, 0.25f, 0.92f }, Color4{ 0.02f, 0.08f, 0.16f, 0.95f },
                     COL_CYAN_NEON, 1.4f, false);
    drawShadowText(c1X + 18.0f, cardY + cardH - 28.0f, GLUT_BITMAP_HELVETICA_18, COL_GOLD_BRIGHT,
                   "Frito Radestya S.", ALIGN_LEFT);
    drawPill(c1X + 18.0f, cardY + cardH - 56.0f, 118.0f, 20.0f, Color4{ 0.08f, 0.28f, 0.42f, 0.9f }, COL_CYAN_DIM, 1.0f);
    drawShadowText(c1X + 77.0f, cardY + cardH - 50.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON, "NIM: 241401030", ALIGN_CENTER);

    drawShadowText(c1X + 18.0f, cardY + 105.0f, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MAIN,
                   "Fokus Pengembangan:", ALIGN_LEFT);
    drawShadowText(c1X + 18.0f, cardY + 82.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "> Pemodelan 3D Kapal Selam Peneliti", ALIGN_LEFT);
    drawShadowText(c1X + 18.0f, cardY + 62.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "> Pemodelan Peti Harta Karun Emas", ALIGN_LEFT);
    drawShadowText(c1X + 18.0f, cardY + 42.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "> Isolasi Matriks Baling-baling (glPushMatrix)", ALIGN_LEFT);
    drawShadowText(c1X + 18.0f, cardY + 22.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "> Dual Lighting (GL_LIGHT0 & Spotlight F1)", ALIGN_LEFT);

    float c2X = c1X + cardW + 20.0f;
    drawChamferPanel(c2X, cardY, cardW, cardH, 12.0f,
                     Color4{ 0.04f, 0.14f, 0.25f, 0.92f }, Color4{ 0.02f, 0.08f, 0.16f, 0.95f },
                     COL_CYAN_NEON, 1.4f, false);
    drawShadowText(c2X + 18.0f, cardY + cardH - 28.0f, GLUT_BITMAP_HELVETICA_18, COL_GOLD_BRIGHT,
                   "Muhammad Al Farel Azhar", ALIGN_LEFT);
    drawPill(c2X + 18.0f, cardY + cardH - 56.0f, 118.0f, 20.0f, Color4{ 0.08f, 0.28f, 0.42f, 0.9f }, COL_CYAN_DIM, 1.0f);
    drawShadowText(c2X + 77.0f, cardY + cardH - 50.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON, "NIM: 241401009", ALIGN_CENTER);

    drawShadowText(c2X + 18.0f, cardY + 105.0f, GLUT_BITMAP_HELVETICA_12, COL_TEXT_MAIN,
                   "Fokus Pengembangan:", ALIGN_LEFT);
    drawShadowText(c2X + 18.0f, cardY + 82.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "> Kawanan Ikan Patroli & Kibasan Ekor", ALIGN_LEFT);
    drawShadowText(c2X + 18.0f, cardY + 62.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "> Terumbu Karang, Batu & Ngarai Sungai", ALIGN_LEFT);
    drawShadowText(c2X + 18.0f, cardY + 42.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "> Partikel Gelembung & Arus Sungai 3D", ALIGN_LEFT);
    drawShadowText(c2X + 18.0f, cardY + 22.0f, GLUT_BITMAP_HELVETICA_10, COL_TEXT_MUTED,
                   "> Sistem Ketahanan Kapal & Fisika Navigasi", ALIGN_LEFT);

    drawShadowText(fW * 0.5f, my + 80.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON,
                   "Teknologi: C++20  |  OpenGL 3D  |  Procedural River Canyon  |  GL_EXP2 Fog  |  Vector HUD", ALIGN_CENTER);

    float closeW = 220.0f, closeH = 38.0f;
    float closeX = fW * 0.5f - closeW * 0.5f;
    float closeY = my + 22.0f;
    registerButton(BTN_MODAL_CLOSE, closeX, closeY, closeW, closeH);
    bool hov = (hoveredButtonId == BTN_MODAL_CLOSE);
    drawPill(closeX, closeY, closeW, closeH,
             hov ? Color4{ 0.12f, 0.45f, 0.65f, 0.96f } : Color4{ 0.05f, 0.22f, 0.36f, 0.92f },
             hov ? COL_GOLD_BRIGHT : COL_CYAN_NEON, 1.8f);
    drawShadowText(fW * 0.5f, closeY + 13.0f, GLUT_BITMAP_HELVETICA_12,
                   hov ? COL_GOLD_BRIGHT : COL_TEXT_MAIN, "TUTUP [ESC / TAB]", ALIGN_CENTER);
}

// ==============================================================================
// MASTER RENDERER 2D UI & HUD OVERLAY
// ==============================================================================

void drawUI() {
    activeButtons.clear();
    hoveredButtonId = -1;

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, windowWidth, 0, windowHeight);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    float fW = (float)windowWidth;
    float fH = (float)windowHeight;

    if (currentState == STATE_MENU) {
        drawMainMenuOverlay(fW, fH);
    } else {
        drawVisorFrameAndVFX(fW, fH);

        if (!cinematicHudHidden && currentState != STATE_GAMEOVER) {
            if (currentState == STATE_PLAYING && activeModal == MODAL_NONE) {
                drawTargetReticle2D(fW, fH);
            }
            drawCompassBar(fW, fH);
            drawTopLeftQuickBar(fH);
            drawObjectiveCard(fW, fH);
            drawDepthGauge(fH);
            drawSonarRadar();
            drawCockpitCluster(fW);
            drawQuickControlsHint(fW);
            drawToastBanner(fW, fH);
        } else if (cinematicHudHidden && currentState == STATE_PLAYING) {
            drawPill(fW - 196.0f, 18.0f, 176.0f, 24.0f, COL_PANEL_BOT, COL_CYAN_DIM, 1.0f);
            drawShadowText(fW - 108.0f, 26.0f, GLUT_BITMAP_HELVETICA_10, COL_CYAN_NEON,
                           "[F2] Tampilkan HUD", ALIGN_CENTER);
        }

        if (currentState == STATE_PAUSED && activeModal == MODAL_NONE) {
            drawPauseOverlay(fW, fH);
        } else if (currentState == STATE_GAMEOVER && activeModal == MODAL_NONE) {
            drawGameOverOverlay(fW, fH);
        }
    }

    if (activeModal == MODAL_CONTROLS) {
        drawControlsModal(fW, fH);
    } else if (activeModal == MODAL_CREDITS) {
        drawCreditsModal(fW, fH);
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_FOG);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// ==============================================================================
// AKSI TOMBOL UI INTERAKTIF
// ==============================================================================

void executeUIAction(int btnId) {
    switch (btnId) {
        case BTN_MENU_PLAY:
        case BTN_GAMEOVER_RETRY:
            initGame();
            currentState = STATE_PLAYING;
            activeModal  = MODAL_NONE;
            triggerToast("EKSPEDISI DIMULAI - Susuri alur sungai, hindari senggolan ikan & tebing!", COL_CYAN_NEON, 3.5f);
            break;

        case BTN_MENU_CONTROLS:
        case BTN_PAUSE_CONTROLS:
        case BTN_HUD_CONTROLS:
            activeModal = (activeModal == MODAL_CONTROLS) ? MODAL_NONE : MODAL_CONTROLS;
            break;

        case BTN_MENU_CREDITS:
        case BTN_HUD_CREDITS:
            activeModal = (activeModal == MODAL_CREDITS) ? MODAL_NONE : MODAL_CREDITS;
            break;

        case BTN_MENU_EXIT:
        case BTN_PAUSE_EXIT:
        case BTN_GAMEOVER_EXIT:
            exit(0);
            break;

        case BTN_HUD_PAUSE:
            clearInputStates();
            pauseSelectedIndex = 0;
            currentState = STATE_PAUSED;
            break;

        case BTN_PAUSE_RESUME:
            clearInputStates();
            currentState = STATE_PLAYING;
            break;

        case BTN_PAUSE_RESET:
            initGame();
            currentState = STATE_PLAYING;
            triggerToast("EKSPEDISI DIULANG DARI HULU SUNGAI", COL_GOLD_BRIGHT, 2.2f);
            break;

        case BTN_PAUSE_MAINMENU:
        case BTN_GAMEOVER_MAINMENU:
            initGame();
            currentState = STATE_MENU;
            activeModal  = MODAL_NONE;
            break;

        case BTN_MODAL_CLOSE:
            activeModal = MODAL_NONE;
            break;

        case BTN_HUD_SPOTLIGHT:
            sub.spotlightOn = !sub.spotlightOn;
            triggerToast(sub.spotlightOn ? "LAMPU SOROT KAPAL: NYALA [GL_LIGHT1]" : "LAMPU SOROT KAPAL: PADAM",
                         sub.spotlightOn ? COL_EMERALD : COL_AMBER, 1.8f);
            break;

        case BTN_HUD_CAMERA:
            if (currentCamMode == CAM_CHASE) {
                currentCamMode = CAM_ORBIT;
                orbitYaw = sub.yaw + 180.0f;
                orbitPitch = 20.0f;
                triggerToast("MODE KAMERA: FREE ORBIT 360 (Drag Mouse / IJKL)", COL_CYAN_NEON, 2.2f);
            } else {
                currentCamMode = CAM_CHASE;
                triggerToast("MODE KAMERA: FOLLOW SUBMARINE (3rd Person)", COL_CYAN_NEON, 2.2f);
            }
            break;
    }
}

// ==============================================================================
// UPDATE STREAMING SUNGAI, FISIKA, TABRAKAN IKAN/TEBING & KETAHANAN KAPAL
// ==============================================================================

void updateAmbientRiverWorld(float dt) {
    float forwardX = sinf(sub.yaw * DEG2RAD) * cosf(sub.pitch * DEG2RAD);
    float forwardZ = cosf(sub.yaw * DEG2RAD) * cosf(sub.pitch * DEG2RAD);

    // 1. Update Partikel Gelembung (Mengikuti Koridor Sungai di Sekitar Kapal)
    bool leakingHull = (sub.hullIntegrity < 40.0f && currentState != STATE_MENU);
    for (int i = 0; i < MAX_BUBBLES; i++) {
        bubbles[i].y += bubbles[i].vy;
        bubbles[i].x += bubbles[i].vx;
        bubbles[i].z += bubbles[i].vz;
        bubbles[i].rotAngle += bubbles[i].rotSpeed * dt;
        if (bubbles[i].rotAngle >= 360.0f) bubbles[i].rotAngle -= 360.0f;

        bool outOfRange = (bubbles[i].y > OCEAN_CEILING) ||
                          (bubbles[i].z > sub.z + 45.0f) ||
                          (bubbles[i].z < sub.z - 105.0f);
        if (outOfRange) {
            bubbles[i].rotAngle = (float)(rand() % 360);
            if (sub.isBoosting && (i % 3 == 0) && currentState == STATE_PLAYING) {
                // Semburan gelembung baling-baling saat Turbo Boost
                bubbles[i].x = sub.x - forwardX * 2.5f + ((rand() % 10) - 5) * 0.1f;
                bubbles[i].y = sub.y - 0.2f + ((rand() % 10) - 5) * 0.1f;
                bubbles[i].z = sub.z - forwardZ * 2.5f + ((rand() % 10) - 5) * 0.1f;
                bubbles[i].vy = 0.13f + (rand() % 100) / 800.0f;
                bubbles[i].rotSpeed = 135.0f + (rand() % 160);
            } else if (leakingHull && (i % 7 == 0)) {
                // Gelembung kebocoran lambung saat ketahanan kapal kritis!
                bubbles[i].x = sub.x + ((rand() % 10) - 5) * 0.18f;
                bubbles[i].y = sub.y + 0.4f;
                bubbles[i].z = sub.z + ((rand() % 10) - 5) * 0.18f;
                bubbles[i].vy = 0.09f + (rand() % 80) / 900.0f;
                bubbles[i].rotSpeed = 95.0f + (rand() % 90);
            } else {
                float bz = sub.z + 30.0f - (rand() % 1250) / 10.0f;
                if (bz > RIVER_HEADWALL) bz = RIVER_HEADWALL - (rand() % 40);
                float cX = getRiverCenterX(bz);
                float hW = getRiverHalfWidth(bz);
                bubbles[i].z = bz;
                bubbles[i].x = cX + (((rand() % 200) / 100.0f) - 1.0f) * hW;
                bubbles[i].y = OCEAN_FLOOR + (rand() % 10) * 0.5f;
                bubbles[i].vy = 0.05f + (rand() % 100) / 1200.0f;
                bubbles[i].rotSpeed = 45.0f + (rand() % 75);
            }
        }
    }

    // 2. Update Garis Aliran Arus Sungai (Mengalir ke Hilir -Z)
    for (int i = 0; i < NUM_STREAKS; i++) {
        riverStreaks[i].z -= riverStreaks[i].speed * dt;
        if (riverStreaks[i].z < sub.z - 95.0f) {
            riverStreaks[i].z = sub.z + 35.0f;
            if (riverStreaks[i].z > RIVER_HEADWALL) riverStreaks[i].z = RIVER_HEADWALL - 2.0f;
        } else if (riverStreaks[i].z > sub.z + 45.0f) {
            riverStreaks[i].z = sub.z - 85.0f;
        }
    }

    // 3. Streaming Dinamis Karang & Batu Sepanjang Sungai Sejauh Apa Pun Dijelajahi!
    const float CORAL_SPAN = NUM_CORALS * 11.0f;
    for (int i = 0; i < NUM_CORALS; i++) {
        if (corals[i].z > sub.z + 55.0f) {
            placeCoralAtZ(i, corals[i].z - CORAL_SPAN);
        } else if (corals[i].z < sub.z - (CORAL_SPAN - 55.0f) && corals[i].z + CORAL_SPAN <= RIVER_HEADWALL) {
            placeCoralAtZ(i, corals[i].z + CORAL_SPAN);
        }
    }

    const float ROCK_SPAN = NUM_ROCKS * 4.4f;
    for (int i = 0; i < NUM_ROCKS; i++) {
        if (rocks[i].z > sub.z + 55.0f) {
            placeRockAtZ(i, rocks[i].z - ROCK_SPAN);
        } else if (rocks[i].z < sub.z - (ROCK_SPAN - 55.0f) && rocks[i].z + ROCK_SPAN <= RIVER_HEADWALL) {
            placeRockAtZ(i, rocks[i].z + ROCK_SPAN);
        }
    }

    // 4. Update & Streaming Kawanan Ikan Patroli Sungai
    const float FISH_SPAN = NUM_FISH * 14.0f;
    for (int i = 0; i < NUM_FISH; i++) {
        if (schoolOfFish[i].centerZ > sub.z + 52.0f) {
            placeFishAtZ(i, schoolOfFish[i].centerZ - FISH_SPAN);
        } else if (schoolOfFish[i].centerZ < sub.z - (FISH_SPAN - 52.0f) &&
                   schoolOfFish[i].centerZ + FISH_SPAN <= RIVER_HEADWALL - 8.0f) {
            placeFishAtZ(i, schoolOfFish[i].centerZ + FISH_SPAN);
        }

        schoolOfFish[i].currentAngle += schoolOfFish[i].speed;
        if (schoolOfFish[i].currentAngle >= 2.0f * M_PI) {
            schoolOfFish[i].currentAngle -= 2.0f * M_PI;
        }
        schoolOfFish[i].posX = schoolOfFish[i].centerX + schoolOfFish[i].radiusX * cosf(schoolOfFish[i].currentAngle);
        schoolOfFish[i].posZ = schoolOfFish[i].centerZ + schoolOfFish[i].radiusZ * sinf(schoolOfFish[i].currentAngle);
        schoolOfFish[i].posY = schoolOfFish[i].centerY + schoolOfFish[i].vertAmplitude * sinf(schoolOfFish[i].currentAngle * schoolOfFish[i].vertSpeed);

        float tangentX = -schoolOfFish[i].radiusX * sinf(schoolOfFish[i].currentAngle);
        float tangentZ =  schoolOfFish[i].radiusZ * cosf(schoolOfFish[i].currentAngle);
        schoolOfFish[i].yaw = atan2f(tangentX, tangentZ);
    }

    // 5. Jika pemain melewati peti terlalu jauh (>45m di belakang), pindahkan peti ke tikungan depan
    if (currentState == STATE_PLAYING && chest.z > sub.z + 45.0f) {
        spawnNextRiverTreasure(false);
        triggerToast("SINYAL SONAR DIPERBARUI - Peti Harta Terdeteksi di Hilir Depan!", COL_GOLD_BRIGHT, 2.2f);
    }

    chest.spinAngle += 35.0f * dt;
    if (chest.spinAngle >= 360.0f) chest.spinAngle -= 360.0f;
    chest.pulseTime += dt;
}

void processContinuousControls(float dt) {
    sub.isBoosting = normalKeyState[' '];

    if (specialKeyState[GLUT_KEY_UP]) {
        float maxFwd = isPenalized ? 0.26f : (sub.isBoosting ? 1.25f : 0.72f);
        float accel  = isPenalized ? 0.55f : (sub.isBoosting ? 2.40f : 1.35f);
        sub.speed += accel * dt;
        if (sub.speed > maxFwd) sub.speed = maxFwd;
    } else if (sub.isBoosting) {
        float maxBoost = isPenalized ? 0.35f : 1.25f;
        sub.speed += (isPenalized ? 0.70f : 2.20f) * dt;
        if (sub.speed > maxBoost) sub.speed = maxBoost;
    }

    if (specialKeyState[GLUT_KEY_DOWN]) {
        sub.speed -= 1.10f * dt;
        if (sub.speed < -0.45f) sub.speed = -0.45f;
    }

    float targetBank = 0.0f;
    if (specialKeyState[GLUT_KEY_LEFT]) {
        sub.yaw += 96.0f * dt;
        if (sub.yaw >= 360.0f) sub.yaw -= 360.0f;
        targetBank = -13.0f;
    }
    if (specialKeyState[GLUT_KEY_RIGHT]) {
        sub.yaw -= 96.0f * dt;
        if (sub.yaw < 0.0f) sub.yaw += 360.0f;
        targetBank = 13.0f;
    }
    sub.bankRoll = lerpf(sub.bankRoll, targetBank, 8.0f * dt);

    float targetPitch = 0.0f;
    if (normalKeyState['w'] || normalKeyState['W']) {
        sub.y += 9.5f * dt;
        targetPitch = -14.0f;
    }
    if (normalKeyState['s'] || normalKeyState['S']) {
        sub.y -= 9.5f * dt;
        targetPitch = 14.0f;
    }
    sub.pitch = lerpf(sub.pitch, targetPitch, 8.5f * dt);

    float strafeX = cosf(sub.yaw * DEG2RAD);
    float strafeZ = -sinf(sub.yaw * DEG2RAD);
    if (normalKeyState['a'] || normalKeyState['A']) {
        sub.x -= strafeX * 9.0f * dt;
        sub.z -= strafeZ * 9.0f * dt;
    }
    if (normalKeyState['d'] || normalKeyState['D']) {
        sub.x += strafeX * 9.0f * dt;
        sub.z += strafeZ * 9.0f * dt;
    }

    if (normalKeyState['q'] || normalKeyState['Q']) {
        sub.roll -= 75.0f * dt;
        envRotation -= 42.0f * dt;
    }
    if (normalKeyState['e'] || normalKeyState['E']) {
        sub.roll += 75.0f * dt;
        envRotation += 42.0f * dt;
    }

    bool orbitKeyPressed = normalKeyState['i'] || normalKeyState['I'] ||
                           normalKeyState['k'] || normalKeyState['K'] ||
                           normalKeyState['j'] || normalKeyState['J'] ||
                           normalKeyState['l'] || normalKeyState['L'];
    if (orbitKeyPressed && currentCamMode == CAM_CHASE) {
        currentCamMode = CAM_ORBIT;
        orbitYaw = sub.yaw + 180.0f;
        orbitPitch = 20.0f;
    }
    if (normalKeyState['i'] || normalKeyState['I']) orbitPitch = clampf(orbitPitch + 75.0f * dt, -45.0f, 85.0f);
    if (normalKeyState['k'] || normalKeyState['K']) orbitPitch = clampf(orbitPitch - 75.0f * dt, -45.0f, 85.0f);
    if (normalKeyState['j'] || normalKeyState['J']) {
        orbitYaw += 95.0f * dt;
        if (orbitYaw >= 360.0f) orbitYaw -= 360.0f;
    }
    if (normalKeyState['l'] || normalKeyState['L']) {
        orbitYaw -= 95.0f * dt;
        if (orbitYaw < 0.0f) orbitYaw += 360.0f;
    }
}

void updateGame(float dt) {
    globalAnimTime += dt;
    sonarSweepAngle -= 145.0f * dt;
    if (sonarSweepAngle < 0.0f) sonarSweepAngle += 360.0f;

    if (toastTimer > 0.0f) toastTimer -= dt;
    if (pickupFlashTimer > 0.0f) pickupFlashTimer -= dt;
    if (scaleHighlightTimer > 0.0f) scaleHighlightTimer -= dt;
    if (damageFlashTimer > 0.0f) damageFlashTimer -= dt;
    if (screenShakeTimer > 0.0f) screenShakeTimer -= dt;

    // Interpolasi halus bar trauma ketahanan lambung
    if (sub.hullDisplayLag > sub.hullIntegrity) {
        sub.hullDisplayLag = lerpf(sub.hullDisplayLag, sub.hullIntegrity, 3.8f * dt);
        if (sub.hullDisplayLag - sub.hullIntegrity < 0.2f) sub.hullDisplayLag = sub.hullIntegrity;
    } else {
        sub.hullDisplayLag = sub.hullIntegrity;
    }

    if (currentState == STATE_MENU) {
        sub.y = -10.5f + sinf(globalAnimTime * 1.4f) * 0.45f;
        sub.roll = sinf(globalAnimTime * 1.1f) * 2.5f;
        sub.propAngle += 540.0f * dt;
        if (sub.propAngle >= 360.0f) sub.propAngle -= 360.0f;
        updateAmbientRiverWorld(dt);
        return;
    }

    if (currentState == STATE_GAMEOVER) {
        // Saat Game Over: kapal miring pelan & mengeluarkan gelembung bocor
        sub.roll = lerpf(sub.roll, 28.0f, 2.0f * dt);
        sub.pitch = lerpf(sub.pitch, 14.0f, 2.0f * dt);
        updateAmbientRiverWorld(dt);
        return;
    }

    if (currentState == STATE_PAUSED || activeModal != MODAL_NONE) {
        return;
    }

    sessionPlayTime += dt;
    processContinuousControls(dt);

    if (collisionCooldownTimer > 0.0f) collisionCooldownTimer -= dt;
    if (wallDamageCooldown > 0.0f) wallDamageCooldown -= dt;
    if (collisionPenaltyTimer > 0.0f) {
        collisionPenaltyTimer -= dt;
        sub.speed *= 0.90f;
        if (collisionPenaltyTimer <= 0.0f) {
            isPenalized = false;
        }
    }

    // Pergerakan Kapal Selam + Sedikit Dorongan Arus Alami Sungai ke Hilir
    sub.speed *= 0.955f;
    if (fabsf(sub.speed) < 0.001f) sub.speed = 0.0f;

    float forwardX = sinf(sub.yaw * DEG2RAD) * cosf(sub.pitch * DEG2RAD);
    float forwardZ = cosf(sub.yaw * DEG2RAD) * cosf(sub.pitch * DEG2RAD);
    float forwardY = -sinf(sub.pitch * DEG2RAD);

    sub.x += forwardX * sub.speed;
    sub.z += forwardZ * sub.speed;
    sub.y += forwardY * sub.speed;

    // Rekor Jarak Eksplorasi Menelusuri Sungai
    float currentRiverDist = RIVER_START_Z - sub.z;
    if (currentRiverDist > maxDistanceExplored) {
        maxDistanceExplored = currentRiverDist;
    }

    // Batas Hulu, Permukaan, dan Dasar Sungai
    if (sub.z > RIVER_HEADWALL - 2.5f) {
        sub.z = RIVER_HEADWALL - 2.5f;
        if (sub.speed < 0.0f) sub.speed = 0.0f;
    }
    float localFloor = getRiverFloorY(sub.z) + 2.0f;
    sub.y = clampf(sub.y, localFloor, OCEAN_CEILING);

    // =========================================================================
    // 1. DETEKSI BENTURAN TEBING NGARAI SUNGAI KIRI & KANAN
    // =========================================================================
    float riverCX = getRiverCenterX(sub.z);
    float riverHW = getRiverHalfWidth(sub.z);
    float heightBonusW = clampf((sub.y - localFloor) * 0.18f, 0.0f, 3.2f);
    float safeHalfW = (riverHW + heightBonusW) - 1.75f * sub.scale;
    if (safeHalfW < 4.5f) safeHalfW = 4.5f;

    float offsetFromCenter = sub.x - riverCX;
    if (fabsf(offsetFromCenter) > safeHalfW) {
        float impactSpd = fabsf(sub.speed);
        sub.x = riverCX + (offsetFromCenter > 0.0f ? safeHalfW : -safeHalfW);

        if (wallDamageCooldown <= 0.0f && impactSpd > 0.18f) {
            float wallDmg = clampf(7.0f + impactSpd * 8.0f, 8.0f, 16.0f);
            wallDamageCooldown = 1.2f;
            sub.speed *= 0.35f;
            applySubmarineDamage(wallDmg,
                "AWAS TEBING SUNGAI! Lambung Tergores Dinding Ngarai!",
                "Lambung kapal selam pecah menghantam tebing batu sungai");
            if (currentState == STATE_GAMEOVER) return;
        }
    }

    // Putaran baling-baling
    float propSpeed = 420.0f + fabsf(sub.speed) * 950.0f;
    if (sub.isBoosting) propSpeed = 1950.0f;
    sub.propAngle += propSpeed * dt;
    if (sub.propAngle >= 360.0f) sub.propAngle -= 360.0f;

    updateAmbientRiverWorld(dt);

    // =========================================================================
    // 2. DETEKSI SENGGOLAN IKAN PATROLI -> KERUSAKAN KETAHANAN KAPAL SELAM!
    // =========================================================================
    fishCollisionAlert = false;
    for (int i = 0; i < NUM_FISH; i++) {
        float dx = sub.x - schoolOfFish[i].posX;
        float dy = sub.y - schoolOfFish[i].posY;
        float dz = sub.z - schoolOfFish[i].posZ;
        float distSq = dx * dx + dy * dy + dz * dz;

        float collisionDist = 2.45f * sub.scale * globalScale;
        if (distSq < collisionDist * collisionDist) {
            fishCollisionAlert = true;
            if (collisionCooldownTimer <= 0.0f) {
                fishCollisionCount++;
                isPenalized = true;
                collisionPenaltyTimer = 1.0f;
                collisionCooldownTimer = 1.5f;

                float fishDmg = sub.isBoosting ? 24.0f : 18.0f;
                sub.speed *= 0.25f;

                char alertMsg[112];
                snprintf(alertMsg, sizeof(alertMsg),
                         "KERUSAKAN LAMBUNG (-%.0f%%)! Tersenggol Kawanan Ikan Sungai!", fishDmg);
                applySubmarineDamage(fishDmg, alertMsg,
                    "Lambung kapal selam jebol akibat benturan biota laut");
                if (currentState == STATE_GAMEOVER) return;
            }
        }
    }

    // =========================================================================
    // 3. DETEKSI BENTURAN BATU RINTANGAN TENGAH SUNGAI
    // =========================================================================
    for (int i = 0; i < NUM_ROCKS; i++) {
        if (!rocks[i].isHazard) continue;
        float dx = sub.x - rocks[i].x;
        float dy = sub.y - rocks[i].y;
        float dz = sub.z - rocks[i].z;
        float hitR = 2.8f * globalScale;
        if (dx * dx + dy * dy + dz * dz < hitR * hitR && wallDamageCooldown <= 0.0f) {
            wallDamageCooldown = 1.3f;
            sub.speed = -0.22f; // Memantul mundur sedikit
            applySubmarineDamage(14.0f,
                "BENTURAN BATU SUNGAI (-14% Ketahanan)! Naikkan kedalaman [W] atau menghindar!",
                "Lambung kapal selam hancur menabrak formasi batu dasar sungai");
            if (currentState == STATE_GAMEOVER) return;
        }
    }

    // =========================================================================
    // 4. DETEKSI MENGAMBIL PETI HARTA KARUN (+12% PERBAIKAN LAMBUNG!)
    // =========================================================================
    float cdx = sub.x - chest.x;
    float cdy = sub.y - chest.y;
    float cdz = sub.z - chest.z;
    float pickupRadius = 3.4f * sub.scale * globalScale;
    if (cdx * cdx + cdy * cdy + cdz * cdz < pickupRadius * pickupRadius) {
        treasuresCollected++;
        pickupFlashTimer = 1.2f;

        float prevHull = sub.hullIntegrity;
        sub.hullIntegrity = clampf(sub.hullIntegrity + 12.0f, 0.0f, MAX_HULL_HP);
        float healed = sub.hullIntegrity - prevHull;

        spawnNextRiverTreasure(false);

        char msg[128];
        if (healed > 0.5f) {
            snprintf(msg, sizeof(msg), "PETI DITEMUKAN! (+1 Skor & +%.0f%% Perbaikan Lambung) | Lanjut ke Hilir!", healed);
        } else {
            snprintf(msg, sizeof(msg), "PETI HARTA DITEMUKAN! (Total: %d) | Target Berikutnya di Hilir Sungai!", treasuresCollected);
        }
        triggerToast(msg, COL_GOLD_BRIGHT, 3.0f);
    }
}

// ==============================================================================
// CALLBACK DISPLAY & KAMERA ANTI-TEMBUS DINDING SUNGAI
// ==============================================================================

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float targetCamX, targetCamY, targetCamZ;
    float targetLookX, targetLookY, targetLookZ;

    if (currentState == STATE_MENU) {
        float menuAngle = globalAnimTime * 0.28f;
        float dist = 9.8f;
        targetCamX = sub.x + sinf(menuAngle) * dist;
        targetCamY = sub.y + 2.5f + sinf(globalAnimTime * 0.5f) * 0.5f;
        targetCamZ = sub.z + cosf(menuAngle) * dist;

        // Jaga kamera menu agar tetap di dalam lebar ngarai sungai
        float mCX = getRiverCenterX(targetCamZ);
        float mHW = getRiverHalfWidth(targetCamZ) - 1.5f;
        targetCamX = clampf(targetCamX, mCX - mHW, mCX + mHW);

        float rightX = cosf(menuAngle);
        float rightZ = -sinf(menuAngle);
        targetLookX = sub.x - rightX * 2.4f;
        targetLookY = sub.y + 0.2f;
        targetLookZ = sub.z - rightZ * 2.4f;

        camPosX = targetCamX; camPosY = targetCamY; camPosZ = targetCamZ;
        camLookX = targetLookX; camLookY = targetLookY; camLookZ = targetLookZ;
        camInitialized = false;
    } else if (currentCamMode == CAM_CHASE) {
        float boostExtra = sub.isBoosting ? 1.8f : 0.0f;
        float followDist = (8.5f + boostExtra) * sub.scale * chaseZoom;
        float camHeight  = 2.85f * sub.scale * chaseZoom;
        float forwardX   = sinf(sub.yaw * DEG2RAD);
        float forwardZ   = cosf(sub.yaw * DEG2RAD);

        targetCamX = sub.x - forwardX * followDist;
        targetCamY = sub.y + camHeight;
        targetCamZ = clampf(sub.z - forwardZ * followDist, -99999.0f, RIVER_HEADWALL + 0.5f);

        // Anti-Clip Dinding Ngarai Sungai agar pandangan selalu bersih di tikungan tajam!
        float camRiverCX = getRiverCenterX(targetCamZ);
        float camSafeHW  = getRiverHalfWidth(targetCamZ) + 1.2f;
        targetCamX = clampf(targetCamX, camRiverCX - camSafeHW, camRiverCX + camSafeHW);

        targetLookX = sub.x + forwardX * 4.2f;
        targetLookY = sub.y - sinf(sub.pitch * DEG2RAD) * 1.6f;
        targetLookZ = sub.z + forwardZ * 4.2f;

        if (!camInitialized) {
            camPosX = targetCamX; camPosY = targetCamY; camPosZ = targetCamZ;
            camLookX = targetLookX; camLookY = targetLookY; camLookZ = targetLookZ;
            camInitialized = true;
        } else {
            camPosX  = lerpf(camPosX,  targetCamX,  0.15f);
            camPosY  = lerpf(camPosY,  targetCamY,  0.15f);
            camPosZ  = lerpf(camPosZ,  targetCamZ,  0.15f);
            camLookX = lerpf(camLookX, targetLookX, 0.22f);
            camLookY = lerpf(camLookY, targetLookY, 0.22f);
            camLookZ = lerpf(camLookZ, targetLookZ, 0.22f);
        }
    } else {
        float radOrbitYaw   = orbitYaw * DEG2RAD;
        float radOrbitPitch = orbitPitch * DEG2RAD;

        camPosX = sub.x + orbitDist * cosf(radOrbitPitch) * sinf(radOrbitYaw);
        camPosY = sub.y + orbitDist * sinf(radOrbitPitch);
        camPosZ = clampf(sub.z + orbitDist * cosf(radOrbitPitch) * cosf(radOrbitYaw), -99999.0f, RIVER_HEADWALL + 0.5f);

        float camRiverCX = getRiverCenterX(camPosZ);
        float camSafeHW  = getRiverHalfWidth(camPosZ) + 2.5f;
        camPosX = clampf(camPosX, camRiverCX - camSafeHW, camRiverCX + camSafeHW);
        if (camPosY < getRiverFloorY(camPosZ) + 1.4f) camPosY = getRiverFloorY(camPosZ) + 1.4f;

        camLookX = sub.x;
        camLookY = sub.y + 0.3f;
        camLookZ = sub.z;
        camInitialized = false;
    }

    // Efek Guncangan Kamera (Screen Shake) saat Menabrak Ikan / Tebing Sungai
    float shakeX = 0.0f, shakeY = 0.0f;
    if (screenShakeTimer > 0.0f) {
        float s = screenShakeMag * (screenShakeTimer / 0.42f);
        shakeX = sinf(globalAnimTime * 65.0f) * s;
        shakeY = cosf(globalAnimTime * 53.0f) * s * 0.7f;
    }

    gluLookAt(camPosX + shakeX, camPosY + shakeY, camPosZ,
              camLookX + shakeX * 0.4f, camLookY + shakeY * 0.4f, camLookZ,
              0.0f, 1.0f, 0.0f);

    // Proyeksi Posisi 3D Peti ke Layar 2D
    {
        float vFwdX = camLookX - camPosX;
        float vFwdY = camLookY - camPosY;
        float vFwdZ = camLookZ - camPosZ;
        float toChestX = chest.x - camPosX;
        float toChestY = (chest.y + 1.6f) - camPosY;
        float toChestZ = chest.z - camPosZ;
        float dot = vFwdX * toChestX + vFwdY * toChestY + vFwdZ * toChestZ;

        if (dot > 0.2f) {
            GLdouble mv[16], pr[16];
            GLint vp[4];
            GLdouble wx, wy, wz;
            glGetDoublev(GL_MODELVIEW_MATRIX, mv);
            glGetDoublev(GL_PROJECTION_MATRIX, pr);
            glGetIntegerv(GL_VIEWPORT, vp);
            if (gluProject(chest.x, chest.y + 1.8 * globalScale, chest.z, mv, pr, vp, &wx, &wy, &wz) == GL_TRUE && wz < 1.0) {
                chestOnScreen = true;
                chestScreenX  = (float)wx;
                chestScreenY  = (float)wy;
            } else {
                chestOnScreen = false;
            }
        } else {
            chestOnScreen = false;
        }
    }

    // Update Lampu Sorot Kapal Selam (GL_LIGHT1)
    if (sub.spotlightOn) {
        glEnable(GL_LIGHT1);
        float forwardX = sinf(sub.yaw * DEG2RAD) * cosf(sub.pitch * DEG2RAD);
        float forwardY = -sinf(sub.pitch * DEG2RAD);
        float forwardZ = cosf(sub.yaw * DEG2RAD) * cosf(sub.pitch * DEG2RAD);

        GLfloat spotPos[] = {
            sub.x + forwardX * (2.2f * sub.scale),
            sub.y - 0.45f * sub.scale + forwardY * (2.2f * sub.scale),
            sub.z + forwardZ * (2.2f * sub.scale),
            1.0f
        };
        GLfloat spotDir[] = { forwardX, forwardY, forwardZ };
        glLightfv(GL_LIGHT1, GL_POSITION, spotPos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, spotDir);
    } else {
        glDisable(GL_LIGHT1);
    }

    // =========================================================================
    // RENDERING DUNIA SUNGAI BAWAH LAUT 3D
    // =========================================================================
    drawRiverCanyonTerrain();

    for (int i = 0; i < NUM_ROCKS; i++) {
        if (fabsf(rocks[i].z - sub.z) < 110.0f) drawRock(rocks[i]);
    }

    for (int i = 0; i < NUM_CORALS; i++) {
        if (fabsf(corals[i].z - sub.z) < 110.0f) drawCoral(corals[i], i);
    }

    for (int i = 0; i < NUM_FISH; i++) {
        if (fabsf(schoolOfFish[i].posZ - sub.z) < 110.0f) drawFish(schoolOfFish[i]);
    }

    drawTreasureChest();

    glPushMatrix();
        glTranslatef(sub.x, sub.y, sub.z);
        glRotatef(sub.yaw,   0.0f, 1.0f, 0.0f);
        glRotatef(sub.pitch, 1.0f, 0.0f, 0.0f);
        glRotatef(sub.roll + sub.bankRoll, 0.0f, 0.0f, 1.0f);
        glScalef(sub.scale * globalScale,
                 sub.scale * globalScale,
                 sub.scale * globalScale);
        drawSubmarine();
    glPopMatrix();

    drawUnderwaterAtmosphere();
    drawBubbles();

    // =========================================================================
    // RENDERING 2D MODERN UI / UX OVERLAY
    // =========================================================================
    drawUI();

    glutSwapBuffers();
}

// ==============================================================================
// CALLBACK INPUT KEYBOARD & MOUSE INTERAKTIF
// ==============================================================================

void specialKeys(int key, int x, int y) {
    if (key == GLUT_KEY_F11) {
        glutFullScreenToggle();
        return;
    }

    if (key == GLUT_KEY_F2 && currentState == STATE_PLAYING) {
        cinematicHudHidden = !cinematicHudHidden;
        return;
    }

    if (activeModal != MODAL_NONE) {
        if (key == GLUT_KEY_F1 && currentState == STATE_PLAYING) {
            sub.spotlightOn = !sub.spotlightOn;
        }
        return;
    }

    if (currentState == STATE_MENU) {
        if (key == GLUT_KEY_UP) menuSelectedIndex = (menuSelectedIndex + 3) % 4;
        else if (key == GLUT_KEY_DOWN) menuSelectedIndex = (menuSelectedIndex + 1) % 4;
        glutPostRedisplay();
        return;
    }

    if (currentState == STATE_PAUSED) {
        if (key == GLUT_KEY_UP) pauseSelectedIndex = (pauseSelectedIndex + 4) % 5;
        else if (key == GLUT_KEY_DOWN) pauseSelectedIndex = (pauseSelectedIndex + 1) % 5;
        glutPostRedisplay();
        return;
    }

    if (currentState == STATE_GAMEOVER) {
        if (key == GLUT_KEY_UP) gameOverSelectedIndex = (gameOverSelectedIndex + 2) % 3;
        else if (key == GLUT_KEY_DOWN) gameOverSelectedIndex = (gameOverSelectedIndex + 1) % 3;
        glutPostRedisplay();
        return;
    }

    if (key >= 0 && key < 256) {
        specialKeyState[key] = true;
    }

    char msg[96];
    switch (key) {
        case GLUT_KEY_PAGE_UP:
            sub.scale = clampf(sub.scale + 0.08f, 0.5f, 2.5f);
            scaleHighlightTimer = 2.0f;
            snprintf(msg, sizeof(msg), "SKALA KAPAL SELAM: %.2fx", sub.scale);
            triggerToast(msg, COL_CYAN_NEON, 1.5f);
            break;
        case GLUT_KEY_PAGE_DOWN:
            sub.scale = clampf(sub.scale - 0.08f, 0.5f, 2.5f);
            scaleHighlightTimer = 2.0f;
            snprintf(msg, sizeof(msg), "SKALA KAPAL SELAM: %.2fx", sub.scale);
            triggerToast(msg, COL_CYAN_NEON, 1.5f);
            break;

        case GLUT_KEY_HOME:
            marineLifeScale = clampf(marineLifeScale + 0.08f, 0.5f, 2.5f);
            scaleHighlightTimer = 2.0f;
            snprintf(msg, sizeof(msg), "SKALA BIOTA LAUT: %.2fx", marineLifeScale);
            triggerToast(msg, COL_CYAN_NEON, 1.5f);
            break;
        case GLUT_KEY_END:
            marineLifeScale = clampf(marineLifeScale - 0.08f, 0.5f, 2.5f);
            scaleHighlightTimer = 2.0f;
            snprintf(msg, sizeof(msg), "SKALA BIOTA LAUT: %.2fx", marineLifeScale);
            triggerToast(msg, COL_CYAN_NEON, 1.5f);
            break;

        case GLUT_KEY_F1:
            executeUIAction(BTN_HUD_SPOTLIGHT);
            break;
    }
    glutPostRedisplay();
}

void specialKeysUp(int key, int x, int y) {
    if (key >= 0 && key < 256) {
        specialKeyState[key] = false;
    }
}

void normalKeys(unsigned char key, int x, int y) {
    if (activeModal != MODAL_NONE) {
        if (key == 27 || key == 13 || key == ' ' ||
            (activeModal == MODAL_CONTROLS && (key == 'h' || key == 'H')) ||
            (activeModal == MODAL_CREDITS && key == 9)) {
            activeModal = MODAL_NONE;
            glutPostRedisplay();
        }
        return;
    }

    if (currentState == STATE_MENU) {
        if (key == 'w' || key == 'W') menuSelectedIndex = (menuSelectedIndex + 3) % 4;
        else if (key == 's' || key == 'S') menuSelectedIndex = (menuSelectedIndex + 1) % 4;
        else if (key == 13 || key == ' ') {
            const int menuActions[4] = { BTN_MENU_PLAY, BTN_MENU_CONTROLS, BTN_MENU_CREDITS, BTN_MENU_EXIT };
            executeUIAction(menuActions[menuSelectedIndex]);
        } else if (key == 'h' || key == 'H') activeModal = MODAL_CONTROLS;
        else if (key == 9) activeModal = MODAL_CREDITS;
        else if (key == 27) exit(0);
        glutPostRedisplay();
        return;
    }

    if (currentState == STATE_PAUSED) {
        if (key == 'w' || key == 'W') pauseSelectedIndex = (pauseSelectedIndex + 4) % 5;
        else if (key == 's' || key == 'S') pauseSelectedIndex = (pauseSelectedIndex + 1) % 5;
        else if (key == 13 || key == ' ') {
            const int pauseActions[5] = { BTN_PAUSE_RESUME, BTN_PAUSE_RESET, BTN_PAUSE_CONTROLS, BTN_PAUSE_MAINMENU, BTN_PAUSE_EXIT };
            executeUIAction(pauseActions[pauseSelectedIndex]);
        } else if (key == 27 || key == 'p' || key == 'P') executeUIAction(BTN_PAUSE_RESUME);
        else if (key == 'r' || key == 'R') executeUIAction(BTN_PAUSE_RESET);
        else if (key == 'h' || key == 'H') activeModal = MODAL_CONTROLS;
        else if (key == 'm' || key == 'M') executeUIAction(BTN_PAUSE_MAINMENU);
        else if (key == 'q' || key == 'Q') exit(0);
        glutPostRedisplay();
        return;
    }

    if (currentState == STATE_GAMEOVER) {
        if (key == 'w' || key == 'W') gameOverSelectedIndex = (gameOverSelectedIndex + 2) % 3;
        else if (key == 's' || key == 'S') gameOverSelectedIndex = (gameOverSelectedIndex + 1) % 3;
        else if (key == 13 || key == ' ') {
            const int goActions[3] = { BTN_GAMEOVER_RETRY, BTN_GAMEOVER_MAINMENU, BTN_GAMEOVER_EXIT };
            executeUIAction(goActions[gameOverSelectedIndex]);
        } else if (key == 'r' || key == 'R') executeUIAction(BTN_GAMEOVER_RETRY);
        else if (key == 'm' || key == 'M' || key == 27) executeUIAction(BTN_GAMEOVER_MAINMENU);
        else if (key == 'q' || key == 'Q') exit(0);
        glutPostRedisplay();
        return;
    }

    normalKeyState[key] = true;

    char msg[96];
    switch (key) {
        case '+':
        case '=':
            globalScale = clampf(globalScale + 0.08f, 0.4f, 2.5f);
            scaleHighlightTimer = 2.0f;
            snprintf(msg, sizeof(msg), "SKALA GLOBAL DUNIA 3D: %.2fx", globalScale);
            triggerToast(msg, COL_GOLD_BRIGHT, 1.5f);
            break;
        case '-':
        case '_':
            globalScale = clampf(globalScale - 0.08f, 0.4f, 2.5f);
            scaleHighlightTimer = 2.0f;
            snprintf(msg, sizeof(msg), "SKALA GLOBAL DUNIA 3D: %.2fx", globalScale);
            triggerToast(msg, COL_GOLD_BRIGHT, 1.5f);
            break;

        case 'c':
        case 'C':
            executeUIAction(BTN_HUD_CAMERA);
            break;

        case 'r':
        case 'R':
            initGame();
            triggerToast("EKSPEDISI DIRESET KE HULU SUNGAI (KETAHANAN 100%)", COL_GOLD_BRIGHT, 2.2f);
            break;

        case 'h':
        case 'H':
            clearInputStates();
            activeModal = MODAL_CONTROLS;
            break;

        case 9:
            clearInputStates();
            activeModal = MODAL_CREDITS;
            break;

        case 'p':
        case 'P':
        case 27:
            executeUIAction(BTN_HUD_PAUSE);
            break;
    }
    glutPostRedisplay();
}

void keyUp(unsigned char key, int x, int y) {
    normalKeyState[key] = false;
    if (key >= 'a' && key <= 'z') normalKeyState[key - 32] = false;
    if (key >= 'A' && key <= 'Z') normalKeyState[key + 32] = false;
    if (key == ' ') sub.isBoosting = false;
}

void mouseButton(int button, int state, int x, int y) {
    mouseUIX = (float)x;
    mouseUIY = (float)(windowHeight - y);

    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            for (size_t i = 0; i < activeButtons.size(); i++) {
                const UIButtonRect& b = activeButtons[i];
                if (isPointInRect(mouseUIX, mouseUIY, b.x, b.y, b.w, b.h)) {
                    executeUIAction(b.id);
                    glutPostRedisplay();
                    return;
                }
            }
            if (currentState == STATE_PLAYING && activeModal == MODAL_NONE) {
                mouseDraggingOrbit = true;
                lastMouseRawX = x;
                lastMouseRawY = y;
            }
        } else if (state == GLUT_UP) {
            mouseDraggingOrbit = false;
        }
    } else if (button == GLUT_RIGHT_BUTTON) {
        if (state == GLUT_DOWN && currentState == STATE_PLAYING && activeModal == MODAL_NONE) {
            mouseDraggingOrbit = true;
            lastMouseRawX = x;
            lastMouseRawY = y;
        } else if (state == GLUT_UP) {
            mouseDraggingOrbit = false;
        }
    } else if (button == 3 && state == GLUT_DOWN && currentState == STATE_PLAYING) {
        if (currentCamMode == CAM_ORBIT) orbitDist = clampf(orbitDist - 1.2f, 6.5f, 32.0f);
        else chaseZoom = clampf(chaseZoom - 0.08f, 0.65f, 1.6f);
    } else if (button == 4 && state == GLUT_DOWN && currentState == STATE_PLAYING) {
        if (currentCamMode == CAM_ORBIT) orbitDist = clampf(orbitDist + 1.2f, 6.5f, 32.0f);
        else chaseZoom = clampf(chaseZoom + 0.08f, 0.65f, 1.6f);
    }
}

void mousePassiveMotion(int x, int y) {
    mouseUIX = (float)x;
    mouseUIY = (float)(windowHeight - y);
}

void mouseDragMotion(int x, int y) {
    mouseUIX = (float)x;
    mouseUIY = (float)(windowHeight - y);

    if (mouseDraggingOrbit && currentState == STATE_PLAYING && activeModal == MODAL_NONE) {
        int dx = x - lastMouseRawX;
        int dy = y - lastMouseRawY;
        lastMouseRawX = x;
        lastMouseRawY = y;

        if (abs(dx) > 1 || abs(dy) > 1) {
            if (currentCamMode == CAM_CHASE) {
                currentCamMode = CAM_ORBIT;
                orbitYaw = sub.yaw + 180.0f;
                orbitPitch = 20.0f;
            }
            orbitYaw -= dx * 0.35f;
            if (orbitYaw >= 360.0f) orbitYaw -= 360.0f;
            if (orbitYaw < 0.0f) orbitYaw += 360.0f;
            orbitPitch = clampf(orbitPitch + dy * 0.30f, -42.0f, 84.0f);
        }
    }
}

void mouseWheel(int wheel, int direction, int x, int y) {
    if (currentState != STATE_PLAYING || activeModal != MODAL_NONE) return;
    if (currentCamMode == CAM_ORBIT) {
        orbitDist = clampf(orbitDist - direction * 1.4f, 6.5f, 32.0f);
    } else {
        chaseZoom = clampf(chaseZoom - direction * 0.08f, 0.65f, 1.6f);
    }
}

// ==============================================================================
// CALLBACK WINDOW RESHAPE & TIMER ANIMASI
// ==============================================================================

void reshape(int w, int h) {
    if (h == 0) h = 1;
    windowWidth = w;
    windowHeight = h;

    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(55.0, (GLdouble)w / (GLdouble)h, 0.5, 220.0);

    glMatrixMode(GL_MODELVIEW);
}

void timer(int value) {
    updateGame(0.016f);
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

// ==============================================================================
// ENTRY POINT UTAMA (main)
// ==============================================================================

int main(int argc, char** argv) {
    srand((unsigned int)time(NULL));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_MULTISAMPLE);
    if (!glutGet(GLUT_DISPLAY_MODE_POSSIBLE)) {
        glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    }
    glutInitWindowSize(windowWidth, windowHeight);
    glutInitWindowPosition(90, 45);
    glutCreateWindow("Abyss Explorer: Deep Sea River Expedition - Grafika Komputer USU");

    initOpenGL();
    initGame();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutSpecialFunc(specialKeys);
    glutSpecialUpFunc(specialKeysUp);
    glutKeyboardFunc(normalKeys);
    glutKeyboardUpFunc(keyUp);
    glutMouseFunc(mouseButton);
    glutPassiveMotionFunc(mousePassiveMotion);
    glutMotionFunc(mouseDragMotion);
    glutMouseWheelFunc(mouseWheel);
    glutTimerFunc(16, timer, 0);

    printf("=================================================================\n");
    printf(" ABYSS EXPLORER: DEEP SEA RIVER EXPEDITION\n");
    printf(" Proyek Akhir Praktikum Grafika Komputer\n");
    printf(" 1. Frito Radestya S.        (241401030)\n");
    printf(" 2. Muhammad Al Farel Azhar (241401009)\n");
    printf(" S-1 Ilmu Komputer - Universitas Sumatera Utara\n");
    printf("=================================================================\n");
    printf(" Tantangan Gameplay Baru:\n");
    printf(" - Susuri ngarai sungai bawah laut berkelok menuju hilir!\n");
    printf(" - Jaga Bar Ketahanan Kapal Selam (Hull Integrity 100%%):\n");
    printf("   * Senggolan Ikan Patroli : -18%% s/d -24%% Ketahanan\n");
    printf("   * Benturan Batu / Tebing : -8%% s/d -16%% Ketahanan\n");
    printf("   * Ambil Peti Harta Emas  : +12%% Perbaikan Lambung!\n");
    printf("=================================================================\n");

    glutMainLoop();
    return 0;
}
