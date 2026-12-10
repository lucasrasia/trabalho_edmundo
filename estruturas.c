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

void inicializa_lista_filme(ListaFilmes *lista)
{
    lista->prim = alocar(sizeof(CaixaFilme));
    lista->prim->prox = NULL;
    lista->ult = lista->prim;
    lista->qtde = 0;
}

DadosFilme *inserir_elemento_filme(ListaFilmes *lista, CaixaFilme *anterior, DadosFilme elem)
{
    CaixaFilme *nova = alocar(sizeof(CaixaFilme));
    nova->elem = elem;
    nova->prox = anterior->prox;
    anterior->prox = nova;
    if (lista->ult == anterior) {
        lista->ult = nova;
    }
    lista->qtde++;
    return &nova->elem;
}

void remover_elemento_filme(ListaFilmes *lista, CaixaFilme *anterior)
{
    CaixaFilme *caixa = anterior->prox;
    if (!caixa) {
        return;
    }
    anterior->prox = caixa->prox;
    if (lista->ult == caixa) {
        lista->ult = anterior;
    }
    lista->qtde--;
    free(caixa);
}

void inicializa_lista_sessao(ListaSessoes *lista)
{
    lista->prim = alocar(sizeof(CaixaSessao));
    lista->prim->prox = NULL;
    lista->ult = lista->prim;
    lista->qtde = 0;
}

Sessao *inserir_elemento_sessao(ListaSessoes *lista, CaixaSessao *anterior, Sessao elem)
{
    CaixaSessao *nova = alocar(sizeof(CaixaSessao));
    nova->elem = elem;
    nova->prox = anterior->prox;
    anterior->prox = nova;
    if (lista->ult == anterior) {
        lista->ult = nova;
    }
    lista->qtde++;
    return &nova->elem;
}

void remover_elemento_sessao(ListaSessoes *lista, CaixaSessao *anterior)
{
    CaixaSessao *caixa = anterior->prox;
    if (!caixa) {
        return;
    }
    anterior->prox = caixa->prox;
    if (lista->ult == caixa) {
        lista->ult = anterior;
    }
    lista->qtde--;
    free(caixa);
}

void inicializa_lista_assento(ListaAssentos *lista)
{
    lista->prim = alocar(sizeof(CaixaAssento));
    lista->prim->prox = NULL;
    lista->ult = lista->prim;
    lista->qtde = 0;
}

DadosAssento *inserir_elemento_assento(ListaAssentos *lista, CaixaAssento *anterior, DadosAssento elem)
{
    CaixaAssento *nova = alocar(sizeof(CaixaAssento));
    nova->elem = elem;
    nova->prox = anterior->prox;
    anterior->prox = nova;
    if (lista->ult == anterior) {
        lista->ult = nova;
    }
    lista->qtde++;
    return &nova->elem;
}

void remover_elemento_assento(ListaAssentos *lista, CaixaAssento *anterior)
{
    CaixaAssento *caixa = anterior->prox;
    if (!caixa) {
        return;
    }
    anterior->prox = caixa->prox;
    if (lista->ult == caixa) {
        lista->ult = anterior;
    }
    lista->qtde--;
    free(caixa);
}

DadosFilme *procura_elemento_filme(const ListaFilmes *lista, int id)
{
    for (CaixaFilme *caixa = lista->prim->prox; caixa; caixa = caixa->prox) {
        if (caixa->elem.id == id) {
            return &caixa->elem;
        }
    }
    return NULL;
}

Sessao *procura_elemento_sessao(const ListaSessoes *lista, int id)
{
    for (CaixaSessao *caixa = lista->prim->prox; caixa; caixa = caixa->prox) {
        if (caixa->elem.dados.id == id) {
            return &caixa->elem;
        }
    }
    return NULL;
}

void CriaFila(FilaAssentos *fila)
{
    fila->inic = alocar(sizeof(CaixaAssento));
    fila->inic->prox = NULL;
    fila->fim = fila->inic;
    fila->qtd = 0;
}

void enfileira(FilaAssentos *fila, DadosAssento elem)
{
    CaixaAssento *nova = alocar(sizeof(CaixaAssento));
    nova->elem = elem;
    nova->prox = NULL;
    fila->fim->prox = nova;
    fila->fim = nova;
    fila->qtd++;
}

int desemfileira(FilaAssentos *fila, DadosAssento *elem)
{
    CaixaAssento *caixa = fila->inic->prox;
    if (!caixa) {
        return 0;
    }
    *elem = caixa->elem;
    fila->inic->prox = caixa->prox;
    if (fila->fim == caixa) {
        fila->fim = fila->inic;
    }
    fila->qtd--;
    free(caixa);
    return 1;
}

void push(PilhaReservas *pilha, Reserva elem)
{
    CaixaReserva *nova = alocar(sizeof(CaixaReserva));
    nova->elem = elem;
    nova->prox = pilha->topo;
    pilha->topo = nova;
    pilha->qtd++;
}

int pop(PilhaReservas *pilha, Reserva *elem)
{
    CaixaReserva *caixa = pilha->topo;
    if (!caixa) {
        return 0;
    }
    *elem = caixa->elem;
    pilha->topo = caixa->prox;
    pilha->qtd--;
    free(caixa);
    return 1;
}
