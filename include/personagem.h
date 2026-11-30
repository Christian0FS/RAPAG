#ifndef PERSONAGEM_H
#define PERSONAGEM_H

#include <stdio.h>
#include <string.h>
#include "modelos.h"
//#include "magias.h"


struct Personagem personagem(void) {
    struct Personagem p = {0};
    //Re_magia();
    //char linha[500];

   printf("Nome do personagem: ");
    fgets(p.nome, sizeof p.nome, stdin);
    p.nome[strcspn(p.nome, "\n")] = '\0';
    p.vivo = 1;
/* 
    printf("Escolha 5 magias entre as apresentadas");
    scanf("%d", p.qtd_magias);
    for(int i = 0; i < p.qtd_magias; i++){
        
    } */



    printf("\nNome: %s\n", p.nome);
    printf("Status: %s\n", p.vivo ? "Vivo" : "Morto");

 FILE *arq = fopen("../storage/personagem.txt", "r,a");
    if (arq == NULL) {
        printf("Erro ao abrir o arquivo.\n");
        return p;
    }

    fprintf(arq, "Nome: %s\n", p.nome);
    fprintf(arq, "Status: %s\n\n", p.vivo ? "Vivo" : "Morto");
    fclose(arq);

    printf("Dados salvos em personagem.txt\n");
    return p;
}
#endif