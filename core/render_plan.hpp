#pragma once
#include "forest.hpp"
#include <array>

namespace flf {
// Cost in max(vertices, faces), so neither Max buffer can exceed the budget.
// Only used by renderers that explicitly request a single combined mesh.
struct RenderPlan {
  size_t vertices = 0, faces = 0;
  std::vector<uint32_t> models;
};
struct Size {
  size_t vertices, faces;
  size_t cost() const { return std::max(vertices, faces); }
};
template <size_t N>
inline RenderPlan planMesh(const std::vector<Instance> &items,
                           const std::array<Size, N> &sizes, bool plants,
                           size_t budget = 8000000) {
  RenderPlan plan;
  plan.models.reserve(items.size());
  size_t left = budget;
  // Reserve enough for all stems first. Candidate order is seeded, not spatial.
  for (const auto &item : items) {
    auto m = item.model;
    if (plants && ((m < 8 && m % 4 < 2) || (m >= 10 && (m-10)%4 < 2)) && m + 2 < N && sizes[m + 2].faces &&
        sizes[m + 2].cost() < sizes[m].cost())
      m += 2;
    auto cost = sizes[m].cost();
    if (cost > left)
      break;
    left -= cost;
    plan.models.push_back(m);
  }
  // Restore requested detail where it fits. Never promote camera-reduced LODs.
  for (size_t i = 0; i < plan.models.size(); ++i) {
    auto &m = plan.models[i];
    auto requested = items[i].model;
    size_t extra = sizes[requested].cost() - sizes[m].cost();
    if (extra <= left) {
      m = requested;
      left -= extra;
    }
    plan.vertices += sizes[m].vertices;
    plan.faces += sizes[m].faces;
  }
  return plan;
}
} // namespace flf

