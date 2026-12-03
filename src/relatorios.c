#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include <errno.h>
#include "relatorios.h"
#include "personagem.h"
#include "monstros.h"
#include "itens.h"
#include "magias.h"
#include "sessao.h"

#define MAX_CAMPOS_CSV 24
#define TAM_LINHA_RELATORIO 2048

struct RelatorioAcumulado
{
    int partida;
    int codigo;
    int tipo;
    char nome[50];
    long dano_causado;
    long dano_sofrido;
    int acoes;
};

struct RelatorioSomaPartida
{
    int codigo;
    int turnos;
    long dano;
};

struct RelatorioListaTurnos
{
    struct TurnoCombate *turnos;
    int quantidade;
    int capacidade;
};

struct RelatorioMapa
{
    int partida;
    struct Combatente combatente;
};

struct RelatorioListaMapas
{
    struct RelatorioMapa *mapas;
    int quantidade;
    int capacidade;
};

struct RelatorioSessao
{
    int codigo;
    int estado;
};

/* Traduz o tipo de combatente para o rotulo dos relatorios. */
static const char *relatorio_tipo_nome(int tipo)
{
    if (tipo == COMBATENTE_JOGADOR)
        return "Jogador";
    if (tipo == COMBATENTE_MONSTRO)
        return "Monstro";
    return "Tipo desconhecido";
}

/* Traduz a origem registrada no turno para uma categoria legivel. */
static const char *relatorio_origem_nome(int origem)
{
    switch (origem)
    {
    case ORIGEM_BASICO:
        return "Basico";
    case ORIGEM_MAGIA:
        return "Magia";
    case ORIGEM_ITEM:
        return "Item";
    case ORIGEM_MANUAL:
        return "Manual";
    default:
        return "Desconhecida";
    }
}

/* Converte o valor textual da origem para o enum persistido. */
static int relatorio_origem_codigo(const char *origem)
{
    if (strcmp(origem, "BASICO") == 0 || strcmp(origem, "Basico") == 0)
        return ORIGEM_BASICO;
    if (strcmp(origem, "MAGIA") == 0 || strcmp(origem, "Magia") == 0)
        return ORIGEM_MAGIA;
    if (strcmp(origem, "ITEM") == 0 || strcmp(origem, "Item") == 0)
        return ORIGEM_ITEM;
    if (strcmp(origem, "MANUAL") == 0 || strcmp(origem, "Manual") == 0)
        return ORIGEM_MANUAL;
    return 0;
}

/* Localiza uma ficha mais recente pelo nome e tipo, quando ha mapa persistido. */
static const struct Combatente *relatorio_snapshot_ficha(
    const char *nome, int tipo, const struct Combatente combatentes[],
    int qtd_combatentes)
{
    const struct Combatente *encontrado = NULL;
    int i;

    for (i = 0; i < qtd_combatentes; i++)
    {
        if (combatentes[i].tipo == tipo &&
            strcmp(combatentes[i].nome, nome) == 0)
            encontrado = &combatentes[i];
    }
    return encontrado;
}

/* Exibe o painel com contagens de fichas, catalogos e sessoes. */
void relatorio_painel(FILE *saida, int personagens, int monstros, int itens,
                      int magias, int sessoes_andamento,
                      int sessoes_finalizadas)
{
    if (saida == NULL)
        return;
    fprintf(saida, "\n%s=== Painel geral ===%s\n", COR_NEGRITO COR_CIANO,
            COR_RESET);
    fprintf(saida, "Personagens cadastrados: %d\n", personagens);
    fprintf(saida, "Monstros cadastrados: %d\n", monstros);
    fprintf(saida, "Itens cadastrados: %d\n", itens);
    fprintf(saida, "Magias cadastradas: %d\n", magias);
    fprintf(saida, "Sessoes: %d em andamento, %d finalizadas (%d no total)\n",
            sessoes_andamento, sessoes_finalizadas,
            sessoes_andamento + sessoes_finalizadas);
    if (personagens == 0 && monstros == 0 && itens == 0 && magias == 0)
        fprintf(saida, "Nenhum cadastro encontrado.\n");
}

/* Calcula PV atual conhecido a partir do mapa ou usa o PV maximo da ficha. */
static int relatorio_pv_atual(const char *nome, int tipo, int pv_max,
                              const struct Combatente combatentes[],
                              int qtd_combatentes)
{
    const struct Combatente *snapshot =
        relatorio_snapshot_ficha(nome, tipo, combatentes, qtd_combatentes);

    return snapshot == NULL ? pv_max : snapshot->pv_atual;
}

/* Resume combatentes vivos e somas globais de PV atuais e maximos. */
void relatorio_censo(FILE *saida, const struct Personagem personagens[],
                     int qtd_personagens, const struct Monstro monstros[],
                     int qtd_monstros, const struct Combatente combatentes[],
                     int qtd_combatentes)
{
    long pv_atual_total = 0;
    long pv_max_total = 0;
    int personagens_vivos = 0;
    int monstros_vivos = 0;
    int i;

    if (saida == NULL)
        return;
    for (i = 0; i < qtd_personagens; i++)
    {
        int pv = relatorio_pv_atual(personagens[i].nome,
                                    COMBATENTE_JOGADOR,
                                    personagens[i].pv_max, combatentes,
                                    qtd_combatentes);

        pv_atual_total += pv;
        pv_max_total += personagens[i].pv_max;
        if (personagens[i].vivo && pv > 0)
            personagens_vivos++;
    }
    for (i = 0; i < qtd_monstros; i++)
    {
        int pv = relatorio_pv_atual(monstros[i].nome, COMBATENTE_MONSTRO,
                                    monstros[i].pv_max, combatentes,
                                    qtd_combatentes);

        pv_atual_total += pv;
        pv_max_total += monstros[i].pv_max;
        if (monstros[i].vivo && pv > 0)
            monstros_vivos++;
    }

    fprintf(saida, "\n%s=== Censo geral de combatentes ===%s\n",
            COR_NEGRITO COR_CIANO, COR_RESET);
    fprintf(saida, "Personagens vivos: %d/%d\n", personagens_vivos,
            qtd_personagens);
    fprintf(saida, "Monstros vivos: %d/%d\n", monstros_vivos, qtd_monstros);
    fprintf(saida, "PV atual global: %ld | PV maximo global: %ld\n",
            pv_atual_total, pv_max_total);
    if (qtd_personagens + qtd_monstros == 0)
        fprintf(saida, "Nenhum combatente cadastrado.\n");
    else if (qtd_combatentes == 0)
        fprintf(saida, "Aviso: sem mapa de combate, PV atual foi estimado "
                       "pelo PV maximo da ficha.\n");
}

/* Imprime uma ficha que esteja abatida ou na faixa critica de PV. */
static void relatorio_risco_ficha(FILE *saida, const char *nome, int tipo,
                                  int pv_atual, int pv_max, int vivo)
{
    if (!vivo || pv_atual <= 0)
    {
        fprintf(saida, "%s✝ Abatido%s | %s %s | PV %d/%d\n",
                COR_VERMELHO, COR_RESET, relatorio_tipo_nome(tipo), nome,
                pv_atual, pv_max);
    }
    else if (pv_max > 0 && pv_atual * 4 <= pv_max)
    {
        fprintf(saida, "%s! Vida critica%s | %s %s | PV %d/%d (<= 25%%)\n",
                COR_VERMELHO, COR_RESET, relatorio_tipo_nome(tipo), nome,
                pv_atual, pv_max);
    }
}

/* Lista fichas abatidas ou em estado critico usando os snapshots disponiveis. */
void relatorio_risco(FILE *saida, const struct Personagem personagens[],
                     int qtd_personagens, const struct Monstro monstros[],
                     int qtd_monstros, const struct Combatente combatentes[],
                     int qtd_combatentes)
{
    int encontrados = 0;
    int i;

    if (saida == NULL)
        return;
    fprintf(saida, "\n%s=== Relacao de combatentes em risco ===%s\n",
            COR_NEGRITO COR_CIANO, COR_RESET);
    for (i = 0; i < qtd_personagens; i++)
    {
        int pv = relatorio_pv_atual(personagens[i].nome,
                                    COMBATENTE_JOGADOR,
                                    personagens[i].pv_max, combatentes,
                                    qtd_combatentes);

        if (!personagens[i].vivo || pv <= 0 ||
            (personagens[i].pv_max > 0 && pv * 4 <= personagens[i].pv_max))
        {
            relatorio_risco_ficha(saida, personagens[i].nome,
                                  COMBATENTE_JOGADOR, pv,
                                  personagens[i].pv_max,
                                  personagens[i].vivo);
            encontrados++;
        }
    }
    for (i = 0; i < qtd_monstros; i++)
    {
        int pv = relatorio_pv_atual(monstros[i].nome, COMBATENTE_MONSTRO,
                                    monstros[i].pv_max, combatentes,
                                    qtd_combatentes);

        if (!monstros[i].vivo || pv <= 0 ||
            (monstros[i].pv_max > 0 && pv * 4 <= monstros[i].pv_max))
        {
            relatorio_risco_ficha(saida, monstros[i].nome,
                                  COMBATENTE_MONSTRO, pv,
                                  monstros[i].pv_max, monstros[i].vivo);
            encontrados++;
        }
    }
    if (encontrados == 0)
        fprintf(saida, "Nenhum combatente abatido ou com vida critica.\n");
    if (qtd_combatentes == 0)
        fprintf(saida, "PV atual nao persistido nas fichas; sem mapa de "
                       "combate, considera-se PV atual igual ao maximo.\n");
}

/* Procura o tipo de um combatente por codigo e partida. */
static int relatorio_tipo_combatente(int partida, int codigo,
                                     const struct Combatente combatentes[],
                                     const int partidas_combatentes[],
                                     int qtd_combatentes)
{
    int i;

    for (i = 0; i < qtd_combatentes; i++)
    {
        if (partidas_combatentes[i] == partida &&
            combatentes[i].codigo == codigo)
            return combatentes[i].tipo;
    }
    return 0;
}

/* Busca ou cria a acumulacao de um participante presente nos turnos. */
static int relatorio_acumulado_obter(
    struct RelatorioAcumulado acumulados[], int *quantidade, int partida,
    int codigo, const struct Combatente combatentes[],
    const int partidas_combatentes[], int qtd_combatentes)
{
    int i;

    for (i = 0; i < *quantidade; i++)
    {
        if (acumulados[i].partida == partida &&
            acumulados[i].codigo == codigo)
            return i;
    }
    i = (*quantidade)++;
    memset(&acumulados[i], 0, sizeof(acumulados[i]));
    acumulados[i].partida = partida;
    acumulados[i].codigo = codigo;
    acumulados[i].tipo = 0;
    snprintf(acumulados[i].nome, sizeof(acumulados[i].nome),
             "Combatente #%d", codigo);
    {
        int j;
        for (j = 0; j < qtd_combatentes; j++)
        {
            if (partidas_combatentes[j] == partida &&
                combatentes[j].codigo == codigo)
            {
                acumulados[i].tipo = combatentes[j].tipo;
                snprintf(acumulados[i].nome, sizeof(acumulados[i].nome), "%s",
                         combatentes[j].nome);
                break;
            }
        }
    }
    return i;
}

/* Constroi somas de dano por ator e alvo sem considerar acoes canceladas. */
static struct RelatorioAcumulado *relatorio_acumulados_criar(
    const struct TurnoCombate turnos[], int qtd_turnos,
    const struct Combatente combatentes[], const int partidas_combatentes[],
    int qtd_combatentes, int *quantidade)
{
    struct RelatorioAcumulado *acumulados;
    int i;

    *quantidade = 0;
    if (qtd_turnos <= 0)
        return NULL;
    if ((size_t)qtd_turnos > (size_t)-1 / (2 * sizeof(*acumulados)))
        return NULL;
    acumulados = calloc((size_t)qtd_turnos * 2, sizeof(*acumulados));
    if (acumulados == NULL)
        return NULL;

    for (i = 0; i < qtd_turnos; i++)
    {
        int atacante;
        int alvo;

        if (turnos[i].status == TURNO_CANCELADO)
            continue;
        atacante = relatorio_acumulado_obter(
            acumulados, quantidade, turnos[i].codigo_partida,
            turnos[i].codigo_atacante, combatentes, partidas_combatentes,
            qtd_combatentes);
        alvo = relatorio_acumulado_obter(
            acumulados, quantidade, turnos[i].codigo_partida,
            turnos[i].codigo_alvo, combatentes, partidas_combatentes,
            qtd_combatentes);
        acumulados[atacante].dano_causado += turnos[i].dano_total;
        acumulados[atacante].acoes++;
        acumulados[alvo].dano_sofrido += turnos[i].dano_total;
    }
    return acumulados;
}

/* Ordena dano decrescente e usa partida/codigo como desempate estavel. */
static int relatorio_acumulado_precede(const struct RelatorioAcumulado *a,
                                       const struct RelatorioAcumulado *b)
{
    if (a->dano_causado != b->dano_causado)
        return a->dano_causado > b->dano_causado;
    if (a->partida != b->partida)
        return a->partida < b->partida;
    return a->codigo < b->codigo;
}

/* Exibe combatentes em ordem decrescente de dano causado. */
void relatorio_letalidade(FILE *saida, const struct TurnoCombate turnos[],
                          int qtd_turnos,
                          const struct Combatente combatentes[],
                          const int partidas_combatentes[],
                          int qtd_combatentes)
{
    struct RelatorioAcumulado *acumulados;
    int quantidade;
    int i;

    if (saida == NULL)
        return;
    fprintf(saida, "\n%s=== Ranking de letalidade ===%s\n",
            COR_NEGRITO COR_CIANO, COR_RESET);
    acumulados = relatorio_acumulados_criar(
        turnos, qtd_turnos, combatentes, partidas_combatentes,
        qtd_combatentes, &quantidade);
    if (acumulados == NULL || quantidade == 0)
    {
        fprintf(saida, "Nenhuma acao ativa para ranquear.\n");
        free(acumulados);
        return;
    }
    for (i = 1; i < quantidade; i++)
    {
        struct RelatorioAcumulado atual = acumulados[i];
        int j = i - 1;
        while (j >= 0 && relatorio_acumulado_precede(&atual,
                                                      &acumulados[j]))
        {
            acumulados[j + 1] = acumulados[j];
            j--;
        }
        acumulados[j + 1] = atual;
    }
    for (i = 0; i < quantidade; i++)
    {
        fprintf(saida, "%d. %s %s | partida %d | dano causado: %ld\n",
                i + 1, relatorio_tipo_nome(acumulados[i].tipo),
                acumulados[i].nome, acumulados[i].partida,
                acumulados[i].dano_causado);
    }
    free(acumulados);
}

/* Converte data e hora do CSV para time_t sem depender de extensoes C. */
static time_t relatorio_data_hora_parse(const char *texto)
{
    struct tm tempo;
    int dia;
    int mes;
    int ano;
    int hora;
    int minuto;
    int segundo;

    memset(&tempo, 0, sizeof(tempo));
    if (sscanf(texto, "%2d/%2d/%4d %2d:%2d:%2d",
               &dia, &mes, &ano, &hora, &minuto, &segundo) != 6 ||
        dia < 1 || dia > 31 || mes < 1 || mes > 12 ||
        hora < 0 || hora > 23 || minuto < 0 || minuto > 59 ||
        segundo < 0 || segundo > 60)
        return (time_t)0;
    tempo.tm_mday = dia;
    tempo.tm_mon = mes - 1;
    tempo.tm_year = ano - 1900;
    tempo.tm_hour = hora;
    tempo.tm_min = minuto;
    tempo.tm_sec = segundo;
    tempo.tm_isdst = -1;
    return mktime(&tempo);
}

/* Conta turnos ativos e dano por partida ou para uma data especifica. */
void relatorio_sessao_data(FILE *saida, const struct TurnoCombate turnos[],
                           int qtd_turnos, const char *data)
{
    struct RelatorioSomaPartida *somas;
    int quantidade = 0;
    int i;
    int data_dia = 0;
    int data_mes = 0;
    int data_ano = 0;

    if (saida == NULL)
        return;
    fprintf(saida, "\n%s=== Relatorio de sessao/data ===%s\n",
            COR_NEGRITO COR_CIANO, COR_RESET);
    if (data != NULL && data[0] != '\0' &&
        (sscanf(data, "%2d/%2d/%4d", &data_dia, &data_mes, &data_ano) != 3 ||
         data_dia < 1 || data_dia > 31 || data_mes < 1 || data_mes > 12 ||
         data_ano < 1900))
    {
        fprintf(saida, "Data invalida; use dd/mm/aaaa.\n");
        return;
    }
    if (qtd_turnos <= 0)
    {
        fprintf(saida, "Nenhum turno carregado.\n");
        return;
    }
    if ((size_t)qtd_turnos > (size_t)-1 / sizeof(*somas))
    {
        fprintf(saida, "Quantidade de turnos excede o limite de memoria.\n");
        return;
    }
    somas = calloc((size_t)qtd_turnos, sizeof(*somas));
    if (somas == NULL)
    {
        fprintf(saida, "Nao foi possivel alocar memoria para o relatorio.\n");
        return;
    }

    if (data != NULL && data[0] != '\0')
    {
        long turnos_dia = 0;
        long dano_dia = 0;
        for (i = 0; i < qtd_turnos; i++)
        {
            struct tm *tempo;
            if (turnos[i].status == TURNO_CANCELADO ||
                turnos[i].data_hora == (time_t)0)
                continue;
            tempo = localtime(&turnos[i].data_hora);
            if (tempo != NULL && tempo->tm_mday == data_dia &&
                tempo->tm_mon + 1 == data_mes &&
                tempo->tm_year + 1900 == data_ano)
            {
                turnos_dia++;
                dano_dia += turnos[i].dano_total;
            }
        }
        fprintf(saida, "%02d/%02d/%04d: %ld turnos ativos, %ld de dano.\n",
                data_dia, data_mes, data_ano, turnos_dia, dano_dia);
        free(somas);
        return;
    }

    for (i = 0; i < qtd_turnos; i++)
    {
        int j;
        if (turnos[i].status == TURNO_CANCELADO)
            continue;
        for (j = 0; j < quantidade; j++)
        {
            if (somas[j].codigo == turnos[i].codigo_partida)
                break;
        }
        if (j == quantidade)
            somas[quantidade++].codigo = turnos[i].codigo_partida;
        somas[j].turnos++;
        somas[j].dano += turnos[i].dano_total;
    }
    if (quantidade == 0)
        fprintf(saida, "Nenhuma acao ativa encontrada.\n");
    for (i = 0; i < quantidade; i++)
    {
        int j;
        for (j = i + 1; j < quantidade; j++)
        {
            if (somas[j].codigo < somas[i].codigo)
            {
                struct RelatorioSomaPartida troca = somas[i];
                somas[i] = somas[j];
                somas[j] = troca;
            }
        }
        fprintf(saida, "Partida %d: %d turnos ativos, %ld de dano.\n",
                somas[i].codigo, somas[i].turnos, somas[i].dano);
    }
    free(somas);
}

/* Exibe dano causado, sofrido, saldo e razao de eficiencia por participante. */
void relatorio_eficiencia(FILE *saida, const struct TurnoCombate turnos[],
                          int qtd_turnos,
                          const struct Combatente combatentes[],
                          const int partidas_combatentes[],
                          int qtd_combatentes)
{
    struct RelatorioAcumulado *acumulados;
    int quantidade;
    int i;

    if (saida == NULL)
        return;
    fprintf(saida, "\n%s=== Eficiencia tatica ===%s\n",
            COR_NEGRITO COR_CIANO, COR_RESET);
    acumulados = relatorio_acumulados_criar(
        turnos, qtd_turnos, combatentes, partidas_combatentes,
        qtd_combatentes, &quantidade);
    if (acumulados == NULL || quantidade == 0)
    {
        fprintf(saida, "Nenhuma acao ativa para calcular eficiencia.\n");
        free(acumulados);
        return;
    }
    for (i = 0; i < quantidade; i++)
    {
        double razao;
        if (acumulados[i].dano_sofrido == 0)
            razao = acumulados[i].dano_causado > 0 ? -1.0 : 0.0;
        else
            razao = (double)acumulados[i].dano_causado /
                    (double)acumulados[i].dano_sofrido;
        fprintf(saida, "%s %s | partida %d | causado: %ld | sofrido: %ld "
                       "| saldo: %ld | razao: ",
                relatorio_tipo_nome(acumulados[i].tipo),
                acumulados[i].nome, acumulados[i].partida,
                acumulados[i].dano_causado, acumulados[i].dano_sofrido,
                acumulados[i].dano_causado - acumulados[i].dano_sofrido);
        if (razao < 0)
            fprintf(saida, "infinita (sem dano sofrido)\n");
        else
            fprintf(saida, "%.2f\n", razao);
    }
    free(acumulados);
}

/* Converte tipo e origem em indices de categoria para tabelas e destaques. */
static int relatorio_tipo_indice(int tipo)
{
    if (tipo == COMBATENTE_JOGADOR)
        return 0;
    if (tipo == COMBATENTE_MONSTRO)
        return 1;
    return 2;
}

/* Converte a origem em indice de linha na tabela cruzada. */
static int relatorio_origem_indice(int origem)
{
    if (origem >= ORIGEM_BASICO && origem <= ORIGEM_MANUAL)
        return origem - ORIGEM_BASICO;
    return -1;
}

/* Categoria e o tipo Jogador/Monstro; origem e a segunda dimensao da matriz. */
/* Exibe a matriz de acoes por tipo, origem e dia da semana. */
void relatorio_tabela_cruzada(FILE *saida,
                              const struct TurnoCombate turnos[],
                              int qtd_turnos,
                              const struct Combatente combatentes[],
                              const int partidas_combatentes[],
                              int qtd_combatentes)
{
    static const char *dias[] = {"Seg", "Ter", "Qua", "Qui", "Sex", "Sab", "Dom"};
    static const char *tipos[] = {"Jogador", "Monstro", "Tipo desconhecido"};
    static const char *origens[] = {"Basico", "Magia", "Item", "Manual"};
    int contagens[3][4][7] = {{{0}}};
    int i;
    int total = 0;
    int tipo;
    int origem;

    if (saida == NULL)
        return;
    fprintf(saida, "\n%s=== Categoria x dia da semana ===%s\n",
            COR_NEGRITO COR_CIANO, COR_RESET);
    for (i = 0; i < qtd_turnos; i++)
    {
        struct tm *tempo;
        int dia;
        int codigo_tipo;
        int indice_origem;

        if (turnos[i].status == TURNO_CANCELADO ||
            turnos[i].data_hora == (time_t)0)
            continue;
        codigo_tipo = relatorio_tipo_combatente(
            turnos[i].codigo_partida, turnos[i].codigo_atacante,
            combatentes, partidas_combatentes, qtd_combatentes);
        tipo = relatorio_tipo_indice(codigo_tipo);
        indice_origem = relatorio_origem_indice(turnos[i].origem_dano);
        if (indice_origem < 0)
            continue;
        tempo = localtime(&turnos[i].data_hora);
        if (tempo == NULL)
            continue;
        dia = (tempo->tm_wday + 6) % 7;
        contagens[tipo][indice_origem][dia]++;
        total++;
    }
    if (total == 0)
    {
        fprintf(saida, "Nenhuma acao ativa com data valida.\n");
        return;
    }
    fprintf(saida, "%-24s", "Categoria");
    for (i = 0; i < 7; i++)
        fprintf(saida, "%7s", dias[i]);
    fprintf(saida, "\n");
    for (tipo = 0; tipo < 3; tipo++)
    {
        for (origem = 0; origem < 4; origem++)
        {
            int soma = 0;
            char rotulo[48];

            snprintf(rotulo, sizeof(rotulo), "%s/%s", tipos[tipo],
                     origens[origem]);
            for (i = 0; i < 7; i++)
                soma += contagens[tipo][origem][i];
            if (soma == 0)
                continue;
            fprintf(saida, "%-24s", rotulo);
            for (i = 0; i < 7; i++)
                fprintf(saida, "%7d", contagens[tipo][origem][i]);
            fprintf(saida, "\n");
        }
    }
}

/* Aplica desempate por ordem fixa: Jogador, Monstro, desconhecido e origem. */
static int relatorio_categoria_precede(int a_tipo, int a_origem,
                                       int b_tipo, int b_origem)
{
    if (a_tipo != b_tipo)
        return a_tipo < b_tipo;
    return a_origem < b_origem;
}

/* Categoria e tipo; origem divide a participacao e efetividade em subcategorias. */
/* Mostra categoria com mais acoes e maior dano medio por acao. */
void relatorio_destaque(FILE *saida, const struct TurnoCombate turnos[],
                        int qtd_turnos,
                        const struct Combatente combatentes[],
                        const int partidas_combatentes[],
                        int qtd_combatentes)
{
    static const char *tipos[] = {"Jogador", "Monstro", "Tipo desconhecido"};
    long danos[3][4] = {{0}};
    int acoes[3][4] = {{0}};
    int maior_participacao_tipo = -1;
    int maior_participacao_origem = -1;
    int maior_efetividade_tipo = -1;
    int maior_efetividade_origem = -1;
    int i;
    int tipo;
    int origem;

    if (saida == NULL)
        return;
    fprintf(saida, "\n%s=== Destaque da categoria ===%s\n",
            COR_NEGRITO COR_CIANO, COR_RESET);
    for (i = 0; i < qtd_turnos; i++)
    {
        int codigo_tipo;
        int indice_origem;

        if (turnos[i].status == TURNO_CANCELADO)
            continue;
        codigo_tipo = relatorio_tipo_combatente(
            turnos[i].codigo_partida, turnos[i].codigo_atacante,
            combatentes, partidas_combatentes, qtd_combatentes);
        tipo = relatorio_tipo_indice(codigo_tipo);
        indice_origem = relatorio_origem_indice(turnos[i].origem_dano);
        if (indice_origem < 0)
            continue;
        acoes[tipo][indice_origem]++;
        danos[tipo][indice_origem] += turnos[i].dano_total;
    }
    for (tipo = 0; tipo < 3; tipo++)
    {
        for (origem = 0; origem < 4; origem++)
        {
            if (acoes[tipo][origem] == 0)
                continue;
            if (maior_participacao_tipo < 0 ||
                acoes[tipo][origem] >
                    acoes[maior_participacao_tipo][maior_participacao_origem] ||
                (acoes[tipo][origem] ==
                     acoes[maior_participacao_tipo][maior_participacao_origem] &&
                 relatorio_categoria_precede(
                     tipo, origem, maior_participacao_tipo,
                     maior_participacao_origem)))
            {
                maior_participacao_tipo = tipo;
                maior_participacao_origem = origem;
            }
            if (maior_efetividade_tipo < 0 ||
                danos[tipo][origem] *
                        acoes[maior_efetividade_tipo]
                             [maior_efetividade_origem] >
                    danos[maior_efetividade_tipo]
                         [maior_efetividade_origem] *
                        acoes[tipo][origem] ||
                (danos[tipo][origem] *
                     acoes[maior_efetividade_tipo]
                          [maior_efetividade_origem] ==
                 danos[maior_efetividade_tipo]
                         [maior_efetividade_origem] *
                     acoes[tipo][origem] &&
                 relatorio_categoria_precede(
                     tipo, origem, maior_efetividade_tipo,
                     maior_efetividade_origem)))
            {
                maior_efetividade_tipo = tipo;
                maior_efetividade_origem = origem;
            }
        }
    }
    if (maior_participacao_tipo < 0)
    {
        fprintf(saida, "Nenhuma acao ativa para destacar.\n");
        return;
    }
    fprintf(saida, "Maior participacao: %s/%s (%d acoes).\n",
            tipos[maior_participacao_tipo],
            relatorio_origem_nome(maior_participacao_origem + ORIGEM_BASICO),
            acoes[maior_participacao_tipo][maior_participacao_origem]);
    fprintf(saida, "Maior efetividade: %s/%s (dano medio %.2f por acao).\n",
            tipos[maior_efetividade_tipo],
            relatorio_origem_nome(maior_efetividade_origem + ORIGEM_BASICO),
            (double)danos[maior_efetividade_tipo]
                [maior_efetividade_origem] /
                acoes[maior_efetividade_tipo][maior_efetividade_origem]);
    fprintf(saida, "Desempate: Jogador antes de Monstro (depois tipo "
                   "desconhecido), e Basico, Magia, Item, Manual.\n");
}

/* Localiza o nome de uma coluna, aceitando nomes alternativos de cabecalho. */
static int relatorio_coluna(char *campos[], int quantidade,
                            const char *nome_a, const char *nome_b)
{
    int i;

    for (i = 0; i < quantidade; i++)
    {
        if (strcmp(campos[i], nome_a) == 0 ||
            (nome_b != NULL && strcmp(campos[i], nome_b) == 0))
            return i;
    }
    return -1;
}

/* Converte um campo numerico CSV; campos ausentes ou invalidos viram zero. */
static int relatorio_campo_int(char *campos[], int quantidade, int coluna)
{
    char *fim;
    long valor;

    if (coluna < 0 || coluna >= quantidade || campos[coluna] == NULL)
        return 0;
    valor = strtol(campos[coluna], &fim, 10);
    if (fim == campos[coluna] || (*fim != '\0' && *fim != '\r' && *fim != '\n') ||
        valor < INT_MIN || valor > INT_MAX)
        return 0;
    return (int)valor;
}

/* Divide uma linha delimitada por ponto e virgula preservando campos vazios. */
static int relatorio_dividir_linha(char *linha, char *campos[],
                                   int capacidade)
{
    int quantidade = 0;
    char *inicio = linha;

    while (quantidade < capacidade)
    {
        char *separador;
        campos[quantidade++] = inicio;
        separador = strchr(inicio, ';');
        if (separador == NULL)
            break;
        *separador = '\0';
        inicio = separador + 1;
    }
    return quantidade;
}

/* Acrescenta um turno e remove duplicatas de codigo dentro da mesma partida. */
static int relatorio_turno_acrescentar(struct RelatorioListaTurnos *lista,
                                       const struct TurnoCombate *turno,
                                       int remover_duplicata)
{
    int i;

    if (remover_duplicata)
    {
        for (i = 0; i < lista->quantidade; i++)
        {
            if (lista->turnos[i].codigo_partida == turno->codigo_partida &&
                lista->turnos[i].codigo_turno == turno->codigo_turno)
                return 1;
        }
    }
    if (lista->quantidade == lista->capacidade)
    {
        int nova_capacidade = lista->capacidade == 0 ? 32 :
                              lista->capacidade * 2;
        struct TurnoCombate *novos;

        if (lista->capacidade > INT_MAX / 2)
            return 0;
        novos = realloc(lista->turnos,
                        (size_t)nova_capacidade * sizeof(*novos));
        if (novos == NULL)
            return 0;
        lista->turnos = novos;
        lista->capacidade = nova_capacidade;
    }
    lista->turnos[lista->quantidade++] = *turno;
    return 1;
}

/* Le um arquivo CSV de turnos com qualquer um dos cabecalhos conhecidos. */
static int relatorio_turnos_arquivo(const char *arquivo,
                                    struct RelatorioListaTurnos *lista,
                                    int remover_duplicata)
{
    FILE *fp;
    char linha[TAM_LINHA_RELATORIO];
    char *cabecalho[MAX_CAMPOS_CSV];
    int qtd_cabecalho;
    int col_codigo;
    int col_partida;
    int col_data;
    int col_atacante;
    int col_alvo;
    int col_origem;
    int col_dado;
    int col_tipo_dado;
    int col_efeito;
    int col_dano;
    int col_cura;
    int col_status;
    int sucesso = 1;

    errno = 0;
    fp = fopen(arquivo, "r");
    if (fp == NULL)
    {
        if (errno != ENOENT)
            fprintf(stderr, "Nao foi possivel abrir %s.\n", arquivo);
        return 0;
    }
    if (fgets(linha, sizeof(linha), fp) == NULL)
    {
        int leitura_ok = !ferror(fp);
        if (!leitura_ok)
            fprintf(stderr, "Erro ao ler %s.\n", arquivo);
        fclose(fp);
        return leitura_ok;
    }
    linha[strcspn(linha, "\r\n")] = '\0';
    qtd_cabecalho = relatorio_dividir_linha(linha, cabecalho,
                                             MAX_CAMPOS_CSV);
    col_codigo = relatorio_coluna(cabecalho, qtd_cabecalho, "codigo", NULL);
    col_partida = relatorio_coluna(cabecalho, qtd_cabecalho, "partida",
                                   "codigo_partida");
    col_data = relatorio_coluna(cabecalho, qtd_cabecalho, "data_hora", NULL);
    col_atacante = relatorio_coluna(cabecalho, qtd_cabecalho, "atacante",
                                    "codigo_atacante");
    col_alvo = relatorio_coluna(cabecalho, qtd_cabecalho, "alvo",
                                "codigo_alvo");
    col_origem = relatorio_coluna(cabecalho, qtd_cabecalho, "origem",
                                  "origem_dano");
    col_dado = relatorio_coluna(cabecalho, qtd_cabecalho,
                                "valor_dado_ataque", "dado");
    col_tipo_dado = relatorio_coluna(cabecalho, qtd_cabecalho,
                                     "tipo_dado_ataque", "tipo_dado");
    col_efeito = relatorio_coluna(cabecalho, qtd_cabecalho, "efeito", NULL);
    col_dano = relatorio_coluna(cabecalho, qtd_cabecalho, "dano",
                                "dano_total");
    col_cura = relatorio_coluna(cabecalho, qtd_cabecalho, "cura",
                                "cura_total");
    col_status = relatorio_coluna(cabecalho, qtd_cabecalho, "status", NULL);
    if (col_partida < 0 || col_atacante < 0 || col_alvo < 0 ||
        col_dano < 0 || col_status < 0)
    {
        fprintf(stderr, "Cabecalho de turnos invalido em %s.\n", arquivo);
        fclose(fp);
        return 0;
    }
    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        char *campos[MAX_CAMPOS_CSV] = {0};
        int quantidade;
        struct TurnoCombate turno;
        char *status;

        linha[strcspn(linha, "\r\n")] = '\0';
        quantidade = relatorio_dividir_linha(linha, campos,
                                              MAX_CAMPOS_CSV);
        memset(&turno, 0, sizeof(turno));
        turno.codigo_turno = relatorio_campo_int(campos, quantidade,
                                                  col_codigo);
        turno.codigo_partida = relatorio_campo_int(campos, quantidade,
                                                    col_partida);
        turno.codigo_atacante = relatorio_campo_int(campos, quantidade,
                                                     col_atacante);
        turno.codigo_alvo = relatorio_campo_int(campos, quantidade, col_alvo);
        turno.valor_dado = relatorio_campo_int(campos, quantidade, col_dado);
        turno.tipo_dado = relatorio_campo_int(campos, quantidade,
                                               col_tipo_dado);
        turno.efeito = relatorio_campo_int(campos, quantidade, col_efeito);
        turno.dano_total = relatorio_campo_int(campos, quantidade, col_dano);
        turno.cura_total = relatorio_campo_int(campos, quantidade, col_cura);
        if (col_origem >= 0 && col_origem < quantidade)
            turno.origem_dano = relatorio_origem_codigo(campos[col_origem]);
        if (col_data >= 0 && col_data < quantidade)
            turno.data_hora = relatorio_data_hora_parse(campos[col_data]);
        status = col_status >= 0 && col_status < quantidade
                     ? campos[col_status]
                     : "";
        if (strcmp(status, "CANCELADO") == 0 ||
            strcmp(status, "Cancelado") == 0)
            turno.status = TURNO_CANCELADO;
        else if (strcmp(status, "ATIVO") == 0 ||
                 strcmp(status, "Ativo") == 0)
            turno.status = TURNO_ATIVO;
        else
            continue;
        if (turno.codigo_turno <= 0 || turno.codigo_partida <= 0 ||
            turno.codigo_atacante <= 0 || turno.codigo_alvo <= 0)
        {
            fprintf(stderr, "Turno invalido ignorado em %s.\n", arquivo);
            continue;
        }
        if (!relatorio_turno_acrescentar(lista, &turno, remover_duplicata))
        {
            sucesso = 0;
            break;
        }
    }
    if (ferror(fp))
    {
        fprintf(stderr, "Erro ao ler %s.\n", arquivo);
        sucesso = 0;
    }
    fclose(fp);
    return sucesso;
}

/* Carrega turnos num vetor alocado que fica sob responsabilidade do chamador. */
int relatorio_turnos_carregar_csv(const char *arquivo,
                                  struct TurnoCombate **turnos,
                                  int *quantidade)
{
    struct RelatorioListaTurnos lista = {0};

    if (arquivo == NULL || turnos == NULL || quantidade == NULL)
        return 0;
    *turnos = NULL;
    *quantidade = 0;
    if (!relatorio_turnos_arquivo(arquivo, &lista, 0))
    {
        free(lista.turnos);
        return 0;
    }
    *turnos = lista.turnos;
    *quantidade = lista.quantidade;
    return 1;
}

/* Salva codigos, nomes, tipos e PV finais sem alterar os arquivos existentes. */
int relatorio_combatentes_salvar(const char *arquivo,
                                 const struct Combatente combatentes[],
                                 int quantidade)
{
    FILE *fp;
    int i;
    int sucesso = 1;

    if (arquivo == NULL || (quantidade > 0 && combatentes == NULL) ||
        quantidade < 0)
        return 0;
    fp = fopen(arquivo, "w");
    if (fp == NULL)
        return 0;
    if (fprintf(fp, "codigo;tipo;pv_max;pv_atual;nome\n") < 0)
        sucesso = 0;
    for (i = 0; sucesso && i < quantidade; i++)
    {
        if (fprintf(fp, "%d;%d;%d;%d;%s\n", combatentes[i].codigo,
                    combatentes[i].tipo, combatentes[i].pv_max,
                    combatentes[i].pv_atual, combatentes[i].nome) < 0)
            sucesso = 0;
    }
    if (fclose(fp) != 0)
        sucesso = 0;
    return sucesso;
}

/* Garante que listas paralelas de participantes e partidas crescam juntas. */
static int relatorio_mapa_acrescentar(struct RelatorioListaMapas *lista,
                                      int partida,
                                      const struct Combatente *combatente)
{
    if (lista->quantidade == lista->capacidade)
    {
        int nova_capacidade = lista->capacidade == 0 ? 16 :
                              lista->capacidade * 2;
        struct RelatorioMapa *novos;

        if (lista->capacidade > INT_MAX / 2)
            return 0;
        novos = realloc(lista->mapas,
                        (size_t)nova_capacidade * sizeof(*novos));
        if (novos == NULL)
            return 0;
        lista->mapas = novos;
        lista->capacidade = nova_capacidade;
    }
    lista->mapas[lista->quantidade].partida = partida;
    lista->mapas[lista->quantidade].combatente = *combatente;
    lista->quantidade++;
    return 1;
}

/* Carrega um arquivo lateral de participantes de uma partida. */
static int relatorio_mapa_arquivo(const char *arquivo, int partida,
                                  struct RelatorioListaMapas *lista)
{
    FILE *fp;
    char linha[TAM_LINHA_RELATORIO];
    int primeira = 1;

    errno = 0;
    fp = fopen(arquivo, "r");
    if (fp == NULL)
    {
        if (errno != ENOENT)
            fprintf(stderr, "Nao foi possivel abrir %s.\n", arquivo);
        return 0;
    }
    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        char *campos[5];
        char *inicio = linha;
        int qtd = 0;
        int coluna;
        struct Combatente combatente;

        if (primeira)
        {
            primeira = 0;
            continue;
        }
        linha[strcspn(linha, "\r\n")] = '\0';
        for (coluna = 0; coluna < 4; coluna++)
        {
            char *separador = strchr(inicio, ';');
            if (separador == NULL)
                break;
            *separador = '\0';
            campos[qtd++] = inicio;
            inicio = separador + 1;
        }
        if (qtd == 4)
            campos[qtd++] = inicio;
        if (qtd < 5)
        {
            fprintf(stderr, "Linha invalida ignorada em %s.\n", arquivo);
            continue;
        }
        memset(&combatente, 0, sizeof(combatente));
        combatente.codigo = atoi(campos[0]);
        combatente.tipo = atoi(campos[1]);
        combatente.pv_max = atoi(campos[2]);
        combatente.pv_atual = atoi(campos[3]);
        snprintf(combatente.nome, sizeof(combatente.nome), "%s", campos[4]);
        if (combatente.codigo <= 0 ||
            (combatente.tipo != COMBATENTE_JOGADOR &&
             combatente.tipo != COMBATENTE_MONSTRO) ||
            combatente.pv_max < 0)
            continue;
        if (!relatorio_mapa_acrescentar(lista, partida, &combatente))
        {
            fclose(fp);
            return 0;
        }
    }
    if (ferror(fp))
    {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    return 1;
}

/* Carrega sessoes existentes, aceitando a lista vazia e validando estados. */
static int relatorio_sessoes_carregar(struct RelatorioSessao **sessoes,
                                      int *quantidade)
{
    FILE *fp;
    char linha[128];
    struct RelatorioSessao *lista = NULL;
    int qtd = 0;
    int capacidade = 0;

    *sessoes = NULL;
    *quantidade = 0;
    errno = 0;
    fp = fopen("storage/sessoes.txt", "r");
    if (fp == NULL)
    {
        if (errno != ENOENT)
        {
            fprintf(stderr, "Nao foi possivel abrir storage/sessoes.txt.\n");
            return 0;
        }
        return 1;
    }
    while (fgets(linha, sizeof(linha), fp) != NULL)
    {
        struct RelatorioSessao sessao;
        char extra;
        struct RelatorioSessao *novos;

        if (sscanf(linha, "%d,%d %c", &sessao.codigo, &sessao.estado,
                   &extra) != 2 ||
            sessao.codigo <= 0 ||
            (sessao.estado != SESSAO_EM_ANDAMENTO &&
             sessao.estado != SESSAO_FINALIZADA))
        {
            fprintf(stderr, "Registro invalido ignorado em "
                            "storage/sessoes.txt.\n");
            continue;
        }
        if (qtd == capacidade)
        {
            int nova_capacidade = capacidade == 0 ? 16 : capacidade * 2;
            if (capacidade > INT_MAX / 2)
            {
                free(lista);
                fclose(fp);
                return 0;
            }
            novos = realloc(lista,
                            (size_t)nova_capacidade * sizeof(*novos));
            if (novos == NULL)
            {
                free(lista);
                fclose(fp);
                return 0;
            }
            lista = novos;
            capacidade = nova_capacidade;
        }
        lista[qtd++] = sessao;
    }
    if (ferror(fp))
    {
        free(lista);
        fclose(fp);
        return 0;
    }
    fclose(fp);
    *sessoes = lista;
    *quantidade = qtd;
    return 1;
}

/* Copia mapas em dois vetores paralelos usados pela interface publica. */
static int relatorio_mapas_separar(const struct RelatorioListaMapas *lista,
                                   struct Combatente **combatentes,
                                   int **partidas)
{
    int i;

    *combatentes = NULL;
    *partidas = NULL;
    if (lista->quantidade == 0)
        return 1;
    *combatentes = malloc((size_t)lista->quantidade * sizeof(**combatentes));
    *partidas = malloc((size_t)lista->quantidade * sizeof(**partidas));
    if (*combatentes == NULL || *partidas == NULL)
    {
        free(*combatentes);
        free(*partidas);
        *combatentes = NULL;
        *partidas = NULL;
        return 0;
    }
    for (i = 0; i < lista->quantidade; i++)
    {
        (*combatentes)[i] = lista->mapas[i].combatente;
        (*partidas)[i] = lista->mapas[i].partida;
    }
    return 1;
}

/* Le uma opcao numerica do menu sem depender de scanf. */
static int relatorio_menu_opcao(void)
{
    char linha[80];
    int opcao;
    char extra;

    if (fgets(linha, sizeof(linha), stdin) == NULL)
        return 0;
    if (sscanf(linha, "%d %c", &opcao, &extra) != 1)
        return -1;
    return opcao;
}

/* Carrega catalogos, turnos e mapas e encaminha a selecao ao relatorio. */
void relatorios_menu(void)
{
    struct Personagem personagens[MAX_COMBATENTES] = {0};
    struct Monstro monstros[MAX_COMBATENTES] = {0};
    struct objetos itens[MAX_ITENS_COMBATENTE] = {0};
    struct dados magias[MAX_MAGIAS_COMBATENTE] = {0};
    struct RelatorioListaTurnos lista_turnos = {0};
    struct RelatorioListaMapas lista_mapas = {0};
    struct RelatorioSessao *sessoes = NULL;
    struct Combatente *combatentes = NULL;
    int *partidas_combatentes = NULL;
    int qtd_personagens;
    int qtd_monstros;
    int qtd_itens;
    int qtd_magias;
    int qtd_sessoes = 0;
    int qtd_combatentes = 0;
    int andamento = 0;
    int finalizadas = 0;
    int i;
    int carregar_sessoes_ok;

    qtd_personagens = personagens_carregar(personagens, MAX_COMBATENTES);
    qtd_monstros = monstros_carregar(monstros, MAX_COMBATENTES);
    qtd_itens = itens_carregar(itens, MAX_ITENS_COMBATENTE,
                               "storage/itens.txt");
    qtd_magias = magias_carregar(magias, MAX_MAGIAS_COMBATENTE,
                                 "storage/magias.txt");
    if (qtd_personagens < 0)
    {
        fprintf(stderr, "Nao foi possivel carregar personagens; "
                        "o painel usara zero.\n");
        qtd_personagens = 0;
    }
    if (qtd_monstros < 0)
    {
        fprintf(stderr, "Nao foi possivel carregar monstros; "
                        "o painel usara zero.\n");
        qtd_monstros = 0;
    }
    if (qtd_itens < 0)
    {
        fprintf(stderr, "Nao foi possivel carregar itens; "
                        "o painel usara zero.\n");
        qtd_itens = 0;
    }
    if (qtd_magias < 0)
    {
        fprintf(stderr, "Nao foi possivel carregar magias; "
                        "o painel usara zero.\n");
        qtd_magias = 0;
    }

    if (!relatorio_turnos_arquivo("storage/turnos.txt", &lista_turnos, 0))
        fprintf(stderr, "Aviso: storage/turnos.txt nao foi carregado.\n");
    carregar_sessoes_ok = relatorio_sessoes_carregar(&sessoes, &qtd_sessoes);
    if (!carregar_sessoes_ok)
        fprintf(stderr, "Nao foi possivel carregar storage/sessoes.txt.\n");
    for (i = 0; i < qtd_sessoes; i++)
    {
        char caminho[96];
        if (sessoes[i].estado == SESSAO_EM_ANDAMENTO)
            andamento++;
        else
            finalizadas++;
        snprintf(caminho, sizeof(caminho), "storage/turnos_%d.txt",
                 sessoes[i].codigo);
        relatorio_turnos_arquivo(caminho, &lista_turnos, 1);
        snprintf(caminho, sizeof(caminho),
                 "storage/combatentes_%d.txt", sessoes[i].codigo);
        relatorio_mapa_arquivo(caminho, sessoes[i].codigo, &lista_mapas);
    }
    if (!relatorio_mapas_separar(&lista_mapas, &combatentes,
                                 &partidas_combatentes))
        fprintf(stderr, "Nao foi possivel carregar os mapas de combatentes.\n");
    else
        qtd_combatentes = lista_mapas.quantidade;

    for (;;)
    {
        int opcao;
        char data[64];

        fprintf(stdout, "\n%s=== Relatorios ===%s\n", COR_NEGRITO COR_CIANO,
                COR_RESET);
        fprintf(stdout, "[1] Painel geral\n");
        fprintf(stdout, "[2] Censo geral de combatentes\n");
        fprintf(stdout, "[3] Combatentes em risco\n");
        fprintf(stdout, "[4] Ranking de letalidade\n");
        fprintf(stdout, "[5] Relatorio por partida/data\n");
        fprintf(stdout, "[6] Eficiencia tatica\n");
        fprintf(stdout, "[7] Categoria x dia da semana\n");
        fprintf(stdout, "[8] Destaque da categoria\n");
        fprintf(stdout, "[0] Voltar\nEscolha > ");
        opcao = relatorio_menu_opcao();
        if (opcao == 0)
            break;
        switch (opcao)
        {
        case 1:
            relatorio_painel(stdout, qtd_personagens, qtd_monstros, qtd_itens,
                             qtd_magias, andamento, finalizadas);
            break;
        case 2:
            relatorio_censo(stdout, personagens, qtd_personagens, monstros,
                            qtd_monstros, combatentes, qtd_combatentes);
            break;
        case 3:
            relatorio_risco(stdout, personagens, qtd_personagens, monstros,
                            qtd_monstros, combatentes, qtd_combatentes);
            break;
        case 4:
            relatorio_letalidade(stdout, lista_turnos.turnos,
                                 lista_turnos.quantidade, combatentes,
                                 partidas_combatentes, qtd_combatentes);
            break;
        case 5:
            fprintf(stdout, "Data dd/mm/aaaa (Enter para ver por partida): ");
            if (fgets(data, sizeof(data), stdin) == NULL)
                data[0] = '\0';
            data[strcspn(data, "\r\n")] = '\0';
            relatorio_sessao_data(stdout, lista_turnos.turnos,
                                  lista_turnos.quantidade,
                                  data[0] == '\0' ? NULL : data);
            break;
        case 6:
            relatorio_eficiencia(stdout, lista_turnos.turnos,
                                 lista_turnos.quantidade, combatentes,
                                 partidas_combatentes, qtd_combatentes);
            break;
        case 7:
            relatorio_tabela_cruzada(stdout, lista_turnos.turnos,
                                     lista_turnos.quantidade, combatentes,
                                     partidas_combatentes, qtd_combatentes);
            break;
        case 8:
            relatorio_destaque(stdout, lista_turnos.turnos,
                               lista_turnos.quantidade, combatentes,
                               partidas_combatentes, qtd_combatentes);
            break;
        default:
            fprintf(stdout, "Opcao invalida.\n");
            break;
        }
    }
    free(sessoes);
    free(lista_turnos.turnos);
    free(lista_mapas.mapas);
    free(combatentes);
    free(partidas_combatentes);
}
