/*
 * ============================================================================
 * builtins.c — Implementacao dos Comandos Internos (Sem fork/exec)
 * ============================================================================
 * Implementa todos os comandos obrigatorios e opcionais que devem correr
 * dentro do proprio processo da MiniShell:
 *   - exit / quit    : termina o loop principal da shell
 *   - cd [dir]       : altera a diretoria atual do processo com chdir()
 *   - help           : apresenta a lista de comandos e funcionalidades
 *   - clear          : limpa o ecra usando sequencias ANSI (sem criar processos)
 *   - history        : apresenta o historico armazenado em memoria
 *   - export VAR=val : define/atualiza variaveis de ambiente via setenv()
 *   - env            : lista todas as variaveis de ambiente via extern environ
 * ============================================================================
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtins.h"
#include "history.h"
#include "parser.h"

/* Ponteiro POSIX para o array de strings "NOME=VALOR" do ambiente atual */
extern char **environ;

/*
 * Valida se o nome de uma variavel de ambiente segue a regra POSIX:
 * comeca por letra ou '_' e contem apenas letras, digitos ou '_'.
 */
static int is_valid_var_name(const char *name) {
    if (name == NULL || !(isalpha((unsigned char)name[0]) || name[0] == '_')) {
        return 0;
    }
    for (size_t i = 1; name[i] != '\0'; i++) {
        if (!(isalnum((unsigned char)name[i]) || name[i] == '_')) {
            return 0;
        }
    }
    return 1;
}

/*
 * Verifica se o nome do comando corresponde a um built-in da MiniShell.
 */
int is_builtin(const char *cmd) {
    if (cmd == NULL) {
        return 0;
    }
    return strcmp(cmd, "exit") == 0 ||
           strcmp(cmd, "quit") == 0 ||
           strcmp(cmd, "help") == 0 ||
           strcmp(cmd, "cd") == 0 ||
           strcmp(cmd, "clear") == 0 ||
           strcmp(cmd, "history") == 0 ||
           strcmp(cmd, "export") == 0 ||
           strcmp(cmd, "env") == 0;
}

/*
 * Comando interno 'help': imprime o resumo dos comandos e operadores suportados.
 */
void builtin_help(void) {
    printf("=== MiniShell (AHSO) ===\n");
    printf("Comandos internos disponiveis:\n");
    printf("  cd [dir]          - Muda de diretoria (sem argumento vai para HOME)\n");
    printf("  help              - Mostra esta mensagem de ajuda\n");
    printf("  clear             - Limpa o ecra\n");
    printf("  history           - Mostra o historico de comandos executados\n");
    printf("  !n                - Re-executa o comando numero n do historico\n");
    printf("  export VAR=valor  - Define ou atualiza uma variavel de ambiente\n");
    printf("  env               - Lista todas as variaveis de ambiente ativas\n");
    printf("  exit / quit       - Termina a shell\n");
    printf("\nFuncionalidades suportadas:\n");
    printf("  comando &         - Execucao em background\n");
    printf("  cmd > fich        - Redirecionamento de saida (>> para acrescentar)\n");
    printf("  cmd < fich        - Redirecionamento de entrada\n");
    printf("  cmd1 | cmd2       - Pipes entre comandos\n");
    printf("  $VAR              - Substituicao de variaveis de ambiente\n");
}

/*
 * Comando interno 'cd [dir]': muda a diretoria de trabalho da shell via chdir().
 * Suporta 'cd' (sem argumento), 'cd ~' e 'cd ~/subpasta'.
 */
void builtin_cd(char **args) {
    if (args[1] != NULL && args[2] != NULL) {
        fprintf(stderr, "cd: demasiados argumentos\n");
        return;
    }

    const char *dir = args[1];
    char path_buf[MAX_LINE];

    /* Sem argumento ou com '~': resolve a pasta HOME do utilizador */
    if (dir == NULL || strcmp(dir, "~") == 0 || strncmp(dir, "~/", 2) == 0) {
        const char *home = getenv("HOME");
        if (home == NULL) {
            home = getenv("USERPROFILE"); /* Fallback em ambiente Windows */
        }
        if (home == NULL) {
            fprintf(stderr, "cd: diretoria HOME nao encontrada\n");
            return;
        }

        if (dir != NULL && strncmp(dir, "~/", 2) == 0) {
            int written = snprintf(path_buf, sizeof(path_buf), "%s/%s", home, dir + 2);
            if (written < 0 || (size_t)written >= sizeof(path_buf)) {
                fprintf(stderr, "cd: caminho demasiado longo\n");
                return;
            }
            dir = path_buf;
        } else {
            dir = home;
        }
    }

    if (chdir(dir) != 0) {
        perror("cd");
    }
}

/*
 * Comando interno 'clear': envia codigos de escape ANSI para limpar o ecra
 * e o historico visivel do terminal sem criar nenhum processo externo.
 */
void builtin_clear(void) {
    printf("\033[H\033[2J\033[3J");
    fflush(stdout);
}

/*
 * Comando interno 'export VAR=valor': separa nome e valor pelo primeiro '='
 * e atualiza o ambiente do processo atual com setenv(..., overwrite=1).
 */
void builtin_export(char **args) {
    if (args[1] == NULL) {
        fprintf(stderr, "Uso: export VAR=valor\n");
        return;
    }

    for (int i = 1; args[i] != NULL; i++) {
        char *eq = strchr(args[i], '=');
        if (eq == NULL || eq == args[i]) {
            fprintf(stderr, "export: formato invalido '%s' (use VAR=valor)\n", args[i]);
            continue;
        }

        size_t name_len = (size_t)(eq - args[i]);
        char name[256];
        if (name_len >= sizeof(name)) {
            fprintf(stderr, "export: nome de variavel demasiado longo\n");
            continue;
        }

        memcpy(name, args[i], name_len);
        name[name_len] = '\0';

        if (!is_valid_var_name(name)) {
            fprintf(stderr, "export: identificador invalido '%s'\n", name);
            continue;
        }

        const char *value = eq + 1;

        if (setenv(name, value, 1) != 0) {
            perror("export");
        }
    }
}

/*
 * Comando interno 'env': imprime todas as variaveis de ambiente ativas.
 */
void builtin_env(void) {
    if (environ == NULL) {
        return;
    }
    for (char **env = environ; *env != NULL; env++) {
        printf("%s\n", *env);
    }
}

/*
 * Despachante central de built-ins: executa o comando correspondente a args[0].
 */
int handle_builtin(char **args) {
    if (args[0] == NULL) {
        return 1;
    }

    if (strcmp(args[0], "exit") == 0 || strcmp(args[0], "quit") == 0) {
        return -1; /* Sinaliza ao executor/main para encerrar a shell */
    }

    if (strcmp(args[0], "help") == 0) {
        builtin_help();
        return 1;
    }

    if (strcmp(args[0], "cd") == 0) {
        builtin_cd(args);
        return 1;
    }

    if (strcmp(args[0], "clear") == 0) {
        builtin_clear();
        return 1;
    }

    if (strcmp(args[0], "history") == 0) {
        history_print();
        return 1;
    }

    if (strcmp(args[0], "export") == 0) {
        builtin_export(args);
        return 1;
    }

    if (strcmp(args[0], "env") == 0) {
        builtin_env();
        return 1;
    }

    return 0; /* Nao e comando interno */
}
