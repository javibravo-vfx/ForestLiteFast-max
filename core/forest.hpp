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
  double lo = .8, hi = 1.2;  // uniform scale range
  double rotation = 360;     // degrees, random turn around the up axis
  double tilt = 0;           // degrees, random lean
  double align = 0;          // 0 = straight up, 1 = follow the surface
  uint32_t seed = 42, limit = 1000000, threads = 8;
  std::vector<double> weights{1};
};
struct Result {
  std::vector<Instance> items;
  double area = 0;       // usable square metres
  double totalArea = 0;  // before the slope limit
  double wanted = 0;     // plants asked for
  bool capped = false;   // hit Config::limit
  bool crowded = false;  // spacing left no room for more plants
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
inline Result generate(const std::vector<Triangle> &tris, const Config &c) {
  Result result;
  if (!(c.metersPerUnit > 0 && c.lo > 0 && c.hi >= c.lo && c.density >= 0 &&
        c.minDistance >= 0 &&
        std::isfinite(c.hi + c.density + c.metersPerUnit + c.minDistance +
                      c.maxSlope + c.rotation + c.tilt + c.align)))
    throw std::invalid_argument("parameters");
  std::vector<double> weights, areas;
  double sum = 0;
  for (double w : c.weights) {
    if (!(w >= 0 && std::isfinite(w)))
      throw std::invalid_argument("weight");
    weights.push_back(sum += w);
  }
  if (!sum || !std::isfinite(sum))
    return result;
  double total = 0, all = 0;
  const double minUp = std::cos(std::clamp(c.maxSlope, 0., 180.) * pi / 180) - 1e-9;
  areas.reserve(tris.size());
  for (auto &t : tris) {
    auto n = cross(t.b - t.a, t.c - t.a);
    double l = length(n);
    all += .5 * l;
    if (l > 0 && n.z / l >= minUp)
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
    return result;
  auto pick = [](const auto &a, double u) {
    return size_t(std::upper_bound(
                      a.begin(), a.end(),
                      std::min(u * a.back(), std::nextafter(a.back(), 0.0))) -
                  a.begin());
  };
  auto key = [&](uint64_t i) { return (uint64_t(c.seed) << 32) | (i * 8); };
  struct Spot {
    Vec p;
    size_t tri;
  };
  auto spot = [&](uint64_t i) {
    uint64_t k = key(i);
    size_t f = pick(areas, random01(k));
    auto &t = tris[f];
    double r = std::sqrt(random01(k + 1)), s = random01(k + 2);
    return Spot{t.a * (1 - r) + t.b * (r * (1 - s)) + t.c * (r * s), f};
  };
  // Candidates are tried in a fixed order, so raising the density only adds
  // plants: the ones already there never move.
  std::vector<uint32_t> kept;
  std::vector<Spot> spots;
  if (c.minDistance > 0) {
    Spacing grid(c.minDistance / c.metersPerUnit, n);
    const size_t tries = n * 12 + 64, batch = std::max<size_t>(n, 4096);
    std::vector<Spot> trial;
    for (size_t from = 0; from < tries && kept.size() < n; from += batch) {
      size_t count = std::min(batch, tries - from);
      trial.resize(count);
      parallel(count, c.threads, [&](size_t a, size_t b) {
        for (size_t i = a; i < b; i++)
          trial[i] = spot(from + i);
      });
      for (size_t i = 0; i < count && kept.size() < n; i++)
        if (grid.add(trial[i].p)) {
          kept.push_back(uint32_t(from + i));
          spots.push_back(trial[i]);
        }
    }
    result.crowded = kept.size() < n;
  }
  const bool spaced = c.minDistance > 0;
  result.items.resize(spaced ? kept.size() : n);
  parallel(result.items.size(), c.threads, [&](size_t start, size_t end) {
    for (size_t i = start; i < end; i++) {
      const uint64_t id = spaced ? kept[i] : i, k = key(id);
      const Spot s = spaced ? spots[i] : spot(id);
      auto &t = tris[s.tri];
      Vec up{0, 0, 1};
      if (c.align > 0)
        up = unit(up * (1 - std::min(c.align, 1.)) +
                  unit(cross(t.b - t.a, t.c - t.a)) * std::min(c.align, 1.));
      const double turn = (random01(k + 3) - .5) * c.rotation * pi / 180;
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
                         uint32_t(pick(weights, random01(k + 5)))};
    }
  });
  return result;
}
} // namespace flf
