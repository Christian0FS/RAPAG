#ifndef MAGIAS_H
#define MAGIAS_H

#include "modelos.h"

/* Acrescenta ao catalogo persistente as magias recebidas. */
void Cr_magia(int qtd, struct dados *magics);
/* Imprime no terminal os registros legiveis do catalogo de magias. */
void Re_magia();
/* Carrega magias de um CSV; retorna quantidade lida ou -1 em erro. */
int magias_carregar(struct dados *magias, int capacidade, const char *arquivo);
/* Produz indices ordenados por nome sem alterar a ordem original do catalogo. */
int magias_indices_ordenados(const struct dados magias[], int quantidade,
                             int indices[]);

#endif
