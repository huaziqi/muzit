#include <QtTest>
#include <QSignalSpy>
#include <QPalette>
#include "ui/components/controls.h"
#include "ui/pages/explore/musicitemwidget.h"
#include "ui/pages/download/bilibili/biliresultlist.h"
#include <QScrollBar>
using namespace muzit::ui;

class ControlsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { ThemeManager::instance().apply(Theme::light()); }
    void themeUpdatesExistingWidgets() {
        TextField field; field.show(); QTest::qWait(10);
        QSignalSpy spy(&ThemeManager::instance(), &ThemeManager::themeChanged);
        auto theme = Theme::dark(); theme.setAccent(QColor("#f3e743"));
        ThemeManager::instance().apply(theme);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(qApp->palette().color(QPalette::Highlight), theme.accent);
        QCOMPARE(theme.onAccent, QColor(Qt::black));
        field.ensurePolished();
        QCOMPARE(field.palette().color(QPalette::Text), theme.text);
        theme.setAccent(QColor("#101030")); QCOMPARE(theme.onAccent, QColor(Qt::white));
        const auto previous = theme.accent; theme.setAccent(QColor()); QCOMPARE(theme.accent, previous);
    }
    void busyBlocksActivationAndRestoresState() {
        Button button("Submit"); button.show(); QSignalSpy spy(&button, &QPushButton::clicked);
        button.setBusy(true); button.setBusy(true);
        QTest::mouseClick(&button, Qt::LeftButton); button.click();
        QCOMPARE(spy.count(), 0); QVERIFY(!button.isEnabled());
        button.setBusy(false); QVERIFY(button.isEnabled()); button.click(); QCOMPARE(spy.count(),1);
        QCOMPARE(button.text(), QString("Submit"));
        button.setEnabled(false); button.setBusy(true); button.setBusy(false); QVERIFY(!button.isEnabled());
    }
    void segmentIdsAndSignals() {
        SegmentedControl control;
        QVERIFY(control.addOption(10,"One")); QVERIFY(control.addOption(20,"Two"));
        QVERIFY(!control.addOption(20,"Duplicate")); QVERIFY(!control.addOption(-1,"Invalid"));
        QCOMPARE(control.currentId(),10);
        QSignalSpy spy(&control, &SegmentedControl::currentChanged);
        control.setCurrentId(20); QCOMPARE(control.currentId(),20); QCOMPARE(spy.count(),1);
        control.setCurrentId(20); control.setCurrentId(99); QCOMPARE(spy.count(),1);
    }
    void busyInsideDisabledParent() {
        QWidget parent; Button child("Submit", &parent);
        parent.setEnabled(false); child.setBusy(true); child.setBusy(false);
        parent.setEnabled(true); QVERIFY(child.isEnabled());
    }
    void errorRecoveryAndOwnership() {
        auto *input = new TextField;
        FormField field("Title", input, "Hint");
        QCOMPARE(input->parentWidget(), &field);
        field.setError("Required"); QCOMPARE(input->error(), QString("Required"));
        QVERIFY(input->property("uiInvalid").toBool());
        field.setError({}); QVERIFY(input->error().isEmpty()); QVERIFY(!input->property("uiInvalid").toBool());
    }
    void keyboardActivation() {
        Button button("Go"); button.show(); button.setFocus();
        QSignalSpy spy(&button, &QPushButton::clicked);
        QTest::keyClick(&button, Qt::Key_Space); QCOMPARE(spy.count(),1);
        button.setBusy(true); QTest::keyClick(&button, Qt::Key_Space); QCOMPARE(spy.count(),1);
    }
    void videoCardsStayInsideViewport() {
        ThemeManager::instance().apply(Theme::light());
        BiliVideoInfo info;
        info.title = QStringLiteral("很长的视频标题与音乐介绍 ").repeated(12);
        info.author = QStringLiteral("作者名称").repeated(8);
        info.description = QStringLiteral("介绍需要随着窗口自动换行。\nhttps://example.com/") + QString(300, 'x');
        info.bvid = "BV1234567890";
        BiliResultList list; list.resize(380, 700); list.setResults({info}); list.show();
        auto *item = list.findChild<BiliResultItem *>();
        QVERIFY(item);
        item->setExpanded(true);
        QTest::qWait(200);
        auto *area = list.findChild<QScrollArea *>();
        for (int width : {320, 380, 620, 960, 320}) {
            list.resize(width, 700); QTest::qWait(50);
            QCOMPARE(area->horizontalScrollBar()->maximum(), 0);
            QVERIFY(area->widget()->width() <= area->viewport()->width());
            for (auto *child : item->findChildren<QWidget *>()) {
                if (!child->isVisible()) continue;
                const int left = child->mapTo(item, QPoint()).x();
                QVERIFY2(left >= 0 && left + child->width() <= item->width(), qPrintable(QString("%1 at %2..%3 exceeds card %4").arg(child->metaObject()->className()).arg(left).arg(left + child->width()).arg(item->width())));
            }
            for (auto *label : item->findChildren<QLabel *>()) {
                if (!label->text().isEmpty() && label->wordWrap())
                    QVERIFY2(label->height() >= label->heightForWidth(label->width()), "Wrapped text is clipped vertically");
            }
        }
        item->setExpanded(false); item->setExpanded(true); QTest::qWait(200);
        QVERIFY(item->isExpanded());
        if (qEnvironmentVariableIsSet("MUZIT_CAPTURE_LAYOUT")) list.grab().save("video-narrow.png");
    }
    void unbrokenTextWraps() {
        WrappedLabel label(QString(300, 'x'));
        QVERIFY(label.heightForWidth(100) > label.fontMetrics().height() * 10);
        QVERIFY(label.heightForWidth(100) > label.heightForWidth(400));
        label.setText("short");
        QVERIFY(label.heightForWidth(100) < label.fontMetrics().height() * 2);
    }
    void repeatedTextLayoutCost() {
        WrappedLabel label(QStringLiteral("用于测试动画中重复测量的长简介，").repeated(300));
        QElapsedTimer timer; timer.start();
        int height = 0;
        for (int i = 0; i < 1000; ++i) height = label.heightForWidth(320);
        QVERIFY(height > 0);
        qInfo() << "1000 repeated text measurements (ms):" << timer.elapsed();
    }
    void wrappedLayoutCacheInvalidation() {
        WrappedLabel label(QString(300, 'x'));
        const int initial = label.heightForWidth(160);
        QFont larger = label.font(); larger.setPointSize(24); label.setFont(larger);
        QVERIFY(label.heightForWidth(160) > initial);
        label.setText("short");
        QVERIFY(label.heightForWidth(160) < initial);
    }
    void collapseClipsContentAndReverses() {
        QWidget window;
        auto *layout = new QVBoxLayout(&window);
        auto *body = new QWidget;
        auto *bodyLayout = new QVBoxLayout(body);
        bodyLayout->addWidget(new WrappedLabel(QStringLiteral("详情正文自动换行。").repeated(20)));
        auto *panel = new CollapsiblePanel(body);
        layout->addWidget(panel); layout->addStretch();
        window.resize(400, 700); window.show();
        panel->setExpanded(true); QTest::qWait(220);
        const QSize contentSize = body->size();
        panel->setExpanded(false); QTest::qWait(50);
        QCOMPARE(body->size(), contentSize);
        QVERIFY(panel->height() < body->height());
        const int interruptedHeight = panel->height();
        panel->setExpanded(true);
        QCOMPARE(panel->height(), interruptedHeight);
        QTest::qWait(220);
        QVERIFY(panel->isVisible()); QCOMPARE(body->size(), contentSize);
        panel->setExpanded(false); QTest::qWait(220);
        QVERIFY(panel->isHidden());
        panel->setExpanded(true); window.resize(600, 700); QTest::qWait(220);
        QVERIFY(panel->isVisible());
        QCOMPARE(body->width(), panel->width());
        QVERIFY(panel->height() >= body->height());
    }
    void exploreCardWrapsWithoutCover() {
        MusicItem song("BV123", QStringLiteral("探索音乐的长标题").repeated(12), QString(150, 'a'), {}, 123, 245);
        QScrollArea area; area.setWidgetResizable(true); area.resize(360, 500);
        auto *card = new MusicItemWidget(&song); area.setWidget(card); area.show();
        for (int width : {300, 420, 800, 300}) {
            area.resize(width, 500); QTest::qWait(100);
            QCOMPARE(area.horizontalScrollBar()->maximum(), 0);
            QVERIFY(card->width() <= area.viewport()->width());
            for (auto *label : card->findChildren<QLabel *>()) {
                const int right = label->mapTo(card, QPoint()).x() + label->width();
                QVERIFY(right <= card->width());
                if (!label->text().isEmpty()) {
                    QVERIFY(label->width() <= 360);
                    QVERIFY(label->height() >= label->heightForWidth(label->width()));
                }
            }
        }
        if (qEnvironmentVariableIsSet("MUZIT_CAPTURE_LAYOUT")) area.grab().save("explore-narrow.png");
    }
};
QTEST_MAIN(ControlsTest)
#include "main.moc"
