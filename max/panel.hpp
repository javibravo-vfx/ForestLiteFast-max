// The Modify panel, in plain Qt. It knows nothing about 3ds Max: it shows a
// PanelState and reports edits through PanelActions, so it can be built, tested
// and rendered without Max.
#pragma once
#include "params.hpp"
#include <QtWidgets>
#include <cmath>
#include <functional>
namespace flf {
struct PanelState {
  struct Model {
    QString name;
    double weight = 50;
  };
  QString terrain;
  std::vector<Model> models;
  double density = .05, spacing = 2.5, minScale = .8, maxScale = 1.2,
         rotation = 360, tilt = 3, align = 0, slope = 45, preview = 100;
  int seed = 42, display = dBoxes;
  QString count, note; // note = something the user should know
  QString pickHint;    // set while a pick is running
};
struct PanelActions {
  // drag: 0 = single edit, 1 = drag starts, 2 = dragging, 3 = drag ends
  std::function<void(Param, int index, double value, int drag)> set;
  std::function<void(const Preset &)> preset;
  std::function<void()> pickTerrain, pickModels, listModels, materials;
  std::function<void(int)> removeModel;
  std::function<void(bool)> typing; // a text field has the keyboard
};
inline const char *panelStyle = R"(
#flf {background:#383838;}
#flf QWidget {color:#d0d0d0; font-size:11px;}
#flf QFrame#card {background:#2e2e2e; border:1px solid #444; border-radius:4px;}
#flf QLabel {background:transparent; border:0;}
#flf QLabel#head {color:#4ec9c9; font-weight:600;}
#flf QLabel#name {color:#fff; font-size:12px; font-weight:600;}
#flf QLabel#count {color:#b4f4f1; background:#213c40; border-radius:3px; padding:1px 5px;}
#flf QLabel#note {color:#e0c060; background:#3a3420; border-radius:3px; padding:4px 6px;}
#flf QLabel#dim {color:#8c8c8c;}
#flf QPushButton {background:#3c3c3c; border:1px solid #505050; border-radius:3px; padding:3px 4px; min-width:0;}
#flf QPushButton:hover {border-color:#4ec9c9; color:#fff;}
#flf QPushButton:checked {background:#213c40; border-color:#459fa4; color:#b4f4f1;}
#flf QPushButton#main {background:#277d8a; border-color:#4ec9c9; color:#fff;}
#flf QToolButton {background:transparent; border:0; color:#9a9a9a; font-size:13px;}
#flf QToolButton:hover {color:#fff;}
#flf QAbstractSpinBox {background:#1f1f1f; border:1px solid #444; border-radius:3px; padding:1px 2px; selection-background-color:#277d8a;}
#flf QAbstractSpinBox:focus {border-color:#4ec9c9;}
#flf QSlider {background:transparent; min-height:16px;}
#flf QSlider::groove:horizontal {height:3px; background:#4a4a4a; border-radius:1px;}
#flf QSlider::sub-page:horizontal {background:#459fa4; border-radius:1px;}
#flf QSlider::handle:horizontal {background:#b0b0b0; width:9px; margin:-4px 0; border-radius:4px;}
#flf QSlider::handle:horizontal:hover {background:#fff;}
)";
// Scrolling the command panel must not change values under the mouse.
class NoWheel : public QObject {
public:
  using QObject::QObject;
  bool eventFilter(QObject *o, QEvent *e) override {
    if (e->type() != QEvent::Wheel)
      return QObject::eventFilter(o, e);
    e->ignore();
    return true;
  }
};
class Panel : public QWidget {
  struct Row {
    QSlider *slider = nullptr;
    QDoubleSpinBox *box = nullptr;
    double lo, hi, curve;
    int toSlider(double v) const {
      return int(std::lround(
          1000 * std::pow(std::clamp((v - lo) / (hi - lo), 0., 1.), 1 / curve)));
    }
    double toValue(int s) const {
      return lo + (hi - lo) * std::pow(s / 1000., curve);
    }
  };
  PanelActions act;
  PanelState state;
  NoWheel *noWheel = new NoWheel(this);
  std::map<Param, Row> rows;
  QLabel *count, *note, *empty;
  QPushButton *terrain, *pick;
  QVBoxLayout *list;
  std::vector<QWidget *> entries;
  std::vector<QLabel *> shares;
  std::vector<QSlider *> weightSliders;
  QSpinBox *seed;
  QButtonGroup *display;

  static QLabel *label(const QString &text, const char *name = "") {
    auto *l = new QLabel(text);
    l->setObjectName(name);
    return l;
  }
  static QPushButton *button(const QString &text, const QString &tip) {
    auto *b = new QPushButton(text);
    b->setToolTip(tip);
    b->setFocusPolicy(Qt::NoFocus);
    b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    return b;
  }
  QVBoxLayout *card(QVBoxLayout *root, const QString &title) {
    auto *f = new QFrame;
    f->setObjectName("card");
    auto *v = new QVBoxLayout(f);
    v->setContentsMargins(7, 5, 7, 7);
    v->setSpacing(4);
    v->addWidget(label(title, "head"));
    root->addWidget(f);
    return v;
  }
  void hookSpin(QAbstractSpinBox *b) {
    b->setButtonSymbols(QAbstractSpinBox::NoButtons);
    b->setKeyboardTracking(false);
    b->setFocusPolicy(Qt::ClickFocus);
    b->setAlignment(Qt::AlignRight);
    b->installEventFilter(noWheel);
    b->installEventFilter(this);
  }
  void hookSlider(QSlider *s, std::function<void(int drag)> send) {
    s->setFocusPolicy(Qt::NoFocus);
    s->installEventFilter(noWheel);
    connect(s, &QSlider::sliderPressed, this, [send] { send(1); });
    connect(s, &QSlider::sliderReleased, this, [send] { send(3); });
    connect(s, &QSlider::valueChanged, this,
            [s, send] { send(s->isSliderDown() ? 2 : 0); });
  }
  void row(QVBoxLayout *v, Param id, const QString &name, const QString &tip,
           double lo, double hi, double curve, int decimals,
           const QString &suffix) {
    Row r;
    r.lo = lo, r.hi = hi, r.curve = curve;
    r.slider = new QSlider(Qt::Horizontal);
    r.slider->setRange(0, 1000);
    r.slider->setMinimumWidth(40);
    r.box = new QDoubleSpinBox;
    r.box->setDecimals(decimals);
    r.box->setRange(lo, id == pDensity ? 1000 : id == pSpacing ? 1000 : hi);
    r.box->setSuffix(suffix);
    r.box->setFixedWidth(62);
    hookSpin(r.box);
    auto *h = new QHBoxLayout;
    h->setSpacing(5);
    auto *l = label(name);
    l->setFixedWidth(56);
    for (QWidget *w : {(QWidget *)l, (QWidget *)r.slider, (QWidget *)r.box}) {
      w->setToolTip(tip);
      h->addWidget(w);
    }
    v->addLayout(h);
    rows[id] = r;
    hookSlider(r.slider, [this, id](int drag) {
      auto &q = rows[id];
      double value = q.toValue(q.slider->value());
      {
        QSignalBlocker block(q.box);
        q.box->setValue(value);
      }
      act.set(id, 0, drag == 1 || drag == 3 ? q.box->value() : value, drag);
    });
    connect(r.box, &QDoubleSpinBox::valueChanged, this, [this, id](double x) {
      auto &q = rows[id];
      {
        QSignalBlocker block(q.slider);
        q.slider->setValue(q.toSlider(x));
      }
      act.set(id, 0, x, 0);
    });
  }
  void updateShares() {
    double sum = 0;
    for (auto *s : weightSliders)
      sum += s->value();
    for (size_t i = 0; i < shares.size(); i++)
      shares[i]->setText(
          QString("%1%").arg(sum ? std::lround(100 * weightSliders[i]->value() / sum) : 0));
  }
  void rebuildModels() {
    for (auto *w : entries) {
      list->removeWidget(w);
      w->hide();
      w->deleteLater();
    }
    entries.clear(), shares.clear(), weightSliders.clear();
    for (size_t i = 0; i < state.models.size(); i++) {
      auto *w = new QWidget;
      auto *g = new QGridLayout(w);
      g->setContentsMargins(0, 0, 0, 0);
      g->setHorizontalSpacing(5);
      g->setVerticalSpacing(0);
      auto *name = label({});
      name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
      name->setText(QFontMetrics(font()).elidedText(state.models[i].name,
                                                    Qt::ElideMiddle, 140));
      name->setToolTip(state.models[i].name);
      auto *x = new QToolButton;
      x->setText(QString(QChar(0x00D7)));
      x->setToolTip("Remove this model");
      x->setFocusPolicy(Qt::NoFocus);
      auto *s = new QSlider(Qt::Horizontal);
      s->setRange(0, 100);
      s->setValue(int(std::lround(state.models[i].weight)));
      s->setToolTip("How much of the scatter uses this model");
      auto *share = label({}, "dim");
      share->setFixedWidth(30);
      share->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
      g->addWidget(name, 0, 0);
      g->addWidget(x, 0, 1, Qt::AlignRight);
      g->addWidget(s, 1, 0);
      g->addWidget(share, 1, 1);
      list->addWidget(w);
      entries.push_back(w), shares.push_back(share), weightSliders.push_back(s);
      hookSlider(s, [this, s, i](int drag) {
        updateShares();
        act.set(pWeights, int(i), s->value(), drag);
      });
      connect(x, &QToolButton::clicked, this,
              [this, i] { act.removeModel(int(i)); });
    }
    empty->setVisible(state.models.empty());
    updateShares();
  }

public:
  Panel(PanelActions a, QWidget *parent = nullptr)
      : QWidget(parent), act(std::move(a)) {
    setObjectName("flf");
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(panelStyle);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(4, 5, 4, 5);
    root->setSpacing(5);
    auto *top = new QHBoxLayout;
    top->addWidget(label("Forest Lite Fast", "name"));
    top->addStretch();
    top->addWidget(count = label("0", "count"));
    count->setToolTip("Plants in the render");
    root->addLayout(top);
    root->addWidget(note = label({}, "note"));
    note->setWordWrap(true);

    auto *v = card(root, "Models");
    v->addWidget(empty = label("Add the plants to scatter.", "dim"));
    v->addLayout(list = new QVBoxLayout);
    list->setSpacing(3);
    auto *h = new QHBoxLayout;
    h->setSpacing(4);
    h->addWidget(pick = button("+ Pick", "Click models in the viewport. "
                                         "Right-click to finish"));
    auto *byName = button("+ From list", "Choose several by name");
    h->addWidget(byName);
    v->addLayout(h);
    connect(pick, &QPushButton::clicked, this, [this] { act.pickModels(); });
    connect(byName, &QPushButton::clicked, this, [this] { act.listModels(); });

    v = card(root, "Surface");
    v->addWidget(terrain = button({}, "The object to plant on"));
    connect(terrain, &QPushButton::clicked, this, [this] { act.pickTerrain(); });
    row(v, pSlope, "Slope", "Maximum slope. Steeper areas stay empty", 0, 180, 1, 0,
        QString(QChar(0x00B0)));

    v = card(root, "Look");
    h = new QHBoxLayout;
    h->setSpacing(4);
    for (auto &p : presets) {
      auto *b = button(p.name, "Start from these values");
      h->addWidget(b);
      connect(b, &QPushButton::clicked, this,
              [this, chosen = &p] { act.preset(*chosen); });
    }
    v->addLayout(h);
    row(v, pDensity, "Density", "Plants per square metre", 0, 50, 4, 3, "/m²");
    row(v, pSpacing, "Spacing", "Minimum distance between plants. 0 = off", 0,
        20, 2, 2, " m");
    auto *sep = new QWidget;
    sep->setFixedHeight(2);
    v->addWidget(sep);
    row(v, pMinScale, "Scale min", "Smallest plant", .01, 5, 2, 2, "x");
    row(v, pMaxScale, "Scale max", "Biggest plant", .01, 5, 2, 2, "x");
    row(v, pRotation, "Rotation", "Random turn", 0, 360, 1, 0,
        QString(QChar(0x00B0)));
    row(v, pTilt, "Tilt", "Random lean", 0, 90, 1.5, 0, QString(QChar(0x00B0)));
    row(v, pAlign, "Align", "0 = straight up, 100 = follow the surface", 0, 100,
        1, 0, "%");
    h = new QHBoxLayout;
    h->setSpacing(5);
    auto *l = label("Seed");
    l->setFixedWidth(56);
    h->addWidget(l);
    auto *shuffle = button("Shuffle", "Try another arrangement");
    h->addWidget(shuffle, 1);
    h->addWidget(seed = new QSpinBox);
    seed->setRange(0, 100000000);
    seed->setFixedWidth(62);
    hookSpin(seed);
    connect(seed, &QSpinBox::valueChanged, this,
            [this](int s) { act.set(pSeed, 0, s, 0); });
    connect(shuffle, &QPushButton::clicked, this, [this] {
      seed->setValue(int(QRandomGenerator::global()->bounded(100000)));
    });
    v->addLayout(h);

    v = card(root, "Display");
    h = new QHBoxLayout;
    h->setSpacing(4);
    display = new QButtonGroup(this);
    const char *tips[] = {"Fastest", "Real size, light", "Full models"};
    int id = 0;
    for (auto *name : {"Dots", "Boxes", "Mesh"}) {
      auto *b = button(name, tips[id]);
      b->setCheckable(true);
      display->addButton(b, id++);
      h->addWidget(b);
    }
    connect(display, &QButtonGroup::idClicked, this,
            [this](int i) { act.set(pDisplay, 0, i, 0); });
    v->addLayout(h);
    row(v, pPreview, "Show", "Viewport only. The render is always complete", 1,
        100, 1, 0, "%");
    auto *mats = button("Update materials",
                        "Builds one material from the materials of the models");
    connect(mats, &QPushButton::clicked, this, [this] { act.materials(); });
    v->addWidget(mats);
    rebuildModels();
  }
  bool eventFilter(QObject *o, QEvent *e) override {
    if (act.typing && (e->type() == QEvent::FocusIn || e->type() == QEvent::FocusOut))
      act.typing(e->type() == QEvent::FocusIn);
    return QWidget::eventFilter(o, e);
  }
  // Shows new values without reporting them as edits.
  void show(const PanelState &next) {
    bool rebuilt = next.models.size() != state.models.size();
    for (size_t i = 0; !rebuilt && i < next.models.size(); i++)
      rebuilt = next.models[i].name != state.models[i].name;
    state = next;
    if (rebuilt)
      rebuildModels();
    for (size_t i = 0; i < state.models.size(); i++) {
      QSignalBlocker block(weightSliders[i]);
      if (!weightSliders[i]->isSliderDown())
        weightSliders[i]->setValue(int(std::lround(state.models[i].weight)));
    }
    updateShares();
    for (auto [id, value] : std::initializer_list<std::pair<Param, double>>{
             {pDensity, state.density}, {pSpacing, state.spacing},
             {pMinScale, state.minScale}, {pMaxScale, state.maxScale},
             {pRotation, state.rotation}, {pTilt, state.tilt},
             {pAlign, state.align}, {pSlope, state.slope},
             {pPreview, state.preview}}) {
      auto &r = rows[id];
      QSignalBlocker a(r.slider), b(r.box);
      if (!r.slider->isSliderDown())
        r.slider->setValue(r.toSlider(value));
      r.box->setValue(value);
    }
    {
      QSignalBlocker block(seed);
      seed->setValue(state.seed);
    }
    if (auto *b = display->button(state.display))
      b->setChecked(true);
    bool none = state.terrain.isEmpty();
    terrain->setText(none ? QString("Pick surface")
                          : QFontMetrics(font()).elidedText(
                                state.terrain, Qt::ElideMiddle, 150));
    terrain->setToolTip(none ? "The object to plant on"
                             : state.terrain + "\nClick to change it");
    // Highlight the next thing to do on an empty Forest.
    terrain->setObjectName(none ? "main" : "");
    pick->setObjectName(!none && state.models.empty() ? "main" : "");
    for (QWidget *w : {(QWidget *)terrain, (QWidget *)pick}) {
      w->style()->unpolish(w);
      w->style()->polish(w);
    }
    count->setText(state.count);
    QString text = state.pickHint.isEmpty() ? state.note : state.pickHint;
    note->setText(text);
    note->setVisible(!text.isEmpty());
  }
};
} // namespace flf
