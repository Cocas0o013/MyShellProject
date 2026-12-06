#ifndef BUILTINS_H
#define BUILTINS_H

// Devolve 1 se 'cmd' for um comando interno da shell, ou 0 caso contrario
int is_builtin(const char *cmd);

// Verifica e executa um comando interno (cd, exit, quit, help, clear, history, export, env).
// Devolve:
//   1 -> Era um comando interno e foi executado
//   0 -> Nao e um comando interno (deve ser executado pelo executor.c)
//  -1 -> O utilizador pediu para sair da shell (exit / quit)
int handle_builtin(char **args);

void builtin_help(void);
void builtin_cd(char **args);
void builtin_clear(void);
void builtin_export(char **args);
void builtin_env(void);

#endif
