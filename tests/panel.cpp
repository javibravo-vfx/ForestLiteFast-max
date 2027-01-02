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
  if (argc > 2) { // what 3ds Max does to plain Qt controls at 150%
    QFont f = app.font();
    f.setPixelSize(17);
    app.setFont(f);
    app.setStyleSheet("QAbstractSpinBox {min-height:34px;} QPushButton "
                      "{min-height:28px; padding:6px;} QToolButton {padding:6px;}");
  }
  struct Edit {
    Param id;
    int index;
    double value;
    int drag;
  };
  std::vector<Edit> edits;
  std::vector<std::pair<Param, double>> many;
  std::vector<Param> picked, cleared;
  int removed = -1, species = 0;
  PanelActions a;
  a.set = [&](Param p, int i, double v, int d) { edits.push_back({p, i, v, d}); };
  a.setMany = [&](auto v) { many = v; };
  a.pick = [&](Param p) { picked.push_back(p); };
  a.clear = [&](Param p) { cleared.push_back(p); };
  a.listModels = a.materials = [] {};
  int brush = -9, brushModel = -9;
  const Mix *mixed = nullptr;
  a.brush = [&](int t, int m) { brush = t, brushModel = m; };
  a.clearPaint = [](bool) {};
  a.mix = [&](const Mix &m) { mixed = &m; };
  a.addPlant = [&](int k) { species = k; };
  a.removeModel = [&](int i) { removed = i; };
  Panel p(a, nullptr, "0.9.0");
  PanelState s;
  s.values = {{pDensity, .05}, {pSpacing, 2.5}, {pMinScale, .8}, {pMaxScale, 1.2},
              {pRotation, 360}, {pTilt, 3}, {pAlign, 0}, {pSlope, 45},
              {pPreview, 100}, {pSeed, 42}, {pDisplay, dBoxes}, {pPattern, 0},
              {pField, 0}, {pStepX, 2}, {pStepY, 2}, {pAngle, 0}, {pJitter, 0},
              {pFieldSize, 5}, {pPlace, 0}, {pStep, 2}, {pSide, 0}, {pBrush, 2},
              {pFar, 20}, {pMinSlope, 0}, {pUseHeight, 0}, {pLow, 0}, {pHigh, 100},
              {pHandOnly, 0}, {pPaintGap, 2}, {pStick, 1}, {pBase, 0}, {pFollow, 0},
              {pBladeWidth, 0}, {pBend, 1}, {pDry, -1}, {pInvert, 0}};
  s.count = "0 plants";
  s.note = "Pick a surface and at least one model.";
  p.show(s);
  auto shot = [&](const char *name) {
    if (argc < 2)
      return;
    p.setFixedWidth(px(194));
    p.setVisible(true);
    for (int i = 0; i < 3; i++) {
      QApplication::processEvents();
      p.adjustSize();
    }
    QPixmap out(QSize(p.width(), p.height()) * (uiScale > 1 ? 1 : 2));
    out.setDevicePixelRatio(uiScale > 1 ? 1 : 2);
    p.render(&out);
    out.save(QString(argv[1]) + "/" + name);
  };
  auto press = [&](const QString &text) {
    for (auto *b : p.findChildren<QAbstractButton *>())
      if (b->text() == text || b->text().endsWith("  " + text) ||
          b->toolTip().startsWith(text + "\n"))
        return b->click(), true;
    return false;
  };
  shot("empty.png");
  CHECK(edits.empty());
  s.terrain = "Terrain_Hill_01";
  s.models = {{"Pine_A", 60}, {"Birch", 30}, {"Rock_Mossy_LongName_v003", 10}};
  s.count = "1,240 plants";
  s.note.clear();
  p.show(s);
  CHECK(edits.empty()); // showing values is never an edit
  shot("ready.png");

  // Every typed value is sent once, exactly and for the right model.
  for (auto *b : p.findChildren<QDoubleSpinBox *>()) {
    edits.clear();
    if (b->specialValueText() == "auto" && b->value() == b->minimum())
      CHECK(b->text() == "auto");
    double v = b->value() == 2 ? 3 : 2;
    b->setValue(v);
    CHECK(edits.size() == 1 && edits[0].value == v && edits[0].drag == 0);
  }
  p.show(s);
  edits.clear();
  auto *first = p.findChildren<QSlider *>()[0];
  first->setSliderDown(true);
  first->setValue(20);
  first->setSliderDown(false);
  CHECK(edits.size() == 3 && edits[0].drag == 1 && edits[1].drag == 2 &&
        edits[2].drag == 3);
  edits.clear();
  QWheelEvent wheel({5, 5}, {5, 5}, {}, {0, 120}, Qt::NoButton, Qt::NoModifier,
                    Qt::NoScrollPhase, false);
  for (auto *x : p.findChildren<QSlider *>())
    QApplication::sendEvent(x, &wheel);
  for (auto *x : p.findChildren<QDoubleSpinBox *>())
    QApplication::sendEvent(x, &wheel);
  CHECK(edits.empty());

  // Typing like a person: key by key, with a refresh in the middle.
  p.setVisible(true);
  QApplication::processEvents();
  auto type = [&](QDoubleSpinBox *b, const QString &keys, int last) {
    edits.clear();
    b->setFocus();
    QFocusEvent in(QEvent::FocusIn, Qt::MouseFocusReason);
    QApplication::sendEvent(b, &in);
    b->selectAll();
    for (QChar k : keys) {
      QKeyEvent down(QEvent::KeyPress, k == ',' ? Qt::Key_Comma : Qt::Key_0, Qt::NoModifier, k);
      QApplication::sendEvent(b, &down);
      p.show(s); // the scene refreshes the panel all the time
      QApplication::processEvents();
    }
    QKeyEvent end(QEvent::KeyPress, last, Qt::NoModifier, last == Qt::Key_Return ? "\r" : "");
    QApplication::sendEvent(b, &end);
  };
  QDoubleSpinBox *density = nullptr, *tilt = nullptr;
  for (auto *b : p.findChildren<QDoubleSpinBox *>()) {
    if (b->suffix() == "/m²")
      density = b;
    if (b->parentWidget()->toolTip() == "Random lean")
      tilt = b;
  }
  CHECK(density && tilt && density->text() == "0.05/m²");
  for (auto [keys, want] : {std::pair{"0.2", .2}, {"0,35", .35}, {"12", 12.}, {".5", .5}, {"0.005", .005}}) {
    type(density, keys, Qt::Key_Return);
    CHECK(edits.size() == 1 && std::abs(edits[0].value - want) < 1e-9);
    CHECK(!density->hasFocus());
    p.show(s);
  }
  type(density, "0", Qt::Key_Return);
  CHECK(edits.size() == 1 && edits[0].value == 0 && density->text() == "0/m²");
  p.show(s);
  type(tilt, "0", Qt::Key_Return);
  CHECK(edits.size() == 1 && edits[0].value == 0);
  p.show(s);
  type(density, "7", Qt::Key_Escape); // never mind
  CHECK(edits.empty() && density->text() == "0.05/m²");
  type(density, "1x2", Qt::Key_Return); // letters are ignored
  CHECK(edits.size() == 1 && edits[0].value == 12);
  p.show(s);

  // No text or value may change the width 3ds Max sees, nor the height while
  // dragging.
  const QSize hint = p.sizeHint();
  PanelState big = s;
  big.count = "1,000,000 plants";
  big.values[pDensity] = 999;
  p.showLive(big);
  CHECK(p.sizeHint() == hint);
  p.show(big);
  CHECK(p.sizeHint() == hint);
  big.note = "The whole surface is outside the slope limits, or its normals point down.";
  p.show(big);
  CHECK(p.sizeHint().width() == hint.width());
  const int tall = p.sizeHint().height();
  for (int w : {180, 260, 400, 700}) {
    p.resize(px(w), 900);
    QApplication::processEvents();
    CHECK(p.sizeHint().height() == tall && p.sizeHint().width() == hint.width());
  }
  p.show(s);

  // Presets and patterns.
  CHECK(press("Grass") && many.size() == 7 && many[0].second == 20);
  CHECK(press("Hex"));
  std::map<Param, double> set(many.begin(), many.end());
  CHECK(int(set[pPattern]) == patStaggered && set[pRotation] == 0 && set[pStepX] == 2);
  for (auto &[k, v] : set)
    s.values[k] = v;
  p.show(s);
  auto tile = [&](const char *name) {
    for (auto *b : p.findChildren<QToolButton *>("tile"))
      if (b->text() == name)
        return b->isChecked();
    return false;
  };
  CHECK(tile("Hex") && !tile("Stagger"));
  CHECK(press("Voronoi"));
  set = {many.begin(), many.end()};
  CHECK(set[pPattern] == 0 && int(set[pField]) == fVoronoi && set[pRotation] == 360);
  for (auto &[k, v] : set)
    s.values[k] = v;

  // Model rows.
  for (auto *b : p.findChildren<QPushButton *>("entry"))
    if (b->toolTip().startsWith("Pine_A"))
      b->click();
  edits.clear();
  auto tools = p.findChildren<QToolButton *>();
  for (auto *b : tools)
    if (b->toolTip().startsWith("Use this model")) {
      b->click();
      break;
    }
  CHECK(edits.size() == 1 && edits[0].id == pMutes && edits[0].value == 1);
  for (auto *b : tools)
    if (b->toolTip() == "Remove this model")
      b->click();
  CHECK(removed == 2);
  for (auto *b : tools)
    if (b->toolTip().startsWith("Add Birch"))
      b->click();
  CHECK(species == speciesCount);
  CHECK(press("Jungle") && mixed == &mixes[1]);
  CHECK(press("Erase") && brush == tErase);
  s.tool = tErase;
  p.show(s);
  CHECK(press("Erase") && brush == tNone); // again = stop
  auto *combo = p.findChild<QComboBox *>();
  CHECK(combo->count() == 4);
  combo->setCurrentIndex(3);
  CHECK(press("Add") && brush == tAdd && brushModel == 2);
  s.tool = tNone;

  // Everything open.
  s.models[1].muted = true;
  s.includes = 2;
  s.image = "density_map.png";
  s.camera = "Cam_Shot_010";
  s.painted = 34, s.erased = 12;
  s.tool = tAdd;
  s.models[0].grass = true;
  Filters f;
  f.kind = fVoronoi, f.size = 12;
  Config c;
  c.density = .15;
  c.weights = {60, 0, 10};
  auto r = generate({{{0, 0, 0}, {120, 0, 0}, {120, 60, 0}},
                     {{0, 0, 0}, {120, 60, 0}, {0, 60, 0}}}, c, {}, f);
  s.bounds = {0, 0, 120, 60};
  for (auto &i : r.items)
    s.dots.push_back({{i.m[9], i.m[10]}, int(i.model)});
  p.show(s);
  for (auto *name : {"Pattern", "Areas", "Animation", "Advanced", "About"})
    CHECK(press(name));
  CHECK(tile("Voronoi"));
  shot("open.png");
  CHECK(press("Path") && edits.back().id == pPlace && edits.back().value == 1);
  for (auto *b : p.findChildren<QPushButton *>()) // its text may be shortened
    if (b->toolTip().startsWith("Plants grow only inside"))
      b->click();
  CHECK(!picked.empty() && picked.back() == pInclude);
  std::cout << "PASS panel\n";
}
