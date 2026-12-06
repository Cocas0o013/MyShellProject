#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "executor.h"
#include "builtins.h"

void reap_background_processes(void) {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        printf("[bg] Processo %d terminado\n", (int)pid);
    }
}

int execute_builtin(char **args) {
    return handle_builtin(args);
}

// Aplica redirecionamentos '<', '>' e '>>' no processo filho usando open() e dup2()
static int apply_redirections(const Command *cmd) {
    if (cmd->input_file != NULL) {
        int fd_in = open(cmd->input_file, O_RDONLY);
        if (fd_in < 0) {
            perror(cmd->input_file);
            return -1;
        }
        if (dup2(fd_in, STDIN_FILENO) < 0) {
            perror("dup2 (entrada)");
            close(fd_in);
            return -1;
        }
        close(fd_in);
    }

    if (cmd->output_file != NULL) {
        int flags = O_WRONLY | O_CREAT | (cmd->append_output ? O_APPEND : O_TRUNC);
        int fd_out = open(cmd->output_file, flags, 0644);
        if (fd_out < 0) {
            perror(cmd->output_file);
            return -1;
        }
        if (dup2(fd_out, STDOUT_FILENO) < 0) {
            perror("dup2 (saida)");
            close(fd_out);
            return -1;
        }
        close(fd_out);
    }

    return 0;
}

// Executa um comando dentro do processo filho (built-in redirecionado/em pipe ou execvp)
static void run_child_command(const Command *cmd) {
    if (apply_redirections(cmd) != 0) {
        _exit(EXIT_FAILURE);
    }

    if (is_builtin(cmd->args[0])) {
        execute_builtin((char **)cmd->args);
        fflush(stdout);
        _exit(EXIT_SUCCESS);
    }

    execvp(cmd->args[0], (char *const *)cmd->args);

    // So chega aqui se execvp() falhar
    if (errno == ENOENT) {
        fprintf(stderr, "myshell: comando nao encontrado: %s\n", cmd->args[0]);
    } else {
        perror(cmd->args[0]);
    }
    _exit(127);
}

// Executa um unico comando (sem pipes)
static int execute_single(const Command *cmd, int background) {
    if (cmd->args[0] == NULL) {
        return 1;
    }

    // Se for comando interno sem redirecionamento nem background, corre diretamente na shell
    if (is_builtin(cmd->args[0]) &&
        cmd->input_file == NULL &&
        cmd->output_file == NULL &&
        !background) {
        int status = execute_builtin((char **)cmd->args);
        return (status == -1) ? 0 : 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        // Processo filho
        run_child_command(cmd);
    }

    // Processo pai
    if (background) {
        printf("[bg] Processo iniciado com PID %d\n", (int)pid);
    } else {
        if (waitpid(pid, NULL, 0) < 0 && errno != EINTR) {
            perror("waitpid");
        }
    }

    return 1;
}

// Executa uma sequencia de comandos ligados por pipes (ex: cmd1 | cmd2 | cmd3)
static int execute_pipeline(const CommandLine *cmdline) {
    int n = cmdline->num_commands;
    pid_t pids[MAX_CMDS];
    int prev_fd = -1;

    for (int i = 0; i < n; i++) {
        int pipefd[2] = { -1, -1 };

        // Cria um pipe entre o comando i e o comando i+1
        if (i < n - 1) {
            if (pipe(pipefd) < 0) {
                perror("pipe");
                if (prev_fd != -1) {
                    close(prev_fd);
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
            return 1;
        }

        if (pid == 0) {
            // Processo filho i: liga a entrada ao pipe anterior (se existir)
            if (prev_fd != -1) {
                if (dup2(prev_fd, STDIN_FILENO) < 0) {
                    perror("dup2 (pipe stdin)");
                    _exit(EXIT_FAILURE);
                }
                close(prev_fd);
            }

            // Liga a saida ao pipe seguinte (se nao for o ultimo comando)
            if (i < n - 1) {
                close(pipefd[0]);
                if (dup2(pipefd[1], STDOUT_FILENO) < 0) {
                    perror("dup2 (pipe stdout)");
                    _exit(EXIT_FAILURE);
                }
                close(pipefd[1]);
            }

            run_child_command(&cmdline->commands[i]);
        }

        // Processo pai: guarda PID e fecha descritores que ja nao precisa
        pids[i] = pid;
        if (prev_fd != -1) {
            close(prev_fd);
        }
        if (i < n - 1) {
            close(pipefd[1]);
            prev_fd = pipefd[0];
        } else {
            prev_fd = -1;
        }
    }

    if (cmdline->background) {
        printf("[bg] Pipeline iniciado (ultimo PID %d)\n", (int)pids[n - 1]);
    } else {
        for (int i = 0; i < n; i++) {
            waitpid(pids[i], NULL, 0);
        }
    }

    return 1;
}

int execute_command(const CommandLine *cmdline) {
    if (cmdline == NULL || cmdline->num_commands <= 0) {
        return 1;
    }

    if (cmdline->num_commands == 1) {
        return execute_single(&cmdline->commands[0], cmdline->background);
    }

    return execute_pipeline(cmdline);
}
