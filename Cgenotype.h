#pragma once
#include "CGamete.h"

class Cgenotype
{public:
	CGamete a;
	CGamete b;
	Cgenotype() {
		a.gene_1.type = recessive, a.gene_2.type = recessive;
		b.gene_1.type = recessive, b.gene_2.type = recessive;
	};
	Cgenotype(genetype ty1, genetype ty2);
	Cgenotype(genetype ty1,genetype ty2,genetype ty3,genetype ty4);
	Cgenotype(CGamete A,CGamete B);
	
};

