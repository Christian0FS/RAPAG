#include <stdio.h>
#include <stdlib.h>
#include "../include/modelos.h"
#include "../include/itens.h"

void Cr_iten(int qtd, struct objetos *iten){

    FILE *itens = fopen("../storage/itens.txt", "a");

    if(itens == NULL){
        printf("Erro ao Abrir o arquivo\n");
        exit(1);
    }

    int i;

    for(i = 0; i < qtd; i++){

        fprintf(itens, "%s,%d\n",
            iten[i].nome,
            iten[i].tipo);

    }

    fclose(itens);
}

int Re_itens(int Max_itens, struct objetos *itens){

    FILE *iten = fopen("../storage/itens.txt", "r");

    if (iten == NULL) {
        perror("Erro ao abrir o arquivo");
        return 0;
    }

    int qtd = 0;
    while (qtd < Max_itens &&
           fscanf(iten, " %99[^,],%d,%d,%d,%d,%d",
                  itens[qtd].nome,
                  &itens[qtd].tipo) == 6){
        qtd++;
    }

    fclose(iten);
    return qtd;
}
