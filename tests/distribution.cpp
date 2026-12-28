#include "distribution.hpp"
#include <iostream>
using namespace flf;
void check(bool ok) {
  if (!ok)
    throw std::runtime_error("distribution regression");
}
int main() {
  std::vector<Placement> path;
  appendPath(path, {{0, 0, 0}, {3, 0, 0}, {3, 0, 0}, {3, 3, 0}}, false, 2, 0, 0,
             100);
  check(path.size() == 4 && path[2].position.y == 1 && path[3].position.y == 3);
  Config cfg;
  cfg.weights = {0, 1, 3};
  auto r = fromPlacements(path, cfg, true, 0);
  check(r.items.size() == 4 && r.items[2].yaw > 1.57 && r.items[0].yaw == 0);
  auto old = r.items[3];
  path.erase(path.begin());
  check(fromPlacements(path, cfg, true, 0).items[2] == old);
  path.clear();
  appendPath(path, {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}}, true, 1, 0, 0,
             100);
  check(path.size() == 4);
  path.clear();
  appendPath(path, {{0, 0, 0}, {10, 0, 0}}, false, 2, 1, 3, 2);
  check(path.size() == 2 && path[0].position.x == 1 && path[0].position.y == 3);
  std::vector<Triangle> surface{{{0, 0, 0}, {10, 0, 0}, {0, 10, 0}}};
  cfg.density = 200;
  auto original = generate(surface, cfg);
  Mask mask{2, 1, {0, 255}};
  auto a = original, b = original;
  maskXY(a, surface, mask, 42, false, 0, 1, 0);
  maskXY(b, surface, mask, 42, true, 0, 1, 0);
  check(a.items.size() + b.items.size() == original.items.size() &&
        a.items.size() > 2000);
  for (auto p : a.items)
    check(p.x >= 5);
  for (auto p : b.items)
    check(p.x < 5);
  auto c = original;
  maskXY(c, surface, Mask{1, 1, {127}}, 42, false, .6, 1, 0);
  check(c.items.empty());
  std::cout
      << "PASS paths, closed seam, particle IDs, transforms and density mask\n";
}
