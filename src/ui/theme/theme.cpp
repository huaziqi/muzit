#include "theme.h"
#include <QApplication>
#include <QFontDatabase>
#include <QPalette>
#include <QStyle>
#include <QWidget>
#include <cmath>

namespace muzit::ui {
namespace {
double luminance(const QColor &c) {
    auto linear = [](double v) { return v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4); };
    return .2126 * linear(c.redF()) + .7152 * linear(c.greenF()) + .0722 * linear(c.blueF());
}
QString stylesheet(const Theme &t) {
    QString s = QStringLiteral(R"(
QWidget { color: @text; }
QDialog, QMainWindow, QMenu { background: @surface; }
QWidget[uiRole="surface"], QFrame[uiRole="card"] { background: @surface; border: 1px solid @border; border-radius: 6px; }
QWidget[uiRole="subtle"], QWidget[uiRole="selected"] { background: @elevated; }
QLabel { background: transparent; border: none; }
QLabel[uiRole="secondary"] { color: @secondary; }
QLabel[uiRole="heading"] { font-size: 18px; font-weight: 600; }
QLabel[uiRole="title"] { font-size: 24px; font-weight: 600; }
QLabel[uiRole="danger"] { color: @danger; }
QPushButton, QToolButton { background: @surface; border: 1px solid @border; border-radius: 6px; padding: 5px 10px; }
QPushButton[uiRole="ghost"], QPushButton[uiRole="navigation"] { background: transparent; border-color: transparent; }
QPushButton[uiRole="navigation"] { text-align: left; padding-left: 16px; }
QPushButton:hover, QToolButton:hover { background: @elevated; }
QPushButton:pressed, QToolButton:pressed { background: @border; }
QPushButton:checked, QPushButton[uiRole="primary"] { background: @accent; color: @onAccent; border-color: @accent; }
QPushButton:checked:hover, QPushButton[uiRole="primary"]:hover { background: @accentHover; }
QPushButton:checked:pressed, QPushButton[uiRole="primary"]:pressed { background: @accentPressed; }
QPushButton[uiRole="danger"] { background: @danger; color: @onDanger; border-color: @danger; }
QPushButton[uiRole="danger"]:hover { background: @dangerHover; }
QPushButton[uiRole="danger"]:pressed { background: @dangerPressed; }
QPushButton:focus, QToolButton:focus { border: 1px solid @focus; }
QPushButton:disabled, QToolButton:disabled { background: @elevated; color: @disabled; border-color: @border; }
QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QTextEdit, QPlainTextEdit { background: @surface; color: @text; border: 1px solid @border; border-radius: 6px; padding: 5px 8px; selection-background-color: @accent; selection-color: @onAccent; }
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QTextEdit:focus, QPlainTextEdit:focus { border-color: @focus; }
QLineEdit[uiInvalid="true"], QComboBox[uiInvalid="true"], QSpinBox[uiInvalid="true"], QTextEdit[uiInvalid="true"], QPlainTextEdit[uiInvalid="true"] { border-color: @danger; }
QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled { color: @disabled; background: @elevated; }
QComboBox QAbstractItemView, QListWidget, QTreeView, QTableView { background: @surface; alternate-background-color: @elevated; color: @text; border: 1px solid @border; selection-background-color: @accent; selection-color: @onAccent; }
QScrollArea { border: none; background: transparent; }
QTabWidget::pane { border: 1px solid @border; }
QTabBar::tab { background: @elevated; padding: 8px 16px; border-bottom: 2px solid transparent; }
QTabBar::tab:selected { background: @surface; border-bottom-color: @accent; }
QTabBar::tab:hover { color: @accent; }
QGroupBox { border: 1px solid @border; border-radius: 6px; margin-top: 12px; padding: 12px; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }
QMenu { border: 1px solid @border; padding: 4px; }
QMenu::item { padding: 6px 24px; }
QMenu::item:selected { background: @accent; color: @onAccent; }
QMenu::item:disabled { color: @disabled; }
QToolTip { background: @text; color: @surface; border: none; padding: 6px; }
QProgressBar { border: none; border-radius: 3px; background: @elevated; text-align: center; }
QProgressBar::chunk { background: @accent; border-radius: 3px; }
QSlider::groove:horizontal { height: 4px; background: @border; border-radius: 2px; }
QSlider::sub-page:horizontal { background: @accent; border-radius: 2px; }
QSlider::handle:horizontal { width: 14px; margin: -5px 0; border-radius: 7px; background: @accent; }
QSlider::handle:horizontal:focus { border: 1px solid @text; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle { background: @border; border-radius: 4px; min-height: 24px; min-width: 24px; }
QScrollBar::handle:hover { background: @secondary; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
)");
    const QPair<QString, QColor> values[] = {
        {"accentHover", t.accentHover}, {"accentPressed", t.accentPressed},
        {"onAccent", t.onAccent}, {"onDanger", t.onDanger},
        {"dangerHover", t.danger.lighter(110)}, {"dangerPressed", t.danger.darker(115)},
        {"background", t.background}, {"surface", t.surface}, {"elevated", t.elevated},
        {"secondary", t.secondary}, {"disabled", t.disabled}, {"border", t.border},
        {"accent", t.accent}, {"danger", t.danger}, {"focus", t.focus}, {"text", t.text}
    };
    for (const auto &v : values) s.replace("@" + v.first, v.second.name());
    return s;
}
}
void Theme::setAccent(const QColor &color) {
    if (!color.isValid()) return;
    accent = color.toRgb(); accent.setAlpha(255);
    accentHover = accent.lighter(110); accentPressed = accent.darker(115);
    onAccent = luminance(accent) > .179 ? QColor("#000000") : QColor("#ffffff");
    focus = accent;
}
Theme Theme::light() {
    Theme t;
    t.background = QColor("#f5f6f8"); t.surface = QColor("#ffffff"); t.elevated = QColor("#edf0f4");
    t.text = QColor("#202631"); t.secondary = QColor("#606b7b"); t.border = QColor("#d4dae3");
    t.danger = QColor("#c93645"); t.onDanger = Qt::white; t.disabled = QColor("#8993a1");
    t.font = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    t.font.setFamilies({"Microsoft YaHei UI", "Noto Sans CJK SC", t.font.family()});
    t.font.setPointSize(10);
    t.setAccent(QColor("#337765")); return t;
}
Theme Theme::dark() {
    Theme t = light();
    t.background = QColor("#181c24"); t.surface = QColor("#222833"); t.elevated = QColor("#2d3543");
    t.text = QColor("#e8edf5"); t.secondary = QColor("#aab5c6"); t.border = QColor("#424e60");
    t.disabled = QColor("#778397"); t.setAccent(QColor("#73c8ac")); return t;
}
ThemeManager::ThemeManager() : m_theme(Theme::light()) {}
ThemeManager &ThemeManager::instance() { static ThemeManager manager; return manager; }
void ThemeManager::apply(const Theme &theme) {
    m_theme = theme;
    QPalette p;
    p.setColor(QPalette::Window, theme.background); p.setColor(QPalette::WindowText, theme.text);
    p.setColor(QPalette::Base, theme.surface); p.setColor(QPalette::AlternateBase, theme.elevated);
    p.setColor(QPalette::Text, theme.text); p.setColor(QPalette::Button, theme.surface);
    p.setColor(QPalette::ButtonText, theme.text); p.setColor(QPalette::Highlight, theme.accent);
    p.setColor(QPalette::HighlightedText, theme.onAccent); p.setColor(QPalette::PlaceholderText, theme.secondary);
    p.setColor(QPalette::Link, theme.accent); p.setColor(QPalette::LinkVisited, theme.accent);
    for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, theme.disabled);
    qApp->setPalette(p); qApp->setFont(theme.font); qApp->setStyleSheet(stylesheet(theme));
    emit themeChanged();
}
void setUiProperty(QWidget *w, const char *name, const QVariant &value) {
    if (!w || w->property(name) == value) return;
    w->setProperty(name, value);
    w->style()->unpolish(w); w->style()->polish(w); w->updateGeometry(); w->update();
}
void setRole(QWidget *w, const char *role) {
    if (w) w->setAttribute(Qt::WA_StyledBackground);
    setUiProperty(w, "uiRole", QString::fromLatin1(role));
}
}
