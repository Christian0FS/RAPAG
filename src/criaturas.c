#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <errno.h>
#include "modelos.h"
#include "criaturas.h"
#include "personagem.h"
#include "monstros.h"
#include "magias.h"
#include "itens.h"
#include "efeitos.h"

#ifdef _WIN32
#include <windows.h>
#endif

/* Carrega todas as fichas de personagem, alocando a lista conforme necessario. */
static int personagens_carregar_completo(struct Personagem **personagens,
                                         int *quantidade);
/* Carrega todas as fichas de monstro, alocando a lista conforme necessario. */
static int monstros_carregar_completo(struct Monstro **monstros,
                                      int *quantidade);
/* Marca recursos ja atribuidos e impede sua reutilizacao conforme o tipo. */
static int criatura_recursos_reservados(int restringir_por_personagens,
                                        int magias_bloqueadas[],
                                        int itens_bloqueados[]);

/* Compara nomes sem diferenciar maiusculas de minusculas. */
static int criatura_nome_comparar(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0')
    {
        int letra_a = tolower((unsigned char)*a);
        int letra_b = tolower((unsigned char)*b);

        if (letra_a != letra_b)
            return letra_a - letra_b;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/* Mescla duas faixas de personagens ordenadas pelo nome. */
static void personagens_mesclar(struct Personagem personagens[],
                                struct Personagem auxiliar[], int inicio,
                                int meio, int fim)
{
    int esquerda = inicio;
    int direita = meio;
    int destino = inicio;
    int i;

    while (esquerda < meio && direita < fim)
    {
        if (criatura_nome_comparar(personagens[esquerda].nome,
                                   personagens[direita].nome) <= 0)
            auxiliar[destino++] = personagens[esquerda++];
        else
            auxiliar[destino++] = personagens[direita++];
    }
    while (esquerda < meio)
        auxiliar[destino++] = personagens[esquerda++];
    while (direita < fim)
        auxiliar[destino++] = personagens[direita++];
    for (i = inicio; i < fim; i++)
        personagens[i] = auxiliar[i];
}

/* Divide recursivamente as fichas para ordenar com merge sort. */
static void personagens_merge_sort_rec(struct Personagem personagens[],
                                       struct Personagem auxiliar[],
                                       int inicio, int fim)
{
    int meio;

    if (fim - inicio < 2)
        return;
    meio = inicio + (fim - inicio) / 2;
    personagens_merge_sort_rec(personagens, auxiliar, inicio, meio);
    personagens_merge_sort_rec(personagens, auxiliar, meio, fim);
    personagens_mesclar(personagens, auxiliar, inicio, meio, fim);
}

/* Prepara memoria auxiliar, ordena personagens e libera a memoria temporaria. */
static int personagens_merge_sort(struct Personagem personagens[], int qtd)
{
    struct Personagem *auxiliar;

    if (qtd < 2)
        return 1;
    auxiliar = malloc((size_t)qtd * sizeof(*auxiliar));
    if (auxiliar == NULL)
        return 0;
    personagens_merge_sort_rec(personagens, auxiliar, 0, qtd);
    free(auxiliar);
    return 1;
}

/* Mescla duas faixas de monstros ordenadas pelo nome. */
static void monstros_mesclar(struct Monstro monstros[],
                             struct Monstro auxiliar[], int inicio,
                             int meio, int fim)
{
    int esquerda = inicio;
    int direita = meio;
    int destino = inicio;
    int i;

    while (esquerda < meio && direita < fim)
    {
        if (criatura_nome_comparar(monstros[esquerda].nome,
                                   monstros[direita].nome) <= 0)
            auxiliar[destino++] = monstros[esquerda++];
        else
            auxiliar[destino++] = monstros[direita++];
    }
    while (esquerda < meio)
        auxiliar[destino++] = monstros[esquerda++];
    while (direita < fim)
        auxiliar[destino++] = monstros[direita++];
    for (i = inicio; i < fim; i++)
        monstros[i] = auxiliar[i];
}

/* Divide recursivamente as fichas para ordenar com merge sort. */
static void monstros_merge_sort_rec(struct Monstro monstros[],
                                    struct Monstro auxiliar[],
                                    int inicio, int fim)
{
    int meio;

    if (fim - inicio < 2)
        return;
    meio = inicio + (fim - inicio) / 2;
    monstros_merge_sort_rec(monstros, auxiliar, inicio, meio);
    monstros_merge_sort_rec(monstros, auxiliar, meio, fim);
    monstros_mesclar(monstros, auxiliar, inicio, meio, fim);
}

/* Prepara memoria auxiliar, ordena monstros e libera a memoria temporaria. */
static int monstros_merge_sort(struct Monstro monstros[], int qtd)
{
    struct Monstro *auxiliar;

    if (qtd < 2)
        return 1;
    auxiliar = malloc((size_t)qtd * sizeof(*auxiliar));
    if (auxiliar == NULL)
        return 0;
    monstros_merge_sort_rec(monstros, auxiliar, 0, qtd);
    free(auxiliar);
    return 1;
}

/* Le um inteiro em uma linha completa, valida o intervalo e limpa a tela. */
static int criatura_ler_int(const char *mensagem, int minimo, int maximo)
{
    char linha[100];
    int valor;
    char extra;

    for (;;)
    {
        printf("%s", mensagem);
        if (fgets(linha, sizeof(linha), stdin) == NULL)
            return minimo;
        if (sscanf(linha, "%d %c", &valor, &extra) == 1 &&
            valor >= minimo && valor <= maximo)
        {
            terminal_limpar();
            return valor;
        }
        printf("Opcao invalida (%d a %d).\n", minimo, maximo);
    }
}

/* Exibe o catalogo ordenado e valida a selecao de magias sem duplicatas. */
static int criatura_escolher_magias(int selecionadas[], int *quantidade,
                                    int limite_maximo,
                                    const int bloqueadas[])
{
    struct dados catalogo[MAX_MAGIAS_COMBATENTE] = {0};
    int indices[MAX_MAGIAS_COMBATENTE];
    int disponiveis_indices[MAX_MAGIAS_COMBATENTE];
    int disponiveis;
    int total_disponiveis = 0;
    int limite;
    int i;

    *quantidade = 0;
    disponiveis = magias_carregar(catalogo, MAX_MAGIAS_COMBATENTE,
                                  "storage/magias.txt");
    if (disponiveis < 0)
    {
        printf("Nao foi possivel carregar storage/magias.txt.\n");
        return 1;
    }
    if (disponiveis == 0)
    {
        printf("Nenhuma magia cadastrada.\n");
        return 1;
    }
    if (!magias_indices_ordenados(catalogo, disponiveis, indices))
    {
        printf("Nao foi possivel ordenar as magias.\n");
        return 0;
    }

    for (i = 0; i < disponiveis; i++)
    {
        int indice = indices[i];

        if (bloqueadas == NULL || !bloqueadas[indice])
            disponiveis_indices[total_disponiveis++] = indice;
    }
    if (total_disponiveis == 0)
    {
        printf("Nao ha magias disponiveis para esta ficha.\n");
        return 1;
    }

    printf("\nMagias disponiveis:\n");
    for (i = 0; i < total_disponiveis; i++)
        printf("[%d] %s - %s\n", i + 1,
               catalogo[disponiveis_indices[i]].nome,
               efeito_nome(catalogo[disponiveis_indices[i]].efeito));

    limite = total_disponiveis < limite_maximo
                 ? total_disponiveis
                 : limite_maximo;
    if (limite == 0)
        return 1;
    *quantidade = criatura_ler_int("Quantas magias deseja selecionar? ",
                                   0, limite);

    for (i = 0; i < *quantidade; i++)
    {
        int escolha;
        int j;
        int repetida;

        do
        {
            escolha = disponiveis_indices[
                criatura_ler_int("Numero da magia: ", 1,
                                 total_disponiveis) - 1];
            repetida = 0;
            for (j = 0; j < i; j++)
            {
                if (selecionadas[j] == escolha)
                    repetida = 1;
            }
            if (repetida)
                printf("Essa magia ja foi selecionada.\n");
        } while (repetida);
        selecionadas[i] = escolha;
    }
    return 1;
}

/* Exibe o catalogo ordenado e valida a selecao de itens sem duplicatas. */
static int criatura_escolher_itens(int selecionados[], int *quantidade,
                                   int limite_maximo,
                                   const int bloqueados[])
{
    struct objetos catalogo[MAX_ITENS_COMBATENTE] = {0};
    int indices[MAX_ITENS_COMBATENTE];
    int disponiveis_indices[MAX_ITENS_COMBATENTE];
    int disponiveis;
    int total_disponiveis = 0;
    int limite;
    int i;

    *quantidade = 0;
    if (limite_maximo <= 0)
    {
        printf("Limite total de recursos do personagem atingido; "
               "nenhum item pode ser adicionado.\n");
        return 1;
    }
    disponiveis = itens_carregar(catalogo, MAX_ITENS_COMBATENTE,
                                 "storage/itens.txt");
    if (disponiveis < 0)
    {
        printf("Nao foi possivel carregar storage/itens.txt.\n");
        return 1;
    }
    if (disponiveis == 0)
    {
        printf("Nenhum item cadastrado.\n");
        return 1;
    }
    if (!itens_indices_ordenados(catalogo, disponiveis, indices))
    {
        printf("Nao foi possivel ordenar os itens.\n");
        return 0;
    }

    for (i = 0; i < disponiveis; i++)
    {
        int indice = indices[i];

        if (bloqueados == NULL || !bloqueados[indice])
            disponiveis_indices[total_disponiveis++] = indice;
    }
    if (total_disponiveis == 0)
    {
        printf("Nao ha itens disponiveis para esta ficha.\n");
        return 1;
    }

    printf("\nItens disponiveis:\n");
    for (i = 0; i < total_disponiveis; i++)
        printf("[%d] %s - %s\n", i + 1,
               catalogo[disponiveis_indices[i]].nome,
               efeito_nome(item_efeito(&catalogo[disponiveis_indices[i]])));

    limite = total_disponiveis < limite_maximo
                 ? total_disponiveis
                 : limite_maximo;
    if (limite == 0)
        return 1;
    *quantidade = criatura_ler_int("Quantos itens deseja selecionar? ",
                                   0, limite);

    for (i = 0; i < *quantidade; i++)
    {
        int escolha;
        int j;
        int repetido;

        do
        {
            escolha = disponiveis_indices[
                criatura_ler_int("Numero do item: ", 1,
                                 total_disponiveis) - 1];
            repetido = 0;
            for (j = 0; j < i; j++)
            {
                if (selecionados[j] == escolha)
                    repetido = 1;
            }
            if (repetido)
                printf("Esse item ja foi selecionado.\n");
        } while (repetido);
        selecionados[i] = escolha;
    }
    return 1;
}

/* Escolhe magias e itens respeitando limites e reservas por tipo de ficha. */
static int criatura_escolher_recursos(int magias[], int *qtd_magias,
                                      int itens[], int *qtd_itens, int tipo)
{
    int magias_bloqueadas[MAX_MAGIAS_COMBATENTE] = {0};
    int itens_bloqueados[MAX_ITENS_COMBATENTE] = {0};
    int limite_magias;
    int limite_itens;

    *qtd_magias = 0;
    *qtd_itens = 0;
    if (!criatura_recursos_reservados(tipo == COMBATENTE_MONSTRO,
                                      magias_bloqueadas, itens_bloqueados))
    {
        printf("Nao foi possivel verificar a exclusividade dos recursos.\n");
        return 0;
    }
    if (tipo == COMBATENTE_MONSTRO)
        printf("Limite do monstro: ate 1 magia e 1 item. "
               "Recursos ja usados por outra ficha nao aparecem.\n");
    else
        printf("Limite do personagem: ate %d recursos no total. "
               "Recursos atribuidos a monstros nao aparecem.\n",
               MAX_RECURSOS_PERSONAGEM);
    limite_magias = tipo == COMBATENTE_MONSTRO
                        ? MAX_MAGIAS_MONSTRO
                        : MAX_RECURSOS_PERSONAGEM;
    limite_itens = tipo == COMBATENTE_MONSTRO
                       ? MAX_ITENS_MONSTRO
                       : MAX_RECURSOS_PERSONAGEM;
    if (!criatura_escolher_magias(magias, qtd_magias, limite_magias,
                                  magias_bloqueadas))
        return 0;
    if (tipo != COMBATENTE_MONSTRO)
        limite_itens -= *qtd_magias;
    return criatura_escolher_itens(itens, qtd_itens, limite_itens,
                                   itens_bloqueados);
}

/* Converte um token CSV em inteiro e confere seus limites. */
static int criatura_token_int(char *token, int minimo, int maximo, int *valor)
{
    char extra;

    return token != NULL &&
           sscanf(token, "%d %c", valor, &extra) == 1 &&
           *valor >= minimo && *valor <= maximo;
}

/* Escreve uma ficha CSV com os indices de magias e itens selecionados. */
static int criatura_registro_escrever(FILE *fp, const char *nome, int pv_max,
                                      int ataque,
                                      const int magias[], int qtd_magias,
                                      const int itens[], int qtd_itens)
{
    int i;
    int sucesso = 1;

    if (fprintf(fp, "%s,%d,%d", nome, pv_max, qtd_magias) < 0)
        sucesso = 0;
    for (i = 0; i < qtd_magias && sucesso; i++)
    {
        if (fprintf(fp, ",%d", magias[i]) < 0)
            sucesso = 0;
    }
    if (sucesso && fprintf(fp, ",%d", qtd_itens) < 0)
        sucesso = 0;
    for (i = 0; i < qtd_itens && sucesso; i++)
    {
        if (fprintf(fp, ",%d", itens[i]) < 0)
            sucesso = 0;
    }
    if (sucesso && fprintf(fp, ",%d", ataque) < 0)
        sucesso = 0;
    if (sucesso && fputc('\n', fp) == EOF)
        sucesso = 0;
    return sucesso;
}

/* Acrescenta uma ficha ao arquivo indicado sem substituir as fichas existentes. */
static int criatura_salvar(const char *arquivo, const char *nome, int pv_max,
                           int ataque,
                           const int magias[], int qtd_magias,
                           const int itens[], int qtd_itens)
{
    FILE *fp;
    int sucesso;

    fp = fopen(arquivo, "a");
    if (fp == NULL)
    {
        printf("Nao foi possivel abrir %s para salvar.\n", arquivo);
        return 0;
    }

    sucesso = criatura_registro_escrever(fp, nome, pv_max, ataque, magias,
                                         qtd_magias, itens, qtd_itens);
    if (fclose(fp) != 0)
        sucesso = 0;
    return sucesso;
}

/* Interpreta uma linha CSV e rejeita campos ausentes, extras ou fora do limite. */
static int criatura_ler_registro(char *linha, char nome[50], int *pv_max,
                                 int *ataque,
                                 int magias[], int *qtd_magias,
                                 int itens[], int *qtd_itens)
{
    char *token;
    int i;

    token = strtok(linha, ",\r\n");
    if (token == NULL || token[0] == '\0')
        return 0;
    snprintf(nome, 50, "%s", token);

    token = strtok(NULL, ",\r\n");
    if (!criatura_token_int(token, 1, 999999, pv_max))
        return 0;
    token = strtok(NULL, ",\r\n");
    if (!criatura_token_int(token, 0, MAX_MAGIAS_COMBATENTE, qtd_magias))
        return 0;
    for (i = 0; i < *qtd_magias; i++)
    {
        token = strtok(NULL, ",\r\n");
        if (!criatura_token_int(token, 0, MAX_MAGIAS_COMBATENTE - 1,
                                &magias[i]))
            return 0;
    }

    token = strtok(NULL, ",\r\n");
    if (!criatura_token_int(token, 0, MAX_ITENS_COMBATENTE, qtd_itens))
        return 0;
    for (i = 0; i < *qtd_itens; i++)
    {
        token = strtok(NULL, ",\r\n");
        if (!criatura_token_int(token, 0, MAX_ITENS_COMBATENTE - 1,
                                &itens[i]))
            return 0;
    }
    token = strtok(NULL, ",\r\n");
    *ataque = 1;
    if (token != NULL)
    {
        if (!criatura_token_int(token, 1, 10, ataque))
            return 0;
    }
    return strtok(NULL, ",\r\n") == NULL;
}

/* Carrega, valida e ordena as fichas de personagens do arquivo persistente. */
int personagens_carregar(struct Personagem personagens[], int capacidade)
{
    FILE *fp;
    char linha[2048];
    int quantidade = 0;

    if (personagens == NULL || capacidade <= 0)
        return -1;
    fp = fopen("storage/personagens.txt", "r");
    if (fp == NULL)
        return -1;

    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        struct Personagem personagem_lido = {0};
        if (!criatura_ler_registro(linha, personagem_lido.nome,
                                   &personagem_lido.pv_max,
                                   &personagem_lido.ataque,
                                   personagem_lido.magias,
                                   &personagem_lido.qtd_magias,
                                   personagem_lido.itens,
                                   &personagem_lido.qtd_itens))
        {
            printf("Linha invalida ignorada em storage/personagens.txt.\n");
            continue;
        }
        if (quantidade >= capacidade)
        {
            printf("Limite de %d personagens atingido.\n", capacidade);
            break;
        }
        personagem_lido.vivo = 1;
        personagens[quantidade++] = personagem_lido;
    }

    if (ferror(fp))
    {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    if (!personagens_merge_sort(personagens, quantidade))
    {
        printf("Nao foi possivel ordenar as fichas de personagens.\n");
        return -1;
    }
    return quantidade;
}

/* Carrega, valida e ordena as fichas de monstros do arquivo persistente. */
int monstros_carregar(struct Monstro monstros[], int capacidade)
{
    FILE *fp;
    char linha[2048];
    int quantidade = 0;

    if (monstros == NULL || capacidade <= 0)
        return -1;
    fp = fopen("storage/monstros.txt", "r");
    if (fp == NULL)
        return -1;

    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        struct Monstro monstro_lido = {0};
        if (!criatura_ler_registro(linha, monstro_lido.nome,
                                   &monstro_lido.pv_max,
                                   &monstro_lido.ataque,
                                   monstro_lido.magias,
                                   &monstro_lido.qtd_magias,
                                   monstro_lido.itens,
                                   &monstro_lido.qtd_itens))
        {
            printf("Linha invalida ignorada em storage/monstros.txt.\n");
            continue;
        }
        if (quantidade >= capacidade)
        {
            printf("Limite de %d monstros atingido.\n", capacidade);
            break;
        }
        monstro_lido.vivo = 1;
        monstros[quantidade++] = monstro_lido;
    }

    if (ferror(fp))
    {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    if (!monstros_merge_sort(monstros, quantidade))
    {
        printf("Nao foi possivel ordenar as fichas de monstros.\n");
        return -1;
    }
    return quantidade;
}

/* Carrega toda a lista de personagens dinamicamente para busca e atualizacao. */
static int personagens_carregar_completo(struct Personagem **personagens,
                                         int *quantidade)
{
    FILE *fp;
    char linha[2048];
    struct Personagem *lista = NULL;
    int qtd = 0;
    int capacidade = 0;

    *personagens = NULL;
    *quantidade = 0;
    errno = 0;
    fp = fopen("storage/personagens.txt", "r");
    if (fp == NULL)
        return -1;

    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        struct Personagem personagem_lido = {0};

        if (!criatura_ler_registro(linha, personagem_lido.nome,
                                   &personagem_lido.pv_max,
                                   &personagem_lido.ataque,
                                   personagem_lido.magias,
                                   &personagem_lido.qtd_magias,
                                   personagem_lido.itens,
                                   &personagem_lido.qtd_itens))
        {
            printf("Linha invalida em storage/personagens.txt; "
                   "nao foi possivel carregar todas as fichas.\n");
            fclose(fp);
            free(lista);
            return -1;
        }
        if (qtd == capacidade)
        {
            int nova_capacidade;
            struct Personagem *nova_lista;

            if (capacidade > INT_MAX / 2)
            {
                fclose(fp);
                free(lista);
                printf("Limite de fichas excedido.\n");
                return -1;
            }
            nova_capacidade = capacidade == 0 ? 16 : capacidade * 2;
            nova_lista = realloc(lista,
                                 (size_t)nova_capacidade * sizeof(*nova_lista));
            if (nova_lista == NULL)
            {
                fclose(fp);
                free(lista);
                printf("Nao foi possivel alocar memoria para as fichas.\n");
                return -1;
            }
            lista = nova_lista;
            capacidade = nova_capacidade;
        }
        personagem_lido.vivo = 1;
        lista[qtd++] = personagem_lido;
    }

    if (ferror(fp))
    {
        fclose(fp);
        free(lista);
        printf("Erro ao ler storage/personagens.txt.\n");
        return -1;
    }
    fclose(fp);
    if (!personagens_merge_sort(lista, qtd))
    {
        free(lista);
        printf("Nao foi possivel ordenar as fichas de personagens.\n");
        return -1;
    }
    *personagens = lista;
    *quantidade = qtd;
    return 1;
}

/* Carrega toda a lista de monstros dinamicamente para busca e atualizacao. */
static int monstros_carregar_completo(struct Monstro **monstros,
                                      int *quantidade)
{
    FILE *fp;
    char linha[2048];
    struct Monstro *lista = NULL;
    int qtd = 0;
    int capacidade = 0;

    *monstros = NULL;
    *quantidade = 0;
    errno = 0;
    fp = fopen("storage/monstros.txt", "r");
    if (fp == NULL)
        return -1;

    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        struct Monstro monstro_lido = {0};

        if (!criatura_ler_registro(linha, monstro_lido.nome,
                                   &monstro_lido.pv_max,
                                   &monstro_lido.ataque,
                                   monstro_lido.magias,
                                   &monstro_lido.qtd_magias,
                                   monstro_lido.itens,
                                   &monstro_lido.qtd_itens))
        {
            printf("Linha invalida em storage/monstros.txt; "
                   "nao foi possivel carregar todas as fichas.\n");
            fclose(fp);
            free(lista);
            return -1;
        }
        if (qtd == capacidade)
        {
            int nova_capacidade;
            struct Monstro *nova_lista;

            if (capacidade > INT_MAX / 2)
            {
                fclose(fp);
                free(lista);
                printf("Limite de fichas de monstros excedido.\n");
                return -1;
            }
            nova_capacidade = capacidade == 0 ? 16 : capacidade * 2;
            nova_lista = realloc(lista,
                                 (size_t)nova_capacidade * sizeof(*nova_lista));
            if (nova_lista == NULL)
            {
                fclose(fp);
                free(lista);
                printf("Nao foi possivel alocar memoria para os monstros.\n");
                return -1;
            }
            lista = nova_lista;
            capacidade = nova_capacidade;
        }
        monstro_lido.vivo = 1;
        lista[qtd++] = monstro_lido;
    }

    if (ferror(fp))
    {
        fclose(fp);
        free(lista);
        printf("Erro ao ler storage/monstros.txt.\n");
        return -1;
    }
    fclose(fp);
    if (!monstros_merge_sort(lista, qtd))
    {
        free(lista);
        printf("Nao foi possivel ordenar as fichas de monstros.\n");
        return -1;
    }
    *monstros = lista;
    *quantidade = qtd;
    return 1;
}

/* Reserva indices usados por monstros e, quando solicitado, por personagens. */
static int criatura_recursos_reservados(int restringir_por_personagens,
                                        int magias_bloqueadas[],
                                        int itens_bloqueados[])
{
    struct Personagem *personagens = NULL;
    struct Monstro *monstros = NULL;
    int qtd_personagens = 0;
    int qtd_monstros = 0;
    int carregou;
    int i;
    int j;

    memset(magias_bloqueadas, 0,
           MAX_MAGIAS_COMBATENTE * sizeof(*magias_bloqueadas));
    memset(itens_bloqueados, 0,
           MAX_ITENS_COMBATENTE * sizeof(*itens_bloqueados));

    carregou = monstros_carregar_completo(&monstros, &qtd_monstros);
    if (carregou < 0 && errno != ENOENT)
        return 0;
    for (i = 0; i < qtd_monstros; i++)
    {
        for (j = 0; j < monstros[i].qtd_magias; j++)
        {
            int indice = monstros[i].magias[j];

            if (indice >= 0 && indice < MAX_MAGIAS_COMBATENTE)
                magias_bloqueadas[indice] = 1;
        }
        for (j = 0; j < monstros[i].qtd_itens; j++)
        {
            int indice = monstros[i].itens[j];

            if (indice >= 0 && indice < MAX_ITENS_COMBATENTE)
                itens_bloqueados[indice] = 1;
        }
    }
    free(monstros);

    if (!restringir_por_personagens)
        return 1;

    carregou = personagens_carregar_completo(&personagens, &qtd_personagens);
    if (carregou < 0 && errno != ENOENT)
        return 0;
    for (i = 0; i < qtd_personagens; i++)
    {
        for (j = 0; j < personagens[i].qtd_magias; j++)
        {
            int indice = personagens[i].magias[j];

            if (indice >= 0 && indice < MAX_MAGIAS_COMBATENTE)
                magias_bloqueadas[indice] = 1;
        }
        for (j = 0; j < personagens[i].qtd_itens; j++)
        {
            int indice = personagens[i].itens[j];

            if (indice >= 0 && indice < MAX_ITENS_COMBATENTE)
                itens_bloqueados[indice] = 1;
        }
    }
    free(personagens);
    return 1;
}

/* Reescreve todas as fichas em temporario antes de substituir o arquivo original. */
static int personagens_salvar_todos(const struct Personagem personagens[],
                                    int quantidade)
{
    const char *temporario = "storage/personagens.tmp";
    FILE *fp = fopen(temporario, "w");
    int i;
    int sucesso = 1;

    if (fp == NULL)
    {
        printf("Nao foi possivel criar %s.\n", temporario);
        return 0;
    }
    for (i = 0; i < quantidade && sucesso; i++)
    {
        sucesso = criatura_registro_escrever(
            fp, personagens[i].nome, personagens[i].pv_max,
            personagens[i].ataque,
            personagens[i].magias, personagens[i].qtd_magias,
            personagens[i].itens, personagens[i].qtd_itens);
    }
    if (fclose(fp) != 0)
        sucesso = 0;
    if (!sucesso)
    {
        remove(temporario);
        printf("Falha ao gravar as fichas; o arquivo original foi mantido.\n");
        return 0;
    }

#ifdef _WIN32
    if (!MoveFileExA(temporario, "storage/personagens.txt",
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
#else
    if (rename(temporario, "storage/personagens.txt") != 0)
#endif
    {
        remove(temporario);
        printf("Nao foi possivel substituir storage/personagens.txt.\n");
        return 0;
    }
    return 1;
}

/* Reescreve todos os monstros em temporario antes de substituir o original. */
static int monstros_salvar_todos(const struct Monstro monstros[],
                                 int quantidade)
{
    const char *temporario = "storage/monstros.tmp";
    FILE *fp = fopen(temporario, "w");
    int i;
    int sucesso = 1;

    if (fp == NULL)
    {
        printf("Nao foi possivel criar %s.\n", temporario);
        return 0;
    }
    for (i = 0; i < quantidade && sucesso; i++)
    {
        sucesso = criatura_registro_escrever(
            fp, monstros[i].nome, monstros[i].pv_max,
            monstros[i].ataque,
            monstros[i].magias, monstros[i].qtd_magias,
            monstros[i].itens, monstros[i].qtd_itens);
    }
    if (fclose(fp) != 0)
        sucesso = 0;
    if (!sucesso)
    {
        remove(temporario);
        printf("Falha ao gravar os monstros; o arquivo original foi mantido.\n");
        return 0;
    }

#ifdef _WIN32
    if (!MoveFileExA(temporario, "storage/monstros.txt",
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
#else
    if (rename(temporario, "storage/monstros.txt") != 0)
#endif
    {
        remove(temporario);
        printf("Nao foi possivel substituir storage/monstros.txt.\n");
        return 0;
    }
    return 1;
}

/* Busca um nome em fichas previamente ordenadas e retorna sua posicao ou -1. */
static int personagens_buscar_binaria(const struct Personagem personagens[],
                                      int quantidade, const char *nome)
{
    int inicio = 0;
    int fim = quantidade - 1;

    while (inicio <= fim)
    {
        int meio = inicio + (fim - inicio) / 2;
        int comparacao = criatura_nome_comparar(personagens[meio].nome, nome);

        if (comparacao == 0)
            return meio;
        if (comparacao < 0)
            inicio = meio + 1;
        else
            fim = meio - 1;
    }
    return -1;
}

/* Busca um nome em monstros previamente ordenados e retorna posicao ou -1. */
static int monstros_buscar_binaria(const struct Monstro monstros[],
                                   int quantidade, const char *nome)
{
    int inicio = 0;
    int fim = quantidade - 1;

    while (inicio <= fim)
    {
        int meio = inicio + (fim - inicio) / 2;
        int comparacao = criatura_nome_comparar(monstros[meio].nome, nome);

        if (comparacao == 0)
            return meio;
        if (comparacao < 0)
            inicio = meio + 1;
        else
            fim = meio - 1;
    }
    return -1;
}

/* Le um nome completo, rejeita entradas vazias e drena nomes longos. */
static int criatura_ler_nome_busca(const char *tipo, char nome[50])
{
    for (;;)
    {
        size_t tamanho;

        printf("Nome exato do %s: ", tipo);
        if (fgets(nome, 50, stdin) == NULL)
            return 0;
        tamanho = strcspn(nome, "\r\n");
        if (tamanho == 49)
        {
            int caractere = getchar();

            if (caractere != '\n' && caractere != EOF)
            {
                while ((caractere = getchar()) != '\n' && caractere != EOF)
                {
                }
                printf("Nome muito longo; use ate 49 caracteres.\n");
                continue;
            }
        }
        nome[tamanho] = '\0';
        if (tamanho > 0)
        {
            terminal_limpar();
            return 1;
        }
        printf("O nome nao pode ficar vazio.\n");
    }
}

/* Atribui uma magia disponivel a ficha, validando limite e exclusividade. */
static int criatura_adicionar_magia(int magias[], int *qtd_magias,
                                    int qtd_itens, int tipo)
{
    struct dados catalogo[MAX_MAGIAS_COMBATENTE] = {0};
    int indices[MAX_MAGIAS_COMBATENTE];
    int disponiveis_indices[MAX_MAGIAS_COMBATENTE];
    int magias_bloqueadas[MAX_MAGIAS_COMBATENTE];
    int itens_bloqueados[MAX_ITENS_COMBATENTE];
    int quantidade;
    int total_disponiveis = 0;
    int escolha;
    int indice;
    int i;

    if (tipo == COMBATENTE_MONSTRO &&
        *qtd_magias >= MAX_MAGIAS_MONSTRO)
    {
        printf("O monstro ja possui uma magia.\n");
        return 0;
    }
    if (tipo == COMBATENTE_JOGADOR &&
        *qtd_magias + qtd_itens >= MAX_RECURSOS_PERSONAGEM)
    {
        printf("O personagem ja atingiu o limite total de recursos (%d).\n",
               MAX_RECURSOS_PERSONAGEM);
        return 0;
    }
    if (!criatura_recursos_reservados(tipo == COMBATENTE_MONSTRO,
                                      magias_bloqueadas,
                                      itens_bloqueados))
    {
        printf("Nao foi possivel verificar a exclusividade dos recursos.\n");
        return 0;
    }
    quantidade = magias_carregar(catalogo, MAX_MAGIAS_COMBATENTE,
                                 "storage/magias.txt");
    if (quantidade < 0)
    {
        printf("Nao foi possivel carregar storage/magias.txt.\n");
        return 0;
    }
    if (quantidade == 0)
    {
        printf("Nenhuma magia cadastrada.\n");
        return 0;
    }
    if (!magias_indices_ordenados(catalogo, quantidade, indices))
    {
        printf("Nao foi possivel ordenar as magias.\n");
        return 0;
    }
    for (i = 0; i < quantidade; i++)
    {
        int candidato = indices[i];

        if (!magias_bloqueadas[candidato])
            disponiveis_indices[total_disponiveis++] = candidato;
    }
    if (total_disponiveis == 0)
    {
        printf("Todas as magias disponiveis estao reservadas por monstros.\n");
        return 0;
    }
    printf("\nMagias disponiveis:\n");
    for (i = 0; i < total_disponiveis; i++)
        printf("[%d] %s - %s\n", i + 1,
               catalogo[disponiveis_indices[i]].nome,
               efeito_nome(catalogo[disponiveis_indices[i]].efeito));
    escolha = criatura_ler_int("Escolha a magia > ",
                               1, total_disponiveis) - 1;
    indice = disponiveis_indices[escolha];
    for (i = 0; i < *qtd_magias; i++)
    {
        if (magias[i] == indice)
        {
            printf("Essa magia ja esta atribuida a ficha.\n");
            return 0;
        }
    }
    magias[(*qtd_magias)++] = indice;
    return 1;
}

/* Atribui um item disponivel a ficha, validando limite e exclusividade. */
static int criatura_adicionar_item(int itens[], int *qtd_itens,
                                   int qtd_magias, int tipo)
{
    struct objetos catalogo[MAX_ITENS_COMBATENTE] = {0};
    int indices[MAX_ITENS_COMBATENTE];
    int disponiveis_indices[MAX_ITENS_COMBATENTE];
    int magias_bloqueadas[MAX_MAGIAS_COMBATENTE];
    int itens_bloqueados[MAX_ITENS_COMBATENTE];
    int quantidade;
    int total_disponiveis = 0;
    int escolha;
    int indice;
    int i;

    if (tipo == COMBATENTE_MONSTRO && *qtd_itens >= MAX_ITENS_MONSTRO)
    {
        printf("O monstro ja possui um item.\n");
        return 0;
    }
    if (tipo == COMBATENTE_JOGADOR &&
        qtd_magias + *qtd_itens >= MAX_RECURSOS_PERSONAGEM)
    {
        printf("O personagem ja atingiu o limite total de recursos (%d).\n",
               MAX_RECURSOS_PERSONAGEM);
        return 0;
    }
    if (!criatura_recursos_reservados(tipo == COMBATENTE_MONSTRO,
                                      magias_bloqueadas,
                                      itens_bloqueados))
    {
        printf("Nao foi possivel verificar a exclusividade dos recursos.\n");
        return 0;
    }
    quantidade = itens_carregar(catalogo, MAX_ITENS_COMBATENTE,
                                "storage/itens.txt");
    if (quantidade < 0)
    {
        printf("Nao foi possivel carregar storage/itens.txt.\n");
        return 0;
    }
    if (quantidade == 0)
    {
        printf("Nenhum item cadastrado.\n");
        return 0;
    }
    if (!itens_indices_ordenados(catalogo, quantidade, indices))
    {
        printf("Nao foi possivel ordenar os itens.\n");
        return 0;
    }
    for (i = 0; i < quantidade; i++)
    {
        int candidato = indices[i];

        if (!itens_bloqueados[candidato])
            disponiveis_indices[total_disponiveis++] = candidato;
    }
    if (total_disponiveis == 0)
    {
        printf("Todos os itens disponiveis estao reservados por monstros.\n");
        return 0;
    }
    printf("\nItens disponiveis:\n");
    for (i = 0; i < total_disponiveis; i++)
        printf("[%d] %s - %s\n", i + 1,
               catalogo[disponiveis_indices[i]].nome,
               efeito_nome(item_efeito(&catalogo[disponiveis_indices[i]])));
    escolha = criatura_ler_int("Escolha o item > ",
                               1, total_disponiveis) - 1;
    indice = disponiveis_indices[escolha];
    for (i = 0; i < *qtd_itens; i++)
    {
        if (itens[i] == indice)
        {
            printf("Esse item ja esta atribuido a ficha.\n");
            return 0;
        }
    }
    itens[(*qtd_itens)++] = indice;
    return 1;
}

/* Localiza personagem por busca binaria, altera recursos e salva as fichas. */
static void personagem_atribuir_recursos(void)
{
    struct Personagem *personagens;
    int quantidade;
    int encontrado;
    int inicio;
    int fim;
    int selecionado;
    char nome[50];

    if (personagens_carregar_completo(&personagens, &quantidade) < 0)
        return;
    if (quantidade == 0)
    {
        printf("Nenhum personagem cadastrado.\n");
        free(personagens);
        return;
    }
    if (!criatura_ler_nome_busca("personagem", nome))
    {
        free(personagens);
        return;
    }
    encontrado = personagens_buscar_binaria(personagens, quantidade, nome);
    if (encontrado < 0)
    {
        printf("Personagem nao encontrado.\n");
        free(personagens);
        return;
    }

    inicio = encontrado;
    fim = encontrado + 1;
    while (inicio > 0 &&
           criatura_nome_comparar(personagens[inicio - 1].nome, nome) == 0)
        inicio--;
    while (fim < quantidade &&
           criatura_nome_comparar(personagens[fim].nome, nome) == 0)
        fim++;
    selecionado = encontrado;
    if (fim - inicio > 1)
    {
        int i;
        int escolha;

        printf("Ha mais de uma ficha com esse nome:\n");
        for (i = inicio; i < fim; i++)
            printf("[%d] %s - %d PV\n", i - inicio + 1,
                   personagens[i].nome, personagens[i].pv_max);
        escolha = criatura_ler_int("Escolha a ficha > ", 1, fim - inicio) - 1;
        selecionado = inicio + escolha;
    }

    for (;;)
    {
        int opcao;
        int alterou = 0;
        struct Personagem *personagem = &personagens[selecionado];

        printf("\nAtribuir recursos: %s (%d/%d)\n", personagem->nome,
               personagem->qtd_magias + personagem->qtd_itens,
               MAX_RECURSOS_PERSONAGEM);
        printf("[1] Atribuir magia\n");
        printf("[2] Atribuir item\n");
        printf("[3] Voltar\n");
        opcao = criatura_ler_int("Opcao > ", 1, 3);
        if (opcao == 3)
            break;
        if (opcao == 1)
            alterou = criatura_adicionar_magia(
                personagem->magias, &personagem->qtd_magias,
                personagem->qtd_itens, COMBATENTE_JOGADOR);
        else
            alterou = criatura_adicionar_item(
                personagem->itens, &personagem->qtd_itens,
                personagem->qtd_magias, COMBATENTE_JOGADOR);
        if (alterou)
        {
            if (personagens_salvar_todos(personagens, quantidade))
                printf("Recurso atribuido e ficha atualizada.\n");
            else if (opcao == 1)
                personagem->qtd_magias--;
            else
                personagem->qtd_itens--;
        }
    }
    free(personagens);
}

/* Localiza monstro por busca binaria, altera recursos e salva as fichas. */
static void monstro_atribuir_recursos(void)
{
    struct Monstro *monstros;
    int quantidade;
    int encontrado;
    int inicio;
    int fim;
    int selecionado;
    char nome[50];

    if (monstros_carregar_completo(&monstros, &quantidade) < 0)
        return;
    if (quantidade == 0)
    {
        printf("Nenhum monstro cadastrado.\n");
        free(monstros);
        return;
    }
    if (!criatura_ler_nome_busca("monstro", nome))
    {
        free(monstros);
        return;
    }
    encontrado = monstros_buscar_binaria(monstros, quantidade, nome);
    if (encontrado < 0)
    {
        printf("Monstro nao encontrado.\n");
        free(monstros);
        return;
    }

    inicio = encontrado;
    fim = encontrado + 1;
    while (inicio > 0 &&
           criatura_nome_comparar(monstros[inicio - 1].nome, nome) == 0)
        inicio--;
    while (fim < quantidade &&
           criatura_nome_comparar(monstros[fim].nome, nome) == 0)
        fim++;
    selecionado = encontrado;
    if (fim - inicio > 1)
    {
        int i;
        int escolha;

        printf("Ha mais de uma ficha com esse nome:\n");
        for (i = inicio; i < fim; i++)
            printf("[%d] %s - %d PV\n", i - inicio + 1,
                   monstros[i].nome, monstros[i].pv_max);
        escolha = criatura_ler_int("Escolha a ficha > ", 1,
                                   fim - inicio) - 1;
        selecionado = inicio + escolha;
    }

    for (;;)
    {
        int opcao;
        int alterou = 0;
        struct Monstro *monstro = &monstros[selecionado];

        printf("\nAtribuir recursos: %s (%d/%d magia, %d/%d item)\n",
               monstro->nome, monstro->qtd_magias, MAX_MAGIAS_MONSTRO,
               monstro->qtd_itens, MAX_ITENS_MONSTRO);
        printf("[1] Atribuir magia\n");
        printf("[2] Atribuir item\n");
        printf("[3] Voltar\n");
        opcao = criatura_ler_int("Opcao > ", 1, 3);
        if (opcao == 3)
            break;
        if (opcao == 1)
            alterou = criatura_adicionar_magia(
                monstro->magias, &monstro->qtd_magias,
                monstro->qtd_itens, COMBATENTE_MONSTRO);
        else
            alterou = criatura_adicionar_item(
                monstro->itens, &monstro->qtd_itens,
                monstro->qtd_magias, COMBATENTE_MONSTRO);
        if (alterou)
        {
            if (monstros_salvar_todos(monstros, quantidade))
                printf("Recurso atribuido e ficha atualizada.\n");
            else if (opcao == 1)
                monstro->qtd_magias--;
            else
                monstro->qtd_itens--;
        }
    }
    free(monstros);
}

/* Direciona a atribuicao para personagem ou monstro conforme a escolha. */
void criatura_atribuir_recursos(void)
{
    int opcao;

    printf("\nAtribuir recursos a uma ficha\n");
    printf("[1] Personagem\n");
    printf("[2] Monstro\n");
    printf("[3] Voltar\n");
    opcao = criatura_ler_int("Opcao > ", 1, 3);
    if (opcao == 1)
        personagem_atribuir_recursos();
    else if (opcao == 2)
        monstro_atribuir_recursos();
}

/* Exibe nomes de recursos associados e sinaliza indices ausentes no catalogo. */
static void criatura_mostrar_recursos(const int magias[], int qtd_magias,
                                      const int itens[], int qtd_itens,
                                      const struct dados catalogo_magias[],
                                      int quantidade_magias,
                                      const struct objetos catalogo_itens[],
                                      int quantidade_itens)
{
    int i;

    printf("  Magias: ");
    if (qtd_magias == 0)
        printf("nenhuma");
    for (i = 0; i < qtd_magias; i++)
    {
        int indice = magias[i];

        if (indice >= 0 && indice < quantidade_magias)
            printf("%s%s", i == 0 ? "" : ", ", catalogo_magias[indice].nome);
        else
            printf("%s[indice de magia %d indisponivel]",
                   i == 0 ? "" : ", ", indice);
    }
    printf("\n  Itens: ");
    if (qtd_itens == 0)
        printf("nenhum");
    for (i = 0; i < qtd_itens; i++)
    {
        int indice = itens[i];

        if (indice >= 0 && indice < quantidade_itens)
            printf("%s%s", i == 0 ? "" : ", ", catalogo_itens[indice].nome);
        else
            printf("%s[indice de item %d indisponivel]",
                   i == 0 ? "" : ", ", indice);
    }
    printf("\n");
}

/* Lista personagens e monstros com PV, estado e recursos cadastrados. */
void criaturas_mostrar_informacoes(void)
{
    struct Personagem *personagens = NULL;
    struct Monstro *monstros = NULL;
    struct dados catalogo_magias[MAX_MAGIAS_COMBATENTE] = {0};
    struct objetos catalogo_itens[MAX_ITENS_COMBATENTE] = {0};
    int qtd_personagens = 0;
    int qtd_monstros = 0;
    int quantidade_magias;
    int quantidade_itens;
    int carregou_personagens;
    int carregou_monstros;
    int i;

    quantidade_magias = magias_carregar(catalogo_magias,
                                         MAX_MAGIAS_COMBATENTE,
                                         "storage/magias.txt");
    if (quantidade_magias < 0)
    {
        printf("Nao foi possivel carregar storage/magias.txt.\n");
        quantidade_magias = 0;
    }
    quantidade_itens = itens_carregar(catalogo_itens,
                                       MAX_ITENS_COMBATENTE,
                                       "storage/itens.txt");
    if (quantidade_itens < 0)
    {
        printf("Nao foi possivel carregar storage/itens.txt.\n");
        quantidade_itens = 0;
    }

    carregou_personagens =
        personagens_carregar_completo(&personagens, &qtd_personagens);
    carregou_monstros = monstros_carregar_completo(&monstros, &qtd_monstros);

    printf("\n=== Informacoes das fichas ===\n");
    printf("\nPersonagens:\n");
    if (carregou_personagens < 0)
        printf("Nao foi possivel carregar storage/personagens.txt.\n");
    else if (qtd_personagens == 0)
        printf("Nenhum personagem cadastrado.\n");
    else
    {
        for (i = 0; i < qtd_personagens; i++)
        {
            printf("\n%s - PV maximo: %d - Status: %s\n",
                   personagens[i].nome, personagens[i].pv_max,
                   personagens[i].vivo ? "Vivo" : "Morto");
            printf("  Ataque: %d\n", personagens[i].ataque);
            criatura_mostrar_recursos(
                personagens[i].magias, personagens[i].qtd_magias,
                personagens[i].itens, personagens[i].qtd_itens,
                catalogo_magias, quantidade_magias,
                catalogo_itens, quantidade_itens);
        }
    }

    printf("\nMonstros:\n");
    if (carregou_monstros < 0)
        printf("Nao foi possivel carregar storage/monstros.txt.\n");
    else if (qtd_monstros == 0)
        printf("Nenhum monstro cadastrado.\n");
    else
    {
        for (i = 0; i < qtd_monstros; i++)
        {
            printf("\n%s - PV maximo: %d - Status: %s\n",
                   monstros[i].nome, monstros[i].pv_max,
                   monstros[i].vivo ? "Vivo" : "Morto");
            printf("  Ataque: %d\n", monstros[i].ataque);
            criatura_mostrar_recursos(
                monstros[i].magias, monstros[i].qtd_magias,
                monstros[i].itens, monstros[i].qtd_itens,
                catalogo_magias, quantidade_magias,
                catalogo_itens, quantidade_itens);
        }
    }

    free(personagens);
    free(monstros);
}

/* Le os dados de um personagem, seleciona recursos e persiste sua ficha. */
struct Personagem personagem(void)
{
    struct Personagem p = {0};
    int i;

    printf("Nome do personagem: ");
    if (fgets(p.nome, sizeof(p.nome), stdin) == NULL)
        return p;
    p.nome[strcspn(p.nome, "\r\n")] = '\0';
    for (i = 0; p.nome[i] != '\0'; i++)
    {
        if (p.nome[i] == ',')
            p.nome[i] = ' ';
    }
    p.pv_max = criatura_ler_int("PV maximo: ", 1, 999999);
    p.ataque = criatura_ler_int("Ataque (1-10): ", 1, 10);
    p.vivo = 1;
    if (!criatura_escolher_recursos(p.magias, &p.qtd_magias,
                                    p.itens, &p.qtd_itens,
                                    COMBATENTE_JOGADOR))
        return p;

    printf("\nNome: %s\n", p.nome);
    printf("PV maximo: %d\n", p.pv_max);
    printf("Ataque: %d\n", p.ataque);
    printf("Status: %s\n", p.vivo ? "Vivo" : "Morto");
    printf("Magias selecionadas: %d | Itens selecionados: %d\n",
           p.qtd_magias, p.qtd_itens);

    if (criatura_salvar("storage/personagens.txt", p.nome, p.pv_max,
                        p.ataque,
                        p.magias, p.qtd_magias, p.itens, p.qtd_itens))
        printf("Ficha salva em storage/personagens.txt\n");
    else
        printf("Nao foi possivel salvar a ficha do personagem.\n");
    return p;
}

/* Le os dados de um monstro, seleciona recursos e persiste sua ficha. */
struct Monstro monstro(void)
{
    struct Monstro m = {0};
    int i;

    printf("Nome do monstro: ");
    if (fgets(m.nome, sizeof(m.nome), stdin) == NULL)
        return m;
    m.nome[strcspn(m.nome, "\r\n")] = '\0';
    for (i = 0; m.nome[i] != '\0'; i++)
    {
        if (m.nome[i] == ',')
            m.nome[i] = ' ';
    }
    m.pv_max = criatura_ler_int("PV maximo: ", 1, 999999);
    m.ataque = criatura_ler_int("Ataque (1-10): ", 1, 10);
    m.vivo = 1;
    if (!criatura_escolher_recursos(m.magias, &m.qtd_magias,
                                    m.itens, &m.qtd_itens,
                                    COMBATENTE_MONSTRO))
        return m;

    printf("\nNome: %s\n", m.nome);
    printf("PV maximo: %d\n", m.pv_max);
    printf("Ataque: %d\n", m.ataque);
    printf("Status: %s\n", m.vivo ? "Vivo" : "Morto");
    printf("Magias selecionadas: %d | Itens selecionados: %d\n",
           m.qtd_magias, m.qtd_itens);
    if (criatura_salvar("storage/monstros.txt", m.nome, m.pv_max,
                        m.ataque,
                        m.magias, m.qtd_magias, m.itens, m.qtd_itens))
        printf("Ficha salva em storage/monstros.txt\n");
    else
        printf("Nao foi possivel salvar a ficha do monstro.\n");
    return m;
}
