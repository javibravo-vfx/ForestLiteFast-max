// Panel checks without 3ds Max. With a folder as argument it also saves PNGs.
#include "panel.hpp"
#include <iostream>
using namespace flf;
#define CHECK(x)                                                               \
  if (!(x)) {                                                                  \
    std::cerr << "line " << __LINE__ << ": " #x "\n";                          \
    return 1;                                                                  \
  }
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  struct Edit {
    Param id;
    int index;
    double value;
    int drag;
  };
  std::vector<Edit> edits;
  int removed = -1, picks = 0;
  const Preset *chosen = nullptr;
  PanelActions a;
  a.set = [&](Param p, int i, double v, int d) { edits.push_back({p, i, v, d}); };
  a.preset = [&](const Preset &p) { chosen = &p; };
  a.pickTerrain = [&] { picks++; };
  a.pickModels = a.listModels = a.materials = [] {};
  a.removeModel = [&](int i) { removed = i; };
  Panel p(a);
  PanelState s;
  s.count = "0";
  s.note = "Pick a surface and at least one model.";
  p.show(s);
  auto shot = [&](const char *name) {
    if (argc < 2)
      return;
    p.setFixedWidth(224);
    p.adjustSize();
    p.ensurePolished();
    QPixmap px(QSize(p.width() * 2, p.height() * 2));
    px.setDevicePixelRatio(2);
    p.render(&px);
    px.save(QString(argv[1]) + "/" + name);
  };
  shot("empty.png");
  CHECK(edits.empty());
  s.terrain = "Terrain_Hill_01";
  s.models = {{"Pine_A", 60}, {"Pine_B", 30}, {"Birch_Young_LongName_v003", 10}};
  s.count = "12,480 plants";
  s.note.clear();
  p.show(s);
  CHECK(edits.empty()); // showing values is never an edit
  shot("ready.png");
  s.note = "No room for more plants: lower Spacing or Density.";
  p.show(s);
  shot("note.png");
  auto sliders = p.findChildren<QSlider *>();
  auto boxes = p.findChildren<QDoubleSpinBox *>();
  for (auto *b : boxes) { // typed value is sent once and exactly
    edits.clear();
    double v = b->value() == 2 ? 3 : 2;
    b->setValue(v);
    CHECK(edits.size() == 1 && edits[0].value == v && edits[0].drag == 0);
  }
  p.show(s);
  edits.clear();
  auto *first = sliders[0];
  first->setSliderDown(true);
  first->setValue(20);
  first->setSliderDown(false);
  CHECK(edits.size() == 3 && edits[0].drag == 1 && edits[1].drag == 2 &&
        edits[2].drag == 3);
  edits.clear();
  QWheelEvent wheel({5, 5}, {5, 5}, {}, {0, 120}, Qt::NoButton, Qt::NoModifier,
                    Qt::NoScrollPhase, false);
  for (auto *x : sliders)
    QApplication::sendEvent(x, &wheel);
  for (auto *x : boxes)
    QApplication::sendEvent(x, &wheel);
  CHECK(edits.empty());
  p.findChildren<QToolButton *>()[1]->click();
  CHECK(removed == 1);
  for (auto *b : p.findChildren<QPushButton *>()) {
    if (b->text() == "Grass")
      b->click();
    if (b->toolTip().startsWith(s.terrain)) // the text may be shortened
      b->click();
  }
  CHECK(chosen == &presets[1]);
  CHECK(picks == 1);
  std::cout << "PASS panel\n";
}
