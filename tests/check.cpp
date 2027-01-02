#include "filters.hpp"
#include "plants.hpp"
#include <chrono>
#include <iostream>
#include <string>
using namespace flf;
#define CHECK(x)                                                               \
  if (!(x))                                                                    \
  throw std::runtime_error("check failed, line " + std::to_string(__LINE__) +  \
                           ": " #x)
std::vector<Triangle> quad(double w, Vec o = {}) {
  return {{o, o + Vec{w, 0, 0}, o + Vec{w, w, 0}},
          {o, o + Vec{w, w, 0}, o + Vec{0, w, 0}}};
}
double closest(const Result &r) {
  double best = 1e30;
  for (size_t i = 0; i < r.items.size(); i++)
    for (size_t j = 0; j < i; j++)
      best = std::min(best,
                      length(r.items[i].position() - r.items[j].position()));
  return best;
}
void run() {
  // Area, weights, units, bounds, threads, cap.
  std::vector<Triangle> scene{{{0, 0, 0}, {100, 0, 0}, {0, 100, 0}},
                              {{0, 0, 1}, {300, 0, 1}, {0, 100, 1}},
                              {}};
  Config c;
  c.weights = {1, 0, 4};
  c.metersPerUnit = .01;
  c.density = 50000;
  auto a = generate(scene, c);
  CHECK(std::abs(a.area - 2) < 1e-9 && a.items.size() == 100000);
  int high = 0, b = 0;
  for (auto &i : a.items) {
    auto p = i.position();
    CHECK(i.model != 1 && i.model < 3 && p.x >= 0 && p.y >= 0);
    CHECK(p.x / (p.z ? 3 : 1) + p.y <= 100.001);
    CHECK(i.scale() > .7999 && i.scale() < 1.2001 && i.up().z > .99999);
    high += p.z == 1;
    b += i.model == 2;
  }
  CHECK(std::abs(high - 75000) < 800 && std::abs(b - 80000) < 800);
  c.threads = 1;
  CHECK(a.items == generate(scene, c).items);
  c.limit = 123;
  auto part = generate(scene, c);
  CHECK(part.capped && part.items.size() == 123 &&
        std::equal(part.items.begin(), part.items.end(), a.items.begin()));
  c.seed++;
  CHECK(generate(scene, c).items != part.items);
  CHECK(generate({}, c).items.empty() && generate({{}}, c).items.empty());
  c.weights = {0};
  CHECK(generate(scene, c).items.empty());

  // Spacing: holds everywhere, keeps old plants when density goes up, is the
  // same with any thread count, works in centimetres, reports a full surface.
  auto field = quad(100);
  c = Config{};
  c.density = .1;
  c.minDistance = 1.5;
  auto few = generate(field, c);
  CHECK(few.items.size() == 1000 && !few.crowded && closest(few) >= 1.4999);
  c.density = .2;
  auto more = generate(field, c);
  CHECK(more.items.size() > 1000 && closest(more) >= 1.4999);
  CHECK(std::equal(few.items.begin(), few.items.end(), more.items.begin()));
  c.threads = 1;
  CHECK(generate(field, c).items == more.items);
  c.density = 5;
  auto full = generate(field, c);
  CHECK(full.crowded && full.items.size() < full.wanted);
  auto cm = quad(10000);
  c.density = .1;
  c.metersPerUnit = .01;
  auto scaled = generate(cm, c);
  CHECK(scaled.items.size() == 1000 && closest(scaled) >= 149.99);

  // Slope: cliffs and undersides stay empty, and do not steal plants.
  auto cliff = field;
  cliff.push_back({{100, 0, 0}, {100, 100, 0}, {100, 100, 50}});
  for (auto t : quad(100, {0, 0, -5}))
    cliff.push_back({t.a, t.c, t.b}); // facing down
  c = Config{};
  c.density = 1;
  c.maxSlope = 60;
  auto flat = generate(cliff, c);
  CHECK(flat.items.size() == 10000 && flat.totalArea > 22000);
  for (auto &i : flat.items)
    CHECK(i.position().z == 0);
  c.maxSlope = 0;
  CHECK(generate(cliff, c).items.size() == 10000);

  // Orientation: align follows the surface, tilt stays inside its limit, and
  // every matrix is a right-handed rotation with uniform scale.
  std::vector<Triangle> ramp{{{0, 0, 0}, {10, 0, 10}, {0, 10, 0}}}; // 45 deg
  Vec n = unit({-1, 0, 1});
  c = Config{};
  c.density = 20;
  for (double align : {0., .5, 1.})
    for (double tilt : {0., 10.}) {
      c.align = align, c.tilt = tilt;
      Vec want = unit(Vec{0, 0, 1} * (1 - align) + n * align);
      for (auto &i : generate(ramp, c).items) {
        Vec x{i.m[0], i.m[1], i.m[2]}, y{i.m[3], i.m[4], i.m[5]},
            z{i.m[6], i.m[7], i.m[8]};
        double s = i.scale();
        CHECK(std::abs(dot(x, y)) < 1e-5 && std::abs(dot(x, z)) < 1e-5);
        CHECK(std::abs(length(y) - s) < 1e-5 && std::abs(length(z) - s) < 1e-5);
        CHECK(length(cross(x, y) * (1 / s) - z) < 1e-5);
        CHECK(std::acos(std::min(1., dot(i.up(), want))) * 180 / pi <=
              tilt + .05);
      }
    }
  c = Config{};
  c.rotation = 0;
  c.density = 1;
  for (auto &i : generate(field, c).items)
    CHECK(std::abs(i.m[1]) < 1e-6 && i.m[0] > 0);

  // Patterns: exact counts, regular steps, top surface only, any unit.
  c = Config{};
  Pattern g{patGrid, 2, 4, 0, 0};
  auto grid = generate(field, c, g);
  CHECK(grid.items.size() == 50 * 25 && closest(grid) > 1.999);
  auto roof = field;
  for (auto t : quad(50, {0, 0, 9}))
    roof.push_back(t);
  int onRoof = 0;
  for (auto &i : generate(roof, c, g).items)
    onRoof += i.position().z > 8;
  CHECK(generate(roof, c, g).items.size() == 1250 && onRoof == 25 * 12 + 25);
  c.metersPerUnit = .01;
  CHECK(generate(quad(10000), c, g).items.size() == 1250);
  c.metersPerUnit = 1;
  c.rotation = 0;
  g.angle = 30;
  for (auto &i : generate(field, c, g).items)
    CHECK(std::abs(std::atan2(i.m[1], i.m[0]) * 180 / pi - 30) < .01);
  g = {patStaggered, 2, 2 * .8660254, 0, 0}; // hexagonal: all neighbours equal
  CHECK(closest(generate(field, c, g)) > 1.999);
  g.dx = g.dy = .002;
  CHECK(generate(field, c, g).tooFine);

  // Filters remove plants but never move the ones that stay.
  c = Config{};
  c.density = 1, c.minDistance = .4;
  auto base = generate(field, c);
  auto subset = [&](const Result &r) {
    size_t j = 0;
    for (auto &i : r.items) {
      while (j < base.items.size() && !(base.items[j] == i))
        j++;
      if (j == base.items.size())
        return false;
    }
    return true;
  };
  Loop outer{{10, 10}, {60, 10}, {60, 60}, {10, 60}},
      hole{{20, 20}, {50, 20}, {50, 50}, {20, 50}};
  Filters f;
  f.include = {outer, hole}, f.useInclude = true;
  auto ring = generate(field, c, {}, f);
  CHECK(subset(ring) && std::abs(double(ring.items.size()) - 1600) < 160);
  for (auto &i : ring.items)
    CHECK(inside({outer}, i.m[9], i.m[10]) && !inside({hole}, i.m[9], i.m[10]));
  f = Filters{};
  f.exclude = {outer};
  CHECK(std::abs(double(generate(field, c, {}, f).items.size()) - 7500) < 200);
  f = Filters{};
  f.paintedOnly = true;
  CHECK(generate(field, c, {}, f).items.empty());
  f.paint(parsePaint(L"50000 50000 10000 50000 50000 -5000 "));
  auto painted = generate(field, c, {}, f);
  CHECK(painted.items.size() > 180 && painted.items.size() < 290);
  for (auto &i : painted.items) {
    double d = std::hypot(i.m[9] - 50, i.m[10] - 50);
    CHECK(d > 4.999 && d < 10.001);
  }
  for (int kind = fNoise; kind <= fClumps; kind++) {
    f = Filters{};
    f.kind = kind;
    auto r = generate(field, c, {}, f);
    CHECK(subset(r) && r.items.size() > 1000 && r.items.size() < 9000);
  }
  f = Filters{};
  f.useMask = true;
  f.maskHigh = {100, 100, 0};
  CHECK(generate(field, c, {}, f).items.empty()); // missing image
  f.mask = {2, 2, {255, 0, 0, 0}};                // white top left
  for (auto &i : generate(field, c, {}, f).items)
    CHECK(i.m[9] <= 50 && i.m[10] >= 50);
  f.invert = true;
  CHECK(std::abs(double(generate(field, c, {}, f).items.size()) - 7500) < 200);

  // Guides.
  std::vector<Guide> path;
  alongPath(path, {{0, 0, 0}, {10, 0, 0}, {10, 10, 0}}, false, 2, 1, 1000);
  CHECK(path.size() == 11 && std::abs(path[0].position.y - 1) < 1e-9 &&
        std::abs(path[10].position.x - 9) < 1e-9);
  c.rotation = 0;
  CHECK(generateGuided(path, c).items.size() == 11);

  // Built-in plants: sound meshes of the right height.
  for (int kind = 1; kind <= speciesCount; kind++)
    for (bool reduced : {false, true}) {
      auto p = grow(kind, 1, reduced);
      double top = 0;
      for (auto v : p.vertices)
        top = std::max(top, v.z);
      CHECK(top > library[kind].height * .7 && top < library[kind].height * 1.01);
      for (auto t : p.faces)
        CHECK(std::max({t.a, t.b, t.c}) < int(p.vertices.size()) &&
              std::min({t.a, t.b, t.c}) >= 0 && t.id < plantMaterials);
      CHECK(!reduced || p.faces.size() * 2 < grow(kind, 1, false).faces.size());
    }
  std::cout << "PASS scatter, spacing, slope, patterns, filters, guides, plants\n";
}
int main() {
  try {
    run();
  } catch (std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
  auto field = quad(1000);
  for (int d : {10000, 100000, 1000000})
    for (double gap : {0., .5}) {
      Config c;
      c.density = d / 1e6;
      c.minDistance = gap;
      std::vector<double> times;
      size_t n = 0;
      for (int j = 0; j < 5; j++) {
        auto t = std::chrono::steady_clock::now();
        n = generate(field, c).items.size();
        times.push_back(std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - t)
                            .count());
      }
      std::sort(times.begin(), times.end());
      std::cout << n << " plants, spacing " << gap << " m: " << times[2]
                << " ms\n";
    }
}
