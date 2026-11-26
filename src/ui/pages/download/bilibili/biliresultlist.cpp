#include "ui/components/controls.h"
#include "biliresultlist.h"

BiliResultList::BiliResultList(QWidget *parent)
    : QWidget{parent}
{
    mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    initScrollArea();
    initPagination();
}

void BiliResultList::initScrollArea()
{
    scrollContent = new QWidget();
    scrollLayout  = new QVBoxLayout(scrollContent);
    scrollLayout->setContentsMargins(8, 8, 8, 8);
    scrollLayout->setSpacing(4);
    scrollLayout->setAlignment(Qt::AlignTop);

    scrollArea = new QScrollArea();
    scrollArea->setWidget(scrollContent);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // Reserve the scrollbar width so expansion cannot change every card's text width.
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    mainLayout->addWidget(scrollArea, 1);
}

void BiliResultList::initPagination()
{
    QWidget *paginationWidget = new QWidget();
    paginationLayout = new QHBoxLayout(paginationWidget);
    paginationLayout->setContentsMargins(0, 4, 0, 4);
    paginationLayout->setSpacing(4);
    paginationLayout->setAlignment(Qt::AlignHCenter);

    prevBtn = new muzit::ui::Button("◀");
    prevBtn->setFixedSize(36, 36);
    paginationLayout->addWidget(prevBtn);

    for (int i = 1; i <= 3; ++i) {
        QPushButton *btn = new muzit::ui::Button(QString::number(i));
        btn->setFixedSize(36, 36);
        btn->setCheckable(true);
        if (i == 1) btn->setChecked(true);
        pageButtons.append(btn);
        paginationLayout->addWidget(btn);
    }

    nextBtn = new muzit::ui::Button("▶");
    nextBtn->setFixedSize(36, 36);
    paginationLayout->addWidget(nextBtn);

    mainLayout->addWidget(paginationWidget);
}

void BiliResultList::setResults(const QVector<BiliVideoInfo> &results)
{
    clear();
    for (const BiliVideoInfo &info : results) {
        BiliResultItem *item = new BiliResultItem(info);
        connect(item, &BiliResultItem::expandToggled,
                this, &BiliResultList::onItemExpandToggled);
        connect(item, &BiliResultItem::downloadRequested,
                this, &BiliResultList::downloadRequested);
        connect(item, &BiliResultItem::partsSelectionChanged,
                this, &BiliResultList::partsSelectionChanged);
        connect(item, &BiliResultItem::favoriteRequested,
                this, &BiliResultList::favoriteRequested);
        scrollLayout->addWidget(item);
        resultItems.append(item);
    }

}

void BiliResultList::updateVideoInfo(const BiliVideoInfo &info)
{
    for (BiliResultItem *item : resultItems) {
        if (item->videoInfo().bvid == info.bvid) {
            item->setVideoInfo(info);
            return;
        }
    }
}

//清除列表
void BiliResultList::clear()
{
    expandedItem = nullptr;
    resultItems.clear();
    QLayoutItem *child;
    while ((child = scrollLayout->takeAt(0)) != nullptr) {
        if (QWidget *w = child->widget()) {
            w->deleteLater();
        }
        delete child;
    }
}

//展开
void BiliResultList::onItemExpandToggled(BiliResultItem *item)
{
    // expandToggled fires before BiliResultItem updates m_expanded,
    // so isExpanded() still reflects the pre-click state here.
    if (expandedItem && expandedItem != item) {
        expandedItem->setExpanded(false);
    }
    bool nowExpanded = !item->isExpanded();
    item->setExpanded(nowExpanded);
    expandedItem = nowExpanded ? item : nullptr;

    if (nowExpanded)
        emit itemSelected(item->videoInfo());
}
