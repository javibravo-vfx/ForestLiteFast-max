#include "gallery.hpp"
#include <map>
#include <set>
#include <iostream>
using namespace flf;
void check(bool ok) {
  if (!ok)
    throw std::runtime_error("grid preview regression");
}
int main() {
  Config c;
  Layout l;
  l.pattern = 1;
  std::vector<Triangle> land{{{0, 0, 0}, {10, 0, 0}, {10, 6, 0}},
                             {{0, 0, 0}, {10, 6, 0}, {0, 6, 0}}};
  GridFrame f;
  auto r = lattice(land, c, l, &f, true);
  check(r.items.size() == 60);
  auto original = r.items;
  for (unsigned cap : {15, 30, 60}) {
    auto ids = f.previewIndices(r.items, cap);
    check(ids.size() == cap);
    std::map<float, std::set<float>> rows;
    for (auto id : ids) {
      auto p = r.items.at(id);
      check(p.yaw == 0);
      rows[p.y].insert(p.x);
    }
    for (auto &row : rows)
      check(row.second == rows.begin()->second);
    std::cout << cap << ": " << rows.size() << " rows x "
              << rows.begin()->second.size() << "\n";
  }
  check(original == r.items);
  l.angle = .42;
  for (int pattern : {1, 2, 3}) {
    l.pattern = pattern;
    auto angled = lattice(land, c, l, &f, true);
    auto old = lattice(land, c, l);
    check(angled.items.size() == old.items.size());
    for (size_t i = 0; i < old.items.size(); i++) {
      auto expected = old.items[i];
      expected.yaw = float(l.angle);
      check(angled.items[i] == expected);
    }
    for (size_t n = 1; n <= old.items.size(); ++n) {
      auto indices = f.previewIndices(old.items, n);
      check(!indices.empty() && indices.size() <= n);
    }
  }
  l.angle = 0;
  l.pattern = 1;
  l.dx = .1;
  l.dy = .05;
  auto large = lattice(land, c, l, &f);
  Plot plot;
  plot.sample(large, true, &f);
  check(plot.count == 12000 && plot.dots.size() == 3000);
  std::map<float, int> rows;
  for (auto p : plot.dots)
    rows[p.y]++;
  for (auto row : rows)
    check(row.second == 50);
  check(rows.size() == 60);
  check(f.previewIndices({}, 1).empty());
  std::cout << "PASS reduced gallery, preview caps, rotation, render parity\n";
}
