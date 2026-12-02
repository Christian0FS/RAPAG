#include <stdio.h>
#include <stdlib.h>
#include "../include/modelos.h"
#include "../include/magias.h"

/*Está interessante, mas tem algumas coisas, ela aceita qualquer tipo de numero (Provavelmente pq lançou agr)
antes ela não estava criando os arquivos, mas agr está criando

OBS: alterei apenas o nome, mas ta funcionando perfeitamente*/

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