#include "plants.hpp"
#include <iostream>
using namespace flf;
void verify(bool ok) {
  if (!ok)
    throw std::runtime_error("plant test");
}
int main() {
  for (int type = 1; type <= 11; type++)
    for (unsigned seed = 0; seed < 16; seed++) {
      size_t count = 0;
      for (bool reduced : {false, true}) {
        auto m = type <= 8 ? grass(type, seed, reduced, 0, 0, 1, -1)
                           : tree(type, seed, reduced, 0);
        verify(!m.faces.empty() && (!reduced || m.faces.size() < count));
        count = m.faces.size();
        double z = 0;
        for (auto v : m.vertices) {
          verify(std::isfinite(v.x + v.y + v.z));
          z = std::max(z, v.z);
        }
        verify(z <= library[type].height + 1e-6 &&
               z > library[type].height * .6);
        for (auto f : m.faces) {
          auto a = m.vertices.at(f.a), b = m.vertices.at(f.b),
               c = m.vertices.at(f.c);
          auto n = cross(b - a, c - a);
          verify(f.id >= 0 && f.id <= 5 && std::hypot(n.x, n.y, n.z) > 0);
        }
      }
    }
  for (auto f : grass(1, 5, false, 0, 0, 1, 1).faces)
    verify(f.id == 2);
  Instance p{300, 400, 0, 0, 1, 0};
  verify(!distant(p, {}, .01, 5) && distant(p, {}, .01, 4) &&
         !distant(p, {}, 1, 0));
  std::cout
      << "PASS 11 plants x 16 seeds x 2 levels, dry override, metric LOD\n";
}
