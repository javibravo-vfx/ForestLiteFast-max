// Parameter ids and presets, shared by the plugin and the panel.
// Ids are saved in .max files: never renumber or reuse one.
#pragma once
namespace flf {
enum Param : short {
  pTerrain = 0,
  pDensity = 3,
  pSeed = 4,
  pMinScale = 5,
  pMaxScale = 6,
  pPreview = 9,
  // One entry per model, in parallel tabs.
  pModels = 20,
  pWeights = 21,
  pSpacing = 22,
  pSlope = 23,
  pRotation = 24,
  pTilt = 25,
  pAlign = 26,
  pDisplay = 27,
  pKinds = 28,   // 0 = scene object, 1..11 = built-in plant
  // 29: one scale per model in 0.8.3
  pPatches = 30, // metres, 0 = everywhere
  pMutes = 31,
  pPlace = 32,
  pGuide = 33,
  pPattern = 34,
  pStepX = 35,
  pStepY = 36,
  pJitter = 37,
  pAngle = 38,
  pField = 39,
  pFieldSize = 40,
  pInclude = 41,
  pExclude = 42,
  pUseHeight = 43,
  pLow = 44,
  pHigh = 45,
  pHandOnly = 46, // no automatic plants
  // 47: paint of 0.8.3
  pBrush = 48,
  pImage = 49,
  pInvert = 50,
  pCamera = 51,
  pFar = 52,
  pSide = 53,
  pMinSlope = 54,
  pStep = 55,
  pPaint = 56,
  pPaintGap = 57,
  pStick = 58,
  pBase = 59, // frame where plants are placed
  pFollow = 60,
  pHeights = 61, // metres, 0 = the model's own
  pOwnMin = 62,  // 0 = the range in Look
  pOwnMax = 63,
  pBladeWidth = 64, // millimetres, 0 = automatic
  pBend = 65,
  pDry = 66, // percent, -1 = automatic
};
enum Display { dDots = 0, dBoxes = 1, dMesh = 2 };
enum Tool { tNone = -1, tAdd = 0, tErase = 1, tRestore = 2 };
enum Place { onSurface = 0, onPath = 1, onObjects = 2, onParticles = 3 };
struct Preset {
  const char *name;
  float density, spacing, minScale, maxScale, slope, tilt, align;
};
constexpr Preset presets[] = {
    {"Trees", .05f, 2.5f, .8f, 1.2f, 45.f, 3.f, 0.f},
    {"Grass", 20.f, 0.f, .7f, 1.3f, 60.f, 12.f, 60.f},
    {"Rocks", .1f, 1.f, .4f, 1.6f, 70.f, 15.f, 100.f},
};
struct Recipe {
  const char *name;
  int pattern, field;
  float stepX, stepY;
};
constexpr Recipe recipes[] = {
    {"Random", 0, 0, 0, 0},  {"Grid", 1, 0, 2, 2},
    {"Rows", 2, 0, 3, 5},    {"Stagger", 3, 0, 2, 2},
    {"Hex", 3, 0, 2, 1.7320508f},
    {"Noise", 0, 1, 0, 0},   {"Perlin", 0, 2, 0, 0},
    {"Voronoi", 0, 3, 0, 0}, {"Islands", 0, 4, 0, 0},
    {"Clumps", 0, 5, 0, 0},
};
} // namespace flf
