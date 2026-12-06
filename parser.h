#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

#define MAX_LINE 1024
#define MAX_ARGS 64
#define MAX_CMDS 16

// Representa um unico comando (e eventuais redirecionamentos < ou >)
typedef struct {
    char *args[MAX_ARGS]; // Argumentos terminados em NULL (ex: {"ls", "-la", NULL})
    char *input_file;     // Ficheiro para redirecionamento de entrada '<' (ou NULL)
    char *output_file;    // Ficheiro para redirecionamento de saida '>' ou '>>' (ou NULL)
    int append_output;    // 1 se usar '>>' (append), 0 se usar '>' (sobrescrever)
} Command;

// Representa a linha completa (um ou mais comandos ligados por pipes '|')
typedef struct {
    Command commands[MAX_CMDS];
    int num_commands;
    int background;              // 1 se terminar com '&', 0 caso contrario
    char raw_buf[MAX_LINE * 4];  // Buffer interno onde ficam guardados os tokens
} CommandLine;

// Substitui referencias a variaveis de ambiente ($VAR) pelo seu valor atual
void expand_env_vars(const char *input, char *output, size_t max_len);

// Faz parse da linha em comandos, argumentos, pipes ('|'), redirecionamentos ('<', '>') e '&'.
// Devolve:
//   > 0 -> numero de comandos encontrados
//     0 -> linha vazia
//    -1 -> erro de sintaxe
int parse_command(const char *line, CommandLine *cmdline);

#endif
