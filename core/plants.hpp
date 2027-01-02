#pragma once
#include "forest.hpp"
namespace flf {
struct Species {
  const char *name = "";
  double height, width, bend, dry, density;
};
inline constexpr Species library[] = {{},
                                     {"Golf", .014, .0018, .12, .01, 330},
                                     {"Lawn", .055, .003, .25, .04, 155},
                                     {"Park", .12, .004, .35, .09, 90},
                                     {"Wild", .33, .006, .49, .18, 45},
                                     {"Meadow", .73, .008, .4, .25, 23},
                                     {"Dry", .48, .005, .63, .89, 33},
                                     {"Roadside", .39, .006, .57, .43, 42},
                                     {"Wetland", 1.05, .013, .20, .08, 17},
                                     {"Pine", 15, .40, 0, 0, .028},
                                     {"Oak", 12, .61, 0, 0, .018},
                                     {"Birch", 14, .27, 0, 0, .05}};
inline constexpr int speciesCount = 11, plantMaterials = 6;
inline bool isTree(int species) { return species >= 9; }
struct Tri {
  int a, b, c, id;
};
struct Plant {
  std::vector<Vec> vertices;
  std::vector<Tri> faces;
  int add(Vec v) {
    vertices.push_back(v);
    return int(vertices.size() - 1);
  }
  void face(int a, int b, int c, int id) { faces.push_back({a, b, c, id}); }
  void strip(int a, int b, int c, int d, int id) {
    face(a, b, c, id);
    face(c, b, d, id);
  }
};
inline Vec radial(double a) { return {std::cos(a), std::sin(a), 0}; }
inline Vec norm(Vec a) { return a * (1 / std::hypot(a.x, a.y, a.z)); }
inline constexpr double tau = 6.283185307179586;
inline void stem(Plant &m, Vec a, Vec b, double r, double tip, int sides,
                 int id) {
  Vec axis = norm(b - a),
      u = norm(
          cross(axis, std::abs(axis.z) > .9 ? Vec{1, 0, 0} : Vec{0, 0, 1})),
      v = cross(axis, u);
  int start = int(m.vertices.size());
  for (int j = 0; j < sides; j++) {
    double angle = tau * j / sides;
    auto dir = u * std::cos(angle) + v * std::sin(angle);
    m.add(a + dir * r);
    m.add(b + dir * tip);
  }
  for (int j = 0; j < sides; j++) {
    int k = start + j * 2, l = start + ((j + 1) % sides) * 2;
    m.strip(k, l, k + 1, l + 1, id);
  }
}
inline Plant grass(int type, uint32_t seed, bool reduced, double height,
                   double width, double curve, double dryness) {
  auto spec = library[type];
  Plant m;
  double h = height > 0 ? height : spec.height,
         w = width > 0 ? width : spec.width;
  int count = reduced ? 10 : 32, segments = reduced ? 1 : 3;
  for (int i = 0; i < count; i++) {
    auto u = [&](int j) {
      return random01((uint64_t(seed) << 32) + i * 16 + j);
    };
    double a = u(0) * tau;
    Vec root = radial(a) * (std::sqrt(u(1)) * .73 / std::sqrt(spec.density));
    Vec dir = radial(a + 2.6 * (u(2) - .5)), side = radial(tau * u(3));
    double length = h * (.55 + .45 * u(4)),
           bend = spec.bend * curve * (.3 + u(5));
    int id =
        u(6) < (dryness < 0 ? spec.dry : dryness) ? 2 : (u(7) < .4 ? 1 : 0);
    int start = int(m.vertices.size());
    for (int j = 0; j <= segments; j++) {
      double t = double(j) / segments;
      auto p = root + dir * (length * bend * t * t) + Vec{0, 0, length * t};
      if (j == segments) {
        m.face(start - 2, start - 1, m.add(p), id);
        break;
      }
      auto offset = side * (w * (reduced ? 1.35 : .5) * (1 - .7 * t));
      m.add(p - offset);
      m.add(p + offset);
      if (j)
        m.strip(start - 2, start - 1, start, start + 1, id);
      start += 2;
    }
  }
  return m;
}
inline Plant tree(int type, uint32_t seed, bool reduced, double height) {
  Plant m;
  bool pine = type == 9, birch = type == 11;
  double H = height > 0 ? height : library[type].height;
  double R = library[type].width * .5 * H / library[type].height;
  int bark = birch ? 5 : 3;
  stem(m, {0, 0, 0}, {0, 0, H * .96}, R, R * .05, reduced ? 5 : 10, bark);
  int branches = pine ? 48 : 24;
  for (int i = 0; i < branches; i++) {
    auto u = [&](int j) {
      return random01((uint64_t(seed) << 32) + i * 4096 + j);
    };
    double f = double(i) / branches, z = .23 + .70 * f;
    double a = i * 2.399963 + u(0) * .55;
    double span = (pine ? .21 * (1 - f) + .016
                        : (birch ? .135 : .34) * std::sqrt(1 - f * f)) *
                  (.72 + .28 * u(1));
    Vec root{0, 0, H * z},
        end = root + radial(a) * (H * span) +
              Vec{0, 0, H * (pine ? .025 : (1 - z) * (.36 + .52 * u(2)))};
    stem(m, root, end, R * .31 * (1 - .65 * f), R * .025, reduced ? 3 : 5, bark);
    for (int j = 0; j < 6; j++) {
      double t = .24 + .12 * j;
      auto origin = root + (end - root) * t;
      auto tip =
          origin +
          radial(a + (j % 2 ? 1 : -1) * (.6 + u(8 + j))) * (H * span * .33) +
          Vec{0, 0, H * (pine ? .027 : .045) * (1 - f * .6)};
      if (!reduced)
        stem(m, origin, tip, R * .06, R * .01, 3, bark);
      for (int k = 0; k < (reduced ? 3 : 14); k++) {
        int ix = 64 + j * 128 + k * 6;
        auto p = origin + (tip - origin) * u(ix);
        double ang = tau * u(ix + 1);
        double l = H *
                   (pine    ? .029
                    : birch ? .035
                            : .058) *
                   (.45 + .55 * u(ix + 2)) * (reduced ? 1.75 : 1);
        auto d = radial(ang) * l + Vec{0, 0, l * (u(ix + 3) - .45)};
        auto w = radial(ang + tau / 4) * (l * (pine ? .22 : .38));
        int b = m.add(p);
        m.add(p + d * .46 - w);
        m.add(p + d * .46 + w);
        m.add(p + d);
        m.strip(b, b + 1, b + 2, b + 3, u(ix + 4) < .3 ? 1 : 4);
      }
    }
  }
  double top = 0;
  for (auto v : m.vertices)
    top = std::max(top, v.z);
  for (auto &v : m.vertices)
    v = v * (H / top);
  return m;
}
// Two variants per species; reduced = fewer faces for far plants.
struct Blades {
  double width = 0; // metres, 0 = automatic
  double bend = 1;
  double dry = -1; // 0..1, negative = automatic
};
inline Plant grow(int species, int variant, bool reduced, const Blades &b = {}) {
  uint32_t seed = 42 + 7919 * variant + species * 12347;
  return isTree(species) ? tree(species, seed, reduced, 0)
                         : grass(species, seed, reduced, 0, b.width, b.bend, b.dry);
}
// Ready mixes: two plants, 3 to 1, with a density and patches that suit them.
struct Mix {
  const char *name, *about;
  int plants[2];
  double heights[2]; // metres
  double density, spacing, patch, dry;
};
inline constexpr Mix mixes[] = {
    {"Forest", "Pine and oak", {9, 10}, {16, 9}, .055, 2.4, 19, -1},
    {"Jungle", "Oak and birch, dense", {10, 11}, {24, 12}, .19, 1.25, 11, -1},
    {"Arid", "Dry grass in patches", {6, 7}, {.52, .28}, 18, .12, 8, .84},
};
} // namespace flf
