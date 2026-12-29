#pragma once
#include "forest.hpp"
namespace flf {
struct Placement {
  Vec position;
  double yaw;
  uint32_t id;
};
inline void appendPath(std::vector<Placement> &out,
                       const std::vector<Vec> &path, bool closed, double step,
                       double offset, double lateral, size_t cap) {
  if (path.size() < 2 || !(step > 0) || offset < 0 || out.size() >= cap)
    return;
  double start = 0, next = offset;
  for (size_t i = 1; i < path.size() + size_t(closed); ++i) {
    auto a = path[i - 1], b = path[i % path.size()], d = b - a;
    double len = std::hypot(d.x, d.y, d.z);
    if (!(len > 0) || !std::isfinite(len))
      continue;
    auto end = start + len;
    double angle = std::atan2(d.y, d.x);
    bool last = !closed && i + 1 == path.size();
    double eps = step * 1e-8;
    while (next < end - eps || (last && next <= end + eps)) {
      auto p = a + d * std::clamp((next - start) / len, 0., 1.);
      p.x -= std::sin(angle) * lateral;
      p.y += std::cos(angle) * lateral;
      out.push_back({p, angle, uint32_t(out.size())});
      if (out.size() >= cap)
        return;
      next += step;
    }
    start = end;
  }
}
inline Result fromPlacements(const std::vector<Placement> &points,
                             const Config &c, bool align, double rotation) {
  Result result;
  std::vector<double> cdf;
  double sum = 0;
  for (auto w : c.weights)
    cdf.push_back(sum += w);
  if (!(sum > 0))
    return result;
  result.items.reserve(std::min<size_t>(points.size(), c.limit));
  for (auto &p : points) {
    if (result.items.size() >= c.limit) {
      result.capped = true;
      break;
    }
    auto k = (uint64_t(c.seed) << 32) | p.id;
    double v = std::min(random01(k ^ 0xb420d325a60b5f99ULL) * sum,
                        std::nextafter(sum, 0.));
    auto model = std::upper_bound(cdf.begin(), cdf.end(), v) - cdf.begin();
    auto pos = p.position;
    result.items.push_back(
        {float(pos.x), float(pos.y), float(pos.z),
         float(rotation + (align ? p.yaw : random01(k) * 6.283185307179586)),
         float(c.lo + (c.hi - c.lo) * random01(k ^ 0x15f031bf6cc935e2ULL)),
         uint32_t(model)});
  }
  return result;
}
struct Mask {
  unsigned width = 0, height = 0;
  std::vector<unsigned char> pixels;
  double sample(double u, double v) const {
    if (!width || !height || pixels.size() != size_t(width) * height)
      return 0;
    auto x = std::min(unsigned(std::clamp(u, 0., 1.) * width), width - 1);
    auto y = std::min(unsigned(std::clamp(1 - v, 0., 1.) * height), height - 1);
    return pixels[size_t(y) * width + x] / 255.;
  }
};
inline void maskXY(Result &data, const std::vector<Triangle> &tris,
                   const Mask &mask, uint32_t seed, bool invert,
                   double threshold, double tiles, double angle, double ox=0, double oy=0) {
  if (mask.pixels.empty() || tris.empty()) {
    data.items.clear();
    return;
  }
  auto lo = tris.front().a, hi = lo;
  for (auto &t : tris)
    for (auto p : {t.a, t.b, t.c}) {
      lo.x = std::min(lo.x, p.x);
      lo.y = std::min(lo.y, p.y);
      hi.x = std::max(hi.x, p.x);
      hi.y = std::max(hi.y, p.y);
    }
  double dx = hi.x - lo.x, dy = hi.y - lo.y;
  if (dx <= 0 || dy <= 0) {
    data.items.clear();
    return;
  }
  auto wrap = [](double v) { return v >= 0 && v <= 1 ? v : v - std::floor(v); };
  double cs = std::cos(angle), sn = std::sin(angle);
  size_t n = 0;
  for (size_t i = 0; i < data.items.size(); i++) {
    auto p = data.items[i];
    double u = (p.x - lo.x) / dx - .5 - ox, v = (p.y - lo.y) / dy - .5 - oy;
    auto gray = mask.sample(wrap(((u * cs + v * sn) + .5) * tiles),
                            wrap(((v * cs - u * sn) + .5) * tiles));
    if (invert)
      gray = 1 - gray;
    if (gray >= threshold &&
        random01((uint64_t(seed) << 32) + i * 8 + 7) < gray)
      data.items[n++] = p;
  }
  data.items.resize(n);
}
} // namespace flf
