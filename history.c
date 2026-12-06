/*
 * ============================================================================
 * history.c — Armazenamento e Consulta do Historico de Comandos
 * ============================================================================
 * Mantem um vetor estatico com ate MAX_HISTORY (100) comandos. Quando o limite
 * e atingido, o comando mais antigo (indice 0) e descartado e todos os
 * restantes recuam uma posicao (politica FIFO).
 * ============================================================================
 */

#include <stdio.h>
#include <string.h>
#include "history.h"
#include "parser.h"

/* Armazenamento privado do modulo (visivel apenas dentro de history.c) */
static char history_entries[MAX_HISTORY][MAX_LINE];
static int total_entries = 0;

/*
 * Regista uma nova linha de comando no fim do historico.
 */
void history_add(const char *line) {
    if (line == NULL || line[0] == '\0') {
        return;
    }

    /* Se atingiu o limite MAX_HISTORY, remove o registo mais antigo (indice 0) */
    if (total_entries == MAX_HISTORY) {
        for (int i = 1; i < MAX_HISTORY; i++) {
            strcpy(history_entries[i - 1], history_entries[i]);
        }
        total_entries--;
    }

    strncpy(history_entries[total_entries], line, MAX_LINE - 1);
    history_entries[total_entries][MAX_LINE - 1] = '\0';
    total_entries++;
}

/*
 * Lista todos os comandos guardados, numerados de 1 a total_entries.
 */
void history_print(void) {
    if (total_entries == 0) {
        printf("(historico vazio)\n");
        return;
    }

    for (int i = 0; i < total_entries; i++) {
        printf("%4d  %s\n", i + 1, history_entries[i]);
    }
}

/*
 * Obtem o comando numero 'index' (1-based, ex: !1 -> history_entries[0]).
 */
const char *history_get(int index) {
    if (index < 1 || index > total_entries) {
        return NULL;
    }
    return history_entries[index - 1];
}

/*
 * Devolve o total de comandos armazenados neste momento.
 */
int history_count(void) {
    return total_entries;
}
