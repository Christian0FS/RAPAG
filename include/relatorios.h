#ifndef RELATORIOS_H
#define RELATORIOS_H

#include <stdio.h>
#include "modelos.h"

/* Exibe o painel de contagens do sistema e de sessoes. */
void relatorio_painel(FILE *saida, int personagens, int monstros, int itens,
                      int magias, int sessoes_andamento,
                      int sessoes_finalizadas);
/* Resume fichas, PV atuais conhecidos e PV maximos cadastrados. */
void relatorio_censo(FILE *saida, const struct Personagem personagens[],
                     int qtd_personagens, const struct Monstro monstros[],
                     int qtd_monstros, const struct Combatente combatentes[],
                     int qtd_combatentes);
/* Lista combatentes abatidos ou com ate 25 por cento dos PV. */
void relatorio_risco(FILE *saida, const struct Personagem personagens[],
                     int qtd_personagens, const struct Monstro monstros[],
                     int qtd_monstros, const struct Combatente combatentes[],
                     int qtd_combatentes);
/* Ordena combatentes por dano ativo causado, sem contar turnos cancelados. */
void relatorio_letalidade(FILE *saida, const struct TurnoCombate turnos[],
                          int qtd_turnos,
                          const struct Combatente combatentes[],
                          const int partidas_combatentes[],
                          int qtd_combatentes);
/* Mostra totais ativos por partida ou por data no formato dd/mm/aaaa. */
void relatorio_sessao_data(FILE *saida, const struct TurnoCombate turnos[],
                           int qtd_turnos, const char *data);
/* Compara dano causado e sofrido por combatente. */
void relatorio_eficiencia(FILE *saida, const struct TurnoCombate turnos[],
                          int qtd_turnos,
                          const struct Combatente combatentes[],
                          const int partidas_combatentes[],
                          int qtd_combatentes);
/* Cruza tipo de combatente e origem da acao com os dias da semana. */
void relatorio_tabela_cruzada(FILE *saida,
                              const struct TurnoCombate turnos[],
                              int qtd_turnos,
                              const struct Combatente combatentes[],
                              const int partidas_combatentes[],
                              int qtd_combatentes);
/* Destaca combinacoes de tipo e origem com desempate deterministico. */
void relatorio_destaque(FILE *saida, const struct TurnoCombate turnos[],
                        int qtd_turnos,
                        const struct Combatente combatentes[],
                        const int partidas_combatentes[],
                        int qtd_combatentes);
/* Persiste os participantes e PV finais num arquivo lateral da partida. */
int relatorio_combatentes_salvar(const char *arquivo,
                                 const struct Combatente combatentes[],
                                 int quantidade);
/* Carrega os dados persistidos e oferece os relatorios no menu. */
void relatorios_menu(void);
/* Carrega turnos de um CSV existente, seja qual for o cabecalho suportado. */
int relatorio_turnos_carregar_csv(const char *arquivo,
                                  struct TurnoCombate **turnos,
                                  int *quantidade);

#endif
