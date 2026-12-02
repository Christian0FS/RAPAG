#ifndef ITENS_H
#define ITENS_H

#include "modelos.h"

void Cr_iten(int qtd, struct objetos *iten);
void Re_iten(void);
int itens_carregar(struct objetos *itens, int capacidade, const char *arquivo);

#endif