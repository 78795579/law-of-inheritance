#pragma once
#include "Cgenotype.h"
#include <vector>

enum phenotype {
	High,
	Short,
	Round,
	Wrinkles,
};

class CPea : public Cgenotype
{
	phenotype phe_1;
	phenotype phe_2;

	void JudgePhe();
public:
	CPea();
	CPea(const CPea& hh) {
		a = hh.a;
		b = hh.b;
		phe_1 = hh.phe_1;
		phe_2 = hh.phe_2;
	};
	CPea(genetype ty1, genetype ty2);
	CPea(genetype ty1, genetype ty2, genetype ty3, genetype ty4);
	CPea(CGamete A, CGamete B);

	static CPea setPureRecessive();
	static CPea setPureDominance();
	static std::vector<CPea> Breeding(const CPea& father, const CPea& mother);
	static void JudgeTraitSegregationRatio(const std::vector<CPea>& pea);
	static void OutPutGenotype(const CPea& pea);
	static int gcd(int A, int B);
	static int gcdOfFourNumbers(int num1, int num2, int num3, int num4);
};
