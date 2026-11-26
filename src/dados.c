#include "raiz.h"

static const int DADOS_PERMITIDOS[QTD_DADOS] = {
    DADO_D4, DADO_D6, DADO_D8, DADO_D10, DADO_D12, DADO_D20, DADO_D100};

int dado_valido(int lados)
{
    int i;

    for (i = 0; i < QTD_DADOS; i++)
    {
        if (DADOS_PERMITIDOS[i] == lados)
            return 1;
    }
    return 0;
}

int dado_rolar(int lados)
{
    if (!dado_valido(lados))
        return 0;
    return rand() % lados + 1;
}