# 🐚 Guia de Arquitetura e Divisão do Trabalho — MiniShell (AHSO)

Este documento explica a arquitetura completa da nossa **MiniShell**, todos os módulos que seguem a Parte 3 do enunciado e como o grupo pode testar e preparar o relatório.

---

## 1. Visão Geral: Como funciona a nossa Shell?

A shell interativa funciona num ciclo contínuo (**REPL**: *Read → Expand → Parse → Execute → Loop*):

```mermaid
flowchart TD
    A["1. Recolher processos background (waitpid WNOHANG)\ne mostrar Prompt (myshell:pasta> )"] --> B["2. Ler linha do utilizador (fgets)"]
    B --> C{"Começa por !n?"}
    C -- "Sim" --> D["Recuperar comando n do histórico\n(history.c)"]
    C -- "Não" --> E["Guardar no histórico\n(history.c)"]
    D --> E
    E --> F["3. Expandir $VAR e fazer Parse\n(parser.c: args, <, >, |, &)"]
    F --> G{"1 comando interno\nsem redirecionamento/background?"}
    G -- "Sim" --> H["4a. Executar diretamente no processo atual\n(builtins.c)"]
    G -- "Não" --> I["4b. fork() + pipe() + open()/dup2() + execvp()\n(executor.c)"]
    H --> A
    I --> A
```

---

## 2. Estrutura de Ficheiros (Parte 3 do Enunciado)

```text
MyShellProject/
├── Makefile          # Receita para compilar tudo com "make"
├── .gitignore        # Ignora ficheiros compilados (*.o, MyShellProject)
├── main.c            # Loop principal, prompt com getcwd() e suporte a !n
├── parser.h / .c     # Expansão de $VAR e parse de args, &, |, <, >, >>
├── history.h / .c    # Histórico dos últimos 100 comandos (history e !n)
├── builtins.h / .c   # Comandos internos: cd, exit, quit, help, clear, history, export, env
└── executor.h / .c   # Execução via fork(), execvp(), waitpid(), open(), dup2(), pipe()
```

---

## 3. Resumo dos Contratos (`.h`)

1. **`parser.h`**:
   ```c
   void expand_env_vars(const char *input, char *output, size_t max_len);
   int parse_command(const char *line, CommandLine *cmdline);
   ```
2. **`history.h`**:
   ```c
   void history_add(const char *line);
   void history_print(void);
   const char *history_get(int index);
   ```
3. **`builtins.h`**:
   ```c
   int is_builtin(const char *cmd);
   int handle_builtin(char **args);
   ```
4. **`executor.h`**:
   ```c
   void reap_background_processes(void);
   int execute_builtin(char **args);
   int execute_command(const CommandLine *cmdline);
   ```

---

## 4. Porque é que alguns comandos são internos (*Built-ins*)?

- **`cd`**: Se usássemos `fork()`, apenas o processo **filho** mudaria de diretoria e terminaria logo de seguida, deixando a shell (**pai**) na pasta original.
- **`exit` / `quit`**: Um filho a fazer `exit()` nunca fecharia o processo pai (a shell).
- **`export`**: As variáveis de ambiente criadas num processo filho morrem quando o filho termina; têm de ser definidas com `setenv()` no processo pai para ficarem visíveis nos comandos seguintes.
- **`history`**: O array de histórico reside na memória da própria shell.

---

## 5. Boas Práticas de Git para o Grupo

1. **Antes de começar a mexer:** Corre sempre `git pull`.
2. **Testar em ambiente POSIX (Linux / WSL / MSYS2 MSYS / GitHub Codespaces):**
   ```bash
   make clean && make
   ./MyShellProject
   ```
3. **Guardar e partilhar alterações:**
   ```bash
   git add .
   git commit -m "Descricao clara do que foi alterado"
   git push
   ```
   *(O ficheiro `.gitignore` já evita o envio de ficheiros `.o` e executáveis).*
