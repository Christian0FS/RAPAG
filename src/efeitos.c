#include <stdio.h>
#include "../include/modelos.h"
#include "../include/efeitos.h"

int efeito_valido(int efeito)
{
    return efeito >= EFEITO_DANO && efeito <= EFEITO_INVOCACAO;
}

const char *efeito_nome(int efeito)
{
    switch (efeito)
    {
    case EFEITO_DANO:
        return "Dano";
    case EFEITO_CURA:
        return "Cura";
    case EFEITO_APRIMORAMENTO:
        return "Aprimoramento";
    case EFEITO_CONTROLE:
        return "Controle";
    case EFEITO_SENSORIAL:
        return "Sensorial";
    case EFEITO_INVOCACAO:
        return "Invocacao";
    default:
        return "Sem efeito";
    }
}

int item_efeito(const struct objetos *item)
{
    if (item == NULL)
        return 0;

    if (efeito_valido(item->efeito))
        return item->efeito;

    switch (item->tipo)
    {
    case ITEM_ARMA:
        return EFEITO_DANO;
    case ITEM_PROTECAO:
    case ITEM_ACESSORIO:
        return EFEITO_APRIMORAMENTO;
    default:
        return 0; /* Paranormal: o cadastro precisa informar */
    }
}

int efeito_quantidade(int valor_base, int dado, int valor_rolado)
{
    if (dado <= 0)
        return valor_base;
    return valor_base + valor_rolado;
}

struct ResultadoEfeito efeito_aplicar(int efeito, int quantidade,
                                      int *pv_alvo, int pv_max)
{
    struct ResultadoEfeito r = {0, 0, 0};
    int antes;

    if (pv_alvo == NULL || pv_max < 0)
    {
        r.sem_pv = 1;
        return r;
    }

    if (*pv_alvo < 0)
        *pv_alvo = 0;
    if (*pv_alvo > pv_max)
        *pv_alvo = pv_max;
    antes = *pv_alvo;

    if (quantidade < 0)
        quantidade = 0;

    switch (efeito)
    {
    case EFEITO_DANO:
        *pv_alvo -= quantidade;
        if (*pv_alvo < 0)
            *pv_alvo = 0;
        r.dano = antes - *pv_alvo;
        break;

    case EFEITO_CURA:
        *pv_alvo += quantidade;
        if (*pv_alvo > pv_max)
            *pv_alvo = pv_max;
        r.cura = *pv_alvo - antes;
        break;

    case EFEITO_APRIMORAMENTO:
    case EFEITO_CONTROLE:
    case EFEITO_SENSORIAL:
    case EFEITO_INVOCACAO:
        r.sem_pv = 1;
        break;

    default:
        r.sem_pv = 1;
        break;
    }
    return r;
}
