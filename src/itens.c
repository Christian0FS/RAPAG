#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/modelos.h"
#include "../include/itens.h"

void Cr_iten(int qtd, struct objetos *iten)
{

    FILE *itens = fopen("storage/itens.txt", "a");

    if (itens == NULL)
    {
        printf("Erro ao Abrir o arquivo\n");
        exit(1);
    }

    int i;

    for (i = 0; i < qtd; i++)
    {

        fprintf(itens, "%s,%d,%d,%d,%d,%d,%d\n",
                iten[i].nome,
                iten[i].tipo,
                iten[i].efeito,
                iten[i].valor_base,
                iten[i].dado,
                iten[i].dano_base,
                iten[i].dado_dano);
    }

    fclose(itens);
}

void Re_iten(void)
{
    FILE *itens = fopen("storage/itens.txt", "r");
    char linha[500];

    if (itens == NULL)
    {
        printf("Erro ao abrir o arquivo\n");
        return;
    }

    while (fgets(linha, sizeof(linha), itens) != NULL)
    {
        struct objetos item_lido;
        int campos;

        item_lido.dano_base = 0;
        item_lido.dado_dano = 0;
        campos = sscanf(linha, "%29[^,],%d,%d,%d,%d,%d,%d",
                        item_lido.nome,
                        &item_lido.tipo,
                        &item_lido.efeito,
                        &item_lido.valor_base,
                        &item_lido.dado,
                        &item_lido.dano_base,
                        &item_lido.dado_dano);

        if (campos < 5)
        {
            printf("%sLinha invalida em itens.txt.%s\n", COR_VERMELHO, COR_RESET);
            continue;
        }
        printf("%s,%d,%d,%d,%d,%d,%d\n",
               item_lido.nome,
               item_lido.tipo,
               item_lido.efeito,
               item_lido.valor_base,
               item_lido.dado,
               item_lido.dano_base,
               item_lido.dado_dano);
    }

    fclose(itens);
}

int itens_carregar(struct objetos *itens, int capacidade, const char *arquivo)
{
    FILE *fp;
    char linha[500];
    int qtd = 0;

    if (itens == NULL || capacidade <= 0 || arquivo == NULL)
        return -1;

    fp = fopen(arquivo, "r");
    if (fp == NULL)
        return -1;

    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        struct objetos item;
        int campos;

        memset(&item, 0, sizeof(item));
        campos = sscanf(linha, "%29[^,],%d,%d,%d,%d,%d,%d",
                        item.nome,
                        &item.tipo,
                        &item.efeito,
                        &item.valor_base,
                        &item.dado,
                        &item.dano_base,
                        &item.dado_dano);

        if (campos < 5)
        {
            printf("%sLinha invalida ignorada em %s.%s\n",
                   COR_AMARELO, arquivo, COR_RESET);
            continue;
        }
        if (qtd >= capacidade)
        {
            printf("%sLimite de %d itens atingido; os demais foram ignorados.%s\n",
                   COR_AMARELO, capacidade, COR_RESET);
            break;
        }
        item.nome[strcspn(item.nome, "\r\n")] = '\0';
        itens[qtd++] = item;
    }

    if (ferror(fp))
    {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    return qtd;
}