#include <stdio.h>
#include <stdlib.h>
#include "../include/modelos.h"
#include "../include/magias.h"

/*Está interessante, mas tem algumas coisas, ela aceita qualquer tipo de numero (Provavelmente pq lançou agr)
antes ela não estava criando os arquivos, mas agr está criando

OBS: alterei apenas o nome, mas ta funcionando perfeitamente*/

void Cr_magia(int qtd, struct dados *magics){

    FILE *magias = fopen("../storage/magias.txt", "a");

    if (magias == NULL){
        printf("Erro ao Abrir arquivo\n");
        exit(1);
    }

    int i;

    for (i = 0; i < qtd; i++){
        fprintf(magias, "%s,%d,%d,%d,%d,%d\n",
            magics[i].nome,
            magics[i].tipo,
            magics[i].circulo,
            magics[i].conjuracao,
            magics[i].alvo,
            magics[i].efeito);

    }
    fclose(magias);
}

int Re_magia(int max_magias, struct dados *magics) {
    FILE *magia = fopen("../storage/magias.txt", "r");

    if (magia == NULL) {
        perror("Erro ao abrir o arquivo");
        return 0;
    }

    int qtd = 0;
    while (qtd < max_magias &&
           fscanf(magia, " %99[^,],%d,%d,%d,%d,%d",
                  magics[qtd].nome,
                  &magics[qtd].tipo,
                  &magics[qtd].circulo,
                  &magics[qtd].conjuracao,
                  &magics[qtd].alvo,
                  &magics[qtd].efeito) == 6) {
        qtd++;
    }

    fclose(magia);
    return qtd;
}