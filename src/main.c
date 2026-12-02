#include <stdlib.h>
#include <stdio.h>
#include "../include/modelos.h"
#include "../include/magias.h"
#include "../include/itens.h"
#include "../include/efeitos.h"
#include "../include/raiz.h"

#ifdef _WIN32
#include <windows.h>
#endif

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

void terminal_limpar(void)
{
    printf("\033[2J\033[H");
    fflush(stdout);
}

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
            return v;
        }
        while (getchar() != '\n')
        {
        }
        printf("Valor invalido (%d a %d).\n", min, max);
    }
}

static void ler_nome(const char *mensagem, char *destino, size_t capacidade)
{
    for (;;)
    {
        printf("%s", mensagem);
        if (fgets(destino, (int)capacidade, stdin) == NULL)
        {
            destino[0] = '\0';
            return;
        }
        destino[strcspn(destino, "\r\n")] = '\0';
        if (destino[0] != '\0')
            return;
        printf("O nome nao pode ficar vazio.\n");
    }
}

static void combate_jogar(void)
{
    struct Combatente cs[2] = {0};
    struct dados magias[MAX_MAGIAS_COMBATENTE] = {0};
    struct objetos itens[MAX_ITENS_COMBATENTE] = {0};
    struct HistoricoTurnos historico = {0};
    int qtd_magias;
    int qtd_itens;
    int codigo_partida;
    int acao;
    int dado;
    int registrado;
    char arquivo_dados[80];
    char arquivo_relatorio[80];

    qtd_magias = magias_carregar(magias, MAX_MAGIAS_COMBATENTE, "storage/magias.txt");
    if (qtd_magias < 0)
    {
        printf("%sNao foi possivel ler storage/magias.txt; a luta tera apenas ataques basicos.%s\n",
               COR_AMARELO, COR_RESET);
        qtd_magias = 0;
    }

    qtd_itens = itens_carregar(itens, MAX_ITENS_COMBATENTE, "storage/itens.txt");
    if (qtd_itens < 0)
    {
        printf("%sNao foi possivel ler storage/itens.txt; a luta tera apenas ataques basicos.%s\n",
               COR_AMARELO, COR_RESET);
        qtd_itens = 0;
    }

    turno_catalogo_magias(magias, qtd_magias);
    turno_catalogo_itens(itens, qtd_itens);

    printf("\n%s=== Nova luta ===%s\n", COR_NEGRITO COR_CIANO, COR_RESET);
    printf("As magias e os itens cadastrados ficam disponiveis para o jogador nesta luta.\n");
    codigo_partida = ler_int("Codigo da partida (1-999999): ", 1, 999999);
    ler_nome("Nome do personagem: ", cs[0].nome, sizeof(cs[0].nome));
    cs[0].codigo = 1;
    cs[0].tipo = COMBATENTE_JOGADOR;
    cs[0].pv_max = ler_int("PV maximos do personagem (1-999999): ", 1, 999999);
    cs[0].pv_atual = cs[0].pv_max;

    ler_nome("Nome do monstro: ", cs[1].nome, sizeof(cs[1].nome));
    cs[1].codigo = 2;
    cs[1].tipo = COMBATENTE_MONSTRO;
    cs[1].pv_max = ler_int("PV maximos do monstro (1-999999): ", 1, 999999);
    cs[1].pv_atual = cs[1].pv_max;

    cs[0].qtd_magias = qtd_magias;
    cs[0].qtd_itens = qtd_itens;
    for (acao = 0; acao < qtd_magias; acao++)
        cs[0].magias[acao] = acao;
    for (acao = 0; acao < qtd_itens; acao++)
        cs[0].itens[acao] = acao;

    historico.proximo_codigo = 1;
    while (cs[0].pv_atual > 0 && cs[1].pv_atual > 0)
    {
        printf("\n%s%s: %d/%d PV | %s%s: %d/%d PV%s\n",
               COR_VERDE, cs[0].nome, cs[0].pv_atual, cs[0].pv_max,
               COR_VERMELHO, cs[1].nome, cs[1].pv_atual, cs[1].pv_max,
               COR_RESET);
        printf("[1] Ataque basico\n");
        printf("[2] Usar magia (%d disponiveis)\n", qtd_magias);
        printf("[3] Usar item (%d disponiveis)\n", qtd_itens);
        printf("[4] Encerrar luta\n");
        acao = ler_int("Acao > ", 1, 4);
        if (acao == 4)
            break;

        dado = ler_int("Dado de ataque [1] d6 [2] d20 > ", 1, 2);
        dado = dado == 1 ? DADO_D6 : DADO_D20;

        if (acao == 1)
        {
            registrado = turno_registrar(&historico, cs, 2, codigo_partida,
                                         cs[0].codigo, cs[1].codigo,
                                         ORIGEM_BASICO, -1, dado);
        }
        else if (acao == 2)
        {
            int indice;
            int alvo;

            if (qtd_magias == 0)
            {
                printf("%sNenhuma magia cadastrada. Cadastre em Opcao 2 do menu.%s\n",
                       COR_AMARELO, COR_RESET);
                continue;
            }
            printf("\nMagias:\n");
            for (indice = 0; indice < qtd_magias; indice++)
                printf("[%d] %s — %s\n", indice + 1, magias[indice].nome,
                       efeito_nome(magias[indice].efeito));
            indice = ler_int("Escolha a magia > ", 1, qtd_magias) - 1;
            alvo = magias[indice].efeito == EFEITO_CURA ? cs[0].codigo : cs[1].codigo;
            registrado = turno_registrar(&historico, cs, 2, codigo_partida,
                                         cs[0].codigo, alvo, ORIGEM_MAGIA,
                                         indice, dado);
        }
        else
        {
            int indice;
            int alvo;

            if (qtd_itens == 0)
            {
                printf("%sNenhum item cadastrado. Cadastre em Opcao 2 do menu.%s\n",
                       COR_AMARELO, COR_RESET);
                continue;
            }
            printf("\nItens:\n");
            for (indice = 0; indice < qtd_itens; indice++)
                printf("[%d] %s — %s\n", indice + 1, itens[indice].nome,
                       efeito_nome(item_efeito(&itens[indice])));
            indice = ler_int("Escolha o item > ", 1, qtd_itens) - 1;
            alvo = item_efeito(&itens[indice]) == EFEITO_CURA
                       ? cs[0].codigo
                       : cs[1].codigo;
            registrado = turno_registrar(&historico, cs, 2, codigo_partida,
                                         cs[0].codigo, alvo, ORIGEM_ITEM,
                                         indice, dado);
        }

        if (registrado == 0)
            continue;
        turno_listar(&historico, codigo_partida);

        if (cs[0].pv_atual > 0 && cs[1].pv_atual > 0)
        {
            printf("\n%s ataca!\n", cs[1].nome);
            turno_registrar(&historico, cs, 2, codigo_partida,
                            cs[1].codigo, cs[0].codigo,
                            ORIGEM_BASICO, -1, DADO_D6);
            turno_listar(&historico, codigo_partida);
        }
    }

    if (cs[0].pv_atual <= 0)
        printf("\n%s%s foi derrotado.%s\n", COR_VERMELHO, cs[0].nome, COR_RESET);
    else if (cs[1].pv_atual <= 0)
        printf("\n%sVitoria! %s derrotou %s.%s\n",
               COR_VERDE, cs[0].nome, cs[1].nome, COR_RESET);
    else
        printf("\nLuta encerrada pelo jogador.\n");

    snprintf(arquivo_dados, sizeof(arquivo_dados),
             "storage/turnos_%d.dat", codigo_partida);
    snprintf(arquivo_relatorio, sizeof(arquivo_relatorio),
             "storage/turnos_%d.txt", codigo_partida);
    if (!turno_salvar(&historico, arquivo_dados))
        printf("%sNao foi possivel salvar %s.%s\n",
               COR_VERMELHO, arquivo_dados, COR_RESET);
    else
        printf("%sHistorico salvo em %s.%s\n",
               COR_VERDE, arquivo_dados, COR_RESET);
    turno_relatorio_txt(&historico, arquivo_relatorio);
}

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
        printf("[3] Infor Combatente\n");
        printf("[4] Gerenciar Partida\n");
        printf("[5] Relatorio de Sessao\n");
        printf("[6] Fechar Programa\n");
        printf("Escolha > ");
        scanf("%d", &opcao_menu);
        getchar();

        switch (opcao_menu)
        {
        case 1:
            printf("Em Desenvolvimento");
            break;
        case 2:
        {
            int opcao_criacao;

            printf("--- Sistema de Criacao ---");
            printf("\nSelecione o que deseja criar:\n");
            printf("[1] Magia\n");
            printf("[2] Iten\n");
            printf("> ");
            scanf("%d", &opcao_criacao);
            getchar();
            switch (opcao_criacao)
            {
            case 1:
            {

                int qtd = 0;

                printf("--- Criacao de Magia ---");
                printf("\nInforme quantas magias deseja cadastras\n");
                scanf("%d", &qtd);
                getchar();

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

                    printf("Informe o circulo de conjuração:\n");
                    printf("[1] [2] [3] [4]\n");
                    printf("> ");
                    scanf("%d", &magics[i].circulo);

                    printf("\nInforme metodo de conjuracao\n");
                    printf("[1] Padrao\n");
                    printf("[2] Movimento\n");
                    printf("[3] Completo\n");
                    printf("[4] Livre\n");
                    printf("[5] Reacao\n");
                    printf("> ");
                    scanf("%d", &magics[i].conjuracao);

                    printf("Informe o alvo da conjuracao:\n");
                    printf("[1] Um ser\n");
                    printf("[2] Um objeto\n");
                    printf("> ");
                    scanf("%d", &magics[i].alvo);

                    printf("Informe o Efeito da magia:\n");
                    printf("[1] Dano\n");
                    printf("[2] Cura\n");
                    printf("[3] Aprimoramento\n");
                    printf("[4] Controle\n");
                    printf("[5] Sensorial\n");
                    printf("[6] Invocacao\n");
                    scanf("%d", &magics[i].efeito);

                    printf("Informe o valor base da magia (dano/cura fixo):\n");
                    scanf("%d", &magics[i].valor_base);

                    printf("Informe o dado extra da magia (0 = sem dado, ex: 6 = 1d6):\n");
                    scanf("%d", &magics[i].dado);
                    getchar();

                    // Mostra as Informações para o usuario poder ver o que colocou:
                    printf("\nVerifique as Infos da Magia:\n");
                    printf("Nome: %s\n", magics[i].nome);
                    switch (magics[i].tipo)
                    {
                    case 1:
                        printf("Tipo: Sangue\n");
                        break;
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
                    printf("Valor base: %d | Dado: %d\n", magics[i].valor_base, magics[i].dado);

                    // Pergunta ao usuario se esta tudo em ordem:
                    int select = 0;
                    printf("As informacoes das magias esta correto?\n");
                    printf("[1] sim\n");
                    printf("[2] Nao\n");
                    scanf("%d", &select);
                    getchar();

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

                    printf("Informe o valor base do iten:\n");
                    scanf("%d", &iten[i].valor_base);

                    printf("Informe o dado extra do iten (0 = sem dado):\n");
                    scanf("%d", &iten[i].dado);
                    getchar();

                    printf("\nVerifique as Infos do Iten:\n");
                    printf("Nome: %s\n", iten[i].nome);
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
                    printf("Valor base: %d | Dado: %d\n", iten[i].valor_base, iten[i].dado);

                    int select = 0;
                    printf("As informacoes dos itens esta correto?\n");
                    printf("[1] sim\n");
                    printf("[2] Nao\n");
                    scanf("%d", &select);
                    getchar();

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
            printf("Em Desenvolvimento");
            break;
        case 4:
            combate_jogar();
            break;
        case 5:
            printf("Em Desenvolvimento");
            break;
        case 6:
            printf("Programa Encerrado...");
            exit(0);
        default:
            printf("Valor errado tente novamente\n");
            break;
        }

        terminal_pausar();
    } while (opcao_menu != 6);

    return 0;
}