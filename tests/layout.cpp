#include "layout.hpp"
#include <iostream>
using namespace flf;
void check(bool b) {
  if (!b)
    throw std::runtime_error("layout failed");
}
int main() {
  Config c;
  Layout l;
  l.pattern = 1;
  std::vector<Triangle> t{{{0, 0, 0}, {10, 0, 0}, {10, 10, 10}},
                          {{0, 0, 0}, {10, 10, 10}, {0, 10, 10}}};
  auto r = lattice(t, c, l);
  check(r.items.size() == 100);
  for (auto p : r.items)
    check(p.y == p.z);
  l.maxSlope = 30;
  check(lattice(t, c, l).items.empty());
  l.maxSlope = 90;
  l.elevation = true;
  l.low = 3;
  l.high = 6;
  auto a = r;
  filterLayout(a, c, l);
  check(a.items.size() == 30);
  l.elevation = false;
  l.include = {{{0, 0, 0}, {5, 0, 0}, {5, 10, 0}, {0, 10, 0}}};
  l.exclude = {{{1, 0, 0}, {3, 0, 0}, {3, 10, 0}, {1, 10, 0}}};
  a = r;
  filterLayout(a, c, l);
  check(a.items.size() == 30);
  l = {};
  l.insideOnly = true;
  parsePaint(l, L"500 500 1100 500 500 -100 ");
  a = r;
  filterLayout(a, c, l);
  check(a.items.size() == 2);
  l = {};
  l.pattern = 2;
  l.jitter = .6;
  l.dy = 2;
  auto b = lattice(t, c, l);
  check(b.items.size() == 50 && b.items == lattice(t, c, l).items);
  l.pattern = 3;
  check(lattice(t, c, l).items != b.items);
  l.pattern = 1;
  l.jitter = 0;
  l.angle = 1.5707963267948966;
  check(lattice(t, c, l).items.size() == 50);
  l.mixed = true;
  l.patches[0] = 2;
  filterLayout(r, c, l);
  check(!r.items.empty() && r.items.size() < 100);
  l.dx = .001;
  l.dy = .001;
  check(lattice(t, c, l).capped);
  std::cout << "PASS lattice, jitter, terrain, splines, brush and clusters\n";
}
