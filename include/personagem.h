#ifndef PERSONAGEM_H
#define PERSONAGEM_H

#include "modelos.h"

/* Cadastra uma ficha de personagem e a acrescenta ao arquivo persistente. */
struct Personagem personagem(void);
/* Carrega e ordena fichas de personagem; retorna a quantidade ou -1 em erro. */
int personagens_carregar(struct Personagem personagens[], int capacidade);

#endif
