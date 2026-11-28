#include <stdio.h>
#include <stdlib.h>
#include "../include/modelos.h"
#include "../include/magias.h"

/*Está interessante, mas tem algumas coisas, ela aceita qualquer tipo de numero (Provavelmente pq lançou agr)
antes ela não estava criando os arquivos, mas agr está criando

OBS: alterei apenas o nome, mas ta funcionando perfeitamente*/

void Cr_magia()
{

    FILE *magias = fopen("../storage/magias.txt", "a");

    if (magias == NULL)
    {
        printf("Erro ao Abrir arquivo\n");
        exit(1);
    }

    int n;
    struct dados *magics;

    printf("Informe quantas magias deseja cadastras\n");
    scanf("%d", &n);
    getchar();

    magics = (struct dados *)calloc(n, sizeof(struct dados));

    if (magics == NULL)
    {
        printf("Erro para alocar memoria.\n");
        exit(1);
    }

    int i;

    printf("Ensira as infos das Magias:\n");

    for (i = 0; i < n; i++)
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
            fprintf(magias, "%s,%d,%d,%d,%d,%d\n",
                    magics[i].nome,
                    magics[i].tipo,
                    magics[i].circulo,
                    magics[i].conjuracao,
                    magics[i].alvo,
                    magics[i].efeito);
            break;
        case 2:
            printf("Cadastro cancelado para esta magia. Digite novamente.\n");
            i--;
            break;
        }
    }

    free(magics);
    fclose(magias);
}

void Re_magia(){

    FILE *magia = fopen("magias.txt", "r");

    if(magia == NULL){
        printf("Erro ao abrir o arquivo");
        exit(1);
    }

    char linha[500];
    while(fgets(linha, sizeof(linha), magia) != NULL){
        printf("%s", linha);
    }

    fclose(magia);

}