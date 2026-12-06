#ifndef HISTORY_H
#define HISTORY_H

#define MAX_HISTORY 100

// Guarda um comando no historico (ignora linhas vazias)
void history_add(const char *line);

// Imprime todos os comandos guardados no historico (numerados a partir de 1)
void history_print(void);

// Devolve o comando na posicao 'index' (1-based), ou NULL se nao existir
const char *history_get(int index);

// Devolve quantos comandos estao guardados atualmente
int history_count(void);

#endif
