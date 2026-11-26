#include <QApplication>
#include <QCheckBox>
#include <QRadioButton>
#include <QComboBox>
#include <QSpinBox>
#include <QProgressBar>
#include <QSlider>
#include <QScrollArea>
#include <QColorDialog>
#include <QTimer>
#include "ui/components/controls.h"

using namespace muzit::ui;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("Muzit UI Gallery");
    ThemeManager::instance().apply(Theme::light());
    if (app.arguments().contains("--dark")) ThemeManager::instance().apply(Theme::dark());
    QWidget window; window.setWindowTitle("Muzit · UI Gallery"); window.resize(860, 760);
    auto *outer = new QVBoxLayout(&window);
    auto *scroll = new QScrollArea; scroll->setWidgetResizable(true); outer->addWidget(scroll);
    auto *content = new QWidget; scroll->setWidget(content);
    auto *layout = new QVBoxLayout(content); layout->setContentsMargins(24,24,24,24); layout->setSpacing(16);
    layout->addWidget(new Text("Muzit UI", TextRole::Title));
    layout->addWidget(new Text("主题、交互状态与通用组件预览", TextRole::Secondary));
    auto *themeRow = new QHBoxLayout;
    auto *themes = new SegmentedControl; themes->addOption(0,"浅色"); themes->addOption(1,"深色");
    themes->setCurrentId(app.arguments().contains("--dark") ? 1 : 0);
    auto *accent = new Button("自定义强调色");
    themeRow->addWidget(themes); themeRow->addWidget(accent); themeRow->addStretch(); layout->addLayout(themeRow);
    QObject::connect(themes, &SegmentedControl::currentChanged, &window, [](int id) {
        ThemeManager::instance().apply(id == 0 ? Theme::light() : Theme::dark());
    });
    QObject::connect(accent, &QPushButton::clicked, &window, [&window] {
        auto theme = ThemeManager::instance().theme();
        QColor color = QColorDialog::getColor(theme.accent, &window, "强调色");
        if (color.isValid()) { theme.setAccent(color); ThemeManager::instance().apply(theme); }
    });
    auto *buttons = new Card; layout->addWidget(buttons);
    buttons->contentLayout()->addWidget(new Text("按钮", TextRole::Heading));
    auto *row = new QHBoxLayout;
    const QStringList names = {"普通", "主按钮", "弱化", "危险", "导航"};
    for (int i=0; i<5; ++i) { auto *b = new Button(names[i]); b->setVariant(static_cast<ButtonVariant>(i)); row->addWidget(b); }
    buttons->contentLayout()->addLayout(row);
    auto *states = new QHBoxLayout;
    for (int i=0; i<3; ++i) { auto *b = new Button(QStringList{"小号", "标准", "大号"}[i]); b->setControlSize(static_cast<ControlSize>(i)); states->addWidget(b,0,Qt::AlignVCenter); }
    auto *disabled = new Button("禁用"); disabled->setEnabled(false); states->addWidget(disabled);
    auto *checked = new Button("选中"); checked->setCheckable(true); checked->setChecked(true); states->addWidget(checked);
    auto *busy = new Button("模拟提交"); states->addWidget(busy);
    QObject::connect(busy, &QPushButton::clicked, busy, [busy] { busy->setBusy(true); QTimer::singleShot(1500, busy, [busy] { busy->setBusy(false); }); });
    buttons->contentLayout()->addLayout(states);
    auto *icons = new QHBoxLayout;
    const QStringList iconNames = {"关闭", "最小化", "最大化", "还原", "上一首", "下一首", "播放", "暂停", "搜索", "添加", "更多", "下载"};
    for (int i=0; i<iconNames.size(); ++i) icons->addWidget(new IconButton(static_cast<Symbol>(i), iconNames[i]));
    icons->addStretch(); buttons->contentLayout()->addLayout(icons);
    auto *form = new Card; layout->addWidget(form);
    form->contentLayout()->addWidget(new Text("表单与反馈", TextRole::Heading));
    auto *input = new TextField; input->setPlaceholderText("输入歌曲名称");
    auto *field = new FormField("歌曲名称", input, "此处展示提示文字和校验错误"); form->contentLayout()->addWidget(field);
    auto *invalid = new QCheckBox("显示校验错误"); form->contentLayout()->addWidget(invalid);
    QObject::connect(invalid, &QCheckBox::toggled, field, [field](bool b) { field->setError(b ? "请输入有效的歌曲名称" : ""); });
    auto *options = new QHBoxLayout; auto *combo = new QComboBox; combo->addItems({"MP3", "FLAC", "M4A"});
    options->addWidget(new FormField("格式",combo)); auto *number = new QSpinBox; options->addWidget(new FormField("数量", number));
    options->addWidget(new QRadioButton("单选")); form->contentLayout()->addLayout(options);
    auto *progress = new QProgressBar; progress->setValue(42); form->contentLayout()->addWidget(progress);
    auto *slider = new QSlider(Qt::Horizontal); slider->setValue(42); form->contentLayout()->addWidget(slider);
    QObject::connect(slider, &QSlider::valueChanged, progress, &QProgressBar::setValue);
    auto *empty = new EmptyState("还没有音乐", "导入本地音乐后，会在这里显示。"); empty->setActionText("导入音乐"); layout->addWidget(empty);
    layout->addStretch(); window.show();
    const int captureIndex = app.arguments().indexOf("--capture");
    if (captureIndex >= 0 && captureIndex + 1 < app.arguments().size()) {
        const QString path = app.arguments().at(captureIndex + 1);
        QTimer::singleShot(200, &window, [&window, path, &app] { app.exit(window.grab().save(path) ? 0 : 1); });
    } else if (app.arguments().contains("--smoke")) QTimer::singleShot(200, &app, &QApplication::quit);
    return app.exec();
}
