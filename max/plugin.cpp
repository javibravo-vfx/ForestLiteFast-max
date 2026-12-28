#include <max.h>
#include "biomes.hpp"
#include <iparamb2.h>
#include <memory>
#include <simpobj.h>
#include <triobj.h>
#include <units.h>
namespace {
HINSTANCE module;
const Class_ID cid(0x683b973a, 0x335fb087);
constexpr auto title = L"Forest Lite Fast";
class Descriptor final : public ClassDesc2 {
public:
  int IsPublic() override { return TRUE; }
  void *Create(BOOL) override;
  const MCHAR *ClassName() override { return title; }
  const MCHAR *NonLocalizedClassName() override { return title; }
  SClass_ID SuperClassID() override { return GEOMOBJECT_CLASS_ID; }
  Class_ID ClassID() override { return cid; }
  const MCHAR *Category() override { return L"Lite Fast"; }
  const MCHAR *InternalName() override { return L"ForestLiteFast"; }
  HINSTANCE HInstance() override { return module; }
} desc;
enum Params {
  ground,
  srcA,
  srcB,
  density,
  seed,
  minScale,
  maxScale,
  weightA,
  weightB,
  preview, biomeMode
};
ParamBlockDesc2
    pb(0, L"settings", 1, &desc, P_AUTO_CONSTRUCT | P_AUTO_UI, 0, 100, 1, 0, 0,
       nullptr, ground, L"terrain", TYPE_INODE, 0, 2, p_ui, TYPE_PICKNODEBUTTON,
       101, p_end, srcA, L"modelA", TYPE_INODE, 0, 3, p_ui, TYPE_PICKNODEBUTTON,
       102, p_end, srcB, L"modelB", TYPE_INODE, 0, 4, p_ui, TYPE_PICKNODEBUTTON,
       103, p_end, density, L"density", TYPE_FLOAT, 0, 5, p_default, 1.0f,
       p_range, 0.f, 100000.f, p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, 110, 111,
       .1f, p_end, seed, L"seed", TYPE_INT, 0, 6, p_default, 42, p_range, 0,
       100000000, p_ui, TYPE_SPINNER, EDITTYPE_INT, 112, 113, 1.f, p_end,
       minScale, L"minScale", TYPE_FLOAT, 0, 7, p_default, .8f, p_range, .001f,
       100.f, p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, 114, 115, .01f, p_end,
       maxScale, L"maxScale", TYPE_FLOAT, 0, 8, p_default, 1.2f, p_range, .001f,
       100.f, p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, 116, 117, .01f, p_end,
       weightA, L"weightA", TYPE_FLOAT, 0, 9, p_default, 1.f, p_range, 0.f,
       1000.f, p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, 118, 119, .1f, p_end,
       weightB, L"weightB", TYPE_FLOAT, 0, 10, p_default, 1.f, p_range, 0.f,
       1000.f, p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, 120, 121, .1f, p_end,
       preview, L"previewPercent", TYPE_INT, 0, 11, p_default, 10, p_range, 1,
       100, p_ui, TYPE_SPINNER, EDITTYPE_INT, 122, 123, 1.f, p_end,
       biomeMode, L"biome", TYPE_INT, 0, 12, p_default, 0, p_range, 0, 3,
       p_ui, TYPE_RADIO, 4, 130, 131, 132, 133, p_end, p_end);
class Place : public CreateMouseCallBack {
public:
  int proc(ViewExp *, int msg, int point, int, IPoint2, Matrix3 &tm) override {
    if (msg == MOUSE_ABORT)
      return CREATE_ABORT;
    tm.IdentityMatrix();
    return msg == MOUSE_POINT && point == 0 ? CREATE_STOP : CREATE_CONTINUE;
  }
} place;
// Copy evaluated geometry before launching the independent CPU sampler.
bool snapshot(INode *node, TimeValue t, Mesh &dest) {
  if (!node)
    return false;
  Object *o = node->EvalWorldState(t).obj;
  if (!o || !o->CanConvertToType(triObjectClassID))
    return false;
  auto *tri = static_cast<TriObject *>(o->ConvertToType(t, triObjectClassID));
  if (!tri)
    return false;
  struct Release {
    Object *obj;
    ~Release() {
      if (obj)
        obj->DeleteThis();
    }
  } guard{tri == o ? nullptr : tri};
  dest = tri->GetMesh();
  return dest.getNumFaces() > 0;
}
Matrix3 transform(const flf::Instance &p) {
  Matrix3 m(TRUE);
  m.RotateZ(p.yaw);
  m.Scale(Point3(p.scale, p.scale, p.scale));
  m.SetTrans(Point3(p.x, p.y, p.z));
  return m;
}
class Forest final : public SimpleObject2 {
  Mesh models[2], empty;
  flf::Result data;

public:
  Forest() { desc.MakeAutoParamBlocks(this); }
  void DeleteThis() override { delete this; }
  Class_ID ClassID() override { return cid; }
  void GetClassName(MSTR &s, bool) const override { s = title; }
  const MCHAR *GetObjectName(bool) const override { return title; }
  CreateMouseCallBack *GetCreateMouseCallBack() override { return &place; }
  RefTargetHandle Clone(RemapDir &remap) override {
    auto *obj = new Forest;
    obj->ReplaceReference(0, remap.CloneRef(pblock2));
    BaseClone(this, obj, remap);
    return obj;
  }
  void BeginEditParams(IObjParam *ip, ULONG f, Animatable *prev) override {
    SimpleObject2::BeginEditParams(ip, f, prev);
    desc.BeginEditParams(ip, this, f, prev);
  }
  void EndEditParams(IObjParam *ip, ULONG f, Animatable *next) override {
    desc.EndEditParams(ip, this, f, next);
    SimpleObject2::EndEditParams(ip, f, next);
  }
  void BuildMesh(TimeValue t) override {
    ivalid.SetInstant(t);
    data = {};
    mesh.FreeAll();
    try {
      auto *node = pblock2->GetINode(ground, t);
      Mesh surface;
      flf::Config cfg;
      cfg.metersPerUnit = GetSystemUnitScale(UNITS_METERS);
      cfg.density = pblock2->GetFloat(density, t);
      cfg.seed = pblock2->GetInt(seed, t);
      cfg.lo = pblock2->GetFloat(minScale, t);
      cfg.hi = pblock2->GetFloat(maxScale, t);
      if (cfg.lo > cfg.hi)
        std::swap(cfg.lo, cfg.hi);
      if (snapshot(node, t, surface)) {
        cfg.weights.clear();
        for (int j = 0; j < 2; j++) {
          models[j].FreeAll();
          bool ok =
              snapshot(pblock2->GetINode(j ? srcB : srcA, t), t, models[j]);
          cfg.weights.push_back(ok ? pblock2->GetFloat(j ? weightB : weightA, t)
                                   : 0.);
        }
        auto tm = node->GetObjectTM(t);
        auto v = [&](int i) {
          auto p = surface.verts[i] * tm;
          return flf::Vec{p.x, p.y, p.z};
        };
        std::vector<flf::Triangle> tris;
        tris.reserve(surface.getNumFaces());
        for (int i = 0; i < surface.getNumFaces(); i++) {
          auto &f = surface.faces[i];
          tris.push_back({v(f.v[0]), v(f.v[1]), v(f.v[2])});
        }
        auto height = [](Mesh& model) -> double {
          if (!model.getNumVerts()) return 0;
          float low=model.verts[0].z, high=low;
          for(int k=1;k<model.getNumVerts();++k) {
            low=std::min(low,model.verts[k].z);
            high=std::max(high,model.verts[k].z);
          }
          return double(high)-low;
        };
        data = flf::populate(tris, cfg, pblock2->GetInt(biomeMode,t),
                             height(models[0]),height(models[1]));
      }
      int n = std::clamp(
          int(data.items.size() * pblock2->GetInt(preview, t) / 100), 1, 50000);
      mesh.setNumVerts(n * 3);
      mesh.setNumFaces(n);
      float radius =
          float((data.items.empty() ? .25 : .05) / cfg.metersPerUnit);
      for (int i = 0; i < n; i++) {
        auto p = data.items.empty() ? flf::Instance{0, 0, 0, 0, 1, 0}
                                    : data.items[i];
        auto m = transform(p);
        mesh.setVert(i * 3, Point3(-radius, 0.f, 0.f) * m);
        mesh.setVert(i * 3 + 1, Point3(radius, 0.f, 0.f) * m);
        mesh.setVert(i * 3 + 2, Point3(0.f, radius * 2, radius) * m);
        auto &f = mesh.faces[i];
        f.setVerts(i * 3, i * 3 + 1, i * 3 + 2);
        f.setEdgeVisFlags(1, 1, 1);
        f.setSmGroup(0);
        f.setMatID(p.model);
      }
      mesh.InvalidateGeomCache();
      mesh.InvalidateTopologyCache();
    } catch (...) {
      mesh.FreeAll();
      data = {};
      OutputDebugStringW(L"Forest Lite Fast: evaluation failed\n");
    }
  }
  int RenderBegin(TimeValue t, ULONG flags) override {
    int r = SimpleObject2::RenderBegin(t, flags);
    UpdateMesh(t);
    return r;
  }
  int NumberOfRenderMeshes() override { return int(data.items.size()); }
  Mesh *GetMultipleRenderMesh(TimeValue, INode *, View &, BOOL &del,
                              int i) override {
    if(i==0) OutputDebugStringW(L"Forest Lite Fast: multiple meshes requested\n");
    del = FALSE;
    return size_t(i) < data.items.size() ? &models[data.items[i].model]
                                         : &empty;
  }
  void GetMultipleRenderMeshTM(TimeValue t, INode *, View &, int i, Matrix3 &m,
                               Interval &valid) override {
    valid.SetInstant(t);
    m = size_t(i) < data.items.size() ? transform(data.items[i])
                                      : Matrix3(TRUE);
  }
  // Diagnostic fallback for hosts that request a single mesh. Never render
  // markers.
  Mesh *GetRenderMesh(TimeValue t, INode *, View &, BOOL &del) override {
    OutputDebugStringW(L"Forest Lite Fast: single mesh requested\n");
    del = FALSE;
    UpdateMesh(t);
    size_t nv = 0, nf = 0;
    for (auto &p : data.items) {
      auto &src = models[p.model];
      nv += src.getNumVerts();
      nf += src.getNumFaces();
      if (nv > 2000000 || nf > 2000000) {
        OutputDebugStringW(L"Forest Lite Fast: single mesh budget exceeded\n");
        return &empty;
      }
    }
    if (!nf)
      return &empty;
    auto out = std::make_unique<Mesh>();
    out->setNumVerts(int(nv));
    out->setNumFaces(int(nf));
    int vi = 0, fi = 0;
    for (auto &p : data.items) {
      auto &src = models[p.model];
      auto tm = transform(p);
      for (int i = 0; i < src.getNumVerts(); i++)
        out->setVert(vi + i, src.verts[i] * tm);
      for (int i = 0; i < src.getNumFaces(); i++) {
        auto &f = out->faces[fi++];
        f = src.faces[i];
        for (int j = 0; j < 3; j++)
          f.v[j] += vi;
      }
      vi += src.getNumVerts();
    }
    out->InvalidateGeomCache();
    out->InvalidateTopologyCache();
    del = TRUE;
    return out.release();
  }
};
void *Descriptor::Create(BOOL) { return new Forest; }
} // namespace
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
  if (reason == DLL_PROCESS_ATTACH)
    module = h;
  return TRUE;
}
extern "C" __declspec(dllexport) const MCHAR *LibDescription() { return title; }
extern "C" __declspec(dllexport) int LibNumberClasses() { return 1; }
extern "C" __declspec(dllexport) ClassDesc *LibClassDesc(int i) {
  return i == 0 ? &desc : nullptr;
}
extern "C" __declspec(dllexport) ULONG LibVersion() { return VERSION_3DSMAX; }
