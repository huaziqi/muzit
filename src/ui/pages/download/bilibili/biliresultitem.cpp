#include "ui/components/controls.h"
#include "ui/theme/theme.h"
#include "biliresultitem.h"
#include <QDialog>
#include <QDialogButtonBox>
#include <QListWidget>

BiliResultItem::BiliResultItem(const BiliVideoInfo &info, QWidget *parent)
    : QWidget{parent}, m_info(info)
{
    if (m_info.parts.size() == 1)
        m_info.parts.first().selected = true;

    setAttribute(Qt::WA_StyledBackground);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    initRow();
    initDetail();
    refreshPartSelectionState();

    mainLayout->addWidget(rowWidget);
    detailPanel = new muzit::ui::CollapsiblePanel(detailWidget, this);
    mainLayout->addWidget(detailPanel);
    refreshText();
    updateResponsiveLayout();
}

void BiliResultItem::initRow()
{
    rowWidget  = new QWidget();
    rowWidget->setAttribute(Qt::WA_StyledBackground);
    rowLayout  = new QGridLayout(rowWidget);
    rowLayout->setContentsMargins(8, 6, 8, 6);
    rowLayout->setSpacing(8);

    // 封面占位（54×30）
    coverLabel = new QLabel();
    coverLabel->setFixedSize(54, 30);
    muzit::ui::setRole(coverLabel, "subtle");
    coverLabel->setAlignment(Qt::AlignCenter);

    // 标题 + 元数据
    textWidget = new QWidget();
    textWidget->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    QVBoxLayout *textLayout = new QVBoxLayout(textWidget);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);

    titleLabel = new muzit::ui::WrappedLabel(m_info.title);
    muzit::ui::setRole(titleLabel, "body");
    titleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    QString meta = QString("UP主：%1  ·  %2  ·  播放量 %3")
                       .arg(m_info.author)
                       .arg(formatDuration(m_info.durationMilliseconds))
                       .arg(m_info.playCount);
    metaLabel = new muzit::ui::WrappedLabel(meta);
    muzit::ui::setRole(metaLabel, "secondary");

    textLayout->addWidget(titleLabel);
    textLayout->addWidget(metaLabel);

    quickDownloadBtn = new muzit::ui::Button("下载");
    quickDownloadBtn->setMinimumWidth(60);
    muzit::ui::setRole(quickDownloadBtn, "body");
    connect(quickDownloadBtn, &QPushButton::clicked, this, [this]() {
        emit downloadRequested(m_info);
    });

    partSelectBtn = new muzit::ui::Button();
    partSelectBtn->setMinimumHeight(muzit::ui::Metrics::mediumHeight);
    muzit::ui::setRole(partSelectBtn, "body");
    connect(partSelectBtn, &QPushButton::clicked,
            this, &BiliResultItem::showPartSelectionDialog);

    for (auto *label : {titleLabel, metaLabel}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        QSizePolicy policy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        label->setSizePolicy(policy);
        label->setMinimumWidth(0);
    }
    rowActions = new QWidget();
    auto *actionsLayout = new QHBoxLayout(rowActions);
    actionsLayout->setContentsMargins(0, 0, 0, 0);
    actionsLayout->setSpacing(8);
    actionsLayout->addWidget(partSelectBtn);
    actionsLayout->addWidget(quickDownloadBtn);
    rowLayout->addWidget(coverLabel, 0, 0, Qt::AlignTop);
    rowLayout->addWidget(textWidget, 0, 1);
    rowLayout->setColumnStretch(1, 1);

}

void BiliResultItem::initDetail()
{
    detailWidget = new QWidget();
    muzit::ui::setRole(detailWidget, "subtle");
    detailLayout = new QBoxLayout(QBoxLayout::LeftToRight, detailWidget);
    detailLayout->setContentsMargins(12, 8, 12, 8);
    detailLayout->setSpacing(12);

    // 封面大图占位（80×50）
    bigCoverLabel = new QLabel();
    bigCoverLabel->setFixedSize(80, 50);
    muzit::ui::setRole(bigCoverLabel, "subtle");
    bigCoverLabel->setAlignment(Qt::AlignCenter);

    // 信息文字
    infoLabel = new muzit::ui::WrappedLabel();
    infoLabel->setTextFormat(Qt::PlainText);
    infoLabel->setMaximumWidth(640);
    infoLabel->setMinimumWidth(0);
    muzit::ui::setRole(infoLabel, "secondary");
    infoLabel->setWordWrap(true);
    QSizePolicy infoPolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    infoPolicy.setHeightForWidth(true);
    infoLabel->setSizePolicy(infoPolicy);

    // 操作按钮
    buttonWidget = new QWidget();
    buttonLayout = new QBoxLayout(QBoxLayout::TopToBottom, buttonWidget);
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    buttonLayout->setSpacing(8);

    downloadBtn = new muzit::ui::Button("加入下载");
    downloadBtn->setMinimumWidth(90);
    muzit::ui::setRole(downloadBtn, "primary");
    connect(downloadBtn, &QPushButton::clicked, this, [this]() {
        emit downloadRequested(m_info);
    });

    favoriteBtn = new muzit::ui::Button("★ 收藏");
    favoriteBtn->setMinimumWidth(90);
    muzit::ui::setRole(favoriteBtn, "body");
    connect(favoriteBtn, &QPushButton::clicked, this, [this]() {
        emit favoriteRequested(m_info);
    });

    buttonLayout->addWidget(downloadBtn);
    buttonLayout->addWidget(favoriteBtn);

    detailLayout->addWidget(bigCoverLabel);
    detailLayout->addWidget(infoLabel, 1);
    detailLayout->addWidget(buttonWidget);
}

void BiliResultItem::setExpanded(bool expanded)
{
    if (m_expanded == expanded) return;
    m_expanded = expanded;

    muzit::ui::setRole(rowWidget, expanded ? "selected" : "body");

    detailPanel->setExpanded(expanded);
}

void BiliResultItem::setVideoInfo(const BiliVideoInfo &info)
{
    m_info = info;
    if (m_info.parts.size() == 1)
        m_info.parts.first().selected = true;
    refreshPartSelectionState();
    refreshText();
}

void BiliResultItem::showPartSelectionDialog()
{
    if (m_info.parts.size() <= 1)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("选择要下载的分P"));
    dialog.setMinimumWidth(360);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    QLabel *hint = new QLabel(QStringLiteral("可同时选择多个分P"));
    muzit::ui::setRole(hint, "secondary");
    layout->addWidget(hint);

    QListWidget *list = new QListWidget();
    for (const BiliPlayUrlInfo &part : m_info.parts) {
        QListWidgetItem *item = new QListWidgetItem(
            QStringLiteral("P%1  %2  (%3)")
                .arg(part.page)
                .arg(part.title)
                .arg(formatDuration(part.durationMilliseconds)),
            list);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(part.selected ? Qt::Checked : Qt::Unchecked);
    }
    layout->addWidget(list);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return;

    for (qsizetype i = 0; i < m_info.parts.size(); ++i)
        m_info.parts[i].selected = list->item(i)->checkState() == Qt::Checked;

    refreshPartSelectionState();
    emit partsSelectionChanged(m_info);
}

void BiliResultItem::refreshPartSelectionState()
{
    int selectedCount = 0;
    bool selectedPartsLoaded = true;
    for (const BiliPlayUrlInfo &part : m_info.parts) {
        if (part.selected) {
            ++selectedCount;
            if (part.audioStreams.isEmpty())
                selectedPartsLoaded = false;
        }
    }

    const int partCount = m_info.parts.size();
    partSelectBtn->setEnabled(partCount > 1);
    partSelectBtn->setText(
        partCount <= 1
            ? QStringLiteral("单P")
            : QStringLiteral("分P %1/%2").arg(selectedCount).arg(partCount));

    const bool canDownload = selectedCount > 0 && selectedPartsLoaded;
    quickDownloadBtn->setEnabled(canDownload);
    if (downloadBtn)
        downloadBtn->setEnabled(canDownload);
}

void BiliResultItem::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QWidget *child = childAt(event->pos());
        // 点击按钮不触发展开
        if (child && child->inherits("QAbstractButton")) {
            QWidget::mousePressEvent(event);
            return;
        }
        emit expandToggled(this);
    }
    QWidget::mousePressEvent(event);
}

QString BiliResultItem::formatDuration(qint64 milliseconds)
{
    const qint64 seconds = milliseconds / 1000;
    const qint64 m = seconds / 60;
    const qint64 s = seconds % 60;
    return QString("%1:%2").arg(m).arg(s, 2, 10, QChar('0'));
}

void BiliResultItem::refreshText()
{
    titleLabel->setText(m_info.title);
    titleLabel->setToolTip(m_info.title);
    metaLabel->setText(QString("UP主：%1  ·  %2  ·  播放量 %3")
        .arg(m_info.author, formatDuration(m_info.durationMilliseconds)).arg(m_info.playCount));
    infoLabel->setText(QString("BV号：%1\n时长：%2    分P：%3 P\n简介：%4")
        .arg(m_info.bvid, formatDuration(m_info.durationMilliseconds))
        .arg(m_info.parts.size()).arg(m_info.description.isEmpty() ? tr("暂无简介") : m_info.description));
}

void BiliResultItem::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateResponsiveLayout();
}

void BiliResultItem::updateResponsiveLayout()
{
    const bool compact = width() < 600;
    if (layoutModeSet && compactLayout == compact) return;
    compactLayout = compact;
    layoutModeSet = true;
    rowLayout->removeWidget(rowActions);
    if (compact) rowLayout->addWidget(rowActions, 1, 0, 1, 2, Qt::AlignRight);
    else rowLayout->addWidget(rowActions, 0, 2, Qt::AlignTop);
    detailLayout->setDirection(compact ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    buttonLayout->setDirection(compact ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    detailLayout->setAlignment(bigCoverLabel, Qt::AlignTop | Qt::AlignLeft);
    detailLayout->setAlignment(buttonWidget, compact ? Qt::AlignLeft : Qt::AlignTop);
    updateGeometry();
}
