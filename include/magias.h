#ifndef MAGIAS_H
#define MAGIAS_H

#include "modelos.h"

void Cr_magia(int qtd, struct dados *magics);
void Re_magia();
int magias_carregar(struct dados *magias, int capacidade, const char *arquivo);

#endif
