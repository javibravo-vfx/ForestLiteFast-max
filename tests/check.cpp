#include "forest.hpp"
#include <chrono>
#include <iostream>
using namespace flf;
void check(bool yes) {
  if (!yes)
    throw std::runtime_error("check failed");
}
int main() {
  std::vector<Triangle> scene{{{0, 0, 0}, {100, 0, 0}, {0, 100, 0}},
                              {{0, 0, 1}, {300, 0, 1}, {0, 100, 1}},
                              {}};
  Config c;
  c.weights = {1, 0, 4};
  c.metersPerUnit = .01;
  c.density = 50000;
  auto a = generate(scene, c);
  check(a.area == 2 && a.items.size() == 100000);
  int high = 0, b = 0;
  for (auto p : a.items) {
    check(p.model != 1 && p.model < 3 && p.x >= 0 && p.y >= 0 &&
          p.x / (p.z ? 3 : 1) + p.y <= 100.001 && p.scale >= .8f &&
          p.scale <= 1.2f);
    high += p.z == 1;
    b += p.model == 2;
  }
  check(abs(high - 75000) < 800 && abs(b - 80000) < 800);
  c.threads = 1;
  check(a.items == generate(scene, c).items);
  c.limit = 123;
  auto partial = generate(scene, c);
  check(
      partial.capped && partial.items.size() == 123 &&
      std::equal(partial.items.begin(), partial.items.end(), a.items.begin()));
  c.seed++;
  check(generate(scene, c).items != partial.items);
  check(generate({}, c).items.empty());
  check(generate({{}}, c).items.empty());
  c.weights = {0};
  check(generate(scene, c).items.empty());
  std::cout << "PASS area, weights, bounds, seed, cap, thread parity, empty "
               "and degenerate inputs\n";
  scene.clear();
  for (int x = 0; x < 100; x++)
    for (int y = 0; y < 100; y++) {
      Vec p{double(x), double(y), 0}, u{1, 0, 0}, v{0, 1, 0};
      scene.push_back({p, p + u, p + v});
      scene.push_back({p + u, p + u + v, p + v});
    }
  c = Config{};
  c.weights = {3, 2, 1};
  for (int d : {1, 10, 100}) {
    c.density = d;
    std::vector<double> times;
    for (int j = 0; j < 11; j++) {
      auto t = std::chrono::steady_clock::now();
      auto out = generate(scene, c);
      times.push_back(std::chrono::duration<double, std::milli>(
                          std::chrono::steady_clock::now() - t)
                          .count());
      check(out.items.size() == size_t(d * 10000));
    }
    std::sort(times.begin(), times.end());
    std::cout << d * 10000 << " instances: " << times[5] << " ms median, "
              << sizeof(Instance) * d * 10000 << " bytes payload\n";
  }
}
