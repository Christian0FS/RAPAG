#ifndef DADOS_H
#define DADOS_H

#include "modelos.h"

int ler_int(const char *msg, int min, int max);
int dado_valido(int lados);
int dado_rolar(int lados);                     /* sem animação: 1..lados, 0 se inválido */
int dado_escolher(void);                       /* menu; devolve o nº de lados */
void dado_nome(int lados, char *dst, int tam); /* "d20" */

/* Rola COM animação e desenho; devolve o resultado final (0 se inválido). */
int dado_rolar_animado(int lados);

/* 1 = usa só caracteres ASCII (se aparecerem quadrados no terminal). */
void dado_modo_ascii(int ativo);

#endif