#include "biomes.hpp"
#include "render_plan.hpp"
#include <iostream>
using namespace flf;
void require(bool b) {
  if (!b)
    throw std::runtime_error("mix regression");
}
int main() {
  std::vector<Triangle> land{{{0, 0, 0}, {100, 0, 0}, {0, 100, 0}}};
  Config cfg;
  cfg.density = 10;
  cfg.weights = {3, 3, 0, 0, 1, 1, 0, 0, 1, 1};
  auto base = generate(land, cfg);
  auto cloud = populate(land, cfg, 0, 0, 0, 0, 5, .8);
  auto spaced = populate(land, cfg, 0, 0, 0, 1, 5, .8);
  require(base.items.size() > cloud.items.size() &&
          cloud.items.size() > spaced.items.size());
  require(spaced.items == populate(land, cfg, 0, 0, 0, 1, 5, .8).items);
  int counts[10] = {};
  for (auto p : base.items)
    ++counts[p.model];
  require(counts[0] + counts[1] > 29000 && counts[0] + counts[1] < 31000 &&
          counts[8] > 4500 && counts[9] > 4500);
  for (size_t i = 0; i < spaced.items.size(); ++i)
    for (size_t j = 0; j < i; ++j) {
      auto a = spaced.items[i], b = spaced.items[j];
      require(std::hypot(a.x - b.x, a.y - b.y) >= .99999);
    }
  std::array<Size, 10> sizes{};
  for (auto &s : sizes)
    s = {20, 10};
  sizes[2] = sizes[6] = {4, 2};
  std::vector<Instance> mix;
  for (unsigned k : {0, 4, 8, 9})
    mix.push_back({0, 0, 0, 0, 1, k});
  require(planMesh(mix, sizes, true, 48).models ==
          std::vector<uint32_t>({2, 6, 8, 9}));
  std::cout << "PASS mixture, clustering, spacing, LOD and external models\n";
}
