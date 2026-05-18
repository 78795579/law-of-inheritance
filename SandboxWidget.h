#pragma once

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>

class SandboxWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SandboxWidget(QWidget *parent = nullptr);

private slots:
    void onBreed();

private:
    void setupUI();
    void updatePunnettSquare();
    void updateStatistics();
    void addGenotypeItems(QComboBox *combo);

    QComboBox *m_fatherCombo;
    QComboBox *m_motherCombo;
    QPushButton *m_breedBtn;
    QTableWidget *m_punnettTable;
    QLabel *m_ratioLabel;
    QLabel *m_countLabels[4];
};
