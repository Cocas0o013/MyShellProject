/*
 * ============================================================================
 * builtins.h — Interface dos Comandos Internos da MiniShell
 * ============================================================================
 * Os comandos internos (built-ins) correm diretamente no processo da shell,
 * sem fork()/exec(), pois alteram o estado interno da propria shell
 * (diretoria atual, variaveis de ambiente, historico ou encerramento).
 * ============================================================================
 */

#ifndef BUILTINS_H
#define BUILTINS_H

/* Devolve 1 se 'cmd' for um comando interno suportado, ou 0 caso contrario. */
int is_builtin(const char *cmd);

/*
 * Identifica e executa um comando interno:
 *   cd, exit, quit, help, clear, history, export, env.
 *
 * Devolve:
 *    1 -> Era um comando interno e foi executado
 *    0 -> Nao e um comando interno (deve ser lancado via fork/execvp)
 *   -1 -> O utilizador pediu para terminar a shell (exit / quit)
 */
int handle_builtin(char **args);

void builtin_help(void);
void builtin_cd(char **args);
void builtin_clear(void);
void builtin_export(char **args);
void builtin_env(void);

#endif
