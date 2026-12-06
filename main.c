/*
 * ============================================================================
 * main.c — Ciclo Principal (REPL) da MiniShell (AHSO)
 * ============================================================================
 * Responsabilidades:
 *   1. Ignorar SIGINT (Ctrl+C) na propria shell para que interrompa apenas
 *      comandos externos em foreground, sem fechar a MiniShell.
 *   2. Recolher processos filhos em background ja terminados (evita zombies).
 *   3. Apresentar a prompt dinamica com a diretoria atual (getcwd).
 *   4. Ler cada linha de comando do utilizador (fgets), validando EOF e
 *      linhas que ultrapassem MAX_LINE.
 *   5. Tratar a re-execucao do historico (!n) antes do registo e do parse.
 *   6. Guardar o comando no historico, expandir variaveis $VAR, fazer parse
 *      dos argumentos/operadores e delegar a execucao ao modulo executor.c.
 * ============================================================================
 */

#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "parser.h"
#include "executor.h"
#include "builtins.h"
#include "history.h"

/*
 * Avanca espacos e tabs no inicio de uma string.
 * Usada para ignorar linhas vazias e detetar o prefixo '!n' mesmo com espacos.
 */
static const char *skip_leading_spaces(const char *s) {
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    return s;
}

/*
 * Descarta caracteres restantes no stdin quando o utilizador introduz
 * uma linha maior do que o buffer MAX_LINE, evitando que o resto da linha
 * seja interpretado por engano como um novo comando.
 */
static void discard_rest_of_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* descarta ate ao fim da linha */
    }
}

/*
 * Ponto de entrada da MiniShell.
 * Mantem o ciclo REPL (Read -> Expand -> Parse -> Execute -> Loop) ativo
 * ate o utilizador escrever 'exit'/'quit' ou enviar EOF (Ctrl+D).
 */
int main(void) {
    char line[MAX_LINE];
    char expanded[MAX_LINE * 2];
    CommandLine cmdline;
    int running = 1;

    /*
     * A propria shell ignora SIGINT (Ctrl+C) para nao terminar acidentalmente.
     * Os processos filhos em foreground restauram SIG_DFL em executor.c para
     * que o utilizador possa interromper comandos longos (ex: sleep 30).
     */
    signal(SIGINT, SIG_IGN);

    while (running) {
        /* 0. Recolher processos em background que ja tenham terminado (WNOHANG) */
        reap_background_processes();

        /* 1. Apresentar a prompt com a diretoria de trabalho atual */
        char cwd[MAX_LINE];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("myshell:%s> ", cwd);
        } else {
            printf("myshell> ");
        }
        fflush(stdout);

        /* 2. Ler comando do utilizador (termina se receber EOF / Ctrl+D) */
        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\n");
            break;
        }

        /* Verificar se a linha excedeu o tamanho maximo do buffer MAX_LINE */
        if (strchr(line, '\n') == NULL && !feof(stdin)) {
            discard_rest_of_line();
            fprintf(stderr, "myshell: linha demasiado longa (maximo %d caracteres)\n", MAX_LINE - 1);
            continue;
        }

        /* Remover '\r' e '\n' do final da linha */
        line[strcspn(line, "\r\n")] = '\0';

        const char *trimmed = skip_leading_spaces(line);
        if (*trimmed == '\0') {
            continue; /* Linha vazia: volta logo a mostrar a prompt */
        }

        /* 3. Verificar se e re-execucao de comando do historico (!n) */
        if (trimmed[0] == '!') {
            /* Exige digito imediatamente apos '!' (rejeita '!', '! 1', '!+1', '!-1') */
            if (!isdigit((unsigned char)trimmed[1])) {
                fprintf(stderr, "myshell: formato invalido '%s' (use !n, ex: !1)\n", trimmed);
                continue;
            }

            char *endptr = NULL;
            long index = strtol(trimmed + 1, &endptr, 10);

            /* Permite apenas espacos no fim da linha apos o numero */
            while (*endptr != '\0' && isspace((unsigned char)*endptr)) {
                endptr++;
            }

            if (*endptr != '\0' || index <= 0) {
                fprintf(stderr, "myshell: formato invalido '%s' (use !n, ex: !1)\n", trimmed);
                continue;
            }

            const char *hist_cmd = history_get((int)index);
            if (hist_cmd == NULL) {
                fprintf(stderr, "myshell: comando !%ld nao encontrado no historico\n", index);
                continue;
            }

            /* Mostra o comando recuperado e substitui 'line' antes de guardar/executar */
            printf("%s\n", hist_cmd);
            fflush(stdout);
            strncpy(line, hist_cmd, sizeof(line) - 1);
            line[sizeof(line) - 1] = '\0';
        }

        /* 4. Guardar comando efetivo no historico (nunca guarda '!n' literal) */
        history_add(line);

        /* 5. Expandir variaveis de ambiente ($VAR fora de aspas simples) */
        expand_env_vars(line, expanded, sizeof(expanded));

        /* 6. Fazer parse da linha (comandos, argumentos, pipes, redirecionamentos e &) */
        int num_cmds = parse_command(expanded, &cmdline);
        if (num_cmds <= 0) {
            continue; /* Linha vazia ou erro de sintaxe ja reportado */
        }

        /* 7. Executar o comando (interno, externo, redirecionamentos ou pipes) */
        running = execute_command(&cmdline);
    }

    return 0;
}
