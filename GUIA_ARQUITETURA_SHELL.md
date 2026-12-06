# 🐚 Guia de Arquitetura e Correspondência com o Enunciado — MiniShell (AHSO)

Este documento descreve a arquitetura da **MiniShell** desenvolvida para o **Trabalho Prático 2 — Shell Interativo** (Arquitetura de Hardware e Sistemas Operativos, Ano Letivo 2026/2027, Universidade Politécnica de Santarém), mapeia cada requisito do enunciado ao código fonte e reúne decisões de implementação e soluções de dificuldades úteis para a **Secção 3 do Relatório em PDF**.

---

## 1. Visão Geral: Como funciona a nossa Shell?

A shell interativa corre num ciclo contínuo (**REPL**: *Read → Expand → Parse → Execute → Loop*) com proteção contra `SIGINT` (`Ctrl+C`):

```mermaid
flowchart TD
    S["Arranque: signal(SIGINT, SIG_IGN)\n(Ctrl+C nao fecha a propria shell)"] --> A
    A["1. Recolher processos background (waitpid WNOHANG)\ne mostrar Prompt (myshell:pasta> )"] --> B["2. Ler linha (fgets)\nValidar EOF (Ctrl+D) e limite MAX_LINE"]
    B --> C{"Comeca por !n?"}
    C -- "Sim" --> D["Validar !n e recuperar comando\ndo historico (history_get)"]
    C -- "Nao" --> E["Guardar comando efetivo no historico\n(history_add)"]
    D --> E
    E --> F["3. Expandir $VAR (expand_env_vars)\ne fazer Parse (parse_command: args, aspas, <, >, >>, |, &)"]
    F --> G{"1 comando interno\nsem redirecionamento nem &?"}
    G -- "Sim" --> H["4a. Executar no processo pai\n(builtins.c)"]
    G -- "Nao" --> I["4b. fork() + SIGINT(SIG_DFL em fg)\n+ pipe() + open()/dup2() + execvp() + waitpid()"]
    H --> A
    I --> A
```

---

## 2. Correspondência Completa com os Requisitos do Enunciado (PDF)

| Secção do Enunciado | Requisito | Estado | Ficheiro(s) e Função(ões) |
| :--- | :--- | :---: | :--- |
| **Descrição Geral** | Prompt interativa, leitura, parse, execução e loop até terminar | ✅ | `main.c` (`main`) |
| **Parte 1 (Obrigatória)** | Comandos externos do SO via `fork()`, `execvp()` e `waitpid()` | ✅ | `executor.c` (`execute_single`, `run_child_command`, `wait_for_child`) |
| **Parte 1 (Obrigatória)** | Mensagem de erro clara se o comando não existir (`ENOENT`) | ✅ | `executor.c` (`run_child_command`) |
| **Parte 1 — Built-in A** | `exit` ou `quit` (sem `fork`/`exec`) | ✅ | `builtins.c` (`handle_builtin`) |
| **Parte 1 — Built-in B** | `cd [directoria]` com `chdir()`, vai para `HOME` sem argumento | ✅ | `builtins.c` (`builtin_cd` — suporta também `~` e `~/subpasta`) |
| **Parte 1 — Built-in C** | `help` (ajuda sobre comandos disponíveis) | ✅ | `builtins.c` (`builtin_help`) |
| **Parte 1 — Built-in D** | `clear` (limpa o ecrã sem criar processos) | ✅ | `builtins.c` (`builtin_clear` via ANSI) |
| **Parte 2.1 (+2 val.)** | Comandos em Background (`&`) sem bloquear + recolha de *zombies* | ✅ | `parser.c` (`parse_command`), `executor.c` (`execute_single`, `execute_pipeline`, `reap_background_processes`) |
| **Parte 2.2 (+1.5 val.)** | Histórico de comandos (`MAX_HISTORY = 100`), `history` e `!n` | ✅ | `history.c` (`history_add`, `history_print`, `history_get`, `history_count`), `main.c` |
| **Parte 2.3 (+2 val.)** | Redirecionamento de I/O (`>`, `>>`, `<`) com `open()` e `dup2()` | ✅ | `parser.c` (`parse_command`), `executor.c` (`apply_redirections`) |
| **Parte 2.4 (+2.5 val.)** | Pipes (`cmd1 \| cmd2 \| ...`) com `pipe()` e `dup2()` | ✅ | `parser.c` (`parse_command`), `executor.c` (`execute_pipeline`) |
| **Parte 2.5 (+1 val.)** | Variáveis de ambiente (`export VAR=valor`, `$VAR`, `env`) | ✅ | `builtins.c` (`builtin_export`, `builtin_env`), `parser.c` (`expand_env_vars`) |
| **Parte 3 (Estrutura)** | Divisão modular (`main`, `parser`, `executor`, `builtins`, `history`) | ✅ | Todos os 5 pares de módulos + `Makefile` |
| **Objetivos (Item 7)** | Tratamento de erros em programação de sistemas | ✅ | Validação de sintaxe, aspas, `MAX_LINE`, `perror()`, `EINTR`, nomes de variáveis, `SIGINT` |

---

## 3. Estrutura de Ficheiros (Parte 3 do Enunciado)

```text
MyShellProject-HOGO/
├── Makefile                      # Compilação modular com gcc -Wall -Wextra -g -std=gnu11
├── .gitignore                    # Ignora ficheiros objeto (*.o) e executáveis
├── main.c                        # Loop REPL, SIGINT, prompt (getcwd), validação MAX_LINE e !n
├── parser.h / parser.c           # Expansão de $VAR, tokenizador com aspas e parse (&, |, <, >, >>)
├── history.h / history.c         # Histórico FIFO dos últimos 100 comandos (history e !n)
├── builtins.h / builtins.c       # Comandos internos: cd, exit, quit, help, clear, history, export, env
├── executor.h / executor.c       # Execução via fork(), execvp(), waitpid(), open(), dup2(), pipe()
├── GUIA_ARQUITETURA_SHELL.md     # Arquitetura, mapa de requisitos e decisões de design
├── GUIA_CODIGO_DOS_FICHEIROS.md  # Explicação detalhada módulo a módulo e função a função
├── GUIA_C_MODULAR_E_MAKEFILE.md  # Explicação de .c/.h, Makefile e compilação em Linux/Windows (MSYS2)
├── GUIA_TESTES.md                # Plano de testes completo (casos normais e de erro)
└── TodoOnMyShellProject.md       # Checklist de progresso do trabalho e entrega final
```

---

## 4. Resumo dos Contratos (`.h`)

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
   int history_count(void);
   ```
3. **`builtins.h`**:
   ```c
   int is_builtin(const char *cmd);
   int handle_builtin(char **args);
   void builtin_help(void);
   void builtin_cd(char **args);
   void builtin_clear(void);
   void builtin_export(char **args);
   void builtin_env(void);
   ```
4. **`executor.h`**:
   ```c
   void reap_background_processes(void);
   int execute_builtin(char **args);
   int execute_command(const CommandLine *cmdline);
   ```

---

## 5. Decisões de Implementação (para a Secção 3 do Relatório)

1. **Porque correm certos comandos sem `fork()` (*Built-ins*)?**
   - **`cd`**: A diretoria de trabalho é propriedade de cada processo. Se usássemos `fork()`, só o filho mudava de pasta e a shell (pai) permanecia na anterior.
   - **`exit` / `quit`**: Encerrar um processo filho não termina o processo pai da shell.
   - **`export`**: Variáveis definidas com `setenv()` num filho desaparecem quando o filho termina; têm de ser alteradas no processo pai para passarem aos comandos seguintes.
   - **`history`**: O vetor de histórico (`history_entries`) vive na memória do processo da shell.
   - **`clear`**: Implementado com sequências de escape ANSI (`\033[H\033[2J\033[3J`) para evitar lançar um processo externo.
   - *Nota*: Quando um built-in é usado num pipe ou redirecionamento (ex: `env | grep PATH` ou `history > hist.txt`), corre num processo filho para não alterar o `stdout` da shell.
2. **`_exit()` em vez de `exit()` nos processos filho:**
   - Após `fork()`, o filho herda os buffers de `stdio` (`stdout`) do pai. Usar `_exit()` evita que um filho que falhe no `execvp()` faça *flush* duplicado desses buffers.
3. **Fecho rigoroso dos descritores de `pipe()`:**
   - Em `execute_pipeline()`, o pai fecha a ponta de escrita (`pipefd[1]`) e o filho fecha a ponta de leitura não usada (`pipefd[0]`). Caso contrário, o comando seguinte nunca receberia `EOF` e ficaria bloqueado em *deadlock*.
4. **Gestão de sinais (`SIGINT` / `Ctrl+C`) e `EINTR`:**
   - A shell chama `signal(SIGINT, SIG_IGN)` para não fechar quando o utilizador interrompe um programa. Cada filho em *foreground* repõe `signal(SIGINT, SIG_DFL)`, enquanto processos em *background* mantêm `SIG_IGN`. Além disso, `wait_for_child()` repete `waitpid()` caso seja interrompido por `EINTR`.
5. **Memória estática em `CommandLine` (`raw_buf`):**
   - Os tokens extraídos pelo parser ficam guardados em `cmdline->raw_buf`, eliminando a necessidade de `malloc()`/`free()` por comando e prevenindo fugas de memória (*memory leaks*).
6. **Prevenção de recursão infinita no `!n`:**
   - Ao executar `!n`, o comando é substituído pelo texto original recuperado do histórico **antes** de chamar `history_add()`, garantindo que `"!n"` nunca é guardado como entrada literal.

---

## 6. Dificuldades Encontradas e Soluções (para a Secção 3 do Relatório)

| Dificuldade | Causa Técnica | Solução Aplicada |
| :--- | :--- | :--- |
| **Compilação no Windows com MinGW64 falhava (`sys/wait.h` e `setenv` inexistentes)** | MinGW64/UCRT64 usa a API nativa Win32, que não inclui chamadas POSIX (`fork`, `waitpid`, `pipe`, `setenv`). | Compilação no subsistema POSIX **MSYS2 MSYS** (`C:\msys64\usr\bin`, com `gcc` e `make` via `pacman -S gcc make`), mantendo o código 100% POSIX para avaliação em Linux. |
| **Erro `msys-2.0.dll não foi encontrado` ao abrir `MyShellProject.exe` por duplo clique** | O executável compilado com MSYS2 liga dinamicamente à biblioteca POSIX `msys-2.0.dll`, localizada em `C:\msys64\usr\bin`. | Adição de `C:\msys64\usr\bin` ao `PATH` de utilizador no Windows — resolve a DLL e disponibiliza imediatamente `ls`, `cat`, `grep`, `wc`, `ps` e `sleep` dentro da shell. |
| **Processos *zombie* em comandos com `&`** | Filhos em *background* que terminam ficam na tabela de processos até o pai recolher o seu estado de saída. | Chamada a `reap_background_processes()` com `waitpid(-1, &status, WNOHANG)` no início de cada iteração do loop principal. |
| **`Ctrl+C` encerrava a MiniShell em vez do comando filho** | O sinal `SIGINT` é entregue a todo o grupo de processos em *foreground*, incluindo a própria shell. | Ignorar `SIGINT` na shell (`SIG_IGN`) e restaurar o comportamento padrão (`SIG_DFL`) nos filhos em *foreground*. |
| **Aspas simples dentro de aspas duplas bloqueavam `$VAR`** | Um parser que só rastreie `'` trata o apóstrofo em `"It's $USER"` como abertura de aspas simples. | Rastreamento simultâneo de `in_single_quote` e `in_double_quote` em `expand_env_vars()`, reproduzindo o comportamento do `bash`. |

---

## 7. Boas Práticas de Git para o Grupo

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
