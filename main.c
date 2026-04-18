#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "cartas.h"
#include "interface.h"

#define TAM_LINHA 32  /* tamanho máximo do buffer de entrada */

/* Lê uma linha do stdin para buf (máx. n caracteres).
 * Remove o '\n' final se presente.
 * Devolve 1 se leu algo, 0 em caso de erro ou EOF. */
static int lerLinha(char *buf, int n) {
    if (fgets(buf, n, stdin) == NULL) return 0;
    int len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
    return 1;
}

/* Aguarda que o jogador pressione ENTER após uma mensagem de erro. */
static void aguardarEnter(void) {
    printf(" (Pressione ENTER para continuar)");
    char buf[TAM_LINHA];
    lerLinha(buf, TAM_LINHA);
}

/* Tenta interpretar buf como "move X Y" onde X e Y são colunas 0-9.
 * Preenche *o e *d e devolve 1 se a sintaxe for válida, 0 caso contrário. */
static int parsearMove(const char *buf, int *o, int *d) {
    return sscanf(buf, "move %d %d", o, d) == 2;
}

/* Devolve 1 se col é um índice de coluna válido (0 a NUM_COLUNAS-1). */
static int colunaValida(int col) {
    return col >= 0 && col < NUM_COLUNAS;
}

/* Executa o movimento orig→dest, guardando estado para undo.
 * Cancela o guardado se o movimento for inválido. */
static void executarMovimento(EstadoJogo *e, int orig, int dest) {
    guardarEstado(e);
    int ok = moverSequencia(e, orig, dest);
    if (ok) {
        removerSequencias(e);
    } else {
        cancelarGuardado(e);
        printf("\n[!] Jogada invalida!");
        aguardarEnter();
    }
}

/* Processa um comando "move X Y" já lido em buf.
 * Valida os índices e delega em executarMovimento. */
static void processarMove(EstadoJogo *e, const char *buf) {
    int o, d;
    if (!parsearMove(buf, &o, &d) || !colunaValida(o) || !colunaValida(d)) {
        printf("\n[!] Sintaxe invalida. Exemplo: move 3 7");
        aguardarEnter();
    } else {
        executarMovimento(e, o, d);
    }
}

/* Desfaz a última jogada ou informa que não há histórico disponível. */
static void processarUndo(EstadoJogo *e) {
    int ok = desfazerJogada(e);
    if (!ok) {
        printf("\n[!] Sem jogadas para desfazer!");
        aguardarEnter();
    }
}

/* Devolve 1 se buf é exactamente o comando de um único caractere c
 * (aceita minúscula ou maiúscula). Ex: ehComando("d", 'd') == 1,
 * mas ehComando("dejerherh", 'd') == 0. */
static int ehComando(const char *buf, char c) {
    return buf[1] == '\0' && (buf[0] == c || buf[0] == c - 32);
}

/* Interpreta a linha lida e executa a acção correspondente.
 * Devolve 0 se o jogador pediu para sair, 1 caso contrário. */
static int processarComando(EstadoJogo *e, const char *buf) {
    if      (ehComando(buf, 'q'))            return 0;
    else if (ehComando(buf, 'd'))            calcularMelhorJogada(e);
    else if (ehComando(buf, 'u'))            processarUndo(e);
    else if (buf[0] == 'm' || buf[0] == 'M') processarMove(e, buf);
    else {
        printf("\n[!] Comando desconhecido. Use: move X Y | d | u | q");
        aguardarEnter();
    }
    return 1;
}

/* Mostra o prompt, lê a linha e processa o comando.
 * Devolve 0 se o jogador pediu para sair, 1 caso contrário. */
static int executarTurno(EstadoJogo *e) {
    char buf[TAM_LINHA] = {0};
    printf("\nA tua jogada: ");
    if (lerLinha(buf, TAM_LINHA) == 0) return 0;
    return processarComando(e, buf);
}

/* Verifica vitória/derrota e imprime a mensagem adequada.
 * Devolve 0 se o jogo terminou, 1 se ainda há jogo. */
static int verificarFimJogo(EstadoJogo *e) {
    if (verificarVitoria(e)) {
        printf("\nPARABENS! Completaste as 4 sequencias e ganhaste o jogo!\n");
        return 0;
    }
    if (verificarDerrota(e)) {
        printf("\nSem mais jogadas possiveis. Boa tentativa!\n");
        return 0;
    }
    return 1;
}

/* Inicializa o EstadoJogo e prepara o tabuleiro para uma nova partida. */
static void iniciarEstado(EstadoJogo *e) {
    e->destaque_origem      = -1;
    e->destaque_destino     = -1;
    e->destaque_seq_inicio  = -1;
    e->destaque_score       = 0;
    e->sequencias_removidas = 0;
    e->historico_topo       = -1;
    prepararBaralho(e);
    misturarBaralho(e);
    prepararMesa(e);
}

/* Ponto de entrada: inicializa o jogo e corre o ciclo principal. */
int main(void) {
    srand((unsigned int)time(NULL));
    EstadoJogo estado;
    iniciarEstado(&estado);
    int jogar = 1;
    while (jogar == 1) {
        system("clear");
        mostrarMesa(&estado);
        limparDestaques(&estado);
        jogar = verificarFimJogo(&estado);
        if (jogar == 1) jogar = executarTurno(&estado);
    }
    return 0;
}