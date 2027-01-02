// Plants placed by hand and areas erased by hand.
#pragma once
#include "filters.hpp"
#include <string>
namespace flf {
struct Painted {
  Vec p;         // metres, in the surface's own space
  int model = 0; // entry of the model list
  uint32_t id = 0;
};
struct Paint {
  std::vector<Painted> plants;
  std::vector<Stroke> strokes;
  bool empty() const { return plants.empty() && strokes.empty(); }
  // "P x y z model id" and "E x y r", in millimetres.
  std::wstring save() const {
    std::wstring out;
    auto mm = [&](double v) { out += std::to_wstring(std::llround(v * 1000)) + L' '; };
    for (auto &q : plants) {
      out += L"P ";
      mm(q.p.x), mm(q.p.y), mm(q.p.z);
      out += std::to_wstring(q.model) + L' ' + std::to_wstring(q.id) + L' ';
    }
    for (auto &q : strokes)
      out += L"E ", mm(q.x), mm(q.y), mm(q.r);
    return out;
  }
  static Paint load(const std::wstring &text) {
    Paint out;
    const wchar_t *c = text.c_str();
    bool ok = true;
    auto number = [&] {
      wchar_t *end = nullptr;
      const long long v = std::wcstoll(c, &end, 10);
      ok &= end != c;
      c = end;
      return v;
    };
    while (ok) {
      while (*c == L' ')
        c++;
      const wchar_t kind = *c;
      if (kind != L'P' && kind != L'E')
        break;
      c++;
      double v[3];
      for (double &d : v)
        d = double(number()) * .001;
      if (kind == L'P') {
        const auto model = number(), id = number();
        if (ok && model >= 0)
          out.plants.push_back({{v[0], v[1], v[2]}, int(model), uint32_t(id)});
      } else if (ok && v[2] != 0)
        out.strokes.push_back({v[0], v[1], v[2]});
    }
    return out;
  }
  void removeModel(int model) {
    std::erase_if(plants, [&](auto &q) { return q.model == model; });
    for (auto &q : plants)
      q.model -= q.model > model;
  }
  void erase(Vec at, double r) {
    std::erase_if(plants, [&](auto &q) {
      return std::hypot(q.p.x - at.x, q.p.y - at.y) <= r;
    });
    stroke(at, -r);
  }
  void restore(Vec at, double r) { stroke(at, r); }

private:
  void stroke(Vec at, double r) {
    // Skip what the last dab already covers.
    if (!strokes.empty() && strokes.back().r == r &&
        std::hypot(strokes.back().x - at.x, strokes.back().y - at.y) < std::abs(r) * .25)
      return;
    if (strokes.size() < 20000)
      strokes.push_back({at.x, at.y, r});
  }
};
// Finds the triangle over or under a point of the surface's own space.
class Ground {
  const std::vector<Triangle> &tris;
  Frame frame;
  double unit, cell = 1, x0 = 0, y0 = 0;
  int64_t cols = 1, rows = 1;
  std::vector<uint32_t> first, faces;
  std::array<Vec, 3> corners(size_t f) const {
    return {frame.local(tris[f].a) * unit, frame.local(tris[f].b) * unit,
            frame.local(tris[f].c) * unit};
  }

public:
  Ground(const std::vector<Triangle> &t, const Frame &f, double metersPerUnit)
      : tris(t), frame(f), unit(metersPerUnit) {
    if (tris.empty())
      return;
    double x1 = -1e300, y1 = -1e300;
    x0 = y0 = 1e300;
    for (size_t i = 0; i < tris.size(); i++)
      for (auto v : corners(i)) {
        x0 = std::min(x0, v.x), y0 = std::min(y0, v.y);
        x1 = std::max(x1, v.x), y1 = std::max(y1, v.y);
      }
    cell = std::max(1e-6, std::sqrt(std::max(1e-12, (x1 - x0) * (y1 - y0)) /
                                    double(tris.size())) * 1.5);
    cell = std::max({cell, (x1 - x0) / 4000, (y1 - y0) / 4000});
    cols = int64_t((x1 - x0) / cell) + 1, rows = int64_t((y1 - y0) / cell) + 1;
    first.assign(size_t(cols * rows) + 1, 0);
    auto each = [&](auto use) {
      for (size_t i = 0; i < tris.size(); i++) {
        auto q = corners(i);
        auto at = [&](double v, double o, int64_t n) {
          return std::clamp<int64_t>(int64_t((v - o) / cell), 0, n - 1);
        };
        for (auto y = at(std::min({q[0].y, q[1].y, q[2].y}), y0, rows);
             y <= at(std::max({q[0].y, q[1].y, q[2].y}), y0, rows); y++)
          for (auto x = at(std::min({q[0].x, q[1].x, q[2].x}), x0, cols);
               x <= at(std::max({q[0].x, q[1].x, q[2].x}), x0, cols); x++)
            use(size_t(y * cols + x), uint32_t(i));
      }
    };
    each([&](size_t c, uint32_t) { first[c + 1]++; });
    for (size_t i = 1; i < first.size(); i++)
      first[i] += first[i - 1];
    faces.resize(first.back());
    auto next = first;
    each([&](size_t c, uint32_t f) { faces[next[c]++] = f; });
  }
  // The hit nearest in height. `local` gets the height of the surface.
  bool find(Vec &local, Spot &out) const {
    const auto x = int64_t(std::floor((local.x - x0) / cell)),
               y = int64_t(std::floor((local.y - y0) / cell));
    if (tris.empty() || x < 0 || y < 0 || x >= cols || y >= rows)
      return false;
    double best = 1e300, height = 0;
    for (auto k = first[size_t(y * cols + x)]; k < first[size_t(y * cols + x) + 1]; k++) {
      auto q = corners(faces[k]);
      const Vec u = q[1] - q[0], v = q[2] - q[0], p = local - q[0];
      const double det = u.x * v.y - u.y * v.x;
      if (std::abs(det) < 1e-15)
        continue;
      const double s = (p.x * v.y - p.y * v.x) / det, w = (u.x * p.y - u.y * p.x) / det;
      if (s < -1e-9 || w < -1e-9 || s + w > 1 + 1e-9)
        continue;
      const double z = q[0].z + u.z * s + v.z * w;
      if (std::abs(z - local.z) >= best)
        continue;
      best = std::abs(z - local.z), height = z;
      out.face = faces[k], out.s = float(s), out.w = float(w);
    }
    if (best > 1e299)
      return false;
    local.z = height;
    auto &t = tris[out.face];
    out.p = t.a + (t.b - t.a) * double(out.s) + (t.c - t.a) * double(out.w);
    out.n = unit_(cross(t.b - t.a, t.c - t.a));
    return true;
  }

private:
  static Vec unit_(Vec v) { return flf::unit(v); }
};
// First triangle hit by a ray in scene units.
inline bool rayHit(const std::vector<Triangle> &tris, Vec from, Vec dir, Spot &out) {
  double best = 1e300;
  for (size_t i = 0; i < tris.size(); i++) {
    auto &t = tris[i];
    const Vec u = t.b - t.a, v = t.c - t.a, h = cross(dir, v);
    const double det = dot(u, h);
    if (std::abs(det) < 1e-300)
      continue;
    const Vec o = from - t.a;
    const double s = dot(o, h) / det;
    if (s < 0 || s > 1)
      continue;
    const Vec q = cross(o, u);
    const double w = dot(dir, q) / det, d = dot(v, q) / det;
    if (w < 0 || s + w > 1 || d <= 0 || d >= best)
      continue;
    best = d;
    out.face = uint32_t(i), out.s = float(s), out.w = float(w);
    out.p = from + dir * d;
    out.n = unit(cross(u, v));
  }
  return best < 1e299;
}
// One press of the brush: fills the circle with plants, `gap` apart.
// `hand` holds the plants painted so far and `others` the automatic ones.
template <class Choose>
int dab(Paint &paint, const Ground &ground, Vec at, double radius, double gap,
        Spacing &hand, const std::vector<Vec> &others, uint64_t &random,
        Choose model) {
  auto next = [&] { return random01(random++ * 0x9e3779b97f4a7c15ULL); };
  const double close = gap * .35;
  std::vector<Vec> near;
  for (auto &o : others)
    if (std::abs(o.x - at.x) < radius + close && std::abs(o.y - at.y) < radius + close)
      near.push_back(o);
  const int tries = std::clamp(int(8 * (radius / gap) * (radius / gap)), 1, 600);
  int added = 0;
  for (int i = 0; i < tries && paint.plants.size() < 100000; i++) {
    const double turn = next() * 2 * pi, r = i ? std::sqrt(next()) * radius : 0;
    Vec p{at.x + std::cos(turn) * r, at.y + std::sin(turn) * r, at.z};
    Spot spot;
    if (!ground.find(p, spot))
      continue;
    bool free = true;
    for (auto &o : near)
      free &= length(o - p) >= close;
    if (!free || !hand.add(p))
      continue;
    paint.plants.push_back({p, model(next()), uint32_t(next() * 0x1fffffff)});
    added++;
  }
  return added;
}
} // namespace flf
