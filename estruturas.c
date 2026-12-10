#include "estruturas.h"

#include <stdio.h>
#include <stdlib.h>

void *alocar(size_t tamanho)
{
    void *memoria = malloc(tamanho);
    if (!memoria) {
        fprintf(stderr, "Memoria insuficiente.\n");
        exit(EXIT_FAILURE);
    }
    return memoria;
}

static Caixa *criar_caixa(void *elem, Caixa *prox)
{
    Caixa *caixa = alocar(sizeof *caixa);
    caixa->elem = elem;
    caixa->prox = prox;
    return caixa;
}

void inicializa_lista(Lista *lista)
{
    lista->prim = criar_caixa(NULL, NULL);
    lista->ult = lista->prim;
    lista->qtde = 0;
}

void inserir_elemento(Lista *lista, Caixa *anterior, void *elem)
{
    anterior->prox = criar_caixa(elem, anterior->prox);
    if (lista->ult == anterior) {
        lista->ult = anterior->prox;
    }
    lista->qtde++;
}

void *remover_elemento(Lista *lista, Caixa *anterior)
{
    Caixa *caixa = anterior->prox;
    if (!caixa) {
        return NULL;
    }
    void *elem = caixa->elem;
    anterior->prox = caixa->prox;
    if (lista->ult == caixa) {
        lista->ult = anterior;
    }
    lista->qtde--;
    free(caixa);
    return elem;
}

void *procura_elemento(const Lista *lista, int id, int (*identificador)(const void *))
{
    for (Caixa *caixa = lista->prim->prox; caixa; caixa = caixa->prox) {
        if (identificador(caixa->elem) == id) {
            return caixa->elem;
        }
    }
    return NULL;
}

void CriaFila(Fila *fila)
{
    fila->inic = criar_caixa(NULL, NULL);
    fila->fim = fila->inic;
    fila->qtd = 0;
}

void enfileira(Fila *fila, void *elem)
{
    fila->fim->prox = criar_caixa(elem, NULL);
    fila->fim = fila->fim->prox;
    fila->qtd++;
}

void *desemfileira(Fila *fila)
{
    Caixa *caixa = fila->inic->prox;
    if (!caixa) {
        return NULL;
    }
    void *elem = caixa->elem;
    fila->inic->prox = caixa->prox;
    if (fila->fim == caixa) {
        fila->fim = fila->inic;
    }
    fila->qtd--;
    free(caixa);
    return elem;
}

void push(Pilha *pilha, void *elem)
{
    pilha->topo = criar_caixa(elem, pilha->topo);
    pilha->qtd++;
}

void *pop(Pilha *pilha)
{
    Caixa *caixa = pilha->topo;
    if (!caixa) {
        return NULL;
    }
    void *elem = caixa->elem;
    pilha->topo = caixa->prox;
    pilha->qtd--;
    free(caixa);
    return elem;
}
