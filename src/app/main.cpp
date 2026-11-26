#include "mainwidget.h"

#include <QApplication>
#include "ui/theme/theme.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    muzit::ui::ThemeManager::instance().apply(muzit::ui::Theme::light());

    qSetMessagePattern(
        "[%{time hh:mm:ss.zzz}] "
        "[%{type}] "
        "[%{threadid}] "
        "%{file}:%{line} "
        "%{function} | "
        "%{message}"
        );
    MainWidget w;
    w.show();
    return a.exec();
}
