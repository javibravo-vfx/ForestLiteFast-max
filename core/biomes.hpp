#pragma once
#include "forest.hpp"
#include <unordered_map>
namespace flf {
// Starting values for art direction, not field measurements.
// candidates/m2, XY spacing, patch size, retention floor, heights A and B (m)
struct Habitat {
  double density, gap, patch, floor, a, b;
};
inline constexpr Habitat habitats[] = {{.055, 2.4, 19, .16, 16, 2.5},
                                       {.19, 1.25, 11, .48, 24, 4},
                                       {.045, 1.7, 8, .025, 2.1, .55}};
inline double patchNoise(double x, double y, uint32_t seed) {
  auto smooth = [](double v) { return v * v * (3 - 2 * v); };
  auto ix = int64_t(std::floor(x)), iy = int64_t(std::floor(y));
  auto val = [&](int i, int j) {
    return random01(((uint64_t(uint32_t(ix + i)) << 32) | uint32_t(iy + j)) ^
                    (uint64_t(seed) * 0x9e3779b97f4a7c15ULL));
  };
  double u = smooth(x - ix), v = smooth(y - iy);
  return std::lerp(std::lerp(val(0, 0), val(1, 0), u),
                   std::lerp(val(0, 1), val(1, 1), u), v);
}
inline Result populate(const std::vector<Triangle> &tris, Config cfg, int mode,
                       double heightA, double heightB, double gap = 0,
                       double patch = 5, double clustering = 0,
                       Result *prepared = nullptr) {
  bool legacy = mode >= 1 && mode <= 3;
  if (!legacy && gap <= 0 && clustering <= 0)
    return prepared ? std::move(*prepared) : generate(tris, cfg);
  auto h = legacy ? habitats[mode - 1]
                  : Habitat{1, gap, std::max(.01, patch), 1 - clustering, 0, 0};
  cfg.density *= h.density;
  auto out = prepared ? std::move(*prepared) : generate(tris, cfg);
  // Use cells smaller than the exclusion radius. Each holds at most one stem.
  std::unordered_map<uint64_t, size_t> cells;
  auto key = [](int64_t x, int64_t y) {
    return (uint64_t(uint32_t(x)) << 32) | uint32_t(y);
  };
  size_t n = 0;
  double unit = cfg.metersPerUnit;
  for (size_t i = 0; i < out.items.size(); ++i) {
    auto p = out.items[i];
    double x = p.x * unit, y = p.y * unit;
    if (!(std::abs(x) < 1e9 && std::abs(y) < 1e9))
      continue;
    double f = patchNoise(x / h.patch, y / h.patch, cfg.seed);
    if (random01((uint64_t(cfg.seed) << 32) + i * 8 + 6) >
        h.floor + (1 - h.floor) * f * f)
      continue;
    if (h.gap <= 0) {
      out.items[n++] = p;
      continue;
    }
    auto cx = int64_t(std::floor(2 * x / h.gap)),
         cy = int64_t(std::floor(2 * y / h.gap));
    bool overlap = false;
    for (int a = -2; a <= 2 && !overlap; a++)
      for (int b = -2; b <= 2; b++) {
        auto it = cells.find(key(cx + a, cy + b));
        if (it == cells.end())
          continue;
        auto &q = out.items[it->second];
        double dx = x - q.x * unit, dy = y - q.y * unit;
        if (dx * dx + dy * dy < h.gap * h.gap) {
          overlap = true;
          break;
        }
      }
    if (overlap)
      continue;
    double height = (p.model ? heightB : heightA) * unit;
    if (legacy && height > 1e-6)
      p.scale *= float((p.model ? h.b : h.a) / height);
    cells.emplace(key(cx, cy), n);
    out.items[n++] = p;
  }
  out.items.resize(n);
  return out;
}
} // namespace flf
