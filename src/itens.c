#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/modelos.h"
#include "../include/itens.h"

/* Compara nomes e usa o indice original para desempatar de forma estavel. */
static int itens_indice_precede(const struct objetos itens[], int a, int b)
{
    int comparacao = strcmp(itens[a].nome, itens[b].nome);

    return comparacao < 0 || (comparacao == 0 && a < b);
}

/* Mescla duas faixas de indices ja ordenadas pelo nome do item. */
static void itens_indices_mesclar(const struct objetos itens[], int indices[],
                                  int auxiliar[], int inicio, int meio,
                                  int fim)
{
    int esquerda = inicio;
    int direita = meio;
    int destino = inicio;
    int i;

    while (esquerda < meio && direita < fim)
    {
        if (itens_indice_precede(itens, indices[esquerda], indices[direita]))
            auxiliar[destino++] = indices[esquerda++];
        else
            auxiliar[destino++] = indices[direita++];
    }
    while (esquerda < meio)
        auxiliar[destino++] = indices[esquerda++];
    while (direita < fim)
        auxiliar[destino++] = indices[direita++];
    for (i = inicio; i < fim; i++)
        indices[i] = auxiliar[i];
}

/* Ordena recursivamente uma faixa de indices usando merge sort. */
static void itens_indices_merge_sort(const struct objetos itens[],
                                     int indices[], int auxiliar[],
                                     int inicio, int fim)
{
    int meio;

    if (fim - inicio < 2)
        return;
    meio = inicio + (fim - inicio) / 2;
    itens_indices_merge_sort(itens, indices, auxiliar, inicio, meio);
    itens_indices_merge_sort(itens, indices, auxiliar, meio, fim);
    itens_indices_mesclar(itens, indices, auxiliar, inicio, meio, fim);
}

/* Produz indices ordenados sem mover os itens nem invalidar referencias salvas. */
int itens_indices_ordenados(const struct objetos itens[], int quantidade,
                            int indices[])
{
    int auxiliar[MAX_ITENS_COMBATENTE];
    int i;

    if (itens == NULL || indices == NULL || quantidade < 0 ||
        quantidade > MAX_ITENS_COMBATENTE)
        return 0;
    for (i = 0; i < quantidade; i++)
        indices[i] = i;
    itens_indices_merge_sort(itens, indices, auxiliar, 0, quantidade);
    return 1;
}

/* Acrescenta as definicoes recebidas ao fim do catalogo CSV de itens. */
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

        fprintf(itens, "%s,%d,%d,%d,%d,%d,%d,%d,%d\n",
                iten[i].nome,
                iten[i].tipo,
                iten[i].efeito,
                iten[i].valor_base,
                iten[i].dado,
                iten[i].dano_base,
                iten[i].dado_dano,
                iten[i].qtd_dados,
                iten[i].lendaria);
    }

    fclose(itens);
}

/* Le o catalogo e imprime seus campos, ignorando linhas malformadas. */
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
        item_lido.qtd_dados = 0;
        item_lido.lendaria = 0;
        campos = sscanf(linha, "%29[^,],%d,%d,%d,%d,%d,%d,%d,%d",
                        item_lido.nome,
                        &item_lido.tipo,
                        &item_lido.efeito,
                        &item_lido.valor_base,
                        &item_lido.dado,
                        &item_lido.dano_base,
                        &item_lido.dado_dano,
                        &item_lido.qtd_dados,
                        &item_lido.lendaria);

        if (campos < 5)
        {
            printf("%sLinha invalida em itens.txt.%s\n", COR_VERMELHO, COR_RESET);
            continue;
        }
        printf("%s,%d,%d,%d,%d,%d,%d,%d,%d\n",
               item_lido.nome,
               item_lido.tipo,
               item_lido.efeito,
               item_lido.valor_base,
               item_lido.dado,
               item_lido.dano_base,
               item_lido.dado_dano,
               item_lido.qtd_dados,
               item_lido.lendaria);
    }

    fclose(itens);
}

/* Carrega itens de um arquivo CSV e retorna a quantidade ou -1 em erro. */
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
        campos = sscanf(linha, "%29[^,],%d,%d,%d,%d,%d,%d,%d,%d",
                        item.nome,
                        &item.tipo,
                        &item.efeito,
                        &item.valor_base,
                        &item.dado,
                        &item.dano_base,
                        &item.dado_dano,
                        &item.qtd_dados,
                        &item.lendaria);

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