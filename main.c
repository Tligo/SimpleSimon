#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "cartas.h"
#include "interface.h"

#define TAM_LINHA 32  

/* Lê uma linha do stdin para buf (máx. n caracteres).
  Remove o '\n' final se presente.
  Devolve 1 se leu algo, 0 em caso de erro ou EOF. */
static int lerLinha(char *buf, int n) {
    // fgets é muito mais seguro que o scanf clássico porque impede Buffer Overflow (limita a leitura a 'n' chars)
    if (fgets(buf, n, stdin) == NULL) return 0;
    
    int len = (int)strlen(buf);
    // O fgets captura o 'ENTER' (\n) que o jogador dá no teclado. 
    // É crucial substituir esse \n pelo terminador de string (\0) para que a comparação de strings não falhe mais à frente.
    if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
    return 1;
}

// Aguarda que o jogador pressione ENTER após uma mensagem de erro. 
static void aguardarEnter(void) {
    printf(" (Pressione ENTER para continuar)");
    char buf[TAM_LINHA];
    // Consome o input pendente no teclado, criando um efeito de pausa no jogo
    lerLinha(buf, TAM_LINHA);
}

/* Tenta interpretar buf como "move X Y" onde X e Y são colunas 0-9.
  Preenche *o e *d e devolve 1 se a sintaxe for válida, 0 caso contrário. */
static int parsearMove(const char *buf, int *o, int *d) {
    // O sscanf (String Scanf) lê dados diretamente de uma string em vez do teclado.
    // Usamos os apontadores (*o e *d) para modificar diretamente as variáveis 'origem' e 'destino' na função que chamou esta.
    // Devolve o número de variáveis preenchidas com sucesso (temos de exigir que sejam exatamente 2).
    return sscanf(buf, "move %d %d", o, d) == 2;
}

// Devolve 1 se col é um índice de coluna válido (0 a NUM_COLUNAS-1). 
static int colunaValida(int col) {
    return col >= 0 && col < NUM_COLUNAS;
}

/* Executa o movimento orig→dest, guardando estado para undo.
  Cancela o guardado se o movimento for inválido. */
static void executarMovimento(EstadoJogo *e, int orig, int dest) {
    // Guarda proativamente o estado da mesa ANTES de tentar fazer qualquer estrago
    guardarEstado(e);
    int ok = moverSequencia(e, orig, dest);
    
    if (ok) {
        // Se o movimento for um sucesso, corre a verificação para ver se formou um Rei-Ás e limpa-o
        removerSequencias(e);
    } else {
        // Se a jogada for ilegal, a mesa não se altera, logo o "guardado" que fizemos acima é inútil.
        // Chamamos a função para apagar o snapshot e não desperdiçar memória do histórico.
        cancelarGuardado(e);
        printf("\n[!] Jogada invalida!");
        aguardarEnter();
    }
}

/* Processa um comando "move X Y" já lido em buf.
  Valida os índices e delega em executarMovimento. */
static void processarMove(EstadoJogo *e, const char *buf) {
    int o, d;
    // Short-circuit evaluation: Se o parsearMove falhar, o C nem tenta validar as colunas (o que evitaria erros caso ficassem com "lixo" da memória)
    if (!parsearMove(buf, &o, &d) || !colunaValida(o) || !colunaValida(d)) {
        printf("\n[!] Sintaxe invalida. Exemplo: move 3 7");
        aguardarEnter();
    } else {
        executarMovimento(e, o, d);
    }
}

// Desfaz a última jogada ou informa que não há histórico disponível. 
static void processarUndo(EstadoJogo *e) {
    int ok = desfazerJogada(e);
    if (!ok) {
        printf("\n[!] Sem jogadas para desfazer!");
        aguardarEnter();
    }
}

/* Devolve 1 se buf é exactamente o comando de um único caractere c
  (aceita minúscula ou maiúscula). Ex: ehComando("d", 'd') == 1,
  mas ehComando("dejerherh", 'd') == 0. */
static int ehComando(const char *buf, char c) {
    // buf[1] == '\0' garante que o comando tem exatamente UMA letra.
    // (buf[0] == c - 32) é um truque brilhante da Tabela ASCII: A diferença entre letras minúsculas (ex: 'd'=100) 
    // e maiúsculas ('D'=68) é sempre 32. Subtrair 32 converte automaticamente a tecla para maiúscula sem usar <ctype.h>!
    return buf[1] == '\0' && (buf[0] == c || buf[0] == c - 32);
}

/* Interpreta a linha lida e executa a acção correspondente.
  Devolve 0 se o jogador pediu para sair, 1 caso contrário. */
static int processarComando(EstadoJogo *e, const char *buf) {
    if      (ehComando(buf, 'q'))            return 0; // 0 vai quebrar o ciclo 'while' no main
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
  Devolve 0 se o jogador pediu para sair, 1 caso contrário. */
static int executarTurno(EstadoJogo *e) {
    char buf[TAM_LINHA] = {0}; // Inicializa o array todo a zeros (Null terminators) por segurança
    printf("\nA tua jogada: ");
    
    // Proteção contra fim de ficheiro (Ctrl+D no terminal)
    if (lerLinha(buf, TAM_LINHA) == 0) return 0;
    return processarComando(e, buf);
}

/* Verifica vitória/derrota e imprime a mensagem adequada.
  Devolve 0 se o jogo terminou, 1 se ainda há jogo. */
static int verificarFimJogo(EstadoJogo *e) {
    // Ordem de prioridade: É sempre necessário verificar a vitória ANTES da derrota.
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

// Inicializa o EstadoJogo e prepara o tabuleiro para uma nova partida. 
static void iniciarEstado(EstadoJogo *e) {
    // Zera completamente o histórico e os contadores antes de montar a mesa para impedir 
    // que uma nova partida nasça com as pontuações e lixo de memória da partida anterior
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

// Ponto de entrada: inicializa o jogo e corre o ciclo principal. 
int main(void) {
    // Alimenta o gerador de números aleatórios do C com o relógio interno do PC
    // Garantindo que a função misturarBaralho() dá sempre um baralho diferente a cada run
    srand((unsigned int)time(NULL));
    
    EstadoJogo estado; // Aloca a caixa gigante do jogo na memória
    iniciarEstado(&estado); // Passa a morada (apontador &) da caixa para inicializar
    
    int jogar = 1;
    
    // Arquitetura clássica de "Game Loop" (Ciclo de Jogo)
    while (jogar == 1) {
        system("clear"); // Limpa o output anterior do terminal criando um efeito visual de 'Frame'
        
        mostrarMesa(&estado);
        limparDestaques(&estado); // Apaga as dicas roxas/verdes da ronda passada para não ficarem congeladas no ecrã
        
        jogar = verificarFimJogo(&estado);
        
        // Se não ganhou nem perdeu, o jogo fica à espera do comando do utilizador
        if (jogar == 1) jogar = executarTurno(&estado);
    }
    return 0;
}