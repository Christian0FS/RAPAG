#ifndef SESSAO_H
#define SESSAO_H

#include "modelos.h"

#define SESSAO_EM_ANDAMENTO 1 /* Estado persistido de uma partida ainda ativa. */
#define SESSAO_FINALIZADA 2 /* Estado persistido de uma partida concluida. */

/* Exibe quantos personagens e monstros permanecem vivos na sessao. */
void relatorioSessao(const struct Personagem personagens[], int total_personagens,
                     const struct Monstro monstros[], int total_monstros,
                     int sessao_ativa);
/* Registra o inicio da partida, rejeitando codigos ja utilizados. */
int sessao_iniciar(int codigo_partida);
/* Marca como finalizada uma partida previamente registrada. */
int sessao_finalizar(int codigo_partida);
/* Lista os codigos e estados das sessoes persistidas. */
void sessoes_listar(void);

#endif
