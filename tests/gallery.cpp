#include "gallery.hpp"
#include <iostream>
using namespace flf;
void check(bool ok) {
  if (!ok)
    throw std::runtime_error("gallery test");
}
int main(int argc, char **) {
  for (int i = 0; i < 6; i++) {
    auto p = thumbnail(i);
    check(p.count > 0 && p.count < 200 && p.dots == thumbnail(i).dots);
    p.project(100, 60, [&](int x, int y, unsigned slot) {
      check(x >= 0 && x <= 100 && y >= 0 && y <= 60 && slot == 0);
      if (argc > 1)
        std::cout << i << " " << x << " " << y << "\n";
    });
  }
  Plot p;
  p.include(-20, -20);
  p.include(20, 20);
  Result r;
  r.items.resize(1000000, Instance{0, 0, 0, 0, 1, 8});
  p.sample(r, true);
  check(p.count == 1000000 && p.dots.size() == 3000);
  p.project(200, 100, [](int x, int y, unsigned slot) {
    check(x == 100 && y == 50 && slot == 2);
  });
  if (argc == 1)
    std::cout << "PASS gallery, projection, slot identity and sample bound\n";
}
