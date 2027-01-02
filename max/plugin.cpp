// Forest Lite Fast: 3ds Max side.
#include <max.h>
#include <iparamb2.h>
#include <IParticleObjectExt.h>
#include <istdplug.h>
#include <polyshp.h>
#include <shape.h>
#include <simpobj.h>
#include <stdmat.h>
#include <triobj.h>
#include <units.h>
#include <maxscript/maxscript.h>
#include <Qt/QMaxParamBlockWidget.h>
#undef near
#undef far
#include "forest.hpp"
#include "panel.hpp"
#include <array>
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
    pKinds, L"kinds", TYPE_INT_TAB, 0, P_VARIABLE_SIZE, 16, p_default, 0, p_end,
    pSizes, L"sizes", TYPE_FLOAT_TAB, 0, P_VARIABLE_SIZE, 17, p_default, 1.f,
      p_range, .001f, 1000.f, p_end,
    pPatches, L"patches", TYPE_FLOAT_TAB, 0, P_VARIABLE_SIZE, 18,
      p_default, 0.f, p_range, 0.f, 10000.f, p_end,
    pMutes, L"mutes", TYPE_INT_TAB, 0, P_VARIABLE_SIZE, 19, p_default, 0, p_end,
    pPlace, L"plantOn", TYPE_INT, 0, 20,
      p_default, 0, p_range, 0, 3, p_end,
    pGuide, L"guide", TYPE_INODE, 0, 21, p_end,
    pStep, L"pathStep", TYPE_FLOAT, 0, 22,
      p_default, 2.f, p_range, .01f, 10000.f, p_end,
    pSide, L"pathOffset", TYPE_FLOAT, 0, 23,
      p_default, 0.f, p_range, -10000.f, 10000.f, p_end,
    pPattern, L"pattern", TYPE_INT, 0, 24,
      p_default, 0, p_range, 0, 3, p_end,
    pStepX, L"stepX", TYPE_FLOAT, 0, 25,
      p_default, 2.f, p_range, .01f, 10000.f, p_end,
    pStepY, L"stepY", TYPE_FLOAT, 0, 26,
      p_default, 2.f, p_range, .01f, 10000.f, p_end,
    pAngle, L"patternAngle", TYPE_FLOAT, 0, 27,
      p_default, 0.f, p_range, 0.f, 360.f, p_end,
    pJitter, L"jitter", TYPE_FLOAT, 0, 28,
      p_default, 0.f, p_range, 0.f, 100.f, p_end,
    pField, L"patchMap", TYPE_INT, 0, 29,
      p_default, 0, p_range, 0, 5, p_end,
    pFieldSize, L"patchMapSize", TYPE_FLOAT, 0, 30,
      p_default, 5.f, p_range, .1f, 10000.f, p_end,
    pInclude, L"includeSplines", TYPE_INODE_TAB, 0, P_VARIABLE_SIZE, 31, p_end,
    pExclude, L"excludeSplines", TYPE_INODE_TAB, 0, P_VARIABLE_SIZE, 32, p_end,
    pMinSlope, L"minSlope", TYPE_FLOAT, 0, 33,
      p_default, 0.f, p_range, 0.f, 180.f, p_end,
    pUseHeight, L"limitHeight", TYPE_BOOL, 0, 34, p_default, FALSE, p_end,
    pLow, L"lowest", TYPE_FLOAT, 0, 35,
      p_default, 0.f, p_range, -10000.f, 10000.f, p_end,
    pHigh, L"highest", TYPE_FLOAT, 0, 36,
      p_default, 100.f, p_range, -10000.f, 10000.f, p_end,
    pPaintOnly, L"onlyPainted", TYPE_BOOL, 0, 37, p_default, FALSE, p_end,
    pStrokes, L"strokes", TYPE_STRING, 0, 38, p_end,
    pBrush, L"brushRadius", TYPE_FLOAT, 0, 39,
      p_default, 2.f, p_range, .05f, 1000.f, p_end,
    pImage, L"densityImage", TYPE_STRING, 0, 40, p_end,
    pInvert, L"invertImage", TYPE_BOOL, 0, 41, p_default, FALSE, p_end,
    pCamera, L"lodCamera", TYPE_INODE, 0, 42, p_end,
    pFar, L"lodDistance", TYPE_FLOAT, 0, 43,
      p_default, 20.f, p_range, .1f, 100000.f, p_end,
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

// Closed splines seen from above, in metres.
void addLoops(INode *node, TimeValue t, double unit, std::vector<Loop> &out,
              Interval &valid) {
  Object *o = node ? node->EvalWorldState(t).obj : nullptr;
  if (!o || o->SuperClassID() != SHAPE_CLASS_ID)
    return;
  valid &= o->ObjectValidity(t);
  const Matrix3 tm = node->GetObjectTM(t, &valid);
  PolyShape shape;
  static_cast<ShapeObject *>(o)->MakePolyShape(t, shape, 12, FALSE);
  for (int i = 0; i < shape.numLines; i++) {
    auto &line = shape.lines[i];
    if (!line.IsClosed() || line.numPts < 3)
      continue;
    Loop loop;
    for (int k = 0; k < line.numPts; k++) {
      const Point3 p = line.pts[k].p * tm;
      loop.push_back({p.x * unit, p.y * unit, 0});
    }
    out.push_back(std::move(loop));
  }
}
std::vector<Guide> guides(INode *node, TimeValue t, int mode, double step,
                          double side, Interval &valid) {
  constexpr size_t cap = 1000001; // one over the limit, so it is reported
  std::vector<Guide> out;
  Object *o = node ? node->EvalWorldState(t).obj : nullptr;
  if (!o)
    return out;
  auto vec = [](Point3 p) { return Vec{p.x, p.y, p.z}; };
  if (mode == onPath) {
    if (o->SuperClassID() != SHAPE_CLASS_ID)
      return out;
    valid &= o->ObjectValidity(t);
    const Matrix3 tm = node->GetObjectTM(t, &valid);
    PolyShape shape;
    static_cast<ShapeObject *>(o)->MakePolyShape(t, shape, 24, FALSE);
    for (int i = 0; i < shape.numLines; i++) {
      auto &line = shape.lines[i];
      std::vector<Vec> path;
      for (int k = 0; k < line.numPts; k++)
        path.push_back(vec(line.pts[k].p * tm));
      alongPath(out, path, line.IsClosed() != 0, step, side, cap);
    }
  } else if (mode == onObjects) {
    // Children are not references of the Forest, so follow them every frame.
    valid.SetInstant(t);
    const int n = node->NumberOfChildren();
    for (int i = 0; i < std::max(1, n); i++) {
      INode *child = n ? node->GetChildNode(i) : node;
      const Matrix3 tm = child->GetNodeTM(t);
      const Point3 x = tm.GetRow(0);
      out.push_back({vec(tm.GetTrans()), std::atan2(x.y, x.x),
                     uint32_t(child->GetHandle())});
    }
  } else if (mode == onParticles) {
    valid.SetInstant(t);
    auto *flow = GetParticleObjectExtInterface(o);
    if (!flow && node->GetObjectRef())
      flow = GetParticleObjectExtInterface(node->GetObjectRef());
    if (!flow)
      return out;
    flow->UpdateParticles(node, t);
    for (int i = 0; i < flow->NumParticles() && out.size() < cap; i++)
      if (Point3 *p = flow->GetParticlePositionByIndex(i)) {
        // The birth id keeps each particle's plant when others die.
        const int id = flow->GetParticleBornIndex(i);
        out.push_back({vec(*p), 0, uint32_t(id < 0 ? i : id)});
      }
  }
  return out;
}
Mask loadMask(const QString &file) {
  QImage image(file);
  Mask m;
  if (image.isNull())
    return m;
  image = image.convertToFormat(QImage::Format_Grayscale8);
  if (image.width() > 4096 || image.height() > 4096)
    image = image.scaled(4096, 4096, Qt::KeepAspectRatio);
  m.width = image.width(), m.height = image.height();
  for (int y = 0; y < m.height; y++)
    m.pixels.insert(m.pixels.end(), image.constScanLine(y),
                    image.constScanLine(y) + m.width);
  return m;
}
constexpr const MCHAR *plantNames[plantMaterials] = {
    L"Plant green 1", L"Plant green 2", L"Plant dry",
    L"Plant bark",    L"Plant leaves",  L"Plant birch bark"};
Mtl *plantMaterial(int i, TimeValue t) {
  static const float color[plantMaterials][3] = {
      {.10f, .20f, .04f}, {.15f, .26f, .06f}, {.42f, .33f, .15f},
      {.13f, .09f, .06f}, {.07f, .16f, .04f}, {.55f, .53f, .48f}};
  auto *m = NewDefaultStdMat();
  m->SetName(plantNames[i]);
  m->SetDiffuse(Color(color[i][0], color[i][1], color[i][2]), t);
  m->SetTwoSided(TRUE);
  return m;
}
enum PickFor { asMesh, asSpline, asAnything };

class Forest final : public SimpleObject2 {
  struct Source {
    Mesh mesh;
    Matrix3 pre; // keeps the model's own scale and rotation, pivot at 0
    Box3 box;    // after `pre`
    double weight = 0;
    int entry = 0; // row in the panel
    int far = -1;  // simpler source for distant built-in plants
  };
  // Models and surface are only copied again when one of them changes, so
  // dragging a slider never touches the heavy geometry.
  std::vector<std::unique_ptr<Source>> sources;
  std::vector<Triangle> surface;
  Vec surfaceLow, surfaceHigh;
  Frame frame;
  Interval sourceValid = NEVER;
  bool proxies = false, badImage = false, noGuides = false;
  int openSplines = 0;
  Mesh empty;
  QString maskFile;
  Mask mask;
  Result data; // world space
  Box3 bounds; // local, of the whole scatter and not just the preview
  bool failed = false;
  bool quick = false, lightened = false;
  unsigned revision = 0; // grows with every change, for the panel

  INode *ownNode() {
    return GetCOREInterface7()->FindNodeFromBaseObject(this);
  }
  static Matrix3 toLocal(INode *node, TimeValue t) {
    return node ? Inverse(node->GetObjectTM(t)) : Matrix3(TRUE);
  }
  void loadSources(TimeValue t) {
    sourceValid = FOREVER;
    surface.clear();
    surfaceLow = surfaceHigh = {};
    sources.clear();
    proxies = false;
    Mesh ground;
    frame = {};
    INode *node = pblock2->GetINode(pTerrain, t);
    if (snapshot(node, t, ground, sourceValid)) {
      auto tm = worldTM(node, t, sourceValid);
      // Position and rotation only: scaling the surface must not move plants.
      const Matrix3 pivot = node->GetNodeTM(t, &sourceValid);
      auto row = [&](int i) {
        const Point3 p = pivot.GetRow(i);
        return Vec{p.x, p.y, p.z};
      };
      frame.origin = row(3);
      frame.x = unit(row(0));
      frame.y = unit(row(1) - frame.x * dot(row(1), frame.x));
      frame.z = cross(frame.x, frame.y);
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
      surfaceLow = surfaceHigh = surface[0].a;
      for (auto &tri : surface)
        for (auto &p : {tri.a, tri.b, tri.c}) {
          surfaceLow.x = std::min(surfaceLow.x, p.x);
          surfaceLow.y = std::min(surfaceLow.y, p.y);
          surfaceHigh.x = std::max(surfaceHigh.x, p.x);
          surfaceHigh.y = std::max(surfaceHigh.y, p.y);
        }
    }
    int slot = 0;
    const double scale = GetSystemUnitScale(UNITS_METERS);
    for (int i = 0; i < pblock2->Count(pModels); i++) {
      if (const int kind = entryInt(pKinds, i, 0); kind > 0) {
        // Two variants, each with a simpler version for the distance.
        const int first = int(sources.size());
        for (int k = 0; k < 4; k++) {
          auto s = std::make_unique<Source>();
          build(grow(std::min(kind, speciesCount), k % 2, k > 1), s->mesh, scale,
                slot);
          measure(*s);
          s->entry = i;
          s->weight = k < 2 ? .5 : 0;
          s->far = k < 2 ? first + k + 2 : -1;
          sources.push_back(std::move(s));
        }
        slot += plantMaterials;
        continue;
      }
      auto s = std::make_unique<Source>();
      s->entry = i;
      node = pblock2->GetINode(pModels, t, i);
      const int slotCount = materialSlots(node);
      if (snapshot(node, t, s->mesh, sourceValid)) {
        MSTR name;
        node->EvalWorldState(t).obj->GetClassName(name, false);
        proxies |= name == L"VRayProxy";
        s->pre = worldTM(node, t, sourceValid);
        s->pre.SetTrans(s->pre.GetTrans() - node->GetNodeTM(t, &sourceValid).GetTrans());
        measure(*s);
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
  static void build(const Plant &p, Mesh &m, double unit, int slot) {
    m.setNumVerts(int(p.vertices.size()));
    m.setNumFaces(int(p.faces.size()));
    for (size_t i = 0; i < p.vertices.size(); i++)
      m.setVert(int(i), Point3(float(p.vertices[i].x / unit),
                               float(p.vertices[i].y / unit),
                               float(p.vertices[i].z / unit)));
    for (size_t i = 0; i < p.faces.size(); i++) {
      auto &f = m.faces[i];
      f.setVerts(p.faces[i].a, p.faces[i].b, p.faces[i].c);
      f.setEdgeVisFlags(1, 1, 1);
      f.setSmGroup(0);
      f.setMatID(MtlID(slot + p.faces[i].id));
    }
    m.InvalidateGeomCache();
  }
  static void measure(Source &s) {
    for (int k = 0; k < s.mesh.getNumVerts(); k++)
      s.box += s.mesh.getVert(k) * s.pre;
  }
  double entryFloat(Param id, int i, double none) {
    return i < pblock2->Count(id) ? pblock2->GetFloat(id, 0, i) : none;
  }
  int entryInt(Param id, int i, int none) {
    return i < pblock2->Count(id) ? pblock2->GetInt(id, 0, i) : none;
  }
  QString text(Param id, TimeValue t) {
    const MCHAR *s = pblock2->GetStr(id, t);
    return s ? QString::fromWCharArray(s) : QString();
  }
  Filters filters(TimeValue t, const Config &c) {
    Filters f;
    f.metersPerUnit = c.metersPerUnit;
    f.seed = c.seed;
    f.frame = c.frame;
    openSplines = 0;
    for (auto [id, loops] : {std::pair{pInclude, &f.include}, {pExclude, &f.exclude}})
      for (int i = 0; i < pblock2->Count(id); i++) {
        const size_t before = loops->size();
        INode *node = pblock2->GetINode(id, t, i);
        addLoops(node, t, c.metersPerUnit, *loops, ivalid);
        openSplines += node && loops->size() == before;
        if (id == pInclude)
          f.useInclude |= node != nullptr;
      }
    f.useHeight = pblock2->GetInt(pUseHeight, t) != 0;
    f.low = value(pLow, t, ivalid), f.high = value(pHigh, t, ivalid);
    f.kind = pblock2->GetInt(pField, t);
    f.size = value(pFieldSize, t, ivalid);
    f.paintedOnly = pblock2->GetInt(pPaintOnly, t) != 0;
    f.paint(parsePaint(text(pStrokes, t).toStdWString()));
    const QString file = text(pImage, t);
    if (file != maskFile) {
      mask = file.isEmpty() ? Mask{} : loadMask(file);
      maskFile = file;
    }
    badImage = !file.isEmpty() && mask.pixels.empty();
    if (!file.isEmpty()) {
      f.useMask = true;
      f.invert = pblock2->GetInt(pInvert, t) != 0;
      f.mask = mask;
      f.maskLow = surfaceLow, f.maskHigh = surfaceHigh;
    }
    for (auto &s : sources)
      f.patches.push_back(entryFloat(pPatches, s->entry, 0));
    return f;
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
    int mode = pblock2->GetInt(pDisplay, t);
    const size_t want = std::max<size_t>(
        1, data.items.size() * pblock2->GetInt(pPreview, t) / 100);
    size_t n = 0, nv = 0, nf = 0;
    if (quick) {
      // The render and the count are untouched: this is only what is drawn.
      double faces = 0;
      for (size_t i = 0; i < std::min<size_t>(data.items.size(), 64); i++)
        faces += sources[data.items[i].model]->mesh.getNumFaces();
      faces *= double(want) / double(std::min<size_t>(data.items.size(), 64));
      if (mode == dMesh && faces > 150000)
        mode = dBoxes, lightened = true;
      if (mode == dBoxes && want > 12000)
        mode = dDots, lightened = true;
      lightened |= want > 40000;
    }
    const size_t budget = 3000000,
                 most = quick ? 40000 : mode == dDots ? 200000 : 50000;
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
    revision++;
    if (message == REFMSG_CHANGE && target == pblock2) {
      int index = 0;
      const ParamID id = pblock2->LastNotifyParamID(index);
      // Anything but a plain value means a node changed.
      if (id < 0 || id == pTerrain || id == pModels || id == pKinds)
        sourceValid = NEVER;
    }
    return SimpleObject2::NotifyRefChanged(when, target, part, message, propagate);
  }
  void BuildMesh(TimeValue t) override {
    revision++;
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
      c.frame = frame;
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
      c.minSlope = value(pMinSlope, t, ivalid);
      c.weights.clear();
      for (auto &s : sources)
        c.weights.push_back(entryInt(pMutes, s->entry, 0) ? 0
                                                          : s->weight * weight(s->entry));
      noGuides = false;
      const int place = pblock2->GetInt(pPlace, t);
      if (place == onSurface) {
        Pattern g;
        g.kind = pblock2->GetInt(pPattern, t);
        g.dx = value(pStepX, t, ivalid), g.dy = value(pStepY, t, ivalid);
        g.angle = value(pAngle, t, ivalid);
        g.jitter = value(pJitter, t, ivalid) / 100;
        data = generate(surface, c, g, filters(t, c));
      } else {
        auto points = guides(pblock2->GetINode(pGuide, t), t, place,
                             value(pStep, t, ivalid) / c.metersPerUnit,
                             value(pSide, t, ivalid) / c.metersPerUnit, ivalid);
        noGuides = points.empty();
        data = generateGuided(points, c);
      }
      for (auto &p : data.items) { // size of each model
        const float k = float(entryFloat(pSizes, sources[p.model]->entry, 1));
        for (int i = 0; i < 9; i++)
          p.m[i] *= k;
      }
      if (INode *camera = pblock2->GetINode(pCamera, t)) {
        const Point3 eye = camera->GetNodeTM(t, &ivalid).GetTrans();
        const double far2 = value(pFar, t, ivalid) / c.metersPerUnit;
        for (auto &p : data.items)
          if (const int simple = sources[p.model]->far;
              simple >= 0 && length(p.position() - Vec{eye.x, eye.y, eye.z}) > far2)
            p.model = uint32_t(simple);
      }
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
    return entryFloat(pWeights, i, 50);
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
  static Mtl *existing(Mtl *multi, const MCHAR *name) {
    if (multi && multi->GetName() == materialName)
      for (int i = 0; i < multi->NumSubMtls(); i++)
        if (Mtl *m = multi->GetSubMtl(i); m && m->GetName() == name)
          return m;
    return nullptr;
  }
  void updateMaterials(TimeValue t, bool force) {
    INode *self = ownNode();
    if (!self)
      return;
    Mtl *current = self->GetMtl();
    if (!force && current && current->GetName() != materialName)
      return; // the artist chose another material: leave it
    std::vector<Mtl *> subs;
    std::array<Mtl *, plantMaterials> shared{};
    for (int i = 0; i < pblock2->Count(pModels); i++) {
      if (entryInt(pKinds, i, 0) > 0) {
        for (int k = 0; k < plantMaterials; k++) {
          // Keep the ones already in use: the artist may have edited them.
          if (!shared[k])
            shared[k] = existing(current, plantNames[k]);
          if (!shared[k])
            shared[k] = plantMaterial(k, t);
          subs.push_back(shared[k]);
        }
        continue;
      }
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
  bool usable(INode *node, TimeValue t, PickFor what) {
    Object *o = node ? node->EvalWorldState(t).obj : nullptr;
    if (!o || o->ClassID() == cid ||
        node->TestForLoop(FOREVER, this) != REF_SUCCEED)
      return false;
    return what == asAnything ||
           (what == asSpline ? o->SuperClassID() == SHAPE_CLASS_ID
                             : o->CanConvertToType(triObjectClassID) != 0);
  }
  unsigned changes() const { return revision; }
  // A light viewport while a slider moves; the full one when it stops.
  void setQuick(bool on) {
    if (quick == on)
      return;
    quick = on;
    if (on ? false : lightened) {
      ivalid.SetEmpty();
      NotifyDependents(FOREVER, PART_GEOM | PART_TOPO, REFMSG_CHANGE);
    }
    lightened = false;
  }
  PanelState state(TimeValue t) {
    UpdateMesh(t);
    PanelState s;
    auto name = [](INode *n) { return QString::fromWCharArray(n->GetName()); };
    for (auto [id, out] : {std::pair{pTerrain, &s.terrain},
                           {pGuide, &s.guide}, {pCamera, &s.camera}})
      if (INode *n = pblock2->GetINode(id, t))
        *out = name(n);
    for (int i = 0; i < pblock2->Count(pModels); i++) {
      INode *n = pblock2->GetINode(pModels, t, i);
      const int kind = entryInt(pKinds, i, 0);
      s.models.push_back(
          {kind > 0 ? QString("%1 (built-in)").arg(library[std::min(kind, speciesCount)].name)
           : n      ? name(n)
                    : QString("(deleted)"),
           weight(i), entryFloat(pSizes, i, 1), entryFloat(pPatches, i, 0),
           entryInt(pMutes, i, 0) != 0});
    }
    for (Param id : {pDensity, pSpacing, pSlope, pMinSlope, pMinScale, pMaxScale,
                     pRotation, pTilt, pAlign, pStepX, pStepY, pAngle, pJitter,
                     pFieldSize, pLow, pHigh, pBrush, pFar, pStep, pSide})
      s.values[id] = pblock2->GetFloat(id, t);
    for (Param id : {pSeed, pDisplay, pPreview, pPlace, pPattern, pField,
                     pUseHeight, pPaintOnly, pInvert})
      s.values[id] = pblock2->GetInt(id, t);
    for (int i = 0; i < pblock2->Count(pInclude); i++)
      s.includes += pblock2->GetINode(pInclude, t, i) != nullptr;
    for (int i = 0; i < pblock2->Count(pExclude); i++)
      s.excludes += pblock2->GetINode(pExclude, t, i) != nullptr;
    s.image = QFileInfo(text(pImage, t)).fileName();
    s.strokes = int(text(pStrokes, t).count(' ') / 3);
    const size_t shown = std::min<size_t>(data.items.size(), 2000);
    double x0 = surfaceLow.x, x1 = surfaceHigh.x, y0 = surfaceLow.y, y1 = surfaceHigh.y;
    const bool guided = pblock2->GetInt(pPlace, t) != onSurface;
    for (size_t i = 0; i < shown; i++) {
      auto &p = data.items[i * data.items.size() / shown];
      const double x = p.m[9], y = p.m[10];
      if (guided && !i)
        x0 = x1 = x, y0 = y1 = y;
      if (guided) {
        x0 = std::min(x0, x), x1 = std::max(x1, x);
        y0 = std::min(y0, y), y1 = std::max(y1, y);
      }
      s.dots.push_back({{x, y}, sources[p.model]->entry});
    }
    s.bounds = QRectF(QPointF(x0, y0), QPointF(x1, y1));
    const QLocale en(QLocale::English);
    s.count = en.toString(qlonglong(data.items.size())) +
              (data.items.size() == 1 ? " plant" : " plants");
    bool ready = false;
    for (auto &m : sources)
      ready |= m->weight > 0 && weight(m->entry) > 0 &&
               !entryInt(pMutes, m->entry, 0);
    const bool many = pblock2->Count(pModels) > 0;
    if (failed)
      s.note = "This scatter could not be calculated. Undo the last change.";
    else if (!guided && surface.empty() && !many)
      s.note = "Pick a surface and at least one model.";
    else if (!guided && surface.empty())
      s.note = "Pick the surface to plant on.";
    else if (!many)
      s.note = "Add at least one model.";
    else if (!ready)
      s.note = "Every model is off, empty or deleted.";
    else if (guided && noGuides)
      s.note = "Pick a Guide that matches: a spline, a helper or a PF Source.";
    else if (data.tooFine)
      s.note = "Step is too small for this surface.";
    else if (!guided && data.area <= 0)
      s.note = "The whole surface is outside the slope limits, or its normals "
               "point down.";
    else if (data.capped)
      s.note = QString("Limited to 1,000,000 of %1 plants.")
                   .arg(en.toString(qlonglong(data.wanted)));
    else if (!guided && badImage)
      s.note = "The density image could not be read.";
    else if (!guided && openSplines)
      s.note = "An area is not a closed spline and was ignored.";
    else if (data.items.empty())
      s.note = "Nothing grows here: check Density and Areas.";
    else if (data.crowded)
      s.note = "No room for more plants: lower Spacing or Density.";
    else if (proxies)
      s.note = "V-Ray proxies render as their preview mesh in this version.";
    return s;
  }
};
void *Descriptor::Create(BOOL) { return new Forest; }

#ifdef _MSC_VER
// No C++ objects here: __try does not allow them.
int noteCrash(EXCEPTION_POINTERS *e, DWORD *code, void **at) {
  *code = e->ExceptionRecord->ExceptionCode;
  *at = e->ExceptionRecord->ExceptionAddress;
  return EXCEPTION_EXECUTE_HANDLER;
}
bool runGuarded(void (*fn)(void *), void *data, DWORD *code, void **at) {
  __try {
    fn(data);
    return false;
  } __except (noteCrash(GetExceptionInformation(), code, at)) {
    return true;
  }
}
#endif
// The brush needs Max's mouse tracking and viewport drawing, which are only
// simple to reach from MAXScript. The script is fixed: no scene text is run.
void startBrush() {
  ExecuteMAXScriptScript(
#include "brush.inl"
      , MAXScript::ScriptSource::NonEmbedded, TRUE);
}
// Runs fn(data). A crash inside returns false and where it happened.
bool guarded(void (*fn)(void *), void *data, QString &where) {
#ifdef _MSC_VER
  DWORD code = 0;
  void *at = nullptr;
  if (!runGuarded(fn, data, &code, &at))
    return true;
  where = QString("%1 +%2").arg(code, 8, 16, QChar('0')).arg(
      qlonglong(static_cast<char *>(at) - static_cast<char *>(static_cast<void *>(module))), 0, 16);
  return false;
#else
  (void)where;
  fn(data);
  return true;
#endif
}
// Connects the panel to the parameter block.
class Bridge final : public MaxSDK::QMaxParamBlockWidget {
  Forest *forest = nullptr;
  IParamBlock2 *block = nullptr;
  Panel *panel = nullptr;
  QString hint;
  unsigned seen = 0;
  struct Move {
    Param id;
    int index;
    double value;
  } next{};
  bool waiting = false; // `next` has not been calculated yet
  QTimer *pace = new QTimer(this);
  bool dragging = false, typing = false, busy = false, broken = false;

  struct NodeFilter final : PickNodeCallback {
    Bridge *owner = nullptr;
    PickFor what = asMesh;
    BOOL Filter(INode *n) override { return owner && owner->accepts(n, what); }
  };
  struct Picker final : PickModeCallback {
    NodeFilter filter;
    Param target = pTerrain;
    BOOL HitTest(IObjParam *ip, HWND w, ViewExp *, IPoint2 m, int) override {
      return ip->PickNode(w, m, &filter) != nullptr;
    }
    BOOL Pick(IObjParam *, ViewExp *view) override {
      INode *n = view->GetClosestHit();
      if (!filter.owner || !filter.owner->accepts(n, filter.what))
        return FALSE;
      return filter.owner->picked(target, n);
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
    int filter(INode *n) override { return owner->accepts(n, asMesh); }
    BOOL useProc() override { return TRUE; }
    void proc(INodeTab &nodes) override {
      std::vector<INode *> list;
      for (int i = 0; i < nodes.Count(); i++)
        list.push_back(nodes[i]);
      owner->addModels(list);
    }
  };
  static TimeValue now() { return GetCOREInterface()->GetTime(); }
  bool accepts(INode *n, PickFor what) {
    return forest && forest->usable(n, now(), what);
  }
  void refresh() {
    if (!forest || broken)
      return;
    QString where;
    if (guarded(
            [](void *p) {
              auto *self = static_cast<Bridge *>(p);
              auto s = self->forest->state(now());
              s.pickHint = self->hint;
              if (self->dragging)
                self->panel->showLive(s);
              else
                self->panel->show(s);
            },
            this, where)) {
      seen = forest->changes();
      return;
    }
    broken = true; // never take the scene down because of the panel
    PanelState s;
    s.count = "Panel stopped";
    s.note = "Save your scene and report this code: " + where;
    panel->show(s);
  }
  void redraw() {
    GetCOREInterface()->RedrawViews(now());
    refresh();
  }
  template <class F> void undoable(const MCHAR *name, F change) {
    if (!forest || !block || broken)
      return;
    theHold.Begin();
    busy = true; // one recalculation at the end, not one per parameter
    change();
    busy = false;
    theHold.Accept(name);
    redraw();
  }
  // Scripts may add models and nothing else.
  void fillTabs() {
    const int n = block->Count(pModels);
    float weight = 50, size = 1, patch = 0;
    int zero = 0;
    while (block->Count(pWeights) < n)
      block->Append(pWeights, 1, &weight);
    while (block->Count(pSizes) < n)
      block->Append(pSizes, 1, &size);
    while (block->Count(pPatches) < n)
      block->Append(pPatches, 1, &patch);
    while (block->Count(pKinds) < n)
      block->Append(pKinds, 1, &zero);
    while (block->Count(pMutes) < n)
      block->Append(pMutes, 1, &zero);
  }
  void store(Param id, int index, double v) {
    const auto type = block->GetParameterType(id);
    if (type == TYPE_FLOAT_TAB || type == TYPE_INT_TAB)
      fillTabs();
    if (type == TYPE_FLOAT_TAB)
      block->SetValue(id, 0, float(v), index);
    else if (type == TYPE_INT_TAB)
      block->SetValue(id, 0, int(std::lround(v)), index);
    else if (type == TYPE_FLOAT)
      block->SetValue(id, now(), float(v));
    else
      block->SetValue(id, now(), int(std::lround(v)));
  }
  void edit(Param id, int index, double v, int drag) {
    if (!forest || !block || broken)
      return;
    // A whole drag is one undo step. The mouse moves faster than the scene
    // can follow, so only its latest position is calculated.
    if (drag == 1) {
      endDrag();
      theHold.Begin();
      dragging = true;
      waiting = false;
      forest->setQuick(true);
    } else if (drag == 2) {
      next = {id, index, v};
      waiting = true;
      if (!pace->isActive())
        pace->start(15);
    } else if (drag == 3) {
      endDrag();
    } else
      undoable(L"Forest change", [&] { store(id, index, v); });
  }
  void follow() {
    if (!waiting || !dragging || !forest || !block || broken)
      return;
    waiting = false;
    busy = true;
    store(next.id, next.index, next.value);
    busy = false;
    GetCOREInterface()->RedrawViews(now(), REDRAW_INTERACTIVE);
    refresh();
  }
  void endDrag() {
    if (!dragging)
      return;
    pace->stop();
    if (waiting && block) {
      waiting = false;
      busy = true;
      store(next.id, next.index, next.value);
      busy = false;
    }
    theHold.Accept(L"Forest change");
    dragging = false;
    if (forest) {
      forest->setQuick(false);
      redraw();
    }
  }
  // Returns true when the pick is finished.
  bool picked(Param target, INode *n) {
    if (target == pModels) {
      addModels({n});
      return false;
    }
    if (target == pInclude || target == pExclude) {
      undoable(L"Add area", [&] {
        for (int i = 0; i < block->Count(target); i++)
          if (block->GetINode(target, 0, i) == n)
            return;
        block->Append(target, 1, &n);
      });
      return false;
    }
    undoable(L"Pick object", [&] { block->SetValue(target, 0, n); });
    return true;
  }
  void addModels(const std::vector<INode *> &nodes) {
    undoable(L"Add models", [&] {
      for (INode *n : nodes) {
        bool known = false;
        for (int i = 0; i < block->Count(pModels); i++)
          known |= block->GetINode(pModels, 0, i) == n;
        if (known)
          continue;
        fillTabs();
        block->Append(pModels, 1, &n);
        fillTabs();
      }
      forest->updateMaterials(now(), false);
    });
  }
  void addPlant(int species) {
    undoable(L"Add plant", [&] {
      const bool first = block->Count(pModels) == 0;
      INode *none = nullptr;
      fillTabs();
      block->Append(pModels, 1, &none);
      fillTabs();
      block->SetValue(pKinds, 0, species, block->Count(pModels) - 1);
      if (first) { // a density that makes sense for this plant
        store(pDensity, 0, library[species].density);
        store(pSpacing, 0, isTree(species) ? 2.5 : 0);
      }
      forest->updateMaterials(now(), false);
    });
  }
  void removeModel(int i) {
    undoable(L"Remove model", [&] {
      for (Param id : {pModels, pWeights, pKinds, pSizes, pPatches, pMutes})
        if (i < block->Count(id))
          block->Delete(id, i, 1);
      forest->updateMaterials(now(), false);
    });
  }
  void clear(Param id) {
    undoable(L"Clear", [&] {
      if (id == pInclude || id == pExclude)
        block->Delete(id, 0, block->Count(id));
      else if (id == pImage || id == pStrokes)
        block->SetValue(id, 0, L"");
      else
        block->SetValue(id, 0, static_cast<INode *>(nullptr));
    });
  }
  void pick(Param target) {
    if (!forest || !block || broken)
      return;
    auto *ip = GetCOREInterface();
    ip->ClearPickMode();
    if (target == pImage) {
      const QString file = QFileDialog::getOpenFileName(
          this, "Density image", {},
          "Images (*.png *.jpg *.jpeg *.bmp *.tif *.tiff);;All files (*.*)");
      if (!file.isEmpty())
        undoable(L"Load image", [&] {
          block->SetValue(pImage, 0, QDir::toNativeSeparators(file).toStdWString().c_str());
        });
      return;
    }
    auto &p = picker();
    p.target = target;
    p.filter.owner = this;
    p.filter.what = target == pInclude || target == pExclude ? asSpline
                    : target == pGuide || target == pCamera  ? asAnything
                                                             : asMesh;
    hint = target == pModels ? "Click the models in the viewport. Right-click to finish."
           : p.filter.what == asSpline
               ? "Click closed splines in the viewport. Right-click to finish."
           : target == pTerrain ? "Click the surface in the viewport."
                                : "Click the object in the viewport.";
    refresh();
    ip->SetPickMode(&p);
  }
  void paint() {
    if (!forest || !block || broken)
      return;
    if (!block->GetINode(pTerrain, now()) || block->GetInt(pPlace, now()) != onSurface) {
      hint = "Painting needs a surface.";
      refresh();
      hint.clear();
      return;
    }
    hint = "Drag to grow, Ctrl to erase. Right-click to finish.";
    refresh();
    startBrush();
    hint.clear();
    refresh();
  }

public:
  Bridge() {
    PanelActions a;
    a.set = [this](Param p, int i, double v, int d) { edit(p, i, v, d); };
    a.setMany = [this](std::vector<std::pair<Param, double>> all) {
      undoable(L"Forest preset", [&] {
        for (auto &[id, v] : all)
          store(id, 0, v);
      });
    };
    a.pick = [this](Param id) { pick(id); };
    a.clear = [this](Param id) { clear(id); };
    a.paint = [this] { paint(); };
    a.addPlant = [this](int k) { addPlant(k); };
    a.resized = [this] {
      updateGeometry(); // 3ds Max decides the size, never the panel
    };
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
    panel = new Panel(a, this, FLF_VERSION);
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    v->addWidget(panel);
    // Undo, scripts and edits of the scene also change the Forest.
    pace->setSingleShot(true);
    connect(pace, &QTimer::timeout, this, [this] { follow(); });
    auto *watch = new QTimer(this);
    connect(watch, &QTimer::timeout, this, [this] {
      if (forest && !dragging && !busy && !broken && forest->changes() != seen)
        refresh();
    });
    watch->start(200);
  }
  ~Bridge() override {
    if (dragging) {
      theHold.Accept(L"Forest change");
      dragging = false;
      if (forest)
        forest->setQuick(false);
    }
    if (typing)
      EnableAccelerators();
    if (picker().filter.owner == this) {
      picker().filter.owner = nullptr;
      GetCOREInterface()->ClearPickMode();
    }
  }
  QSize sizeHint() const override { return panel->sizeHint(); }
  QSize minimumSizeHint() const override { return panel->minimumSizeHint(); }
  void SetParamBlock(ReferenceMaker *owner, IParamBlock2 *const b) override {
    // Ask the block itself: what Max passes as owner is not always the Forest.
    block = b;
    forest = nullptr;
    for (ReferenceMaker *o : {b ? b->GetOwner() : nullptr, owner})
      if (!forest && o && o->SuperClassID() == GEOMOBJECT_CLASS_ID &&
          o->ClassID() == cid)
        forest = static_cast<Forest *>(o);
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
Descriptor::CreateQtWidget(ReferenceMaker &owner, IParamBlock2 &block, const MapID,
                           MSTR &rollup, int &, int &) {
  rollup = title;
  auto *bridge = new Bridge;
  // 3ds Max only calls SetParamBlock when the block changes later, not now.
  bridge->SetParamBlock(&owner, &block);
  return bridge;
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
