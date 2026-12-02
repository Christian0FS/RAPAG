#ifndef MONSTROS_H
#define MONSTROS_H

#include "modelos.h"

/* Cadastra uma ficha de monstro e a acrescenta ao arquivo persistente. */
struct Monstro monstro(void);
/* Carrega e ordena fichas de monstros; retorna a quantidade ou -1 em erro. */
int monstros_carregar(struct Monstro monstros[], int capacidade);

#endif
