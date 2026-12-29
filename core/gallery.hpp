#pragma once
#include "layout.hpp"
#include "maps.hpp"
namespace flf {
struct Recipe {
  int pattern;
  float stepX, stepY, jitter, clusters, patch, gap;
  int field=0;
};
inline constexpr Recipe recipes[] = {
    {1, 1, 1, 0, 0, 5, 0},     {2, 3, 5, 0, 0, 5, 0},   {3, 1, 1, 0, 0, 5, 0},
    {0, 1, 1, 0, 78, 1.6f, 0}, {0, 1, 1, 0, 60, 14, 2}, {0, 1, 1, 0, 0, 5, 0},
    {3, 1, .8660254f, 0, 0, 5, 0},
    {0,1,1,0,0,3,0,1}, {0,1,1,0,0,3,0,2}, {0,1,1,0,0,3,0,3},
    {0,1,1,0,0,3,0,4}, {0,1,1,0,0,3,0,5}};
struct Plot {
  double left = 0, bottom = 0, width = 0, height = 0;
  size_t count = 0;
  std::vector<Instance> dots;
  bool mixed = false;
  bool bounded = false;
  void include(double x, double y) {
    if (!std::isfinite(x) || !std::isfinite(y))
      return;
    if (!bounded) {
      left = x;
      bottom = y;
      bounded = true;
      return;
    }
    double right = std::max(left + width, x),
           top = std::max(bottom + height, y);
    left = std::min(left, x);
    bottom = std::min(bottom, y);
    width = right - left;
    height = top - bottom;
  }
  void sample(const Result &result, bool plants,
              const GridFrame *frame = nullptr) {
    mixed = plants;
    count = result.items.size();
    size_t n = std::min<size_t>(count, 3000);
    dots.reserve(n);
    bool fit = !bounded;
    if (frame && frame->active() && n < count) {
      for (auto id : frame->previewIndices(result.items, n)) {
        auto p = result.items[id];
        if (fit)
          include(p.x, p.y);
        dots.push_back(p);
      }
      return;
    }
    for (size_t i = 0; i < n; i++) {
      auto p = result.items[i * count / n];
      if (fit)
        include(p.x, p.y);
      dots.push_back(p);
    }
  }
  template <class Draw> void project(int w, int h, Draw draw) const {
    double scale =
        std::min(width > 0 ? w / width : 1e30, height > 0 ? h / height : 1e30);
    for (auto &p : dots) {
      int x = int(std::round(.5 * w + (p.x - left - width * .5) * scale));
      int y = int(std::round(.5 * h - (p.y - bottom - height * .5) * scale));
      unsigned slot =
          sourceSlot(p.model,mixed);
      draw(x, y, slot);
    }
  }
};
inline Plot thumbnail(int index) {
  auto r = recipes[index];
  double w = index == 1 ? 30 : index == 4 ? 30 : 10;
  double h = index == 1 ? 25 : index == 4 ? 18 : 6;
  std::vector<Triangle> field{{{0, 0, 0}, {w, 0, 0}, {w, h, 0}},
                              {{0, 0, 0}, {w, h, 0}, {0, h, 0}}};
  Layout l;
  l.pattern = r.pattern;
  l.dx = r.stepX;
  l.dy = r.stepY;
  l.jitter = r.jitter * .01;
  Config c;
  c.seed = 64;
  c.density = r.field ? 5 : index == 3 ? 2.4 : index == 4 ? .45 : .85;
  Result result =
      r.pattern ? lattice(field, c, l)
                : populate(field, c, 0, 0, 0, r.gap, r.patch, r.clusters * .01);
  Field{r.field,r.patch}.apply(result,c);
  Plot plot;
  plot.include(0, 0);
  plot.include(w, h);
  plot.sample(result, true);
  return plot;
}
} // namespace flf
