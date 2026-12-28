#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <thread>
#include <vector>
namespace flf {
struct Vec {
  double x, y, z;
  Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
  Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
  Vec operator*(double s) const { return {x * s, y * s, z * s}; }
};
struct Triangle {
  Vec a, b, c;
};
struct Instance {
  float x, y, z, yaw, scale;
  uint32_t model;
  bool operator==(const Instance &) const = default;
};
struct Config {
  double density = 1, metersPerUnit = 1, lo = .8, hi = 1.2;
  uint32_t seed = 42, limit = 1000000, threads = 8;
  std::vector<double> weights{1};
};
// Each instance owns its random stream, independent of work scheduling and
// count.
inline double random01(uint64_t k) {
  k += 0x9e3779b97f4a7c15ULL;
  k = (k ^ (k >> 30)) * 0xbf58476d1ce4e5b9ULL;
  k = (k ^ (k >> 27)) * 0x94d049bb133111ebULL;
  return double((k ^ (k >> 31)) >> 11) * 0x1p-53;
}
struct Result {
  std::vector<Instance> items;
  double area = 0;
  bool capped = false;
};
inline Result generate(const std::vector<Triangle> &tris, const Config &c) {
  Result result;
  if (!(c.metersPerUnit > 0 && c.lo > 0 && c.hi >= c.lo && c.density >= 0 &&
        std::isfinite(c.hi + c.density + c.metersPerUnit)))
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
  double total = 0;
  areas.reserve(tris.size());
  for (auto &t : tris) {
    auto u = t.b - t.a, v = t.c - t.a;
    total += .5 * std::hypot(u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z,
                             u.x * v.y - u.y * v.x);
    areas.push_back(total);
  }
  result.area = total * c.metersPerUnit * c.metersPerUnit;
  double count = std::round(result.area * c.density);
  if (!std::isfinite(count))
    throw std::invalid_argument("area");
  result.capped = count > c.limit;
  size_t n = size_t(std::min(count, double(c.limit)));
  result.items.resize(n);
  auto pick = [](const auto &a, double u) {
    return size_t(std::upper_bound(
                      a.begin(), a.end(),
                      std::min(u * a.back(), std::nextafter(a.back(), 0.0))) -
                  a.begin());
  };
  auto run = [&](size_t start, size_t end) {
    for (size_t i = start; i < end; i++) {
      uint64_t k = (uint64_t(c.seed) << 32) | (i * 8);
      auto &t = tris[pick(areas, random01(k))];
      double r = std::sqrt(random01(k + 1)), s = random01(k + 2);
      auto p = t.a * (1 - r) + t.b * (r * (1 - s)) + t.c * (r * s);
      result.items[i] = {float(p.x),
                         float(p.y),
                         float(p.z),
                         float(random01(k + 3) * 6.283185307179586),
                         float(c.lo + (c.hi - c.lo) * random01(k + 4)),
                         uint32_t(pick(weights, random01(k + 5)))};
    }
  };
  size_t workers =
      std::clamp<size_t>(c.threads, 1, std::min<size_t>(32, 1 + n / 32768));
  {
    std::vector<std::jthread> pool;
    for (size_t j = 1; j < workers; j++)
      pool.emplace_back(run, n * j / workers, n * (j + 1) / workers);
    run(0, n / workers);
  }
  return result;
}
} // namespace flf
