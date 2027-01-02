// Forest Lite Fast: 3ds Max side.
#include <max.h>
#include <iparamb2.h>
#include <istdplug.h>
#include <simpobj.h>
#include <stdmat.h>
#include <triobj.h>
#include <units.h>
#include <Qt/QMaxParamBlockWidget.h>
#undef near
#undef far
#include "forest.hpp"
#include "panel.hpp"
#include <memory>
namespace {
using namespace flf;
HINSTANCE module;
const Class_ID cid(0x683b973a, 0x335fb087);
constexpr auto title = L"Forest Lite Fast";
constexpr auto materialName = L"Forest materials";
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
  MaxSDK::QMaxParamBlockWidget *CreateQtWidget(ReferenceMaker &, IParamBlock2 &,
                                               const MapID, MSTR &, int &,
                                               int &) override;
} desc;
ParamBlockDesc2 pb(
    0, L"settings", 1, &desc, P_AUTO_CONSTRUCT | P_AUTO_UI_QT, 0,
    pTerrain, L"terrain", TYPE_INODE, 0, 2, p_end,
    pModels, L"models", TYPE_INODE_TAB, 0, P_VARIABLE_SIZE, 3, p_end,
    pWeights, L"weights", TYPE_FLOAT_TAB, 0, P_VARIABLE_SIZE, 4,
      p_default, 50.f, p_range, 0.f, 1000.f, p_end,
    pDensity, L"density", TYPE_FLOAT, P_ANIMATABLE, 5,
      p_default, .05f, p_range, 0.f, 1000.f, p_end,
    pSpacing, L"spacing", TYPE_FLOAT, 0, 6,
      p_default, 2.5f, p_range, 0.f, 1000.f, p_end,
    pSlope, L"maxSlope", TYPE_FLOAT, 0, 7,
      p_default, 45.f, p_range, 0.f, 180.f, p_end,
    pMinScale, L"minScale", TYPE_FLOAT, P_ANIMATABLE, 8,
      p_default, .8f, p_range, .001f, 100.f, p_end,
    pMaxScale, L"maxScale", TYPE_FLOAT, P_ANIMATABLE, 9,
      p_default, 1.2f, p_range, .001f, 100.f, p_end,
    pRotation, L"rotation", TYPE_FLOAT, 0, 10,
      p_default, 360.f, p_range, 0.f, 360.f, p_end,
    pTilt, L"tilt", TYPE_FLOAT, 0, 11,
      p_default, 3.f, p_range, 0.f, 90.f, p_end,
    pAlign, L"align", TYPE_FLOAT, 0, 12,
      p_default, 0.f, p_range, 0.f, 100.f, p_end,
    pSeed, L"seed", TYPE_INT, 0, 13,
      p_default, 42, p_range, 0, 100000000, p_end,
    pDisplay, L"displayMode", TYPE_INT, 0, 14,
      p_default, int(dBoxes), p_range, 0, 2, p_end,
    pPreview, L"previewPercent", TYPE_INT, 0, 15,
      p_default, 100, p_range, 1, 100, p_end,
    p_end);

// The Forest always sits at the origin: plants follow the surface.
class Place final : public CreateMouseCallBack {
public:
  int proc(ViewExp *, int msg, int point, int, IPoint2, Matrix3 &tm) override {
    if (msg == MOUSE_ABORT)
      return CREATE_ABORT;
    tm.IdentityMatrix();
    return msg == MOUSE_POINT && point == 0 ? CREATE_STOP : CREATE_CONTINUE;
  }
} place;

// Evaluated triangles of a node, in its object space.
bool snapshot(INode *node, TimeValue t, Mesh &dest, Interval &valid) {
  Object *o = node ? node->EvalWorldState(t).obj : nullptr;
  if (!o || !o->CanConvertToType(triObjectClassID))
    return false;
  valid &= o->ObjectValidity(t);
  auto *tri = static_cast<TriObject *>(o->ConvertToType(t, triObjectClassID));
  if (!tri)
    return false;
  dest = tri->GetMesh();
  if (tri != o)
    tri->DeleteThis();
  return dest.getNumFaces() > 0;
}
Matrix3 worldTM(INode *node, TimeValue t, Interval &valid) {
  return node->GetObjTMAfterWSM(t, &valid);
}
Matrix3 matrix(const Instance &p) {
  auto &m = p.m;
  return Matrix3(Point3(m[0], m[1], m[2]), Point3(m[3], m[4], m[5]),
                 Point3(m[6], m[7], m[8]), Point3(m[9], m[10], m[11]));
}
int materialSlots(INode *node) {
  Mtl *m = node ? node->GetMtl() : nullptr;
  return m && m->IsMultiMtl() ? std::max(1, m->NumSubMtls()) : 1;
}

class Forest final : public SimpleObject2 {
  struct Source {
    Mesh mesh;
    Matrix3 pre; // keeps the model's own scale and rotation, pivot at 0
    Box3 box;    // after `pre`
    float weight = 0;
  };
  // Models and surface are only copied again when one of them changes, so
  // dragging a slider never touches the heavy geometry.
  std::vector<std::unique_ptr<Source>> sources;
  std::vector<Triangle> surface;
  Interval sourceValid = NEVER;
  bool proxies = false;
  Mesh empty;
  Result data; // world space
  Box3 bounds; // local, of the whole scatter and not just the preview
  bool failed = false;

  INode *ownNode() {
    return GetCOREInterface7()->FindNodeFromBaseObject(this);
  }
  static Matrix3 toLocal(INode *node, TimeValue t) {
    return node ? Inverse(node->GetObjectTM(t)) : Matrix3(TRUE);
  }
  void loadSources(TimeValue t) {
    sourceValid = FOREVER;
    surface.clear();
    sources.clear();
    proxies = false;
    Mesh ground;
    INode *node = pblock2->GetINode(pTerrain, t);
    if (snapshot(node, t, ground, sourceValid)) {
      auto tm = worldTM(node, t, sourceValid);
      const bool flip = tm.Parity();
      auto v = [&](DWORD i) {
        Point3 p = ground.getVert(int(i)) * tm;
        return Vec{p.x, p.y, p.z};
      };
      surface.reserve(ground.getNumFaces());
      for (int i = 0; i < ground.getNumFaces(); i++) {
        auto &f = ground.faces[i];
        surface.push_back({v(f.v[0]), v(f.v[flip ? 2 : 1]), v(f.v[flip ? 1 : 2])});
      }
    }
    int slot = 0;
    for (int i = 0; i < pblock2->Count(pModels); i++) {
      auto s = std::make_unique<Source>();
      node = pblock2->GetINode(pModels, t, i);
      const int slotCount = materialSlots(node);
      if (snapshot(node, t, s->mesh, sourceValid)) {
        MSTR name;
        node->EvalWorldState(t).obj->GetClassName(name, false);
        proxies |= name == L"VRayProxy";
        s->pre = worldTM(node, t, sourceValid);
        s->pre.SetTrans(s->pre.GetTrans() - node->GetNodeTM(t, &sourceValid).GetTrans());
        for (int k = 0; k < s->mesh.getNumVerts(); k++)
          s->box += s->mesh.getVert(k) * s->pre;
        for (int k = 0; k < s->mesh.getNumFaces(); k++) {
          auto &f = s->mesh.faces[k];
          f.setMatID(MtlID(slot + f.getMatID() % slotCount));
        }
        s->weight = 1;
      }
      slot += slotCount;
      sources.push_back(std::move(s));
    }
  }
  float value(Param id, TimeValue t, Interval &valid) {
    float v = 0;
    pblock2->GetValue(id, t, v, valid);
    return v;
  }
  void measure(const Matrix3 &local) {
    bounds.Init();
    std::vector<float> radius;
    for (auto &s : sources) {
      float r = 0;
      if (!s->box.IsEmpty())
        for (int i = 0; i < 8; i++)
          r = std::max(r, Length(s->box[i]));
      radius.push_back(r);
    }
    for (auto &p : data.items) {
      float r = radius[p.model] * float(p.scale());
      Point3 c = matrix(p).GetTrans() * local;
      bounds += c - Point3(r, r, r);
      bounds += c + Point3(r, r, r);
    }
  }
  void buildPreview(TimeValue t, const Matrix3 &local, float meter) {
    static const int corner[12][3] = {{0, 2, 3}, {3, 1, 0}, {4, 5, 7}, {7, 6, 4},
                                      {0, 1, 5}, {5, 4, 0}, {1, 3, 7}, {7, 5, 1},
                                      {3, 2, 6}, {6, 7, 3}, {2, 0, 4}, {4, 6, 2}};
    if (data.items.empty()) { // something to click on while it is empty
      Box3 b(Point3(-.25f, -.25f, 0.f) * meter, Point3(.25f, .25f, .5f) * meter);
      mesh.setNumVerts(8);
      mesh.setNumFaces(12);
      for (int i = 0; i < 8; i++)
        mesh.setVert(i, b[i]);
      for (int i = 0; i < 12; i++) {
        mesh.faces[i].setVerts(corner[i][0], corner[i][1], corner[i][2]);
        mesh.faces[i].setEdgeVisFlags(1, 1, 0);
      }
      return;
    }
    const int mode = pblock2->GetInt(pDisplay, t);
    const size_t want = std::max<size_t>(
        1, data.items.size() * pblock2->GetInt(pPreview, t) / 100);
    size_t n = 0, nv = 0, nf = 0;
    const size_t budget = 3000000, most = mode == dDots ? 200000 : 50000;
    for (; n < want && n < most; n++) {
      auto &src = sources[data.items[n].model]->mesh;
      size_t v = mode == dDots ? 3 : mode == dBoxes ? 8 : src.getNumVerts();
      size_t f = mode == dDots ? 1 : mode == dBoxes ? 12 : src.getNumFaces();
      if (n && (nv + v > budget || nf + f > budget))
        break;
      nv += v, nf += f;
    }
    mesh.setNumVerts(int(nv));
    mesh.setNumFaces(int(nf));
    int vi = 0, fi = 0;
    for (size_t i = 0; i < n; i++) {
      auto &p = data.items[i];
      auto &s = *sources[p.model];
      const Matrix3 tm = matrix(p) * local;
      const MtlID id = s.mesh.faces[0].getMatID();
      if (mode == dMesh) {
        const Matrix3 full = s.pre * tm;
        for (int k = 0; k < s.mesh.getNumVerts(); k++)
          mesh.setVert(vi + k, s.mesh.getVert(k) * full);
        for (int k = 0; k < s.mesh.getNumFaces(); k++) {
          auto &f = mesh.faces[fi++] = s.mesh.faces[k];
          for (auto &v : f.v)
            v += vi;
        }
        vi += s.mesh.getNumVerts();
      } else if (mode == dBoxes) {
        for (int k = 0; k < 8; k++)
          mesh.setVert(vi + k, s.box[k] * tm);
        for (auto &c : corner) {
          auto &f = mesh.faces[fi++];
          f.setVerts(vi + c[0], vi + c[1], vi + c[2]);
          f.setEdgeVisFlags(1, 1, 0);
          f.setSmGroup(0);
          f.setMatID(id);
        }
        vi += 8;
      } else {
        const float h = std::max(.02f * meter, s.box.pmax.z * .15f);
        mesh.setVert(vi, Point3(-h * .3f, 0.f, 0.f) * tm);
        mesh.setVert(vi + 1, Point3(h * .3f, 0.f, 0.f) * tm);
        mesh.setVert(vi + 2, Point3(0.f, 0.f, h) * tm);
        auto &f = mesh.faces[fi++];
        f.setVerts(vi, vi + 1, vi + 2);
        f.setEdgeVisFlags(1, 1, 1);
        f.setSmGroup(0);
        f.setMatID(id);
        vi += 3;
      }
    }
  }

public:
  Forest() { desc.MakeAutoParamBlocks(this); }
  void DeleteThis() override { delete this; }
  Class_ID ClassID() override { return cid; }
  void GetClassName(MSTR &s, bool) const override { s = title; }
  const MCHAR *GetObjectName(bool) const override { return title; }
  CreateMouseCallBack *GetCreateMouseCallBack() override { return &place; }
  BOOL HasUVW() override { return TRUE; }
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
  RefResult NotifyRefChanged(const Interval &when, RefTargetHandle target,
                             PartID &part, RefMessage message,
                             BOOL propagate) override {
    if (message == REFMSG_CHANGE && target == pblock2) {
      int index = 0;
      const ParamID id = pblock2->LastNotifyParamID(index);
      // Anything but a plain value means a node changed.
      if (id < 0 || id == pTerrain || id == pModels)
        sourceValid = NEVER;
    }
    return SimpleObject2::NotifyRefChanged(when, target, part, message, propagate);
  }
  void BuildMesh(TimeValue t) override {
    ivalid = FOREVER;
    data = {};
    failed = false;
    mesh.FreeAll();
    bounds.Init();
    try {
      if (!sourceValid.InInterval(t))
        loadSources(t);
      ivalid &= sourceValid;
      Config c;
      c.metersPerUnit = GetSystemUnitScale(UNITS_METERS);
      c.density = value(pDensity, t, ivalid);
      c.minDistance = value(pSpacing, t, ivalid);
      c.maxSlope = value(pSlope, t, ivalid);
      c.lo = value(pMinScale, t, ivalid);
      c.hi = value(pMaxScale, t, ivalid);
      if (c.lo > c.hi)
        std::swap(c.lo, c.hi);
      c.rotation = value(pRotation, t, ivalid);
      c.tilt = value(pTilt, t, ivalid);
      c.align = value(pAlign, t, ivalid) / 100;
      c.seed = uint32_t(pblock2->GetInt(pSeed, t));
      c.weights.clear();
      for (int i = 0; i < int(sources.size()); i++)
        c.weights.push_back(sources[i]->weight > 0 ? weight(i) : 0);
      data = generate(surface, c);
      const Matrix3 local = toLocal(ownNode(), t);
      measure(local);
      buildPreview(t, local, float(1 / c.metersPerUnit));
    } catch (...) {
      mesh.FreeAll();
      data = {};
      failed = true;
    }
    mesh.InvalidateGeomCache();
    mesh.InvalidateTopologyCache();
  }
  double weight(int i) {
    return i < pblock2->Count(pWeights) ? pblock2->GetFloat(pWeights, 0, i) : 50.;
  }
  // The preview may show a few plants; the limits must cover all of them or the
  // renderer and the viewport would clip the rest.
  void GetLocalBoundBox(TimeValue t, INode *, ViewExp *, Box3 &box) override {
    UpdateMesh(t);
    box = mesh.getBoundingBox();
    box += bounds;
  }
  void GetWorldBoundBox(TimeValue t, INode *node, ViewExp *view,
                        Box3 &box) override {
    GetLocalBoundBox(t, node, view, box);
    box = box * node->GetObjectTM(t);
  }
  void GetDeformBBox(TimeValue t, Box3 &box, Matrix3 *tm, BOOL) override {
    GetLocalBoundBox(t, nullptr, nullptr, box);
    if (tm)
      box = box * *tm;
  }

  // Rendering: one mesh per model plus a matrix per plant.
  int RenderBegin(TimeValue t, ULONG flags) override {
    int r = SimpleObject2::RenderBegin(t, flags);
    UpdateMesh(t);
    return r;
  }
  int NumberOfRenderMeshes() override { return int(data.items.size()); }
  Mesh *GetMultipleRenderMesh(TimeValue, INode *, View &, BOOL &del,
                              int i) override {
    del = FALSE;
    return size_t(i) < data.items.size() ? &sources[data.items[i].model]->mesh
                                         : &empty;
  }
  void GetMultipleRenderMeshTM(TimeValue t, INode *node, View &, int i,
                               Matrix3 &m, Interval &valid) override {
    valid.SetInstant(t);
    if (size_t(i) >= data.items.size()) {
      m = Matrix3(TRUE);
      return;
    }
    auto &p = data.items[i];
    m = sources[p.model]->pre * matrix(p) * toLocal(node, t);
  }
  // For renderers that only take one mesh.
  Mesh *GetRenderMesh(TimeValue t, INode *node, View &, BOOL &del) override {
    del = FALSE;
    UpdateMesh(t);
    size_t nv = 0, nf = 0;
    for (auto &p : data.items) {
      nv += sources[p.model]->mesh.getNumVerts();
      nf += sources[p.model]->mesh.getNumFaces();
    }
    if (!nf || nv > 20000000 || nf > 20000000) {
      if (nf)
        GetCOREInterface()->Log()->LogEntry(
            SYSLOG_ERROR, DISPLAY_DIALOG, title,
            L"Forest Lite Fast: too much geometry for this renderer (over 20 "
            L"million faces). Nothing was rendered.\n");
      return &empty;
    }
    auto out = std::make_unique<Mesh>();
    out->setNumVerts(int(nv));
    out->setNumFaces(int(nf));
    const Matrix3 local = toLocal(node, t);
    int vi = 0, fi = 0;
    for (auto &p : data.items) {
      auto &s = *sources[p.model];
      const Matrix3 tm = s.pre * matrix(p) * local;
      const bool flip = tm.Parity();
      for (int i = 0; i < s.mesh.getNumVerts(); i++)
        out->setVert(vi + i, s.mesh.getVert(i) * tm);
      for (int i = 0; i < s.mesh.getNumFaces(); i++) {
        auto &f = out->faces[fi++] = s.mesh.faces[i];
        for (auto &v : f.v)
          v += vi;
        if (flip)
          std::swap(f.v[1], f.v[2]);
      }
      vi += s.mesh.getNumVerts();
    }
    int maps = 0;
    for (auto &s : sources)
      maps = std::max(maps, s->mesh.getNumMaps());
    for (int ch = 0; ch < maps; ch++) {
      size_t count = 1; // vertex 0 is shared by models without this channel
      bool used = false;
      for (auto &p : data.items)
        if (auto &m = sources[p.model]->mesh; m.mapSupport(ch))
          count += m.getNumMapVerts(ch), used = true;
      if (!used || count > 60000000)
        continue;
      out->setMapSupport(ch, TRUE);
      out->setNumMapVerts(ch, int(count));
      out->setNumMapFaces(ch, int(nf));
      auto *verts = out->mapVerts(ch);
      auto *faces = out->mapFaces(ch);
      verts[0] = UVVert(0.f, 0.f, 0.f);
      int mv = 1, mf = 0;
      for (auto &p : data.items) {
        auto &s = *sources[p.model];
        auto &m = s.mesh;
        const bool has = m.mapSupport(ch),
                   flip = (s.pre * matrix(p) * local).Parity();
        for (int i = 0; i < m.getNumFaces(); i++) {
          auto &f = faces[mf++];
          if (!has) {
            f.setTVerts(0, 0, 0);
            continue;
          }
          auto &src = m.mapFaces(ch)[i];
          f.setTVerts(mv + src.t[0], mv + src.t[flip ? 2 : 1],
                      mv + src.t[flip ? 1 : 2]);
        }
        if (has) {
          std::copy_n(m.mapVerts(ch), m.getNumMapVerts(ch), verts + mv);
          mv += m.getNumMapVerts(ch);
        }
      }
    }
    out->InvalidateGeomCache();
    out->InvalidateTopologyCache();
    del = TRUE;
    return out.release();
  }

  // One multi material made of the models' own materials. They stay linked, so
  // editing a model's material also changes its plants.
  void updateMaterials(TimeValue t, bool force) {
    INode *self = ownNode();
    if (!self)
      return;
    Mtl *current = self->GetMtl();
    if (!force && current && current->GetName() != materialName)
      return; // the artist chose another material: leave it
    std::vector<Mtl *> subs;
    for (int i = 0; i < pblock2->Count(pModels); i++) {
      INode *node = pblock2->GetINode(pModels, t, i);
      Mtl *m = node ? node->GetMtl() : nullptr;
      for (int k = 0; k < materialSlots(node); k++) {
        Mtl *sub = m && m->IsMultiMtl() ? m->GetSubMtl(k) : m;
        if (!sub) {
          auto *plain = NewDefaultStdMat();
          plain->SetName(L"No material");
          if (node)
            plain->SetDiffuse(Color(node->GetWireColor()), t);
          sub = plain;
        }
        subs.push_back(sub);
      }
    }
    if (subs.empty())
      return;
    auto *multi = NewDefaultMultiMtl();
    multi->SetName(materialName);
    multi->SetNumSubMtls(int(subs.size()));
    for (int i = 0; i < int(subs.size()); i++)
      multi->SetSubMtl(i, subs[i]);
    self->SetMtl(multi);
    sourceValid = NEVER;
    ivalid.SetEmpty();
    NotifyDependents(FOREVER, PART_ALL, REFMSG_CHANGE);
  }
  bool usable(INode *node, TimeValue t) {
    Object *o = node ? node->EvalWorldState(t).obj : nullptr;
    return o && o->ClassID() != cid && o->CanConvertToType(triObjectClassID) &&
           node->TestForLoop(FOREVER, this) == REF_SUCCEED;
  }
  PanelState state(TimeValue t) {
    UpdateMesh(t);
    PanelState s;
    auto name = [](INode *n) { return QString::fromWCharArray(n->GetName()); };
    if (INode *n = pblock2->GetINode(pTerrain, t))
      s.terrain = name(n);
    for (int i = 0; i < pblock2->Count(pModels); i++) {
      INode *n = pblock2->GetINode(pModels, t, i);
      s.models.push_back({n ? name(n) : QString("(deleted)"), weight(i)});
    }
    auto f = [&](Param id) { return double(pblock2->GetFloat(id, t)); };
    s.density = f(pDensity), s.spacing = f(pSpacing), s.slope = f(pSlope);
    s.minScale = f(pMinScale), s.maxScale = f(pMaxScale);
    s.rotation = f(pRotation), s.tilt = f(pTilt), s.align = f(pAlign);
    s.seed = pblock2->GetInt(pSeed, t);
    s.display = pblock2->GetInt(pDisplay, t);
    s.preview = pblock2->GetInt(pPreview, t);
    const QLocale en(QLocale::English);
    s.count = en.toString(qlonglong(data.items.size())) +
              (data.items.size() == 1 ? " plant" : " plants");
    bool ready = false;
    for (auto &m : sources)
      ready |= m->weight > 0;
    if (failed)
      s.note = "This scatter could not be calculated. Undo the last change.";
    else if (surface.empty() && !ready)
      s.note = "Pick a surface and at least one model.";
    else if (surface.empty())
      s.note = "Pick the surface to plant on.";
    else if (!ready)
      s.note = "Add at least one model.";
    else if (data.area <= 0)
      s.note = "The whole surface is steeper than Slope, or its normals point "
               "down.";
    else if (data.capped)
      s.note = QString("Limited to 1,000,000 of %1 plants: lower Density.")
                   .arg(en.toString(qlonglong(data.wanted)));
    else if (data.crowded)
      s.note = "No room for more plants: lower Spacing or Density.";
    else if (data.items.empty())
      s.note = "Density is too low for this surface.";
    else if (proxies)
      s.note = "V-Ray proxies render as their preview mesh in this version.";
    return s;
  }
};
void *Descriptor::Create(BOOL) { return new Forest; }

// Connects the panel to the parameter block.
class Bridge final : public MaxSDK::QMaxParamBlockWidget {
  Forest *forest = nullptr;
  IParamBlock2 *block = nullptr;
  Panel *panel = nullptr;
  QString hint;
  bool dragging = false, typing = false, busy = false;

  struct NodeFilter final : PickNodeCallback {
    Bridge *owner = nullptr;
    BOOL Filter(INode *n) override { return owner && owner->accepts(n); }
  };
  struct Picker final : PickModeCallback {
    NodeFilter filter;
    bool models = false;
    BOOL HitTest(IObjParam *ip, HWND w, ViewExp *, IPoint2 m, int) override {
      return ip->PickNode(w, m, &filter) != nullptr;
    }
    BOOL Pick(IObjParam *, ViewExp *view) override {
      INode *n = view->GetClosestHit();
      if (!filter.owner || !filter.owner->accepts(n))
        return FALSE;
      if (!models) {
        filter.owner->setTerrain(n);
        return TRUE; // done
      }
      filter.owner->addModels({n});
      return FALSE; // keep picking
    }
    BOOL RightClick(IObjParam *, ViewExp *) override { return TRUE; }
    void ExitMode(IObjParam *) override {
      if (auto *o = filter.owner) {
        filter.owner = nullptr;
        o->hint.clear();
        o->refresh();
      }
    }
    PickNodeCallback *GetFilter() override { return &filter; }
  };
  static Picker &picker() {
    static Picker p;
    return p;
  }
  struct ByName final : HitByNameDlgCallback {
    Bridge *owner;
    explicit ByName(Bridge *o) : owner(o) {}
    const MCHAR *dialogTitle() override { return L"Add models"; }
    const MCHAR *buttonText() override { return L"Add"; }
    BOOL singleSelect() override { return FALSE; }
    BOOL useFilter() override { return TRUE; }
    int filter(INode *n) override { return owner->accepts(n); }
    BOOL useProc() override { return TRUE; }
    void proc(INodeTab &nodes) override {
      std::vector<INode *> list;
      for (int i = 0; i < nodes.Count(); i++)
        list.push_back(nodes[i]);
      owner->addModels(list);
    }
  };
  static TimeValue now() { return GetCOREInterface()->GetTime(); }
  bool accepts(INode *n) { return forest && forest->usable(n, now()); }
  void refresh() {
    if (!forest)
      return;
    auto s = forest->state(now());
    s.pickHint = hint;
    panel->show(s);
  }
  void redraw() {
    GetCOREInterface()->RedrawViews(now());
    refresh();
  }
  template <class F> void undoable(const MCHAR *name, F change) {
    theHold.Begin();
    busy = true; // one recalculation at the end, not one per parameter
    change();
    busy = false;
    theHold.Accept(name);
    redraw();
  }
  // Scripts may add models without weights.
  void padWeights() {
    while (block->Count(pWeights) < block->Count(pModels)) {
      float w = 50;
      block->Append(pWeights, 1, &w);
    }
  }
  void store(Param id, int index, double v) {
    if (id == pWeights) {
      padWeights();
      block->SetValue(id, 0, float(v), index);
    } else if (id == pSeed || id == pDisplay || id == pPreview)
      block->SetValue(id, now(), int(std::lround(v)));
    else
      block->SetValue(id, now(), float(v));
  }
  void edit(Param id, int index, double v, int drag) {
    if (!block)
      return;
    // A whole drag is one undo step.
    if (drag == 1) {
      theHold.Begin();
      dragging = true;
    } else if (drag == 2) {
      store(id, index, v);
      redraw();
    } else if (drag == 3) {
      endDrag();
    } else
      undoable(L"Forest change", [&] { store(id, index, v); });
  }
  void endDrag() {
    if (dragging)
      theHold.Accept(L"Forest change");
    dragging = false;
  }
  void setTerrain(INode *n) {
    undoable(L"Pick surface", [&] { block->SetValue(pTerrain, 0, n); });
  }
  void addModels(const std::vector<INode *> &nodes) {
    undoable(L"Add models", [&] {
      for (INode *n : nodes) {
        bool known = false;
        for (int i = 0; i < block->Count(pModels); i++)
          known |= block->GetINode(pModels, 0, i) == n;
        if (known)
          continue;
        padWeights();
        float w = 50;
        block->Append(pModels, 1, &n);
        block->Append(pWeights, 1, &w);
      }
      forest->updateMaterials(now(), false);
    });
  }
  void removeModel(int i) {
    undoable(L"Remove model", [&] {
      block->Delete(pModels, i, 1);
      if (i < block->Count(pWeights))
        block->Delete(pWeights, i, 1);
      forest->updateMaterials(now(), false);
    });
  }
  void startPick(bool models) {
    auto *ip = GetCOREInterface();
    ip->ClearPickMode();
    auto &p = picker();
    p.models = models;
    p.filter.owner = this;
    hint = models ? "Click the models in the viewport. Right-click to finish."
                  : "Click the surface in the viewport.";
    refresh();
    ip->SetPickMode(&p);
  }

public:
  Bridge() {
    PanelActions a;
    a.set = [this](Param p, int i, double v, int d) { edit(p, i, v, d); };
    a.preset = [this](const Preset &p) {
      undoable(L"Forest preset", [&] {
        store(pDensity, 0, p.density), store(pSpacing, 0, p.spacing);
        store(pMinScale, 0, p.minScale), store(pMaxScale, 0, p.maxScale);
        store(pSlope, 0, p.slope), store(pTilt, 0, p.tilt);
        store(pAlign, 0, p.align);
      });
    };
    a.pickTerrain = [this] { startPick(false); };
    a.pickModels = [this] { startPick(true); };
    a.listModels = [this] {
      ByName dialog(this);
      GetCOREInterface()->DoHitByNameDialog(&dialog);
    };
    a.materials = [this] {
      undoable(L"Update materials",
               [&] { forest->updateMaterials(now(), true); });
    };
    a.removeModel = [this](int i) { removeModel(i); };
    a.typing = [this](bool on) {
      if (on != typing)
        on ? DisableAccelerators() : EnableAccelerators();
      typing = on;
    };
    panel = new Panel(a, this);
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    v->addWidget(panel);
  }
  ~Bridge() override {
    endDrag();
    if (typing)
      EnableAccelerators();
    if (picker().filter.owner == this) {
      picker().filter.owner = nullptr;
      GetCOREInterface()->ClearPickMode();
    }
  }
  void SetParamBlock(ReferenceMaker *owner, IParamBlock2 *const b) override {
    forest = static_cast<Forest *>(owner);
    block = b;
    refresh();
  }
  void UpdateUI(const TimeValue) override {
    if (!dragging && !busy)
      refresh();
  }
  void UpdateParameterUI(const TimeValue, const ParamID, const int) override {
    if (!dragging && !busy)
      refresh();
  }
};
MaxSDK::QMaxParamBlockWidget *
Descriptor::CreateQtWidget(ReferenceMaker &, IParamBlock2 &, const MapID,
                           MSTR &rollup, int &, int &) {
  rollup = L"Forest Lite Fast";
  return new Bridge;
}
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
