#ifndef COMBATE_H
#define COMBATE_H

#include "modelos.h"

void turno_catalogo_magias(const struct dados *magias, int qtd);
void turno_catalogo_itens(const struct objetos *itens, int qtd);

int calcular_dano_basico(int tipo_dado);
int calcular_dano_magia(const struct dados *magia, int tipo_dado);
int calcular_dano_item(const struct objetos *item, int tipo_dado);

int turno_registrar(struct HistoricoTurnos *h, struct Combatente *cs, int n,
                    int codigo_partida, int atacante, int alvo,
                    int origem, int codigo_origem, int tipo_dado);
int turno_cancelar(struct HistoricoTurnos *h, struct Combatente *cs, int n,
                   int codigo_turno);
void turno_listar(const struct HistoricoTurnos *h, int codigo_partida);
int turno_buscar(const struct HistoricoTurnos *h, int codigo_turno);
int turno_salvar(const struct HistoricoTurnos *h, const char *arquivo);
int turno_carregar(struct HistoricoTurnos *h, const char *arquivo);
void turno_relatorio_txt(const struct HistoricoTurnos *h, const char *arquivo);

#endif
