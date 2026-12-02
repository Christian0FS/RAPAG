#ifndef DADOS_H
#define DADOS_H

#include "modelos.h"

/* Le um inteiro no intervalo informado, repetindo a pergunta se for invalido. */
int ler_int(const char *msg, int min, int max);
/* Informa se a quantidade de lados e um dado reconhecido pelo sistema. */
int dado_valido(int lados);
/* Rola sem animacao; retorna um valor de 1 a lados, ou zero se invalido. */
int dado_rolar(int lados);
/* Rola com ou sem animacao segundo a configuracao atual. */
int dado_rolar_visual(int lados);
/* Mostra as opcoes de dado e retorna a quantidade de lados selecionada. */
int dado_escolher(void);
/* Formata o dado como texto, por exemplo "d20". */
void dado_nome(int lados, char *dst, int tam);

/* Desenha a animacao da rolagem e retorna o resultado final ou zero se invalido. */
int dado_rolar_animado(int lados);

/* Ativa ou desativa o desenho ASCII alternativo para terminais sem Unicode. */
void dado_modo_ascii(int ativo);
/* Ativa ou desativa a animacao usada nas rolagens visuais. */
void dado_modo_animacao(int ativo);

#endif