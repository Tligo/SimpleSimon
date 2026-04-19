/**
 * @file testes_logica.c
 * @brief Testes CUnit para o módulo de lógica do Simple Simon (cartas.c).
 */

#include <stdio.h>
#include <stdlib.h>
#include "cartas.h"
#include "CUnit/Basic.h"

/* ================================================================== */
/* Auxiliares partilhados                                              */
/* ================================================================== */

static void initEstado(EstadoJogo *e) {
    e->destaque_origem      = -1;
    e->destaque_destino     = -1;
    e->destaque_seq_inicio  = -1;
    e->destaque_score       = 0;
    e->sequencias_removidas = 0;
    e->historico_topo       = -1;
    e->baralho.topo         = -1;
    FOR(i, NUM_COLUNAS) e->colunas[i].topo = -1;
}

static Cartas carta(int valor, int naipe) {
    Cartas c;
    c.valor = valor;
    c.naipe = naipe;
    return c;
}

static void push(EstadoJogo *e, int col, Cartas c) {
    e->colunas[col].topo++;
    e->colunas[col].cartas[e->colunas[col].topo] = c;
}

static int init_s(void) { return 0; }
static int clean_s(void) { return 0; }

/* ================================================================== */
/* Testes Unitários                                                   */
/* ================================================================== */

void teste_baralho_52_cartas(void) {
    EstadoJogo e;
    initEstado(&e);
    prepararBaralho(&e);
    CU_ASSERT_EQUAL(e.baralho.topo, 51);
}

void teste_baralho_valores_validos(void) {
    EstadoJogo e;
    initEstado(&e);
    prepararBaralho(&e);
    FOR(i, 52) {
        CU_ASSERT(e.baralho.cartas[i].valor >= 1);
        CU_ASSERT(e.baralho.cartas[i].valor <= 13);
    }
}

void teste_baralho_naipes_validos(void) {
    EstadoJogo e;
    initEstado(&e);
    prepararBaralho(&e);
    FOR(i, 52) {
        CU_ASSERT(e.baralho.cartas[i].naipe >= 0);
        CU_ASSERT(e.baralho.cartas[i].naipe <= 3);
    }
}

void teste_baralho_sem_duplicados(void) {
    EstadoJogo e;
    initEstado(&e);
    prepararBaralho(&e);
    int cont[4][14] = {0};
    FOR(i, 52) cont[e.baralho.cartas[i].naipe][e.baralho.cartas[i].valor]++;
    FOR(n, 4) { for (int v = 1; v <= 13; v++) CU_ASSERT_EQUAL(cont[n][v], 1); }
}

void teste_mistura_mantem_52(void) {
    EstadoJogo e;
    initEstado(&e);
    prepararBaralho(&e);
    misturarBaralho(&e);
    CU_ASSERT_EQUAL(e.baralho.topo, 51);
}

void teste_mistura_muda_ordem(void) {
    EstadoJogo e;
    initEstado(&e);
    prepararBaralho(&e);
    Cartas antes[52];
    FOR(i, 52) antes[i] = e.baralho.cartas[i];
    misturarBaralho(&e);
    int igual = 1;
    FOR(i, 52) if(antes[i].valor != e.baralho.cartas[i].valor) igual = 0;
    CU_ASSERT_EQUAL(igual, 0);
}

void teste_mesa_distribuicao(void) {
    EstadoJogo e;
    initEstado(&e);
    prepararBaralho(&e);
    prepararMesa(&e);
    CU_ASSERT_EQUAL(e.colunas[0].topo, 7);
    CU_ASSERT_EQUAL(e.colunas[9].topo, 0);
}

void teste_mov_valido(void) {
    CU_ASSERT_EQUAL(movimentoValido(carta(6,0), carta(7,0)), 1);
    CU_ASSERT_EQUAL(movimentoValido(carta(9,2), carta(10,3)), 1);
    CU_ASSERT_EQUAL(movimentoValido(carta(5,0), carta(5,1)), 0);
}

void teste_seq_movivel(void) {
    EstadoJogo e;
    initEstado(&e);
    push(&e, 0, carta(8,2));
    push(&e, 0, carta(7,2));
    CU_ASSERT_EQUAL(tamanhoSequenciaMovivel(&e, 0), 2);
}

void teste_mover_seq(void) {
    EstadoJogo e;
    initEstado(&e);
    push(&e, 0, carta(5,1));
    moverSequencia(&e, 0, 1);
    CU_ASSERT_EQUAL(e.colunas[1].cartas[0].valor, 5);
}

void teste_vitoria(void) {
    EstadoJogo e;
    initEstado(&e);
    e.sequencias_removidas = 4;
    CU_ASSERT_EQUAL(verificarVitoria(&e), 1);
}

void teste_derrota_ha_jogada(void) {
    EstadoJogo e;
    initEstado(&e);
    push(&e, 0, carta(7,0));
    push(&e, 1, carta(8,0));
    CU_ASSERT_EQUAL(verificarDerrota(&e), 0);
}

void teste_hint(void) {
    EstadoJogo e;
    initEstado(&e);
    push(&e, 0, carta(7,0));
    push(&e, 1, carta(8,0));
    calcularMelhorJogada(&e);
    CU_ASSERT(e.destaque_origem >= 0);
}

void teste_undo(void) {
    EstadoJogo e;
    initEstado(&e);
    guardarEstado(&e);
    e.sequencias_removidas = 1;
    desfazerJogada(&e);
    CU_ASSERT_EQUAL(e.sequencias_removidas, 0);
}

/* ================================================================== */
/* Registo de Suites                                                  */
/* ================================================================== */

static void reg1(void) {
    CU_pSuite s = CU_add_suite("Suite1", init_s, clean_s);
    CU_add_test(s, "baralho 52", teste_baralho_52_cartas);
    CU_add_test(s, "valores", teste_baralho_valores_validos);
    CU_add_test(s, "naipes", teste_baralho_naipes_validos);
    CU_add_test(s, "duplicados", teste_baralho_sem_duplicados);
}

static void reg2(void) {
    CU_pSuite s = CU_add_suite("Suite2", init_s, clean_s);
    CU_add_test(s, "mistura", teste_mistura_mantem_52);
    CU_add_test(s, "ordem", teste_mistura_muda_ordem);
    CU_add_test(s, "mesa", teste_mesa_distribuicao);
}

static void reg3(void) {
    CU_pSuite s = CU_add_suite("Suite3", init_s, clean_s);
    CU_add_test(s, "mov", teste_mov_valido);
    CU_add_test(s, "seq", teste_seq_movivel);
    CU_add_test(s, "mover", teste_mover_seq);
}

static void reg4(void) {
    CU_pSuite s = CU_add_suite("Suite4", init_s, clean_s);
    CU_add_test(s, "vitoria", teste_vitoria);
    CU_add_test(s, "derrota", teste_derrota_ha_jogada);
    CU_add_test(s, "hint", teste_hint);
    CU_add_test(s, "undo", teste_undo);
}

/* Função para agrupar registos e reduzir statements na main */
static void registarTodos(void) {
    reg1();
    reg2();
    reg3();
    reg4();
}

int main(void) {
    if (CU_initialize_registry() != CUE_SUCCESS) return CU_get_error();
    registarTodos();
    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();
    CU_cleanup_registry();
    return CU_get_error();
}

