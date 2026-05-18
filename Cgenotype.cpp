#include "Cgenotype.h"
Cgenotype::Cgenotype(genetype ty1, genetype ty2, genetype ty3, genetype ty4)
	:a(ty1,ty2),b(ty3,ty4)
{

}
Cgenotype::Cgenotype(genetype ty1, genetype ty2)
	:a(ty1, ty2), b()
{

}
Cgenotype::Cgenotype(CGamete A, CGamete B) {
	a = A;
	b = B;
	
}