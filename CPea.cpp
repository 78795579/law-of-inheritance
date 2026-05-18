#include "CPea.h"

CPea::CPea() {
	JudgePhe();
}

CPea::CPea(genetype ty1, genetype ty2, genetype ty3, genetype ty4)
	:Cgenotype(ty1, ty2, ty3, ty4) {
	JudgePhe();
}

CPea::CPea(genetype ty1, genetype ty2)
	:Cgenotype(ty1, ty2) {
	JudgePhe();
}

CPea::CPea(CGamete A, CGamete B)
	:Cgenotype(A, B) {
	JudgePhe();
}

CPea CPea::setPureRecessive()
{
	return CPea(recessive, recessive, recessive, recessive);
}

CPea CPea::setPureDominance()
{
	return CPea(dominant, dominant, dominant, dominant);
}

std::vector<CPea> CPea::Breeding(const CPea& father, const CPea& mother)
{
	CGamete p_fa[4], p_ma[4];
	p_fa[0] = CGamete(father.a.gene_1.type, father.a.gene_2.type);
	p_fa[1] = CGamete(father.a.gene_1.type, father.b.gene_2.type);
	p_fa[2] = CGamete(father.b.gene_1.type, father.b.gene_2.type);
	p_fa[3] = CGamete(father.b.gene_1.type, father.a.gene_2.type);

	p_ma[0] = CGamete(mother.a.gene_1.type, mother.a.gene_2.type);
	p_ma[1] = CGamete(mother.a.gene_1.type, mother.b.gene_2.type);
	p_ma[2] = CGamete(mother.b.gene_1.type, mother.b.gene_2.type);
	p_ma[3] = CGamete(mother.b.gene_1.type, mother.a.gene_2.type);

	std::vector<CPea> offspring;
	offspring.reserve(16);
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			offspring.emplace_back(p_ma[i], p_fa[j]);
		}
	}
	return offspring;
}

void CPea::JudgePhe()
{
	phe_1 = (a.gene_1.type == dominant || b.gene_1.type == dominant) ? High : Short;
	phe_2 = (a.gene_2.type == dominant || b.gene_2.type == dominant) ? Round : Wrinkles;
}

void CPea::JudgeTraitSegregationRatio(const std::vector<CPea>& offspring)
{
	int phecount[4] = { 0 };
	for (const auto& pea : offspring) {
		if (pea.phe_1 == High) {
			phecount[pea.phe_2 == Round ? 0 : 1]++;
		}
		else {
			phecount[pea.phe_2 == Round ? 2 : 3]++;
		}
	}

	int g = gcdOfFourNumbers(phecount[0], phecount[1], phecount[2], phecount[3]);
	if (g > 1) {
		for (int i = 0; i < 4; i++) {
			phecount[i] /= g;
		}
	}

	std::cout << "高茎圆粒:高茎皱粒:矮茎圆粒:矮茎皱粒" << std::endl;
	std::cout << phecount[0] << ":"
	          << phecount[1] << ":"
	          << phecount[2] << ":"
	          << phecount[3] << std::endl;
}

void CPea::OutPutGenotype(const CPea& pea)
{
	// 第一对基因（株高）
	auto sum_g1 = static_cast<int>(pea.a.gene_1.type) + static_cast<int>(pea.b.gene_1.type);
	if (sum_g1 == 0) {
		std::cout << "AA";
	}
	else if (sum_g1 == 1) {
		std::cout << "Aa";
	}
	else {
		std::cout << "aa";
	}

	// 第二对基因（种子形状）
	auto sum_g2 = static_cast<int>(pea.a.gene_2.type) + static_cast<int>(pea.b.gene_2.type);
	if (sum_g2 == 0) {
		std::cout << "BB";
	}
	else if (sum_g2 == 1) {
		std::cout << "Bb";
	}
	else {
		std::cout << "bb";
	}
	std::cout << std::endl;
}

int CPea::gcd(int A, int B)
{
	return B == 0 ? A : gcd(B, A % B);
}

int CPea::gcdOfFourNumbers(int num1, int num2, int num3, int num4)
{
	return gcd(gcd(gcd(num1, num2), num3), num4);
}
