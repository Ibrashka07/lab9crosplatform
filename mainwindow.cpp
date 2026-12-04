#include "mainwindow.h"
#include "overlays.h"
#include "spinner.h"

#include <QComboBox>
#include <QDebug>
#include <QEasingCurve>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QParallelAnimationGroup>
#include <QPauseAnimation>
#include <QPlainTextEdit>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QSequentialAnimationGroup>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("AnimationDemo — QPropertyAnimation"));
    resize(900, 560);

    // --- Сцена ---
    m_stage = new QFrame(this);
    m_stage->setFrameShape(QFrame::StyledPanel);
    m_stage->setStyleSheet(QStringLiteral("QFrame { background: #ecf0f1; }"));
    m_stage->setMinimumHeight(300);

    // Демо-бокс: анимируем его geometry/pos/size
    m_demoBox = new QWidget(m_stage);
    m_demoBox->setStyleSheet(QStringLiteral("background: #e67e22; border-radius: 8px;"));
    m_demoBox->setGeometry(20, 20, 90, 90);

    // Спиннер: дочерний виджет сцены, позиционируется в resizeEvent
    m_spinner = new SpinnerWidget(m_stage);

    // Уведомление — дочерний виджет сцены (оверлей)
    m_note = new NotificationWidget(m_stage);
    m_note->hide();

    // Диалог создаём один раз, показываем анимированно
    m_dialog = new FadeDialog(this);

    // --- Панель управления ---
    m_easingCombo = new QComboBox(this);
    m_easingCombo->addItem(QStringLiteral("Linear"),        int(QEasingCurve::Linear));
    m_easingCombo->addItem(QStringLiteral("InOutQuad"),     int(QEasingCurve::InOutQuad));
    m_easingCombo->addItem(QStringLiteral("OutBounce"),     int(QEasingCurve::OutBounce));
    m_easingCombo->addItem(QStringLiteral("OutElastic"),    int(QEasingCurve::OutElastic));
    m_easingCombo->addItem(QStringLiteral("OutCubic"),      int(QEasingCurve::OutCubic));

    m_spinBtn    = new QPushButton(QStringLiteral("Старт/Стоп спиннера"), this);
    m_colorBtn   = new QPushButton(QStringLiteral("Цвет спиннера"), this);
    m_geomBtn    = new QPushButton(QStringLiteral("Анимация geometry"), this);
    m_groupBtn   = new QPushButton(QStringLiteral("Группа"), this);
    m_dialogBtn  = new QPushButton(QStringLiteral("Диалог (fade)"), this);
    m_noteBtn    = new QPushButton(QStringLiteral("Уведомление"), this);

    m_probeEdit  = new QLineEdit(this);
    m_probeEdit->setPlaceholderText(QStringLiteral("Поле-проба: печатайте во время анимации"));
    m_log        = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_log->setMaximumHeight(120);
    m_status     = new QLabel(this);

    auto *buttonsRow = new QHBoxLayout();
    buttonsRow->addWidget(m_spinBtn);
    buttonsRow->addWidget(m_colorBtn);
    buttonsRow->addWidget(m_geomBtn);
    buttonsRow->addWidget(m_groupBtn);
    buttonsRow->addWidget(m_dialogBtn);
    buttonsRow->addWidget(m_noteBtn);

    auto *comboRow = new QHBoxLayout();
    comboRow->addWidget(new QLabel(QStringLiteral("Easing:"), this));
    comboRow->addWidget(m_easingCombo);
    comboRow->addStretch();

    auto *root = new QVBoxLayout(this);
    root->addWidget(m_stage, 1);
    root->addLayout(buttonsRow);
    root->addLayout(comboRow);
    root->addWidget(m_probeEdit);
    root->addWidget(m_log);
    root->addWidget(m_status);

    // --- Связи ---
    connect(m_spinBtn,   &QPushButton::clicked, this, &MainWindow::toggleSpinner);
    connect(m_colorBtn,  &QPushButton::clicked, this, &MainWindow::animateSpinColor);
    connect(m_geomBtn,   &QPushButton::clicked, this, &MainWindow::animateGeometry);
    connect(m_groupBtn,  &QPushButton::clicked, this, &MainWindow::runGroupDemo);
    connect(m_dialogBtn, &QPushButton::clicked, this, &MainWindow::showDialog);
    connect(m_noteBtn,   &QPushButton::clicked, this, &MainWindow::showNotification);

    log(QStringLiteral("Готово. Нажмите любую кнопку."));
}

QEasingCurve MainWindow::selectedEasing() const
{
    return QEasingCurve(static_cast<QEasingCurve::Type>(
        m_easingCombo->currentData().toInt()));
}

void MainWindow::log(const QString &line)
{
    m_log->appendPlainText(line);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // Центрируем спиннер на сцене
    if (m_stage && m_spinner) {
        const QPoint c = m_stage->rect().center();
        m_spinner->move(c.x() - m_spinner->width() / 2,
                        c.y() - m_spinner->height() / 2);
    }
}

void MainWindow::toggleSpinner()
{
    if (m_spinner->spinning()) {
        m_spinner->stopSpin();
        m_spinner->fadeOut(300);
        m_status->setText(QStringLiteral("Спиннер остановлен"));
        log(QStringLiteral("[UI] спиннер стоп"));
    } else {
        m_spinner->fadeIn(300);
        m_spinner->startSpin();
        m_status->setText(QStringLiteral("Спиннер вращается"));
        log(QStringLiteral("[UI] спиннер старт"));
    }
}

void MainWindow::animateSpinColor()
{
    // Анимируем КАСТОМНОЕ свойство spinColor: QVariant умеет смешивать QColor
    auto *a = new QPropertyAnimation(m_spinner, "spinColor", this);
    a->setDuration(900);
    a->setStartValue(m_spinner->spinColor());
    // случайный яркий цвет
    a->setEndValue(QColor::fromHsv((m_spinner->angle() * 7) % 360, 200, 230));
    a->setEasingCurve(QEasingCurve::InOutQuad);
    a->start(QAbstractAnimation::DeleteWhenStopped);
    log(QStringLiteral("[UI] анимация spinColor"));
}

void MainWindow::animateGeometry()
{
    // Демонстрация: одна и та же start/end, но кривая из комбобокса меняет «ощущение»
    const QRect start = m_demoBox->geometry();
    const QRect end(m_stage->width() - 160, m_stage->height() - 160, 140, 140);

    auto *a = new QPropertyAnimation(m_demoBox, "geometry", this);
    a->setDuration(900);
    a->setStartValue(start);
    a->setEndValue(end);
    a->setEasingCurve(selectedEasing());
    a->start(QAbstractAnimation::DeleteWhenStopped);

    log(QStringLiteral("[UI] geometry с кривой: %1").arg(m_easingCombo->currentText()));
}

void MainWindow::runGroupDemo()
{
    // Последовательная группа: parallel(pos+size) -> pause -> parallel(обратно)
    auto *seq = new QSequentialAnimationGroup(this);

    const QRect startRect = m_demoBox->geometry();
    const QPoint targetPos(m_stage->width() - 200, 40);
    const QSize targetSize(180, 120);

    // 1) Параллельно: pos и size одновременно
    auto *par1 = new QParallelAnimationGroup;
    auto *posAnim = new QPropertyAnimation(m_demoBox, "pos");
    posAnim->setDuration(600);
    posAnim->setStartValue(startRect.topLeft());
    posAnim->setEndValue(targetPos);
    posAnim->setEasingCurve(QEasingCurve::OutCubic);

    auto *sizeAnim = new QPropertyAnimation(m_demoBox, "size");
    sizeAnim->setDuration(600);
    sizeAnim->setStartValue(startRect.size());
    sizeAnim->setEndValue(targetSize);
    sizeAnim->setEasingCurve(QEasingCurve::OutCubic);

    par1->addAnimation(posAnim);
    par1->addAnimation(sizeAnim);

    // 2) Пауза
    auto *pause = new QPauseAnimation(500);

    // 3) Параллельно: возврат pos и size
    auto *par2 = new QParallelAnimationGroup;
    auto *posBack = new QPropertyAnimation(m_demoBox, "pos");
    posBack->setDuration(600);
    posBack->setStartValue(targetPos);
    posBack->setEndValue(startRect.topLeft());
    posBack->setEasingCurve(QEasingCurve::InOutQuad);

    auto *sizeBack = new QPropertyAnimation(m_demoBox, "size");
    sizeBack->setDuration(600);
    sizeBack->setStartValue(targetSize);
    sizeBack->setEndValue(startRect.size());
    sizeBack->setEasingCurve(QEasingCurve::InOutQuad);

    par2->addAnimation(posBack);
    par2->addAnimation(sizeBack);

    seq->addAnimation(par1);
    seq->addAnimation(pause);
    seq->addAnimation(par2);

    seq->start(QAbstractAnimation::DeleteWhenStopped);
    log(QStringLiteral("[UI] групповой демо: parallel -> pause -> parallel"));
}

void MainWindow::showDialog()
{
    m_dialog->showAnimated();
    log(QStringLiteral("[UI] показать диалог (windowOpacity)"));
}

void MainWindow::showNotification()
{
    m_note->showAnimated(QStringLiteral("Это уведомление: выехало, подождало и растворилось."));
    log(QStringLiteral("[UI] показать уведомление"));
}