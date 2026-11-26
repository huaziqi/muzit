#include "explorewidget.h"

ExploreWidget::ExploreWidget(DownloadManager *_downloadManager, QWidget *parent)
    : QWidget{parent} , downloadManager(_downloadManager){

    mainLayout = new QVBoxLayout(this);
    mainLayout->setAlignment(Qt::AlignTop);
    mainLayout->setContentsMargins(16, 0, 16, 0);
    manager = new QNetworkAccessManager();
    mainFont = common::vonwaoFont;

    initWeeklyMusic();
}

void ExploreWidget::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    weeklyMusicTopLayout->setDirection(width() < 520 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    updateGridColumns();
}

bool ExploreWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (currentWeekSongsArea && watched == currentWeekSongsArea->viewport() && event->type() == QEvent::Resize) {
        QTimer::singleShot(0, this, [this] { updateGridColumns(); });
    }
    return QWidget::eventFilter(watched, event);
}

void ExploreWidget::updateGridColumns()
{
    if (!currentWeekSongsArea) return;
    const int spacing = currentWeekSongsLayout->horizontalSpacing();
    const int columns = qBound(1, (currentWeekSongsArea->viewport()->width() + spacing) / (360 + spacing), 3);
    if (columns == currentGridColumn) return;
    currentGridColumn = columns;
    rebuildGridLayout();
}

void ExploreWidget::initWeeklyMenu()
{
    chooseWeekMenu = new QMenu(this);
    chooseWeekBtn = new QPushButton( " " + QString("第 %1 期 ").arg(weeklyIdVector.last().period) + timestampToDateTime(weeklyIdVector.last().time, "yyyy-MM-dd ") );
    chooseWeekBtn->setMenu(chooseWeekMenu);
    chooseWeekBtn->setContentsMargins(5, 5, 5, 5);
    weeklyMusicTopLayout->addWidget(chooseWeekBtn);

    for(int i = 0; i <= (weeklyIdVector.count() - 1) / 10; i ++){
        QMenu* tempMenu = new QMenu(QString("第%1期 ~ 第%2期").arg(i * 10 + 1).arg(qMin(weeklyIdVector.count(), (i + 1) * 10) ) );
        chooseWeekMenu->addMenu(tempMenu);
        for(int j = i * 10; j < qMin(weeklyIdVector.count(), (i + 1) * 10); j ++){
            QAction *action = new QAction(QString("第 %1 期 ").arg(weeklyIdVector.at(j).period));
            connect(action, &QAction::triggered, [j, this](){
                currentWeekId = weeklyIdVector.at(j).ID;
                chooseWeekBtn->setText(QString("第 %1 期 ").arg(weeklyIdVector.at(j).period) + timestampToDateTime(weeklyIdVector.at(j).time, "yyyy-MM-dd"));
                getCurrentWeekRank();
            });
            tempMenu->addAction(action);
        }
    }
}


void ExploreWidget::rebuildGridLayout()
{
    QLayoutItem* item;
    while ((item = currentWeekSongsLayout->takeAt(0)) != nullptr) {
        delete item;
    }

    if (currentRankSongWidgets.count() != currentRankSongs.count()) {
        for (MusicItemWidget *widget : currentRankSongWidgets)
            delete widget;
        currentRankSongWidgets.clear();

        for (MusicItem *song : currentRankSongs)
            currentRankSongWidgets.append(new MusicItemWidget(song));
    }

    // Clear old stretches when shrinking from three columns back to one.
    for (int column = 0; column < 3; ++column) {
        currentWeekSongsLayout->setColumnStretch(column, column < currentGridColumn ? 1 : 0);
        currentWeekSongsLayout->setColumnMinimumWidth(column, 0);
    }
    // 列数变化时只重新排列已有卡片，避免重复创建控件和请求封面。
    for (int i = 0; i < currentRankSongWidgets.count(); ++i) {
        currentWeekSongsLayout->addWidget(currentRankSongWidgets[i],
                                          i / currentGridColumn, i % currentGridColumn);
    }

    currentWeekSongsLayout->invalidate();
}

void ExploreWidget::clearRankWidgets()
{
    if (currentWeekSongsLayout) {
        while (QLayoutItem *item = currentWeekSongsLayout->takeAt(0))
            delete item;
    }

    for (MusicItemWidget *widget : currentRankSongWidgets)
        delete widget;
    currentRankSongWidgets.clear();
}


void ExploreWidget::initWeeklyMusic(){
//初始化weeklywidget
    weeklyMusicWidget = new QFrame(this);
    //weeklyMusicWidget->resize(this->width() - mainLayout->contentsMargins().right() * 2- mainLayout->contentsMargins().left() * 2, this->height());
    weeklyMusicWidget->setMinimumHeight(180);
    weeklyMusicWidget->setMaximumHeight(400);

    weeklyMusicWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    weeklyMusicWidget->setFrameShape(QFrame::Box);
    mainLayout->addWidget(weeklyMusicWidget);

    weeklyMusicLayout = new QVBoxLayout(weeklyMusicWidget);
    weeklyMusicLayout->setContentsMargins(5, 5, 5, 5);
    weeklyMusicLayout->setSpacing(10);


//初始化顶部
    weeklyMusicTopLayout = new QHBoxLayout();
    weeklyMusicLayout->addLayout(weeklyMusicTopLayout);
//初始化label
    weeklyInfoLabel = new QLabel("<a href = \"https://music.bilibili.com/pc/rank\">bilibili音乐榜</a>");
    weeklyInfoLabel->setOpenExternalLinks(true);
    weeklyMusicTopLayout->addWidget(weeklyInfoLabel);
    weeklyMusicTopLayout->addStretch(1);
    mainFont.setPixelSize(20);
    weeklyInfoLabel->setFont(mainFont);

//获取信息
    getWeeklyHTMLInfo();

}

void ExploreWidget::initCurrentWeekMusic(){
//初始化Layout和Widget
    currentWeekSongsWidget = new QWidget(this);
    currentWeekSongsLayout = new QGridLayout(currentWeekSongsWidget);
    currentWeekSongsLayout->setContentsMargins(0, 0, 0, 0);
    currentWeekSongsLayout->setSpacing(10);
//设置歌曲布局的scrollArea
    currentWeekSongsArea = new QScrollArea();
    currentWeekSongsArea->setContentsMargins(0, 0, 0, 0);
    //currentWeekSongsArea->setHorizontalScrollBar(nullptr);
    currentWeekSongsArea->setWidget(currentWeekSongsWidget);
    currentWeekSongsArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    currentWeekSongsArea->setWidgetResizable(true);
    currentWeekSongsArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    currentWeekSongsArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    weeklyMusicLayout->addWidget(currentWeekSongsArea, 1);

    currentWeekSongsArea->viewport()->installEventFilter(this);

//布局已经初始化
    weeklyMusicLayoutInited = true;
}

void ExploreWidget::getWeeklyHTMLInfo(){

    weeklyIdReply = downloadManager->fetch(BilibiliApi::weeklyPeriods());
    // connect(weeklyIdReply, &QNetworkReply::downloadProgress, [](qint64 bytesReceived, qint64 bytesTotal){
    //     if(bytesTotal > 0){
    //         qDebug() << bytesReceived << "/" << bytesTotal;
    //         if(bytesReceived == bytesTotal)
    //             qDebug() << "已完成下载";
    //     }
    // });
    connect(weeklyIdReply, &QNetworkReply::finished, [this]{ //处理获取到的数据
        QByteArray byteArray = weeklyIdReply->readAll();
        QJsonDocument weeklyIdDoc = QJsonDocument::fromJson(byteArray);
        if(weeklyIdDoc.isObject()){
            QJsonObject weeklyObj = weeklyIdDoc.object();
            weeklyObj = weeklyObj["data"].toObject();
            weeklyObj = weeklyObj["list"].toObject();
            for(auto key : weeklyObj.keys()){
                QJsonArray yearlyArray = weeklyObj[key].toArray();
                for(int i = 0; i < yearlyArray.count(); i ++){
                    QJsonObject eachPriod = yearlyArray[i].toObject();
                    weeklyIdVector.append({eachPriod["ID"].toInt(), eachPriod["priod"].toInt(), eachPriod["publish_time"].toInt()});
                }
            }
            std::sort(weeklyIdVector.begin(), weeklyIdVector.end(), [](const WeeklyInfo& a, const WeeklyInfo& b){
                return a.period < b.period;
            });
        }
        if (weeklyIdVector.isEmpty()) { weeklyIdReply->deleteLater(); return; }
        currentWeekId = weeklyIdVector.last().ID; //ID是真实的期数而不是index
        initWeeklyMenu();
        getCurrentWeekRank();
        weeklyIdReply->deleteLater();
    });
}

//获取本周榜单音乐信息
void ExploreWidget::getCurrentWeekRank()
{
    if(currentWeekId == -1)
        return;

    clearRankWidgets();
    while(!currentRankSongs.empty()){
        MusicItem* tempItem = currentRankSongs.last();
        currentRankSongs.pop_back();
        delete tempItem;
    }

    currentRankReply = downloadManager->fetch(BilibiliApi::weeklySongs(currentWeekId));
    // connect(currentRankReply, &QNetworkReply::downloadProgress, [](qint64 bytesReceived, qint64 bytesTotal){
    //     if(bytesTotal > 0){
    //         qDebug() << bytesReceived << "/" << bytesTotal;
    //         if(bytesReceived == bytesTotal)
    //             qDebug() << "已完成下载";
    //     }
    // });
    connect(currentRankReply, &QNetworkReply::finished, [this]{
        QByteArray byteArray = currentRankReply->readAll();
        QJsonDocument currentRankInfo = QJsonDocument::fromJson(byteArray);
        if(currentRankInfo.isObject()){
            QJsonObject weekObj = currentRankInfo.object();
            weekObj = weekObj["data"].toObject();
            QJsonArray weekArray = weekObj["list"].toArray();
            for(int i = 0; i < weekArray.count(); i ++){
                QJsonObject songObj = weekArray[i].toObject();
                currentRankSongs.append(new MusicItem(songObj["creation_bvid"].toString(), songObj["creation_title"].toString(), songObj["creation_nickname"].toString(),\
                            songObj["creation_cover"].toString(),songObj["creation_play"].toInt(), songObj["creation_duration"].toInt(), songObj["rank"].toInt()));
            }
        }
        if(!weeklyMusicLayoutInited)
            initCurrentWeekMusic();
        updateGridColumns();
        rebuildGridLayout();
        currentRankReply->deleteLater();
    });

}

QString ExploreWidget::timestampToDateTime(int timestamp, QString dateText)
{
    QDateTime datetime = QDateTime::fromSecsSinceEpoch(timestamp);
    datetime = datetime.toLocalTime();
    return datetime.toString(dateText);
}
