/*
 * ============================================================================
 * history.h — Interface do Modulo de Historico de Comandos
 * ============================================================================
 * Gere os ultimos MAX_HISTORY comandos executados na sessao atual, dando
 * suporte ao comando interno 'history' e a re-execucao via '!n'.
 * ============================================================================
 */

#ifndef HISTORY_H
#define HISTORY_H

#define MAX_HISTORY 100 /* Numero maximo de comandos guardados em memoria */

/* Guarda um comando no historico (ignora linhas vazias ou NULL). */
void history_add(const char *line);

/* Imprime todos os comandos guardados no historico, numerados a partir de 1. */
void history_print(void);

/* Devolve o comando na posicao 'index' (base 1), ou NULL se fora dos limites. */
const char *history_get(int index);

/* Devolve quantos comandos estao guardados atualmente no historico. */
int history_count(void);

#endif
