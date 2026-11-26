#include "musicitemwidget.h"
#include "ui/components/controls.h"

MusicItemWidget::MusicItemWidget(MusicItem* _musicItem, QWidget *parent)
    : QWidget{parent}
{
    this->setAttribute(Qt::WA_StyledBackground);

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    musicItem = _musicItem;
    musicItem->setWidget(this);
    mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 10);

    coverResizeTimer = new QTimer(this);
    coverResizeTimer->setSingleShot(true);
    coverResizeTimer->setInterval(80);
    connect(coverResizeTimer, &QTimer::timeout,
            this, &MusicItemWidget::updateCoverPixmap);

    manager = new QNetworkAccessManager(this);

    initLayout();
    gotCover();
}

MusicItemWidget::~MusicItemWidget(){

}

void MusicItemWidget::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);

    updateCardWidth();
}

void MusicItemWidget::updateCardWidth()
{
    const auto margins = mainLayout->contentsMargins();
    const int available = qMax(1, width() - margins.left() - margins.right() - mainLayout->spacing());
    // The cover never competes with the introduction for all available space.
    pendingCoverWidth = qBound(64, available * 2 / 5, 180);
    coverLabel->setFixedSize(pendingCoverWidth, qRound(pendingCoverWidth * aspectRadio));
    if (lastWidth != pendingCoverWidth)
        coverResizeTimer->start();
}

void MusicItemWidget::updateCoverPixmap()
{
    if (originCoverPixmap.isNull() || pendingCoverWidth <= 0)
        return;
    coverPixMap = originCoverPixmap.scaled(coverLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QPainter painter(&coverPixMap);
    const int seconds = musicItem->duration;
    const QString duration = seconds >= 3600
        ? QString("%1:%2:%3").arg(seconds / 3600).arg(seconds / 60 % 60, 2, 10, QChar('0')).arg(seconds % 60, 2, 10, QChar('0'))
        : QString("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0'));
    QFont overlayFont = font(); overlayFont.setPixelSize(11);
    painter.setFont(overlayFont);
    const QSize textSize(painter.fontMetrics().horizontalAdvance(duration) + 8, painter.fontMetrics().height() + 4);
    const QRect overlay(QPoint(coverPixMap.width() - textSize.width() - 4, coverPixMap.height() - textSize.height() - 4), textSize);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen); painter.setBrush(QColor(0, 0, 0, 160));
    painter.drawRoundedRect(overlay, 3, 3);
    painter.setPen(Qt::white); painter.drawText(overlay, Qt::AlignCenter, duration);
    painter.end();
    coverLabel->setPixmap(coverPixMap);
    lastWidth = pendingCoverWidth;
}

void MusicItemWidget::gotCover()
{
    if (musicItem->coverUrl.isEmpty()) return;
    const QString directory = common::cachePath + "/muzit/cover";
    coverFileName = directory + "/" + QCryptographicHash::hash(musicItem->coverUrl.toUtf8(), QCryptographicHash::Md5).toHex();
    originCoverPixmap.load(coverFileName);
    if (!originCoverPixmap.isNull()) {
        updateCoverPixmap();
        return;
    }
    auto *reply = manager->get(QNetworkRequest(QUrl(musicItem->coverUrl)));
    connect(reply, &QNetworkReply::finished, this, [this, reply, directory] {
        const QByteArray bytes = reply->readAll();
        if (reply->error() == QNetworkReply::NoError && originCoverPixmap.loadFromData(bytes)) {
            if (QDir().mkpath(directory)) {
                QFile file(coverFileName);
                if (file.open(QIODevice::WriteOnly)) file.write(bytes);
            }
            updateCoverPixmap();
        }
        reply->deleteLater();
    });
}

void MusicItemWidget::initLayout()
{
    coverLabel = new QLabel(this);
    coverLabel->setAlignment(Qt::AlignCenter);
    mainLayout->setSpacing(12);
    mainLayout->addWidget(coverLabel, 0, Qt::AlignTop);
    infoWidget = new QWidget(this);
    infoWidget->setMaximumWidth(360);
    infoWidget->setMinimumWidth(0);
    infoWidget->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    mainLayout->addWidget(infoWidget, 1);
    initInfo();
    updateCardWidth();
}

void MusicItemWidget::initInfo()
{
    infoLayout = new QVBoxLayout(infoWidget);
    infoLayout->setSpacing(2);
    infoLayout->setContentsMargins(0, 10, 0, 5);

    titleLabel = new muzit::ui::WrappedLabel(musicItem->title);
    titleLabel->setWordWrap(true);
    titleLabel->setAlignment(Qt::AlignTop);
    authorLabel = new muzit::ui::WrappedLabel(musicItem->author);
    authorLabel->setMargin(0);
    playedNumLabel = new QLabel(QString::number(musicItem->playedNum));
    playedNumLabel->setMargin(0);

    for (auto *label : {titleLabel, authorLabel, playedNumLabel}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        label->setToolTip(label->text());
        QSizePolicy policy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        label->setSizePolicy(policy);
        label->setMinimumWidth(0);
    }
    infoLayout->addWidget(titleLabel);
    infoLayout->addWidget(authorLabel);
    infoLayout->addWidget(playedNumLabel);
    infoLayout->addStretch(1);
}

