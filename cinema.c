#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define LIMITE_SALA 10
#define LIMITE_REAIS 10000
#define ARQUIVO "cinema.dat"
#define ARQUIVO_TEMPORARIO "cinema.tmp"

typedef struct {
    int id;
    char titulo[101];
    int duracao;
    char classificacao[21];
} DadosFilme;

typedef struct Filme {
    DadosFilme dados;
    struct Filme *proximo;
} Filme;

typedef struct {
    int id;
    int filme;
    char horario[31];
    int sala;
    int linhas;
    int colunas;
    int preco;
} DadosSessao;

typedef struct Sessao {
    DadosSessao dados;
    int ocupados[LIMITE_SALA][LIMITE_SALA];
    struct Sessao *proxima;
} Sessao;

typedef struct {
    int linha;
    int coluna;
    int meia;
} DadosAssento;

typedef struct Assento {
    DadosAssento dados;
    struct Assento *proximo;
} Assento;

typedef struct {
    Assento *inicio;
    Assento *fim;
} Fila;

typedef struct {
    int id;
    int sessao;
    char cliente[101];
    int quantidade;
    int total;
} DadosReserva;

typedef struct Reserva {
    DadosReserva dados;
    Assento *assentos;
    struct Reserva *anterior;
} Reserva;

static Filme *filmes;
static Sessao *sessoes;
static Reserva *reservas;
static int ultimo_id_reserva;

static void *alocar(size_t tamanho)
{
    void *memoria = calloc(1, tamanho);
    if (!memoria) {
        fputs("Memoria insuficiente.\n", stderr);
        exit(EXIT_FAILURE);
    }
    return memoria;
}

static int ler_texto(const char *mensagem, char *texto, size_t tamanho)
{
    char linha[256];
    for (;;) {
        fputs(mensagem, stdout);
        fflush(stdout);
        if (!fgets(linha, sizeof linha, stdin))
            return 0;

        size_t comprimento = strcspn(linha, "\r\n");
        if (linha[comprimento] == '\0' && !feof(stdin)) {
            int caractere;
            while ((caractere = getchar()) != '\n' && caractere != EOF) {
            }
        } else if (comprimento > 0 && comprimento < tamanho) {
            linha[comprimento] = '\0';
            if (strspn(linha, " \t") < comprimento) {
                strcpy(texto, linha);
                return 1;
            }
        }
        printf("Digite de 1 a %zu caracteres.\n", tamanho - 1);
    }
}

static int ler_inteiro(const char *mensagem, int minimo, int maximo, int *numero)
{
    char texto[32];
    while (ler_texto(mensagem, texto, sizeof texto)) {
        char *fim;
        errno = 0;
        long valor = strtol(texto, &fim, 10);
        if (fim != texto && !errno && valor >= minimo && valor <= maximo &&
            fim[strspn(fim, " \t")] == '\0') {
            *numero = (int)valor;
            return 1;
        }
        printf("Digite um inteiro entre %d e %d.\n", minimo, maximo);
    }
    return 0;
}

static int ler_preco(int *preco)
{
    char texto[32];
    while (ler_texto("Preco (R$): ", texto, sizeof texto)) {
        char *fim;
        errno = 0;
        long reais = strtol(texto, &fim, 10);
        const char *inicio = texto + strspn(texto, " \t");
        if (isdigit((unsigned char)*inicio) && !errno && reais <= LIMITE_REAIS) {
            int centavos = 0;
            if (*fim == ',' || *fim == '.') {
                fim++;
                if (!isdigit((unsigned char)*fim)) {
                    puts("Preco invalido.");
                    continue;
                }
                centavos = 10 * (*fim++ - '0');
                if (isdigit((unsigned char)*fim))
                    centavos += *fim++ - '0';
            }
            if (*fim == '\0' && (reais > 0 || centavos > 0)) {
                *preco = (int)reais * 100 + centavos;
                return 1;
            }
        }
        puts("Preco invalido. Exemplo: 20,50.");
    }
    return 0;
}

static Filme *buscar_filme(int id)
{
    for (Filme *filme = filmes; filme; filme = filme->proximo)
        if (filme->dados.id == id)
            return filme;
    return NULL;
}

static Sessao *buscar_sessao(int id)
{
    for (Sessao *sessao = sessoes; sessao; sessao = sessao->proxima)
        if (sessao->dados.id == id)
            return sessao;
    return NULL;
}

static int ler_filme(DadosFilme *dados)
{
    return ler_texto("Titulo: ", dados->titulo, sizeof dados->titulo) &&
           ler_inteiro("Duracao em minutos: ", 1, INT_MAX, &dados->duracao) &&
           ler_texto("Classificacao indicativa: ", dados->classificacao,
                     sizeof dados->classificacao);
}

static void mostrar_filme(const Filme *filme)
{
    printf("Filme %d | %s | %d min | Classificacao: %s\n", filme->dados.id,
           filme->dados.titulo, filme->dados.duracao, filme->dados.classificacao);
}

static void cadastrar_filme(void)
{
    DadosFilme dados = {0};
    if (filmes && filmes->dados.id == INT_MAX) {
        puts("Limite de filmes atingido.");
        return;
    }
    if (!ler_filme(&dados))
        return;
    Filme *filme = alocar(sizeof *filme);
    dados.id = filmes ? filmes->dados.id + 1 : 1;
    filme->dados = dados;
    filme->proximo = filmes;
    filmes = filme;
    mostrar_filme(filme);
}

static void listar_filmes(void)
{
    if (!filmes)
        puts("Nenhum filme cadastrado.");
    for (Filme *filme = filmes; filme; filme = filme->proximo)
        mostrar_filme(filme);
}

static Filme *escolher_filme(void)
{
    int id;
    if (!ler_inteiro("ID do filme: ", 1, INT_MAX, &id))
        return NULL;
    Filme *filme = buscar_filme(id);
    if (!filme)
        puts("Filme nao encontrado.");
    return filme;
}

static void consultar_filme(void)
{
    Filme *filme = escolher_filme();
    if (filme)
        mostrar_filme(filme);
}

static void atualizar_filme(void)
{
    Filme *filme = escolher_filme();
    if (!filme)
        return;
    DadosFilme dados = filme->dados;
    if (ler_filme(&dados)) {
        filme->dados = dados;
        puts("Filme atualizado.");
    }
}

static void mostrar_valor(long long centavos)
{
    printf("R$ %lld,%02lld", centavos / 100, centavos % 100);
}

static void mostrar_sessao(const Sessao *sessao)
{
    const DadosSessao *dados = &sessao->dados;
    printf("Sessao %d | %s | %s | Sala %d | ", dados->id,
           buscar_filme(dados->filme)->dados.titulo, dados->horario, dados->sala);
    mostrar_valor(dados->preco);
    putchar('\n');
}

static void cadastrar_sessao(void)
{
    if (!filmes) {
        puts("Cadastre um filme primeiro.");
        return;
    }
    if (sessoes && sessoes->dados.id == INT_MAX) {
        puts("Limite de sessoes atingido.");
        return;
    }
    listar_filmes();
    Filme *filme = escolher_filme();
    if (!filme)
        return;
    DadosSessao dados = {0};
    if (!ler_texto("Horario: ", dados.horario, sizeof dados.horario) ||
        !ler_inteiro("Numero da sala: ", 1, INT_MAX, &dados.sala) ||
        !ler_inteiro("Fileiras: ", 1, LIMITE_SALA, &dados.linhas) ||
        !ler_inteiro("Assentos por fileira: ", 1, LIMITE_SALA, &dados.colunas) ||
        !ler_preco(&dados.preco))
        return;

    Sessao *sessao = alocar(sizeof *sessao);
    dados.id = sessoes ? sessoes->dados.id + 1 : 1;
    dados.filme = filme->dados.id;
    sessao->dados = dados;
    sessao->proxima = sessoes;
    sessoes = sessao;
    mostrar_sessao(sessao);
}

static void listar_sessoes(void)
{
    if (!sessoes)
        puts("Nenhuma sessao cadastrada.");
    for (Sessao *sessao = sessoes; sessao; sessao = sessao->proxima)
        mostrar_sessao(sessao);
}

static Sessao *escolher_sessao(void)
{
    listar_sessoes();
    int id;
    if (!sessoes || !ler_inteiro("ID da sessao: ", 1, INT_MAX, &id))
        return NULL;
    Sessao *sessao = buscar_sessao(id);
    if (!sessao)
        puts("Sessao nao encontrada.");
    return sessao;
}

static int total_ocupados(const Sessao *sessao)
{
    int ocupados = 0;
    for (int linha = 0; linha < sessao->dados.linhas; linha++)
        for (int coluna = 0; coluna < sessao->dados.colunas; coluna++)
            ocupados += sessao->ocupados[linha][coluna];
    return ocupados;
}

static void mostrar_sala(const Sessao *sessao)
{
    printf("   ");
    for (int coluna = 1; coluna <= sessao->dados.colunas; coluna++)
        printf("%3d", coluna);
    putchar('\n');
    for (int linha = 0; linha < sessao->dados.linhas; linha++) {
        printf("%c  ", 'A' + linha);
        for (int coluna = 0; coluna < sessao->dados.colunas; coluna++)
            printf("%3c", sessao->ocupados[linha][coluna] ? 'X' : '.');
        putchar('\n');
    }
    puts(". livre | X ocupado");
}

static void enfileirar(Fila *fila, Assento *assento)
{
    if (fila->fim)
        fila->fim->proximo = assento;
    else
        fila->inicio = assento;
    fila->fim = assento;
}

static Assento *desenfileirar(Fila *fila)
{
    Assento *assento = fila->inicio;
    if (assento) {
        fila->inicio = assento->proximo;
        if (!fila->inicio)
            fila->fim = NULL;
        assento->proximo = NULL;
    }
    return assento;
}

static int assento_na_sessao(const Sessao *sessao, int linha, int coluna)
{
    return linha >= 0 && linha < sessao->dados.linhas &&
           coluna >= 0 && coluna < sessao->dados.colunas;
}

static int ler_assento(const Sessao *sessao, const Fila *fila, DadosAssento *dados)
{
    char codigo[16];
    while (ler_texto("Assento (ex.: A1): ", codigo, sizeof codigo)) {
        char *fim;
        int linha = toupper((unsigned char)codigo[0]) - 'A';
        long numero = strtol(codigo + 1, &fim, 10);
        if (!isdigit((unsigned char)codigo[1]) || *fim || numero < 1 ||
            numero > LIMITE_SALA || !assento_na_sessao(sessao, linha, (int)numero - 1)) {
            puts("Assento invalido.");
            continue;
        }
        int coluna = (int)numero - 1;
        if (sessao->ocupados[linha][coluna]) {
            puts("Assento ocupado.");
            continue;
        }
        Assento *pendente = fila->inicio;
        while (pendente && (pendente->dados.linha != linha || pendente->dados.coluna != coluna))
            pendente = pendente->proximo;
        if (pendente) {
            puts("Assento ja selecionado neste pedido.");
            continue;
        }
        dados->linha = linha;
        dados->coluna = coluna;
        return ler_inteiro("Meia-entrada? (1 sim, 0 nao): ", 0, 1, &dados->meia);
    }
    return 0;
}

static int valor_assento(const Sessao *sessao, const Assento *assento)
{
    int preco = sessao->dados.preco;
    return assento->dados.meia ? (preco + 1) / 2 : preco;
}

static void comprovante(const Reserva *reserva)
{
    const DadosReserva *dados = &reserva->dados;
    Sessao *sessao = buscar_sessao(dados->sessao);
    printf("\nComprovante da reserva %d | Cliente: %s\n", dados->id, dados->cliente);
    mostrar_sessao(sessao);
    for (Assento *assento = reserva->assentos; assento; assento = assento->proximo) {
        printf("%c%d | %s | ", 'A' + assento->dados.linha, assento->dados.coluna + 1,
               assento->dados.meia ? "Meia" : "Inteira");
        mostrar_valor(valor_assento(sessao, assento));
        putchar('\n');
    }
    printf("Total (%d assentos): ", dados->quantidade);
    mostrar_valor(dados->total);
    putchar('\n');
}

static void empilhar(Reserva **pilha, Reserva *reserva)
{
    reserva->anterior = *pilha;
    *pilha = reserva;
}

static Reserva *desempilhar(Reserva **pilha)
{
    Reserva *reserva = *pilha;
    *pilha = reserva->anterior;
    return reserva;
}

static void reservar(void)
{
    if (ultimo_id_reserva == INT_MAX) {
        puts("Limite de reservas atingido.");
        return;
    }
    Sessao *sessao = escolher_sessao();
    if (!sessao)
        return;
    mostrar_sala(sessao);
    int livres = sessao->dados.linhas * sessao->dados.colunas - total_ocupados(sessao);
    if (!livres) {
        puts("Sessao lotada.");
        return;
    }

    DadosReserva dados = {0};
    if (!ler_texto("Nome do cliente: ", dados.cliente, sizeof dados.cliente) ||
        !ler_inteiro("Quantidade de assentos: ", 1, livres, &dados.quantidade))
        return;

    Fila fila = {0};
    for (int i = 0; i < dados.quantidade; i++) {
        DadosAssento posicao;
        if (!ler_assento(sessao, &fila, &posicao)) {
            while (fila.inicio)
                free(desenfileirar(&fila));
            return;
        }
        Assento *assento = alocar(sizeof *assento);
        assento->dados = posicao;
        enfileirar(&fila, assento);
    }

    Reserva *reserva = alocar(sizeof *reserva);
    Assento **proximo = &reserva->assentos;
    while (fila.inicio) {
        Assento *assento = desenfileirar(&fila);
        sessao->ocupados[assento->dados.linha][assento->dados.coluna] = 1;
        dados.total += valor_assento(sessao, assento);
        *proximo = assento;
        proximo = &assento->proximo;
    }
    dados.id = ++ultimo_id_reserva;
    dados.sessao = sessao->dados.id;
    reserva->dados = dados;
    empilhar(&reservas, reserva);
    comprovante(reserva);
}

static Reserva *escolher_reserva(void)
{
    int id;
    if (!ler_inteiro("ID da reserva: ", 1, INT_MAX, &id))
        return NULL;
    Reserva *atual = reservas;
    while (atual && atual->dados.id != id)
        atual = atual->anterior;
    if (!atual)
        puts("Reserva nao encontrada.");
    return atual;
}

static void destruir_reserva(Reserva *reserva)
{
    while (reserva->assentos) {
        Assento *assento = reserva->assentos;
        reserva->assentos = assento->proximo;
        free(assento);
    }
    free(reserva);
}

static void consultar_reserva(void)
{
    Reserva *reserva = escolher_reserva();
    if (reserva)
        comprovante(reserva);
}

static void cancelar_reserva(void)
{
    Reserva *reserva = escolher_reserva();
    if (!reserva)
        return;
    Reserva *temporarias = NULL;
    while (reservas != reserva)
        empilhar(&temporarias, desempilhar(&reservas));
    desempilhar(&reservas);
    while (temporarias)
        empilhar(&reservas, desempilhar(&temporarias));

    Sessao *sessao = buscar_sessao(reserva->dados.sessao);
    for (Assento *assento = reserva->assentos; assento; assento = assento->proximo)
        sessao->ocupados[assento->dados.linha][assento->dados.coluna] = 0;
    destruir_reserva(reserva);
    puts("Reserva cancelada. Assentos liberados.");
}

static void relatorio(void)
{
    if (!sessoes) {
        puts("Nenhuma sessao cadastrada.");
        return;
    }
    long long total = 0;
    int maior_venda = 0;
    Sessao *mais_vendida = NULL;
    for (Sessao *sessao = sessoes; sessao; sessao = sessao->proxima) {
        int ocupados = total_ocupados(sessao);
        int capacidade = sessao->dados.linhas * sessao->dados.colunas;
        long long faturamento = 0;
        for (Reserva *reserva = reservas; reserva; reserva = reserva->anterior)
            if (reserva->dados.sessao == sessao->dados.id)
                faturamento += reserva->dados.total;
        mostrar_sessao(sessao);
        printf("Ocupacao: %d/%d (%.1f%%) | Faturamento: ", ocupados, capacidade,
               100.0 * ocupados / capacidade);
        mostrar_valor(faturamento);
        putchar('\n');
        total += faturamento;
        if (ocupados > maior_venda) {
            maior_venda = ocupados;
            mais_vendida = sessao;
        }
    }
    printf("Faturamento total: ");
    mostrar_valor(total);
    putchar('\n');
    if (mais_vendida) {
        printf("Mais vendida (%d assentos): ", maior_venda);
        mostrar_sessao(mais_vendida);
    } else {
        puts("Nenhuma venda registrada.");
    }
}

static int salvar_dados(void)
{
    FILE *arquivo = fopen(ARQUIVO_TEMPORARIO, "wb");
    if (!arquivo)
        return 0;

    fputs("CIN1", arquivo);
    fwrite(&ultimo_id_reserva, sizeof ultimo_id_reserva, 1, arquivo);
    for (Filme *filme = filmes; filme; filme = filme->proximo) {
        fputc('F', arquivo);
        fwrite(&filme->dados, sizeof filme->dados, 1, arquivo);
    }
    for (Sessao *sessao = sessoes; sessao; sessao = sessao->proxima) {
        fputc('S', arquivo);
        fwrite(&sessao->dados, sizeof sessao->dados, 1, arquivo);
    }
    for (Reserva *reserva = reservas; reserva; reserva = reserva->anterior) {
        fputc('R', arquivo);
        fwrite(&reserva->dados, sizeof reserva->dados, 1, arquivo);
        for (Assento *assento = reserva->assentos; assento; assento = assento->proximo)
            fwrite(&assento->dados, sizeof assento->dados, 1, arquivo);
    }
    fputc('X', arquivo);
    int sucesso = !ferror(arquivo);
    if (fclose(arquivo) != 0)
        sucesso = 0;

    if (sucesso) {
#ifdef _WIN32
        sucesso = MoveFileExA(ARQUIVO_TEMPORARIO, ARQUIVO, MOVEFILE_REPLACE_EXISTING) != 0;
#else
        sucesso = rename(ARQUIVO_TEMPORARIO, ARQUIVO) == 0;
#endif
    }
    if (!sucesso)
        remove(ARQUIVO_TEMPORARIO);
    return sucesso;
}

static int carregar_filme(FILE *arquivo, Filme **destino)
{
    DadosFilme dados;
    if (fread(&dados, sizeof dados, 1, arquivo) != 1 || dados.id < 1 ||
        !memchr(dados.titulo, '\0', sizeof dados.titulo) ||
        !memchr(dados.classificacao, '\0', sizeof dados.classificacao))
        return 0;
    Filme *filme = alocar(sizeof *filme);
    filme->dados = dados;
    *destino = filme;
    return 1;
}

static int carregar_sessao(FILE *arquivo, Sessao **destino)
{
    DadosSessao dados;
    if (fread(&dados, sizeof dados, 1, arquivo) != 1 || dados.id < 1 ||
        !buscar_filme(dados.filme) || !memchr(dados.horario, '\0', sizeof dados.horario) ||
        dados.linhas < 1 || dados.linhas > LIMITE_SALA ||
        dados.colunas < 1 || dados.colunas > LIMITE_SALA ||
        dados.preco < 1 || dados.preco > LIMITE_REAIS * 100 + 99)
        return 0;
    Sessao *sessao = alocar(sizeof *sessao);
    sessao->dados = dados;
    *destino = sessao;
    return 1;
}

static int carregar_reserva(FILE *arquivo, Reserva **destino)
{
    DadosReserva dados;
    if (fread(&dados, sizeof dados, 1, arquivo) != 1 || dados.id < 1 ||
        dados.id > ultimo_id_reserva || !memchr(dados.cliente, '\0', sizeof dados.cliente))
        return 0;
    Sessao *sessao = buscar_sessao(dados.sessao);
    if (!sessao || dados.quantidade < 1 || dados.quantidade > sessao->dados.linhas * sessao->dados.colunas)
        return 0;

    Reserva *reserva = alocar(sizeof *reserva);
    reserva->dados = dados;
    *destino = reserva;
    Assento **proximo = &reserva->assentos;
    int total = 0;
    for (int i = 0; i < dados.quantidade; i++) {
        DadosAssento posicao;
        if (fread(&posicao, sizeof posicao, 1, arquivo) != 1 ||
            !assento_na_sessao(sessao, posicao.linha, posicao.coluna) ||
            sessao->ocupados[posicao.linha][posicao.coluna] || (posicao.meia != 0 && posicao.meia != 1))
            return 0;
        Assento *assento = alocar(sizeof *assento);
        assento->dados = posicao;
        sessao->ocupados[posicao.linha][posicao.coluna] = 1;
        total += valor_assento(sessao, assento);
        *proximo = assento;
        proximo = &assento->proximo;
    }
    return total == dados.total;
}

static int carregar_dados(void)
{
    FILE *arquivo = fopen(ARQUIVO, "rb");
    if (!arquivo)
        return errno == ENOENT;

    char cabecalho[4];
    int sucesso = fread(cabecalho, sizeof cabecalho, 1, arquivo) == 1 &&
                  memcmp(cabecalho, "CIN1", sizeof cabecalho) == 0 &&
                  fread(&ultimo_id_reserva, sizeof ultimo_id_reserva, 1, arquivo) == 1 &&
                  ultimo_id_reserva >= 0;
    Filme **filme = &filmes;
    Sessao **sessao = &sessoes;
    Reserva **reserva = &reservas;
    while (sucesso) {
        int tipo = fgetc(arquivo);
        if (tipo == 'X') {
            sucesso = fgetc(arquivo) == EOF && !ferror(arquivo);
            break;
        }
        switch (tipo) {
            case 'F':
                sucesso = carregar_filme(arquivo, filme);
                if (sucesso)
                    filme = &(*filme)->proximo;
                break;
            case 'S':
                sucesso = carregar_sessao(arquivo, sessao);
                if (sucesso)
                    sessao = &(*sessao)->proxima;
                break;
            case 'R':
                sucesso = carregar_reserva(arquivo, reserva);
                if (sucesso)
                    reserva = &(*reserva)->anterior;
                break;
            default:
                sucesso = 0;
        }
    }
    fclose(arquivo);
    return sucesso;
}

static void liberar_dados(void)
{
    while (reservas)
        destruir_reserva(desempilhar(&reservas));
    while (sessoes) {
        Sessao *sessao = sessoes;
        sessoes = sessao->proxima;
        free(sessao);
    }
    while (filmes) {
        Filme *filme = filmes;
        filmes = filme->proximo;
        free(filme);
    }
}

int main(void)
{
    if (!carregar_dados()) {
        fputs("Nao foi possivel carregar " ARQUIVO ".\n", stderr);
        liberar_dados();
        return EXIT_FAILURE;
    }

    int opcao;
    do {
        puts("\n=== Reservas de cinema ===\n"
             "1. Cadastrar filme\n"
             "2. Listar filmes\n"
             "3. Consultar filme\n"
             "4. Atualizar filme\n"
             "5. Cadastrar sessao\n"
             "6. Listar sessoes\n"
             "7. Mostrar sala\n"
             "8. Reservar assentos\n"
             "9. Consultar reserva e comprovante\n"
             "10. Cancelar reserva\n"
             "11. Relatorio de vendas\n"
             "0. Salvar e sair");
        if (!ler_inteiro("Opcao: ", 0, 11, &opcao))
            break;

        switch (opcao) {
            case 1: cadastrar_filme(); break;
            case 2: listar_filmes(); break;
            case 3: consultar_filme(); break;
            case 4: atualizar_filme(); break;
            case 5: cadastrar_sessao(); break;
            case 6: listar_sessoes(); break;
            case 7: {
                Sessao *sessao = escolher_sessao();
                if (sessao)
                    mostrar_sala(sessao);
                break;
            }
            case 8: reservar(); break;
            case 9: consultar_reserva(); break;
            case 10: cancelar_reserva(); break;
            case 11: relatorio(); break;
        }
    } while (opcao != 0 && !feof(stdin));

    int salvo = salvar_dados();
    liberar_dados();
    if (!salvo) {
        fputs("Nao foi possivel salvar " ARQUIVO ".\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
