#ifndef COMBATE_H
#define COMBATE_H

#include "modelos.h"

/* Copia o catalogo atual de magias para validar usos registrados em turnos. */
void turno_catalogo_magias(const struct dados *magias, int qtd);
/* Copia o catalogo atual de itens para validar usos registrados em turnos. */
void turno_catalogo_itens(const struct objetos *itens, int qtd);

/* Calcula o dano de um ataque basico com o dado de dano informado. */
int calcular_dano_basico(int dado_dano);
/* Calcula dano de magia usando d20 ou d100 conforme seu circulo. */
int calcular_dano_magia(const struct dados *magia, int dado_dano_padrao);
/* Calcula dano de item usando d20 ou d100 conforme a arma. */
int calcular_dano_item(const struct objetos *item, int dado_dano_padrao);

/* Valida, calcula e registra uma acao de ataque, magia ou item. */
int turno_registrar(struct HistoricoTurnos *h, struct Combatente *cs, int n,
                    int codigo_partida, int atacante, int alvo,
                    int origem, int codigo_origem, int dado_dano_padrao);
/* Registra dano ou cura informados manualmente, sem rolar dados de acerto. */
int turno_registrar_manual(struct HistoricoTurnos *h, struct Combatente *cs, int n,
                           int codigo_partida, int atacante, int alvo,
                           int efeito, int quantidade);
/* Desfaz a ultima acao ativa da partida e restaura os PV anteriores. */
int turno_cancelar(struct HistoricoTurnos *h, struct Combatente *cs, int n,
                   int codigo_turno);
/* Exibe as acoes da partida solicitada em ordem de registro. */
void turno_listar(const struct HistoricoTurnos *h, int codigo_partida);
/* Retorna a posicao de um turno no historico ou -1 se nao existir. */
int turno_buscar(const struct HistoricoTurnos *h, int codigo_turno);
/* Grava o historico binario completo no caminho indicado. */
int turno_salvar(const struct HistoricoTurnos *h, const char *arquivo);
/* Carrega e valida um historico binario previamente salvo. */
int turno_carregar(struct HistoricoTurnos *h, const char *arquivo);
/* Gera um relatorio textual delimitado por ponto e virgula. */
void turno_relatorio_txt(const struct HistoricoTurnos *h, const char *arquivo);

#endif
