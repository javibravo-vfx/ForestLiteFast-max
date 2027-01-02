// Forest Lite Fast: portable scatter core. No 3ds Max or Qt in here, so it can
// be built and tested on any machine.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <vector>
namespace flf {
constexpr double pi = 3.14159265358979323846;
struct Vec {
  double x = 0, y = 0, z = 0;
  Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
  Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
  Vec operator*(double s) const { return {x * s, y * s, z * s}; }
};
inline double dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec cross(Vec a, Vec b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double length(Vec a) { return std::hypot(a.x, a.y, a.z); }
inline Vec unit(Vec a) {
  double l = length(a);
  return l > 0 ? a * (1 / l) : Vec{0, 0, 1};
}
struct Triangle {
  Vec a, b, c;
};
// Rows are the X, Y and Z axes (already scaled) followed by the position, the
// same row-vector layout as Max's Matrix3.
struct Instance {
  std::array<float, 12> m{};
  uint32_t model = 0;
  bool operator==(const Instance &) const = default;
  Vec position() const { return {m[9], m[10], m[11]}; }
  Vec up() const { return unit({m[6], m[7], m[8]}); }
  double scale() const { return length({m[0], m[1], m[2]}); }
};
struct Config {
  double density = .05;      // plants per square metre of usable surface
  double metersPerUnit = 1;  // scene unit
  double minDistance = 0;    // metres between pivots, 0 = off
  double maxSlope = 180;     // degrees from horizontal; 180 = everywhere
  double minSlope = 0;
  double lo = .8, hi = 1.2;  // uniform scale range
  double rotation = 360;     // degrees, random turn around the up axis
  double tilt = 0;           // degrees, random lean
  double align = 0;          // 0 = straight up, 1 = follow the surface
  uint32_t seed = 42, limit = 1000000, threads = 8;
  std::vector<double> weights{1};
};
// Regular planting. Steps in metres, jitter 0..1, angle in degrees.
enum PatternKind { patRandom, patGrid, patRows, patStaggered };
struct Pattern {
  int kind = patRandom;
  double dx = 1, dy = 1, jitter = 0, angle = 0;
};
// A point that does not come from the surface: paths, helpers, particles.
struct Guide {
  Vec position; // scene units
  double yaw = 0; // radians
  uint32_t id = 0;
};
struct Result {
  std::vector<Instance> items;
  double area = 0;       // usable square metres
  double totalArea = 0;  // before the slope limit
  double wanted = 0;     // plants asked for
  bool capped = false;   // hit Config::limit
  bool crowded = false;  // spacing left no room for more plants
  bool tooFine = false;  // a grid step far too small for this surface
};
// Each candidate owns its random stream, independent of threads and count.
inline double random01(uint64_t k) {
  k += 0x9e3779b97f4a7c15ULL;
  k = (k ^ (k >> 30)) * 0xbf58476d1ce4e5b9ULL;
  k = (k ^ (k >> 27)) * 0x94d049bb133111ebULL;
  return double((k ^ (k >> 31)) >> 11) * 0x1p-53;
}
// Open-addressed hash grid. Keeps plants at least `distance` apart.
class Spacing {
  double inv, d2;
  std::vector<int64_t> heads;
  std::vector<int64_t> next;
  std::vector<Vec> points;
  size_t mask;
  static size_t hash(int64_t x, int64_t y, int64_t z) {
    uint64_t h = uint64_t(x) * 0x9e3779b97f4a7c15ULL ^
                 uint64_t(y) * 0xc2b2ae3d27d4eb4fULL ^
                 uint64_t(z) * 0x165667b19e3779f9ULL;
    return size_t(h ^ (h >> 29));
  }

public:
  Spacing(double distance, size_t expected)
      : inv(1 / distance), d2(distance * distance) {
    size_t size = 64;
    while (size < expected * 2)
      size *= 2;
    heads.assign(size, -1);
    mask = size - 1;
    next.reserve(expected);
    points.reserve(expected);
  }
  bool add(Vec p) {
    auto cx = int64_t(std::floor(p.x * inv)), cy = int64_t(std::floor(p.y * inv)),
         cz = int64_t(std::floor(p.z * inv));
    for (int64_t x = cx - 1; x <= cx + 1; x++)
      for (int64_t y = cy - 1; y <= cy + 1; y++)
        for (int64_t z = cz - 1; z <= cz + 1; z++)
          for (int64_t i = heads[hash(x, y, z) & mask]; i >= 0; i = next[i]) {
            auto d = points[i] - p;
            if (dot(d, d) < d2)
              return false;
          }
    auto &head = heads[hash(cx, cy, cz) & mask];
    next.push_back(head);
    head = int64_t(points.size());
    points.push_back(p);
    return true;
  }
};
template <class F> void parallel(size_t n, uint32_t threads, F run) {
  size_t workers =
      std::clamp<size_t>(threads, 1, std::min<size_t>(32, 1 + n / 32768));
  std::vector<std::jthread> pool;
  for (size_t j = 1; j < workers; j++)
    pool.emplace_back(run, n * j / workers, n * (j + 1) / workers);
  run(0, n / workers);
}
struct Spot {
  Vec p, n{0, 0, 1};
  double yaw = 0;
  uint64_t id = 0;
};
inline uint64_t key(const Config &c, uint64_t id) {
  return (uint64_t(c.seed) << 32) | uint32_t(id * 8);
}
inline std::vector<double> cumulative(const Config &c) {
  std::vector<double> out;
  double sum = 0;
  for (double w : c.weights) {
    if (!(w >= 0 && std::isfinite(w)))
      throw std::invalid_argument("weight");
    out.push_back(sum += w);
  }
  if (!sum || !std::isfinite(sum))
    out.clear();
  return out;
}
inline size_t pick(const std::vector<double> &a, double u) {
  return size_t(std::upper_bound(a.begin(), a.end(),
                                 std::min(u * a.back(),
                                          std::nextafter(a.back(), 0.0))) -
                a.begin());
}
inline uint32_t modelOf(const std::vector<double> &weights, const Config &c,
                        uint64_t id) {
  return uint32_t(pick(weights, random01(key(c, id) + 5)));
}
struct Slopes {
  double least, most; // cosines
  explicit Slopes(const Config &c)
      : least(std::cos(std::clamp(c.maxSlope, 0., 180.) * pi / 180) - 1e-9),
        most(std::cos(std::clamp(c.minSlope, 0., 180.) * pi / 180) + 1e-9) {}
  bool ok(Vec n, double l) const {
    return l > 0 && n.z / l >= least && n.z / l <= most;
  }
};
inline void checkConfig(const Config &c) {
  if (!(c.metersPerUnit > 0 && c.lo > 0 && c.hi >= c.lo && c.density >= 0 &&
        c.minDistance >= 0 &&
        std::isfinite(c.hi + c.density + c.metersPerUnit + c.minDistance +
                      c.maxSlope + c.minSlope + c.rotation + c.tilt + c.align)))
    throw std::invalid_argument("parameters");
}
// Candidates are tried in a fixed order, so raising the density only adds
// plants: the ones already there never move.
inline std::vector<Spot> randomSpots(const std::vector<Triangle> &tris,
                                     const Config &c, Result &result) {
  std::vector<double> areas;
  double total = 0, all = 0;
  const Slopes slopes(c);
  areas.reserve(tris.size());
  for (auto &t : tris) {
    auto n = cross(t.b - t.a, t.c - t.a);
    double l = length(n);
    all += .5 * l;
    if (slopes.ok(n, l))
      total += .5 * l;
    areas.push_back(total);
  }
  const double m2 = c.metersPerUnit * c.metersPerUnit;
  result.totalArea = all * m2;
  result.area = total * m2;
  result.wanted = std::round(result.area * c.density);
  if (!std::isfinite(result.wanted))
    throw std::invalid_argument("area");
  result.capped = result.wanted > c.limit;
  const size_t n = size_t(std::min(result.wanted, double(c.limit)));
  if (!n)
    return {};
  auto spot = [&](uint64_t i) {
    uint64_t k = key(c, i);
    auto &t = tris[pick(areas, random01(k))];
    double r = std::sqrt(random01(k + 1)), s = random01(k + 2);
    return Spot{t.a * (1 - r) + t.b * (r * (1 - s)) + t.c * (r * s),
                unit(cross(t.b - t.a, t.c - t.a)), 0, i};
  };
  std::vector<Spot> spots;
  if (!(c.minDistance > 0)) {
    spots.resize(n);
    parallel(n, c.threads, [&](size_t a, size_t b) {
      for (size_t i = a; i < b; i++)
        spots[i] = spot(i);
    });
    return spots;
  }
  Spacing grid(c.minDistance / c.metersPerUnit, n);
  const size_t tries = n * 12 + 64, batch = std::max<size_t>(n, 4096);
  std::vector<Spot> trial;
  for (size_t from = 0; from < tries && spots.size() < n; from += batch) {
    size_t count = std::min(batch, tries - from);
    trial.resize(count);
    parallel(count, c.threads, [&](size_t a, size_t b) {
      for (size_t i = a; i < b; i++)
        trial[i] = spot(from + i);
    });
    for (size_t i = 0; i < count && spots.size() < n; i++)
      if (grid.add(trial[i].p))
        spots.push_back(trial[i]);
  }
  result.crowded = spots.size() < n;
  return spots;
}
// One plant per cell of a rotated grid seen from above, on the highest hit.
inline std::vector<Spot> patternSpots(const std::vector<Triangle> &tris,
                                      const Config &c, const Pattern &g,
                                      Result &result) {
  if (tris.empty() || !(g.dx >= .001 && g.dy >= .001))
    return {};
  const double turn = g.angle * pi / 180, cs = std::cos(turn),
               sn = std::sin(turn), u = c.metersPerUnit;
  auto rot = [&](Vec v) {
    return Vec{(cs * v.x + sn * v.y) * u, (cs * v.y - sn * v.x) * u, v.z};
  };
  Vec lo = rot(tris[0].a), hi = lo;
  const Slopes slopes(c);
  for (auto &t : tris) {
    for (auto p : {t.a, t.b, t.c}) {
      auto v = rot(p);
      lo.x = std::min(lo.x, v.x), lo.y = std::min(lo.y, v.y);
      hi.x = std::max(hi.x, v.x), hi.y = std::max(hi.y, v.y);
    }
    auto n = cross(t.b - t.a, t.c - t.a);
    double l = length(n);
    result.totalArea += .5 * l * u * u;
    if (slopes.ok(n, l))
      result.area += .5 * l * u * u;
  }
  const double nx = std::ceil((hi.x - lo.x) / g.dx - 1e-9),
               ny = std::ceil((hi.y - lo.y) / g.dy - 1e-9);
  if (!(nx > 0 && ny > 0))
    return {};
  if (!(nx * ny <= 4000000)) {
    result.tooFine = true;
    return {};
  }
  const size_t cols = size_t(nx), rows = size_t(ny);
  auto cell = [&](size_t id) {
    uint64_t k = key(c, id);
    size_t i = id % cols, j = id / cols;
    double shift = g.kind == patStaggered ? (j % 2 ? .25 : -.25) : 0;
    return Vec{lo.x + (i + .5 + shift + (random01(k + 1) - .5) * g.jitter) * g.dx,
               lo.y + (j + .5 +
                       (random01(k + 2) - .5) * g.jitter *
                           (g.kind == patRows ? .16 : 1)) *
                          g.dy,
               0};
  };
  std::vector<double> top(cols * rows, -INFINITY);
  std::vector<uint32_t> face(cols * rows);
  size_t work = 0;
  for (size_t f = 0; f < tris.size(); f++) {
    auto a = rot(tris[f].a), b = rot(tris[f].b), d = rot(tris[f].c);
    auto p = b - a, q = d - a;
    double det = p.x * q.y - p.y * q.x;
    if (std::abs(det) < 1e-16)
      continue;
    auto index = [](double v, double size, int pad, size_t count) {
      return std::clamp<int64_t>(int64_t(v / size) + pad, 0, int64_t(count) - 1);
    };
    int64_t x0 = index(std::min({a.x, b.x, d.x}) - lo.x, g.dx, -1, cols),
            x1 = index(std::max({a.x, b.x, d.x}) - lo.x, g.dx, 1, cols),
            y0 = index(std::min({a.y, b.y, d.y}) - lo.y, g.dy, -1, rows),
            y1 = index(std::max({a.y, b.y, d.y}) - lo.y, g.dy, 1, rows);
    work += size_t(x1 - x0 + 1) * size_t(y1 - y0 + 1);
    if (work > 80000000) {
      result.tooFine = true;
      return {};
    }
    for (auto j = y0; j <= y1; j++)
      for (auto i = x0; i <= x1; i++) {
        size_t id = size_t(j) * cols + size_t(i);
        Vec v = cell(id) - a;
        double s = (v.x * q.y - v.y * q.x) / det,
               w = (p.x * v.y - p.y * v.x) / det;
        if (s < -1e-8 || w < -1e-8 || s + w > 1 + 1e-8)
          continue;
        double z = a.z + s * p.z + w * q.z;
        if (z > top[id])
          top[id] = z, face[id] = uint32_t(f);
      }
  }
  std::vector<Spot> spots;
  for (size_t id = 0; id < top.size(); id++) {
    if (!std::isfinite(top[id]))
      continue;
    auto &t = tris[face[id]];
    auto n = cross(t.b - t.a, t.c - t.a);
    double l = length(n);
    if (!slopes.ok(n, l))
      continue;
    auto v = cell(id);
    spots.push_back({{(cs * v.x - sn * v.y) / u, (sn * v.x + cs * v.y) / u,
                      top[id]}, unit(n), turn, id});
  }
  // A partial preview should cover the whole field.
  for (size_t i = spots.size(); i > 1; i--)
    std::swap(spots[i - 1], spots[size_t(random01(i) * double(i))]);
  result.wanted = double(spots.size());
  if (spots.size() > c.limit) {
    result.capped = true;
    spots.resize(c.limit);
  }
  return spots;
}
inline void plant(const std::vector<Spot> &spots, const Config &c,
                  const std::vector<double> &weights, Result &result) {
  result.items.resize(spots.size());
  parallel(spots.size(), c.threads, [&](size_t start, size_t end) {
    for (size_t i = start; i < end; i++) {
      const Spot &s = spots[i];
      const uint64_t k = key(c, s.id);
      Vec up{0, 0, 1};
      if (c.align > 0)
        up = unit(up * (1 - std::min(c.align, 1.)) + s.n * std::min(c.align, 1.));
      const double turn = s.yaw + (random01(k + 3) - .5) * c.rotation * pi / 180;
      // Any stable frame around `up`; equals world X/Y when up is Z.
      Vec x = std::abs(up.x) < .99 ? unit(Vec{1, 0, 0} - up * up.x)
                                   : unit(Vec{0, 1, 0} - up * up.y);
      Vec y = cross(up, x);
      Vec ax = x * std::cos(turn) + y * std::sin(turn), ay = cross(up, ax);
      if (c.tilt > 0) {
        double dir = random01(k + 6) * 2 * pi,
               lean = std::sqrt(random01(k + 7)) * c.tilt * pi / 180;
        Vec h = x * std::cos(dir) + y * std::sin(dir); // lean around h
        auto rot = [&](Vec v) {
          return v * std::cos(lean) + cross(h, v) * std::sin(lean) +
                 h * (dot(h, v) * (1 - std::cos(lean)));
        };
        ax = rot(ax), ay = rot(ay), up = rot(up);
      }
      const double size = c.lo + (c.hi - c.lo) * random01(k + 4);
      ax = ax * size, ay = ay * size, up = up * size;
      result.items[i] = {{float(ax.x), float(ax.y), float(ax.z), float(ay.x),
                          float(ay.y), float(ay.z), float(up.x), float(up.y),
                          float(up.z), float(s.p.x), float(s.p.y),
                          float(s.p.z)},
                         modelOf(weights, c, s.id)};
    }
  });
}
// `keep(spot, model)` removes plants after the spacing is solved: shrinking an
// area never moves the plants that stay, nor packs them tighter.
struct KeepAll {
  bool operator()(const Spot &, uint32_t) const { return true; }
};
template <class Keep = KeepAll>
Result generate(const std::vector<Triangle> &tris, const Config &c,
                const Pattern &pattern = {}, const Keep &keep = {}) {
  Result result;
  checkConfig(c);
  const auto weights = cumulative(c);
  if (weights.empty())
    return result;
  auto spots = pattern.kind == patRandom
                   ? randomSpots(tris, c, result)
                   : patternSpots(tris, c, pattern, result);
  if constexpr (!std::is_same_v<Keep, KeepAll>) {
    std::vector<char> ok(spots.size());
    parallel(spots.size(), c.threads, [&](size_t a, size_t b) {
      for (size_t i = a; i < b; i++)
        ok[i] = keep(spots[i], modelOf(weights, c, spots[i].id));
    });
    size_t n = 0;
    for (size_t i = 0; i < spots.size(); i++)
      if (ok[i])
        spots[n++] = spots[i];
    spots.resize(n);
  }
  plant(spots, c, weights, result);
  return result;
}
inline Result generateGuided(const std::vector<Guide> &guides, const Config &c) {
  Result result;
  checkConfig(c);
  const auto weights = cumulative(c);
  if (weights.empty())
    return result;
  result.wanted = double(guides.size());
  result.capped = guides.size() > c.limit;
  std::vector<Spot> spots;
  for (size_t i = 0; i < std::min<size_t>(guides.size(), c.limit); i++)
    spots.push_back({guides[i].position, {0, 0, 1}, guides[i].yaw, guides[i].id});
  plant(spots, c, weights, result);
  return result;
}
} // namespace flf
