#ifndef ITENS_H
#define ITENS_H

#include "modelos.h"

/* Acrescenta ao catalogo persistente os itens recebidos. */
void Cr_iten(int qtd, struct objetos *iten);
/* Imprime no terminal os registros legiveis do catalogo de itens. */
void Re_iten(void);
/* Carrega itens de um CSV; retorna quantidade lida ou -1 em erro. */
int itens_carregar(struct objetos *itens, int capacidade, const char *arquivo);
/* Produz indices ordenados por nome sem alterar a ordem original do catalogo. */
int itens_indices_ordenados(const struct objetos itens[], int quantidade,
                            int indices[]);

#endif