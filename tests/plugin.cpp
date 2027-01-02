// Plugin logic against tests/maxstub (not the real SDK).
#include "../max/plugin.cpp"
#include <iostream>
#define CHECK(x)                                                               \
  if (!(x)) {                                                                  \
    std::cerr << "line " << __LINE__ << ": " #x "\n";                          \
    return 1;                                                                  \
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
  ui->SetParamBlock(f, f->pblock2);
  auto note = [&] { return ui->findChild<QLabel *>("note")->text(); };
  auto press = [&](const char *name) {
    for (auto *q : ui->findChildren<QPushButton *>())
      if (q->text() == name)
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
  CHECK(press("+ From list"));
  CHECK(f->pblock2->Count(pModels) == 2 && f->pblock2->Count(pWeights) == 2);
  CHECK(f->NumberOfRenderMeshes() == 500 && theHold.depth == 0);
  CHECK(ui->findChild<QLabel *>("count")->text() == "500 plants");

  // Materials: every sub-material kept, face ids point at the right one.
  CHECK(self.mtl && self.mtl->subs == (std::vector<Mtl *>{&bark, &leaves, &stone}));
  View v;
  BOOL del;
  Matrix3 tm;
  Interval valid;
  int trees = 0;
  for (int i = 0; i < 500; i++) {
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
  CHECK(del && one->getNumFaces() == trees * 2 + (500 - trees));
  CHECK(one->getNumMapVerts(1) == 1 + trees * 3);
  for (auto &t : one->maps[1].f)
    for (auto q : t.t)
      CHECK(int(q) < one->getNumMapVerts(1));
  Box3 box;
  f->pblock2->SetValue(pPreview, 0, 1);
  f->GetLocalBoundBox(0, &self, nullptr, box);
  CHECK(f->mesh.getNumFaces() == 5 * 12);
  for (auto p : one->vs)
    CHECK(p.x >= box.pmin.x && p.x <= box.pmax.x && p.y >= box.pmin.y &&
          p.y <= box.pmax.y && p.z >= box.pmin.z && p.z <= box.pmax.z);

  // Display modes never change the render.
  for (int mode : {dDots, dBoxes, dMesh}) {
    f->pblock2->SetValue(pDisplay, 0, mode);
    f->pblock2->SetValue(pPreview, 0, 100);
    f->UpdateMesh(0);
    CHECK(f->mesh.getNumFaces() == (mode == dDots    ? 500
                                    : mode == dBoxes ? 6000
                                                     : one->getNumFaces()));
    CHECK(f->NumberOfRenderMeshes() == 500);
  }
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
  auto *s = ui->findChildren<QSlider *>()[0];
  s->setSliderDown(true);
  for (int i = 10; i < 20; i++)
    s->setValue(i);
  s->setSliderDown(false);
  CHECK(theHold.accepted == undo + 1 && theHold.depth == 0);
  CHECK(f->pblock2->GetFloat(pWeights, 0, 0) == 19);

  // A material chosen by the artist is kept until Update materials.
  self.mtl = &stone;
  ui->findChildren<QToolButton *>()[0]->click();
  CHECK(f->pblock2->Count(pModels) == 1 && self.mtl == &stone);
  CHECK(press("Update materials") && self.mtl != &stone);
  f->UpdateMesh(0);
  CHECK(f->GetMultipleRenderMesh(0, &self, v, del, 0)->faces[0].id == 0);
  // Deleted model, limits and messages.
  f->pblock2->nt[pModels][0] = nullptr;
  f->pblock2->ping(pModels);
  ui->UpdateUI(0);
  CHECK(note() == "Add at least one model.");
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
  // Closing the panel in the middle of a pick.
  press("+ Pick");
  CHECK(core.mode);
  delete ui;
  CHECK(!core.mode && accel == 0 && theHold.depth == 0);
  std::cout << "PASS plugin logic\n";
}
