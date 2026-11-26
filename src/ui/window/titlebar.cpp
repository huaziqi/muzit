#include "ui/components/controls.h"
#include "titlebar.h"

TitleBar::TitleBar(QWidget *parent)
    : QWidget{parent}
{

    mainLayout = new QHBoxLayout(this);
    this->setLayout(mainLayout);
    mainLayout->setSpacing(4);
    mainLayout->setContentsMargins(0, 0, 0, 0);


    titleLabel = new QLabel(this);
    mainLayout->addWidget(titleLabel);
    titleLabel->setAlignment(Qt::AlignCenter);
    muzit::ui::setRole(titleLabel, "body");

    using namespace muzit::ui;
    minimunButton = new IconButton(Symbol::Minimize, tr("最小化"), this);
    maximumButton = new IconButton(Symbol::Maximize, tr("最大化 / 还原"), this);
    closeButton = new IconButton(Symbol::Close, tr("关闭"), this);
    minimunButton->setObjectName("miniButton");
    maximumButton->setObjectName("maxiButton");
    closeButton->setObjectName("closeButton");
    setRole(closeButton, "danger");
    for (auto *button : {minimunButton, maximumButton, closeButton}) {
        mainLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, &TitleBar::onButtonClicked);
    }
    window()->installEventFilter(this);
}

void TitleBar::setTitle(const QString &title)
{
    titleLabel->setText(title);
}

bool TitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == window() && event->type() == QEvent::WindowStateChange) {
        static_cast<muzit::ui::IconButton *>(maximumButton)->setSymbol(
            window()->isMaximized() ? muzit::ui::Symbol::Restore : muzit::ui::Symbol::Maximize);
    }
    return QWidget::eventFilter(watched, event);
}

void TitleBar::onButtonClicked()
{

    QPushButton *sendedButton = qobject_cast<QPushButton*>(sender());

    if(sendedButton->objectName() == "closeButton"){
        emit buttonEvent("closeWindow");
    }else if(sendedButton->objectName() == "miniButton"){
        emit buttonEvent("miniWindow");
    }else if(sendedButton->objectName() == "maxiButton"){
        emit buttonEvent("maxiWindow");
    }

}

void TitleBar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QWindow *handle = window()->windowHandle();
        if (handle && handle->startSystemMove()) {
            event->accept();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit buttonEvent("maxiWindow");
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

