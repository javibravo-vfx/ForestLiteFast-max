#include <max.h>
#include <custcont.h>
#include <IParticleObjectExt.h>
#include <polyshp.h>
#include <commdlg.h>
#include <wincodec.h>
#include <wrl/client.h>
#include "gallery.hpp"
#include <atomic>
#include "biomes.hpp"
#include "plants.hpp"
#include "render_plan.hpp"
#include <cwchar>
#include <iparamb2.h>
#include <iparamm2.h>
#include <memory>
#include <simpobj.h>
#include <triobj.h>
#include <units.h>
#include <shellapi.h>
bool startForestBrush();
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
  preview,
  biomeMode,
  plantType,
  plantHeight,
  bladeWidth,
  curvature,
  dryAmount,
  lodNode,
  lodMeters,
  secondType,
  firstWeight,
  secondWeight,
  includeModels,
  minGap,
  patchSize,
  clusterAmount,
  viewBudget,
  viewLimit,
  secondHeight,
  absoluteRate,
  modeId,
  guideNode,
  pathStep,
  pathStart,
  pathSide,
  alignAxis,
  spinDegrees,
  maskPath,
  maskInvert,
  maskThreshold,
  maskTiles,
  maskAngle,
  patternId,
  cellX,
  cellY,
  gridAngle,
  gridJitter,
  inNode,
  outNode,
  slopeMin,
  slopeMax,
  heightFilter,
  zMinM,
  zMaxM,
  patchOne,
  patchTwo,
  patchA,
  patchB,
  guidePreview,
  guideRadius,
  paintOnly,
  brushM,
  paintText,
  gridFacing, useList, pendingNode, rowKind, rowWeight, rowMin, rowMax,
  rowHeight, rowPatch, rowNode, fieldKind, fieldSize, fieldAngle, shiftX, shiftY, maskU, maskV
};
#include "geometry.inl"
using PlotPtr = std::shared_ptr<const flf::Plot>;
PlotPtr currentPlot(IParamMap2 *map);
void attachPlot(IParamMap2 *map, HWND window);
constexpr int firstTile = 920, liveTile = 926;
static const wchar_t *tileNames[] = {L"Grid",   L"Rows",  L"Staggered",
                                     L"Meadow", L"Grove", L"Random",L"Hex",L"Noise",L"Perlin",L"Voronoi",L"Islands",L"Clumps"};
int page(HWND h){return GetPropW(h,L"FLFpage") ? 6 : 0;}
void layoutControls(HWND h,IParamBlock2 *b,TimeValue t){
  if(!h || !GetDlgItem(h,941) || !b) return;
  bool grid=b->GetInt(patternId,t)!=0;
  bool field=!grid && b->GetInt(fieldKind,t)!=0;
  auto show=[&](int id,bool on){ShowWindow(GetDlgItem(h,id),on?SW_SHOWNA:SW_HIDE);};
  for(int i=0;i<8;i++){
    show(802+i,grid);
    show(942+i,field);
    show(970+i,i<4?grid:field);
  }
  show(927,grid);
  show(941,!grid);
}
void redrawTiles(HWND h) {
  for (int i = firstTile; i <= liveTile; i++)
    if (HWND control = GetDlgItem(h, i))
      InvalidateRect(control, nullptr, FALSE);
}
bool selectedRecipe(IParamMap2 *map, TimeValue t, int index) {
  auto *b = map->GetParamBlock();
  if (!b)
    return false;
  auto r = flf::recipes[index];
  auto eq = [&](ParamID key, float value) {
    return std::abs(b->GetFloat(key, t) - value) < .0001f;
  };
  return b->GetInt(patternId, t) == r.pattern && b->GetInt(fieldKind,t)==r.field &&
         eq(clusterAmount, r.clusters) && eq(minGap, r.gap) &&
         (!r.clusters || eq(patchSize, r.patch)) &&
         (!r.pattern || (eq(cellX, r.stepX) && eq(cellY, r.stepY) &&
                         eq(gridAngle, 0) && eq(gridJitter, r.jitter)));
}
void paintDiagram(DRAWITEMSTRUCT &item, IParamMap2 *map, TimeValue t) {
  const bool live = item.CtlID == liveTile;
  int idx = int(item.CtlID) - firstTile + page(GetParent(item.hwndItem));
  static const auto icons = []() {
    std::array<flf::Plot, 12> plots;
    for (int i = 0; i < 12; i++)
      plots[i] = flf::thumbnail(i);
    return plots;
  }();
  PlotPtr scene = live ? currentPlot(map) : nullptr;
  auto *plot = live ? scene.get() : &icons[idx];
  bool active = !live && selectedRecipe(map, t, idx);
  RECT r = item.rcItem;
  int w = r.right - r.left, h = r.bottom - r.top;
  if (w < 4 || h < 4)
    return;
  HDC dc = CreateCompatibleDC(item.hDC);
  if (!dc)
    return;
  HBITMAP canvas = CreateCompatibleBitmap(item.hDC, w, h);
  if (!canvas) {
    DeleteDC(dc);
    return;
  }
  auto prev = SelectObject(dc, canvas);
  auto font = SendMessageW(item.hwndItem, WM_GETFONT, 0, 0);
  if (!font)
    font = SendMessageW(GetParent(item.hwndItem), WM_GETFONT, 0, 0);
  if (font)
    SelectObject(dc, reinterpret_cast<HFONT>(font));
  auto brush = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
  SelectObject(dc, brush);
  SelectObject(dc, GetStockObject(NULL_PEN));
  RECT box{0, 0, w, h};
  SetDCBrushColor(dc, active ? RGB(26, 62, 77) : RGB(32, 39, 46));
  FillRect(dc, &box, brush);
  SetDCBrushColor(dc, active || item.itemState & ODS_SELECTED
                          ? RGB(53, 222, 244)
                          : RGB(92, 102, 110));
  FrameRect(dc, &box, brush);
  SetBkMode(dc, TRANSPARENT);
  TEXTMETRICW metrics{};
  GetTextMetricsW(dc, &metrics);
  int line = metrics.tmHeight + 4;
  int pad = std::max(3, int(metrics.tmHeight / 3));
  int ph = h - line - 2 * pad;
  if (plot && ph > 0) {
    const COLORREF colors[] = {RGB(85, 220, 239), RGB(255, 202, 74),
                               RGB(136, 224, 136), RGB(241, 142, 206)};
    int rad = std::max(1, int(metrics.tmHeight) /
                              (live && plot->count > 500 ? 13 : 9));
    plot->project(w - 2 * pad, ph, [&](int x, int y, unsigned slot) {
      SetDCBrushColor(dc, colors[slot % 4]);
      x += pad;
      y += pad;
      Ellipse(dc, x - rad, y - rad, x + rad + 1, y + rad + 1);
    });
  }
  wchar_t caption[80]{};
  if (live)
    std::swprintf(caption, 80, L"XY  /  %zu items",
                  plot ? plot->count : size_t(0));
  else
    std::swprintf(caption, 80, L"%ls", tileNames[idx]);
  RECT label{1, h - line, w - 1, h - 1};
  SetTextColor(dc, active ? RGB(90, 226, 245) : RGB(233, 239, 242));
  DrawTextW(dc, caption, -1, &label,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
  if (item.itemState & ODS_FOCUS) {
    InflateRect(&box, -2, -2);
    DrawFocusRect(dc, &box);
  }
  BitBlt(item.hDC, r.left, r.top, w, h, dc, 0, 0, SRCCOPY);
  SelectObject(dc, prev);
  DeleteObject(canvas);
  DeleteDC(dc);
}
class LayoutUI final : public ParamMap2UserDlgProc {
public:
  void Update(TimeValue t,Interval &,IParamMap2 *m) override {
    if(!m) return;
    auto h=m->GetHWnd();
    if(h && GetDlgItem(h,liveTile)){
      layoutControls(h,m->GetParamBlock(),t);
      redrawTiles(h);
    }
  }
  void DeleteThis() override {}
  INT_PTR DlgProc(TimeValue t, IParamMap2 *map, HWND h, UINT msg, WPARAM wp,
                  LPARAM lp) override {
    if (msg == WM_DRAWITEM && wp >= firstTile && wp <= liveTile && lp) {
      try {
        paintDiagram(*reinterpret_cast<DRAWITEMSTRUCT *>(lp), map, t);
      } catch (...) {
        return FALSE;
      }
      return TRUE;
    }
    if (msg == WM_DESTROY && GetDlgItem(h, liveTile))
      {RemovePropW(h,L"FLFpage");attachPlot(map, nullptr);}
    if (msg == WM_INITDIALOG) {
      HWND box = GetDlgItem(h, 711);
      if (box) {
        layoutControls(h,map->GetParamBlock(),t);
        attachPlot(map, GetDlgItem(h, liveTile));
        for (auto label :
             {L"Load pattern...", L"Even grid", L"Orchard rows", L"Staggered",
              L"Meadow patches", L"Loose grove", L"Uniform random",L"Hex",L"Noise",L"Perlin",L"Voronoi",L"Islands",L"Clumps"})
          SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
        SendMessage(box, CB_SETCURSEL, 0, 0);
      }
      return FALSE;
    }
    if (msg != WM_COMMAND)
      return FALSE;
    int id = LOWORD(wp);
    if(id==940 && HIWORD(wp)==BN_CLICKED){
      if(page(h)) RemovePropW(h,L"FLFpage");
      else SetPropW(h,L"FLFpage",reinterpret_cast<HANDLE>(1));
      SetDlgItemTextW(h,940,page(h)?L"Back":L"More");
      for(int k=0;k<6;k++) SetDlgItemTextW(h,firstTile+k,tileNames[page(h)+k]);
      redrawTiles(h);
      return TRUE;
    }
    if (id == 713 && HIWORD(wp) == BN_CLICKED) {
      if (!startForestBrush())
        MessageBoxW(h, L"Could not start brush. Check MAXScript Listener.",
                    title, MB_OK);
      return TRUE;
    }
    if (id == 711 && HIWORD(wp) != CBN_SELCHANGE)
      return FALSE;
    bool tile = id >= firstTile && id < liveTile && HIWORD(wp) == BN_CLICKED;
    if (!tile && id != 711 && id != 714 && id != 715 && id != 716)
      return FALSE;
    if (id == 714 &&
        MessageBoxW(h, L"Clear all paint strokes?", title, MB_YESNO) != IDYES)
      return TRUE;
    auto *b = map->GetParamBlock();
    int i = tile ? id - firstTile + page(h) + 1 : 0;
    if (id == 711) {
      HWND box = GetDlgItem(h, 711);
      i = int(SendMessage(box, CB_GETCURSEL, 0, 0));
      SendMessage(box, CB_SETCURSEL, 0, 0);
      if (i < 1 || i > 12)
        return FALSE;
    }
    bool own = !theHold.Holding();
    if (own)
      theHold.Begin();
    if (id == 714) {
      b->SetValue(paintText, t, _T(""));
      b->SetValue(paintOnly, t, 0);
    }
    if (id == 715 || id == 716)
      b->SetValue(id == 715 ? inNode : outNode, t,
                  static_cast<INode *>(nullptr));
    if (i) {
      const auto r = flf::recipes[i - 1];
      b->SetValue(patternId, t, r.pattern);
      b->SetValue(fieldKind,t,r.field);
      b->SetValue(fieldSize,t,r.patch);
      b->SetValue(fieldAngle,t,0.f);
      b->SetValue(shiftX,t,0.f);
      b->SetValue(shiftY,t,0.f);
      layoutControls(h,b,t);
      if (r.pattern)
        b->SetValue(gridFacing, t, TRUE);
      b->SetValue(biomeMode, t, 0);
      b->SetValue(cellX, t, r.stepX);
      b->SetValue(cellY, t, r.stepY);
      b->SetValue(gridAngle, t, 0.f);
      b->SetValue(gridJitter, t, r.jitter);
      b->SetValue(clusterAmount, t, r.clusters);
      b->SetValue(patchSize, t, r.patch);
      b->SetValue(minGap, t, r.gap);
      redrawTiles(h);
    }
    if (own)
      theHold.Accept(_T("Forest distribution"));
    map->Invalidate();
    GetCOREInterface()->RedrawViews(t);
    return TRUE;
  }
} layoutUI;
std::vector<flf::Loop> shapeLoops(INode *n, TimeValue t, double unit) {
  std::vector<flf::Loop> loops;
  if (!n)
    return loops;
  auto *o = n->EvalWorldState(t).obj;
  if (!o || o->SuperClassID() != SHAPE_CLASS_ID)
    return loops;
  PolyShape sh;
  static_cast<ShapeObject *>(o)->MakePolyShape(t, sh, 12, FALSE);
  auto tm = n->GetObjectTM(t);
  for (int j = 0; j < sh.numLines; j++) {
    auto &line = sh.lines[j];
    if (!line.IsClosed() || line.numPts < 3)
      continue;
    auto &loop = loops.emplace_back();
    for (int k = 0; k < line.numPts; k++) {
      auto v = line.pts[k].p * tm;
      loop.push_back({v.x * unit, v.y * unit, v.z * unit});
    }
  }
  return loops;
}

class ModeUI final : public ParamMap2UserDlgProc {
public:
  void Update(TimeValue t,Interval &,IParamMap2 *m) override {
    if(!m || !m->GetHWnd() || !m->GetParamBlock()) return;
    auto mode=m->GetParamBlock()->GetInt(modeId,t);
    for(int id=501;id<=522;id++){
      bool visible=id>=514 ? (mode==1 || id==515) :
        (id==501 || id==508 || id==509 || id==510) ? mode>=2 : mode==2;
      ShowWindow(GetDlgItem(m->GetHWnd(),id),visible?SW_SHOWNA:SW_HIDE);
    }
    for(int id=980;id<=983;id++) ShowWindow(GetDlgItem(m->GetHWnd(),id),mode==1?SW_SHOWNA:SW_HIDE);
    for(int id=990;id<=999;id++){
      bool visible=id>=995 ? mode==1 : (id==990 || id==994) ? mode>=2 : mode==2;
      ShowWindow(GetDlgItem(m->GetHWnd(),id),visible?SW_SHOWNA:SW_HIDE);
    }
  }
  void DeleteThis() override {}
  INT_PTR DlgProc(TimeValue t, IParamMap2 *map, HWND h, UINT msg, WPARAM wp,
                  LPARAM) override {
    if (msg != WM_COMMAND || HIWORD(wp) != BN_CLICKED || LOWORD(wp) != 515)
      return FALSE;
    wchar_t file[32768] = {};
    OPENFILENAMEW of{};
    of.lStructSize = sizeof(of);
    of.hwndOwner = h;
    of.lpstrFile = file;
    of.nMaxFile = 32768;
    of.lpstrFilter =
        L"Density images\0*.png;*.bmp;*.jpg;*.jpeg;*.tif;*.tiff\0\0";
    of.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&of)) {
      auto *b = map->GetParamBlock();
      bool own = !theHold.Holding();
      if (own)
        theHold.Begin();
      b->SetValue(maskPath, t, file);
      b->SetValue(modeId, t, 1);
      if (own)
        theHold.Accept(_T("Choose density mask"));
      map->Invalidate();
      GetCOREInterface()->RedrawViews(t);
    }
    return TRUE;
  }
} modeUI;
flf::Mask loadMask(const wchar_t *path) {
  using Microsoft::WRL::ComPtr;
  ComPtr<IWICImagingFactory> factory;
  ComPtr<IWICBitmapDecoder> decoder;
  ComPtr<IWICBitmapFrameDecode> frame;
  ComPtr<IWICFormatConverter> gray;
  UINT w = 0, h = 0;
  if (!path || !*path ||
      FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                              CLSCTX_INPROC_SERVER,
                              IID_PPV_ARGS(factory.GetAddressOf()))) ||
      FAILED(factory->CreateDecoderFromFilename(path, nullptr, GENERIC_READ,
                                                WICDecodeMetadataCacheOnDemand,
                                                &decoder)) ||
      FAILED(decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&w, &h)) ||
      !w || !h || uint64_t(w) * h > 67108864 ||
      FAILED(factory->CreateFormatConverter(&gray)) ||
      FAILED(gray->Initialize(frame.Get(), GUID_WICPixelFormat8bppGray,
                              WICBitmapDitherTypeNone, nullptr, 0,
                              WICBitmapPaletteTypeCustom)))
    return {};
  flf::Mask out{w, h, {}};
  out.pixels.resize(size_t(w) * h);
  if (FAILED(gray->CopyPixels(nullptr, w, w * h, out.pixels.data())))
    return {};
  return out;
}
flf::Vec asVec(Point3 p) { return {p.x, p.y, p.z}; }
flf::Result guided(INode *driver, TimeValue t, int mode, IParamBlock2 *b,
                   const flf::Config &cfg) {
  if (!driver)
    return {};
  std::vector<flf::Placement> points;
  if (mode == 2) {
    auto *obj = driver->EvalWorldState(t).obj;
    if (!obj || obj->SuperClassID() != SHAPE_CLASS_ID)
      return {};
    PolyShape lines;
    static_cast<ShapeObject *>(obj)->MakePolyShape(t, lines, 24, FALSE);
    auto tm = driver->GetObjectTM(t);
    for (int j = 0; j < lines.numLines && points.size() < cfg.limit; j++) {
      auto &line = lines.lines[j];
      std::vector<flf::Vec> path;
      for (int i = 0; i < line.numPts; i++)
        path.push_back(asVec(line.pts[i].p * tm));
      flf::appendPath(points, path, line.IsClosed() != 0,
                      b->GetFloat(pathStep, t) / cfg.metersPerUnit,
                      b->GetFloat(pathStart, t) / cfg.metersPerUnit,
                      b->GetFloat(pathSide, t) / cfg.metersPerUnit, cfg.limit);
    }
  } else if (mode == 3) {
    int count = driver->NumberOfChildren();
    for (int i = 0; i < std::max(1, count) && points.size() < cfg.limit; i++) {
      auto *n = count ? driver->GetChildNode(i) : driver;
      if (!n)
        continue;
      auto tm = n->GetNodeTM(t);
      auto axis = tm.GetRow(0);
      points.push_back({asVec(tm.GetTrans()), std::atan2(axis.y, axis.x),
                        uint32_t(n->GetHandle())});
    }
  } else if (mode == 4) {
    auto *obj = driver->EvalWorldState(t).obj;
    if (!obj)
      return {};
    auto *ext = GetParticleObjectExtInterface(obj);
    if (!ext && driver->GetObjectRef())
      ext = GetParticleObjectExtInterface(driver->GetObjectRef());
    if (!ext)
      return {};
    ext->UpdateParticles(driver, t);
    int count = ext->NumParticles();
    for (int i = 0; i < count && points.size() < cfg.limit; i++) {
      auto *pos = ext->GetParticlePositionByIndex(i);
      if (!pos)
        continue;
      auto v = asVec(*pos);
      int id = ext->GetParticleBornIndex(i);
      points.push_back({v, 0, uint32_t(id < 0 ? i : id)});
    }
  }
  return flf::fromPlacements(points, cfg,
                             mode != 4 && b->GetInt(alignAxis, t) != 0,
                             b->GetFloat(spinDegrees, t) * .017453292519943295);
}

class PresetUI final : public ParamMap2UserDlgProc {
public:
  void DeleteThis() override {}
  INT_PTR DlgProc(TimeValue t, IParamMap2 *map, HWND wnd, UINT msg, WPARAM wp,
                  LPARAM) override {
    HWND box = GetDlgItem(wnd, 300);
    if (msg == WM_INITDIALOG) {
      SendMessage(box, CB_RESETCONTENT, 0, 0);
      for (auto name :
           {L"Choose...", L"Forest", L"Jungle", L"Arid", L"Reset mix"})
        SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name));
      SendMessage(box, CB_SETCURSEL, 0, 0);
    }
    if (msg != WM_COMMAND || LOWORD(wp) != 300 || HIWORD(wp) != CBN_SELCHANGE)
      return FALSE;
    int choice = int(SendMessage(box, CB_GETCURSEL, 0, 0));
    SendMessage(box, CB_SETCURSEL, 0, 0);
    if (choice < 1 || choice > 4)
      return FALSE;
    auto *b = map->GetParamBlock();
    bool own = !theHold.Holding();
    if (own)
      theHold.Begin();
    auto set = [&](ParamID id, auto value) { b->SetValue(id, t, value); };
    const int first[] = {9, 10, 6, 0}, second[] = {10, 11, 7, 0};
    int k = choice - 1;
    bool reset = k == 3;
    auto h = flf::habitats[reset ? 0 : k];
    set(biomeMode, 0);
    set(useList,0);
    set(plantType, first[k]);
    set(secondType, second[k]);
    set(includeModels, 0);
    set(absoluteRate, int(!reset));
    set(firstWeight, reset ? 1.f : 3.f);
    set(secondWeight, 1.f);
    set(minScale, .8f);
    set(maxScale, 1.2f);
    set(plantHeight, reset ? 0.f : k == 2 ? .52f : float(h.a));
    set(secondHeight, reset ? 0.f : k == 2 ? .28f : k == 1 ? 12.f : 9.f);
    set(bladeWidth, 0.f);
    set(curvature, 1.f);
    set(dryAmount, k == 2 ? 84.f : -1.f);
    set(density, reset ? 1.f : k == 2 ? 18.f : float(h.density));
    set(minGap, reset ? 0.f : k == 2 ? .12f : float(h.gap));
    set(patchSize, reset ? 5.f : float(h.patch));
    set(clusterAmount, reset ? 0.f : float(100 * (1 - h.floor)));
    if (own)
      theHold.Accept(_T("Forest Lite Fast preset"));
    map->Invalidate();
    GetCOREInterface()->RedrawViews(t);
    return TRUE;
  }
} presets;

ParamBlockDesc2 pb(
    0, L"settings", 1, &desc, P_AUTO_CONSTRUCT | P_AUTO_UI | P_MULTIMAP, 0, 12,
    0, 100, 1, 0, 0, &presets,
    11,112,172,0,0,&geometryUI,
    7,108,120,0,0,&layoutUI,
    3,103,4,0,APPENDROLL_CLOSED,nullptr,
    4,104,5,0,APPENDROLL_CLOSED,nullptr,
    6,107,7,0,APPENDROLL_CLOSED,&modeUI,
    8,109,121,0,APPENDROLL_CLOSED,&layoutUI,
    10,111,123,0,APPENDROLL_CLOSED,&layoutUI,
    5,105,6,0,APPENDROLL_CLOSED,nullptr,
    1,101,2,0,APPENDROLL_CLOSED,nullptr,
    2,102,3,0,APPENDROLL_CLOSED,nullptr,
    9,110,122,0,APPENDROLL_CLOSED,&layoutUI,
    ground,
    L"terrain", TYPE_INODE, 0, 20, p_ui, 0, TYPE_PICKNODEBUTTON, 101, p_end,
    plantType, L"plantPreset", TYPE_INT, 0, 21, p_default, 0, p_range, 0, 11,
    p_ui, 1, TYPE_INT_COMBOBOX, 140, 12, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69,
    70, 71, p_end, firstWeight, L"plantWeight", TYPE_FLOAT, 0, 22, p_default,
    1.0f, p_range, 0.0f, 10000.0f, p_ui, 1, TYPE_SPINNER, EDITTYPE_FLOAT, 180,
    181, 0.1f, p_end, secondType, L"plant2", TYPE_INT, 0, 23, p_default, 0,
    p_range, 0, 11, p_ui, 1, TYPE_INT_COMBOBOX, 141, 12, 60, 61, 62, 63, 64, 65,
    66, 67, 68, 69, 70, 71, p_end, secondWeight, L"weight2", TYPE_FLOAT, 0, 24,
    p_default, 1.0f, p_range, 0.0f, 10000.0f, p_ui, 1, TYPE_SPINNER,
    EDITTYPE_FLOAT, 182, 183, 0.1f, p_end, includeModels, L"mixModels",
    TYPE_BOOL, 0, 25, p_default, FALSE, p_ui, 2, TYPE_SINGLECHECKBOX, 184,
    p_end, srcA, L"modelA", TYPE_INODE, 0, 26, p_ui, 2, TYPE_PICKNODEBUTTON,
    102, p_end, weightA, L"weightA", TYPE_FLOAT, 0, 27, p_default, 1.0f,
    p_range, 0.0f, 10000.0f, p_ui, 2, TYPE_SPINNER, EDITTYPE_FLOAT, 118, 119,
    0.1f, p_end, srcB, L"modelB", TYPE_INODE, 0, 28, p_ui, 2,
    TYPE_PICKNODEBUTTON, 103, p_end, weightB, L"weightB", TYPE_FLOAT, 0, 29,
    p_default, 1.0f, p_range, 0.0f, 10000.0f, p_ui, 2, TYPE_SPINNER,
    EDITTYPE_FLOAT, 120, 121, 0.1f, p_end, density, L"density", TYPE_FLOAT, 0,
    30, p_default, 1.0f, p_range, 0.0f, 100000.0f, p_ui, 3, TYPE_SPINNER,
    EDITTYPE_FLOAT, 110, 111, 0.01f, p_end, absoluteRate, L"itemsPerM2",
    TYPE_BOOL, 0, 31, p_default, FALSE, p_ui, 3, TYPE_SINGLECHECKBOX, 185,
    p_end, seed, L"seed", TYPE_INT, 0, 32, p_default, 42, p_range, 0, 100000000,
    p_ui, 3, TYPE_SPINNER, EDITTYPE_INT, 112, 113, 1.0f, p_end, minGap,
    L"spacingM", TYPE_FLOAT, 0, 33, p_default, 0.0f, p_range, 0.0f, 1000.0f,
    p_ui, 3, TYPE_SPINNER, EDITTYPE_FLOAT, 186, 187, 0.01f, p_end,
    clusterAmount, L"clustering", TYPE_FLOAT, 0, 34, p_default, 0.0f, p_range,
    0.0f, 100.0f, p_ui, 3, TYPE_SPINNER, EDITTYPE_FLOAT, 188, 189, 1.0f, p_end,
    patchSize, L"patchM", TYPE_FLOAT, 0, 35, p_default, 5.0f, p_range, 0.01f,
    10000.0f, p_ui, 3, TYPE_SPINNER, EDITTYPE_FLOAT, 190, 191, 0.1f, p_end,
    minScale, L"minScale", TYPE_FLOAT, 0, 36, p_default, 0.8f, p_range, 0.001f,
    100.0f, p_ui, 4, TYPE_SPINNER, EDITTYPE_FLOAT, 114, 115, 0.01f, p_end,
    maxScale, L"maxScale", TYPE_FLOAT, 0, 37, p_default, 1.2f, p_range, 0.001f,
    100.0f, p_ui, 4, TYPE_SPINNER, EDITTYPE_FLOAT, 116, 117, 0.01f, p_end,
    plantHeight, L"plantHeight", TYPE_FLOAT, 0, 38, p_default, 0.0f, p_range,
    0.0f, 60.0f, p_ui, 4, TYPE_SPINNER, EDITTYPE_FLOAT, 160, 161, 0.01f, p_end,
    secondHeight, L"height2", TYPE_FLOAT, 0, 39, p_default, 0.0f, p_range, 0.0f,
    60.0f, p_ui, 4, TYPE_SPINNER, EDITTYPE_FLOAT, 192, 193, 0.01f, p_end,
    bladeWidth, L"bladeWidth", TYPE_FLOAT, 0, 40, p_default, 0.0f, p_range,
    0.0f, 50.0f, p_ui, 4, TYPE_SPINNER, EDITTYPE_FLOAT, 162, 163, 0.1f, p_end,
    curvature, L"curvature", TYPE_FLOAT, 0, 41, p_default, 1.0f, p_range, 0.0f,
    4.0f, p_ui, 4, TYPE_SPINNER, EDITTYPE_FLOAT, 164, 165, 0.05f, p_end,
    dryAmount, L"dryAmount", TYPE_FLOAT, 0, 42, p_default, -1.0f, p_range,
    -1.0f, 100.0f, p_ui, 4, TYPE_SPINNER, EDITTYPE_FLOAT, 166, 167, 1.0f, p_end,
    preview, L"previewPercent", TYPE_INT, 0, 43, p_default, 50, p_range, 1, 100,
    p_ui, 5, TYPE_SPINNER, EDITTYPE_INT, 122, 123, 1.0f, p_end, viewBudget,
    L"viewFacesK", TYPE_INT, 0, 44, p_default, 1500, p_range, 10, 20000, p_ui,
    5, TYPE_SPINNER, EDITTYPE_INT, 194, 195, 100.0f, p_end, viewLimit,
    L"viewCountK", TYPE_INT, 0, 45, p_default, 100, p_range, 1, 1000, p_ui, 5,
    TYPE_SPINNER, EDITTYPE_INT, 196, 197, 10.0f, p_end, lodNode, L"lodCamera",
    TYPE_INODE, 0, 46, p_ui, 5, TYPE_PICKNODEBUTTON, 175, p_end, lodMeters,
    L"lodMeters", TYPE_FLOAT, 0, 47, p_default, 0.0f, p_range, 0.0f, 100000.0f,
    p_ui, 5, TYPE_SPINNER, EDITTYPE_FLOAT, 168, 169, 1.0f, p_end, biomeMode,
    L"biome", TYPE_INT, 0, 48, p_default, 0, p_range, 0, 3, p_end, modeId,
    L"distributionMode", TYPE_INT, 0, 75, p_default, 0, p_range, 0, 4, p_ui, 6,
    TYPE_INT_COMBOBOX, 500, 5, 80, 81, 82, 83, 84, p_end, guideNode, L"guide",
    TYPE_INODE, 0, 76, p_ui, 6, TYPE_PICKNODEBUTTON, 501, p_end, pathStep,
    L"stepM", TYPE_FLOAT, 0, 85, p_default, 1.f, p_range, .001f, 100000.f, p_ui,
    6, TYPE_SPINNER, EDITTYPE_FLOAT, 502, 503, .05f, p_end, pathStart,
    L"startM", TYPE_FLOAT, 0, 86, p_default, 0.f, p_range, 0.f, 100000.f, p_ui,
    6, TYPE_SPINNER, EDITTYPE_FLOAT, 504, 505, .05f, p_end, pathSide, L"sideM",
    TYPE_FLOAT, 0, 87, p_default, 0.f, p_range, -100000.f, 100000.f, p_ui, 6,
    TYPE_SPINNER, EDITTYPE_FLOAT, 506, 507, .05f, p_end, alignAxis,
    L"alignGuide", TYPE_BOOL, 0, 88, p_default, TRUE, p_ui, 6,
    TYPE_SINGLECHECKBOX, 508, p_end, spinDegrees, L"yawOffset", TYPE_FLOAT, 0,
    89, p_default, 0.f, p_range, -360.f, 360.f, p_ui, 6, TYPE_SPINNER,
    EDITTYPE_FLOAT, 509, 510, 1.f, p_end, maskPath, L"densityImage",
    TYPE_STRING, 0, 90, p_ui, 6, TYPE_EDITBOX, 514, p_end, maskInvert,
    L"invertMask", TYPE_BOOL, 0, 91, p_default, FALSE, p_ui, 6,
    TYPE_SINGLECHECKBOX, 516, p_end, maskThreshold, L"threshold", TYPE_FLOAT, 0,
    92, p_default, 0.f, p_range, 0.f, 1.f, p_ui, 6, TYPE_SPINNER,
    EDITTYPE_FLOAT, 517, 518, .01f, p_end, maskTiles, L"repeatXY", TYPE_FLOAT,
    0, 93, p_default, 1.f, p_range, .01f, 1000.f, p_ui, 6, TYPE_SPINNER,
    EDITTYPE_FLOAT, 519, 520, .1f, p_end, maskAngle, L"maskAngle", TYPE_FLOAT,
    0, 94, p_default, 0.f, p_range, -360.f, 360.f, p_ui, 6, TYPE_SPINNER,
    EDITTYPE_FLOAT, 521, 522, 1.f, p_end, patternId, L"patternId", TYPE_INT, 0,
    150, p_default, 0, p_range, 0, 3, p_ui, 7, TYPE_INT_COMBOBOX, 712, 4, 125,
    126, 127, 128, p_end, cellX, L"cellX", TYPE_FLOAT, 0, 151, p_default, 1.0f,
    p_range, 0.001f, 10000.0f, p_ui, 7, TYPE_SPINNER, EDITTYPE_FLOAT, 802, 803,
    0.1f, p_end, cellY, L"cellY", TYPE_FLOAT, 0, 152, p_default, 1.0f, p_range,
    0.001f, 10000.0f, p_ui, 7, TYPE_SPINNER, EDITTYPE_FLOAT, 804, 805, 0.1f,
    p_end, gridAngle, L"gridAngle", TYPE_FLOAT, 0, 153, p_default, 0.0f,
    p_range, -360.0f, 360.0f, p_ui, 7, TYPE_SPINNER, EDITTYPE_FLOAT, 806, 807,
    1.0f, p_end, gridJitter, L"gridJitter", TYPE_FLOAT, 0, 154, p_default, 0.0f,
    p_range, 0.0f, 100.0f, p_ui, 7, TYPE_SPINNER, EDITTYPE_FLOAT, 808, 809,
    1.0f, p_end, inNode, L"inNode", TYPE_INODE, 0, 155, p_ui, 8,
    TYPE_PICKNODEBUTTON, 717, p_end, outNode, L"outNode", TYPE_INODE, 0, 156,
    p_ui, 8, TYPE_PICKNODEBUTTON, 718, p_end, slopeMin, L"slopeMin", TYPE_FLOAT,
    0, 157, p_default, 0.0f, p_range, 0.0f, 90.0f, p_ui, 8, TYPE_SPINNER,
    EDITTYPE_FLOAT, 814, 815, 1.0f, p_end, slopeMax, L"slopeMax", TYPE_FLOAT, 0,
    158, p_default, 90.0f, p_range, 0.0f, 90.0f, p_ui, 8, TYPE_SPINNER,
    EDITTYPE_FLOAT, 816, 817, 1.0f, p_end, heightFilter, L"heightFilter",
    TYPE_BOOL, 0, 159, p_default, FALSE, p_ui, 8, TYPE_SINGLECHECKBOX, 818,
    p_end, zMinM, L"zMinM", TYPE_FLOAT, 0, 160, p_default, 0.0f, p_range,
    -100000.0f, 100000.0f, p_ui, 8, TYPE_SPINNER, EDITTYPE_FLOAT, 820, 821,
    0.1f, p_end, zMaxM, L"zMaxM", TYPE_FLOAT, 0, 161, p_default, 100.0f,
    p_range, -100000.0f, 100000.0f, p_ui, 8, TYPE_SPINNER, EDITTYPE_FLOAT, 822,
    823, 0.1f, p_end, patchOne, L"patchOne", TYPE_FLOAT, 0, 162, p_default,
    0.0f, p_range, 0.0f, 10000.0f, p_ui, 9, TYPE_SPINNER, EDITTYPE_FLOAT, 824,
    825, 0.1f, p_end, patchTwo, L"patchTwo", TYPE_FLOAT, 0, 163, p_default,
    0.0f, p_range, 0.0f, 10000.0f, p_ui, 9, TYPE_SPINNER, EDITTYPE_FLOAT, 826,
    827, 0.1f, p_end, patchA, L"patchA", TYPE_FLOAT, 0, 164, p_default, 0.0f,
    p_range, 0.0f, 10000.0f, p_ui, 9, TYPE_SPINNER, EDITTYPE_FLOAT, 828, 829,
    0.1f, p_end, patchB, L"patchB", TYPE_FLOAT, 0, 165, p_default, 0.0f,
    p_range, 0.0f, 10000.0f, p_ui, 9, TYPE_SPINNER, EDITTYPE_FLOAT, 830, 831,
    0.1f, p_end, guidePreview, L"guidePreview", TYPE_BOOL, 0, 166, p_default,
    FALSE, p_ui, 10, TYPE_SINGLECHECKBOX, 832, p_end, guideRadius,
    L"guideRadius", TYPE_FLOAT, 0, 167, p_default, 0.12f, p_range, 0.001f,
    100.0f, p_ui, 10, TYPE_SPINNER, EDITTYPE_FLOAT, 834, 835, 0.01f, p_end,
    paintOnly, L"paintOnly", TYPE_BOOL, 0, 168, p_default, FALSE, p_ui, 10,
    TYPE_SINGLECHECKBOX, 836, p_end, brushM, L"brushM", TYPE_FLOAT, 0, 169,
    p_default, 0.75f, p_range, 0.01f, 1000.0f, p_ui, 10, TYPE_SPINNER,
    EDITTYPE_FLOAT, 838, 839, 0.05f, p_end, paintText, L"flfStrokes",
    TYPE_STRING, 0, 170, p_default, _T(""), p_end, gridFacing, L"alignGrid",
    TYPE_BOOL, 0, 171, p_default, FALSE, p_ui, 7, TYPE_SINGLECHECKBOX, 927,p_end,
    useList,L"useList",TYPE_BOOL,0,173,p_default,FALSE,p_ui,11,TYPE_SINGLECHECKBOX,964,p_end,
    pendingNode,L"pickModel",TYPE_INODE,0,174,p_ui,11,TYPE_PICKNODEBUTTON,953,p_end,
    rowKind,L"rowKind",TYPE_INT_TAB,flf::rowLimit,0,175,p_range,-12,12,p_end,
    rowWeight,L"rowWeight",TYPE_FLOAT_TAB,flf::rowLimit,0,176,p_end,
    rowMin,L"rowMin",TYPE_FLOAT_TAB,flf::rowLimit,0,177,p_end,
    rowMax,L"rowMax",TYPE_FLOAT_TAB,flf::rowLimit,0,178,p_end,
    rowHeight,L"rowHeight",TYPE_FLOAT_TAB,flf::rowLimit,0,179,p_end,
    rowPatch,L"rowPatch",TYPE_FLOAT_TAB,flf::rowLimit,0,180,p_end,
    rowNode,L"rowNode",TYPE_INODE_TAB,flf::rowLimit,0,181,p_end,
    fieldKind,L"fieldKind",TYPE_INT,0,182,p_default,0,p_range,0,5,p_ui,7,TYPE_INT_COMBOBOX,941,6,187,188,189,190,191,192,p_end,
    fieldSize,L"fieldSize",TYPE_FLOAT,0,183,p_default,3.f,p_range,.001f,100000.f,p_ui,7,TYPE_SPINNER,EDITTYPE_FLOAT,942,943,.1f,p_end,
    fieldAngle,L"fieldAngle",TYPE_FLOAT,0,184,p_default,0.f,p_range,-360.f,360.f,p_ui,7,TYPE_SPINNER,EDITTYPE_FLOAT,944,945,1.f,p_end,
    shiftX,L"shiftX",TYPE_FLOAT,0,185,p_default,0.f,p_range,-100000.f,100000.f,p_ui,7,TYPE_SPINNER,EDITTYPE_FLOAT,946,947,.1f,p_end,
    shiftY,L"shiftY",TYPE_FLOAT,0,186,p_default,0.f,p_range,-100000.f,100000.f,p_ui,7,TYPE_SPINNER,EDITTYPE_FLOAT,948,949,.1f,p_end,
    maskU,L"maskU",TYPE_FLOAT,0,193,p_default,0.f,p_range,-10000.f,10000.f,p_ui,6,TYPE_SPINNER,EDITTYPE_FLOAT,980,981,1.f,p_end,
    maskV,L"maskV",TYPE_FLOAT,0,194,p_default,0.f,p_range,-10000.f,10000.f,p_ui,6,TYPE_SPINNER,EDITTYPE_FLOAT,982,983,1.f,p_end,
    p_end);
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
void buildPlant(Mesh &m, const flf::Plant &plant, double unit) {
  m.FreeAll();
  m.setNumVerts(int(plant.vertices.size()));
  m.setNumFaces(int(plant.faces.size()));
  int i = 0;
  for (auto p : plant.vertices)
    m.setVert(i++,
              Point3(float(p.x / unit), float(p.y / unit), float(p.z / unit)));
  i = 0;
  for (auto tri : plant.faces) {
    auto &f = m.faces[i++];
    f.setVerts(tri.a, tri.b, tri.c);
    f.setSmGroup(1);
    f.setEdgeVisFlags(1, 1, 1);
    f.setMatID(tri.id);
  }
  m.InvalidateGeomCache();
  m.InvalidateTopologyCache();
}
class Forest final : public SimpleObject2 {
  Mesh models[flf::meshLimit], empty;
  flf::Result data;
  std::wstring maskFile;
  flf::Mask maskData;
  bool generatedPlants = false;

public:
  std::atomic<HWND> liveWindow{nullptr};
  std::atomic<PlotPtr> latestPlot{};
  void publishPlot(flf::Plot plot, bool mixed, const flf::GridFrame &frame) {
    if (!liveWindow.load())
      return;
    plot.sample(data, mixed, &frame);
    latestPlot.store(std::make_shared<const flf::Plot>(std::move(plot)));
    if (auto w = liveWindow.load())
      InvalidateRect(w, nullptr, FALSE);
  }
  void refreshPlot() {
    ivalid.SetEmpty();
    UpdateMesh(GetCOREInterface()->GetTime());
  }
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
  HWND about = nullptr;
  static INT_PTR CALLBACK aboutDialog(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_INITDIALOG:
      SetDlgItemTextW(h, 401, L"Forest Lite Fast  " FLF_VERSION);
      SetWindowLongPtrW(h, GWLP_USERDATA,
                        reinterpret_cast<LONG_PTR>(LoadImageW(
                            module, MAKEINTRESOURCEW(410), IMAGE_BITMAP, 0, 0,
                            LR_CREATEDIBSECTION)));
      return TRUE;
    case WM_DRAWITEM: {
      auto *item = reinterpret_cast<DRAWITEMSTRUCT *>(lp);
      if (!item || item->CtlID != 400)
        return FALSE;
      auto bmp = reinterpret_cast<HBITMAP>(GetWindowLongPtrW(h, GWLP_USERDATA));
      BITMAP info{};
      if (!bmp || !GetObjectW(bmp, sizeof(info), &info))
        return FALSE;
      auto dc = CreateCompatibleDC(item->hDC);
      if (!dc)
        return FALSE;
      auto old = SelectObject(dc, bmp);
      RECT r = item->rcItem;
      int side = int(std::min(r.right - r.left, r.bottom - r.top));
      int saved = SaveDC(item->hDC);
      SetStretchBltMode(item->hDC, HALFTONE);
      SetBrushOrgEx(item->hDC, 0, 0, nullptr);
      StretchBlt(item->hDC, (r.right + r.left - side) / 2,
                 (r.bottom + r.top - side) / 2, side, side, dc, 0, 0,
                 info.bmWidth, info.bmHeight, SRCCOPY);
      if (saved)
        RestoreDC(item->hDC, saved);
      SelectObject(dc, old);
      DeleteDC(dc);
      return TRUE;
    }
    case WM_DESTROY: {
      auto bmp =
          reinterpret_cast<HBITMAP>(SetWindowLongPtrW(h, GWLP_USERDATA, 0));
      if (bmp)
        DeleteObject(bmp);
      return TRUE;
    }
    case WM_COMMAND: {
      if (HIWORD(wp) != BN_CLICKED)
        return FALSE;
      const wchar_t *url = nullptr;
      switch (LOWORD(wp)) {
      case 402:
        url = L"https://github.com/javibravo-vfx/ForestLiteFast-max";
        break;
      case 403:
        url = L"https://github.com/javibravo-vfx/ForestLiteFast-max/releases/"
              L"latest";
        break;
      default:
        return FALSE;
      }
      if (reinterpret_cast<INT_PTR>(ShellExecuteW(
              h, L"open", url, nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
        MessageBoxW(h, url, L"Open this link in your browser",
                    MB_OK | MB_ICONINFORMATION);
      return TRUE;
    }
    }
    return FALSE;
  }
  void BeginEditParams(IObjParam *ip, ULONG f, Animatable *prev) override {
    SimpleObject2::BeginEditParams(ip, f, prev);
    desc.BeginEditParams(ip, this, f, prev);
    about = ip->AddRollupPage(module, MAKEINTRESOURCEW(106), aboutDialog,
                              L"About", 0, APPENDROLL_CLOSED);
  }
  void EndEditParams(IObjParam *ip, ULONG f, Animatable *next) override {
    if (about) {
      ip->DeleteRollupPage(about);
      about = nullptr;
    }
    liveWindow.store(nullptr);
    desc.EndEditParams(ip, this, f, next);
    SimpleObject2::EndEditParams(ip, f, next);
  }
  RefResult NotifyRefChanged(const Interval &change, RefTargetHandle target,
                             PartID &part, RefMessage msg,
                             BOOL propagate) override {
    if (msg == REFMSG_CHANGE || msg == REFMSG_TARGET_DELETED)
      ivalid.SetEmpty();
    return SimpleObject2::NotifyRefChanged(change, target, part, msg,
                                           propagate);
  }
  void BuildMesh(TimeValue t) override {
    ivalid.SetInstant(t);
    data = {};
    generatedPlants = false;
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
      int type = pblock2->GetInt(plantType, t);
      int second = pblock2->GetInt(secondType, t);
      bool list=pblock2->GetInt(useList,t)!=0;
      std::array<flf::Row,flf::rowLimit> rows{};
      bool mixed = list || type || second;
      flf::Plot plot;
      flf::GridFrame frame;
      int mode = pblock2->GetInt(modeId, t);
      if (mode >= 2 || snapshot(node, t, surface)) {
        cfg.weights.assign(mixed ? 10 : 2, 0.);
        for (auto &model : models)
          model.FreeAll();
        if(list){
          generatedPlants=true;
          cfg.weights.assign(flf::meshLimit,0.);
          cfg.lo=1;
          cfg.hi=2;
          bool rateSet=pblock2->GetInt(absoluteRate,t)!=0;
          for(int i=0;i<flf::rowLimit;i++){
            auto &r=rows[i];
            r=readRow(pblock2,t,i);
            int k=r.kind,base=10+i*4;
            if(k<=0 || k>12 || !(r.weight>0)) continue;
            if(k==12){
              if(!snapshot(pblock2->GetINode(rowNode,t,i),t,models[base])) continue;
            } else {
              if(!rateSet){
                cfg.density*=flf::library[k].density;
                rateSet=true;
              }
              for(int j=0;j<4;j++){
                uint32_t key=cfg.seed+7919*(j%2)+i*12347;
                auto plant=k<=8 ? flf::grass(k,key,j>=2,r.height,
                    pblock2->GetFloat(bladeWidth,t)*.001,pblock2->GetFloat(curvature,t),
                    pblock2->GetFloat(dryAmount,t)*.01)
                    : flf::tree(k,key,j>=2,r.height);
                buildPlant(models[base+j],plant,cfg.metersPerUnit);
              }
            }
            r.assign(cfg,i);
          }
        } else if (mixed) {
          generatedPlants = true;
          int baseType = type ? type : second;
          if (!pblock2->GetInt(absoluteRate, t))
            cfg.density *= flf::library[baseType].density;
          for (int slot = 0; slot < 2; ++slot) {
            int species = slot ? second : type;
            if (!species)
              continue;
            double w =
                pblock2->GetFloat(slot ? secondWeight : firstWeight, t) * .5;
            cfg.weights[4 * slot] = cfg.weights[4 * slot + 1] = w;
            double h = pblock2->GetFloat(slot ? secondHeight : plantHeight, t);
            for (int j = 0; j < 4; ++j) {
              uint32_t key = cfg.seed + 7919 * (j % 2) + slot * 12347;
              auto plant =
                  species <= 8
                      ? flf::grass(species, key, j >= 2, h,
                                   pblock2->GetFloat(bladeWidth, t) * .001,
                                   pblock2->GetFloat(curvature, t),
                                   pblock2->GetFloat(dryAmount, t) * .01)
                      : flf::tree(species, key, j >= 2, h);
              buildPlant(models[slot * 4 + j], plant, cfg.metersPerUnit);
            }
          }
        }
        if (!list && (!mixed || pblock2->GetInt(includeModels, t))) {
          for (int j = 0; j < 2; j++) {
            int index = (mixed ? 8 : 0) + j;
            if (snapshot(pblock2->GetINode(j ? srcB : srcA, t), t,
                         models[index]))
              cfg.weights[index] = pblock2->GetFloat(j ? weightB : weightA, t);
          }
        }
        if (mode >= 2) {
          data = guided(pblock2->GetINode(guideNode, t), t, mode, pblock2, cfg);
        } else {
          auto tm = node->GetObjectTM(t);
          auto v = [&](int i) {
            auto p = surface.verts[i] * tm;
            return flf::Vec{p.x, p.y, p.z};
          };
          std::vector<flf::Triangle> tris;
          if (liveWindow.load())
            for (int i = 0; i < surface.getNumVerts(); ++i) {
              auto point = v(i);
              plot.include(point.x, point.y);
            }
          tris.reserve(surface.getNumFaces());
          for (int i = 0; i < surface.getNumFaces(); i++) {
            auto &f = surface.faces[i];
            tris.push_back({v(f.v[0]), v(f.v[1]), v(f.v[2])});
          }
          auto height = [](Mesh &model) -> double {
            if (!model.getNumVerts())
              return 0;
            float low = model.verts[0].z, high = low;
            for (int k = 1; k < model.getNumVerts(); ++k) {
              low = std::min(low, model.verts[k].z);
              high = std::max(high, model.verts[k].z);
            }
            return double(high) - low;
          };
          auto getF = [&](ParamID id) { return pblock2->GetFloat(id, t); };
          flf::Layout rules;
          rules.mixed = mixed;
          rules.pattern = pblock2->GetInt(patternId, t);
          rules.dx = getF(cellX);
          rules.dy = getF(cellY);
          rules.angle = getF(gridAngle) * .017453292519943295;
          rules.jitter = getF(gridJitter) * .01;
          rules.minSlope = getF(slopeMin);
          rules.maxSlope = getF(slopeMax);
          rules.elevation = pblock2->GetInt(heightFilter, t) != 0;
          rules.low = getF(zMinM);
          rules.high = getF(zMaxM);
          rules.patches = {getF(patchOne), getF(patchTwo), getF(patchA),
                           getF(patchB)};
          if(list)
            for(int i=0;i<flf::rowLimit;i++) rules.patches[i]=rows[i].patch;
          rules.include =
              shapeLoops(pblock2->GetINode(inNode, t), t, cfg.metersPerUnit);
          rules.exclude =
              shapeLoops(pblock2->GetINode(outNode, t), t, cfg.metersPerUnit);
          rules.insideOnly = pblock2->GetInt(paintOnly, t) != 0;
          if (auto text = pblock2->GetStr(paintText, t))
            flf::parsePaint(rules, text);
          std::vector<flf::Triangle> slopes;
          if (!rules.pattern && (rules.minSlope > 0 || rules.maxSlope < 90))
            for (auto &tri : tris)
              if (flf::validSlope(tri, rules))
                slopes.push_back(tri);
          auto &candidates =
              (!rules.pattern && (rules.minSlope > 0 || rules.maxSlope < 90))
                  ? slopes
                  : tris;
          flf::Result grid;
          if (rules.pattern)
            grid = flf::lattice(tris, cfg, rules, &frame,
                                pblock2->GetInt(gridFacing, t) != 0);
          data = flf::populate(
              candidates, cfg,
              (mixed || rules.pattern) ? 0 : pblock2->GetInt(biomeMode, t),
              height(models[0]), height(models[1]),
              pblock2->GetFloat(minGap, t), pblock2->GetFloat(patchSize, t),
              pblock2->GetFloat(clusterAmount, t) * .01,
              rules.pattern ? &grid : nullptr);

          if (mode == 1) {
            const wchar_t *file = pblock2->GetStr(maskPath, t);
            std::wstring name = file ? file : L"";
            if (name != maskFile || maskData.pixels.empty()) {
              maskData = loadMask(name.c_str());
              maskFile = name;
            }
            flf::maskXY(data, tris, maskData, cfg.seed,
                        pblock2->GetInt(maskInvert, t) != 0,
                        pblock2->GetFloat(maskThreshold, t),
                        pblock2->GetFloat(maskTiles, t),
                        pblock2->GetFloat(maskAngle, t) * .017453292519943295,
                        getF(maskU)*.01,getF(maskV)*.01);
          } else {
            maskData = {};
            maskFile.clear();
          }
          if(!rules.pattern)
            flf::Field{pblock2->GetInt(fieldKind,t),getF(fieldSize),
                       getF(fieldAngle)*.017453292519943295,getF(shiftX),getF(shiftY)}.apply(data,cfg);
          flf::filterLayout(data, cfg, rules);
        }
        if(list)
          for(auto &p:data.items)
            p.scale=rows.at(flf::sourceSlot(p.model,true)).scale(p.scale-1.);
        auto *camera = pblock2->GetINode(lodNode, t);
        double cutoff = pblock2->GetFloat(lodMeters, t);
        if (mixed && camera && cutoff > 0) {
          auto pos = camera->GetNodeTM(t).GetTrans();
          for (auto &p : data.items)
            if ((p.model < 8 || (list && rows.at(flf::sourceSlot(p.model,true)).kind!=12)) && flf::distant(p, {pos.x, pos.y, pos.z},
                                            cfg.metersPerUnit, cutoff))
              p.model += 2;
        }
      }
      publishPlot(std::move(plot), mixed, frame);
      int n =
          std::clamp(int(data.items.size() * pblock2->GetInt(preview, t) / 100),
                     1, std::max(1, pblock2->GetInt(viewLimit, t)) * 1000);
      int budget = std::max(10, pblock2->GetInt(viewBudget, t)) * 1000;
      bool markers = pblock2->GetInt(guidePreview, t) != 0;
      std::vector<size_t> subset;
      if (frame.active() && !data.items.empty()) {
        if (markers)
          n = std::min(n, budget / 4);
        else {
          // Reserve enough capacity for every instance in the chosen grid.
          int maxFaces = 1, maxVerts = 1;
          for (const auto &pt : data.items) {
            auto &model = models[pt.model];
            maxFaces = std::max(maxFaces, model.getNumFaces());
            maxVerts = std::max(maxVerts, model.getNumVerts());
          }
          int fit = std::min(budget / maxFaces, 2 * budget / maxVerts);
          if (fit < 1) {
            markers = true;
            n = std::min(n, budget / 4);
          } else
            n = std::min(n, fit);
        }
        if (size_t(n) < data.items.size()) {
          subset = frame.previewIndices(data.items, n);
          n = int(subset.size());
        }
      }
      auto visible = [&](size_t i) -> const flf::Instance & {
        return data.items[subset.empty() ? i : subset[i]];
      };
      if (markers && !data.items.empty()) {
        n = std::min(n, budget / 4);
        mesh.setNumVerts(n * 5);
        mesh.setNumFaces(n * 4);
        float radius =
            float(pblock2->GetFloat(guideRadius, t) / cfg.metersPerUnit);
        for (int i = 0; i < n; i++) {
          auto &pt = visible(i);
          int b = 5 * i;
          Point3 center(pt.x, pt.y, pt.z);
          mesh.setVert(b, center + Point3(0.f, 0.f, radius));
          for (int j = 0; j < 4; j++) {
            float a = pt.yaw + 1.57079633f * j;
            auto scale = (j == 0 ? 1.5f : .65f) * radius;
            mesh.setVert(b + j + 1, center + Point3(std::cos(a) * scale,
                                                    std::sin(a) * scale, 0.f));
            auto &f = mesh.faces[4 * i + j];
            f.setVerts(b, b + j + 1, b + 1 + (j + 1) % 4);
            f.setEdgeVisFlags(1, 1, 1);
            f.setSmGroup(0);
            f.setMatID(flf::sourceSlot(pt.model,mixed));
          }
        }
        mesh.InvalidateGeomCache();
        mesh.InvalidateTopologyCache();
        return;
      }
      if (!data.items.empty()) {
        int nv = 0, nf = 0, accepted = 0;
        for (; accepted < n; ++accepted) {
          auto &src = models[visible(accepted).model];
          if (src.getNumFaces() > budget - nf ||
              src.getNumVerts() > 2 * budget - nv)
            break;
          nv += src.getNumVerts();
          nf += src.getNumFaces();
        }
        if (accepted > 0) {
          n = accepted;
          mesh.setNumVerts(nv);
          mesh.setNumFaces(nf);
          int vi = 0, fi = 0;
          for (int i = 0; i < n; i++) {
            auto p = visible(i);
            auto &src = models[p.model];
            auto tm = transform(p);
            for (int j = 0; j < src.getNumVerts(); j++)
              mesh.setVert(vi + j, src.verts[j] * tm);
            for (int j = 0; j < src.getNumFaces(); j++) {
              auto &f = mesh.faces[fi++];
              f = src.faces[j];
              for (int k = 0; k < 3; k++)
                f.v[k] += vi;
            }
            vi += src.getNumVerts();
          }
          mesh.InvalidateGeomCache();
          mesh.InvalidateTopologyCache();
          return;
        }
      }
      mesh.setNumVerts(n * 3);
      mesh.setNumFaces(n);
      float radius =
          float((data.items.empty() ? .25 : .05) / cfg.metersPerUnit);
      for (int i = 0; i < n; i++) {
        auto p =
            data.items.empty() ? flf::Instance{0, 0, 0, 0, 1, 0} : visible(i);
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
      latestPlot.store(nullptr);
      OutputDebugStringW(L"Forest Lite Fast: evaluation failed\n");
    }
  }
  int RenderBegin(TimeValue t, ULONG flags) override {
    maskFile.clear();
    maskData = {};
    int r = SimpleObject2::RenderBegin(t, flags);
    // Refresh even if the terrain was edited without advancing time.
    ivalid.SetEmpty();
    UpdateMesh(t);
    return r;
  }
  int NumberOfRenderMeshes() override { return int(data.items.size()); }
  Mesh *GetMultipleRenderMesh(TimeValue, INode *, View &, BOOL &del,
                              int i) override {
    if (i == 0)
      OutputDebugStringW(L"Forest Lite Fast: multiple meshes requested\n");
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
    std::array<flf::Size, flf::meshLimit> sizes{};
    for (int j = 0; j < (generatedPlants ? flf::meshLimit : 2); ++j)
      sizes[j] = {size_t(models[j].getNumVerts()),
                  size_t(models[j].getNumFaces())};
    const auto plan = flf::planMesh(data.items, sizes, generatedPlants);
    wchar_t report[192];
    std::swprintf(report, 192,
                  L"Forest Lite Fast: combined %zu/%zu instances, %zu "
                  L"vertices, %zu faces\n",
                  plan.models.size(), data.items.size(), plan.vertices,
                  plan.faces);
    OutputDebugStringW(report);
    if (!plan.faces)
      return &empty;
    auto out = std::make_unique<Mesh>();
    out->setNumVerts(int(plan.vertices));
    out->setNumFaces(int(plan.faces));
    int vi = 0, fi = 0;
    for (size_t index = 0; index < plan.models.size(); ++index) {
      const auto &p = data.items[index];
      auto &src = models[plan.models[index]];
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
Forest *forestOwner(IParamMap2 *map) {
  auto *block = map ? map->GetParamBlock() : nullptr;
  auto *owner = block ? block->GetOwner() : nullptr;
  return owner && owner->ClassID() == cid ? static_cast<Forest *>(owner)
                                          : nullptr;
}
PlotPtr currentPlot(IParamMap2 *map) {
  auto *owner = forestOwner(map);
  return owner ? owner->latestPlot.load() : nullptr;
}
void attachPlot(IParamMap2 *map, HWND window) {
  if (auto *owner = forestOwner(map)) {
    owner->liveWindow.store(window);
    if (window) {
      owner->refreshPlot();
    }
  }
}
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
