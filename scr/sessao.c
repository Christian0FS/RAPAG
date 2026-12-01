#include <stdio.h>
#include "sessao.h"
#include "modelos.h"
#include "personagem.h"
#include "monstros.h"

void relatorioSessao(const struct Personagem p[], int totalP,
                     const struct Monstro m[], int totalM,
                     int sessaoAtiva) {
    int personagensVivos = 0;
    int monstrosVivos = 0;

    for (int i = 0; i < totalP; i++) {
        if (p[i].vivo) personagensVivos++;
    }

    for (int i = 0; i < totalM; i++) {
        if (m[i].vivo) monstrosVivos++;
    }

    printf("=== Relatorio da Sessao ===\n");
    printf("Status: %s\n", sessaoAtiva ? "Ativa" : "Finalizada");
    printf("Personagens vivos: %d/%d\n", personagensVivos, totalP);
    printf("Monstros vivos: %d/%d\n", monstrosVivos, totalM);
} 