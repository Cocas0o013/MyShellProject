/*
 * ============================================================================
 * parser.h — Estruturas de Dados e Interface do Analisador de Comandos
 * ============================================================================
 * Define as estruturas Command e CommandLine usadas para representar uma
 * linha de comandos ja analisada (argumentos, pipes, redirecionamentos e &),
 * bem como as funcoes de expansao de variaveis de ambiente e parse.
 * ============================================================================
 */

#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

#define MAX_LINE 1024  /* Tamanho maximo de uma linha introduzida na shell */
#define MAX_ARGS 64    /* Numero maximo de argumentos por comando (inclui NULL final) */
#define MAX_CMDS 16    /* Numero maximo de comandos encadeados por pipes '|' */

/*
 * Representa um unico comando dentro de uma linha (ex: "grep .c > out.txt").
 * O array args termina obrigatoriamente em NULL, formato exigido por execvp().
 */
typedef struct {
    char *args[MAX_ARGS]; /* Vetor de argumentos: args[0] e o comando, termina em NULL */
    char *input_file;     /* Ficheiro para redirecionamento de entrada '<' (ou NULL) */
    char *output_file;    /* Ficheiro para redirecionamento de saida '>' ou '>>' (ou NULL) */
    int append_output;    /* 1 se usar '>>' (acrescentar), 0 se usar '>' (sobrescrever) */
} Command;

/*
 * Representa a linha completa de comandos (um comando simples ou um pipeline).
 * O campo raw_buf guarda os textos dos tokens em memoria estatica na struct,
 * evitando alocacoes dinamicas (malloc/free) e fugas de memoria.
 */
typedef struct {
    Command commands[MAX_CMDS]; /* Sequencia de comandos ligados por pipes '|' */
    int num_commands;           /* Total de comandos validos em commands[] (1..MAX_CMDS) */
    int background;             /* 1 se terminar com '&' (execucao em background), 0 caso contrario */
    char raw_buf[MAX_LINE * 4]; /* Buffer interno onde ficam armazenadas as strings dos tokens */
} CommandLine;

/*
 * Substitui referencias a variaveis de ambiente ($VAR) pelo seu valor atual
 * obtido com getenv(). Respeita aspas simples ('...' nao expande) e aspas
 * duplas ("..." expande normalmente), tal como no bash.
 */
void expand_env_vars(const char *input, char *output, size_t max_len);

/*
 * Faz o parse de uma linha de texto preenchendo 'cmdline' com comandos,
 * argumentos, pipes ('|'), redirecionamentos ('<', '>', '>>') e '&'.
 *
 * Devolve:
 *   > 0 -> numero de comandos encontrados
 *     0 -> linha vazia (apenas espacos)
 *    -1 -> erro de sintaxe (mensagem de erro ja impressa em stderr)
 */
int parse_command(const char *line, CommandLine *cmdline);

#endif
