// Plugin logic against tests/maxstub (not the real SDK).
#include "../max/plugin.cpp"
#include <iostream>
#define CHECK(x)                                                               \
  if (!(x)) {                                                                  \
    std::cerr << "line " << __LINE__ << ": " #x "\n";                          \
    return 1;                                                                  \
  }
QAbstractButton *byTip(QWidget *w, const char *tip) {
  for (auto *q : w->findChildren<QAbstractButton *>())
    if (q->toolTip().startsWith(tip))
      return q;
  return nullptr;
}
bool near(Point3 a, Point3 b, float e) { return Length(a - b) < e; }
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  unitScale = .01; // centimetres
  TriObject ground, tree, rock;
  ground.m.vs = {{0, 0, 0}, {10000, 0, 0}, {10000, 10000, 0}, {0, 10000, 0}};
  ground.m.faces.resize(2);
  ground.m.faces[0].setVerts(0, 1, 2), ground.m.faces[1].setVerts(0, 2, 3);
  // A 100 tall spike standing on local Y, as imported models often are.
  tree.m.vs = {{0, 0, 0}, {10, 0, 0}, {0, 100, 0}};
  tree.m.faces.resize(2);
  tree.m.faces[0].setVerts(0, 1, 2), tree.m.faces[1].setVerts(0, 2, 1);
  tree.m.faces[1].setMatID(1);
  tree.m.maps[1].v = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
  tree.m.maps[1].f.resize(2);
  tree.m.maps[1].f[1].setTVerts(0, 2, 1);
  rock.m.vs = {{0, 0, 0}, {5, 0, 0}, {0, 5, 5}};
  rock.m.faces.resize(1);
  rock.m.faces[0].setVerts(0, 1, 2);
  Mtl bark, leaves, stone, treeMtl;
  treeMtl.multi = true, treeMtl.subs = {&bark, &leaves};
  INode g, a, b, self;
  g.obj = &ground, g.name = L"Ground", g.tm.SetTrans({500, 0, 70});
  a.obj = &tree, a.name = L"Tree", a.mtl = &treeMtl;
  // Stood up with a rotation, doubled, and parked far away.
  a.tm = Matrix3({2, 0, 0}, {0, 0, 2}, {0, -2, 0}, {-9000, 400, 30});
  b.obj = &rock, b.name = L"Rock", b.mtl = &stone;
  b.tm = Matrix3({-1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 1}); // mirrored

  auto *f = static_cast<Forest *>(desc.Create(FALSE));
  self.obj = f, core.own = &self;
  MSTR rollup;
  int x = 0, y = 0;
  auto *ui = desc.CreateQtWidget(*f, *f->pblock2, 0, rollup, x, y);
  // Like 3ds Max: nobody calls SetParamBlock after creating the panel.
  auto note = [&] { return ui->findChild<QLabel *>("note")->text(); };
  auto press = [&](const char *name) {
    for (auto *q : ui->findChildren<QPushButton *>())
      if (q->text() == name || q->text().endsWith(QString("  ") + name))
        return q->click(), true;
    return false;
  };
  CHECK(note().startsWith("Pick a surface"));
  CHECK(f->NumberOfRenderMeshes() == 0 && f->mesh.getNumFaces() == 12);

  // Pick the surface, then add models by name.
  ViewExp view;
  CHECK(press("Pick surface") && core.mode);
  view.hit = &self;
  CHECK(!core.mode->Pick(&core, &view)); // a Forest cannot grow on itself
  view.hit = &g;
  CHECK(core.mode->Pick(&core, &view));
  core.ClearPickMode();
  CHECK(note() == "Add at least one model.");
  core.list.n = {&a, &b, &a};
  CHECK(press("By name"));
  CHECK(f->pblock2->Count(pModels) == 2 && f->pblock2->Count(pWeights) == 2);
  const int n = f->NumberOfRenderMeshes();
  CHECK(n > 460 && n < 560 && theHold.depth == 0);
  CHECK(ui->findChild<QLabel *>("count")->text() == QString("%1 plants").arg(n));

  // Materials: every sub-material kept, face ids point at the right one.
  CHECK(self.mtl && self.mtl->subs == (std::vector<Mtl *>{&bark, &leaves, &stone}));
  View v;
  BOOL del;
  Matrix3 tm;
  Interval valid;
  int trees = 0;
  for (int i = 0; i < n; i++) {
    auto *m = f->GetMultipleRenderMesh(0, &self, v, del, i);
    f->GetMultipleRenderMeshTM(0, &self, v, i, tm, valid);
    CHECK(!del);
    Point3 base = Point3(0, 0, 0) * tm;
    CHECK(base.x >= 500 && base.x <= 10500 && std::abs(base.z - 70) < .01);
    if (m->getNumFaces() == 2) {
      trees++;
      CHECK(m->faces[0].id == 0 && m->faces[1].id == 1);
      Point3 top = Point3(0, 100, 0) * tm - base; // upright and twice as tall
      CHECK(top.z > 159 && top.z < 240.1 && Length(top) > 159.9);
    } else {
      CHECK(m->faces[0].id == 2 && tm.Parity());
    }
  }
  CHECK(trees > 190 && trees < 310);

  // Moving the Forest itself leaves the plants on the surface.
  Matrix3 before, after;
  f->GetMultipleRenderMeshTM(0, &self, v, 7, before, valid);
  self.tm = Matrix3({0, 1, 0}, {-1, 0, 0}, {0, 0, 1}, {300, -40, 9});
  f->GetMultipleRenderMeshTM(0, &self, v, 7, tm, valid);
  after = tm * self.tm;
  for (int i = 0; i < 4; i++)
    CHECK(near(before.r[i], after.r[i], .01f));
  self.tm.IdentityMatrix();

  // Single mesh for other renderers: same geometry, UVs and ids.
  auto *one = f->GetRenderMesh(0, &self, v, del);
  CHECK(del && one->getNumFaces() == trees * 2 + (n - trees));
  CHECK(one->getNumMapVerts(1) == 1 + trees * 3);
  for (auto &t : one->maps[1].f)
    for (auto q : t.t)
      CHECK(int(q) < one->getNumMapVerts(1));
  Box3 box;
  f->pblock2->SetValue(pPreview, 0, 1);
  f->GetLocalBoundBox(0, &self, nullptr, box);
  CHECK(f->mesh.getNumFaces() == n / 100 * 12);
  for (auto p : one->vs)
    CHECK(p.x >= box.pmin.x && p.x <= box.pmax.x && p.y >= box.pmin.y &&
          p.y <= box.pmax.y && p.z >= box.pmin.z && p.z <= box.pmax.z);

  // Display modes never change the render.
  for (int mode : {dDots, dBoxes, dMesh}) {
    f->pblock2->SetValue(pDisplay, 0, mode);
    f->pblock2->SetValue(pPreview, 0, 100);
    f->UpdateMesh(0);
    CHECK(f->mesh.getNumFaces() == (mode == dDots    ? n
                                    : mode == dBoxes ? n * 12
                                                     : one->getNumFaces()));
    CHECK(f->NumberOfRenderMeshes() == n);
  }
  // A bigger plane keeps its plants: the case reported by the first tester.
  std::vector<Point3> was;
  for (auto &i : f->data.items)
    was.push_back(Point3(i.m[9], i.m[10], i.m[11]));
  const auto plane = ground.m.vs;
  for (auto &v : ground.m.vs)
    v = {v.x ? 16000.f : -3000.f, v.y ? 14000.f : -2000.f, 0};
  f->pblock2->ping(pTerrain);
  f->UpdateMesh(0);
  int kept = 0;
  for (auto p : was)
    for (auto &i : f->data.items)
      if (near(p, Point3(i.m[9], i.m[10], i.m[11]), 1)) {
        kept++;
        break;
      }
  CHECK(f->NumberOfRenderMeshes() > n * 2 && kept > n * .95);
  ground.m.vs = plane;
  f->pblock2->ping(pTerrain);
  f->UpdateMesh(0);
  CHECK(f->NumberOfRenderMeshes() == n);
  QElapsedTimer wait;
  // Cache: nothing is rebuilt between frames, sliders do not reread models.
  int builds = f->builds, reads = tree.reads;
  for (int t = 0; t < 50; t++)
    f->UpdateMesh(t);
  CHECK(f->builds == builds);
  builds = f->builds;
  CHECK(press("Rocks"));
  CHECK(f->builds == builds + 1 && tree.reads == reads);
  f->pblock2->ping(pModels); // the model was edited
  f->UpdateMesh(0);
  CHECK(tree.reads == reads + 1);

  // One drag, one undo step.
  int undo = theHold.accepted;
  QSlider *s = nullptr;
  for (auto *q : ui->findChildren<QSlider *>())
    if (q->toolTip().startsWith("How much")) {
      s = q;
      break;
    }
  s->setSliderDown(true);
  for (int i = 10; i < 20; i++)
    s->setValue(i);
  s->setSliderDown(false);
  CHECK(theHold.accepted == undo + 1 && theHold.depth == 0);
  CHECK(f->pblock2->GetFloat(pWeights, 0, 0) == 19);

  // Sixty mouse moves are a few calculations, and the last one counts.
  QSlider *dens = nullptr;
  for (auto *q : ui->findChildren<QSlider *>())
    if (q->parentWidget()->toolTip().startsWith("Plants per"))
      dens = q;
  const int before1 = f->builds;
  dens->setSliderDown(true);
  for (int i = 200; i < 260; i++)
    dens->setValue(i);
  CHECK(f->builds - before1 <= 1);
  for (wait.start(); wait.elapsed() < 60;)
    QApplication::processEvents();
  CHECK(f->quick && f->builds - before1 <= 3);
  dens->setSliderDown(false);
  CHECK(!f->quick && theHold.depth == 0);
  CHECK(std::abs(f->pblock2->GetFloat(pDensity, 0) - 50 * std::pow(.259, 4)) < 1e-4);
  // Heavy scenes are drawn lighter while dragging, never rendered lighter.
  f->pblock2->SetValue(pDisplay, 0, int(dMesh));
  f->pblock2->SetValue(pSpacing, 0, 0.f);
  f->pblock2->SetValue(pDensity, 0, 20.f);
  f->UpdateMesh(0);
  const int full = f->mesh.getNumFaces(), plants = f->NumberOfRenderMeshes();
  f->setQuick(true);
  f->pblock2->ping(pDensity);
  f->UpdateMesh(0);
  CHECK(f->mesh.getNumFaces() <= 40000 && f->mesh.getNumFaces() < full && f->NumberOfRenderMeshes() == plants);
  f->setQuick(false);
  f->UpdateMesh(0);
  CHECK(f->mesh.getNumFaces() == full);

  // A material chosen by the artist is kept until Update materials.
  self.mtl = &stone;
  for (auto *q : ui->findChildren<QToolButton *>())
    if (q->toolTip() == "Remove this model") {
      q->click();
      break;
    }
  CHECK(self.mtl == &stone);
  for (Param id : {pModels, pWeights, pKinds, pHeights, pOwnMin, pOwnMax, pPatches, pMutes})
    CHECK(f->pblock2->Count(id) == 1);
  CHECK(press("Update materials") && self.mtl != &stone);
  f->UpdateMesh(0);
  CHECK(f->GetMultipleRenderMesh(0, &self, v, del, 0)->faces[0].id == 0);
  // Deleted model, limits and messages.
  f->pblock2->nt[pModels][0] = nullptr;
  f->pblock2->ping(pModels);
  ui->UpdateUI(0);
  CHECK(note().startsWith("Every model"));
  f->pblock2->nt[pModels][0] = &b;
  f->pblock2->ping(pModels);
  f->pblock2->SetValue(pDensity, 0, 900.f);
  f->pblock2->SetValue(pSpacing, 0, 0.f);
  ui->UpdateUI(0);
  CHECK(note().startsWith("Limited to 1,000,000 of 9,000,000"));
  f->pblock2->SetValue(pDensity, 0, 1.f);
  f->pblock2->SetValue(pSpacing, 0, 5.f);
  ui->UpdateUI(0);
  CHECK(note().startsWith("No room"));
  // Areas: two splines, one open and ignored. Plants stay inside.
  ShapeObject ring, open;
  ring.s.numLines = 1, ring.s.lines.resize(1);
  ring.s.lines[0] = {{{{0, 0, 0}}, {{3000, 0, 0}}, {{3000, 3000, 0}}, {{0, 3000, 0}}}, 4, true};
  open.s = ring.s, open.s.lines[0].closed = false;
  INode area, loose;
  area.obj = &ring, loose.obj = &open;
  area.tm.SetTrans({2000, 2000, 0});
  const int all = f->NumberOfRenderMeshes();
  byTip(ui, "Plants grow only inside")->click();
  CHECK(core.mode);
  view.hit = &g;
  CHECK(!core.mode->Pick(&core, &view) && f->pblock2->Count(pInclude) == 0);
  view.hit = &area;
  core.mode->Pick(&core, &view);
  core.mode->Pick(&core, &view); // twice is once
  core.ClearPickMode();
  CHECK(f->pblock2->Count(pInclude) == 1);
  const int in = f->NumberOfRenderMeshes();
  CHECK(in > all / 20 && in < all / 6);
  for (int i = 0; i < in; i++) {
    f->GetMultipleRenderMeshTM(0, &self, v, i, tm, valid);
    auto o = tm.GetTrans();
    CHECK(o.x >= 1999 && o.x <= 5001 && o.y >= 1999 && o.y <= 5001);
  }
  INode *extra = &loose;
  f->pblock2->Append(pExclude, 1, &extra);
  f->pblock2->SetValue(pSpacing, 0, 0.f);
  ui->UpdateUI(0);
  CHECK(note().startsWith("An area is not") && f->openSplines == 1);
  f->pblock2->Delete(pExclude, 0, 1);
  f->pblock2->Delete(pInclude, 0, 1);

  // Image: bottom half black.
  QImage image(8, 8, QImage::Format_Grayscale8);
  image.fill(255);
  for (int y = 4; y < 8; y++)
    for (int x = 0; x < 8; x++)
      image.setPixel(x, y, qRgb(0, 0, 0));
  const QString file = QDir::tempPath() + "/flf_mask.png";
  image.save(file);
  f->pblock2->SetValue(pImage, 0, file.toStdWString().c_str());
  f->UpdateMesh(0);
  CHECK(f->NumberOfRenderMeshes() > 4000);
  for (int i = 0; i < f->NumberOfRenderMeshes(); i++) {
    f->GetMultipleRenderMeshTM(0, &self, v, i, tm, valid);
    CHECK(tm.GetTrans().y >= 4999);
  }
  f->pblock2->SetValue(pImage, 0, L"missing.png");
  ui->UpdateUI(0);
  CHECK(note().startsWith("The density image"));
  f->pblock2->SetValue(pImage, 0, L"");

  // Painting with the real brush, through its mouse handler.
  f->pblock2->SetValue(pDensity, 0, .05f);
  f->pblock2->SetValue(pSpacing, 0, 0.f);
  f->pblock2->SetValue(pBrush, 0, 3.f);
  f->pblock2->SetValue(pPaintGap, 0, 1.f);
  f->UpdateMesh(0);
  const int autos = f->NumberOfRenderMeshes();
  auto mouse = [&](int msg, int point, int x1, int y1, int flags = 0) {
    return brush().proc(nullptr, msg, point, flags, {x1, y1});
  };
  CHECK(press("Add") && core.command == &brush() && core.shown == 1);
  mouse(MOUSE_FREEMOVE, 0, 3000, 3000);
  CHECK(brush().circle.size() == 48 && f->NumberOfRenderMeshes() == autos);
  for (auto q : brush().circle)
    CHECK(std::abs(std::hypot(q.x - 3000, q.y - 3000) - 300) < 1);
  brush().Display(0, &core.view, 0);
  CHECK(core.view.gw.lines == 48);
  int undos = theHold.accepted;
  mouse(MOUSE_POINT, 0, 3000, 3000);
  for (int x1 = 3000; x1 <= 7000; x1 += 50)
    mouse(MOUSE_MOVE, 1, x1, 3000);
  mouse(MOUSE_POINT, 1, 7000, 3000);
  const int withPaint = f->NumberOfRenderMeshes();
  CHECK(withPaint > autos + 120 && theHold.accepted == undos + 1 && theHold.depth == 0);
  CHECK(int(f->paint.plants.size()) == withPaint - autos && !f->quick && !f->painting);
  for (auto &q : f->paint.plants)
    CHECK(q.model == 0 && q.p.y > 26.9 && q.p.y < 33.1);
  // Erase a path across, automatic and painted plants alike.
  CHECK(press("Erase"));
  mouse(MOUSE_POINT, 0, 5000, 100);
  for (int y1 = 100; y1 <= 9900; y1 += 50)
    mouse(MOUSE_MOVE, 1, 5000, y1);
  mouse(MOUSE_POINT, 1, 5000, 9900);
  CHECK(f->NumberOfRenderMeshes() < withPaint);
  for (auto &i : f->data.items)
    CHECK(i.m[10] < 50 || i.m[10] > 9950 || std::abs(i.m[9] - 5000) > 295);
  // Ctrl while adding erases too. A cancelled stroke leaves nothing.
  CHECK(press("Add"));
  const auto kept2 = f->NumberOfRenderMeshes();
  mouse(MOUSE_POINT, 0, 3000, 3000, MOUSE_CTRL);
  CHECK(f->NumberOfRenderMeshes() < kept2);
  mouse(MOUSE_ABORT, 0, 0, 0);
  CHECK(f->NumberOfRenderMeshes() == kept2 && core.command == &brush());
  // Off the surface: nothing, and no crash.
  mouse(MOUSE_POINT, 0, -5000, 3000), mouse(MOUSE_POINT, 1, -5000, 3000);
  CHECK(f->NumberOfRenderMeshes() == kept2);
  // Right click ends it.
  mouse(MOUSE_PROPCLICK, 0, 0, 0);
  QApplication::processEvents();
  CHECK(!core.command && core.shown == 0 && !brush().active);
  // Another tool of Max takes over.
  CHECK(press("Add"));
  struct Other : CommandMode {
    int Class() override { return 0; }
    int ID() override { return 1; }
    MouseCallBack *MouseProc(int *) override { return nullptr; }
    ChangeForegroundCallback *ChangeFGProc() override { return nullptr; }
    BOOL ChangeFG(CommandMode *) override { return 0; }
    void EnterMode() override {}
    void ExitMode() override {}
  } other;
  core.SetCommandMode(&other);
  CHECK(!brush().active && core.shown == 0);
  core.command = nullptr;
  // Undo = the saved text goes back. Painted plants follow a bigger plane.
  const std::wstring saved = f->pblock2->str[pPaint];
  f->pblock2->SetValue(pPaint, 0, L"");
  f->UpdateMesh(0);
  CHECK(f->NumberOfRenderMeshes() == autos);
  f->pblock2->SetValue(pPaint, 0, saved.c_str());
  f->UpdateMesh(0);
  CHECK(f->NumberOfRenderMeshes() == kept2);
  f->pblock2->SetValue(pHandOnly, 0, 1);
  f->UpdateMesh(0);
  CHECK(f->NumberOfRenderMeshes() == int(f->paint.plants.size()));
  f->pblock2->SetValue(pHandOnly, 0, 0);
  ui->UpdateUI(0);
  for (auto *q : ui->findChildren<QPushButton *>())
    if (q->text().startsWith("Clear ") || q->text().startsWith("Undo "))
      q->click();
  CHECK(f->NumberOfRenderMeshes() == autos && f->paint.empty());
  f->pblock2->SetValue(pDensity, 0, 1.f);

  // Animated surface: same plants on every frame, upright or leaning.
  const auto flatGround = ground.m.vs;
  struct Waves : TriObject {
    Interval ObjectValidity(TimeValue t) override {
      Interval v;
      v.SetInstant(t);
      return v;
    }
    Object *ConvertToType(TimeValue t, Class_ID) override {
      for (size_t i = 0; i < m.vs.size(); i++)
        m.vs[i].z = 300 * std::sin(m.vs[i].x * .002f + t * .01f);
      return this;
    }
  } waves;
  for (int i = 0; i <= 30; i++)
    for (int j = 0; j <= 30; j++)
      waves.m.vs.push_back({i * 333.f, j * 333.f, 0});
  for (int i = 0; i < 30; i++)
    for (int j = 0; j < 30; j++)
      for (int k = 0; k < 2; k++) {
        Face q;
        const int a1 = i * 31 + j;
        k ? q.setVerts(a1, a1 + 32, a1 + 1) : q.setVerts(a1, a1 + 31, a1 + 32);
        waves.m.faces.push_back(q);
      }
  g.obj = &waves;
  f->pblock2->SetValue(pTilt, 0, 0.f);
  f->pblock2->SetValue(pAlign, 0, 0.f);
  f->pblock2->SetValue(pDensity, 0, .2f);
  f->pblock2->SetValue(pSlope, 0, 20.f);
  f->pblock2->ping(pTerrain);
  f->UpdateMesh(0);
  const auto first1 = f->data.items;
  CHECK(first1.size() > 500);
  for (int t : {160, 320, 1600, 160, 0}) {
    core.time = t;
    f->UpdateMesh(t);
    CHECK(f->data.items.size() == first1.size());
    double moved = 0;
    for (size_t i = 0; i < first1.size(); i++) {
      const auto &a1 = first1[i], &b1 = f->data.items[i];
      CHECK(std::abs(a1.m[9] - b1.m[9]) < .01 && std::abs(a1.m[0] - b1.m[0]) < 1e-5 &&
            b1.up().z > .9999);
      moved = std::max(moved, std::abs(double(a1.m[11] - b1.m[11])));
    }
    CHECK(t == 0 ? moved < .01 : moved > 50);
  }
  f->pblock2->SetValue(pFollow, 0, 1);
  core.time = 320;
  f->UpdateMesh(320);
  double lean = 1;
  for (auto &i : f->data.items)
    lean = std::min(lean, i.up().z);
  CHECK(lean < .95 && f->data.items.size() == first1.size());
  f->pblock2->SetValue(pStick, 0, 0); // the old way: placed again every frame
  f->UpdateMesh(320);
  CHECK(f->data.items.size() != first1.size());
  f->pblock2->SetValue(pStick, 0, 1);
  f->pblock2->SetValue(pFollow, 0, 0);
  // Painting on a frame that is not the base one sticks as well.
  f->pblock2->SetValue(pHandOnly, 0, 1);
  CHECK(press("Add"));
  mouse(MOUSE_POINT, 0, 4000, 4000), mouse(MOUSE_POINT, 1, 4000, 4000);
  brush().stop();
  const size_t hands = f->data.items.size();
  CHECK(hands > 5);
  for (auto &i : f->data.items)
    CHECK(std::abs(i.m[11] - 70 - 300 * std::sin((i.m[9] - 500) * .002 + 3.2)) < 20);
  core.time = 0;
  f->UpdateMesh(0);
  CHECK(f->data.items.size() == hands);
  f->pblock2->SetValue(pPaint, 0, L"");
  f->pblock2->SetValue(pHandOnly, 0, 0);
  g.obj = &ground;
  ground.m.vs = flatGround;
  f->pblock2->SetValue(pSlope, 0, 45.f);
  f->pblock2->SetValue(pDensity, 0, 1.f);
  f->pblock2->ping(pTerrain);
  ui->UpdateUI(0);

  CHECK(press("Pattern"));
  for (auto *q : ui->findChildren<QToolButton *>("tile"))
    if (q->text() == "Rows")
      q->click();
  CHECK(f->NumberOfRenderMeshes() == 33 * 20);
  // Height in metres and a scale range for one model.
  f->pblock2->SetValue(pHeights, 0, 2.f, 0);
  f->pblock2->SetValue(pOwnMin, 0, .5f, 0);
  f->pblock2->SetValue(pOwnMax, 0, .5f, 0);
  f->UpdateMesh(0);
  const double tall = f->sources[0]->box.pmax.z - f->sources[0]->box.pmin.z;
  for (auto &i : f->data.items)
    CHECK(std::abs(i.scale() * tall - 100) < .01); // 2 m x 0.5, in cm
  f->pblock2->SetValue(pHeights, 0, 0.f, 0);
  f->pblock2->SetValue(pOwnMin, 0, 0.f, 0);
  f->pblock2->SetValue(pOwnMax, 0, 0.f, 0);
  f->pblock2->SetValue(pMutes, 0, 1, 0);
  ui->UpdateUI(0);
  CHECK(f->NumberOfRenderMeshes() == 0 && note().startsWith("Every model"));
  f->pblock2->SetValue(pMutes, 0, 0, 0);

  // Built-in plants: own materials, simpler far from the camera.
  byTip(ui, "Add Oak")->click();
  CHECK(f->pblock2->Count(pModels) == 2 && f->sources.size() == 5);
  CHECK(self.mtl->subs.size() == 1 + plantMaterials);
  Mtl *edited = self.mtl->subs[3];
  byTip(ui, "Add Birch")->click();
  CHECK(self.mtl->subs.size() == 1 + 2 * plantMaterials && self.mtl->subs[3] == edited &&
        self.mtl->subs[3 + plantMaterials] == edited);
  INode eye;
  eye.tm.SetTrans({500, 0, 70});
  f->pblock2->SetValue(pCamera, 0, &eye);
  f->pblock2->SetValue(pFar, 0, 50.f);
  f->UpdateMesh(0);
  int near1 = 0, far1 = 0;
  for (auto &i : f->data.items) {
    auto &q = *f->sources[i.model];
    if (!q.entry)
      continue;
    bool away = length(i.position() - Vec{500, 0, 70}) > 5000;
    CHECK((q.far < 0) == away);
    (away ? far1 : near1)++;
    for (auto &face : q.mesh.faces)
      CHECK(face.id >= 1 && face.id < self.mtl->subs.size());
  }
  CHECK(near1 > 20 && far1 > 100);
  CHECK(std::abs(f->sources[1]->box.pmax.z - 1200) < 2); // a 12 m oak in cm

  // A mix replaces the ready plants and keeps the objects of the scene.
  CHECK(press("Arid"));
  CHECK(f->pblock2->Count(pModels) == 3 && f->pblock2->GetINode(pModels, 0, 0) == &b);
  CHECK(f->pblock2->GetInt(pKinds, 0, 1) == 6 && f->pblock2->GetInt(pKinds, 0, 2) == 7);
  CHECK(std::abs(f->pblock2->GetFloat(pHeights, 0, 1) - .52) < 1e-6 && f->pblock2->GetFloat(pDry, 0) == 84);
  CHECK(f->NumberOfRenderMeshes() > 10000);
  const float wideBefore = f->sources[1]->box.pmax.x;
  f->pblock2->SetValue(pBend, 0, 3.f);
  f->UpdateMesh(0);
  CHECK(f->sources[1]->box.pmax.x > wideBefore * 1.3);
  CHECK(press("Forest") && f->pblock2->Count(pModels) == 3);

  // Guides.
  CHECK(press("Path"));
  CHECK(note().startsWith("Pick a Guide") && f->NumberOfRenderMeshes() == 0);
  f->pblock2->SetValue(pGuide, 0, &loose);
  f->pblock2->SetValue(pStep, 0, 10.f);
  f->UpdateMesh(0);
  CHECK(f->NumberOfRenderMeshes() == 10);
  INode helper, k1, k2;
  Object dummy;
  helper.obj = &dummy, helper.kids = {&k1, &k2};
  f->pblock2->SetValue(pGuide, 0, &helper);
  f->pblock2->SetValue(pPlace, 0, int(onObjects));
  f->UpdateMesh(0);
  CHECK(f->NumberOfRenderMeshes() == 2);
  builds = f->builds;
  f->UpdateMesh(1); // helpers may be animated
  CHECK(f->builds == builds + 1);
  IParticleObjectExt pf;
  pf.p = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
  flow = &pf;
  f->pblock2->SetValue(pPlace, 0, int(onParticles));
  f->UpdateMesh(0);
  CHECK(f->NumberOfRenderMeshes() == 3);
  f->pblock2->SetValue(pPlace, 0, int(onSurface));
  ui->UpdateUI(0);

  // A change from a script or an undo reaches the open panel by itself.
  f->pblock2->SetValue(pStepX, 0, 7.f);
  for (wait.start(); wait.elapsed() < 600;)
    QApplication::processEvents();
  bool shown = false;
  for (auto *q : ui->findChildren<QDoubleSpinBox *>())
    shown |= q->value() == 7;
  CHECK(shown);
  INode stranger; // a wrong owner is ignored: the block knows its own
  ui->SetParamBlock(&stranger, f->pblock2);
  CHECK(press("Grass") && f->pblock2->GetFloat(pDensity, 0) == 20);
  // Nobody to talk to: nothing may crash.
  {
    int a1 = 0, a2 = 0;
    auto *lost = desc.CreateQtWidget(*f, *f->pblock2, 0, rollup, a1, a2);
    lost->SetParamBlock(nullptr, nullptr);
    for (auto *q : lost->findChildren<QAbstractButton *>())
        q->click();
    for (auto *q : lost->findChildren<QAction *>())
      q->trigger();
    for (auto *q : lost->findChildren<QSlider *>())
      q->setValue(5);
    lost->SetParamBlock(nullptr, nullptr);
    delete lost;
  }
  // Closing the panel in the middle of a pick.
  press("In viewport");
  CHECK(core.mode);
  delete ui;
  CHECK(!core.mode && accel == 0 && theHold.depth == 0);
  std::cout << "PASS plugin logic\n";
}
