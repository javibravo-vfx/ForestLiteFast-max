// Parameter ids and presets, shared by the plugin and the panel.
// Ids are saved in .max files: never renumber or reuse one.
#pragma once
namespace flf {
enum Param : short {
  pTerrain = 0,
  // 1, 2, 7, 8: two fixed models and their weights in 0.1.0
  pDensity = 3,
  pSeed = 4,
  pMinScale = 5,
  pMaxScale = 6,
  pPreview = 9,
  pModels = 20,
  pWeights = 21,
  pSpacing = 22,
  pSlope = 23,
  pRotation = 24,
  pTilt = 25,
  pAlign = 26,
  pDisplay = 27,
};
enum Display { dDots = 0, dBoxes = 1, dMesh = 2 };
struct Preset {
  const char *name;
  float density, spacing, minScale, maxScale, slope, tilt, align;
};
constexpr Preset presets[] = {
    {"Forest", .05f, 2.5f, .8f, 1.2f, 45.f, 3.f, 0.f},
    {"Grass", 20.f, 0.f, .7f, 1.3f, 60.f, 12.f, 60.f},
    {"Rocks", .1f, 1.f, .4f, 1.6f, 70.f, 15.f, 100.f},
};
} // namespace flf
