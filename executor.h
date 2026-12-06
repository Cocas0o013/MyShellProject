/*
 * ============================================================================
 * executor.h — Interface do Modulo de Execucao de Processos
 * ============================================================================
 * Declara as funcoes responsaveis por executar comandos internos e externos,
 * gerir redirecionamentos (<, >, >>), pipelines (|) e recolha de processos
 * em background (&).
 * ============================================================================
 */

#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "parser.h"

/*
 * Recolhe sem bloquear (WNOHANG) todos os processos filhos em background
 * que ja tenham terminado, evitando a acumulacao de processos zombie.
 */
void reap_background_processes(void);

/*
 * Executa um comando interno (built-in), delegando para handle_builtin().
 * Devolve 1 se executado, 0 se nao for built-in, ou -1 para sair da shell.
 */
int execute_builtin(char **args);

/*
 * Executa uma linha de comandos completa (built-in, comando externo,
 * redirecionamentos de I/O, pipes e execucao em background).
 * Devolve 0 se o utilizador pediu para terminar a shell (exit/quit),
 * ou 1 para continuar o ciclo principal.
 */
int execute_command(const CommandLine *cmdline);

#endif
