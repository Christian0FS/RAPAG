#include <stdio.h>
#include <string.h>
#include "modelos.h"
#include "personagem.h"
#include "monstros.h"

struct Personagem personagem(void)
{
    struct Personagem p = {0};

    printf("Nome do personagem: ");
    if (fgets(p.nome, sizeof(p.nome), stdin) == NULL)
        return p;
    p.nome[strcspn(p.nome, "\r\n")] = '\0';
    p.vivo = 1;

    printf("\nNome: %s\n", p.nome);
    printf("Status: %s\n", p.vivo ? "Vivo" : "Morto");

    {
        FILE *arq = fopen("storage/personagem.txt", "a");
        if (arq == NULL)
        {
            printf("Erro ao abrir storage/personagem.txt.\n");
            return p;
        }

        fprintf(arq, "Nome: %s\n", p.nome);
        fprintf(arq, "Status: %s\n\n", p.vivo ? "Vivo" : "Morto");
        fclose(arq);
    }

    printf("Dados salvos em storage/personagem.txt\n");
    return p;
}

struct Monstro monstro(void)
{
    struct Monstro m = {0};

    printf("Nome do monstro: ");
    if (fgets(m.nome, sizeof(m.nome), stdin) == NULL)
        return m;
    m.nome[strcspn(m.nome, "\r\n")] = '\0';
    m.vivo = 1;

    printf("\nNome: %s\n", m.nome);
    printf("Status: %s\n", m.vivo ? "Vivo" : "Morto");
    return m;
}
