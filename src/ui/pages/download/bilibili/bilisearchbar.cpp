#include "ui/components/controls.h"
#include "bilisearchbar.h"

BiliSearchBar::BiliSearchBar(QWidget *parent)
    : QWidget{parent}
{
    mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(8, 6, 8, 6);
    mainLayout->setSpacing(6);

    // 搜索类型切换按钮组
    typeGroup = new QButtonGroup(this);
    keywordBtn = new muzit::ui::Button("关键词");
    bvidBtn = new muzit::ui::Button("BV号");
    for (auto *btn : {keywordBtn, bvidBtn}) {
        btn->setCheckable(true);
        btn->setMinimumHeight(muzit::ui::Metrics::mediumHeight);
        btn->setMinimumWidth(56);
    }
    keywordBtn->setChecked(true);
    typeGroup->addButton(keywordBtn, static_cast<int>(BiliSearchType::Keyword));
    typeGroup->addButton(bvidBtn,    static_cast<int>(BiliSearchType::BvId));
    typeGroup->setExclusive(true);

    // 搜索框
    searchInput = new muzit::ui::TextField();
    searchInput->setPlaceholderText("搜索视频标题 / 输入 BVxxxxxxx");
    searchInput->setMinimumHeight(muzit::ui::Metrics::mediumHeight);
    connect(searchInput, &QLineEdit::returnPressed, this, &BiliSearchBar::onSearchClicked);

    // 搜索按钮
    searchBtn = new muzit::ui::Button("搜索");
    muzit::ui::setRole(searchBtn, "primary");
    connect(searchBtn, &QPushButton::clicked, this, &BiliSearchBar::onSearchClicked);

    // 每页条数
    QLabel *pageSizeLabel = new QLabel("每页");
    pageSizeLabel->setMinimumHeight(muzit::ui::Metrics::mediumHeight);
    pageSizeBox = new QComboBox();
    pageSizeBox->addItems({"10", "20", "30"});
    pageSizeBox->setMinimumSize(64, muzit::ui::Metrics::mediumHeight);
    QLabel *tiao = new QLabel("条");
    tiao->setMinimumHeight(muzit::ui::Metrics::mediumHeight);

    mainLayout->addWidget(keywordBtn);
    mainLayout->addWidget(bvidBtn);
    mainLayout->addWidget(searchInput, 1);
    mainLayout->addWidget(searchBtn);
    mainLayout->addWidget(pageSizeLabel);
    mainLayout->addWidget(pageSizeBox);
    mainLayout->addWidget(tiao);
}

void BiliSearchBar::searchFinished(const QString &error)
{
    Q_UNUSED(error);
    searchBtn->setDisabled(false);
}

void BiliSearchBar::onSearchClicked()
{
    searchBtn->setDisabled(true);
    QString keyword = searchInput->text().trimmed();
    if (keyword.isEmpty()) {
        searchBtn->setDisabled(false);
        return;
    }
    auto type = static_cast<BiliSearchType>(typeGroup->checkedId());
    int pageSize = pageSizeBox->currentText().toInt();
    emit searchRequested(keyword, type, pageSize);
}
