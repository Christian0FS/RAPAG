#include <stdio.h>
#include <stdlib.h>
#include "../include/modelos.h"
#include "../include/itens.h"

void Cr_iten(int qtd, struct objetos *iten)
{

    FILE *itens = fopen("storage/itens.txt", "a");

    if (itens == NULL)
    {
        printf("Erro ao Abrir o arquivo\n");
        exit(1);
    }

    int i;

    for (i = 0; i < qtd; i++)
    {

        fprintf(itens, "%s,%d,%d,%d,%d\n",
                iten[i].nome,
                iten[i].tipo,
                iten[i].efeito,
                iten[i].valor_base,
                iten[i].dado);
    }

    fclose(itens);
}