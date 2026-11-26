#include "controls.h"
#include <QEvent>
#include <QPainter>
#include <QStyleOptionButton>
#include <QStylePainter>
#include <QTextDocument>
#include <QAbstractTextDocumentLayout>
#include <QtMath>

namespace muzit::ui {
Button::Button(const QString &text, QWidget *parent) : QPushButton(text, parent) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setVariant(ButtonVariant::Secondary);
    setControlSize(ControlSize::Medium);
}
void Button::setVariant(ButtonVariant v) {
    const char *roles[] = {"secondary", "primary", "ghost", "danger", "navigation"};
    setRole(this, roles[static_cast<int>(v)]);
}
void Button::setControlSize(ControlSize s) {
    m_height = s == ControlSize::Small ? Metrics::smallHeight : s == ControlSize::Large ? Metrics::largeHeight : Metrics::mediumHeight;
    setMinimumHeight(m_height); updateGeometry();
}
QSize Button::sizeHint() const {
    QSize s = QPushButton::sizeHint(); s.setHeight(qMax(s.height(), m_height));
    if (m_busy) s.setWidth(qMax(s.width(), fontMetrics().horizontalAdvance(tr("处理中…")) + 24));
    return s;
}
void Button::setBusy(bool busy) {
    if (m_busy == busy) return;
    if (busy) { m_wasEnabled = !testAttribute(Qt::WA_ForceDisabled); setEnabled(false); }
    else setEnabled(m_wasEnabled);
    m_busy = busy; setDown(false); updateGeometry(); update();
}
void Button::paintEvent(QPaintEvent *) {
    QStylePainter painter(this); QStyleOptionButton option; initStyleOption(&option);
    if (m_busy) { option.text = tr("处理中…"); option.icon = {}; }
    painter.drawControl(QStyle::CE_PushButton, option);
}
IconButton::IconButton(Symbol symbol, const QString &label, QWidget *parent) : Button({}, parent), m_symbol(symbol) {
    setAccessibleName(label); setToolTip(label); setVariant(ButtonVariant::Ghost);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}
void IconButton::setSymbol(Symbol symbol) { m_symbol = symbol; update(); }
void IconButton::setControlSize(ControlSize size) { Button::setControlSize(size); updateGeometry(); }
QSize IconButton::sizeHint() const {
    if (isBusy()) return Button::sizeHint();
    int side = Button::sizeHint().height(); return {side, side};
}
void IconButton::paintEvent(QPaintEvent *event) {
    Button::paintEvent(event);
    if (isBusy()) return;
    QStyleOptionButton option; initStyleOption(&option);
    const auto &t = ThemeManager::instance().theme();
    QColor color = t.text;
    if (isChecked() || property("uiRole") == "primary") color = t.onAccent;
    if (property("uiRole") == "danger") color = t.onDanger;
    if (!isEnabled()) color = t.disabled;
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    p.translate(width() / 2.0 - 8, height() / 2.0 - 8);
    p.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    switch (m_symbol) {
    case Symbol::Close: p.drawLine(4,4,12,12); p.drawLine(12,4,4,12); break;
    case Symbol::Minimize: p.drawLine(3,10,13,10); break;
    case Symbol::Maximize: p.drawRect(QRectF(3,3,10,10)); break;
    case Symbol::Restore: p.drawRect(QRectF(3,5,8,8)); p.drawPolyline(QPolygonF{{5,5},{5,3},{13,3},{13,11},{11,11}}); break;
    case Symbol::Previous: p.drawPolyline(QPolygonF{{10,3},{5,8},{10,13}}); break;
    case Symbol::Next: p.drawPolyline(QPolygonF{{6,3},{11,8},{6,13}}); break;
    case Symbol::Play: p.drawPolygon(QPolygonF{{5,3},{13,8},{5,13}}); break;
    case Symbol::Pause: p.drawLine(5,3,5,13); p.drawLine(11,3,11,13); break;
    case Symbol::Search: p.drawEllipse(QRectF(2,2,9,9)); p.drawLine(10,10,14,14); break;
    case Symbol::Add: p.drawLine(3,8,13,8); p.drawLine(8,3,8,13); break;
    case Symbol::More: p.drawPoint(3,8); p.drawPoint(8,8); p.drawPoint(13,8); break;
    case Symbol::Download: p.drawLine(8,2,8,10); p.drawPolyline(QPolygonF{{4,7},{8,11},{12,7}}); p.drawPolyline(QPolygonF{{3,12},{3,14},{13,14},{13,12}}); break;
    }
}
Text::Text(const QString &text, TextRole role, QWidget *parent) : QLabel(text, parent) {
    setTextFormat(Qt::PlainText); setTextRole(role);
}
void Text::setTextRole(TextRole role) {
    const char *roles[] = {"body", "secondary", "heading", "title", "danger"};
    setRole(this, roles[static_cast<int>(role)]);
}
namespace {
void prepareWrappedDocument(QTextDocument &document, const QLabel &label, int width) {
    document.setDocumentMargin(0);
    document.setDefaultFont(label.font());
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    option.setAlignment(label.alignment() & Qt::AlignHorizontal_Mask);
    document.setDefaultTextOption(option);
    document.setPlainText(label.text());
    document.setTextWidth(qMax(1, width - label.margin() * 2));
}
}
WrappedLabel::WrappedLabel(const QString &text, QWidget *parent) : QLabel(text, parent) {
    setTextFormat(Qt::PlainText);
    setWordWrap(true);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);
    QSizePolicy policy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}
QSize WrappedLabel::sizeHint() const { return {240, heightForWidth(240)}; }
QSize WrappedLabel::minimumSizeHint() const { return {0, fontMetrics().height() + margin() * 2}; }
const QTextDocument &WrappedLabel::documentForWidth(int width) const {
    if (m_layoutText != text() || m_layoutFont != font()
        || m_layoutAlignment != alignment() || m_layoutMargin != margin()) {
        m_documents.clear();
        m_layoutText = text(); m_layoutFont = font();
        m_layoutAlignment = alignment(); m_layoutMargin = margin();
    }
    for (const auto &entry : m_documents)
        if (entry.width == width) return *entry.document;
    // Keep both sizeHint and live layout widths; bound memory during window dragging.
    if (m_documents.size() >= 4) m_documents.erase(m_documents.begin());
    auto document = std::make_unique<QTextDocument>();
    document->setUndoRedoEnabled(false);
    prepareWrappedDocument(*document, *this, width);
    m_documents.push_back({width, std::move(document)});
    return *m_documents.back().document;
}
int WrappedLabel::heightForWidth(int width) const {
    const auto &document = documentForWidth(width);
    return qCeil(document.size().height()) + margin() * 2;
}
void WrappedLabel::paintEvent(QPaintEvent *event) {
    QFrame::paintEvent(event);
    const auto &document = documentForWidth(width());
    QPainter painter(this);
    painter.translate(margin(), margin());
    QAbstractTextDocumentLayout::PaintContext context;
    context.palette = palette();
    context.palette.setColor(QPalette::Text, palette().color(foregroundRole()));
    document.documentLayout()->draw(&painter, context);
}

CollapsiblePanel::CollapsiblePanel(QWidget *content, QWidget *parent)
    : QWidget(parent), m_content(content) {
    Q_ASSERT(content);
    content->setParent(this);
    content->installEventFilter(this);
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
    m_animation.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        setFixedHeight(value.toInt());
    });
    connect(&m_animation, &QVariantAnimation::finished, this, &CollapsiblePanel::finishTransition);
    hide();
}
int CollapsiblePanel::contentHeight(int width) const {
    const auto *layout = m_content->layout();
    return qMax(1, layout && layout->hasHeightForWidth()
        ? layout->totalHeightForWidth(qMax(1, width)) : m_content->sizeHint().height());
}
QSize CollapsiblePanel::sizeHint() const { return {m_content->sizeHint().width(), heightForWidth(width())}; }
QSize CollapsiblePanel::minimumSizeHint() const { return {0, 0}; }
int CollapsiblePanel::heightForWidth(int width) const {
    if (m_animation.state() == QAbstractAnimation::Running) return height();
    return m_expanded ? contentHeight(width) : 0;
}
void CollapsiblePanel::arrangeContent() {
    if (m_arranging) return;
    m_arranging = true;
    m_content->setGeometry(0, 0, width(), contentHeight(width()));
    if (m_content->layout()) m_content->layout()->activate();
    m_arranging = false;
}
void CollapsiblePanel::finishTransition() {
    setVisible(m_expanded);
    setMinimumHeight(0);
    setMaximumHeight(QWIDGETSIZE_MAX);
    updateGeometry();
}
void CollapsiblePanel::setExpanded(bool expanded) {
    if (m_expanded == expanded) return;
    const int startHeight = isHidden() ? 0 : height();
    m_animation.stop();
    m_expanded = expanded;
    arrangeContent();
    const int targetHeight = expanded ? contentHeight(width()) : 0;
    setFixedHeight(startHeight);
    show();
    m_content->show();
    m_animation.setDuration(qBound(60, 160 * qAbs(targetHeight - startHeight) / qMax(1, contentHeight(width())), 160));
    m_animation.setStartValue(startHeight);
    m_animation.setEndValue(targetHeight);
    m_animation.start();
}
void CollapsiblePanel::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    // Height-only animation frames never resize or relayout the content.
    if (m_content->width() != width()) {
        arrangeContent();
        if (m_animation.state() == QAbstractAnimation::Running) {
            m_animation.stop(); finishTransition();
        }
    }
}
bool CollapsiblePanel::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_content && event->type() == QEvent::LayoutRequest && !m_arranging) {
        arrangeContent();
        updateGeometry();
    }
    return QWidget::eventFilter(watched, event);
}
TextField::TextField(QWidget *parent) : QLineEdit(parent) { setMinimumHeight(Metrics::mediumHeight); setClearButtonEnabled(true); }
void TextField::setError(const QString &message) {
    m_error = message; setUiProperty(this, "uiInvalid", !message.isEmpty());
    setAccessibleDescription(message); setToolTip(message);
}
Card::Card(QWidget *parent) : QFrame(parent), m_layout(new QVBoxLayout(this)) {
    setRole(this, "card"); m_layout->setContentsMargins(Metrics::padding, Metrics::padding, Metrics::padding, Metrics::padding);
    m_layout->setSpacing(Metrics::spacing);
}
SegmentedControl::SegmentedControl(QWidget *parent) : QWidget(parent), m_group(new QButtonGroup(this)), m_layout(new QHBoxLayout(this)) {
    m_layout->setContentsMargins(0,0,0,0); m_layout->setSpacing(4); m_group->setExclusive(true);
    connect(m_group, &QButtonGroup::idToggled, this, [this](int id, bool checked) { if (checked) emit currentChanged(id); });
}
Button *SegmentedControl::addOption(int id, const QString &text) {
    if (id < 0 || m_group->button(id)) return nullptr;
    auto *button = new Button(text, this); button->setCheckable(true);
    m_group->addButton(button, id); m_layout->addWidget(button);
    if (m_group->checkedId() == -1) button->setChecked(true);
    return button;
}
int SegmentedControl::currentId() const { return m_group->checkedId(); }
void SegmentedControl::setCurrentId(int id) { if (auto *b = m_group->button(id)) b->setChecked(true); }
EmptyState::EmptyState(const QString &title, const QString &description, QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this); layout->setContentsMargins(24,24,24,24); layout->setSpacing(12);
    auto *heading = new Text(title, TextRole::Heading); heading->setAlignment(Qt::AlignCenter);
    auto *hint = new Text(description, TextRole::Secondary); hint->setWordWrap(true); hint->setAlignment(Qt::AlignCenter);
    m_action = new Button; m_action->setVariant(ButtonVariant::Primary); m_action->hide();
    layout->addStretch(); layout->addWidget(heading); layout->addWidget(hint); layout->addWidget(m_action,0,Qt::AlignHCenter); layout->addStretch();
    connect(m_action, &QPushButton::clicked, this, &EmptyState::actionRequested);
}
void EmptyState::setActionText(const QString &text) { m_action->setText(text); m_action->setVisible(!text.isEmpty()); }
FormField::FormField(const QString &label, QWidget *field, const QString &hint, QWidget *parent)
    : QWidget(parent), m_field(field), m_hint(new Text(hint, TextRole::Secondary)), m_normalHint(hint) {
    Q_ASSERT(field);
    auto *layout = new QVBoxLayout(this); layout->setContentsMargins(0,0,0,0); layout->setSpacing(6);
    auto *caption = new Text(label); caption->setBuddy(field); field->setAccessibleName(label);
    layout->addWidget(caption); layout->addWidget(field); layout->addWidget(m_hint); m_hint->setWordWrap(true); m_hint->setVisible(!hint.isEmpty());
}
void FormField::setError(const QString &message) {
    if (auto *field = qobject_cast<TextField *>(m_field)) field->setError(message);
    else { setUiProperty(m_field, "uiInvalid", !message.isEmpty()); m_field->setAccessibleDescription(message); }
    m_hint->setText(message.isEmpty() ? m_normalHint : message);
    m_hint->setTextRole(message.isEmpty() ? TextRole::Secondary : TextRole::Danger);
    m_hint->setVisible(!m_hint->text().isEmpty());
}
}
