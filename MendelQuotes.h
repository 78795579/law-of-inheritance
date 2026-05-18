#pragma once
#include <QString>
#include <QStringList>
#include <QRandomGenerator>

struct MendelQuote {
    QString condition;  // "first", "monohybrid_31", "dihybrid_9331", "testcross", "uniform", "general"
    QStringList quotes;
};

inline QList<MendelQuote> mendelQuotes()
{
    return {
        {"first", {
            "让我记录下这历史性的一刻。1856年10月，实验开始了。我将用纯种高茎圆粒豌豆与矮茎皱粒豌豆杂交。",
            "这将是一个漫长的旅程，但我相信大自然会用她的方式告诉我答案。"
        }},
        {"uniform", {
            "有趣！所有子代都是高茎圆粒。看来某些性状具有压倒性的优势……我称之为'显性性状'。",
            "子一代整齐划一，没有任何例外。这种规律性让我着迷。"
        }},
        {"monohybrid_31", {
            "有意思……显隐性的比例似乎总是约为 3:1，这绝非巧合。每个性状必然由一对'遗传因子'控制！",
            "3比1……我在数学上见过类似的模式。如果每个亲本贡献一个因子，那么组合恰好可以解释这个比例！"
        }},
        {"dihybrid_9331", {
            "9:3:3:1！两对性状独立分配！这暗示不同性状的遗传因子是彼此独立传递的——自由组合定律诞生了！",
            "当我同时观察两对性状时，它们如同硬币的正反面一般独立分布。这就是大自然的设计！"
        }},
        {"testcross", {
            "测交结果完美验证了我的假设——杂合子产生了四种比例相等的配子。我的理论经得起检验！",
            "用隐性纯合子来测试，这个方法太妙了——它像一面镜子，照出了杂合子配子的真实面目。"
        }},
        {"general", {
            "数字不会说谎。每一次计数，每一个比例，都是通往真理的阶梯。",
            "我的豌豆们正在讲述一个关于遗传的伟大故事。只要用心倾听，规律就会浮现。",
            "实验、观察、计数、归纳——这就是自然科学的本质。"
        }}
    };
}

inline QString pickQuote(const QString &condition, int seed = -1)
{
    auto all = mendelQuotes();
    for (const auto &mq : all) {
        if (mq.condition == condition) {
            int idx = (seed >= 0) ? seed % mq.quotes.size()
                                  : QRandomGenerator::global()->bounded(mq.quotes.size());
            return mq.quotes[idx];
        }
    }
    // fallback
    return "有趣的结果……让我仔细记录下这些数据。";
}
