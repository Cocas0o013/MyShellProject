#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "parser.h"

// Recolhe processos filhos em background que ja tenham terminado (evita zombies)
void reap_background_processes(void);

// Executa um comando interno (delegando para builtins.c)
int execute_builtin(char **args);

// Executa uma linha de comandos completa (built-in, comando externo, redirecionamentos e pipes).
// Devolve 0 se o utilizador pediu para sair (exit/quit), ou 1 para continuar o loop.
int execute_command(const CommandLine *cmdline);

#endif
