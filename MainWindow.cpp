#include "MainWindow.h"
#include "SandboxWidget.h"
#include "MendelWidget.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("孟德尔遗传定律模拟");
    resize(800, 600);

    m_stack = new QStackedWidget;
    setCentralWidget(m_stack);

    // page 0: mode selector
    auto *selector = new QWidget;
    auto *selLayout = new QVBoxLayout(selector);
    selLayout->setAlignment(Qt::AlignCenter);

    auto *titleLabel = new QLabel("🌱 孟德尔遗传定律模拟");
    titleLabel->setStyleSheet("QLabel { font-size: 28px; font-weight: bold; margin-bottom: 30px; }");
    titleLabel->setAlignment(Qt::AlignCenter);
    selLayout->addWidget(titleLabel);

    auto *subtitleLabel = new QLabel("请选择模式");
    subtitleLabel->setStyleSheet("QLabel { font-size: 16px; color: #666; margin-bottom: 20px; }");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    selLayout->addWidget(subtitleLabel);

    auto *btnLayout = new QHBoxLayout;
    btnLayout->setAlignment(Qt::AlignCenter);

    auto makeBtn = [](const QString &title, const QString &desc, const QString &color) {
        auto *btn = new QPushButton(title + "\n\n" + desc);
        btn->setMinimumSize(250, 200);
        btn->setStyleSheet(QString(
            "QPushButton { font-size: 18px; font-weight: bold; background: %1; "
            "color: white; border-radius: 12px; padding: 20px; }"
            "QPushButton:hover { background: %2; }").arg(color).arg(color));
        return btn;
    };

    auto *sandboxBtn = makeBtn("🔬 沙盘模式",
        "自由选择亲本基因型\n查看 Punnett 棋盘格\n计算性状分离比",
        "#1976D2");
    auto *mendelBtn = makeBtn("🧬 孟德尔模式",
        "扮演 1856 年的孟德尔\n从品种袋拖拽种子杂交\n记录科学日志，接受挑战",
        "#388E3C");

    connect(sandboxBtn, &QPushButton::clicked, this, &MainWindow::showSandbox);
    connect(mendelBtn, &QPushButton::clicked, this, &MainWindow::showMendel);

    btnLayout->addWidget(sandboxBtn);
    btnLayout->addSpacing(40);
    btnLayout->addWidget(mendelBtn);
    selLayout->addLayout(btnLayout);

    m_stack->addWidget(selector);  // index 0

    // page 1: SandboxWidget
    m_sandbox = new SandboxWidget;
    m_stack->addWidget(m_sandbox);

    // page 2: MendelWidget
    m_mendel = new MendelWidget;
    connect(m_mendel, &MendelWidget::backToMenu, this, &MainWindow::showModeSelector);
    m_stack->addWidget(m_mendel);

    m_stack->setCurrentIndex(0);
}

void MainWindow::showModeSelector()
{
    m_stack->setCurrentIndex(0);
}

void MainWindow::showSandbox()
{
    m_stack->setCurrentIndex(1);
}

void MainWindow::showMendel()
{
    m_stack->setCurrentIndex(2);
}
