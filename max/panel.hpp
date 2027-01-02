// The Modify panel, in plain Qt. It knows nothing about 3ds Max: it shows a
// PanelState and reports edits through PanelActions, so it can be built, tested
// and rendered without Max.
#pragma once
#include "filters.hpp"
#include "params.hpp"
#include "plants.hpp"
#include "logo.inl"
#include <QtWidgets>
#include <cmath>
#include <functional>
namespace flf {
// 3ds Max does not let Qt scale its windows, so every size in this file is
// written for 100% and multiplied by the scale of the display.
inline double uiScale = 1;
inline int px(double v) { return int(std::lround(v * uiScale)); }
inline void readScale() {
  const double font = QFontInfo(QApplication::font()).pixelSize() / 11.;
  const auto *screen = QGuiApplication::primaryScreen();
  const double dpi = screen ? screen->logicalDotsPerInchX() / 96 : 1;
  uiScale = std::clamp(std::max(font, dpi), 1., 4.);
}
struct PanelState {
  struct Model {
    QString name;
    double weight = 50, patch = 0, height = 0, least = 0, most = 0;
    bool muted = false, grass = false;
  };
  QString terrain, guide, camera, image;
  std::vector<Model> models;
  int includes = 0, excludes = 0, painted = 0, erased = 0;
  int tool = tNone; // brush in use
  std::map<Param, double> values; // every plain number
  QString count, note;            // note = something the user should know
  QString pickHint;               // set while a pick is running
  std::vector<std::pair<QPointF, int>> dots; // seen from above, by model
  QRectF bounds;                             // of the surface
};
struct PanelActions {
  // drag: 0 = single edit, 1 = drag starts, 2 = dragging, 3 = drag ends
  std::function<void(Param, int index, double value, int drag)> set;
  std::function<void(std::vector<std::pair<Param, double>>)> setMany;
  std::function<void(Param)> pick, clear; // nodes and image
  std::function<void()> listModels, materials;
  std::function<void(int tool, int model)> brush; // model -1 = mix of all
  std::function<void(bool erased)> clearPaint;
  std::function<void(int species)> addPlant;
  std::function<void(const Mix &)> mix;
  std::function<void(int)> removeModel;
  std::function<void(bool)> typing; // a text field has the keyboard
  std::function<void()> resized;    // a section was folded or unfolded
};
inline QColor modelColor(int i) {
  static const QColor c[] = {"#4ec9c9", "#e0c060", "#88c870", "#e08cc0",
                             "#8aa8f0", "#e0885c", "#b894e8", "#c8c8c8"};
  return c[i % 8];
}
inline const char *panelStyle = R"(
#flf {background:#383838;}
#flf QWidget {color:#d0d0d0; font-size:11px; font-weight:400;}
#flf QFrame#card {background:#2e2e2e; border:1px solid #444; border-radius:4px;}
#flf QFrame#model {background:#353535; border:1px solid #4a4a4a; border-radius:4px;}
#flf QFrame#line {background:#444; border:0; max-height:1px;}
#flf QLabel {background:transparent; border:0;}
#flf QLabel#head {color:#4ec9c9; font-weight:600;}
#flf QLabel#count {color:#b4f4f1; background:#213c40; border-radius:3px; padding:1px 5px;}
#flf QLabel#note {color:#e0c060; background:#3a3420; border-radius:3px; padding:4px 6px;}
#flf QLabel#dim {color:#8c8c8c;}
#flf QPushButton {background:#3c3c3c; border:1px solid #505050; border-radius:3px; padding:0 2px; min-width:0; min-height:22px; max-height:22px;}
#flf QPushButton:hover {border-color:#4ec9c9; color:#fff;}
#flf QPushButton:checked {background:#213c40; border-color:#459fa4; color:#b4f4f1;}
#flf QPushButton#main {background:#277d8a; border-color:#4ec9c9; color:#fff;}
#flf QToolButton {background:transparent; border:0; padding:0; margin:0;  color:#9a9a9a; font-size:13px;}
#flf QToolButton:hover {color:#fff;}
#flf QPushButton#fold {background:transparent; border:0; color:#4ec9c9; font-weight:600; text-align:left; padding:0; min-height:16px; max-height:16px;}
#flf QPushButton#fold:hover {color:#b4f4f1;}
#flf QPushButton#entry {background:transparent; border:0; text-align:left; padding:0; min-height:16px; max-height:16px;}
#flf QPushButton#entry:hover {color:#fff;}
#flf QToolButton#trash {border:1px solid #505050; border-radius:3px; background:#3c3c3c;}
#flf QToolButton#trash:hover {border-color:#e06060; background:#4a2c2c;}
#flf QPushButton#link {background:transparent; border:0; color:#4ec9c9; text-align:left;}
#flf QPushButton#link:hover {color:#b4f4f1;}
#flf QLabel#title {color:#fff; font-size:13px; font-weight:600;}
#flf QPushButton:disabled {color:#707070; border-color:#444;}
#flf QComboBox {background:#1f1f1f; border:1px solid #444; border-radius:3px; padding:0 4px; min-height:20px; max-height:20px;}
#flf QComboBox::drop-down {border:0; width:14px;}
#flf QToolButton#tile {background:#1f1f1f; border:1px solid #444; border-radius:3px; color:#b0b0b0; font-size:9px; padding:2px 0; min-height:44px; max-height:44px;}
#flf QToolButton#tile:hover {border-color:#4ec9c9; color:#fff;}
#flf QToolButton#tile:checked {background:#213c40; border-color:#4ec9c9; color:#b4f4f1;}
#flf QCheckBox {background:transparent; spacing:5px;}
#flf QCheckBox::indicator {width:11px; height:11px; background:#1f1f1f; border:1px solid #555; border-radius:2px;}
#flf QCheckBox::indicator:checked {background:#4ec9c9; border-color:#4ec9c9;}
#flf QAbstractSpinBox {background:#1f1f1f; border:1px solid #444; border-radius:3px; padding:0 3px; margin:0; min-width:50px; max-width:50px; min-height:18px; max-height:18px; selection-background-color:#277d8a;}
#flf QAbstractSpinBox:focus {border-color:#4ec9c9;}
#flf QSlider {background:transparent; min-height:16px; max-height:16px;}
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
// A number box that is easy to type in: dot or comma, no padding zeros, the
// whole number selected on click, Enter to apply and Esc to go back.
class NumberBox : public QDoubleSpinBox {
  QString number(QString text) const {
    if (!specialValueText().isEmpty() && text == specialValueText())
      return QString::number(minimum());
    if (!suffix().isEmpty() && text.endsWith(suffix()))
      text.chop(suffix().size());
    return text.trimmed().replace(',', '.');
  }

public:
  NumberBox() {
    setButtonSymbols(QAbstractSpinBox::NoButtons);
    setKeyboardTracking(false);
    setFocusPolicy(Qt::ClickFocus);
    setAlignment(Qt::AlignRight);
  }
  bool typing() const { return hasFocus() && lineEdit()->isModified(); }
  QString textFromValue(double v) const override {
    QString t = QString::number(v, 'f', decimals());
    if (t.contains('.')) {
      while (t.endsWith('0'))
        t.chop(1);
      if (t.endsWith('.'))
        t.chop(1);
    }
    return t == "-0" ? "0" : t;
  }
  double valueFromText(const QString &text) const override {
    bool ok = false;
    const double v = number(text).toDouble(&ok);
    return ok ? std::clamp(v, minimum(), maximum()) : value();
  }
  QValidator::State validate(QString &text, int &) const override {
    static const QRegularExpression partial("^-?\\d*\\.?\\d*$");
    if (!specialValueText().isEmpty() && text == specialValueText())
      return QValidator::Acceptable;
    const QString t = number(text);
    if (!partial.match(t).hasMatch())
      return QValidator::Invalid;
    bool ok = false;
    t.toDouble(&ok);
    return ok ? QValidator::Acceptable : QValidator::Intermediate;
  }
  void fixup(QString &text) const override { text = textFromValue(value()) + suffix(); }
  void mousePressEvent(QMouseEvent *e) override {
    const bool first = !hasFocus();
    QDoubleSpinBox::mousePressEvent(e);
    if (first)
      selectAll();
  }
  void focusInEvent(QFocusEvent *e) override {
    QDoubleSpinBox::focusInEvent(e);
    QTimer::singleShot(0, this, [this] {
      if (hasFocus() && !lineEdit()->isModified())
        selectAll();
    });
  }
  void keyPressEvent(QKeyEvent *e) override {
    if (e->key() == Qt::Key_Escape) {
      lineEdit()->setText(value() == minimum() && !specialValueText().isEmpty()
                              ? specialValueText()
                              : textFromValue(value()) + suffix());
      lineEdit()->setModified(false);
      clearFocus();
    } else if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) {
      interpretText();
      lineEdit()->setModified(false);
      clearFocus(); // give the keyboard back to 3ds Max
    } else
      QDoubleSpinBox::keyPressEvent(e);
  }
};
// The scatter seen from above, one color per model.
class TopView : public QWidget {
  std::vector<std::pair<QPointF, int>> dots;
  QRectF area;

public:
  TopView() { setFixedHeight(px(96)); }
  void show(const PanelState &s) {
    dots = s.dots, area = s.bounds;
    update();
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QColor("#444"));
    p.setBrush(QColor("#1f1f1f"));
    p.drawRoundedRect(QRectF(rect()).adjusted(.5, .5, -.5, -.5), 3, 3);
    if (dots.empty() || (area.width() <= 0 && area.height() <= 0)) {
      p.setPen(QColor("#8c8c8c"));
      p.drawText(rect(), Qt::AlignCenter, "Top view");
      return;
    }
    const double k = std::min((width() - px(12)) / std::max(area.width(), 1e-9),
                              (height() - px(12)) / std::max(area.height(), 1e-9));
    const double size =
        (dots.size() > 800 ? .9 : dots.size() > 200 ? 1.3 : 2) * uiScale;
    p.setPen(Qt::NoPen);
    for (auto &[d, model] : dots) {
      p.setBrush(modelColor(model));
      p.drawEllipse(QPointF(width() / 2. + (d.x() - area.center().x()) * k,
                            height() / 2. - (d.y() - area.center().y()) * k),
                    size, size);
    }
  }
};
// Small line icons, drawn so they stay sharp at any scale.
inline QIcon icon(const QString &what, QColor color = "#d0d0d0") {
  QPixmap out1(QSize(16, 16) * 2 * uiScale);
  out1.setDevicePixelRatio(2 * uiScale);
  out1.fill(Qt::transparent);
  QPainter p(&out1);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(QPen(color, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  if (what == "trash") {
    p.drawLine(QPointF(3, 4.5), QPointF(13, 4.5));
    p.drawPolyline(QPolygonF({{6, 4.5}, {6, 2.8}, {10, 2.8}, {10, 4.5}}));
    p.drawPolyline(QPolygonF({{4.2, 4.5}, {4.9, 13.5}, {11.1, 13.5}, {11.8, 4.5}}));
    p.drawLine(QPointF(6.8, 7), QPointF(6.9, 11));
    p.drawLine(QPointF(9.2, 7), QPointF(9.1, 11));
  } else if (what == "on" || what == "off") {
    p.setBrush(what == "on" ? QBrush(color) : QBrush(Qt::NoBrush));
    p.drawRoundedRect(QRectF(2.5, 2.5, 11, 11), 2.5, 2.5);
    if (what == "on") {
      p.setPen(QPen(QColor("#1f1f1f"), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
      p.drawPolyline(QPolygonF({{5, 8.2}, {7.2, 10.4}, {11, 5.8}}));
    }
  }
  p.end();
  out1.setDevicePixelRatio(2);
  return QIcon(out1);
}
// A side view of the real plant.
inline QPixmap plantPicture(int species) {
  const QSize size(40, 30);
  QPixmap out1(size * 2 * uiScale);
  out1.setDevicePixelRatio(2 * uiScale);
  out1.fill(Qt::transparent);
  const Plant plant = grow(species, 0, isTree(species));
  double top = 0, wide = 0;
  for (auto v : plant.vertices)
    top = std::max(top, v.z), wide = std::max(wide, std::abs(v.x));
  const double k = std::min(28 / top, 19 / std::max(wide, 1e-9));
  QPainter p(&out1);
  p.setRenderHint(QPainter::Antialiasing);
  static const QColor colors[] = {"#6fa84a", "#93c45e", "#d0b068",
                                  "#8a6a4c", "#5b9a48", "#d8d4c8"};
  for (auto &f : plant.faces) {
    auto at = [&](int i) {
      auto v = plant.vertices[size_t(i)];
      return QPointF(20 + v.x * k, 29 - v.z * k);
    };
    p.setPen(QPen(colors[f.id % 6], isTree(species) ? .25 : .45));
    p.setBrush(colors[f.id % 6]);
    p.drawPolygon(QPolygonF({at(f.a), at(f.b), at(f.c)}));
  }
  p.end();
  out1.setDevicePixelRatio(2);
  return out1;
}
// Thumbnails come from the real scatter, not from drawings.
inline QPixmap recipePicture(const Recipe &r, double ratio) {
  Config c;
  c.density = 1, c.limit = 400;
  Pattern g{r.pattern, double(r.stepX) / 2, double(r.stepY) / 2, 0, 0};
  Filters f;
  f.kind = r.field, f.size = 3.2, f.seed = 11;
  if (r.field)
    c.density = 3.5;
  const double w = 12, h = 8;
  auto out = generate({{{0, 0, 0}, {w, 0, 0}, {w, h, 0}},
                       {{0, 0, 0}, {w, h, 0}, {0, h, 0}}}, c, g, f);
  QPixmap out1(QSize(40, 27) * ratio * uiScale);
  out1.setDevicePixelRatio(ratio * uiScale);
  out1.fill(Qt::transparent);
  QPainter p(&out1);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(Qt::NoPen);
  p.setBrush(QColor("#4ec9c9"));
  for (auto &i : out.items)
    p.drawEllipse(QPointF(i.m[9] * 40 / w, i.m[10] * 27 / h), .85, .85);
  p.end();
  out1.setDevicePixelRatio(ratio);
  return out1;
}
class Panel : public QWidget {
  using Key = std::pair<Param, int>;
  struct Row {
    QWidget *holder = nullptr;
    QSlider *slider = nullptr;
    NumberBox *box = nullptr;
    double lo = 0, hi = 1, curve = 1;
    int toSlider(double v) const {
      return int(std::lround(
          1000 * std::pow(std::clamp((v - lo) / (hi - lo), 0., 1.), 1 / curve)));
    }
    double toValue(int s) const {
      return lo + (hi - lo) * std::pow(s / 1000., curve);
    }
    void show(double v) {
      QSignalBlocker a(slider), b(box);
      if (!slider->isSliderDown())
        slider->setValue(toSlider(v));
      if (!box->typing()) // never under the fingers
        box->setValue(v);
    }
  };
  struct Entry {
    QWidget *holder;
    QPushButton *name;
    QToolButton *chip;
    QString shown;
    QSlider *weight;
    QLabel *share;
    QWidget *details;
  };
  struct Holder { // a button that holds a node or a file
    QPushButton *button;
    QToolButton *clear;
    QString empty;
  };
  PanelActions act;
  PanelState state;
  NoWheel *noWheel = new NoWheel(this);
  std::map<Key, Row> rows;
  std::map<Param, Holder> holders;
  std::map<Param, QCheckBox *> checks;
  std::vector<Entry> entries;
  std::vector<QToolButton *> tiles;
  QLabel *count, *note, *empty;
  QVBoxLayout *list;
  NumberBox *seed;
  QButtonGroup *display, *place;
  TopView *view;
  QPushButton *wipePlants, *wipeErased;
  QButtonGroup *tools, *orient;
  QComboBox *brushModel;
  QWidget *brushRows, *grassRows, *motionRows;
  int opened = -1; // model showing its own settings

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
  static QToolButton *tool(const QString &text, const QString &tip,
                           const char *name = "") {
    auto *b = new QToolButton;
    b->setText(text);
    b->setToolTip(tip);
    b->setObjectName(name);
    b->setFocusPolicy(Qt::NoFocus);
    return b;
  }
  QFontMetrics metrics() const {
    QFont f = font();
    f.setPixelSize(px(11));
    return QFontMetrics(f);
  }
  static void rule(QVBoxLayout *v) {
    auto *f = new QFrame;
    f->setObjectName("line");
    f->setFixedHeight(1);
    v->addSpacing(px(2));
    v->addWidget(f);
    v->addSpacing(px(2));
  }
  static QVBoxLayout *group(QVBoxLayout *v, QWidget *&holder) {
    holder = new QWidget;
    auto *in = new QVBoxLayout(holder);
    in->setContentsMargins(0, 0, 0, 0);
    in->setSpacing(px(6));
    v->addWidget(holder);
    return in;
  }
  static QHBoxLayout *line(QVBoxLayout *v, int spacing = 4) {
    auto *h = new QHBoxLayout;
    h->setSpacing(px(spacing));
    v->addLayout(h);
    return h;
  }
  void relayout() {
    if (act.resized)
      QTimer::singleShot(0, this, [this] { act.resized(); });
  }
  QVBoxLayout *card(QVBoxLayout *root, const QString &title, bool folds,
                    bool starts = false) {
    auto *f = new QFrame;
    f->setObjectName("card");
    auto *v = new QVBoxLayout(f);
    v->setContentsMargins(px(8), px(7), px(8), px(9));
    v->setSpacing(px(6));
    root->addWidget(f);
    if (!folds) {
      v->addWidget(label(title, "head"));
      return v;
    }
    // Remembers what was open while 3ds Max runs.
    static std::map<QString, bool> open;
    open.try_emplace(title, starts);
    auto *head = button(title, "Show or hide");
    head->setObjectName("fold");
    v->addWidget(head);
    auto *body = new QWidget;
    auto *inner = new QVBoxLayout(body);
    inner->setContentsMargins(0, 0, 0, 0);
    inner->setSpacing(px(6));
    v->addWidget(body);
    auto apply = [head, body, title, v](bool on) {
      head->setText((on ? QString(QChar(0x25BE)) : QString(QChar(0x25B8))) +
                    "  " + title);
      body->setVisible(on);
      v->setSpacing(on ? px(6) : 0);
      v->setContentsMargins(px(8), px(7), px(8), px(on ? 9 : 7));
    };
    apply(open[title]);
    connect(head, &QPushButton::clicked, this, [this, apply, title] {
      open[title] = !open[title];
      apply(open[title]);
      relayout();
    });
    return inner;
  }
  void hookSpin(QAbstractSpinBox *b) {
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
           const QString &suffix, double most = 0, int index = 0,
           const QString &special = {}) {
    Row r;
    r.lo = lo, r.hi = hi, r.curve = curve;
    r.holder = new QWidget;
    r.holder->setToolTip(tip);
    auto *h = new QHBoxLayout(r.holder);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(px(5));
    auto *l = label(name);
    l->setFixedWidth(px(56));
    r.slider = new QSlider(Qt::Horizontal);
    r.slider->setRange(0, 1000);
    r.slider->setMinimumWidth(px(28));
    r.box = new NumberBox;
    r.box->setDecimals(decimals);
    r.box->setRange(lo, most > 0 ? most : hi);
    r.box->setSuffix(suffix);
    r.box->setSpecialValueText(special); // shown at the minimum
    r.box->setFixedWidth(px(58));
    hookSpin(r.box);
    h->addWidget(l);
    h->addWidget(r.slider, 1);
    h->addWidget(r.box);
    v->addWidget(r.holder);
    const Key key{id, index};
    rows[key] = r;
    hookSlider(r.slider, [this, key](int drag) {
      auto &q = rows[key];
      double value = q.toValue(q.slider->value());
      if (drag != 1 && drag != 3) {
        QSignalBlocker block(q.box);
        q.box->setValue(value);
      }
      act.set(key.first, key.second, value, drag);
    });
    connect(r.box, &QDoubleSpinBox::valueChanged, this, [this, key](double x) {
      auto &q = rows[key];
      {
        QSignalBlocker block(q.slider);
        q.slider->setValue(q.toSlider(x));
      }
      act.set(key.first, key.second, x, 0);
    });
  }
  // A button that picks a node or a file, and clears it.
  void holder(QVBoxLayout *v, Param id, const QString &name,
              const QString &none, const QString &tip) {
    auto *h = line(v, 5);
    if (!name.isEmpty()) {
      auto *l = label(name);
      l->setFixedWidth(px(56));
      h->addWidget(l);
    }
    auto *b = button(none, tip);
    auto *x = tool(QString(QChar(0x00D7)), "Clear");
    h->addWidget(b, 1);
    h->addWidget(x);
    holders[id] = {b, x, none};
    connect(b, &QPushButton::clicked, this, [this, id] { act.pick(id); });
    connect(x, &QToolButton::clicked, this, [this, id] { act.clear(id); });
  }
  void fill(Param id, const QString &text) {
    auto &h = holders[id];
    h.button->setText(text.isEmpty()
                          ? h.empty
                          : metrics().elidedText(text, Qt::ElideMiddle,
                                                            px(id == pTerrain ? 130 : 84)));
    h.clear->setVisible(!text.isEmpty());
  }
  QCheckBox *check(QVBoxLayout *v, Param id, const QString &name,
                   const QString &tip) {
    auto *c = new QCheckBox(name);
    c->setToolTip(tip);
    c->setFocusPolicy(Qt::NoFocus);
    v->addWidget(c);
    checks[id] = c;
    connect(c, &QCheckBox::toggled, this,
            [this, id](bool on) { act.set(id, 0, on, 0); });
    return c;
  }
  QButtonGroup *choice(QVBoxLayout *v, Param id,
                       std::vector<std::pair<const char *, const char *>> all) {
    auto *g = new QButtonGroup(this);
    auto *h = line(v, 3);
    int n = 0;
    for (auto &[name, tip] : all) {
      auto *b = button(name, tip);
      b->setCheckable(true);
      g->addButton(b, n++);
      h->addWidget(b);
    }
    connect(g, &QButtonGroup::idClicked, this,
            [this, id](int i) { act.set(id, 0, i, 0); });
    return g;
  }
  double value(Param id) const {
    auto it = state.values.find(id);
    return it == state.values.end() ? 0 : it->second;
  }
  void updateShares() {
    double sum = 0;
    auto weight = [&](size_t i) {
      return state.models[i].muted ? 0 : entries[i].weight->value();
    };
    for (size_t i = 0; i < entries.size(); i++)
      sum += weight(i);
    for (size_t i = 0; i < entries.size(); i++)
      entries[i].share->setText(
          QString("%1%").arg(sum ? std::lround(100 * weight(i) / sum) : 0));
  }
  void showDetails(size_t i) {
    const bool on = int(i) == opened;
    entries[i].details->setVisible(on);
    entries[i].name->setText(
        metrics().elidedText(state.models[i].name, Qt::ElideMiddle, px(96)) + "  " +
        QChar(on ? 0x25BE : 0x25B8));
  }
  void updateChip(size_t i) {
    const bool on = !state.models[i].muted;
    entries[i].chip->setIcon(icon(on ? "on" : "off", modelColor(int(i))));
  }
  void rebuildModels() {
    for (auto &e : entries) {
      list->removeWidget(e.holder);
      e.holder->hide();
      e.holder->deleteLater();
    }
    for (auto it = rows.begin(); it != rows.end();)
      it = it->first.first == pHeights || it->first.first == pOwnMin ||
                   it->first.first == pOwnMax || it->first.first == pPatches
               ? rows.erase(it)
               : std::next(it);
    entries.clear();
    if (opened >= int(state.models.size()))
      opened = -1;
    for (size_t i = 0; i < state.models.size(); i++) {
      Entry e;
      const int n = int(i);
      e.holder = new QFrame;
      e.holder->setObjectName("model");
      auto *v = new QVBoxLayout(e.holder);
      v->setContentsMargins(px(6), px(5), px(6), px(6));
      v->setSpacing(px(4));
      auto *h = line(v, 5);
      e.chip = tool({}, "Use this model or not");
      e.chip->setIconSize({px(16), px(16)});
      e.name = button({}, state.models[i].name + "\nClick for its height and scale");
      e.name->setObjectName("entry");
      auto *x = tool({}, "Remove this model", "trash");
      x->setIcon(icon("trash"));
      x->setIconSize({px(14), px(14)});
      x->setFixedSize(px(22), px(20));
      h->addWidget(e.chip);
      h->addWidget(e.name, 1);
      h->addWidget(x);
      h = line(v, 5);
      e.weight = new QSlider(Qt::Horizontal);
      e.weight->setRange(0, 100);
      e.weight->setValue(int(std::lround(state.models[i].weight)));
      e.weight->setToolTip("How much of the scatter uses this model");
      e.share = label({}, "dim");
      e.share->setFixedWidth(px(30));
      e.share->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
      h->addWidget(label("Amount", "dim"));
      h->addWidget(e.weight, 1);
      h->addWidget(e.share);
      e.details = new QWidget;
      auto *d = new QVBoxLayout(e.details);
      d->setContentsMargins(0, px(2), 0, 0);
      d->setSpacing(px(4));
      row(d, pHeights, "Height", "Height of the model before the random scale. "
                                 "auto = as it was modelled",
          0, 40, 3, 2, " m", 10000, n, "auto");
      row(d, pOwnMin, "Scale min", "Only for this model. Look = the range in Look",
          0, 5, 2, 2, "x", 100, n, "Look");
      row(d, pOwnMax, "Scale max", "Only for this model. Look = the range in Look",
          0, 5, 2, 2, "x", 100, n, "Look");
      row(d, pPatches, "Patches",
          "Grows only in patches of this size. 0 = everywhere", 0, 50, 2, 1,
          " m", 1000, n);
      v->addWidget(e.details);
      list->addWidget(e.holder);
      entries.push_back(e);
      showDetails(i);
      updateChip(i);
      hookSlider(e.weight, [this, s = e.weight, n](int drag) {
        updateShares();
        act.set(pWeights, n, s->value(), drag);
      });
      connect(x, &QToolButton::clicked, this, [this, n] {
        if (opened == n)
          opened = -1;
        act.removeModel(n);
      });
      connect(e.chip, &QToolButton::clicked, this, [this, n] {
        act.set(pMutes, n, !state.models[size_t(n)].muted, 0);
      });
      connect(e.name, &QPushButton::clicked, this, [this, n] {
        opened = opened == n ? -1 : n;
        for (size_t k = 0; k < entries.size(); k++)
          showDetails(k);
        relayout();
      });
    }
    empty->setVisible(state.models.empty());
    relayout();
  }
  void showBrush() {
    for (auto *b : tools->buttons())
      b->setChecked(tools->id(b) == state.tool);
    QStringList names{"All, by amount"};
    for (auto &m : state.models)
      names << m.name;
    QStringList now;
    for (int i = 0; i < brushModel->count(); i++)
      now << brushModel->itemText(i);
    if (now != names) {
      const int old = std::min(brushModel->currentIndex(), int(names.size()) - 1);
      brushModel->clear();
      for (int i = 0; i < names.size(); i++)
        i ? brushModel->addItem(icon("on", modelColor(i - 1)), names[i])
          : brushModel->addItem(names[i]);
      brushModel->setCurrentIndex(std::max(old, 0));
    }
    wipePlants->setText(QString("Clear %1 painted").arg(state.painted));
    wipeErased->setText(QString("Undo %1 erased spots").arg(state.erased));
    wipePlants->setEnabled(state.painted > 0);
    wipeErased->setEnabled(state.erased > 0);
  }
  void setNote(const QString &text) {
    if (note->text() == text)
      return;
    note->setText(text);
    // Its height follows the text, never the width of the panel.
    if (!text.isEmpty())
      note->setFixedHeight(metrics().boundingRect(QRect(0, 0, px(138), 1000),
                                                  Qt::TextWordWrap, text)
                               .height() + px(10));
    note->setVisible(!text.isEmpty());
    relayout();
  }
  static void highlight(QPushButton *b, bool on) {
    QString name = on ? "main" : "";
    if (b->objectName() == name)
      return;
    b->setObjectName(name);
    b->style()->unpolish(b);
    b->style()->polish(b);
  }
  QPushButton *pickModel;

public:
  Panel(PanelActions a, QWidget *parent = nullptr, const char *version = "")
      : QWidget(parent), act(std::move(a)) {
    readScale();
    const QString degrees(QChar(0x00B0));
    setObjectName("flf");
    setAttribute(Qt::WA_StyledBackground);
    QString style = panelStyle;
    static const QRegularExpression size("(\\d+)px");
    for (qsizetype from = 0;;) {
      const auto m = size.match(style, from);
      if (!m.hasMatch())
        break;
      // Hairlines stay thin.
      const int n = m.captured(1).toInt();
      const QString to = QString("%1px").arg(n == 1 ? 1 : px(n));
      style.replace(m.capturedStart(), m.capturedLength(), to);
      from = m.capturedStart() + to.size();
    }
    setStyleSheet(style);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(px(4), px(5), px(4), px(5));
    root->setSpacing(px(7));
    auto *top = line(root);
    top->addWidget(count = label("...", "count"));
    top->addStretch();
    top->addWidget(label(QString("v") + version, "dim"));
    count->setToolTip("Plants in the render");
    root->addWidget(note = label({}, "note"));
    note->setWordWrap(true);
    note->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    count->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

    auto *v = card(root, "Models", false);
    v->addWidget(empty = label("Nothing here yet.\nAdd your own objects, or a ready plant below.", "dim"));
    v->addLayout(list = new QVBoxLayout);
    list->setSpacing(px(5));
    rule(v);
    v->addWidget(label("Add your own objects", "dim"));
    auto *h = line(v, 5);
    h->addWidget(pickModel = button("In viewport", "Click objects in the viewport. "
                                                   "Right-click to finish"));
    auto *byName = button("By name", "Choose several objects from a list");
    h->addWidget(byName);
    connect(pickModel, &QPushButton::clicked, this, [this] { act.pick(pModels); });
    connect(byName, &QPushButton::clicked, this, [this] { act.listModels(); });

    v = card(root, "Ready plants", true, true);
    auto *shelf = new QGridLayout;
    shelf->setSpacing(px(4));
    v->addLayout(shelf);
    for (int k = 1; k <= speciesCount; k++) {
      auto *b = tool(k == 7 ? "Road" : library[k].name, QString("Add %1, %2 m tall").arg(library[k].name).arg(library[k].height), "tile");
      b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
      b->setIconSize({px(40), px(28)});
      b->setIcon(plantPicture(k));
      b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
      shelf->addWidget(b, (k - 1) / 4, (k - 1) % 4);
      connect(b, &QToolButton::clicked, this, [this, k] { act.addPlant(k); });
    }
    v->addWidget(label("Mixes, with their density", "dim"));
    h = line(v, 5);
    for (auto &m : mixes) {
      auto *b = button(m.name, QString(m.about) + ". Replaces the ready plants in use");
      h->addWidget(b);
      connect(b, &QPushButton::clicked, this, [this, q = &m] { act.mix(*q); });
    }
    auto *gr = group(v, grassRows);
    gr->addWidget(label("Grass blades", "dim"));
    row(gr, pBladeWidth, "Width", "Width of a blade", 0, 30, 2, 1, " mm", 1000, 0, "auto");
    row(gr, pBend, "Bend", "0 = straight", 0, 3, 1, 2, "x", 20);
    row(gr, pDry, "Dry", "Dry blades", -1, 100, 1, 0, "%", 0, 0, "auto");

    v = card(root, "Surface", false);
    holder(v, pTerrain, {}, "Pick surface", "The object to plant on");
    row(v, pSlope, "Slope", "Maximum slope. Steeper areas stay empty", 0, 180, 1,
        0, degrees);

    v = card(root, "Look", false);
    h = line(v);
    for (auto &p : presets) {
      auto *b = button(p.name, "Start from these values");
      h->addWidget(b);
      connect(b, &QPushButton::clicked, this, [this, q = &p] {
        act.setMany({{pDensity, q->density}, {pSpacing, q->spacing},
                     {pMinScale, q->minScale}, {pMaxScale, q->maxScale},
                     {pSlope, q->slope}, {pTilt, q->tilt}, {pAlign, q->align}});
      });
    }
    row(v, pDensity, "Density", "Plants per square metre", 0, 50, 4, 3, "/m²",
        1000);
    row(v, pSpacing, "Spacing", "Minimum distance between plants. 0 = off", 0,
        20, 2, 2, " m", 1000);
    row(v, pMinScale, "Scale min", "Smallest plant", .01, 5, 2, 2, "x", 100);
    row(v, pMaxScale, "Scale max", "Biggest plant", .01, 5, 2, 2, "x", 100);
    row(v, pRotation, "Rotation", "Random turn", 0, 360, 1, 0, degrees);
    row(v, pTilt, "Tilt", "Random lean", 0, 90, 1.5, 0, degrees);
    row(v, pAlign, "Align", "0 = straight up, 100 = follow the surface", 0, 100,
        1, 0, "%");
    h = line(v, 5);
    auto *l = label("Seed");
    l->setFixedWidth(px(56));
    h->addWidget(l);
    auto *shuffle = button("Shuffle", "Try another arrangement");
    h->addWidget(shuffle, 1);
    h->addWidget(seed = new NumberBox);
    seed->setDecimals(0);
    seed->setRange(0, 100000000);
    seed->setFixedWidth(px(58));
    hookSpin(seed);
    connect(seed, &QDoubleSpinBox::valueChanged, this,
            [this](double s) { act.set(pSeed, 0, s, 0); });
    connect(shuffle, &QPushButton::clicked, this, [this] {
      seed->setValue(int(QRandomGenerator::global()->bounded(100000)));
    });

    v = card(root, "Pattern", true);
    auto *g = new QGridLayout;
    g->setSpacing(px(4));
    v->addLayout(g);
    int n = 0;
    for (auto &r : recipes) {
      auto *b = tool(r.name, {}, "tile");
      b->setCheckable(true);
      b->setAutoExclusive(true);
      b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
      b->setIconSize({px(40), px(27)});
      b->setIcon(recipePicture(r, 2));
      b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
      g->addWidget(b, n / 4, n % 4);
      n++;
      tiles.push_back(b);
      connect(b, &QToolButton::clicked, this, [this, q = &r] {
        std::vector<std::pair<Param, double>> set{{pPattern, q->pattern},
                                                  {pField, q->field}};
        // Regular planting starts tidy; random planting turns freely.
        if ((q->pattern != patRandom) != (int(value(pPattern)) != patRandom))
          set.push_back({pRotation, q->pattern ? 0 : 360});
        if (q->pattern)
          set.insert(set.end(), {{pStepX, q->stepX}, {pStepY, q->stepY}});
        act.setMany(set);
      });
    }
    row(v, pStepX, "Step X", "Distance between columns", .01, 20, 2, 2, " m", 10000);
    row(v, pStepY, "Step Y", "Distance between rows", .01, 20, 2, 2, " m", 10000);
    row(v, pAngle, "Angle", "Turns the whole pattern", 0, 180, 1, 0, degrees, 360);
    row(v, pJitter, "Jitter", "Breaks the regularity", 0, 100, 1, 0, "%");
    row(v, pFieldSize, "Size", "Size of the patches", .1, 100, 2.5, 1, " m", 10000);
    v->addWidget(view = new TopView);

    v = card(root, "Areas", true);
    holder(v, pInclude, "Inside", "+ Spline", "Plants grow only inside these "
                                              "closed splines");
    holder(v, pExclude, "Outside", "+ Spline", "Nothing grows inside these "
                                               "closed splines");
    holder(v, pImage, "Image", "Load", "White grows, black stays empty. Fits "
                                       "the surface seen from above");
    check(v, pInvert, "Invert image", "Black grows, white stays empty");
    row(v, pMinSlope, "Min slope", "Flatter areas stay empty", 0, 180, 1, 0,
        degrees);
    check(v, pUseHeight, "Limit by height", "Uses the world Z of the surface");
    row(v, pLow, "Lowest", "World Z in metres", -100, 500, 1, 1, " m", 10000);
    row(v, pHigh, "Highest", "World Z in metres", -100, 500, 1, 1, " m", 10000);
    for (auto id : {pLow, pHigh})
      rows[{id, 0}].box->setMinimum(-10000);

    v = card(root, "Paint", true, true);
    tools = new QButtonGroup(this);
    tools->setExclusive(false);
    h = line(v, 4);
    int t = 0;
    for (auto [name, tip] : {std::pair{"Add", "Paint plants of the chosen model"},
                             {"Erase", "Remove any plant: paths, clearings, corrections"},
                             {"Restore", "Bring back automatic plants you erased"}}) {
      auto *b = button(name, tip);
      b->setCheckable(true);
      tools->addButton(b, t++);
      h->addWidget(b);
    }
    connect(tools, &QButtonGroup::idClicked, this, [this](int i) {
      act.brush(state.tool == i ? int(tNone) : i, brushModel->currentIndex() - 1);
    });
    auto *br = group(v, brushRows);
    h = line(br, 5);
    auto *bl = label("Model");
    bl->setFixedWidth(px(56));
    h->addWidget(bl);
    h->addWidget(brushModel = new QComboBox, 1);
    brushModel->setFocusPolicy(Qt::NoFocus);
    brushModel->installEventFilter(noWheel);
    brushModel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    brushModel->setToolTip("What Add paints");
    connect(brushModel, &QComboBox::activated, this, [this](int i) {
      if (state.tool == tAdd)
        act.brush(tAdd, i - 1);
    });
    row(br, pBrush, "Radius", "Size of the brush", .05, 50, 2.5, 2, " m", 1000);
    row(br, pPaintGap, "Distance", "Between painted plants. Bigger than the radius = "
                                   "one plant per click", .01, 20, 2.5, 2, " m", 1000);
    v->addWidget(wipePlants = button({}, "Remove every plant painted by hand"));
    v->addWidget(wipeErased = button({}, "Bring back everything you erased"));
    connect(wipePlants, &QPushButton::clicked, this, [this] { act.clearPaint(false); });
    connect(wipeErased, &QPushButton::clicked, this, [this] { act.clearPaint(true); });
    check(v, pHandOnly, "Only painted plants", "Turns the automatic scatter off");

    v = card(root, "Display", false);
    display = choice(v, pDisplay, {{"Dots", "Fastest"},
                                   {"Boxes", "Real size, light"},
                                   {"Mesh", "Full models"}});
    row(v, pPreview, "Show", "Viewport only. The render is always complete", 1,
        100, 1, 0, "%");
    auto *mats = button("Update materials",
                        "Builds one material from the materials of the models");
    connect(mats, &QPushButton::clicked, this, [this] { act.materials(); });
    v->addWidget(mats);

    v = card(root, "Animation", true);
    check(v, pStick, "Keep the same plants", "Plants are placed once and travel with "
                                             "the surface. Off = placed again on every frame");
    auto *mo = group(v, motionRows);
    mo->addWidget(label("When the surface moves", "dim"));
    orient = choice(mo, pFollow, {{"Stay upright", "Plants keep their orientation"},
                                  {"Lean with it", "Plants follow the normal of the surface"}});
    row(mo, pBase, "Frame", "The frame where plants are placed", -100, 1000, 1, 0, "", 1000000);
    rows[{pBase, 0}].box->setMinimum(-1000000);

    v = card(root, "Advanced", true);
    v->addWidget(label("Plant on", "dim"));
    place = choice(v, pPlace, {{"Area", "Over the surface"},
                               {"Path", "Along a spline"},
                               {"Points", "On the children of a helper"},
                               {"PFlow", "On Particle Flow particles"}});
    holder(v, pGuide, "Guide", "Pick", "The spline, helper or PF Source");
    row(v, pStep, "Step", "Distance between plants on the path", .01, 50, 2.5, 2,
        " m", 10000);
    row(v, pSide, "Offset", "Moves the plants to one side of the path", -20, 20,
        1, 2, " m", 10000);
    rows[{pSide, 0}].box->setMinimum(-10000);
    holder(v, pCamera, "Camera", "Pick", "Built-in plants far from this camera "
                                         "use fewer faces");
    row(v, pFar, "Far from", "Distance where plants get simpler", .1, 200, 2.5, 1,
        " m", 100000);

    v = card(root, "About", true);
    h = line(v, 8);
    auto *logo = new QLabel;
    QPixmap art;
    art.loadFromData(logoPng, sizeof(logoPng));
    art = art.scaled(QSize(44, 44) * 2 * uiScale, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    art.setDevicePixelRatio(2);
    logo->setPixmap(art);
    h->addWidget(logo);
    auto *words = new QVBoxLayout;
    words->setSpacing(px(2));
    words->addStretch();
    words->addWidget(label("Forest Lite Fast", "title"));
    words->addWidget(label(QString("Version ") + version, "dim"));
    words->addWidget(label("by Javi Bravo"));
    words->addStretch();
    h->addLayout(words, 1);
    h = line(v, 5);
    for (auto [name, url] : {std::pair{"GitHub", "https://github.com/javibravo-vfx/ForestLiteFast-max"},
                             {"Check for updates", "https://github.com/javibravo-vfx/ForestLiteFast-max/releases/latest"}}) {
      auto *b = button(name, url);
      h->addWidget(b, QString(name).size() > 8 ? 2 : 1);
      connect(b, &QPushButton::clicked, this, [u = QString(url)] { QDesktopServices::openUrl(QUrl(u)); });
    }
    v->addWidget(label("Update it with Studio Installer.", "dim"));
    rebuildModels();
    note->hide();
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
    // Only these show or hide controls.
    auto layoutOf = [](const PanelState &s) {
      std::vector<double> v{double(!s.image.isEmpty()), double(!s.camera.isEmpty())};
      v.push_back(s.tool);
      v.push_back(double(std::count_if(s.models.begin(), s.models.end(),
                                       [](auto &m) { return m.grass; }) > 0));
      for (Param id : {pPattern, pField, pPlace, pUseHeight, pStick})
        if (auto it = s.values.find(id); it != s.values.end())
          v.push_back(it->second);
      return v;
    };
    const bool resized = layoutOf(next) != layoutOf(state);
    state = next;
    if (rebuilt)
      rebuildModels();
    for (size_t i = 0; i < state.models.size(); i++) {
      auto &m = state.models[i];
      QSignalBlocker block(entries[i].weight);
      if (!entries[i].weight->isSliderDown())
        entries[i].weight->setValue(int(std::lround(m.weight)));
      rows[{pHeights, int(i)}].show(m.height);
      rows[{pOwnMin, int(i)}].show(m.least);
      rows[{pOwnMax, int(i)}].show(m.most);
      rows[{pPatches, int(i)}].show(m.patch);
      updateChip(i);
    }
    updateShares();
    for (auto &[key, r] : rows)
      if (auto it = state.values.find(key.first); it != state.values.end())
        r.show(it->second);
    for (auto &[id, c] : checks) {
      QSignalBlocker block(c);
      c->setChecked(value(id) != 0);
    }
    {
      QSignalBlocker block(seed);
      if (!seed->typing())
        seed->setValue(value(pSeed));
    }
    for (auto [group, id] : {std::pair{display, pDisplay}, {place, pPlace}, {orient, pFollow}})
      if (auto *b = group->button(int(value(id))))
        b->setChecked(true);
    // Only the controls that do something right now.
    const int pattern = int(value(pPattern)), kind = int(value(pField));
    for (auto id : {pStepX, pStepY, pAngle, pJitter})
      rows[{id, 0}].holder->setVisible(pattern != patRandom);
    rows[{pFieldSize, 0}].holder->setVisible(pattern == patRandom && kind);
    for (auto id : {pDensity, pSpacing})
      rows[{id, 0}].holder->setEnabled(pattern == patRandom &&
                                       int(value(pPlace)) == onSurface);
    for (auto id : {pLow, pHigh})
      rows[{id, 0}].holder->setVisible(value(pUseHeight) != 0);
    for (auto id : {pStep, pSide})
      rows[{id, 0}].holder->setVisible(int(value(pPlace)) == onPath);
    checks[pInvert]->setVisible(!state.image.isEmpty());
    rows[{pFar, 0}].holder->setVisible(!state.camera.isEmpty());
    for (size_t i = 0; i < tiles.size(); i++) {
      auto &r = recipes[i];
      bool on = r.pattern == pattern && (pattern ? true : r.field == kind);
      if (on && pattern == patStaggered) // Hex is Stagger with its own ratio
        on = (std::abs(value(pStepY) / value(pStepX) - .8660254) < 1e-3) ==
             (r.stepX != r.stepY);
      if (on)
        tiles[i]->setChecked(true);
    }
    auto splines = [](int n) {
      return n ? QString("%1 spline%2").arg(n).arg(n > 1 ? "s" : "") : QString();
    };
    fill(pTerrain, state.terrain);
    fill(pInclude, splines(state.includes));
    fill(pExclude, splines(state.excludes));
    fill(pImage, state.image);
    fill(pGuide, state.guide);
    fill(pCamera, state.camera);
    showBrush();
    bool grass = false;
    for (auto &m : state.models)
      grass |= m.grass;
    grassRows->setVisible(grass);
    motionRows->setVisible(value(pStick) != 0);
    // Highlight the next thing to do on an empty Forest.
    const bool none = state.terrain.isEmpty() && int(value(pPlace)) == onSurface;
    highlight(holders[pTerrain].button, none);
    highlight(holders[pGuide].button,
              state.guide.isEmpty() && int(value(pPlace)) != onSurface);
    highlight(pickModel, !none && state.models.empty());
    view->show(state);
    count->setText(state.count);
    setNote(state.pickHint.isEmpty() ? state.note : state.pickHint);
    if (resized)
      relayout();
  }
  // While a slider moves: only what can change without touching the layout.
  void showLive(const PanelState &next) {
    state.dots = next.dots, state.bounds = next.bounds;
    view->show(state);
    count->setText(next.count);
    state.painted = next.painted, state.erased = next.erased;
    showBrush();
  }
  // A constant width: 3ds Max picks its number of columns from this, and it
  // must not change with a text or a value.
  QSize sizeHint() const override {
    return {px(170), QWidget::sizeHint().height()};
  }
  QSize minimumSizeHint() const override {
    return {px(150), QWidget::minimumSizeHint().height()};
  }
};
} // namespace flf
