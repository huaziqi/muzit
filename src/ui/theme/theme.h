#pragma once

#include <QColor>
#include <QObject>
#include <QFont>
#include <QVariant>
class QWidget;

namespace muzit::ui {
// Semantic colors: components never choose their own literal colors.
struct Theme {
    QColor background, surface, elevated, text, secondary, border;
    QColor accent, accentHover, accentPressed, onAccent;
    QColor danger, onDanger, disabled, focus;
    QFont font;
    static Theme light();
    static Theme dark();
    void setAccent(const QColor &color);
};

struct Metrics {
    static constexpr int spacing = 8;
    static constexpr int padding = 16;
    static constexpr int radius = 6;
    static constexpr int smallHeight = 28;
    static constexpr int mediumHeight = 36;
    static constexpr int largeHeight = 44;
};

// Call on the GUI thread, after constructing QApplication.
class ThemeManager : public QObject {
    Q_OBJECT
public:
    static ThemeManager &instance();
    const Theme &theme() const { return m_theme; }
    void apply(const Theme &theme);
signals:
    void themeChanged();
private:
    ThemeManager();
    Theme m_theme;
};

// Also supports existing Qt widgets without requiring a subclass.
void setRole(QWidget *widget, const char *role);
void setUiProperty(QWidget *widget, const char *name, const QVariant &value);
}
