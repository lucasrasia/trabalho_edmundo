# Sistema de reservas de cinema

Programa em C que roda no terminal. Você pode cadastrar filmes e sessões, ver os assentos livres, fazer ou cancelar reservas e consultar o relatório de vendas. O código está em [`cinema.c`](cinema.c).

## Como executar

No PowerShell, abra a pasta do projeto e execute os comandos abaixo com o GCC instalado.

```powershell
gcc -std=c11 -Wall -Wextra cinema.c -o cinema.exe
.\cinema.exe
```

## Como fazer uma reserva

1. Use a opção **1** para cadastrar um filme com título, duração e classificação indicativa.
2. Use a opção **5** para criar uma sessão. Escolha o filme e informe o horário, a sala, as dimensões e o preço do ingresso.
3. Use a opção **8** para reservar. Escolha a sessão, informe o nome do cliente e selecione um ou mais assentos, como `A1` e `A2`. Indique se cada ingresso é meia-entrada. No mapa, `.` indica um assento livre e `X` indica um assento ocupado. Cada sessão tem seu próprio mapa.
4. Guarde o ID exibido no comprovante. Use a opção **9** para consultá-lo ou a **10** para cancelar a reserva inteira e liberar os assentos.

A opção **11** mostra a ocupação, o faturamento e a sessão mais vendida. A opção **0** salva os dados em `cinema.dat`, na pasta em que o programa foi executado. Ao abrir novamente nessa pasta, o programa carrega os dados salvos.

## Onde entram as estruturas de dados

- **Listas encadeadas** guardam os filmes, as sessões e os assentos de cada reserva confirmada. Cada nó aponta para o próximo, o que permite percorrer os registros para listar ou buscar informações.
- **Fila** guarda temporariamente os assentos escolhidos durante a reserva. O primeiro assento selecionado é o primeiro a sair da fila. Por exemplo, se você escolher `A2` e depois `A1`, o comprovante mostra `A2` antes de `A1`.
- **Pilha** guarda as reservas confirmadas. Cada nova reserva entra no topo. Para consultar ou cancelar uma reserva específica, o programa percorre a pilha até encontrar o ID. No cancelamento, remove somente a reserva encontrada.

As estruturas encadeadas usam um **nó cabeça**, um nó fixo no início da cadeia. Ele aponta para o primeiro registro e facilita o tratamento da estrutura vazia.
