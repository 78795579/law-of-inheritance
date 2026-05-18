// law of inheritance.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
/*
本项目旨在模拟孟德尔遗传定律
*/

#include <iostream>
#include "CPea.h"

int main()
{
    // 选两个原生豌豆，父本是纯显性，母本是纯隐性
    CPea fa = CPea::setPureDominance();
    CPea ma = CPea::setPureRecessive();

    // 父本母本杂交产生子一代 f1
    auto f1 = CPea::Breeding(fa, ma);
    CPea::OutPutGenotype(f1[0]);
    CPea::JudgeTraitSegregationRatio(f1);

    // 从 f1 中选出 AaBb 型自交，生成子二代 f2
    auto f2 = CPea::Breeding(f1[0], f1[0]);
    CPea::JudgeTraitSegregationRatio(f2);

    // 选取 aabb 与 Aabb 杂交 → f3
    auto f3 = CPea::Breeding(ma, f2[3]);
    CPea::JudgeTraitSegregationRatio(f3);

    // 选取 aabb 与 AaBb 杂交 → f4（测交，预期 1:1:1:1）
    auto f4 = CPea::Breeding(ma, f2[2]);
    CPea::JudgeTraitSegregationRatio(f4);

    // 选取 Aabb 自交 → f5
    auto f5 = CPea::Breeding(f2[12], f2[12]);
    CPea::JudgeTraitSegregationRatio(f5);

    // 选取 Aabb 与 AaBb 杂交 → f6
    auto f6 = CPea::Breeding(f2[12], f2[2]);
    CPea::JudgeTraitSegregationRatio(f6);

    return 0;
}
