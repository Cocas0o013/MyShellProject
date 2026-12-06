#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtins.h"
#include "history.h"

extern char **environ;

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

void builtin_cd(char **args) {
    const char *dir = args[1];

    // Se o utilizador escreveu apenas "cd" (ou "cd ~"), vai para a pasta HOME
    if (dir == NULL || strcmp(dir, "~") == 0) {
        dir = getenv("HOME");
        if (dir == NULL) {
            dir = getenv("USERPROFILE"); // Fallback caso corra em Windows
        }
        if (dir == NULL) {
            fprintf(stderr, "cd: diretoria HOME nao encontrada\n");
            return;
        }
    }

    if (chdir(dir) != 0) {
        perror("cd");
    }
}

void builtin_clear(void) {
    // Sequencia ANSI: move o cursor para o topo e limpa o ecra (sem criar processos)
    printf("\033[H\033[2J\033[3J");
    fflush(stdout);
}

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
        const char *value = eq + 1;

        if (setenv(name, value, 1) != 0) {
            perror("export");
        }
    }
}

void builtin_env(void) {
    if (environ == NULL) {
        return;
    }
    for (char **env = environ; *env != NULL; env++) {
        printf("%s\n", *env);
    }
}

int handle_builtin(char **args) {
    if (args[0] == NULL) {
        return 1;
    }

    if (strcmp(args[0], "exit") == 0 || strcmp(args[0], "quit") == 0) {
        return -1; // Sinaliza ao loop principal para terminar a shell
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

    return 0; // Nao e comando interno
}
