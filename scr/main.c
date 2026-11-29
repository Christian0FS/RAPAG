#include <stdlib.h>
#include <stdio.h>
#include "../include/modelos.h"
#include "../include/personagem.h" 
int main(){

    int select = 0;

    do{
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


    switch(select){
        case 1:
    printf("Seja bem vindo a criação de personagem!\n");
            getchar();
            personagem();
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
            printf("Programa Encerrado...\n");
            exit(0);
            break;
        default:
            printf("Valor errado tente novamente\n");
            printf("Pressione Enter para continuar...\n");
            getchar();
            break;

    }

    }while(select != 5);

    

    return 0;
}