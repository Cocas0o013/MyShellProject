/*
 * ============================================================================
 * executor.c — Gestao de Processos, Redirecionamentos e Pipes (POSIX)
 * ============================================================================
 * Implementa o nucleo de Sistemas Operativos da MiniShell usando chamadas
 * de sistema POSIX:
 *   - fork()    : cria processos filho para comandos externos e pipelines.
 *   - execvp()  : substitui a imagem do filho pelo programa pedido (via PATH).
 *   - waitpid() : sincroniza o pai com filhos em foreground e recolhe zombies
 *                 em background atraves da flag WNOHANG.
 *   - open()    : abre/cria ficheiros para redirecionamentos '<', '>' e '>>'.
 *   - dup2()    : redireciona STDIN_FILENO (0) e STDOUT_FILENO (1).
 *   - pipe()    : cria canais de comunicacao entre comandos encadeados por '|'.
 * ============================================================================
 */

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "executor.h"
#include "builtins.h"

/*
 * Espera pelo fim de um processo especifico, repetindo automaticamente caso
 * waitpid() seja interrompida por um sinal (errno == EINTR).
 */
static void wait_for_child(pid_t pid) {
    while (waitpid(pid, NULL, 0) < 0) {
        if (errno != EINTR) {
            perror("waitpid");
            break;
        }
    }
}

/*
 * Verifica sem bloquear (WNOHANG) se algum filho lancado em background ja
 * terminou. Liberta a entrada do processo na tabela do kernel (evita zombies)
 * e informa o utilizador.
 */
void reap_background_processes(void) {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        printf("[bg] Processo %d terminado\n", (int)pid);
    }
}

/*
 * Encaminha a execucao de um comando interno para o modulo builtins.c.
 */
int execute_builtin(char **args) {
    return handle_builtin(args);
}

/*
 * Aplica os redirecionamentos '<', '>' e '>>' no processo filho recorrendo
 * a open() e dup2(). Como corre apenas no filho, nunca altera o stdin/stdout
 * da propria shell (processo pai).
 *
 * Devolve 0 em caso de sucesso, ou -1 se ocorrer erro ao abrir/duplicar.
 */
static int apply_redirections(const Command *cmd) {
    if (cmd->input_file != NULL) {
        int fd_in = open(cmd->input_file, O_RDONLY);
        if (fd_in < 0) {
            perror(cmd->input_file);
            return -1;
        }
        /* Substitui a entrada padrao (fd 0) pelo ficheiro aberto */
        if (dup2(fd_in, STDIN_FILENO) < 0) {
            perror("dup2 (entrada)");
            close(fd_in);
            return -1;
        }
        close(fd_in);
    }

    if (cmd->output_file != NULL) {
        /* '>' trunca o ficheiro (O_TRUNC); '>>' acrescenta no fim (O_APPEND) */
        int flags = O_WRONLY | O_CREAT | (cmd->append_output ? O_APPEND : O_TRUNC);
        int fd_out = open(cmd->output_file, flags, 0644);
        if (fd_out < 0) {
            perror(cmd->output_file);
            return -1;
        }
        /* Substitui a saida padrao (fd 1) pelo ficheiro aberto */
        if (dup2(fd_out, STDOUT_FILENO) < 0) {
            perror("dup2 (saida)");
            close(fd_out);
            return -1;
        }
        close(fd_out);
    }

    return 0;
}

/*
 * Codigo executado exclusivamente dentro do processo filho (pid == 0).
 * Usa _exit() em vez de exit() para nao descarregar (flush) duas vezes os
 * buffers de stdio herdados do processo pai.
 */
static void run_child_command(const Command *cmd, int background) {
    /*
     * Em foreground, restaura o comportamento normal do Ctrl+C (SIG_DFL) para
     * permitir interromper o programa em execucao. Em background mantem SIG_IGN.
     */
    if (!background) {
        signal(SIGINT, SIG_DFL);
    }

    if (apply_redirections(cmd) != 0) {
        _exit(EXIT_FAILURE);
    }

    /* Permite usar built-ins em pipes ou redirecionamentos (ex: env | grep PATH) */
    if (is_builtin(cmd->args[0])) {
        execute_builtin((char **)cmd->args);
        fflush(stdout);
        _exit(EXIT_SUCCESS);
    }

    /* Procura o executavel no PATH do sistema e substitui o processo filho */
    execvp(cmd->args[0], (char *const *)cmd->args);

    /* So chega aqui se execvp() falhar */
    if (errno == ENOENT) {
        fprintf(stderr, "myshell: comando nao encontrado: %s\n", cmd->args[0]);
    } else {
        perror(cmd->args[0]);
    }
    _exit(127);
}

/*
 * Executa um unico comando (sem pipes).
 * Comandos internos sem redirecionamento nem '&' correm diretamente no processo
 * pai para que alteracoes como 'cd', 'export' e 'exit' afetem a propria shell.
 */
static int execute_single(const Command *cmd, int background) {
    if (cmd->args[0] == NULL) {
        return 1;
    }

    if (is_builtin(cmd->args[0]) &&
        cmd->input_file == NULL &&
        cmd->output_file == NULL &&
        !background) {
        int status = execute_builtin((char **)cmd->args);
        return (status == -1) ? 0 : 1;
    }

    /* Descarrega stdout antes de fork() para evitar output duplicado ou fora de ordem */
    fflush(stdout);

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        /* Processo filho: nunca regressa desta funcao */
        run_child_command(cmd, background);
    }

    /* Processo pai: espera pelo filho (foreground) ou volta ja a prompt (&) */
    if (background) {
        printf("[bg] Processo iniciado com PID %d\n", (int)pid);
    } else {
        wait_for_child(pid);
    }

    return 1;
}

/*
 * Executa uma cadeia de 2 ou mais comandos ligados por pipes (ex: cmd1 | cmd2 | cmd3).
 *
 * Para cada comando i:
 *   - Se i > 0, o seu stdin vem da ponta de leitura do pipe anterior (prev_fd).
 *   - Se i < n - 1, cria um novo pipe e liga o seu stdout a pipefd[1].
 *   - Todos os descritores de pipe nao usados sao fechados de imediato para
 *     garantir que os processos leitores recebem EOF e nao entram em deadlock.
 */
static int execute_pipeline(const CommandLine *cmdline) {
    int n = cmdline->num_commands;
    pid_t pids[MAX_CMDS];
    int spawned = 0;
    int prev_fd = -1;

    /* Descarrega stdout antes de criar processos filho do pipeline */
    fflush(stdout);

    for (int i = 0; i < n; i++) {
        int pipefd[2] = { -1, -1 };

        /* Cria um pipe entre o comando i e o comando i + 1 */
        if (i < n - 1) {
            if (pipe(pipefd) < 0) {
                perror("pipe");
                if (prev_fd != -1) {
                    close(prev_fd);
                }
                if (!cmdline->background) {
                    for (int j = 0; j < spawned; j++) {
                        wait_for_child(pids[j]);
                    }
                }
                return 1;
            }
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            if (prev_fd != -1) {
                close(prev_fd);
            }
            if (pipefd[0] != -1) {
                close(pipefd[0]);
                close(pipefd[1]);
            }
            if (!cmdline->background) {
                for (int j = 0; j < spawned; j++) {
                    wait_for_child(pids[j]);
                }
            }
            return 1;
        }

        if (pid == 0) {
            /* Processo filho i: liga a entrada ao pipe anterior (se existir) */
            if (prev_fd != -1) {
                if (dup2(prev_fd, STDIN_FILENO) < 0) {
                    perror("dup2 (pipe stdin)");
                    _exit(EXIT_FAILURE);
                }
                close(prev_fd);
            }

            /* Liga a saida ao pipe seguinte (se nao for o ultimo comando) */
            if (i < n - 1) {
                close(pipefd[0]); /* Filho atual nao le do proprio pipe de saida */
                if (dup2(pipefd[1], STDOUT_FILENO) < 0) {
                    perror("dup2 (pipe stdout)");
                    _exit(EXIT_FAILURE);
                }
                close(pipefd[1]);
            }

            run_child_command(&cmdline->commands[i], cmdline->background);
        }

        /* Processo pai: guarda PID e fecha descritores que ja nao precisa */
        pids[spawned++] = pid;
        if (prev_fd != -1) {
            close(prev_fd);
        }
        if (i < n - 1) {
            close(pipefd[1]); /* Pai nao escreve no pipe: fecha ponta de escrita */
            prev_fd = pipefd[0]; /* Guarda ponta de leitura para o comando seguinte */
        } else {
            prev_fd = -1;
        }
    }

    if (cmdline->background) {
        printf("[bg] Pipeline iniciado (ultimo PID %d)\n", (int)pids[spawned - 1]);
    } else {
        for (int i = 0; i < spawned; i++) {
            wait_for_child(pids[i]);
        }
    }

    return 1;
}

/*
 * Ponto de entrada unico do executor: escolhe entre execucao simples ou pipeline.
 */
int execute_command(const CommandLine *cmdline) {
    if (cmdline == NULL || cmdline->num_commands <= 0) {
        return 1;
    }

    if (cmdline->num_commands == 1) {
        return execute_single(&cmdline->commands[0], cmdline->background);
    }

    return execute_pipeline(cmdline);
}
