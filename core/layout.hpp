#pragma once
#include "distribution.hpp"
#include "biomes.hpp"
#include <array>
#include <unordered_map>
#include <sstream>
#include <locale>
namespace flf {
using Loop = std::vector<Vec>;
struct Brush {
  double x, y, r;
};
struct Layout {
  int pattern = 0;
  double dx = 1, dy = 1, jitter = 0, angle = 0, low = -1e8, high = 1e8,
         minSlope = 0, maxSlope = 90;
  bool elevation = false, mixed = false, insideOnly = false;
  std::vector<Loop> include, exclude;
  std::array<double, 4> patches{};
  std::vector<Brush> strokes;
};
inline bool contains(const std::vector<Loop> &loops, double x, double y) {
  bool inside = false;
  for (auto &l : loops) {
    if (l.size() < 3)
      continue;
    for (size_t i = 0, j = l.size() - 1; i < l.size(); j = i++) {
      auto a = l[i], b = l[j];
      if ((a.y > y) != (b.y > y) &&
          x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)
        inside = !inside;
    }
  }
  return inside;
}
inline void parsePaint(Layout &layout, const std::wstring &path) {
  std::wistringstream in(path);
  in.imbue(std::locale::classic());
  double x, y, r;
  while (layout.strokes.size() < 10000 && in >> x >> y >> r)
    if (r != 0 && std::isfinite(x + y + r))
      layout.strokes.push_back({x * .001, y * .001, r * .001});
}
inline bool validSlope(const Triangle &t, const Layout &l) {
  auto a = t.b - t.a, b = t.c - t.a;
  double z = std::abs(a.x * b.y - a.y * b.x);
  double slope =
      std::atan2(std::hypot(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z), z) *
      57.29577951308232;
  return slope + 1e-7 >= l.minSlope && slope <= l.maxSlope + 1e-7;
}
inline void filterLayout(Result &out, const Config &cfg, const Layout &l) {
  if (!l.elevation && l.include.empty() && l.exclude.empty() && !l.insideOnly &&
      l.strokes.empty() &&
      std::all_of(l.patches.begin(), l.patches.end(),
                  [](double d) { return d == 0; }))
    return;
  double cell = .001;
  for (auto &stroke : l.strokes)
    cell = std::max(cell, std::abs(stroke.r));
  std::unordered_map<uint64_t, std::vector<Brush>> index;
  auto key = [&](double x, double y) {
    return (uint64_t(uint32_t(int64_t(std::floor(x / cell)))) << 32) |
           uint32_t(int64_t(std::floor(y / cell)));
  };
  for (auto &stroke : l.strokes)
    for (int i = -1; i <= 1; i++)
      for (int j = -1; j <= 1; j++)
        index[key(stroke.x + cell * i, stroke.y + cell * j)].push_back(stroke);
  size_t n = 0;
  for (size_t i = 0; i < out.items.size(); ++i) {
    auto p = out.items[i];
    double x = p.x * cfg.metersPerUnit, y = p.y * cfg.metersPerUnit,
           z = p.z * cfg.metersPerUnit;
    if (l.elevation && (z < l.low || z > l.high))
      continue;
    if ((!l.include.empty() && !contains(l.include, x, y)) ||
        contains(l.exclude, x, y))
      continue;
    bool keep = !l.insideOnly;
    if (!index.empty()) {
      auto found = index.find(key(x, y));
      if (found != index.end())
        for (auto it = found->second.rbegin(); it != found->second.rend();
             ++it) {
          double dx = x - it->x, dy = y - it->y;
          if (dx * dx + dy * dy <= it->r * it->r) {
            keep = it->r > 0;
            break;
          }
        }
    }
    if (!keep)
      continue;
    unsigned slot =
        l.mixed ? (p.model < 8 ? p.model / 4 : p.model - 6) : p.model + 2;
    auto size = l.patches.at(slot);
    if (size > 0) {
      double v = patchNoise(x / size, y / size, cfg.seed + slot * 17939);
      if (random01((uint64_t(cfg.seed) << 32) + 8 * i + 6 + 0xfad24812133ULL) >
          std::clamp(3 * v - .8, 0., 1.))
        continue;
    }
    out.items[n++] = p;
  }
  out.items.resize(n);
}
// Project final instances back into the original cell coordinates. Keep the
// shuffled render order intact so seed, image masks and gap tests stay stable.
struct GridFrame {
  double x0 = 0, y0 = 0, dx = 1, dy = 1, cs = 1, sn = 0, unit = 1;
  size_t cols = 0, rows = 0;
  bool active() const { return cols && rows; }
  std::vector<size_t> previewIndices(const std::vector<Instance> &items,
                                     size_t limit) const {
    std::vector<size_t> indices;
    if (!active() || !limit || items.empty())
      return indices;
    indices.reserve(std::min(items.size(), limit));
    if (limit >= items.size()) {
      for (size_t i = 0; i < items.size(); ++i)
        indices.push_back(i);
      return indices;
    }
    // Prefer a regular rectangular sub-grid. Choose the fullest set of
    // evenly spaced columns and rows that fits the preview budget.
    size_t bestX = 1, bestY = 1;
    double best = -1;
    for (size_t sx = 1; sx <= cols;) {
      auto nx = 1 + (cols - 1) / sx;
      if (nx <= limit) {
        auto sy = 1 + (rows - 1) / (limit / nx);
        auto ny = 1 + (rows - 1) / sy;
        double ratio = double(std::min(sx, sy)) / std::max(sx, sy);
        double score = double(nx * ny) * (.75 + .25 * ratio);
        if (score >= best) {
          best = score;
          bestX = sx;
          bestY = sy;
        }
      }
      if (nx == 1)
        break;
      sx = (cols - 1) / (nx - 1) + 1;
    }
    auto axis = [](double pos, size_t count) {
      return size_t(std::clamp(std::floor(pos), 0., double(count - 1)));
    };
    auto keep = [](size_t i, size_t n, size_t step) {
      size_t offset = ((n - 1) % step) / 2;
      return i % step == offset;
    };
    for (size_t i = 0; i < items.size() && indices.size() < limit; i++) {
      auto &p = items[i];
      size_t x = axis(((cs * p.x + sn * p.y) * unit - x0) / dx, cols);
      size_t y = axis(((-sn * p.x + cs * p.y) * unit - y0) / dy, rows);
      if (keep(x, cols, bestX) && keep(y, rows, bestY))
        indices.push_back(i);
    }
    if (indices.empty())
      indices.push_back(0);
    return indices;
  }
};

// Rasterize candidate lattice points against each triangle in rotated XY.
// Keep only the highest hit on folded terrain. No per-point raycasts into Max.
inline Result lattice(const std::vector<Triangle> &tris, const Config &cfg,
                      const Layout &l, GridFrame *frame = nullptr,
                      bool align = false) {
  if (frame)
    *frame = {};
  if (tris.empty() || !(l.dx >= .001 && l.dy >= .001 && cfg.metersPerUnit > 0))
    return {};
  double cs = std::cos(l.angle), sn = std::sin(l.angle);
  auto rot = [&](Vec v) {
    return Vec{(cs * v.x + sn * v.y) * cfg.metersPerUnit,
               (-sn * v.x + cs * v.y) * cfg.metersPerUnit, v.z};
  };
  auto lo = rot(tris.front().a), hi = lo;
  for (auto &t : tris)
    for (auto v : {t.a, t.b, t.c}) {
      auto a = rot(v);
      lo.x = std::min(lo.x, a.x);
      lo.y = std::min(lo.y, a.y);
      hi.x = std::max(hi.x, a.x);
      hi.y = std::max(hi.y, a.y);
    }
  double nx = std::ceil((hi.x - lo.x) / l.dx),
         ny = std::ceil((hi.y - lo.y) / l.dy);
  if (!(nx > 0 && ny > 0 && nx * ny <= 4000000)) {
    Result r;
    r.capped = true;
    return r;
  }
  size_t cols = size_t(nx), rows = size_t(ny);
  if (frame)
    *frame = {lo.x, lo.y, l.dx, l.dy, cs, sn, cfg.metersPerUnit, cols, rows};
  std::vector<double> tops(cols * rows, -INFINITY);
  std::vector<bool> ok(cols * rows);
  size_t work = 0;
  for (const auto &t : tris) {
    auto a = rot(t.a), b = rot(t.b), c = rot(t.c), u = b - a, v = c - a;
    double det = u.x * v.y - u.y * v.x;
    if (std::abs(det) < 1e-16)
      continue;
    bool allowed = validSlope(t, l);
    int x0 = std::max(0, int((std::min({a.x, b.x, c.x}) - lo.x) / l.dx) - 1);
    int y0 = std::max(0, int((std::min({a.y, b.y, c.y}) - lo.y) / l.dy) - 1);
    int x1 = std::min(int(cols) - 1,
                      int((std::max({a.x, b.x, c.x}) - lo.x) / l.dx) + 1);
    int y1 = std::min(int(rows) - 1,
                      int((std::max({a.y, b.y, c.y}) - lo.y) / l.dy) + 1);
    work += size_t(x1 - x0 + 1) * (y1 - y0 + 1);
    if (work > 80000000) {
      Result r;
      r.capped = true;
      return r;
    }
    for (int j = y0; j <= y1; j++)
      for (int i = x0; i <= x1; i++) {
        size_t id = j * cols + i;
        auto k = (uint64_t(cfg.seed) << 32) + id * 8;
        double x =
            lo.x + (i + .5 + (l.pattern == 3 ? (j % 2 ? .25 : -.25) : 0) +
                    (random01(k + 1) - .5) * l.jitter) *
                       l.dx;
        double y = lo.y + (j + .5 +
                           (random01(k + 2) - .5) * l.jitter *
                               (l.pattern == 2 ? .16 : 1)) *
                              l.dy;
        double s = ((x - a.x) * v.y - (y - a.y) * v.x) / det,
               q = (u.x * (y - a.y) - u.y * (x - a.x)) / det;
        if (s < -1e-8 || q < -1e-8 || q + s > 1 + 1e-8)
          continue;
        double z = a.z + s * u.z + q * v.z;
        if (z > tops[id]) {
          tops[id] = z;
          ok[id] = allowed;
        }
      }
  }
  std::vector<Placement> points;
  for (size_t id = 0; id < tops.size(); ++id)
    if (ok[id]) {
      auto k = (uint64_t(cfg.seed) << 32) + id * 8;
      auto j = id / cols;
      double x =
          lo.x + (id % cols + .5 + (l.pattern == 3 ? (j % 2 ? .25 : -.25) : 0) +
                  (random01(k + 1) - .5) * l.jitter) *
                     l.dx;
      double y = lo.y + (j + .5 +
                         (random01(k + 2) - .5) * l.jitter *
                             (l.pattern == 2 ? .16 : 1)) *
                            l.dy;
      points.push_back({{(cs * x - sn * y) / cfg.metersPerUnit,
                         (sn * x + cs * y) / cfg.metersPerUnit, tops[id]},
                        l.angle,
                        uint32_t(id)});
    }
  // A limited preview should cover the field instead of stopping on a row.
  for (size_t i = points.size(); i > 1; --i)
    std::swap(points[i - 1], points[size_t(random01(i) * i)]);
  return fromPlacements(points, cfg, align, 0);
}
} // namespace flf
