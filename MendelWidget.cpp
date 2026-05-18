#include "MendelWidget.h"
#include "PeaUtils.h"
#include "MendelQuotes.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QPainter>
#include <QDialog>
#include <QTextBrowser>
#include <QComboBox>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QDateTime>
#include <QApplication>
#include <QFile>
#include <QScrollArea>

// ============================================================
// SeedBagWidget
// ============================================================

SeedBagWidget::SeedBagWidget(MendelWidget *mw, QWidget *parent)
    : QListWidget(parent), m_mw(mw)
{
    setDragDropMode(QAbstractItemView::DragOnly);
    setSelectionMode(QAbstractItemView::SingleSelection);
}

QStringList SeedBagWidget::mimeTypes() const
{
    return {"application/x-pea-seed"};
}

QMimeData *SeedBagWidget::mimeData(const QList<QListWidgetItem*> &items) const
{
    if (items.isEmpty()) return nullptr;
    int idx = items.first()->data(Qt::UserRole).toInt();
    const auto &seeds = m_mw->seeds();
    if (idx < 0 || idx >= seeds.size()) return nullptr;

    auto *mime = new QMimeData;
    QByteArray ba; QDataStream ds(&ba, QIODevice::WriteOnly); ds << idx;
    mime->setData("application/x-pea-seed", ba);

    QPixmap pm(130, 45);
    pm.fill(phenotypeColor(seeds[idx].pea));
    QPainter p(&pm); p.setPen(Qt::black);
    p.setFont(QFont("Microsoft YaHei", 10));
    p.drawText(pm.rect(), Qt::AlignCenter, seeds[idx].phenotype);
    p.end();

    auto *drag = new QDrag(const_cast<SeedBagWidget*>(this));
    drag->setMimeData(mime); drag->setPixmap(pm);
    drag->setHotSpot(QPoint(pm.width()/2, pm.height()/2));
    return mime;
}

// ============================================================
// DropLabel
// ============================================================

DropLabel::DropLabel(const QString &placeholder, QWidget *parent)
    : QLabel(parent), m_placeholder(placeholder)
{
    setAcceptDrops(true);
    setMinimumSize(140, 80);
    setAlignment(Qt::AlignCenter);
    setStyleSheet("QLabel { border: 2px dashed #999; border-radius: 8px; background: #f5f5f5; }");
    setText(placeholder);
}

void DropLabel::setSeed(const Seed &s)
{
    m_hasSeed = true; m_seed = s;
    setText(s.isMystery ? "? ? ?" : s.phenotype);
    setStyleSheet(QString(
        "QLabel { border: 2px solid #4CAF50; border-radius: 8px; background: %1; "
        "color: #000000; font-size: 14px; font-weight: bold; }")
        .arg(phenotypeColor(s.pea).name()));
}

void DropLabel::clear()
{
    m_hasSeed = false; setText(m_placeholder);
    setStyleSheet("QLabel { border: 2px dashed #999; border-radius: 8px; background: #f5f5f5; }");
}

void DropLabel::dragEnterEvent(QDragEnterEvent *e)
{
    if (e->mimeData()->hasFormat("application/x-pea-seed"))
        e->acceptProposedAction();
}

void DropLabel::dropEvent(QDropEvent *e)
{
    if (!m_mendel) return;
    QByteArray data = e->mimeData()->data("application/x-pea-seed");
    QDataStream stream(&data, QIODevice::ReadOnly);
    int idx; stream >> idx;
    if (idx < 0 || idx >= m_mendel->seeds().size()) return;
    setSeed(m_mendel->seeds()[idx]);
    e->acceptProposedAction();
    emit seedDropped();
}

// ============================================================
// MendelWidget
// ============================================================

MendelWidget::MendelWidget(QWidget *parent)
    : QWidget(parent), m_year(1856), m_month(10),
      m_challengeAnswerIndex(-1), m_inChallenge(false)
{
    setupUI();
    Seed s1{CPea::setPureDominance(), "AABB", "高茎圆粒", false, 0, false, "", m_nextSeedId++, -1, -1};
    Seed s2{CPea::setPureRecessive(), "aabb", "矮茎皱粒", false, 0, false, "", m_nextSeedId++, -1, -1};
    addSeedToBag(s1); addSeedToBag(s2);
}

// ---------- helpers ----------

QString MendelWidget::generationLabel(int gen) const
{
    if (gen == 0) return "P";
    return "F" + QString::number(gen);
}

QString MendelWidget::seedDisplayName(const Seed &s) const
{
    if (s.isMystery) return "❓ " + s.phenotype;
    if (s.genotypeMarked) return s.markedGenotype + " " + s.phenotype;
    if (s.generation == 0) return s.genotype + " " + s.phenotype;
    return generationLabel(s.generation) + " " + s.phenotype;
}

QString MendelWidget::seedJournalName(const Seed &s) const
{
    // 用于日志：显示世代+表现型，如果标记了基因型则加基因型
    QString base = generationLabel(s.generation) + " " + s.phenotype;
    if (s.isMystery) return "❓ " + s.phenotype;
    if (s.genotypeMarked) return generationLabel(s.generation) + " " + s.markedGenotype + "(" + s.phenotype + ")";
    if (s.generation == 0) return s.genotype + "(" + s.phenotype + ")";
    return base;
}

QStringList MendelWidget::knownPhenotypes() const
{
    QStringList list;
    for (const auto &s : m_seeds)
        if (!list.contains(s.phenotype)) list << s.phenotype;
    return list;
}

void MendelWidget::markSeedGenotype(int index, const QString &gt)
{
    if (index < 0 || index >= m_seeds.size()) return;
    m_seeds[index].genotypeMarked = true;
    m_seeds[index].markedGenotype = gt;
    updateBagDisplay();
}

// ---------- setupUI ----------

void MendelWidget::setupUI()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(8, 8, 8, 8);

    // ---- 顶栏 ----
    auto *topBar = new QHBoxLayout;
    auto *backBtn = new QPushButton("← 返回");
    backBtn->setMaximumWidth(80);
    connect(backBtn, &QPushButton::clicked, this, &MendelWidget::backToMenu);
    topBar->addWidget(backBtn);

    auto *title = new QLabel(QString("孟德尔模式 — %1年%2月").arg(m_year).arg(m_month));
    title->setStyleSheet("QLabel { font-size: 18px; font-weight: bold; }");
    title->setAlignment(Qt::AlignCenter);
    topBar->addWidget(title, 1);

    m_resetBtn = new QPushButton("🔄 一键重置");
    m_journalBtn = new QPushButton("📖 科学日志");
    m_challengeBtn = new QPushButton("🏆 今日挑战");
    m_resetBtn->setStyleSheet("QPushButton { padding: 6px 14px; font-size: 13px; background: #FF9800; color: white; }");
    m_journalBtn->setStyleSheet("QPushButton { padding: 6px 14px; font-size: 13px; }");
    m_challengeBtn->setStyleSheet("QPushButton { padding: 6px 14px; font-size: 13px; }");
    connect(m_resetBtn, &QPushButton::clicked, this, &MendelWidget::onReset);
    connect(m_journalBtn, &QPushButton::clicked, this, &MendelWidget::onJournal);
    connect(m_challengeBtn, &QPushButton::clicked, this, &MendelWidget::onChallenge);
    topBar->addWidget(m_resetBtn);
    topBar->addWidget(m_journalBtn);
    topBar->addWidget(m_challengeBtn);
    mainLayout->addLayout(topBar);

    // ---- 主体 ----
    auto *bodyLayout = new QHBoxLayout;

    // 品种袋
    auto *bagGroup = new QGroupBox("品种袋（双击种子可标记基因型）");
    auto *bagLayout = new QVBoxLayout(bagGroup);
    m_seedBag = new SeedBagWidget(this);
    m_seedBag->setMinimumWidth(175);
    m_seedBag->setMaximumWidth(220);
    m_seedBag->setStyleSheet("QListWidget::item { padding: 4px; font-size: 13px; }");
    connect(m_seedBag, &QListWidget::itemDoubleClicked, this, &MendelWidget::onSeedDoubleClicked);
    bagLayout->addWidget(m_seedBag);
    bodyLayout->addWidget(bagGroup);

    // 杂交区
    auto *breedGroup = new QGroupBox("杂交区");
    auto *breedLayout = new QVBoxLayout(breedGroup);
    auto *slotsLayout = new QHBoxLayout;
    m_fatherSlot = new DropLabel("拖放父本 ♂\n到此处");
    m_fatherSlot->setMendelPtr(this);
    m_motherSlot = new DropLabel("拖放母本 ♀\n到此处");
    m_motherSlot->setMendelPtr(this);
    slotsLayout->addWidget(m_fatherSlot);
    auto *xLabel = new QLabel("×");
    xLabel->setStyleSheet("QLabel { font-size: 24px; font-weight: bold; }");
    xLabel->setAlignment(Qt::AlignCenter);
    slotsLayout->addWidget(xLabel);
    slotsLayout->addWidget(m_motherSlot);
    breedLayout->addLayout(slotsLayout);

    auto *btnLayout = new QHBoxLayout;
    m_breedBtn = new QPushButton("开始杂交");
    m_breedBtn->setMinimumHeight(40);
    m_breedBtn->setStyleSheet("QPushButton { font-size: 16px; font-weight: bold; background: #4CAF50; color: white; border-radius: 6px; }");
    connect(m_breedBtn, &QPushButton::clicked, this, &MendelWidget::onBreed);
    m_clearBtn = new QPushButton("清空杂交区");
    connect(m_clearBtn, &QPushButton::clicked, this, &MendelWidget::onClearSlots);
    btnLayout->addWidget(m_breedBtn, 1);
    btnLayout->addWidget(m_clearBtn);
    breedLayout->addLayout(btnLayout);
    bodyLayout->addWidget(breedGroup, 1);

    // 孟德尔画像
    auto *mendelGroup = new QGroupBox("格雷戈尔·孟德尔");
    auto *mendelLayout = new QVBoxLayout(mendelGroup);
    m_mendelPortrait = new QLabel;
    m_mendelPortrait->setFixedSize(120, 140);
    m_mendelPortrait->setScaledContents(true);
    m_mendelPortrait->setAlignment(Qt::AlignCenter);
    // 多路径尝试加载孟德尔头像
    QString appDir = QApplication::applicationDirPath();
    QStringList paths = {
        appDir + "/../img/BHHJAIGGEHAFH-Kvsn0zgMhM.png",
        appDir + "/BHHJAIGGEHAFH-Kvsn0zgMhM.png",
        appDir + "/../img/OIP.webp",
        "D:/law_of_inheritance/img/BHHJAIGGEHAFH-Kvsn0zgMhM.png"
    };
    QPixmap portrait;
    for (const auto &p : paths) {
        if (QFile::exists(p)) {
            portrait.load(p);
            if (!portrait.isNull()) break;
        }
    }
    if (!portrait.isNull())
        m_mendelPortrait->setPixmap(portrait);
    else
        m_mendelPortrait->setText("🧑‍🔬\n孟德尔");
    mendelLayout->addWidget(m_mendelPortrait, 0, Qt::AlignCenter);

    m_mendelQuote = new QLabel;
    m_mendelQuote->setWordWrap(true);
    m_mendelQuote->setMaximumWidth(200);
    m_mendelQuote->setStyleSheet(
        "QLabel { background: #FFF8E1; border: 1px solid #F9A825; border-radius: 8px; "
        "padding: 10px; font-size: 12px; font-style: italic; color: #777777; }");
    m_mendelQuote->setText("\"大自然会用她的方式告诉我答案……\"");
    mendelLayout->addWidget(m_mendelQuote);
    bodyLayout->addWidget(mendelGroup);

    mainLayout->addLayout(bodyLayout, 1);

    // ---- 杂交结果区（去重卡片） ----
    auto *resultGroup = new QGroupBox("杂交结果（去重，★标注新性状）");
    auto *resultLayout = new QVBoxLayout(resultGroup);
    m_resultCards = new QHBoxLayout;
    m_resultCards->setSpacing(12);
    m_resultCards->setAlignment(Qt::AlignCenter);
    resultLayout->addLayout(m_resultCards);
    mainLayout->addWidget(resultGroup);

    // 统计
    auto *statLayout = new QHBoxLayout;
    m_ratioLabel = new QLabel;
    m_ratioLabel->setStyleSheet("QLabel { font-size: 16px; font-weight: bold; }");
    m_ratioLabel->setAlignment(Qt::AlignCenter);
    statLayout->addWidget(m_ratioLabel);
    const QString titles2[] = {"高茎圆粒", "高茎皱粒", "矮茎圆粒", "矮茎皱粒"};
    for (int i = 0; i < 4; i++) {
        m_countLabels[i] = new QLabel(titles2[i] + ": 0");
        m_countLabels[i]->setAlignment(Qt::AlignCenter);
        statLayout->addWidget(m_countLabels[i]);
    }
    mainLayout->addLayout(statLayout);

    // 挑战提交
    auto *challengeBar = new QHBoxLayout;
    auto *submitBtn = new QPushButton("📝 提交挑战答案");
    submitBtn->setStyleSheet("QPushButton { font-size: 14px; padding: 8px 20px; background: #2196F3; color: white; font-weight: bold; }");
    connect(submitBtn, &QPushButton::clicked, this, &MendelWidget::onSubmitAnswer);

    auto *fullSubmitBtn = new QPushButton("📋 全推理提交");
    fullSubmitBtn->setToolTip("需配出全部9种基因型并正确标记，才能提交成功");
    fullSubmitBtn->setStyleSheet("QPushButton { font-size: 14px; padding: 8px 20px; background: #9C27B0; color: white; font-weight: bold; }");
    connect(fullSubmitBtn, &QPushButton::clicked, this, &MendelWidget::onFullSubmit);

    challengeBar->addStretch();
    challengeBar->addWidget(submitBtn);
    challengeBar->addSpacing(16);
    challengeBar->addWidget(fullSubmitBtn);
    challengeBar->addStretch();
    mainLayout->addLayout(challengeBar);
}

QWidget* MendelWidget::createResultCard(const QString &phenotype, int count, bool isNew)
{
    auto *card = new QWidget;
    card->setFixedSize(130, 70);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(2);

    // find color
    QColor bg;
    if (phenotype == "高茎圆粒") bg = QColor("#C8E6C9");
    else if (phenotype == "高茎皱粒") bg = QColor("#FFF9C4");
    else if (phenotype == "矮茎圆粒") bg = QColor("#BBDEFB");
    else bg = QColor("#FFCDD2");

    card->setStyleSheet(QString(
        "QWidget { background: %1; border-radius: 8px; border: 1px solid #ccc; }")
        .arg(bg.name()));

    QString text = phenotype + " ×" + QString::number(count);
    if (isNew) text = "★ " + text;

    auto *label = new QLabel(text);
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet("QLabel { border: none; font-size: 13px; font-weight: bold; color: #333; background: transparent; }");
    layout->addWidget(label);

    return card;
}

// ---------- seed bag ----------

void MendelWidget::addSeedToBag(const Seed &s)
{
    for (const auto &existing : m_seeds) {
        if (existing.genotype == s.genotype && !existing.isMystery && !s.isMystery)
            return;
    }
    m_seeds.append(s);
    updateBagDisplay();
}

void MendelWidget::updateBagDisplay()
{
    m_seedBag->clear();
    for (int i = 0; i < m_seeds.size(); i++) {
        const auto &s = m_seeds[i];
        QString label = seedDisplayName(s);
        auto *item = new QListWidgetItem(label);
        item->setBackground(phenotypeColor(s.pea));
        item->setForeground(QColor("#333"));
        item->setSizeHint(QSize(175, 50));
        item->setData(Qt::UserRole, i);
        m_seedBag->addItem(item);
    }
}

int MendelWidget::findSeedIndexById(int id) const
{
    for (int i = 0; i < m_seeds.size(); i++)
        if (m_seeds[i].id == id) return i;
    return -1;
}

QVector<int> MendelWidget::findChildrenOf(int seedId) const
{
    QVector<int> result;
    for (int i = 0; i < m_seeds.size(); i++) {
        if (m_seeds[i].parent1Id == seedId || m_seeds[i].parent2Id == seedId)
            result.append(i);
    }
    return result;
}

// ---- 系谱对话框 ----

static QStringList candidatesFor(const QString &phenotype)
{
    if (phenotype == "高茎圆粒") return {"AABB", "AABb", "AaBB", "AaBb"};
    if (phenotype == "高茎皱粒") return {"AAbb", "Aabb"};
    if (phenotype == "矮茎圆粒") return {"aaBB", "aaBb"};
    return {"aabb"};
}

void MendelWidget::onSeedDoubleClicked(QListWidgetItem *item)
{
    int idx = item->data(Qt::UserRole).toInt();
    if (idx < 0 || idx >= m_seeds.size()) return;
    const Seed &s = m_seeds[idx];  // const: dialog 内通过 findSeedIndexById 查找修改

    QDialog dlg(this);
    dlg.setWindowTitle("遗传系谱图 — " + seedDisplayName(s));
    dlg.resize(480, 500);
    auto *mainLay = new QVBoxLayout(&dlg);
    auto *scroll = new QScrollArea;
    auto *content = new QWidget;
    auto *tree = new QVBoxLayout(content);
    tree->setSpacing(4);

    // 辅助函数：创建一行系谱节点
    auto makeNode = [&](const QString &role, const Seed *seed) -> QWidget* {
        auto *w = new QWidget;
        w->setStyleSheet("background: #f5f5f5; border: 1px solid #ccc; border-radius: 6px;");
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(8, 6, 8, 6);
        lay->setSpacing(4);

        auto *info = new QLabel(QString("<b>%1: %2</b>").arg(role, seedDisplayName(*seed)));
        info->setStyleSheet("font-size: 13px; color: #333; border: none; background: transparent;");
        lay->addWidget(info);

        if (!seed->isMystery && seed->generation != 0) {
            auto *combo = new QComboBox;
            combo->setStyleSheet("color: #333; background: white; border: 1px solid #aaa;");
            combo->addItem("（不标记）");
            for (const auto &c : candidatesFor(seed->phenotype))
                combo->addItem(c);
            if (seed->genotypeMarked)
                combo->setCurrentText(seed->markedGenotype);

            int seedIdx = findSeedIndexById(seed->id);
            connect(combo, &QComboBox::currentTextChanged, [this, seedIdx](const QString &txt) {
                if (seedIdx < 0 || seedIdx >= m_seeds.size()) return;
                if (txt == "（不标记）") {
                    m_seeds[seedIdx].genotypeMarked = false;
                    m_seeds[seedIdx].markedGenotype.clear();
                } else {
                    m_seeds[seedIdx].genotypeMarked = true;
                    m_seeds[seedIdx].markedGenotype = txt;
                }
            });
            lay->addWidget(combo);
        } else if (seed->generation == 0 && !seed->isMystery) {
            auto *gtLabel = new QLabel("基因型: " + seed->genotype + " (已知)");
            gtLabel->setStyleSheet("font-size: 12px; color: #888; border: none; background: transparent;");
            lay->addWidget(gtLabel);
        }
        return w;
    };

    // 父本
    if (s.parent1Id >= 0 && s.parent2Id >= 0) {
        auto *parentsRow = new QHBoxLayout;
        int p1 = findSeedIndexById(s.parent1Id);
        int p2 = findSeedIndexById(s.parent2Id);
        if (p1 >= 0) parentsRow->addWidget(makeNode("父本", &m_seeds[p1]));
        parentsRow->addWidget(new QLabel("×"));
        if (p2 >= 0) parentsRow->addWidget(makeNode("母本", &m_seeds[p2]));
        tree->addLayout(parentsRow);

        auto *arrow = new QLabel("↓");
        arrow->setAlignment(Qt::AlignCenter);
        arrow->setStyleSheet("font-size: 20px; color: #666;");
        tree->addWidget(arrow);
    }

    // 本种子
    tree->addWidget(makeNode("本种子", &s));

    // 查找本种子参与的所有杂交记录
    QVector<const CrossRecord*> myCrosses;
    for (const auto &cr : m_crossHistory) {
        if (cr.fatherId == s.id || cr.motherId == s.id)
            myCrosses.append(&cr);
    }

    if (!myCrosses.isEmpty()) {
        auto *arrow2 = new QLabel("↓");
        arrow2->setAlignment(Qt::AlignCenter);
        arrow2->setStyleSheet("font-size: 20px; color: #666;");
        tree->addWidget(arrow2);

        auto *crossLabel = new QLabel(QString("<b>杂交记录 (%1次):</b>").arg(myCrosses.size()));
        crossLabel->setStyleSheet("font-size: 13px;");
        tree->addWidget(crossLabel);

        for (const auto *cr : myCrosses) {
            auto *crossFrame = new QWidget;
            crossFrame->setStyleSheet("background: #fff; border: 1px dashed #999; border-radius: 6px; margin: 4px 0;");
            auto *crossLay = new QVBoxLayout(crossFrame);
            crossLay->setSpacing(4);

            int otherId = (cr->fatherId == s.id) ? cr->motherId : cr->fatherId;
            int otherIdx = findSeedIndexById(otherId);
            if (otherIdx >= 0) {
                crossLay->addWidget(makeNode("交配对象", &m_seeds[otherIdx]));
            }

            // 直接从 CrossRecord 读取统计好的表现型
            QStringList phenoParts;
            const QString order[] = {"高茎圆粒", "高茎皱粒", "矮茎圆粒", "矮茎皱粒"};
            for (const auto &pn : order) {
                if (cr->phenotypeCounts.contains(pn))
                    phenoParts << QString("%1×%2").arg(pn).arg(cr->phenotypeCounts[pn]);
            }
            auto *summary = new QLabel("子代表现型: " + phenoParts.join("  ") +
                                       "\n分离比: " + cr->ratio);
            summary->setStyleSheet("font-size: 12px; color: #333; border: none; background: transparent;");
            crossLay->addWidget(summary);

            tree->addWidget(crossFrame);
        }
    }

    scroll->setWidget(content);
    scroll->setWidgetResizable(true);
    mainLay->addWidget(scroll);

    auto *btnLayout = new QHBoxLayout;
    auto *saveBtn = new QPushButton("保存标记并关闭");
    saveBtn->setStyleSheet("QPushButton { font-size: 14px; padding: 8px 16px; background: #4CAF50; color: white; }");
    connect(saveBtn, &QPushButton::clicked, [&]() {
        updateBagDisplay();
        dlg.accept();
    });
    btnLayout->addStretch();
    btnLayout->addWidget(saveBtn);
    mainLay->addLayout(btnLayout);

    dlg.exec();
    updateBagDisplay();
}

// ---------- breeding ----------

void MendelWidget::onClearSlots()
{
    m_fatherSlot->clear(); m_motherSlot->clear();
}

void MendelWidget::onReset()
{
    m_seeds.clear();
    m_crossHistory.clear();
    m_nextSeedId = 1;
    Seed s1{CPea::setPureDominance(), "AABB", "高茎圆粒", false, 0, false, "", m_nextSeedId++, -1, -1};
    Seed s2{CPea::setPureRecessive(), "aabb", "矮茎皱粒", false, 0, false, "", m_nextSeedId++, -1, -1};
    m_seeds.append(s1); m_seeds.append(s2);
    updateBagDisplay(); onClearSlots();

    // 清空结果卡片
    QLayoutItem *child;
    while ((child = m_resultCards->takeAt(0)) != nullptr) {
        delete child->widget(); delete child;
    }

    m_ratioLabel->setText("");
    const QString t[] = {"高茎圆粒", "高茎皱粒", "矮茎圆粒", "矮茎皱粒"};
    for (int i = 0; i < 4; i++) m_countLabels[i]->setText(t[i] + ": 0");

    m_year = 1856; m_month = 10; m_journalEntries.clear();
    m_inChallenge = false; m_challengeAnswerIndex = -1;
    m_mendelQuote->setText("\"大自然会用她的方式告诉我答案……\"");
}

void MendelWidget::onBreed()
{
    if (!m_fatherSlot->hasSeed() || !m_motherSlot->hasSeed()) {
        QMessageBox::information(this, "提示", "请先将两个种子拖入杂交区！");
        return;
    }

    Seed father = m_fatherSlot->seed();
    Seed mother = m_motherSlot->seed();
    auto offspring = CPea::Breeding(father.pea, mother.pea);
    int nextGen = qMax(father.generation, mother.generation) + 1;

    QStringList oldPhenotypes = knownPhenotypes();

    // 统计 + 去重
    struct PhenoInfo { int count; QColor color; bool isNew; };
    QMap<QString, PhenoInfo> uniqueMap;
    for (const auto &pea : offspring) {
        QString pn = phenotypeName(pea);
        uniqueMap[pn].count++;
        uniqueMap[pn].color = phenotypeColor(pea);
    }
    for (auto it = uniqueMap.begin(); it != uniqueMap.end(); ++it)
        it->isNew = !oldPhenotypes.contains(it.key());

    // 更新结果卡片（去重）
    QLayoutItem *child;
    while ((child = m_resultCards->takeAt(0)) != nullptr) {
        delete child->widget(); delete child;
    }
    for (auto it = uniqueMap.begin(); it != uniqueMap.end(); ++it) {
        m_resultCards->addWidget(
            createResultCard(it.key(), it.value().count, it.value().isNew));
    }

    // 统计标签
    int pc[4] = {0};
    for (const auto &pea : offspring) {
        bool tall = (pea.a.gene_1.type == dominant || pea.b.gene_1.type == dominant);
        bool roun = (pea.a.gene_2.type == dominant || pea.b.gene_2.type == dominant);
        if (tall && roun) pc[0]++; else if (tall && !roun) pc[1]++;
        else if (!tall && roun) pc[2]++; else pc[3]++;
    }
    int g = CPea::gcdOfFourNumbers(pc[0], pc[1], pc[2], pc[3]);
    int ra[4]; for (int i = 0; i < 4; i++) ra[i] = (g > 1) ? pc[i]/g : pc[i];

    const QString t[] = {"高茎圆粒", "高茎皱粒", "矮茎圆粒", "矮茎皱粒"};
    for (int i = 0; i < 4; i++)
        m_countLabels[i]->setText(QString("%1: %2").arg(t[i]).arg(pc[i]));
    m_ratioLabel->setText(QString("性状分离比  %1 : %2 : %3 : %4")
                          .arg(ra[0]).arg(ra[1]).arg(ra[2]).arg(ra[3]));

    // 统计表现型（用于 CrossRecord）
    QMap<QString, int> phenoMap;
    for (const auto &pea : offspring)
        phenoMap[phenotypeName(pea)]++;
    QString ratioStr = QString("%1:%2:%3:%4").arg(ra[0]).arg(ra[1]).arg(ra[2]).arg(ra[3]);

    // 加入品种袋 + 记录杂交历史
    CrossRecord cr;
    cr.fatherId = father.id;
    cr.motherId = mother.id;
    cr.phenotypeCounts = phenoMap;
    cr.ratio = ratioStr;
    for (const auto &pea : offspring) {
        Seed s{pea, genotypeToString(pea), phenotypeName(pea), false, nextGen,
               false, "", m_nextSeedId++, father.id, mother.id};
        addSeedToBag(s);
    }
    m_crossHistory.append(cr);

    addJournalEntry(father, mother, offspring);
    updateMendelQuote();

    m_month += 1;
    if (m_month > 12) { m_month = 1; m_year++; }
}

void MendelWidget::updateMendelQuote()
{
    if (!m_fatherSlot->hasSeed() || !m_motherSlot->hasSeed()) return;
    auto offspring = CPea::Breeding(m_fatherSlot->seed().pea, m_motherSlot->seed().pea);
    int pc[4] = {0};
    for (const auto &pea : offspring) {
        bool tall = (pea.a.gene_1.type == dominant || pea.b.gene_1.type == dominant);
        bool roun = (pea.a.gene_2.type == dominant || pea.b.gene_2.type == dominant);
        if (tall && roun) pc[0]++; else if (tall && !roun) pc[1]++;
        else if (!tall && roun) pc[2]++; else pc[3]++;
    }
    int gc = CPea::gcdOfFourNumbers(pc[0], pc[1], pc[2], pc[3]);
    int r[4]; for (int i = 0; i < 4; i++) r[i] = (gc > 1) ? pc[i]/gc : pc[i];

    bool first = m_journalEntries.isEmpty();
    bool is9331 = (r[0]==9 && r[1]==3 && r[2]==3 && r[3]==1);
    bool is1111 = (r[0]==1 && r[1]==1 && r[2]==1 && r[3]==1);
    bool uniform = (r[0]==1 && r[1]==0 && r[2]==0 && r[3]==0);

    QString cond;
    if (first) cond = "first";
    else if (is9331) cond = "dihybrid_9331";
    else if (is1111) cond = "testcross";
    else if (uniform) cond = "uniform";
    else cond = "general";
    m_mendelQuote->setText("\"" + pickQuote(cond) + "\"");
}

// ---------- journal (标准生物学表述) ----------

void MendelWidget::addJournalEntry(const Seed &father, const Seed &mother,
                                    const std::vector<CPea> &offspring)
{
    QString entry;
    entry += QString("=== %1年%2月 ===\n").arg(m_year).arg(m_month);

    // 亲本行
    QString fName = seedJournalName(father);
    QString mName = seedJournalName(mother);
    entry += QString("杂交组合: ♀ %1 × ♂ %2\n").arg(fName, mName);

    int nextGen = qMax(father.generation, mother.generation) + 1;

    // 统计
    int pc[4] = {0};
    for (const auto &pea : offspring) {
        bool tall = (pea.a.gene_1.type == dominant || pea.b.gene_1.type == dominant);
        bool roun = (pea.a.gene_2.type == dominant || pea.b.gene_2.type == dominant);
        if (tall && roun) pc[0]++; else if (tall && !roun) pc[1]++;
        else if (!tall && roun) pc[2]++; else pc[3]++;
    }
    int gc = CPea::gcdOfFourNumbers(pc[0], pc[1], pc[2], pc[3]);

    // 判断子代表现型情况
    int nonZero = (pc[0]>0) + (pc[1]>0) + (pc[2]>0) + (pc[3]>0);

    entry += QString("    ↓\n%1").arg(generationLabel(nextGen));
    if (nonZero == 1) {
        // 全部一种表现型
        QString pheno;
        if (pc[0] > 0) pheno = "高茎圆粒";
        else if (pc[1] > 0) pheno = "高茎皱粒";
        else if (pc[2] > 0) pheno = "矮茎圆粒";
        else pheno = "矮茎皱粒";
        entry += QString(" 全部为%1。\n").arg(pheno);
    } else {
        entry += QString(" 表现型及比例: ");
        QStringList parts;
        if (pc[0] > 0) parts << QString("高茎圆粒(%1)").arg(pc[0]/gc);
        if (pc[1] > 0) parts << QString("高茎皱粒(%1)").arg(pc[1]/gc);
        if (pc[2] > 0) parts << QString("矮茎圆粒(%1)").arg(pc[2]/gc);
        if (pc[3] > 0) parts << QString("矮茎皱粒(%1)").arg(pc[3]/gc);
        entry += parts.join(" : ") + "\n";
    }

    entry += "\n";
    m_journalEntries.append(entry);
}

void MendelWidget::onJournal()
{
    QDialog dlg(this);
    dlg.setWindowTitle("科学日志");
    dlg.resize(650, 520);
    auto *layout = new QVBoxLayout(&dlg);
    auto *browser = new QTextBrowser;
    browser->setStyleSheet("QTextBrowser { font-family: 'Consolas', 'SimSun'; font-size: 13px; line-height: 1.6; }");

    QString full = "═══════════════════════════════════\n"
                   "  孟德尔豌豆杂交实验日志\n"
                   "  实验始于 1856年10月\n"
                   "═══════════════════════════════════\n\n";
    for (const auto &e : m_journalEntries)
        full += e;
    if (m_journalEntries.isEmpty())
        full += "暂无实验记录。拖入两个种子，点击杂交吧！\n\n提示：双击品种袋中的种子可标记其基因型。\n";
    browser->setText(full);
    layout->addWidget(browser);
    auto *closeBtn = new QPushButton("关闭");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    layout->addWidget(closeBtn);
    dlg.exec();
}

// ---------- challenge ----------

void MendelWidget::onChallenge()
{
    m_inChallenge = true; m_seeds.clear(); m_crossHistory.clear();
    m_nextSeedId = 1;
    Seed pureDom{CPea::setPureDominance(), "AABB", "高茎圆粒", false, 0, false, "", m_nextSeedId++, -1, -1};
    Seed pureRec{CPea::setPureRecessive(), "aabb", "矮茎皱粒", false, 0, false, "", m_nextSeedId++, -1, -1};
    m_seeds.append(pureDom); m_seeds.append(pureRec);

    const QString cand[] = {"AABb","AAbb","AaBB","AaBb","Aabb","aaBB","aaBb"};
    // 用当前时间播种，确保每次挑战基因型不同
    auto seed = static_cast<quint32>(QDateTime::currentMSecsSinceEpoch());
    QRandomGenerator rng(seed);
    int pick = rng.bounded(7);
    CPea mp = parseGenotype(cand[pick]);
    Seed mystery{mp, cand[pick], phenotypeName(mp), true, 0, false, "", m_nextSeedId++, -1, -1};
    m_seeds.append(mystery); m_challengeAnswerIndex = 2;

    // 挑战也清日志
    m_journalEntries.clear();
    m_year = 1856; m_month = 10;

    updateBagDisplay(); onClearSlots();

    QMessageBox::information(this, "🏆 今日挑战",
        "品种袋已重置！\n\n❓ 种子表现型: " + mystery.phenotype +
        "\n用已知种子与其杂交，观察分离比，推理基因型！\n\n"
        "推理完成后，点击底部的「📝 提交挑战答案」按钮。");
}

void MendelWidget::onSubmitAnswer()
{
    if (!m_inChallenge || m_challengeAnswerIndex < 0) {
        QMessageBox::information(this, "提示", "请先点击「今日挑战」开始！");
        return;
    }
    const QString opts[] = {"AABb","AAbb","AaBB","AaBb","Aabb","aaBB","aaBb"};

    QDialog dlg(this);
    dlg.setWindowTitle("提交答案");
    auto *layout = new QVBoxLayout(&dlg);
    auto *hint = new QLabel("❓ 表现型: " + m_seeds[m_challengeAnswerIndex].phenotype +
                            "\n请推断其基因型：");
    hint->setStyleSheet("font-size: 14px;"); layout->addWidget(hint);
    auto *combo = new QComboBox;
    for (const auto &o : opts) combo->addItem(o);
    layout->addWidget(combo);
    auto *submit = new QPushButton("确认提交");
    submit->setStyleSheet("QPushButton { font-size: 14px; padding: 8px; background: #2196F3; color: white; font-weight: bold; }");
    layout->addWidget(submit);
    connect(submit, &QPushButton::clicked, [&]() {
        if (combo->currentText() == m_seeds[m_challengeAnswerIndex].genotype) {
            QMessageBox::information(&dlg, "🎉 恭喜！",
                "完全正确！基因型就是 " + combo->currentText() + "！");
            dlg.accept(); m_inChallenge = false; m_challengeAnswerIndex = -1;
        } else {
            QMessageBox::information(&dlg, "❌ 再试试", "不对哦……再观察一下分离比。");
        }
    });
    dlg.exec();
}

void MendelWidget::onFullSubmit()
{
    const QString allGenotypes[] = {
        "AABB", "AABb", "AAbb", "AaBB", "AaBb", "Aabb", "aaBB", "aaBb", "aabb"
    };

    // 1. 检查是否收集齐全部9种基因型
    QStringList owned;
    for (const auto &s : m_seeds)
        owned << s.genotype;
    owned.removeDuplicates();

    QStringList missing;
    for (const auto &gt : allGenotypes) {
        if (!owned.contains(gt)) missing << gt;
    }
    if (!missing.isEmpty()) {
        QMessageBox::information(this, "收集未完成",
            "还没配出全部9种基因型！\n\n缺少: " + missing.join(", ") +
            "\n\n提示：用现有种子反复杂交。");
        return;
    }

    // 2. 检查所有非P代种子是否都正确标记
    QStringList wrong;
    for (int i = 0; i < m_seeds.size(); i++) {
        const auto &s = m_seeds[i];
        if (s.generation == 0 && !s.isMystery) continue;
        if (!s.genotypeMarked) {
            wrong << QString("%1 (未标记)").arg(s.phenotype);
            continue;
        }
        if (s.markedGenotype != s.genotype) {
            wrong << QString("%1 标记为%2，应为%3")
                        .arg(s.phenotype, s.markedGenotype, s.genotype);
        }
    }
    if (!wrong.isEmpty()) {
        QMessageBox::information(this, "标记有误",
            "以下种子标记不正确：\n\n" + wrong.join("\n") +
            "\n\n提示：双击品种袋中的种子可标记基因型。");
        return;
    }

    QMessageBox::information(this, "全推理成功！",
        "你成功配出了全部9种基因型，并正确标记了每一种！\n\n"
        "收集: " + owned.join(", "));
    m_inChallenge = false;
    m_challengeAnswerIndex = -1;
}
