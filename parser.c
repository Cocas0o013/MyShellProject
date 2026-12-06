#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

void expand_env_vars(const char *input, char *output, size_t max_len) {
    size_t i = 0;
    size_t out = 0;
    int in_single_quote = 0;

    while (input[i] != '\0' && out < max_len - 1) {
        if (input[i] == '\'') {
            in_single_quote = !in_single_quote;
            output[out++] = input[i++];
            continue;
        }

        // Expande $VAR fora de aspas simples
        if (input[i] == '$' && !in_single_quote &&
            (isalpha((unsigned char)input[i + 1]) || input[i + 1] == '_')) {
            char var_name[128];
            size_t v = 0;
            i++; // Avanca o '$'

            while ((isalnum((unsigned char)input[i]) || input[i] == '_') &&
                   v < sizeof(var_name) - 1) {
                var_name[v++] = input[i++];
            }
            var_name[v] = '\0';

            const char *val = getenv(var_name);
            if (val != NULL) {
                size_t len = strlen(val);
                if (out + len >= max_len) {
                    len = max_len - 1 - out;
                }
                memcpy(&output[out], val, len);
                out += len;
            }
        } else {
            output[out++] = input[i++];
        }
    }

    output[out] = '\0';
}

// Extrai o proximo token (palavra ou operador |, <, >, >>, &) para raw_buf
static char *next_token(const char **p, char *raw_buf, size_t *buf_pos, size_t buf_max, int *is_op) {
    const char *s = *p;
    *is_op = 0;

    // Ignora espacos e tabs
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') {
        s++;
    }

    if (*s == '\0' || *buf_pos >= buf_max - 1) {
        *p = s;
        return NULL;
    }

    char *start = &raw_buf[*buf_pos];

    // Operadores especiais: |, <, >, >>, &
    if (*s == '|' || *s == '<' || *s == '>' || *s == '&') {
        *is_op = 1;
        if (*buf_pos + 3 >= buf_max) {
            return NULL;
        }
        raw_buf[(*buf_pos)++] = *s;
        if (*s == '>' && *(s + 1) == '>') {
            s++;
            raw_buf[(*buf_pos)++] = *s;
        }
        s++;
        raw_buf[(*buf_pos)++] = '\0';
        *p = s;
        return start;
    }

    // Palavra normal (com suporte a aspas simples ou duplas)
    while (*s != '\0' && *s != ' ' && *s != '\t' && *s != '\r' && *s != '\n' &&
           *s != '|' && *s != '<' && *s != '>' && *s != '&') {
        if (*s == '"' || *s == '\'') {
            char quote = *s++;
            while (*s != '\0' && *s != quote) {
                if (*buf_pos + 1 < buf_max) {
                    raw_buf[(*buf_pos)++] = *s;
                }
                s++;
            }
            if (*s == quote) {
                s++;
            }
        } else {
            if (*buf_pos + 1 < buf_max) {
                raw_buf[(*buf_pos)++] = *s;
            }
            s++;
        }
    }

    if (*buf_pos < buf_max) {
        raw_buf[(*buf_pos)++] = '\0';
    }
    *p = s;
    return start;
}

int parse_command(const char *line, CommandLine *cmdline) {
    memset(cmdline, 0, sizeof(CommandLine));

    const char *cursor = line;
    size_t buf_pos = 0;
    int cmd_idx = 0;
    int arg_idx = 0;
    int is_op = 0;

    char *tok = next_token(&cursor, cmdline->raw_buf, &buf_pos, sizeof(cmdline->raw_buf), &is_op);
    if (tok == NULL) {
        return 0; // Linha vazia
    }

    while (tok != NULL) {
        if (is_op && strcmp(tok, "|") == 0) {
            // Pipe: o comando anterior nao pode estar vazio
            if (arg_idx == 0) {
                fprintf(stderr, "myshell: erro de sintaxe perto de '|'\n");
                return -1;
            }
            cmdline->commands[cmd_idx].args[arg_idx] = NULL;
            cmd_idx++;
            if (cmd_idx >= MAX_CMDS) {
                fprintf(stderr, "myshell: limite maximo de pipes excedido (%d)\n", MAX_CMDS);
                return -1;
            }
            arg_idx = 0;
        } else if (is_op && (strcmp(tok, "<") == 0 || strcmp(tok, ">") == 0 || strcmp(tok, ">>") == 0)) {
            int is_input = (strcmp(tok, "<") == 0);
            int is_append = (strcmp(tok, ">>") == 0);

            int next_is_op = 0;
            char *filename = next_token(&cursor, cmdline->raw_buf, &buf_pos, sizeof(cmdline->raw_buf), &next_is_op);
            if (filename == NULL || next_is_op) {
                fprintf(stderr, "myshell: falta o nome do ficheiro apos '%s'\n", tok);
                return -1;
            }

            if (is_input) {
                cmdline->commands[cmd_idx].input_file = filename;
            } else {
                cmdline->commands[cmd_idx].output_file = filename;
                cmdline->commands[cmd_idx].append_output = is_append;
            }
        } else if (is_op && strcmp(tok, "&") == 0) {
            cmdline->background = 1;
            // Verifica se ha algo invalido depois do '&'
            int after_is_op = 0;
            char *after = next_token(&cursor, cmdline->raw_buf, &buf_pos, sizeof(cmdline->raw_buf), &after_is_op);
            if (after != NULL) {
                fprintf(stderr, "myshell: erro de sintaxe: '&' deve estar no final do comando\n");
                return -1;
            }
            break;
        } else {
            if (arg_idx < MAX_ARGS - 1) {
                cmdline->commands[cmd_idx].args[arg_idx++] = tok;
            }
        }

        tok = next_token(&cursor, cmdline->raw_buf, &buf_pos, sizeof(cmdline->raw_buf), &is_op);
    }

    // Verifica se terminou com um '|' sem comando seguinte
    if (arg_idx == 0) {
        fprintf(stderr, "myshell: erro de sintaxe: comando incompleto\n");
        return -1;
    }

    cmdline->commands[cmd_idx].args[arg_idx] = NULL;
    cmdline->num_commands = cmd_idx + 1;
    return cmdline->num_commands;
}
