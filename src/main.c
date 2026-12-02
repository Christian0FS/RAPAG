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

    int select = 0;

    do
    {
        printf("Sistema de Gerenciamento de RPG\n\n");

        printf("Menu Inicial:\n");
        printf("[1] Cadastro de Personagem / Monstros\n");
        printf("[2] Infor Combatente\n");
        printf("[3] Gerenciar Partida\n");
        printf("[4] Relatorio de Sessao\n");
        printf("[5] Fechar Programa\n");
        printf("Escolha > ");
        scanf("%d", &select);
        getchar();

        switch (select)
        {
        case 1:
            printf("Em Desenvolvimento");
            getchar();
            break;
        case 2:
            printf("Em Desenvolvimento");
            getchar();
            break;
        case 3:
            printf("Em Desenvolvimento");
            break;
        case 4:
            printf("Em Desenvolvimento");
            break;
        case 5:
            printf("Programa Encerrado...");
            exit(0);
            break;
        default:
            printf("Valor errado tente novamente\n");
            printf("Pressione Enter para continuar...\n");
            getchar();
            break;
        }

    } while (select != 5);

    return 0;
}