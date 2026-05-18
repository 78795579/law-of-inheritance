#include "SandboxWidget.h"
#include "PeaUtils.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>

SandboxWidget::SandboxWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    m_fatherCombo->setCurrentIndex(0);
    m_motherCombo->setCurrentIndex(8);
    onBreed();
}

void SandboxWidget::setupUI()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(16, 12, 16, 12);

    // ---- 亲本选择区 ----
    auto *parentGroup = new QGroupBox("亲本选择");
    auto *parentLayout = new QHBoxLayout(parentGroup);

    auto setupCombo = [&](const QString &title) -> QComboBox* {
        auto *layout = new QVBoxLayout;
        auto *label = new QLabel(title);
        label->setAlignment(Qt::AlignCenter);
        auto *combo = new QComboBox;
        combo->setMinimumWidth(120);
        addGenotypeItems(combo);
        layout->addWidget(label);
        layout->addWidget(combo);
        parentLayout->addLayout(layout);
        return combo;
    };

    m_fatherCombo = setupCombo("父本 ♂");
    m_motherCombo = setupCombo("母本 ♀");

    m_breedBtn = new QPushButton("开始杂交");
    m_breedBtn->setMinimumHeight(50);
    m_breedBtn->setStyleSheet("QPushButton { font-size: 16px; font-weight: bold; }");
    parentLayout->addWidget(m_breedBtn, 0, Qt::AlignVCenter);

    mainLayout->addWidget(parentGroup);
    connect(m_breedBtn, &QPushButton::clicked, this, &SandboxWidget::onBreed);

    // ---- 棋盘格 ----
    auto *punnettGroup = new QGroupBox("配子棋盘格 (Punnett Square)");
    auto *punnettLayout = new QHBoxLayout(punnettGroup);
    m_punnettTable = new QTableWidget(4, 4);
    m_punnettTable->horizontalHeader()->setVisible(false);
    m_punnettTable->verticalHeader()->setVisible(false);
    m_punnettTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_punnettTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_punnettTable->setFocusPolicy(Qt::NoFocus);
    m_punnettTable->verticalHeader()->setDefaultSectionSize(70);
    m_punnettTable->horizontalHeader()->setDefaultSectionSize(140);
    m_punnettTable->setMinimumHeight(320);
    punnettLayout->addWidget(m_punnettTable);
    mainLayout->addWidget(punnettGroup);

    // ---- 统计结果 ----
    auto *statGroup = new QGroupBox("统计结果");
    auto *statLayout = new QVBoxLayout(statGroup);

    m_ratioLabel = new QLabel;
    m_ratioLabel->setStyleSheet("QLabel { font-size: 18px; font-weight: bold; }");
    m_ratioLabel->setAlignment(Qt::AlignCenter);
    statLayout->addWidget(m_ratioLabel);

    auto *countRow = new QHBoxLayout;
    const QString titles[] = {"高茎圆粒", "高茎皱粒", "矮茎圆粒", "矮茎皱粒"};
    for (int i = 0; i < 4; i++) {
        m_countLabels[i] = new QLabel(titles[i] + ": 0");
        m_countLabels[i]->setAlignment(Qt::AlignCenter);
        m_countLabels[i]->setStyleSheet("QLabel { font-size: 13px; padding: 4px 12px; }");
        countRow->addWidget(m_countLabels[i]);
    }
    statLayout->addLayout(countRow);
    mainLayout->addWidget(statGroup);
}

void SandboxWidget::addGenotypeItems(QComboBox *combo)
{
    const QString genotypes[] = {
        "AABB", "AABb", "AAbb", "AaBB", "AaBb",
        "Aabb", "aaBB", "aaBb", "aabb"
    };
    for (const auto &g : genotypes)
        combo->addItem(g);
}

void SandboxWidget::onBreed()
{
    updatePunnettSquare();
    updateStatistics();
}

void SandboxWidget::updatePunnettSquare()
{
    CPea father = parseGenotype(m_fatherCombo->currentText());
    CPea mother = parseGenotype(m_motherCombo->currentText());
    auto offspring = CPea::Breeding(father, mother);

    for (int i = 0; i < 16; i++) {
        int row = i / 4, col = i % 4;
        QString text = genotypeToString(offspring[i]) + "\n" + phenotypeName(offspring[i]);
        auto *item = new QTableWidgetItem(text);
        item->setTextAlignment(Qt::AlignCenter);
        item->setBackground(phenotypeColor(offspring[i]));
        item->setForeground(QColor("#555555"));
        m_punnettTable->setItem(row, col, item);
    }
}

void SandboxWidget::updateStatistics()
{
    CPea father = parseGenotype(m_fatherCombo->currentText());
    CPea mother = parseGenotype(m_motherCombo->currentText());
    auto offspring = CPea::Breeding(father, mother);

    int phecount[4] = {0};
    for (const auto &pea : offspring) {
        bool tall = (pea.a.gene_1.type == dominant || pea.b.gene_1.type == dominant);
        bool roun = (pea.a.gene_2.type == dominant || pea.b.gene_2.type == dominant);
        if (tall && roun)       phecount[0]++;
        else if (tall && !roun) phecount[1]++;
        else if (!tall && roun) phecount[2]++;
        else                    phecount[3]++;
    }

    int g = CPea::gcdOfFourNumbers(phecount[0], phecount[1], phecount[2], phecount[3]);
    int ratio[4];
    for (int i = 0; i < 4; i++)
        ratio[i] = (g > 1) ? phecount[i] / g : phecount[i];

    const QString titles[] = {"高茎圆粒", "高茎皱粒", "矮茎圆粒", "矮茎皱粒"};
    for (int i = 0; i < 4; i++)
        m_countLabels[i]->setText(QString("%1: %2").arg(titles[i]).arg(phecount[i]));

    m_ratioLabel->setText(QString("性状分离比  %1 : %2 : %3 : %4")
                          .arg(ratio[0]).arg(ratio[1]).arg(ratio[2]).arg(ratio[3]));
}
