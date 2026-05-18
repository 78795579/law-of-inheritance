#include "CGamete.h"
CGamete::CGamete() {
	gene_1.type = recessive;
	gene_2.type = recessive;
}

CGamete::CGamete(genetype ty1, genetype ty2) {
	gene_1.type = ty1;
	gene_2.type = ty2;
}



