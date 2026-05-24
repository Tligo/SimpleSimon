#include <stdlib.h>
#include "cartas.h"

// Devolve o símbolo UTF-8 do naipe (0=Espadas,1=Copas,2=Ouros,3=Paus).
const char *simboloNaipe(int naipe) {
    // 'static const' local: vive todo o programa mas NÃO é variável global
    static const char *simbolos[] = {
        "\xE2\x99\xA0",  /* ♠ Espadas */
        "\xE2\x99\xA5",  /* ♥ Copas   */
        "\xE2\x99\xA6",  /* ♦ Ouros   */
        "\xE2\x99\xA3"   /* ♣ Paus    */
    };
    return simbolos[naipe];
}

// Devolve a representação textual do valor (1=A, 2-10, 11=J, 12=Q, 13=K).
const char *letraValor(int valor) {
    static const char *letras[] = {
        "", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"
    };
    return letras[valor];
}


/* Preenche o baralho com as 52 cartas (4 naipes × 13 valores).
  Após a chamada, baralho.topo == 51 e as cartas estão por ordem. */
void prepararBaralho(EstadoJogo *e) {
    e->baralho.topo = -1;
    FOR(naipe, 4) {
        FOR(valor, 13) {
            // Avança o apontador da pilha (Push) para alocar o espaço da nova carta
            e->baralho.topo++;
            e->baralho.cartas[e->baralho.topo].naipe = naipe;
            // +1 alinha o ciclo (0 a 12) com os valores reais das cartas (1 a 13)
            e->baralho.cartas[e->baralho.topo].valor = valor + 1;
        }
    }
}

// Troca as cartas nas posições i e j da pilha b. 
static void trocarCartas(Pilha *b, int i, int j) {
    // Passagem por referência (Pilha *b) garante que as trocas acontecem na memória original
    Cartas t     = b->cartas[i];
    b->cartas[i] = b->cartas[j];
    b->cartas[j] = t;
}

// Realiza 100 trocas aleatórias no baralho
void misturarBaralho(EstadoJogo *e) {
    FOR(n, 100)
        trocarCartas(&e->baralho, rand() % 52, rand() % 52);
}

/* Devolve o número de cartas a distribuir à coluna col.
  Layout em pirâmide invertida (total = 52):
    Colunas 0-2 → 8 cartas cada (as mais "cheias")
    Colunas 3-9 → 7, 6, 5, 4, 3, 2, 1 carta (fórmula: 10 - col) */
static int cartasPorColuna(int col) {
    // Operador ternário: Se col for menor que 3, devolve 8. Senão, calcula a descida (ex: col 3 -> 10-3=7)
    return col < 3 ? 8 : 10 - col;
}

// Move uma carta do topo do baralho para o topo da coluna col. 
static void moverCartaParaColuna(EstadoJogo *e, int col) {
    e->colunas[col].topo++;
    e->colunas[col].cartas[e->colunas[col].topo] =
        e->baralho.cartas[e->baralho.topo];
    // "Remove" a carta do baralho recuando o apontador do topo (Pop lógico, não apaga a memória física)
    e->baralho.topo--;
}

// Distribui n cartas do topo do baralho para a coluna col. 
static void distribuirParaColuna(EstadoJogo *e, int col, int n) {
    int i = 0;
    while (i < n) {
        moverCartaParaColuna(e, col);
        i++;
    }
}

// Inicializa o tabuleiro: zera colunas e distribui as 52 cartas. 
void prepararMesa(EstadoJogo *e) {
    e->sequencias_removidas = 0;
    FOR(i, NUM_COLUNAS) {
        e->colunas[i].topo = -1;
        distribuirParaColuna(e, i, cartasPorColuna(i));
    }
}

/* Devolve 1 se 'superior' pode assentar sobre 'inferior':
  o valor de 'superior' deve ser exactamente inferior.valor - 1.
  O naipe é irrelevante para o movimento (qualquer para qualquer). */
int movimentoValido(Cartas superior, Cartas inferior) {
    return superior.valor == inferior.valor - 1;
}

/* Devolve 1 se as cartas nas posições pos e pos-1 da coluna col
  formam um par válido para sequência movível:
  valor consecutivo descendente E mesmo naipe. */
static int parSequenciaMovivel(EstadoJogo *e, int col, int pos) {
    Cartas sup = e->colunas[col].cartas[pos];
    // Acede à carta imediatamente "abaixo" na pilha para comparar
    Cartas inf = e->colunas[col].cartas[pos - 1];
    return movimentoValido(sup, inf) && sup.naipe == inf.naipe;
}

/* Conta quantas cartas do topo da coluna col formam uma sequência
  movível: valores consecutivos descendentes DO MESMO NAIPE.
  Exemplo: [..., 9♦, 8♠, 7♠] → devolve 2 (8♠+7♠ mesmo naipe;
           9♦→8♠ quebra porque naipes são diferentes). */
int tamanhoSequenciaMovivel(EstadoJogo *e, int col) {
    int pos = e->colunas[col].topo;
    // O ciclo recua de cima para baixo. Pára se a próxima carta quebrar a regra de movimento
    while (pos > 0 && parSequenciaMovivel(e, col, pos))
        pos--;
    // Matemática de índices: (Índice de cima - Índice onde parou) + 1 dá o tamanho total da fatia
    return e->colunas[col].topo - pos + 1;
}

/* Copia n cartas a partir do índice 'inicio' da coluna orig para dest,
  mantendo a ordem original, e actualiza os topos de ambas as colunas. */
static void copiarSequencia(EstadoJogo *e, int orig, int dest,
                            int inicio, int n) {
    int i = 0;
    while (i < n) {
        e->colunas[dest].topo++;
        // Deslocamento de índice (inicio + i): Percorre as cartas da origem da base da sequência até ao topo
        e->colunas[dest].cartas[e->colunas[dest].topo] =
            e->colunas[orig].cartas[inicio + i];
        i++;
    }
    // Corta a sequência inteira da origem de uma só vez
    e->colunas[orig].topo -= n;
}

/* Devolve 1 se a base da sequência movível de orig cabe no topo de dest.
  "Cabe" significa: base.valor == dest_topo.valor - 1 (qualquer naipe). */
static int sequenciaCabeEmDestino(EstadoJogo *e, int orig, int dest) {
    int    seq  = tamanhoSequenciaMovivel(e, orig);
    // Identifica o índice da carta "base" (a mais profunda) subtraindo o tamanho da sequência ao topo
    int    ini  = e->colunas[orig].topo - seq + 1;
    Cartas base = e->colunas[orig].cartas[ini];
    Cartas dtop = e->colunas[dest].cartas[e->colunas[dest].topo];
    return movimentoValido(base, dtop);
}

/* Tenta mover a sequência movível do topo de orig para dest.
 
  Regras verificadas:
    1. orig != dest e orig não está vazia.
    2. Se dest não está vazia, a base da sequência deve caber no topo.
    3. Se dest está vazia, qualquer sequência é aceite.
 
  Devolve 1 se o movimento foi executado, 0 se inválido. */
int moverSequencia(EstadoJogo *e, int orig, int dest) {
    if (orig == dest)               return 0;
    // Proteção de memória: impede leitura de colunas vazias
    if (e->colunas[orig].topo < 0) return 0;
    if (e->colunas[dest].topo >= 0 &&
        !sequenciaCabeEmDestino(e, orig, dest)) return 0;

    int seq    = tamanhoSequenciaMovivel(e, orig);
    int inicio = e->colunas[orig].topo - seq + 1;
    copiarSequencia(e, orig, dest, inicio, seq);
    return 1;
}


/* Devolve 1 se a carta na posição pos pertence à sequência K→A
  do mesmo naipe do topo (posição 'topo') da coluna col.
  Fórmula do valor esperado: topo - pos + 1 (topo=Ás=1, base=Rei=13). */
static int cartaNaSequencia(EstadoJogo *e, int col, int topo, int pos) {
    Cartas c    = e->colunas[col].cartas[pos];
    Cartas ctop = e->colunas[col].cartas[topo];
    // Equação posicional: Garante que a carta a N passos de profundidade tem um valor exatamente N unidades maior que o topo
    return c.naipe == ctop.naipe && c.valor == topo - pos + 1;
}

/* Devolve 1 se as 13 cartas do topo da coluna col formam K→A do mesmo naipe.
  Requer pelo menos 13 cartas (topo >= 12). */
int verificarSequenciaCompleta(EstadoJogo *e, int col) {
    int topo = e->colunas[col].topo;
    int pos  = topo;
    // A coluna tem de ter no mínimo 13 cartas (índice 12) para sequer valer a pena verificar
    int ok   = topo >= 12;
    // Limita a janela de pesquisa a exatamente 13 cartas (topo - 13)
    while (ok && pos > topo - 13) {
        ok = cartaNaSequencia(e, col, topo, pos);
        pos--;
    }
    return ok;
}

/* Percorre todas as colunas e remove as sequências K→A completas.
   Cada remoção incrementa o contador sequencias_removidas. */
void removerSequencias(EstadoJogo *e) {
    FOR(i, NUM_COLUNAS) {
        if (verificarSequenciaCompleta(e, i)) {
            // "Apaga" as 13 cartas instantaneamente apenas recuando o apontador. Os dados ficam na memória mas o jogo ignora-os.
            e->colunas[i].topo -= 13;
            e->sequencias_removidas++;
        }
    }
}


// Devolve 1 se as 4 sequências K→A foram completadas (vitória). 
int verificarVitoria(EstadoJogo *e) {
    return e->sequencias_removidas == 4;
}

/* Devolve 1 se a sequência movível de orig pode ser colocada em dest:
   - dest vazia → aceita sempre (qualquer sequência).
   - dest não vazia → base da sequência deve caber no topo de dest. */
static int podeMovarPara(EstadoJogo *e, int orig, int dest) {
    if (e->colunas[orig].topo < 0) return 0;
    if (e->colunas[dest].topo < 0) return 1;
    return sequenciaCabeEmDestino(e, orig, dest);
}

// Devolve 1 se existe pelo menos um destino válido para a coluna orig. 
static int existeDestinoValido(EstadoJogo *e, int orig) {
    int j     = 0;
    int found = 0;
    // Short-circuit: O ciclo pára mal encontre a primeira jogada válida (found != 0), poupando processamento
    while (j < NUM_COLUNAS && found == 0) {
        if (j != orig) found = podeMovarPara(e, orig, j);
        j++;
    }
    return found;
}

// Devolve 1 se não existe nenhum movimento possível no tabuleiro (derrota). 
int verificarDerrota(EstadoJogo *e) {
    int i       = 0;
    int derrota = 1;
    // Short-circuit: Se encontrar sequer um destino válido, a derrota passa a falso (0) e a verificação pára
    while (i < NUM_COLUNAS && derrota == 1) {
        if (existeDestinoValido(e, i)) derrota = 0;
        i++;
    }
    return derrota;
}


/* Calcula a pontuação de um movimento orig→dest para efeitos de dica.
  Pontuação: 2 = dest do mesmo naipe que a base (sequência natural);
             1 = qualquer outro movimento válido (inclui coluna vazia). */
static int scoreSugestao(EstadoJogo *e, int orig, int dest) {
    int    seq  = tamanhoSequenciaMovivel(e, orig);
    int    ini  = e->colunas[orig].topo - seq + 1;
    Cartas base = e->colunas[orig].cartas[ini];
    
    // Dar preferência a colunas vazias atribui score base 1
    if (e->colunas[dest].topo < 0) return 1;
    
    Cartas dtop = e->colunas[dest].cartas[e->colunas[dest].topo];
    // Se ligar os naipes (ex: 7 de Copas para 8 de Copas), pontua 2. Se misturar naipes, pontua 1.
    return base.naipe == dtop.naipe ? 2 : 1;
}

/* Regista orig/dest como sugestão activa se o score for melhor que o actual.
  Guarda também a linha de início da sequência movível para destaque por carta. */
static void registarSugestao(EstadoJogo *e, int orig, int dest, int score) {
    // Abordagem "Rei da Colina": Substitui as variáveis de destaque se encontrar uma jogada mais lucrativa
    if (score > e->destaque_score) {
        int seq                = tamanhoSequenciaMovivel(e, orig);
        e->destaque_origem     = orig;
        e->destaque_destino    = dest;
        e->destaque_score      = score;
        e->destaque_seq_inicio = e->colunas[orig].topo - seq + 1;
    }
}

// Percorre todos os destinos possíveis para orig e regista o melhor. 
static void procurarJogadaDeColuna(EstadoJogo *e, int orig) {
    int j = 0;
    while (j < NUM_COLUNAS) {
        if (j != orig && podeMovarPara(e, orig, j))
            registarSugestao(e, orig, j, scoreSugestao(e, orig, j));
        j++;
    }
}

/* Calcula e assinala no estado a melhor jogada válida (dica).
  "Melhor" = mesmo naipe > qualquer outro movimento.
   Repõe todos os campos de destaque antes de procurar. */
void calcularMelhorJogada(EstadoJogo *e) {
    // Reset preventivo para garantir que dicas passadas não assombram a jogada atual
    e->destaque_origem     = -1;
    e->destaque_destino    = -1;
    e->destaque_seq_inicio = -1;
    e->destaque_score      = 0;
    FOR(i, NUM_COLUNAS)
        procurarJogadaDeColuna(e, i);
}

// Copia o estado actual das colunas e o contador para um snapshot.
static void preencherSnapshot(EstadoJogo *e, EstadoSnapshot *s) {
    // A atribuição direta de structs (s->colunas[i] = ...) em C copia todos os dados internos em bloco
    FOR(i, NUM_COLUNAS)
        s->colunas[i] = e->colunas[i];
    s->sequencias_removidas = e->sequencias_removidas;
}

/* Guarda uma fotografia do tabuleiro antes de uma jogada.
  Se o histórico estiver cheio, a jogada mais antiga é descartada
  (o histórico funciona como pilha de tamanho fixo MAX_HISTORICO). */
void guardarEstado(EstadoJogo *e) {
    // Proteção contra Stack Overflow: Só avança se não esgotar a memória reservada (MAX_HISTORICO)
    if (e->historico_topo < MAX_HISTORICO - 1)
        e->historico_topo++;
    preencherSnapshot(e, &e->historico[e->historico_topo]);
}

/* Cancela o último guardado (usado quando a jogada se revelou inválida).
  Só decrementa se houver algo guardado. */
void cancelarGuardado(EstadoJogo *e) {
    // Descarta o último estado guardado recuando o apontador, evitando lixo no histórico
    if (e->historico_topo >= 0)
        e->historico_topo--;
}

/* Restaura o tabuleiro ao estado anterior ao da última jogada.
  Devolve 1 se o undo foi executado, 0 se não há histórico. */
int desfazerJogada(EstadoJogo *e) {
    if (e->historico_topo < 0) return 0; // Impede "Undo" se não houver histórico
    
    EstadoSnapshot *s = &e->historico[e->historico_topo];
    FOR(i, NUM_COLUNAS)
        e->colunas[i] = s->colunas[i];
    e->sequencias_removidas = s->sequencias_removidas;
    
    // Move o apontador de volta ao passado, deixando a vaga livre para novas jogadas
    e->historico_topo--;
    return 1;
}