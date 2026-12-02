#ifndef MODELOS_H
#define MODELOS_H

struct dados{
    char nome[30];
    int tipo;               
    int circulo;            
    int conjuracao;         
    int alvo;               
    int efeito;             
    int valor_base;         
    int dado; 
};

struct objetos{
    char nome[30];
    int tipo;              
    int efeito;            
    int valor_base;         
    int dado;               
};

#define EFEITO_DANO          1
#define EFEITO_CURA          2
#define EFEITO_APRIMORAMENTO 3
#define EFEITO_CONTROLE      4
#define EFEITO_SENSORIAL     5
#define EFEITO_INVOCACAO     6

#define ITEM_ARMA       1
#define ITEM_PROTECAO   2
#define ITEM_ACESSORIO  3
#define ITEM_PARANORMAL 4

struct ResultadoEfeito {
    int dano;     
    int cura;     
    int sem_pv;  
};


#endif
