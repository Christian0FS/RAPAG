#ifndef EFEITOS_H
#define EFEITOS_H

#include "modelos.h"


int efeito_valido(int efeito);                    
const char *efeito_nome(int efeito);

int item_efeito(const struct objetos *item);

int efeito_quantidade(int valor_base, int dado, int valor_rolado);

struct ResultadoEfeito efeito_aplicar(int efeito, int quantidade, int *pv_alvo, int pv_max);

#endif
