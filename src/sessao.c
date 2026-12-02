#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include "sessao.h"

#ifdef _WIN32
#include <windows.h>
#endif

/* Arquivo persistente com codigo e estado de cada partida. */
#define ARQUIVO_SESSOES "storage/sessoes.txt"
/* Arquivo temporario usado para substituir o registro de sessoes com seguranca. */
#define ARQUIVO_SESSOES_TEMP "storage/sessoes.tmp"

/* Representa o codigo unico da partida e seu estado persistido. */
struct RegistroSessao
{
    int codigo; /* Identificador escolhido para a partida. */
    int status; /* SESSAO_EM_ANDAMENTO ou SESSAO_FINALIZADA. */
};

/* Conta personagens e monstros vivos e imprime um resumo do estado da sessao. */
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

/* Carrega os registros CSV, ampliando a lista dinamica conforme necessario. */
static int sessoes_carregar(struct RegistroSessao **registros, int *quantidade,
                            int arquivo_ausente_vazio)
{
    FILE *fp;
    char linha[128];
    struct RegistroSessao *lista = NULL;
    int qtd = 0;
    int capacidade = 0;

    *registros = NULL;
    *quantidade = 0;
    errno = 0;
    fp = fopen(ARQUIVO_SESSOES, "r");
    if (fp == NULL)
    {
        if (arquivo_ausente_vazio && errno == ENOENT)
            return 1;
        printf("Nao foi possivel abrir %s.\n", ARQUIVO_SESSOES);
        return 0;
    }

    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        struct RegistroSessao registro;
        char extra;

        if (sscanf(linha, "%d,%d %c", &registro.codigo,
                   &registro.status, &extra) != 2 ||
            registro.codigo <= 0 ||
            (registro.status != SESSAO_EM_ANDAMENTO &&
             registro.status != SESSAO_FINALIZADA))
        {
            printf("Registro invalido em %s; operacao cancelada.\n",
                   ARQUIVO_SESSOES);
            fclose(fp);
            free(lista);
            return 0;
        }
        if (qtd == capacidade)
        {
            int nova_capacidade;
            struct RegistroSessao *nova_lista;

            if (capacidade > INT_MAX / 2)
            {
                fclose(fp);
                free(lista);
                printf("Limite de sessoes excedido.\n");
                return 0;
            }
            nova_capacidade = capacidade == 0 ? 16 : capacidade * 2;
            nova_lista = realloc(lista,
                                 (size_t)nova_capacidade * sizeof(*nova_lista));
            if (nova_lista == NULL)
            {
                fclose(fp);
                free(lista);
                printf("Nao foi possivel alocar memoria para as sessoes.\n");
                return 0;
            }
            lista = nova_lista;
            capacidade = nova_capacidade;
        }
        lista[qtd++] = registro;
    }
    if (ferror(fp))
    {
        fclose(fp);
        free(lista);
        printf("Erro ao ler %s.\n", ARQUIVO_SESSOES);
        return 0;
    }
    fclose(fp);
    *registros = lista;
    *quantidade = qtd;
    return 1;
}

/* Grava os registros em arquivo temporario e substitui o original atomicamente. */
static int sessoes_salvar(const struct RegistroSessao registros[],
                          int quantidade)
{
    FILE *fp = fopen(ARQUIVO_SESSOES_TEMP, "w");
    int i;
    int sucesso = 1;

    if (fp == NULL)
    {
        printf("Nao foi possivel criar %s.\n", ARQUIVO_SESSOES_TEMP);
        return 0;
    }
    for (i = 0; i < quantidade; i++)
    {
        if (fprintf(fp, "%d,%d\n", registros[i].codigo,
                    registros[i].status) < 0)
        {
            sucesso = 0;
            break;
        }
    }
    if (fclose(fp) != 0)
        sucesso = 0;
    if (!sucesso)
    {
        remove(ARQUIVO_SESSOES_TEMP);
        printf("Falha ao gravar sessoes; o arquivo original foi mantido.\n");
        return 0;
    }

#ifdef _WIN32
    if (!MoveFileExA(ARQUIVO_SESSOES_TEMP, ARQUIVO_SESSOES,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
#else
    if (rename(ARQUIVO_SESSOES_TEMP, ARQUIVO_SESSOES) != 0)
#endif
    {
        remove(ARQUIVO_SESSOES_TEMP);
        printf("Nao foi possivel substituir %s.\n", ARQUIVO_SESSOES);
        return 0;
    }
    return 1;
}

/* Registra uma partida em andamento, recusando codigos ja cadastrados. */
int sessao_iniciar(int codigo_partida)
{
    struct RegistroSessao *registros;
    int quantidade;
    int i;
    int sucesso;

    if (codigo_partida <= 0)
        return 0;
    if (!sessoes_carregar(&registros, &quantidade, 1))
        return 0;
    for (i = 0; i < quantidade; i++)
    {
        if (registros[i].codigo == codigo_partida)
        {
            printf("O codigo %d ja pertence a uma sessao registrada. "
                   "Escolha outro codigo.\n", codigo_partida);
            free(registros);
            return 0;
        }
    }
    {
        struct RegistroSessao *novos =
            realloc(registros, (size_t)(quantidade + 1) * sizeof(*novos));
        if (novos == NULL)
        {
            free(registros);
            printf("Nao foi possivel reservar memoria para a sessao.\n");
            return 0;
        }
        registros = novos;
    }
    registros[quantidade].codigo = codigo_partida;
    registros[quantidade].status = SESSAO_EM_ANDAMENTO;
    sucesso = sessoes_salvar(registros, quantidade + 1);
    free(registros);
    return sucesso;
}

/* Altera o estado da partida correspondente para finalizada e persiste a lista. */
int sessao_finalizar(int codigo_partida)
{
    struct RegistroSessao *registros;
    int quantidade;
    int i;
    int sucesso = 0;

    if (!sessoes_carregar(&registros, &quantidade, 0))
        return 0;
    for (i = 0; i < quantidade; i++)
    {
        if (registros[i].codigo == codigo_partida)
        {
            registros[i].status = SESSAO_FINALIZADA;
            sucesso = sessoes_salvar(registros, quantidade);
            free(registros);
            return sucesso;
        }
    }
    printf("Sessao %d nao encontrada para finalizar.\n", codigo_partida);
    free(registros);
    return 0;
}

/* Mostra todas as sessoes salvas e indica se estao em andamento ou finalizadas. */
void sessoes_listar(void)
{
    struct RegistroSessao *registros;
    int quantidade;
    int i;

    if (!sessoes_carregar(&registros, &quantidade, 1))
        return;
    printf("\n=== Sessoes ===\n");
    if (quantidade == 0)
    {
        printf("Nenhuma sessao registrada.\n");
        free(registros);
        return;
    }
    printf("%-12s %s\n", "Codigo", "Status");
    for (i = 0; i < quantidade; i++)
    {
        printf("%-12d %s\n", registros[i].codigo,
               registros[i].status == SESSAO_FINALIZADA
                   ? "Finalizada"
                   : "Em andamento");
    }
    free(registros);
}
