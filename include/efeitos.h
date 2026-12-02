#ifndef EFEITOS_H
#define EFEITOS_H

#include "modelos.h"


/* Verifica se o identificador corresponde a um efeito conhecido. */
int efeito_valido(int efeito);
/* Retorna o nome legivel de um efeito ou "Sem efeito" se for desconhecido. */
const char *efeito_nome(int efeito);

/* Determina o efeito de um item, usando seu tipo como padrao quando necessario. */
int item_efeito(const struct objetos *item);

/* Soma o valor base ao resultado dos dados quando houver dado configurado. */
int efeito_quantidade(int valor_base, int dado, int valor_rolado);

/* Aplica dano ou cura aos PV do alvo, respeitando zero e o maximo de PV. */
struct ResultadoEfeito efeito_aplicar(int efeito, int quantidade, int *pv_alvo, int pv_max);

#endif
