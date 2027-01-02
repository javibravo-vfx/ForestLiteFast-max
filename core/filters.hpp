// Where plants may grow: areas, paint, height, patches and images.
#pragma once
#include "forest.hpp"
#include <locale>
#include <sstream>
#include <string>
#include <unordered_map>
namespace flf {
using Loop = std::vector<Vec>; // metres, seen from above
inline bool inside(const std::vector<Loop> &loops, double x, double y) {
  bool in = false; // nested loops alternate: a ring has a hole
  for (auto &l : loops)
    for (size_t i = 0, j = l.size() - 1; l.size() > 2 && i < l.size(); j = i++) {
      auto a = l[i], b = l[j];
      if ((a.y > y) != (b.y > y) &&
          x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)
        in = !in;
    }
  return in;
}
inline double valueNoise(double x, double y, uint32_t seed) {
  auto ix = int64_t(std::floor(x)), iy = int64_t(std::floor(y));
  auto smooth = [](double v) { return v * v * (3 - 2 * v); };
  auto at = [&](int i, int j) {
    return random01(((uint64_t(uint32_t(ix + i)) << 32) | uint32_t(iy + j)) ^
                    (uint64_t(seed) * 0x9e3779b97f4a7c15ULL));
  };
  double u = smooth(x - double(ix)), v = smooth(y - double(iy));
  return std::lerp(std::lerp(at(0, 0), at(1, 0), u),
                   std::lerp(at(0, 1), at(1, 1), u), v);
}
enum FieldKind { fNone, fNoise, fPerlin, fVoronoi, fIslands, fClumps };
// Probability of keeping a plant at u, v (position / patch size).
inline double field(int kind, double u, double v, uint32_t seed) {
  if (kind == fNone)
    return 1;
  if (!(std::abs(u) < 1e9 && std::abs(v) < 1e9))
    return 0;
  auto a = int64_t(std::floor(u)), b = int64_t(std::floor(v));
  auto hash = [&](int i, int j) {
    return ((uint64_t(uint32_t(a + i)) << 32) | uint32_t(b + j)) ^
           (uint64_t(seed) * 0x9e3779b97f4a7c15ULL);
  };
  auto sat = [](double z) { return std::clamp(z, 0., 1.); };
  if (kind == fPerlin) {
    auto fade = [](double t) { return t * t * t * (t * (t * 6 - 15) + 10); };
    double x = u - double(a), y = v - double(b);
    auto g = [&](int i, int j) {
      double r = 2 * pi * random01(hash(i, j));
      return std::cos(r) * (x - i) + std::sin(r) * (y - j);
    };
    return sat(.5 + 2.8 * std::lerp(std::lerp(g(0, 0), g(1, 0), fade(x)),
                                    std::lerp(g(0, 1), g(1, 1), fade(x)),
                                    fade(y)));
  }
  if (kind == fVoronoi || kind == fClumps) {
    double first = 100, second = 100;
    for (int i = -2; i <= 2; i++)
      for (int j = -2; j <= 2; j++) {
        double dx = u - double(a) - i - random01(hash(i, j)),
               dy = v - double(b) - j - random01(hash(i, j) ^ 0xafcd321ULL),
               d = dx * dx + dy * dy;
        if (d < first)
          second = first, first = d;
        else
          second = std::min(second, d);
      }
    return kind == fVoronoi
               ? sat(1.3 - 6 * (std::sqrt(second) - std::sqrt(first)))
               : sat(1.25 - 7 * first);
  }
  double f = valueNoise(u, v, seed);
  if (kind == fIslands)
    return sat(9 * (.7 * f + .2 * valueNoise(2 * u, 2 * v, seed + 1) +
                    .1 * valueNoise(5 * u, 5 * v, seed + 2) - .49));
  return sat(3 * f - 1);
}
struct Stroke {
  double x, y, r; // metres; negative radius erases
};
// "x y r x y r ..." in millimetres.
inline std::vector<Stroke> parsePaint(const std::wstring &text) {
  std::wistringstream in(text);
  in.imbue(std::locale::classic());
  std::vector<Stroke> out;
  double x, y, r;
  while (out.size() < 10000 && in >> x >> y >> r)
    if (r != 0 && std::isfinite(x + y + r))
      out.push_back({x * .001, y * .001, r * .001});
  return out;
}
struct Mask { // white grows, black stays empty
  int width = 0, height = 0;
  std::vector<unsigned char> pixels;
  double at(double u, double v) const {
    if (pixels.empty())
      return 0;
    int x = std::clamp(int(u * width), 0, width - 1),
        y = std::clamp(int((1 - v) * height), 0, height - 1);
    return pixels[size_t(y) * size_t(width) + size_t(x)] / 255.;
  }
};
struct Filters {
  Frame frame; // patches travel with the surface
  double metersPerUnit = 1;
  uint32_t seed = 42;
  std::vector<Loop> include, exclude;
  bool useInclude = false; // true with no valid loop = nothing grows
  bool useHeight = false;
  double low = 0, high = 0; // metres, world Z
  int kind = fNone;
  double size = 5;
  bool paintedOnly = false;
  bool useMask = false, invert = false;
  Mask mask;
  Vec maskLow, maskHigh;       // scene units
  std::vector<double> patches; // per model, metres, 0 = off

  void paint(std::vector<Stroke> s) {
    strokes = std::move(s);
    cell = .001;
    for (auto &q : strokes)
      cell = std::max(cell, std::abs(q.r));
    index.clear();
    for (size_t k = 0; k < strokes.size(); k++)
      for (int i = -1; i <= 1; i++)
        for (int j = -1; j <= 1; j++)
          index[bucket(strokes[k].x + cell * i, strokes[k].y + cell * j)]
              .push_back(uint32_t(k));
  }
  bool operator()(const Spot &s, uint32_t model) const {
    const double x = s.p.x * metersPerUnit, y = s.p.y * metersPerUnit,
                 z = s.p.z * metersPerUnit;
    if (useHeight && (z < low || z > high))
      return false;
    if ((useInclude && !inside(include, x, y)) || inside(exclude, x, y))
      return false;
    bool painted = !paintedOnly;
    if (auto it = index.find(bucket(x, y)); it != index.end())
      for (auto k = it->second.rbegin(); k != it->second.rend(); ++k) {
        auto &q = strokes[*k]; // the last stroke wins
        if ((x - q.x) * (x - q.x) + (y - q.y) * (y - q.y) <= q.r * q.r) {
          painted = q.r > 0;
          break;
        }
      }
    if (!painted)
      return false;
    const Vec own = frame.local(s.p) * metersPerUnit;
    const uint64_t k = ((uint64_t(seed) << 32) | uint32_t(s.id * 8)) ^
                       0x6a09e667f3bcc908ULL;
    if (kind && size > 0 &&
        random01(k) >= field(kind, own.x / size, own.y / size, seed))
      return false;
    if (useMask) {
      double w = maskHigh.x - maskLow.x, h = maskHigh.y - maskLow.y;
      double g = w > 0 && h > 0 ? mask.at((s.p.x - maskLow.x) / w,
                                          (s.p.y - maskLow.y) / h)
                                : 0;
      if (random01(k + 1) >= (invert && !mask.pixels.empty() ? 1 - g : g))
        return false;
    }
    if (model < patches.size() && patches[model] > 0) {
      double size1 = patches[model];
      if (random01(k + 2) >=
          std::clamp(3 * valueNoise(own.x / size1, own.y / size1,
                                    seed + (model + 1) * 17939) - .8, 0., 1.))
        return false;
    }
    return true;
  }

private:
  std::vector<Stroke> strokes;
  std::unordered_map<uint64_t, std::vector<uint32_t>> index;
  double cell = 1;
  uint64_t bucket(double x, double y) const {
    return (uint64_t(uint32_t(int64_t(std::floor(x / cell)))) << 32) |
           uint32_t(int64_t(std::floor(y / cell)));
  }
};
// Points every `step` along a path. Scene units.
inline void alongPath(std::vector<Guide> &out, const std::vector<Vec> &path,
                      bool closed, double step, double side, size_t cap) {
  if (path.size() < 2 || !(step > 0))
    return;
  double start = 0, next = 0;
  for (size_t i = 1; i < path.size() + size_t(closed); i++) {
    auto a = path[i - 1], d = path[i % path.size()] - a;
    double len = length(d), yaw = std::atan2(d.y, d.x);
    if (!(len > 0) || !std::isfinite(len))
      continue;
    bool last = !closed && i + 1 == path.size();
    double end = start + len, eps = step * 1e-8;
    for (; next < end - eps || (last && next <= end + eps); next += step) {
      if (out.size() >= cap)
        return;
      auto p = a + d * std::clamp((next - start) / len, 0., 1.);
      p.x -= std::sin(yaw) * side, p.y += std::cos(yaw) * side;
      out.push_back({p, yaw, uint32_t(out.size())});
    }
    start = end;
  }
}
} // namespace flf
