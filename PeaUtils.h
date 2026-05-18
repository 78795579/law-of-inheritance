#pragma once
#include "CPea.h"
#include <QString>
#include <QColor>

inline genetype charToGene(QChar c) {
    return c.isUpper() ? dominant : recessive;
}

inline QString genotypeToString(const CPea &pea)
{
    QString r;
    int s1 = static_cast<int>(pea.a.gene_1.type) + static_cast<int>(pea.b.gene_1.type);
    r += (s1 == 0) ? "AA" : (s1 == 1) ? "Aa" : "aa";
    int s2 = static_cast<int>(pea.a.gene_2.type) + static_cast<int>(pea.b.gene_2.type);
    r += (s2 == 0) ? "BB" : (s2 == 1) ? "Bb" : "bb";
    return r;
}

inline QString phenotypeName(const CPea &pea)
{
    bool tall = (pea.a.gene_1.type == dominant || pea.b.gene_1.type == dominant);
    bool roun = (pea.a.gene_2.type == dominant || pea.b.gene_2.type == dominant);
    if (tall && roun)  return "高茎圆粒";
    if (tall && !roun) return "高茎皱粒";
    if (!tall && roun) return "矮茎圆粒";
    return "矮茎皱粒";
}

inline QColor phenotypeColor(const CPea &pea)
{
    bool tall = (pea.a.gene_1.type == dominant || pea.b.gene_1.type == dominant);
    bool roun = (pea.a.gene_2.type == dominant || pea.b.gene_2.type == dominant);
    if (tall && roun)  return QColor("#C8E6C9");
    if (tall && !roun) return QColor("#FFF9C4");
    if (!tall && roun) return QColor("#BBDEFB");
    return QColor("#FFCDD2");
}

inline CPea parseGenotype(const QString &s)
{
    return CPea(charToGene(s[0]), charToGene(s[2]),
                charToGene(s[1]), charToGene(s[3]));
}
