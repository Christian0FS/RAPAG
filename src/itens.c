#include <stdio.h>
#include <stdlib.h>
#include "../include/modelos.h"
#include "../include/itens.h"

void Cr_iten(){

    FILE *itens = fopen("itens.txt", "a");

    if(itens == NULL){
        printf("Erro ao Abrir o arquivo\n");
        exit(1);
    }

    int n;
    struct objetos *iten;
    
    printf("Informe quantos itens deseja cadastrar:\n");
    scanf("%d", &n);
    getchar();

    iten = (struct objetos*) calloc(n, sizeof(struct objetos));

    if(iten == NULL){
        printf("Erro ao alocar memoria");
        fclose(itens);
        exit(1);
    }

    int i;

    printf("Insira as informações dos intens:\n");

    for(i = 0; i < n; i++){


        printf("\n--- Itens %d---\n", i + 1);

        printf("Nome: ");
        fgets(iten[i].nome, sizeof(iten[i].nome), stdin);


        printf("\nTipo:\n");
        printf("[1] Arma");
        printf("[2] Protecao");
        printf("[3] Acessorio");
        printf("[4] Paranormal");
        scanf("%d", iten[i].tipo);


    }

    free(iten);
    fclose(itens);
}