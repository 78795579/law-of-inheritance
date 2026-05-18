#pragma once
enum genetype {
	dominant,
	recessive
};
class Cgenes
{public:
	genetype type;
	Cgenes();
	Cgenes(genetype ty);
};
