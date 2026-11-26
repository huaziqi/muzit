#pragma once

#include <QPushButton>
#include <QLineEdit>
#include <QFrame>
#include <QLabel>
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QTextDocument>
#include <QVariantAnimation>
#include <memory>
#include <vector>
#include "ui/theme/theme.h"

namespace muzit::ui {
enum class ButtonVariant { Secondary, Primary, Ghost, Danger, Navigation };
enum class ControlSize { Small, Medium, Large };
enum class TextRole { Body, Secondary, Heading, Title, Danger };

class Button : public QPushButton {
    Q_OBJECT
public:
    explicit Button(const QString &text = {}, QWidget *parent = nullptr);
    void setVariant(ButtonVariant variant);
    void setControlSize(ControlSize size);
    // Busy disables activation; ending it restores the previous enabled state.
    // Change business availability after setBusy(false).
    void setBusy(bool busy);
    bool isBusy() const { return m_busy; }
    QSize sizeHint() const override;
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    bool m_busy = false;
    bool m_wasEnabled = true;
    int m_height = Metrics::mediumHeight;
};

enum class Symbol { Close, Minimize, Maximize, Restore, Previous, Next, Play, Pause, Search, Add, More, Download };
class IconButton : public Button {
    Q_OBJECT
public:
    explicit IconButton(Symbol symbol, const QString &accessibleLabel, QWidget *parent = nullptr);
    void setSymbol(Symbol symbol);
    void setControlSize(ControlSize size);
    QSize sizeHint() const override;
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    Symbol m_symbol;
};

class Text : public QLabel {
public:
    explicit Text(const QString &text, TextRole role = TextRole::Body, QWidget *parent = nullptr);
    void setTextRole(TextRole role);
};

// Plain text that also wraps long URLs/identifiers without whitespace.
class WrappedLabel : public QLabel {
public:
    explicit WrappedLabel(const QString &text = {}, QWidget *parent = nullptr);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    const QTextDocument &documentForWidth(int width) const;
    struct LayoutEntry { int width; std::unique_ptr<QTextDocument> document; };
    mutable std::vector<LayoutEntry> m_documents;
    mutable QString m_layoutText;
    mutable QFont m_layoutFont;
    mutable Qt::Alignment m_layoutAlignment;
    mutable int m_layoutMargin = -1;
};

// Animates the clipping area, not the layout of its child widgets.
class CollapsiblePanel : public QWidget {
public:
    explicit CollapsiblePanel(QWidget *content, QWidget *parent = nullptr);
    void setExpanded(bool expanded);
    bool isExpanded() const { return m_expanded; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;
protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
private:
    int contentHeight(int width) const;
    void arrangeContent();
    void finishTransition();
    QWidget *m_content;
    QVariantAnimation m_animation;
    bool m_expanded = false;
    bool m_arranging = false;
};

class TextField : public QLineEdit {
    Q_OBJECT
public:
    explicit TextField(QWidget *parent = nullptr);
    void setError(const QString &message);
    QString error() const { return m_error; }
private:
    QString m_error;
};

class Card : public QFrame {
public:
    explicit Card(QWidget *parent = nullptr);
    QVBoxLayout *contentLayout() const { return m_layout; }
private:
    QVBoxLayout *m_layout;
};

class SegmentedControl : public QWidget {
    Q_OBJECT
public:
    explicit SegmentedControl(QWidget *parent = nullptr);
    // IDs must be unique and nonnegative. Returns nullptr on invalid ID.
    Button *addOption(int id, const QString &text);
    int currentId() const;
    void setCurrentId(int id);
signals:
    void currentChanged(int id);
private:
    QButtonGroup *m_group;
    QHBoxLayout *m_layout;
};

class EmptyState : public QWidget {
    Q_OBJECT
public:
    explicit EmptyState(const QString &title, const QString &description, QWidget *parent = nullptr);
    void setActionText(const QString &text);
signals:
    void actionRequested();
private:
    Button *m_action;
};

// The field widget remains a normal Qt widget with its original API/signals.
class FormField : public QWidget {
public:
    FormField(const QString &label, QWidget *field, const QString &hint = {}, QWidget *parent = nullptr);
    void setError(const QString &message);
private:
    QWidget *m_field;
    Text *m_hint;
    QString m_normalHint;
};
}
