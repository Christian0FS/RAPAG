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
            return v;
        while (getchar() != '\n')
        {
        }
        printf("Valor invalido (%d a %d).\n", min, max);
    }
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