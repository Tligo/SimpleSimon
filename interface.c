#include <stdio.h>
#include "interface.h"

// Repõe os destaques do estado a -1 (sem sugestão activa). 
void limparDestaques(EstadoJogo *e) {
    e->destaque_origem     = -1;
    e->destaque_destino    = -1;
    e->destaque_seq_inicio = -1;
    e->destaque_score      = 0;
}


/* Devolve o tipo de destaque da coluna para o cabeçalho:
  0=nenhum, 1=origem (roxo), 2=destino (verde). */
static int tipoDestaqueColuna(EstadoJogo *e, int col) {
    // Estas flags de retorno (1 e 2) vão ditar as regras de cor (switch lógico) mais à frente no código
    if (col == e->destaque_origem)  return 1;
    if (col == e->destaque_destino) return 2;
    return 0;
}


/* Devolve o tipo de destaque de uma carta específica (col, linha):
  1=roxo  → carta pertence à sequência movível sugerida (origem).
  2=verde → carta pertence à coluna de destino sugerida (coluna inteira).
  0=nenhum caso contrário. */
static int tipoDestaqueCarta(EstadoJogo *e, int col, int linha) {
    // A condição (linha >= destaque_seq_inicio) é o que permite pintar de roxo apenas
    // a "fatia" das cartas que vais mover, em vez de pintar a coluna toda.
    if (col == e->destaque_origem &&
        linha >= e->destaque_seq_inicio) return 1;
    if (col == e->destaque_destino)      return 2;
    return 0;
}


/* Emite o código de cor ANSI adequado antes de desenhar uma carta.
   Prioridade: destaque (dica) > cor do naipe. */
static void setCorCarta(Cartas c, int destaque) {
    // Ao imprimir estas constantes (que estão no .h), estamos a injetar códigos de escape no terminal (ex: \033[35m)
    // O terminal para de processar texto e altera o "pincel" de desenho para a cor correspondente.
    if      (destaque == 1)                    printf(COR_ROXA);
    else if (destaque == 2)                    printf(COR_VERDE);
    else if (c.naipe == 1 || c.naipe == 2)     printf(COR_VERMELHA);
}


// Repõe a cor do terminal se esta tiver sido alterada. 
static void resetCor(Cartas c, int destaque) {
    // Prevenção de bugs visuais: O COR_RESET (\033[0m) é obrigatório. Sem ele, a cor roxa/vermelha 
    // iria "vazar" e pintar o resto do tabuleiro e as letras do terminal para sempre.
    if (destaque != 0 || c.naipe == 1 || c.naipe == 2) printf(COR_RESET);
}


// Desenha a linha superior (┌─────┐) das cartas na posição 'linha'. 
static void imprimirLinhaTopo(EstadoJogo *e, int linha) {
    FOR(i, NUM_COLUNAS) {
        // Verifica se a pilha atual tem altura suficiente para ser desenhada nesta iteração do ciclo
        if (linha <= e->colunas[i].topo) {
            Cartas c    = e->colunas[i].cartas[linha];
            int    dest = tipoDestaqueCarta(e, i, linha);
            setCorCarta(c, dest);
            
            // O uso de códigos hexadecimais Unicode (ex: \u250C) garante que os cantos das cartas
            // são desenhados de forma perfeita em qualquer sistema operativo, ignorando problemas de "locale"
            printf("\u250C\u2500\u2500\u2500\u2500\u2500\u2510"); /* ┌─────┐ */
            resetCor(c, dest);
        } else {
            // "Padding" (enchimento): Imprime 7 espaços vazios para manter a formatação em grelha intacta
            // caso não haja carta nesta posição.
            printf("       "); /* 7 espaços para manter alinhamento */
        }
        printf(" "); // Margem (espaçamento horizontal) entre as cartas
    }
    printf("\n"); // Carriage return obrigatório ao fim de ler as 10 colunas
}


// Desenha a linha central (│ V N │) das cartas na posição 'linha'. 
static void imprimirLinhaMeio(EstadoJogo *e, int linha) {
    FOR(i, NUM_COLUNAS) {
        if (linha <= e->colunas[i].topo) {
            Cartas c    = e->colunas[i].cartas[linha];
            int    dest = tipoDestaqueCarta(e, i, linha);
            setCorCarta(c, dest);
            
            /* O modificador de formatação '%-2s' é um truque de C que força a string a ocupar 
               SEMPRE 2 caracteres de largura, alinhando à esquerda (por causa do sinal -). 
               Isto impede que cartas como o "10" empurrem a parede direita "│" para o lado. */
            printf("\u2502 %-2s%s \u2502", LETRAS_VALORES[c.valor], SIMBOLOS_NAIPES[c.naipe]);
            resetCor(c, dest);
        } else {
            printf("       ");
        }
        printf(" ");
    }
    printf("\n");
}


// Desenha a linha inferior (└─────┘) das cartas na posição 'linha'. 
static void imprimirLinhaFundo(EstadoJogo *e, int linha) {
    FOR(i, NUM_COLUNAS) {
        if (linha <= e->colunas[i].topo) {
            Cartas c    = e->colunas[i].cartas[linha];
            int    dest = tipoDestaqueCarta(e, i, linha);
            setCorCarta(c, dest);
            printf("\u2514\u2500\u2500\u2500\u2500\u2500\u2518"); /* └─────┘ */
            resetCor(c, dest);
        } else {
            printf("       ");
        }
        printf(" ");
    }
    printf("\n");
}


// Devolve o número máximo de cartas em qualquer coluna (linhas a desenhar). 
static int calcularMaxLinhas(EstadoJogo *e) {
    int max = 0;
    // Percorre todas as pilhas para descobrir qual é a mais alta.
    // O terminal imprime sempre de cima para baixo, por isso o ciclo principal precisa de saber 
    // quantas "camadas" no máximo tem de percorrer antes de parar.
    FOR(i, NUM_COLUNAS) {
        if (e->colunas[i].topo + 1 > max) max = e->colunas[i].topo + 1;
    }
    return max;
}


/* Imprime os rótulos C0…C9, destacando a coluna de origem (roxo)
   e a de destino (verde) da dica activa. */
static void imprimirCabecalhosColunas(EstadoJogo *e) {
    FOR(i, NUM_COLUNAS) {
        int dest = tipoDestaqueColuna(e, i);
        if (dest == 1) printf(COR_ROXA);
        if (dest == 2) printf(COR_VERDE);
        
        // C%-2d imprime o número da coluna. O espaço em branco à frente perfaz os 8 caracteres
        // totais de largura, que é a conta exata para alinhar o cabeçalho com a carta abaixo dele.
        printf("C%-2d     ", i); /* 8 chars: alinha com a largura de cada carta */
        if (dest != 0) printf(COR_RESET);
    }
    printf("\n\n");
}


// Imprime o cabeçalho com título, contador e instruções de jogo. 
static void imprimirCabecalho(EstadoJogo *e) {
    printf("\n================================================================");
    printf("================\n");
    
    // A interface lê o valor 'sequencias_removidas' da struct para o imprimir.
    // Como a vitória é alcançada aos 4, isto serve de score em tempo real.
    printf("  Simple Simon  |  Sequencias completas: %d / 4\n",
           e->sequencias_removidas);
    printf("  Comandos: move X Y  |  d = dica  |  u = undo  |  q = sair\n");
    printf("================================================================");
    printf("================\n\n");
}


// Função principal da interface: desenha o estado completo do tabuleiro. 
void mostrarMesa(EstadoJogo *e) {
    imprimirCabecalho(e);
    imprimirCabecalhosColunas(e);

    int max = calcularMaxLinhas(e);
    
    // Abordagem Matricial: Desenha as camadas (topo, meio, fundo) de todas as cartas no nível 'linha'
    // atravessando as colunas todas da esquerda para a direita, antes de "descer" uma linha no terminal.
    FOR(linha, max) {
        imprimirLinhaTopo(e, linha);
        imprimirLinhaMeio(e, linha);
        imprimirLinhaFundo(e, linha);
    }

    printf("================================================================");
    printf("================\n");
}