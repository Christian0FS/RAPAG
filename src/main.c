#include <stdlib.h>
#include <stdio.h>
#include "../include/modelos.h"
#include "../include/magias.h"
#include "../include/itens.h"
#include "../include/efeitos.h"
#include "../include/personagem.h"
#include "../include/monstros.h"
#include "../include/criaturas.h"
#include "../include/sessao.h"
#include "../include/relatorios.h"
#include "../include/raiz.h"

#ifdef _WIN32
#include <windows.h>
#endif

/* Prepara a console do Windows para UTF-8 e sequencias de controle ANSI. */
void terminal_iniciar(void)
{
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;

    SetConsoleOutputCP(65001); /* UTF-8 na saida */
    SetConsoleCP(65001);       /* UTF-8 na entrada */
    if (GetConsoleMode(h, &modo))
        SetConsoleMode(h, modo | 0x0004); /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
#endif
}

/* Emite o comando ANSI que limpa a tela e reposiciona o cursor. */
void terminal_limpar(void)
{
    printf("\033[2J\033[H");
    fflush(stdout);
}

/* Espera Enter para o usuario ler a tela atual e depois limpa o terminal. */
void terminal_pausar(void)
{
    int caractere;

    printf("\nPressione Enter para continuar...");
    fflush(stdout);
    while ((caractere = getchar()) != '\n' && caractere != EOF)
    {
    }
    terminal_limpar();
}

/* Le um inteiro validado no intervalo pedido e descarta o restante da linha. */
int ler_int(const char *msg, int min, int max)
{
    int v;

    for (;;)
    {
        printf("%s", msg);
        if (scanf("%d", &v) == 1 && v >= min && v <= max)
        {
            while (getchar() != '\n')
            {
            }
            terminal_limpar();
            return v;
        }
        while (getchar() != '\n')
        {
        }
        printf("Valor invalido (%d a %d).\n", min, max);
    }
}

/* Aceita somente zero ou os tipos de dado permitidos para dano. */
static int ler_dado_dano(const char *mensagem)
{
    int lados;

    for (;;)
    {
        lados = ler_int(mensagem, 0, DADO_D12);
        if (lados == 0 || lados == DADO_D4 || lados == DADO_D6 ||
            lados == DADO_D8 || lados == DADO_D10 || lados == DADO_D12)
            return lados;
        printf("Use 0, d4, d6, d8, d10 ou d12.\n");
    }
}

/* Traduz o tipo interno do combatente para o rotulo exibido no combate. */
static const char *combate_tipo_nome(int tipo)
{
    return tipo == COMBATENTE_MONSTRO ? "Monstro" : "Jogador";
}

/* Evita que a mesma ficha persistida entre duas vezes na partida. */
static int combate_ficha_ja_adicionada(const struct Combatente cs[], int qtd,
                                      int tipo, int indice_ficha)
{
    int i;

    for (i = 0; i < qtd; i++)
    {
        if (cs[i].tipo == tipo && cs[i].indice_ficha == indice_ficha)
            return 1;
    }
    return 0;
}

/* Confere limites e indices de recursos antes de copiar uma ficha ao combate. */
static int combate_recursos_validos(int tipo, const int magias[], int qtd_magias,
                                    const int itens[], int qtd_itens,
                                    int catalogo_magias, int catalogo_itens)
{
    int i;

    if (qtd_magias < 0 || qtd_magias > MAX_MAGIAS_COMBATENTE ||
        qtd_itens < 0 || qtd_itens > MAX_ITENS_COMBATENTE)
        return 0;
    if (tipo == COMBATENTE_MONSTRO)
    {
        if (qtd_magias > MAX_MAGIAS_MONSTRO ||
            qtd_itens > MAX_ITENS_MONSTRO)
            return 0;
    }
    else if (tipo == COMBATENTE_JOGADOR &&
             qtd_magias + qtd_itens > MAX_RECURSOS_PERSONAGEM)
        return 0;
    else if (tipo != COMBATENTE_JOGADOR)
        return 0;
    for (i = 0; i < qtd_magias; i++)
    {
        if (magias[i] < 0 || magias[i] >= catalogo_magias)
            return 0;
    }
    for (i = 0; i < qtd_itens; i++)
    {
        if (itens[i] < 0 || itens[i] >= catalogo_itens)
            return 0;
    }
    return 1;
}

/* Valida uma ficha e cria sua copia temporaria na lista de combatentes. */
static int combate_adicionar_ficha(struct Combatente cs[], int *qtd,
                                   int tipo, int indice_ficha, const char *nome,
                                   int pv_max, int ataque,
                                   const int magias[], int qtd_magias,
                                   const int itens[], int qtd_itens,
                                   int catalogo_magias, int catalogo_itens)
{
    struct Combatente *novo;
    int i;

    if (*qtd >= MAX_COMBATENTES)
    {
        printf("%sLimite de combatentes da sessao atingido.%s\n",
               COR_VERMELHO, COR_RESET);
        return 0;
    }
    if (combate_ficha_ja_adicionada(cs, *qtd, tipo, indice_ficha))
    {
        printf("%sEssa ficha ja foi adicionada a sessao.%s\n",
               COR_AMARELO, COR_RESET);
        return 0;
    }
    if (pv_max <= 0 ||
        !combate_recursos_validos(tipo, magias, qtd_magias, itens, qtd_itens,
                                  catalogo_magias, catalogo_itens))
    {
        printf("%sA ficha tem PV, limites ou indices de magia/item invalidos. "
               "Confira os catalogos cadastrados.%s\n",
               COR_VERMELHO, COR_RESET);
        return 0;
    }

    novo = &cs[*qtd];
    memset(novo, 0, sizeof(*novo));
    novo->codigo = *qtd + 1;
    novo->indice_ficha = indice_ficha;
    novo->tipo = tipo;
    novo->pv_max = pv_max;
    novo->ataque = ataque;
    novo->pv_atual = pv_max;
    snprintf(novo->nome, sizeof(novo->nome), "%s", nome);
    novo->qtd_magias = qtd_magias;
    novo->qtd_itens = qtd_itens;
    for (i = 0; i < qtd_magias; i++)
        novo->magias[i] = magias[i];
    for (i = 0; i < qtd_itens; i++)
        novo->itens[i] = itens[i];
    (*qtd)++;
    printf("%s foi adicionado a sessao.\n", nome);
    return 1;
}

/* Rola iniciativa d20 para todos e os ordena do maior resultado ao menor. */
static void combate_iniciativa_ordenar(struct Combatente cs[], int qtd)
{
    int i;
    int j;

    for (i = 0; i < qtd; i++)
        cs[i].iniciativa = dado_rolar_visual(DADO_D20);

    for (i = 1; i < qtd; i++)
    {
        struct Combatente atual = cs[i];
        j = i - 1;
        while (j >= 0 && cs[j].iniciativa < atual.iniciativa)
        {
            cs[j + 1] = cs[j];
            j--;
        }
        cs[j + 1] = atual;
    }
}

/* Informa se ainda ha pelo menos um personagem e um monstro vivos. */
static int combate_luta_ativa(const struct Combatente cs[], int qtd)
{
    int jogadores = 0;
    int monstros = 0;
    int i;

    for (i = 0; i < qtd; i++)
    {
        if (cs[i].pv_atual <= 0)
            continue;
        if (cs[i].tipo == COMBATENTE_MONSTRO)
            monstros++;
        else
            jogadores++;
    }
    return jogadores > 0 && monstros > 0;
}

/* Desenha a barra colorida de PV atual do combatente. */
static void combate_mostrar_vida(const struct Combatente *c)
{
    int preenchido;
    int i;
    const char *cor;

    preenchido = c->pv_max > 0 ? c->pv_atual * 16 / c->pv_max : 0;
    if (c->pv_atual > 0 && preenchido == 0)
        preenchido = 1;
    if (preenchido > 16)
        preenchido = 16;
    if (c->pv_atual * 4 <= c->pv_max)
        cor = COR_VERMELHO;
    else if (c->pv_atual * 2 <= c->pv_max)
        cor = COR_AMARELO;
    else
        cor = COR_VERDE;

    printf("%s[", cor);
    for (i = 0; i < 16; i++)
        putchar(i < preenchido ? '#' : '.');
    printf("]%s %d/%d", COR_RESET, c->pv_atual, c->pv_max);
}

/* Mostra rodada, turno ativo, lista de combatentes, PV e comandos disponiveis. */
static void combate_tela_sessao(const struct Combatente cs[], int qtd,
                                int turno_atual, int rodada,
                                const struct HistoricoTurnos *historico)
{
    int i;

    terminal_limpar();
    printf("%sSESSAO DE JOGO%s\n\n", COR_CIANO, COR_RESET);
    printf("%sCOMBATE | Rodada %d%s\n", COR_NEGRITO COR_AMARELO,
           rodada, COR_RESET);
    printf("Turno de: %s%s%s\n\n", COR_NEGRITO,
           cs[turno_atual].nome, COR_RESET);
    printf("   #  Ini Nome                         Tipo      Vida\n");
    printf("   -----------------------------------------------------------\n");
    for (i = 0; i < qtd; i++)
    {
        printf("%s%c %2d  %2d %-28.28s %-9s ",
               i == turno_atual ? COR_AMARELO : COR_RESET,
               i == turno_atual ? '>' : ' ',
               cs[i].codigo, cs[i].iniciativa, cs[i].nome,
               combate_tipo_nome(cs[i].tipo));
        combate_mostrar_vida(&cs[i]);
        printf("%s\n", COR_RESET);
    }
    if (historico->qtd > 0)
    {
        const struct TurnoCombate *ultimo =
            &historico->turnos[historico->qtd - 1];
        if (ultimo->cura_total > 0)
            printf("\nUltima acao: cura %d PV.\n", ultimo->cura_total);
        else if (ultimo->dano_total > 0)
            printf("\nUltima acao: dano %d PV.\n", ultimo->dano_total);
    }
    printf("\nEnter proximo turno | b ataque | i item | m magia\n");
    printf("dano ID VALOR | cura ID VALOR | d d20 | q sair\n");
}

/* Localiza um combatente pelo identificador usado nos comandos de combate. */
static struct Combatente *combate_buscar_codigo(struct Combatente cs[],
                                                int qtd, int codigo)
{
    int i;

    for (i = 0; i < qtd; i++)
    {
        if (cs[i].codigo == codigo)
            return &cs[i];
    }
    return NULL;
}

/* Solicita um alvo vivo e impede escolher o proprio atacante quando vedado. */
static int combate_escolher_alvo(struct Combatente cs[], int qtd,
                                 int atacante, int permitir_proprio)
{
    int i;
    int encontrou;

    for (;;)
    {
        encontrou = 0;
        printf("\nAlvos vivos:\n");
        for (i = 0; i < qtd; i++)
        {
            if (cs[i].pv_atual <= 0 ||
                (!permitir_proprio && cs[i].codigo == atacante))
                continue;
            printf("[%d] %s (%d/%d PV)\n", cs[i].codigo, cs[i].nome,
                   cs[i].pv_atual, cs[i].pv_max);
            encontrou = 1;
        }
        if (!encontrou)
            return -1;

        i = ler_int("Codigo do alvo > ", 1, MAX_COMBATENTES);
        {
            struct Combatente *alvo = combate_buscar_codigo(cs, qtd, i);
            if (alvo != NULL && alvo->pv_atual > 0 &&
                (permitir_proprio || alvo->codigo != atacante))
                return alvo->codigo;
        }
        printf("%sAlvo invalido ou derrotado.%s\n", COR_AMARELO, COR_RESET);
    }
}

/* Escolhe um item do atacante, pede o alvo e registra seu efeito no historico. */
static int combate_usar_item(struct HistoricoTurnos *historico,
                             struct Combatente cs[], int qtd, int partida,
                             struct Combatente *atacante,
                             const struct objetos itens[])
{
    int i;
    int escolha;
    int indice;
    int alvo;
    int efeito;

    if (atacante->qtd_itens <= 0)
    {
        printf("Este combatente nao tem itens selecionados.\n");
        return 0;
    }
    printf("\nItens de %s:\n", atacante->nome);
    for (i = 0; i < atacante->qtd_itens; i++)
    {
        int lados;
        int quantidade;

        indice = atacante->itens[i];
        efeito = item_efeito(&itens[indice]);
        printf("[%d] %s - %s", i + 1, itens[indice].nome,
               efeito_nome(efeito));
        if (efeito == EFEITO_DANO)
        {
            printf(" | base %d", itens[indice].dano_base > 0
                                      ? itens[indice].dano_base
                                      : itens[indice].valor_base);
            lados = itens[indice].dado_dano > 0
                        ? itens[indice].dado_dano
                        : itens[indice].dado;
            quantidade = itens[indice].qtd_dados > 0
                              ? itens[indice].qtd_dados
                              : (lados > 0 ? 1 : 0);
            if (quantidade > 0)
                printf(" + %dd%d", quantidade, lados);
        }
        if (itens[indice].tipo == ITEM_ARMA && itens[indice].lendaria)
            printf(" | d100");
        printf("\n");
    }
    escolha = ler_int("Escolha o item > ", 1, atacante->qtd_itens) - 1;
    indice = atacante->itens[escolha];
    efeito = item_efeito(&itens[indice]);
    alvo = combate_escolher_alvo(cs, qtd, atacante->codigo,
                                 efeito == EFEITO_CURA);
    if (alvo < 0)
        return 0;
    return turno_registrar(historico, cs, qtd, partida, atacante->codigo,
                           alvo, ORIGEM_ITEM, indice, DADO_D6);
}

/* Escolhe uma magia do atacante, pede o alvo e registra seu efeito. */
static int combate_usar_magia(struct HistoricoTurnos *historico,
                              struct Combatente cs[], int qtd, int partida,
                              struct Combatente *atacante,
                              const struct dados magias[])
{
    int i;
    int escolha;
    int indice;
    int alvo;
    int efeito;

    if (atacante->qtd_magias <= 0)
    {
        printf("Este combatente nao tem magias selecionadas.\n");
        return 0;
    }
    printf("\nMagias de %s:\n", atacante->nome);
    for (i = 0; i < atacante->qtd_magias; i++)
    {
        indice = atacante->magias[i];
        printf("[%d] %s - %s%s\n", i + 1, magias[indice].nome,
               efeito_nome(magias[indice].efeito),
               magias[indice].circulo == 4 ? " (ataque d100)" : "");
    }
    escolha = ler_int("Escolha a magia > ", 1, atacante->qtd_magias) - 1;
    indice = atacante->magias[escolha];
    efeito = magias[indice].efeito;
    alvo = combate_escolher_alvo(cs, qtd, atacante->codigo,
                                 efeito == EFEITO_CURA);
    if (alvo < 0)
        return 0;
    return turno_registrar(historico, cs, qtd, partida, atacante->codigo,
                           alvo, ORIGEM_MAGIA, indice, DADO_D6);
}

/* Lista personagens cadastrados e inclui a ficha escolhida na partida. */
static int combate_incluir_personagem(struct Combatente cs[], int *qtd,
                                      const struct Personagem personagens[],
                                      int qtd_personagens, int qtd_magias,
                                      int qtd_itens)
{
    int i;
    int escolha;
    const struct Personagem *ficha;

    if (qtd_personagens <= 0)
    {
        printf("Nenhum personagem cadastrado em storage/personagens.txt.\n");
        return 0;
    }
    printf("\nPersonagens cadastrados:\n");
    for (i = 0; i < qtd_personagens; i++)
        printf("[%d] %s - %d PV - Ataque %d%s\n", i + 1,
               personagens[i].nome, personagens[i].pv_max,
               personagens[i].ataque,
               combate_ficha_ja_adicionada(cs, *qtd, COMBATENTE_JOGADOR, i)
                   ? " (ja adicionado)"
                   : "");
    escolha = ler_int("Escolha o personagem > ", 1, qtd_personagens) - 1;
    ficha = &personagens[escolha];
    return combate_adicionar_ficha(cs, qtd, COMBATENTE_JOGADOR, escolha,
                                   personagens[escolha].nome,
                                   personagens[escolha].pv_max,
                                   personagens[escolha].ataque,
                                   personagens[escolha].magias,
                                   personagens[escolha].qtd_magias,
                                   personagens[escolha].itens,
                                   ficha->qtd_itens,
                                   qtd_magias, qtd_itens);
}

/* Lista monstros cadastrados e inclui a ficha escolhida na partida. */
static int combate_incluir_monstro(struct Combatente cs[], int *qtd,
                                   const struct Monstro monstros[],
                                   int qtd_monstros, int qtd_magias,
                                   int qtd_itens)
{
    int i;
    int escolha;

    if (qtd_monstros <= 0)
    {
        printf("Nenhum monstro cadastrado em storage/monstros.txt.\n");
        return 0;
    }
    printf("\nMonstros cadastrados:\n");
    for (i = 0; i < qtd_monstros; i++)
        printf("[%d] %s - %d PV - Ataque %d%s\n", i + 1,
               monstros[i].nome, monstros[i].pv_max, monstros[i].ataque,
               combate_ficha_ja_adicionada(cs, *qtd, COMBATENTE_MONSTRO, i)
                   ? " (ja adicionado)"
                   : "");
    escolha = ler_int("Escolha o monstro > ", 1, qtd_monstros) - 1;
    return combate_adicionar_ficha(cs, qtd, COMBATENTE_MONSTRO, escolha,
                                   monstros[escolha].nome,
                                   monstros[escolha].pv_max,
                                   monstros[escolha].ataque,
                                   monstros[escolha].magias,
                                   monstros[escolha].qtd_magias,
                                   monstros[escolha].itens,
                                   monstros[escolha].qtd_itens,
                                   qtd_magias, qtd_itens);
}

/* Salva o historico, gera CSV e persiste o mapa dos combatentes da partida. */
static void combate_salvar_historico(const struct HistoricoTurnos *historico,
                                     int partida,
                                     const struct Combatente combatentes[],
                                     int qtd_combatentes)
{
    char arquivo_dados[80];
    char arquivo_relatorio[80];
    char arquivo_combatentes[80];

    snprintf(arquivo_dados, sizeof(arquivo_dados),
             "storage/turnos_%d.dat", partida);
    snprintf(arquivo_relatorio, sizeof(arquivo_relatorio),
             "storage/turnos_%d.txt", partida);
    snprintf(arquivo_combatentes, sizeof(arquivo_combatentes),
             "storage/combatentes_%d.txt", partida);
    if (!turno_salvar(historico, arquivo_dados))
        printf("%sNao foi possivel salvar %s.%s\n",
               COR_VERMELHO, arquivo_dados, COR_RESET);
    else
        printf("%sHistorico salvo em %s.%s\n",
               COR_VERDE, arquivo_dados, COR_RESET);
    turno_relatorio_txt(historico, arquivo_relatorio);
    if (!relatorio_combatentes_salvar(arquivo_combatentes, combatentes,
                                      qtd_combatentes))
        printf("%sNao foi possivel salvar o mapa de combatentes em %s.%s\n",
               COR_VERMELHO, arquivo_combatentes, COR_RESET);
    else
        printf("%sMapa de combatentes salvo em %s.%s\n",
               COR_VERDE, arquivo_combatentes, COR_RESET);
}

/* Monta a partida, executa turnos ate o fim ou saida e persiste o resultado. */
static void combate_jogar(void)
{
    struct Personagem personagens[MAX_COMBATENTES] = {0};
    struct Monstro monstros[MAX_COMBATENTES] = {0};
    struct Combatente cs[MAX_COMBATENTES] = {0};
    struct dados magias[MAX_MAGIAS_COMBATENTE] = {0};
    struct objetos itens[MAX_ITENS_COMBATENTE] = {0};
    struct HistoricoTurnos historico = {0};
    int qtd_personagens;
    int qtd_monstros;
    int qtd_magias;
    int qtd_itens;
    int qtd_combatentes = 0;
    int codigo_partida;
    int opcao;
    int turno_atual = 0;
    int rodada = 1;
    int iniciado = 0;
    char comando[128];
    char operacao[16];
    char mensagem[160] = "";
    int i;

    qtd_magias = magias_carregar(magias, MAX_MAGIAS_COMBATENTE,
                                 "storage/magias.txt");
    if (qtd_magias < 0)
    {
        printf("%sNao foi possivel ler storage/magias.txt.%s\n",
               COR_AMARELO, COR_RESET);
        qtd_magias = 0;
    }
    qtd_itens = itens_carregar(itens, MAX_ITENS_COMBATENTE, "storage/itens.txt");
    if (qtd_itens < 0)
    {
        printf("%sNao foi possivel ler storage/itens.txt.%s\n",
               COR_AMARELO, COR_RESET);
        qtd_itens = 0;
    }
    turno_catalogo_magias(magias, qtd_magias);
    turno_catalogo_itens(itens, qtd_itens);

    qtd_personagens = personagens_carregar(personagens, MAX_COMBATENTES);
    if (qtd_personagens < 0)
    {
        printf("%sNao foi possivel ler storage/personagens.txt. "
               "Cadastre personagens pela opcao 1.%s\n",
               COR_AMARELO, COR_RESET);
        qtd_personagens = 0;
    }
    qtd_monstros = monstros_carregar(monstros, MAX_COMBATENTES);
    if (qtd_monstros < 0)
    {
        printf("%sNao foi possivel ler storage/monstros.txt. "
               "Cadastre monstros pela opcao 1.%s\n",
               COR_AMARELO, COR_RESET);
        qtd_monstros = 0;
    }
    if (qtd_personagens == 0 && qtd_monstros == 0)
    {
        printf("%sCadastre pelo menos um personagem e um monstro antes do combate.%s\n",
               COR_AMARELO, COR_RESET);
        return;
    }

    printf("\n%s=== Preparar sessao de combate ===%s\n",
           COR_NEGRITO COR_CIANO, COR_RESET);
    codigo_partida = ler_int("Codigo da partida (1-999999): ", 1, 999999);
    while (!iniciado)
    {
        terminal_limpar();
        printf("%sSESSAO DE JOGO%s\n", COR_CIANO, COR_RESET);
        printf("\nCombatentes adicionados: %d/%d\n", qtd_combatentes,
               MAX_COMBATENTES);
        for (i = 0; i < qtd_combatentes; i++)
            printf("[%d] %s - %s - %d PV - Ataque %d\n", cs[i].codigo,
                   cs[i].nome, combate_tipo_nome(cs[i].tipo), cs[i].pv_max,
                   cs[i].ataque);
        printf("\n[1] Adicionar personagem cadastrado\n");
        printf("[2] Adicionar monstro cadastrado\n");
        printf("[3] Iniciar combate\n");
        printf("[4] Voltar\n");
        opcao = ler_int("Opcao > ", 1, 4);
        if (opcao == 1)
            combate_incluir_personagem(cs, &qtd_combatentes, personagens,
                                       qtd_personagens, qtd_magias, qtd_itens);
        else if (opcao == 2)
            combate_incluir_monstro(cs, &qtd_combatentes, monstros,
                                    qtd_monstros, qtd_magias, qtd_itens);
        else if (opcao == 3)
        {
            if (!combate_luta_ativa(cs, qtd_combatentes))
                printf("%sAdicione ao menos um personagem e um monstro vivos.%s\n",
                       COR_AMARELO, COR_RESET);
            else
                iniciado = 1;
        }
        else
            return;

        if (!iniciado && opcao != 4)
        {
            printf("\nPressione Enter para continuar...");
            while (getchar() != '\n')
            {
            }
        }
    }

    if (!sessao_iniciar(codigo_partida))
    {
        printf("%sNao foi possivel iniciar esta sessao com esse codigo.%s\n",
               COR_VERMELHO, COR_RESET);
        return;
    }
    dado_modo_animacao(1);
    combate_iniciativa_ordenar(cs, qtd_combatentes);
    historico.proximo_codigo = 1;
    while (combate_luta_ativa(cs, qtd_combatentes))
    {
        struct Combatente *atacante = &cs[turno_atual];
        int alvo;
        int registrado;
        int lidos;

        if (atacante->pv_atual <= 0)
        {
            turno_atual++;
            if (turno_atual >= qtd_combatentes)
            {
                turno_atual = 0;
                rodada++;
            }
            continue;
        }

        combate_tela_sessao(cs, qtd_combatentes, turno_atual, rodada, &historico);
        if (mensagem[0] != '\0')
            printf("%s\n", mensagem);
        printf("\n> ");
        if (fgets(comando, sizeof(comando), stdin) == NULL)
            break;
        comando[strcspn(comando, "\r\n")] = '\0';

        if (comando[0] == '\0')
        {
            turno_atual++;
            if (turno_atual >= qtd_combatentes)
            {
                turno_atual = 0;
                rodada++;
            }
            mensagem[0] = '\0';
            continue;
        }
        if (strcmp(comando, "q") == 0 || strcmp(comando, "Q") == 0)
            break;
        if (strcmp(comando, "d") == 0 || strcmp(comando, "D") == 0)
        {
            snprintf(mensagem, sizeof(mensagem), "d20: %d",
                     dado_rolar_visual(DADO_D20));
            continue;
        }
        if (strcmp(comando, "b") == 0 || strcmp(comando, "B") == 0)
        {
            alvo = combate_escolher_alvo(cs, qtd_combatentes,
                                         atacante->codigo, 0);
            registrado = alvo < 0
                             ? 0
                             : turno_registrar(&historico, cs,
                                               qtd_combatentes, codigo_partida,
                                               atacante->codigo, alvo,
                                               ORIGEM_BASICO, -1, DADO_D6);
            snprintf(mensagem, sizeof(mensagem), "%s",
                     registrado > 0 ? "Ataque basico registrado."
                                    : "Ataque basico nao registrado.");
            continue;
        }
        if (strcmp(comando, "i") == 0 || strcmp(comando, "I") == 0)
        {
            registrado = combate_usar_item(&historico, cs, qtd_combatentes,
                                           codigo_partida, atacante, itens);
            snprintf(mensagem, sizeof(mensagem), "%s",
                     registrado > 0 ? "Uso do item registrado."
                                    : "Uso do item nao registrado.");
            continue;
        }
        if (strcmp(comando, "m") == 0 || strcmp(comando, "M") == 0)
        {
            registrado = combate_usar_magia(&historico, cs, qtd_combatentes,
                                            codigo_partida, atacante, magias);
            snprintf(mensagem, sizeof(mensagem), "%s",
                     registrado > 0 ? "Uso da magia registrado."
                                    : "Uso da magia nao registrado.");
            continue;
        }

        lidos = sscanf(comando, "%15s %d %d", operacao, &i, &alvo);
        if (lidos == 3 && (strcmp(operacao, "dano") == 0 ||
                           strcmp(operacao, "cura") == 0) && alvo >= 0)
        {
            struct Combatente *alvo_cs = combate_buscar_codigo(cs,
                                                               qtd_combatentes, i);
            int efeito = strcmp(operacao, "dano") == 0
                             ? EFEITO_DANO
                             : EFEITO_CURA;
            registrado = alvo_cs == NULL
                             ? 0
                             : turno_registrar_manual(&historico, cs,
                                                      qtd_combatentes,
                                                      codigo_partida,
                                                      atacante->codigo,
                                                      alvo_cs->codigo,
                                                      efeito, alvo);
            snprintf(mensagem, sizeof(mensagem), "%s",
                     registrado > 0 ? "Alteracao de PV registrada."
                                    : "Alteracao de PV nao registrada.");
            continue;
        }
        snprintf(mensagem, sizeof(mensagem),
                 "Comando invalido. Use Enter, b, i, m, dano ID VALOR, cura ID VALOR, d ou q.");
    }

    if (!combate_luta_ativa(cs, qtd_combatentes))
    {
        if (!sessao_finalizar(codigo_partida))
            printf("%sNao foi possivel marcar a sessao como finalizada.%s\n",
                   COR_VERMELHO, COR_RESET);
        for (i = 0; i < qtd_combatentes; i++)
        {
            if (cs[i].pv_atual > 0)
            {
                printf("\n%sVitoria do lado: %s%s\n",
                       COR_VERDE, combate_tipo_nome(cs[i].tipo), COR_RESET);
                break;
            }
        }
    }
    else
        printf("\nSessao de combate encerrada.\n");

    combate_salvar_historico(&historico, codigo_partida, cs,
                             qtd_combatentes);
    dado_modo_animacao(0);
}

/* Inicializa o terminal e encaminha as escolhas do menu para cada modulo. */
int main()
{

    terminal_iniciar();
    srand((unsigned)time(NULL));

    int opcao_menu = 0;

    do
    {
        printf("Sistema de Gerenciamento de RPG\n\n");

        printf("Menu Inicial:\n");
        printf("[1] Cadastro de Personagem / Monstros\n");
        printf("[2] Criacao Magias/Itens/etc\n");
        printf("[3] Informacoes de personagens e monstros\n");
        printf("[4] Gerenciar Partida\n");
        printf("[5] Listar sessoes\n");
        printf("[6] Fechar Programa\n");
        printf("[7] Relatorios\n");
        opcao_menu = ler_int("Escolha > ", 1, 7);

        switch (opcao_menu)
        {
        /* Abre as opcoes de cadastro e atribuicao de recursos das fichas. */
        case 1:
        {
            int opcao_criatura;

            printf("\nCadastro de fichas\n");
            printf("[1] Adicionar personagem\n");
            printf("[2] Adicionar monstro\n");
            printf("[3] Atribuir itens/magias a ficha\n");
            printf("[4] Voltar\n");
            opcao_criatura = ler_int("Opcao > ", 1, 4);
            if (opcao_criatura == 1)
                personagem();
            else if (opcao_criatura == 2)
                monstro();
            else if (opcao_criatura == 3)
                criatura_atribuir_recursos();
            break;
        }
        /* Abre os fluxos de criacao dos catalogos de magias e itens. */
        case 2:
        {
            int opcao_criacao;

            printf("--- Sistema de Criacao ---");
            printf("\nSelecione o que deseja criar:\n");
            printf("[1] Magia\n");
            printf("[2] Iten\n");
            opcao_criacao = ler_int("> ", 1, 2);
            switch (opcao_criacao)
            {
            /* Coleta, confirma e grava cada magia informada pelo usuario. */
            case 1:
            {

                int qtd = 0;

                printf("--- Criacao de Magia ---");
                printf("\nInforme quantas magias deseja cadastras\n");
                scanf("%d", &qtd);
                getchar();
                terminal_limpar();

                struct dados *magics;

                magics = (struct dados *)calloc(qtd, sizeof(struct dados));

                if (magics == NULL)
                {
                    printf("Erro para alocar memoria.\n");
                    exit(1);
                }

                int i;

                for (i = 0; i < qtd; i++)
                {

                    printf("\n---Magia %d ---\n", i + 1);

                    printf("Nome: ");
                    fgets(magics[i].nome, sizeof(magics[i].nome), stdin);
                    magics[i].nome[strcspn(magics[i].nome, "\r\n")] = '\0';

                    printf("\nInforme o tipo da Magia:\n");
                    printf("[1] Sangue\n");
                    printf("[2] Morte\n");
                    printf("[3] Conhecimento\n");
                    printf("[4] Energia\n");
                    printf("[5] Medo\n");
                    printf("> ");
                    scanf("%d", &magics[i].tipo);
                    terminal_limpar();

                    printf("Informe o circulo de conjuração:\n");
                    printf("[1] [2] [3] [4]\n");
                    printf("> ");
                    scanf("%d", &magics[i].circulo);
                    terminal_limpar();

                    printf("\nInforme metodo de conjuracao\n");
                    printf("[1] Padrao\n");
                    printf("[2] Movimento\n");
                    printf("[3] Completo\n");
                    printf("[4] Livre\n");
                    printf("[5] Reacao\n");
                    printf("> ");
                    scanf("%d", &magics[i].conjuracao);
                    terminal_limpar();

                    printf("Informe o alvo da conjuracao:\n");
                    printf("[1] Um ser\n");
                    printf("[2] Um objeto\n");
                    printf("> ");
                    scanf("%d", &magics[i].alvo);
                    terminal_limpar();

                    printf("Informe o Efeito da magia:\n");
                    printf("[1] Dano\n");
                    printf("[2] Cura\n");
                    printf("[3] Aprimoramento\n");
                    printf("[4] Controle\n");
                    printf("[5] Sensorial\n");
                    printf("[6] Invocacao\n");
                    scanf("%d", &magics[i].efeito);
                    terminal_limpar();

                    printf("Informe o valor base de dano/cura da magia:\n");
                    scanf("%d", &magics[i].valor_base);
                    terminal_limpar();

                    magics[i].dano_base = magics[i].valor_base;

                    // Mostra as Informações para o usuario poder ver o que colocou:
                    printf("\nVerifique as Infos da Magia:\n");
                    printf("Nome: %s\n", magics[i].nome);
                    switch (magics[i].tipo)
                    {
                    case 1:
                        printf("Tipo: Sangue\n");
                        break;
                    /* Coleta, confirma e grava cada item informado pelo usuario. */
                    case 2:
                        printf("Tipo: Morte\n");
                        break;
                    case 3:
                        printf("Tipo: Conhecimento\n");
                        break;
                    case 4:
                        printf("Tipo: Energia\n");
                        break;
                    case 5:
                        printf("Tipo: Medo\n");
                        break;
                    }
                    switch (magics[i].circulo)
                    {
                    case 1:
                        printf("Circulo: 1 Rituais iniciais\n");
                        break;
                    case 2:
                        printf("Circulo: 2 Rituais intermediários\n");
                        break;
                    case 3:
                        printf("Circulo: 3 Rituais avançados\n");
                        break;
                    case 4:
                        printf("Circulo: 4 Rituais de altíssimo poder\n");
                        break;
                    }
                    switch (magics[i].conjuracao)
                    {
                    case 1:
                        printf("Conjuracao: Padrao\n");
                        break;
                    case 2:
                        printf("Conjuracao: Movimento\n");
                        break;
                    case 3:
                        printf("Conjuracao: Completo\n");
                        break;
                    case 4:
                        printf("Conjuracao: Livre\n");
                        break;
                    case 5:
                        printf("Conjuracao: Reacao\n");
                        break;
                    }
                    switch (magics[i].alvo)
                    {
                    case 1:
                        printf("Alvo: Um ser\n");
                        break;
                    case 2:
                        printf("Alvo: Um objeto\n");
                        break;
                    }
                    switch (magics[i].efeito)
                    {
                    case 1:
                        printf("Efeito: Dano\n");
                        break;
                    case 2:
                        printf("Efeito: Cura\n");
                        break;
                    case 3:
                        printf("Efeito: Aprimoramento\n");
                        break;
                    case 4:
                        printf("Efeito: Controle\n");
                        break;
                    case 5:
                        printf("Efeito: Sensorial\n");
                        break;
                    case 6:
                        printf("Efeito: Invocacao\n");
                        break;
                    }
                    printf("Dano-base da magia: %d\n", magics[i].valor_base);

                    // Pergunta ao usuario se esta tudo em ordem:
                    int select = 0;
                    printf("As informacoes das magias esta correto?\n");
                    printf("[1] sim\n");
                    printf("[2] Nao\n");
                    select = ler_int("> ", 1, 2);

                    switch (select)
                    {
                    case 1:
                        printf("Salvando em storage/magias.txt\n");
                        break;
                    case 2:
                        printf("Cadastro cancelado para esta magia. Digite novamente.\n");
                        i--;
                        break;
                    }
                }

                Cr_magia(qtd, magics);
                free(magics);
                break;
            }
            case 2:
            {
                int qtd = 0;

                printf("\n--- Criacao de Itens ---\n");
                printf("Informe quantos itens deseja cadastrar:\n");
                scanf("%d", &qtd);
                getchar();
                terminal_limpar();

                struct objetos *iten;

                iten = (struct objetos *)calloc(qtd, sizeof(struct objetos));

                if (iten == NULL)
                {
                    printf("Erro ao alocar memoria");
                    exit(1);
                }

                int i;

                for (i = 0; i < qtd; i++)
                {
                    printf("\n--- Iten %d ---\n", i + 1);

                    printf("Nome: ");
                    fgets(iten[i].nome, sizeof(iten[i].nome), stdin);
                    iten[i].nome[strcspn(iten[i].nome, "\r\n")] = '\0';

                    printf("\nInforme o tipo do Iten:\n");
                    printf("[1] Arma\n");
                    printf("[2] Protecao\n");
                    printf("[3] Acessorio\n");
                    printf("[4] Paranormal\n");
                    printf(">");
                    scanf("%d", &iten[i].tipo);
                    getchar();
                    terminal_limpar();
                    if (iten[i].tipo == ITEM_ARMA)
                        iten[i].lendaria = ler_int("Arma lendaria? [0] nao [1] sim: ", 0, 1);

                    printf("Informe o Efeito do iten:\n");
                    printf("[1] Dano\n");
                    printf("[2] Cura\n");
                    printf("[3] Aprimoramento\n");
                    printf("[4] Controle\n");
                    printf("[5] Sensorial\n");
                    printf("[6] Invocacao\n");
                    printf("[0] Sem efeito\n");
                    printf(">");
                    scanf("%d", &iten[i].efeito);
                    terminal_limpar();

                    printf("Informe o valor base de dano/cura do item:\n");
                    scanf("%d", &iten[i].valor_base);
                    terminal_limpar();

                    iten[i].dano_base = iten[i].valor_base;
                    printf("Dado de dano do item (0, 4, 6, 8, 10 ou 12):\n");
                    iten[i].dado = ler_dado_dano("> ");
                    iten[i].dado_dano = iten[i].dado;
                    if (iten[i].dado > 0)
                        iten[i].qtd_dados = ler_int("Quantidade de dados: ", 1, 100);

                    printf("\nVerifique as Infos do Iten:\n");
                    printf("Nome: %s\n", iten[i].nome);
                    if (iten[i].tipo == ITEM_ARMA)
                        printf("Arma: %s\n", iten[i].lendaria ? "Lendaria (usa d100)" : "Comum (usa d20)");
                    switch (iten[i].tipo)
                    {
                    case 1:
                        printf("Tipo: Arma\n");
                        break;
                    case 2:
                        printf("Tipo: Protecao\n");
                        break;
                    case 3:
                        printf("Tipo: Acessorio\n");
                        break;
                    case 4:
                        printf("Tipo: Paranormal\n");
                        break;
                    }
                    switch (iten[i].efeito)
                    {
                    case 1:
                        printf("Efeito: Dano\n");
                        break;
                    case 2:
                        printf("Efeito: Cura\n");
                        break;
                    case 3:
                        printf("Efeito: Aprimoramento\n");
                        break;
                    case 4:
                        printf("Efeito: Controle\n");
                        break;
                    case 5:
                        printf("Efeito: Sensorial\n");
                        break;
                    case 6:
                        printf("Efeito: Invocacao\n");
                        break;
                    default:
                        printf("Efeito: Sem efeito\n");
                        break;
                    }
                    printf("Valor base: %d | ", iten[i].valor_base);
                    if (iten[i].qtd_dados > 0)
                        printf("Dados de dano: %dd%d\n", iten[i].qtd_dados,
                               iten[i].dado_dano);
                    else
                        printf("Sem dados de dano\n");

                    int select = 0;
                    printf("As informacoes dos itens esta correto?\n");
                    printf("[1] sim\n");
                    printf("[2] Nao\n");
                    select = ler_int("> ", 1, 2);

                    switch (select)
                    {
                    case 1:
                        printf("Salvando em storage/itens.txt\n");
                        break;
                    case 2:
                        printf("Cadastro cancelado para este iten. Digite novamente.\n");
                        i--;
                        break;
                    }
                }

                Cr_iten(qtd, iten);
                free(iten);
                break;
            }
            }

            break;
        }
        case 3:
            criaturas_mostrar_informacoes();
            break;
        case 4:
            combate_jogar();
            break;
        case 5:
            sessoes_listar();
            break;
        case 6:
            printf("Programa Encerrado...");
            exit(0);
        case 7:
            relatorios_menu();
            break;
        default:
            printf("Valor errado tente novamente\n");
            break;
        }

        terminal_pausar();
    } while (opcao_menu != 6);

    return 0;
}