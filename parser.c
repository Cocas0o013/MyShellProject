/*
 * ============================================================================
 * parser.c — Expansao de Variaveis ($VAR) e Analise Sintatica de Comandos
 * ============================================================================
 * Implementa:
 *   - expand_env_vars(): substitui $VAR pelo valor da variavel de ambiente
 *     (respeitando aspas simples vs. aspas duplas).
 *   - next_token(): tokenizador que separa palavras, trata aspas simples e
 *     duplas, deteta aspas nao fechadas e isola operadores (|, <, >, >>, &).
 *   - parse_command(): constroi a estrutura CommandLine e valida erros de
 *     sintaxe antes de entregar o comando ao modulo executor.c.
 * ============================================================================
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

/*
 * Percorre 'input' e escreve em 'output' (ate max_len - 1 bytes) o texto
 * com todas as referencias $VAR expandidas.
 *
 * Regras de aspas (iguais ao bash):
 *   - Dentro de aspas simples ('...'): $VAR NAO e expandido (fica literal).
 *   - Dentro de aspas duplas ("..."): $VAR E expandido e apostrofos (')
 *     internos nao ativam o modo de aspas simples (ex: "It's $USER").
 */
void expand_env_vars(const char *input, char *output, size_t max_len) {
    size_t i = 0;
    size_t out = 0;
    int in_single_quote = 0;
    int in_double_quote = 0;

    while (input[i] != '\0' && out < max_len - 1) {
        if (input[i] == '\'' && !in_double_quote) {
            in_single_quote = !in_single_quote;
            output[out++] = input[i++];
            continue;
        }

        if (input[i] == '"' && !in_single_quote) {
            in_double_quote = !in_double_quote;
            output[out++] = input[i++];
            continue;
        }

        /* Expande $VAR quando fora de aspas simples e o nome comeca por letra ou '_' */
        if (input[i] == '$' && !in_single_quote &&
            (isalpha((unsigned char)input[i + 1]) || input[i + 1] == '_')) {
            char var_name[128];
            size_t v = 0;
            i++; /* Avanca o simbolo '$' */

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
            /* Se a variavel nao existir (val == NULL), substitui por string vazia */
        } else {
            output[out++] = input[i++];
        }
    }

    output[out] = '\0';
}

/*
 * Extrai o proximo token da string apontada por '*p' e grava-o em 'raw_buf'.
 *
 * Parametros de saida:
 *   - *is_op          -> 1 se o token for operador especial (|, <, >, >>, &), 0 caso contrario
 *   - *unclosed_quote -> 1 se o utilizador abriu ' ou " e nao fechou ate ao fim da linha
 *
 * Devolve um ponteiro para o inicio do token em 'raw_buf', ou NULL no fim da linha/erro.
 */
static char *next_token(const char **p, char *raw_buf, size_t *buf_pos,
                        size_t buf_max, int *is_op, int *unclosed_quote) {
    const char *s = *p;
    *is_op = 0;
    *unclosed_quote = 0;

    /* Ignora espacos, tabs e quebras de linha */
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') {
        s++;
    }

    if (*s == '\0' || *buf_pos >= buf_max - 1) {
        *p = s;
        return NULL;
    }

    char *start = &raw_buf[*buf_pos];

    /* Operadores especiais reconhecidos mesmo sem espacos (ex: ls|grep .c) */
    if (*s == '|' || *s == '<' || *s == '>' || *s == '&') {
        *is_op = 1;
        if (*buf_pos + 3 >= buf_max) {
            return NULL;
        }
        raw_buf[(*buf_pos)++] = *s;
        if (*s == '>' && *(s + 1) == '>') {
            /* Operador composto '>>' (append) */
            s++;
            raw_buf[(*buf_pos)++] = *s;
        }
        s++;
        raw_buf[(*buf_pos)++] = '\0';
        *p = s;
        return start;
    }

    /* Palavra normal (suporta argumentos com espacos entre aspas simples ou duplas) */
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
            if (*s != quote) {
                /* Chegou ao fim da string sem encontrar a aspa de fecho */
                *unclosed_quote = 1;
                *p = s;
                return NULL;
            }
            s++; /* Consome a aspa de fecho */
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

/*
 * Analisa a linha completa, preenchendo cmdline->commands[] (separados por '|'),
 * ficheiros de redirecionamento ('<', '>', '>>') e a flag de background ('&').
 */
int parse_command(const char *line, CommandLine *cmdline) {
    memset(cmdline, 0, sizeof(CommandLine));

    const char *cursor = line;
    size_t buf_pos = 0;
    int cmd_idx = 0;
    int arg_idx = 0;
    int is_op = 0;
    int unclosed_quote = 0;

    char *tok = next_token(&cursor, cmdline->raw_buf, &buf_pos,
                           sizeof(cmdline->raw_buf), &is_op, &unclosed_quote);
    if (unclosed_quote) {
        fprintf(stderr, "myshell: erro de sintaxe: aspas nao fechadas\n");
        return -1;
    }
    if (tok == NULL) {
        return 0; /* Linha vazia */
    }

    while (tok != NULL) {
        if (is_op && strcmp(tok, "|") == 0) {
            /* Pipe '|': tem de existir um comando valido antes do operador */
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
            /* Redirecionamento de entrada '<' ou saida '>' / '>>' */
            int is_input = (strcmp(tok, "<") == 0);
            int is_append = (strcmp(tok, ">>") == 0);

            int next_is_op = 0;
            int next_unclosed = 0;
            char *filename = next_token(&cursor, cmdline->raw_buf, &buf_pos,
                                        sizeof(cmdline->raw_buf), &next_is_op, &next_unclosed);
            if (next_unclosed) {
                fprintf(stderr, "myshell: erro de sintaxe: aspas nao fechadas\n");
                return -1;
            }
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
            /* Execucao em background '&': tem de ser o ultimo elemento da linha */
            cmdline->background = 1;
            int after_is_op = 0;
            int after_unclosed = 0;
            char *after = next_token(&cursor, cmdline->raw_buf, &buf_pos,
                                     sizeof(cmdline->raw_buf), &after_is_op, &after_unclosed);
            if (after != NULL || after_unclosed) {
                fprintf(stderr, "myshell: erro de sintaxe: '&' deve estar no final do comando\n");
                return -1;
            }
            break;
        } else {
            /* Argumento normal: guarda no vetor args[] reservando 1 espaco para NULL */
            if (arg_idx < MAX_ARGS - 1) {
                cmdline->commands[cmd_idx].args[arg_idx++] = tok;
            } else {
                fprintf(stderr, "myshell: limite maximo de argumentos excedido (%d)\n", MAX_ARGS - 1);
                return -1;
            }
        }

        tok = next_token(&cursor, cmdline->raw_buf, &buf_pos,
                         sizeof(cmdline->raw_buf), &is_op, &unclosed_quote);
        if (unclosed_quote) {
            fprintf(stderr, "myshell: erro de sintaxe: aspas nao fechadas\n");
            return -1;
        }
    }

    /* Garante que o ultimo comando nao ficou vazio (ex: "ls |", "&" ou "> out.txt") */
    if (arg_idx == 0) {
        fprintf(stderr, "myshell: erro de sintaxe: comando incompleto\n");
        return -1;
    }

    cmdline->commands[cmd_idx].args[arg_idx] = NULL;
    cmdline->num_commands = cmd_idx + 1;
    return cmdline->num_commands;
}
