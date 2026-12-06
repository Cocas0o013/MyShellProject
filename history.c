#include <stdio.h>
#include <string.h>
#include "history.h"
#include "parser.h"

static char history_entries[MAX_HISTORY][MAX_LINE];
static int total_entries = 0;

void history_add(const char *line) {
    if (line == NULL || line[0] == '\0') {
        return;
    }

    // Se ja atingiu o limite MAX_HISTORY, desloca os antigos para tras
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

void history_print(void) {
    if (total_entries == 0) {
        printf("(historico vazio)\n");
        return;
    }

    for (int i = 0; i < total_entries; i++) {
        printf("%4d  %s\n", i + 1, history_entries[i]);
    }
}

const char *history_get(int index) {
    if (index < 1 || index > total_entries) {
        return NULL;
    }
    return history_entries[index - 1];
}

int history_count(void) {
    return total_entries;
}
