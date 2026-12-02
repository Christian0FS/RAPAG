#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/modelos.h"
#include "../include/magias.h"

/* Compara nomes e desempata por indice para manter a ordenacao deterministica. */
static int magias_indice_precede(const struct dados magias[], int a, int b)
{
    int comparacao = strcmp(magias[a].nome, magias[b].nome);

    return comparacao < 0 || (comparacao == 0 && a < b);
}

/* Mescla duas faixas de indices ordenadas pelo nome da magia. */
static void magias_indices_mesclar(const struct dados magias[], int indices[],
                                   int auxiliar[], int inicio, int meio,
                                   int fim)
{
    int esquerda = inicio;
    int direita = meio;
    int destino = inicio;
    int i;

    while (esquerda < meio && direita < fim)
    {
        if (magias_indice_precede(magias, indices[esquerda],
                                  indices[direita]))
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
static void magias_indices_merge_sort(const struct dados magias[],
                                      int indices[], int auxiliar[],
                                      int inicio, int fim)
{
    int meio;

    if (fim - inicio < 2)
        return;
    meio = inicio + (fim - inicio) / 2;
    magias_indices_merge_sort(magias, indices, auxiliar, inicio, meio);
    magias_indices_merge_sort(magias, indices, auxiliar, meio, fim);
    magias_indices_mesclar(magias, indices, auxiliar, inicio, meio, fim);
}

/* Ordena indices sem mover magias e sem alterar os indices persistidos nas fichas. */
int magias_indices_ordenados(const struct dados magias[], int quantidade,
                             int indices[])
{
    int auxiliar[MAX_MAGIAS_COMBATENTE];
    int i;

    if (magias == NULL || indices == NULL || quantidade < 0 ||
        quantidade > MAX_MAGIAS_COMBATENTE)
        return 0;
    for (i = 0; i < quantidade; i++)
        indices[i] = i;
    magias_indices_merge_sort(magias, indices, auxiliar, 0, quantidade);
    return 1;
}

/* Acrescenta as definicoes recebidas ao fim do catalogo CSV de magias. */
void Cr_magia(int qtd, struct dados *magics)
{

    FILE *magias = fopen("storage/magias.txt", "a");

    if (magias == NULL)
    {
        printf("Erro ao Abrir arquivo\n");
        exit(1);
    }

    int i;

    for (i = 0; i < qtd; i++)
    {
        fprintf(magias, "%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                magics[i].nome,
                magics[i].tipo,
                magics[i].circulo,
                magics[i].conjuracao,
                magics[i].alvo,
                magics[i].efeito,
                magics[i].valor_base,
                magics[i].dado,
                magics[i].dano_base,
                magics[i].dado_dano,
                magics[i].qtd_dados);
    }
    fclose(magias);
}

/* Le o catalogo e imprime seus campos, ignorando registros incompletos. */
void Re_magia()
{

    FILE *magia = fopen("storage/magias.txt", "r");

    if (magia == NULL)
    {
        printf("Erro ao abrir o arquivo");
        exit(1);
    }

    char linha[500];
    while (fgets(linha, sizeof(linha), magia) != NULL)
    {
        struct dados magia_lida;
        int campos;

        magia_lida.dano_base = 0;
        magia_lida.dado_dano = 0;
        magia_lida.qtd_dados = 0;
        campos = sscanf(linha, "%29[^,],%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
                        magia_lida.nome,
                        &magia_lida.tipo,
                        &magia_lida.circulo,
                        &magia_lida.conjuracao,
                        &magia_lida.alvo,
                        &magia_lida.efeito,
                        &magia_lida.valor_base,
                        &magia_lida.dado,
                        &magia_lida.dano_base,
                        &magia_lida.dado_dano,
                        &magia_lida.qtd_dados);

        if (campos < 8)
        {
            printf("%sLinha invalida em magias.txt.%s\n", COR_VERMELHO, COR_RESET);
            continue;
        }
        printf("%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
               magia_lida.nome,
               magia_lida.tipo,
               magia_lida.circulo,
               magia_lida.conjuracao,
               magia_lida.alvo,
               magia_lida.efeito,
               magia_lida.valor_base,
               magia_lida.dado,
               magia_lida.dano_base,
               magia_lida.dado_dano,
               magia_lida.qtd_dados);
    }

    fclose(magia);
}

/* Carrega magias de um arquivo CSV e retorna a quantidade ou -1 em erro. */
int magias_carregar(struct dados *magias, int capacidade, const char *arquivo)
{
    FILE *fp;
    char linha[500];
    int qtd = 0;

    if (magias == NULL || capacidade <= 0 || arquivo == NULL)
        return -1;

    fp = fopen(arquivo, "r");
    if (fp == NULL)
        return -1;

    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        struct dados magia;
        int campos;

        memset(&magia, 0, sizeof(magia));
        campos = sscanf(linha, "%29[^,],%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
                        magia.nome,
                        &magia.tipo,
                        &magia.circulo,
                        &magia.conjuracao,
                        &magia.alvo,
                        &magia.efeito,
                        &magia.valor_base,
                        &magia.dado,
                        &magia.dano_base,
                        &magia.dado_dano,
                        &magia.qtd_dados);

        if (campos < 8)
        {
            printf("%sLinha invalida ignorada em %s.%s\n",
                   COR_AMARELO, arquivo, COR_RESET);
            continue;
        }
        if (qtd >= capacidade)
        {
            printf("%sLimite de %d magias atingido; as demais foram ignoradas.%s\n",
                   COR_AMARELO, capacidade, COR_RESET);
            break;
        }
        magia.nome[strcspn(magia.nome, "\r\n")] = '\0';
        magias[qtd++] = magia;
    }

    if (ferror(fp))
    {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    return qtd;
}