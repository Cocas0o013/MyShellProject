#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "parser.h"
#include "executor.h"
#include "builtins.h"
#include "history.h"

// Remove espacos no inicio e fim da linha para verificar se esta vazia
static const char *skip_leading_spaces(const char *s) {
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    return s;
}

int main(void) {
    char line[MAX_LINE];
    char expanded[MAX_LINE * 2];
    CommandLine cmdline;
    int running = 1;

    while (running) {
        // 0. Recolher processos em background que ja tenham terminado
        reap_background_processes();

        // 1. Apresentar a prompt com a diretoria atual
        char cwd[MAX_LINE];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("myshell:%s> ", cwd);
        } else {
            printf("myshell> ");
        }
        fflush(stdout);

        // 2. Ler comando do utilizador (termina se receber EOF / Ctrl+D)
        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\n");
            break;
        }

        // Remover '\r' e '\n' do final da linha
        line[strcspn(line, "\r\n")] = '\0';

        const char *trimmed = skip_leading_spaces(line);
        if (*trimmed == '\0') {
            continue; // Linha vazia
        }

        // 3. Verificar se e re-execucao de comando do historico (!n)
        if (trimmed[0] == '!') {
            char *endptr = NULL;
            long index = strtol(trimmed + 1, &endptr, 10);
            if (trimmed[1] == '\0' || (*endptr != '\0' && !isspace((unsigned char)*endptr)) || index <= 0) {
                fprintf(stderr, "myshell: formato invalido '%s' (use !n, ex: !1)\n", trimmed);
                continue;
            }

            const char *hist_cmd = history_get((int)index);
            if (hist_cmd == NULL) {
                fprintf(stderr, "myshell: comando !%ld nao encontrado no historico\n", index);
                continue;
            }

            printf("%s\n", hist_cmd);
            strncpy(line, hist_cmd, sizeof(line) - 1);
            line[sizeof(line) - 1] = '\0';
        }

        // 4. Guardar comando no historico
        history_add(line);

        // 5. Expandir variaveis de ambiente ($VAR)
        expand_env_vars(line, expanded, sizeof(expanded));

        // 6. Fazer parse da linha (comandos, argumentos, pipes, redirecionamentos e &)
        int num_cmds = parse_command(expanded, &cmdline);
        if (num_cmds <= 0) {
            continue;
        }

        // 7. Executar o comando (interno, externo, redirecionamentos ou pipes)
        running = execute_command(&cmdline);
    }

    return 0;
}
