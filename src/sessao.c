#include <stdio.h>
#include "sessao.h"

void relatorioSessao(const struct Personagem personagens[], int total_personagens,
                     const struct Monstro monstros[], int total_monstros,
                     int sessao_ativa)
{
    int personagens_vivos = 0;
    int monstros_vivos = 0;
    int i;

    for (i = 0; i < total_personagens; i++)
    {
        if (personagens[i].vivo)
            personagens_vivos++;
    }

    for (i = 0; i < total_monstros; i++)
    {
        if (monstros[i].vivo)
            monstros_vivos++;
    }

    printf("=== Relatorio da Sessao ===\n");
    printf("Status: %s\n", sessao_ativa ? "Ativa" : "Finalizada");
    printf("Personagens vivos: %d/%d\n", personagens_vivos, total_personagens);
    printf("Monstros vivos: %d/%d\n", monstros_vivos, total_monstros);
}
