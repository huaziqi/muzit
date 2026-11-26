#ifndef EXPLOREWIDGET_H
#define EXPLOREWIDGET_H

#include "ui/uicommon.h"
#include "musicitem.h"
#include "musicitemwidget.h"
#include "core/download/downloadmanager.h"
#include "platforms/bilibili/api/bilibiliapi.h"

struct WeeklyInfo{
    int ID; // list_id
    int period; //期号
    int time; //发布时间戳
};

class ExploreWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ExploreWidget(DownloadManager *_downloadManager, QWidget *parent = nullptr);
private:

    DownloadManager* downloadManager;
    QNetworkAccessManager *manager;
    QVBoxLayout *mainLayout;
    QFont mainFont;

    // QNetworkRequest *weeklyIdRequest;
    QNetworkReply *weeklyIdReply;
    QFrame* weeklyMusicWidget;

    QVBoxLayout *weeklyMusicLayout; //每周音乐榜
    QHBoxLayout *weeklyMusicTopLayout; //顶部布局
    QLabel* weeklyInfoLabel;
    QMenu* chooseWeekMenu;
    QScrollArea *chooseWeekArea;
    QPushButton* chooseWeekBtn;
    QVector<WeeklyInfo> weeklyIdVector; //每周id信息数组
    QVector<QAction*> weeklyActionVector; //每周的action数组
    int currentWeekId = -1;
//每周音乐部分控件
    // QNetworkRequest *currentRankRequest;
    QNetworkReply *currentRankReply;
    QVector<MusicItem*> currentRankSongs;
    QScrollArea* currentWeekSongsArea = nullptr;
    QWidget* currentWeekSongsWidget = nullptr;
    QGridLayout* currentWeekSongsLayout = nullptr;
    QVector<MusicItemWidget*> currentRankSongWidgets;
    int currentGridColumn = -1;
    void rebuildGridLayout();
    void updateGridColumns();
    void clearRankWidgets();
    bool weeklyMusicLayoutInited = false;//判断是否初始化过了


protected:
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    //初始化函数
    void initWeeklyMenu(); //初始化每周菜单
    void initWeeklyMusic();
    void initCurrentWeekMusic();
    void getWeeklyHTMLInfo();
    void getCurrentWeekRank();

    QString timestampToDateTime(int timestamp, QString dateText);
signals:
};

#endif // EXPLOREWIDGET_H
