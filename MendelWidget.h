#pragma once

#include <QWidget>
#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QVector>
#include <QMap>
#include <QHBoxLayout>
#include "CPea.h"

struct Seed {
    CPea pea;
    QString genotype;
    QString phenotype;
    bool isMystery;
    int generation;
    bool genotypeMarked = false;
    QString markedGenotype;
    int id = -1;           // 唯一ID
    int parent1Id = -1;    // 父本ID
    int parent2Id = -1;    // 母本ID
};

class MendelWidget;

class SeedBagWidget : public QListWidget
{
    Q_OBJECT
public:
    explicit SeedBagWidget(MendelWidget *mw, QWidget *parent = nullptr);
protected:
    QMimeData *mimeData(const QList<QListWidgetItem*> &items) const override;
    QStringList mimeTypes() const override;
private:
    MendelWidget *m_mw;
};

class DropLabel : public QLabel
{
    Q_OBJECT
public:
    explicit DropLabel(const QString &placeholder, QWidget *parent = nullptr);
    void setMendelPtr(MendelWidget *mw) { m_mendel = mw; }
    void setSeed(const Seed &s);
    Seed seed() const { return m_seed; }
    bool hasSeed() const { return m_hasSeed; }
    void clear();
signals:
    void seedDropped();
protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;
private:
    bool m_hasSeed = false;
    Seed m_seed;
    QString m_placeholder;
    MendelWidget *m_mendel = nullptr;
};

struct CrossRecord {
    int fatherId;
    int motherId;
    QMap<QString, int> phenotypeCounts;  // 表现型 → 数量（去重统计）
    QString ratio;                       // 分离比字符串 "9:3:3:1"
};

class MendelWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MendelWidget(QWidget *parent = nullptr);
    const QVector<Seed>& seeds() const { return m_seeds; }
    const QVector<CrossRecord>& crossHistory() const { return m_crossHistory; }
    void markSeedGenotype(int index, const QString &gt);

signals:
    void backToMenu();

private slots:
    void onBreed();
    void onClearSlots();
    void onReset();
    void onJournal();
    void onChallenge();
    void onSubmitAnswer();
    void onFullSubmit();
    void onSeedDoubleClicked(QListWidgetItem *item);

private:
    void setupUI();
    void addSeedToBag(const Seed &s);
    void updateBagDisplay();
    void updateMendelQuote();
    void addJournalEntry(const Seed &father, const Seed &mother,
                         const std::vector<CPea> &offspring);
    QString generationLabel(int gen) const;
    int findSeedIndexById(int id) const;
    QVector<int> findChildrenOf(int seedId) const;
    QString seedDisplayName(const Seed &s) const;
    QString seedJournalName(const Seed &s) const;
    QStringList knownPhenotypes() const;
    QWidget* createResultCard(const QString &phenotype, int count, bool isNew);

    SeedBagWidget *m_seedBag;
    QVector<Seed> m_seeds;

    DropLabel *m_fatherSlot;
    DropLabel *m_motherSlot;
    QPushButton *m_breedBtn;
    QPushButton *m_clearBtn;
    QPushButton *m_resetBtn;

    QLabel *m_mendelPortrait;
    QLabel *m_mendelQuote;
    QPushButton *m_journalBtn;
    QPushButton *m_challengeBtn;

    QWidget *m_resultArea;
    QHBoxLayout *m_resultCards;
    QLabel *m_ratioLabel;
    QLabel *m_countLabels[4];

    int m_nextSeedId = 1;
    QVector<CrossRecord> m_crossHistory;
    int m_year, m_month;
    QStringList m_journalEntries;
    int m_challengeAnswerIndex;
    bool m_inChallenge;
};
