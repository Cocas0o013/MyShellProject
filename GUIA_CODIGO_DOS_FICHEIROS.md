# 📖 Guia Explicativo dos Ficheiros e do Código Atual

Este documento explica, **módulo a módulo e função a função**, todos os ficheiros que existem atualmente no nosso projeto **MiniShell (AHSO)**, como comunicam entre si, que validações de erro aplicam e como cada funcionalidade obrigatória e opcional foi implementada.

---

## 🔗 Fluxo Completo de Execução

Quando o utilizador escreve um comando, ele atravessa todos os módulos nesta ordem:

```mermaid
sequenceDiagram
    participant M as main.c
    participant H as history.c
    participant P as parser.c
    participant E as executor.c
    participant B as builtins.c

    Note over M: No arranque: signal(SIGINT, SIG_IGN)
    M->>E: reap_background_processes() (waitpid WNOHANG)
    M->>M: Mostra "myshell:<pasta>> " e le linha (fgets)
    Note over M: Valida EOF (Ctrl+D) e limite MAX_LINE
    opt Comeca por !n
        M->>H: history_get(n)
        H-->>M: Devolve comando antigo (ou NULL)
    end
    M->>H: history_add(line)
    M->>P: expand_env_vars(line, expanded, sizeof(expanded))
    M->>P: parse_command(expanded, &cmdline)
    P-->>M: Preenche CommandLine (args, <, >, >>, |, &) ou -1 (erro sintaxe)
    M->>E: execute_command(&cmdline)
    alt 1 comando interno sem redirecionamento nem &
        E->>B: execute_builtin(args) -> handle_builtin(args)
        B-->>E: 1 (executado) ou -1 (sair)
    else Comando externo, redirecionamento, background ou pipes
        E->>E: fork() + SIGINT(fg) + pipe() + open()/dup2() + execvp() + waitpid()
    end
    E-->>M: 1 (continuar loop) ou 0 (terminar shell)
```

---

## 1. `main.c` — O Loop Principal (REPL)

O `main.c` coordena todo o ciclo da shell e delega cada responsabilidade ao módulo adequado.

### Funções auxiliares (`static`)
- **`skip_leading_spaces(const char *s)`**: Avança espaços (`' '`) e tabs (`'\t'`) iniciais para ignorar linhas vazias e reconhecer `!n` mesmo com espaços antes.
- **`discard_rest_of_line(void)`**: Consome os caracteres restantes em `stdin` até `'\n'` ou `EOF` quando o utilizador introduz uma linha superior a `MAX_LINE - 1` (1023 caracteres), impedindo que o excesso seja executado como segundo comando.

### Fluxo da função `main(void)`
0. **Proteção de sinal (`signal(SIGINT, SIG_IGN)`):** A própria shell ignora `Ctrl+C`, para que `Ctrl+C` interrompa apenas processos filho em *foreground*.
1. **Recolha de processos em *background* (`reap_background_processes()`):** Antes de cada prompt, verifica sem bloquear (`WNOHANG`) se algum processo lançado com `&` já terminou, libertando processos *zombie*.
2. **Prompt com a diretoria atual (`getcwd()`):** Mostra `myshell:<caminho_atual>> ` (ou `myshell> ` em fallback) e chama `fflush(stdout)` para garantir apresentação imediata.
3. **Leitura e validação da linha (`fgets()`):**
   - Se devolver `NULL` (**`Ctrl+D`** / `EOF`), imprime `\n` e encerra o loop limpamente.
   - Se a linha exceder `MAX_LINE - 1`, chama `discard_rest_of_line()`, imprime `myshell: linha demasiado longa (maximo 1023 caracteres)` e volta à prompt.
   - Remove `\r` e `\n` finais com `strcspn()` e ignora linhas vazias.
4. **Re-execução do histórico (`!n`):**
   - Exige um dígito imediatamente após `!` (`isdigit`), rejeitando formatos inválidos como `!`, `!abc`, `!+1`, `!-1` ou `! 1`.
   - Converte `n` com `strtol()` e garante que não existe lixo após o número (aceita apenas espaços no fim, rejeitando `!1 extra`).
   - Procura o comando com `history_get(n)`, imprime-o no ecrã e substitui `line` pelo comando original antes de registar e executar.
5. **Registo no histórico (`history_add()`):** Guarda o comando efetivo (nunca o texto literal `!n`).
6. **Expansão de variáveis (`expand_env_vars()`):** Expande `$VAR` para o buffer `expanded` (`MAX_LINE * 2`).
7. **Parse e Execução:** Chama `parse_command(expanded, &cmdline)` e, se válido (`num_cmds > 0`), entrega `cmdline` a `execute_command(&cmdline)`.

---

## 2. `parser.h` e `parser.c` — Variáveis `$VAR` e Analisador Sintático

### Constantes e Estruturas (`parser.h`)
- **Constantes:** `MAX_LINE = 1024`, `MAX_ARGS = 64` (63 argumentos + `NULL` final), `MAX_CMDS = 16` (até 16 comandos ligados por pipes).
- **`Command`**: Representa um único comando:
  - `char *args[MAX_ARGS]`: Argumentos terminados em `NULL` (formato exigido por `execvp()`).
  - `char *input_file`: Caminho após `<` (ou `NULL`).
  - `char *output_file`: Caminho após `>` ou `>>` (ou `NULL`).
  - `int append_output`: `1` se `>>` (acrescentar), `0` se `>` (sobrescrever).
- **`CommandLine`**: Representa a linha inteira:
  - `Command commands[MAX_CMDS]`: Comandos do pipeline.
  - `int num_commands`: Quantidade de comandos (`1` se não houver pipes).
  - `int background`: `1` se terminar com `&`, `0` caso contrário.
  - `char raw_buf[MAX_LINE * 4]`: Buffer estático interno que armazena o texto de todos os tokens sem precisar de `malloc`/`free`.

### Funções (`parser.c`)
- **`expand_env_vars(const char *input, char *output, size_t max_len)`**:
  - Rastreia simultaneamente `in_single_quote` e `in_double_quote`.
  - Dentro de `'...'`, `$VAR` **não** é expandido (fica literal, tal como no `bash`).
  - Fora de aspas simples (incluindo dentro de `"..."`, mesmo com apóstrofos como `"It's $USER"`), substitui `$VAR` (nome iniciado por letra ou `_`, seguido de alfanuméricos ou `_`) pelo valor de `getenv(var_name)` — ou string vazia se não existir.
- **`next_token(...)`** (`static`):
  - Salta espaços/tabs e devolve o próximo token copiado para `raw_buf`.
  - Isola automaticamente operadores (`|`, `<`, `>`, `>>`, `&`) mesmo colados a palavras (ex: `ls|grep .c>out.txt`).
  - Suporta argumentos com espaços entre `"..."` ou `'...'` e sinaliza `*unclosed_quote = 1` se uma aspa não for fechada.
- **`parse_command(const char *line, CommandLine *cmdline)`**:
  - Preenche `CommandLine` e valida os seguintes erros de sintaxe (devolvendo `-1` com mensagem clara em `stderr`):
    - Aspas não fechadas (`echo "ola`);
    - Pipe sem comando anterior (`| ls`) ou sem comando seguinte (`ls |`);
    - Excesso de pipes (`> MAX_CMDS`) ou de argumentos (`> MAX_ARGS - 1`);
    - Falta de ficheiro após `<`, `>` ou `>>` (ex: `ls >` ou `ls > | cat`);
    - `&` fora do final da linha (ex: `sleep 2 & echo fim`) ou isolado (`&`).

---

## 3. `history.h` e `history.c` — Histórico de Comandos

Gere um vetor privado (`static char history_entries[MAX_HISTORY][MAX_LINE]`) com os últimos **`MAX_HISTORY` (100)** comandos executados:

- **`history_add(const char *line)`**: Ignora `NULL` ou linhas vazias. Quando atinge 100 entradas, desloca os registos `[1..99]` para `[0..98]` (política FIFO) e grava o novo comando no fim.
- **`history_print(void)`**: Imprime `(historico vazio)` se não houver registos, ou lista todas as entradas numeradas a partir de `1` (`%4d  %s`).
- **`history_get(int index)`**: Devolve o ponteiro para o comando na posição `index` (base 1, logo `history_entries[index - 1]`), ou `NULL` se estiver fora dos limites.
- **`history_count(void)`**: Devolve o número total de comandos atualmente guardados no histórico.

---

## 4. `builtins.h` e `builtins.c` — Comandos Internos (Sem `fork`/`exec`)

Estes comandos correm diretamente no processo da própria shell (quando não estão em pipes/redirecionamentos/`&`):

| Comando | Função em `builtins.c` | Implementação e Validações |
| :--- | :--- | :--- |
| `exit` / `quit` | `handle_builtin()` | Devolve `-1`, fazendo `execute_command()` devolver `0` e terminar o loop do `main.c`. |
| `cd [dir]` | `builtin_cd()` | Usa `chdir(dir)` (`<unistd.h>`). Sem argumento, com `~` ou com `~/subpasta`, resolve `HOME` (com fallback `USERPROFILE`). Rejeita argumentos a mais (`cd: demasiados argumentos`) e mostra erros do sistema com `perror("cd")`. |
| `help` | `builtin_help()` | Lista todos os comandos internos e operadores suportados. |
| `clear` | `builtin_clear()` | Limpa o ecrã e o scrollback com sequências ANSI (`\033[H\033[2J\033[3J`) sem criar processos. |
| `history` | `history_print()` | Lista os últimos comandos executados numerados a partir de 1. |
| `export VAR=val` | `builtin_export()` | Aceita um ou mais pares `VAR=valor`, valida o identificador com `is_valid_var_name()` (letra/`_` inicial + alfanuméricos/`_`) e aplica `setenv(name, value, 1)`. |
| `env` | `builtin_env()` | Percorre `extern char **environ` e imprime todas as variáveis de ambiente ativas. |

- **`is_valid_var_name(const char *name)`** (`static`): Garante que `export` só aceita identificadores POSIX válidos (rejeitando p. ex. `export 123=abc` ou `export A-B=1`).
- **`is_builtin(const char *cmd)`**: Permite ao `executor.c` identificar built-ins tanto no processo pai como dentro de pipelines/redirecionamentos (ex: `env | grep PATH`, `history > hist.txt`).

---

## 5. `executor.h` e `executor.c` — Processos, Redirecionamentos e Pipes

Concentra todas as chamadas de sistema POSIX de gestão de processos e I/O:

- **`wait_for_child(pid_t pid)`** (`static`): Espera pelo filho `pid` num ciclo `while (waitpid(pid, NULL, 0) < 0)`, repetindo automaticamente se for interrompido por um sinal (`errno == EINTR`) e reportando outros erros com `perror("waitpid")`.
- **`reap_background_processes(void)`**: Chama `waitpid(-1, &status, WNOHANG)` em ciclo sem bloquear, recolhendo filhos em *background* terminados (evitando *zombies*) e imprimindo `[bg] Processo <PID> terminado`.
- **`execute_builtin(char **args)`**: Encaminha a chamada para `handle_builtin(args)`.
- **`apply_redirections(const Command *cmd)`** (`static`):
  - **`< fich`**: `open(fich, O_RDONLY)` + `dup2(fd_in, STDIN_FILENO)` + `close(fd_in)`.
  - **`> fich` / `>> fich`**: `open(fich, O_WRONLY | O_CREAT | (O_APPEND ou O_TRUNC), 0644)` + `dup2(fd_out, STDOUT_FILENO)` + `close(fd_out)`.
- **`run_child_command(const Command *cmd, int background)`** (`static`):
  - Se `!background`, restaura `signal(SIGINT, SIG_DFL)` para permitir parar o programa com `Ctrl+C`.
  - Aplica redirecionamentos com `apply_redirections()`.
  - Se o comando for interno (num pipe ou redirecionamento), executa-o e termina com `_exit(EXIT_SUCCESS)`.
  - Caso contrário, invoca `execvp(cmd->args[0], cmd->args)`. Se falhar, imprime `myshell: comando nao encontrado: <cmd>` (para `ENOENT`) ou `perror()`, e termina com `_exit(127)` (usando `_exit()` para não duplicar *flush* de buffers do pai).
- **`execute_single(const Command *cmd, int background)`** (`static`):
  - Built-in simples (sem `<`, `>`, `&`): executa diretamente no pai.
  - Restantes casos: descarrega `stdout` (`fflush(stdout)`) antes do `fork()` (evita output fora de ordem ou duplicado quando redirecionado) → filho chama `run_child_command()` → pai imprime `[bg] Processo iniciado com PID ...` se `background`, ou espera com `wait_for_child(pid)`.
- **`execute_pipeline(const CommandLine *cmdline)`** (`static`):
  - Descarrega `stdout` antes de iniciar os `fork()` do pipeline e, para cada estágio `i` de `0` a `n - 1`, cria um canal com `pipe(pipefd)` entre `i` e `i + 1`.
  - Liga `prev_fd` a `STDIN_FILENO` e `pipefd[1]` a `STDOUT_FILENO` via `dup2()`, fechando todos os descritores não utilizados no pai e no filho (prevenindo *deadlocks*).
  - Se `pipe()` ou `fork()` falhar a meio, recolhe os filhos em *foreground* já lançados antes de regressar.
  - No final, espera por todos os PIDs em *foreground* ou devolve logo a prompt se terminar em `&`.
- **`execute_command(const CommandLine *cmdline)`**: Encaminha para `execute_single()` (1 comando) ou `execute_pipeline()` (2 ou mais comandos).

---

## 6. `Makefile` e `.gitignore`

- **[Makefile](file:///c:/Users/tomas/Downloads/MyShellProject-HOGO/MyShellProject-HOGO/Makefile)**: Compila os 5 módulos (`main.c`, `parser.c`, `executor.c`, `builtins.c`, `history.c`) com `gcc -Wall -Wextra -g -std=gnu11`. Como cada regra `.o` depende de `$(HDRS)`, qualquer edição num `.h` força automaticamente a recompilação segura dos objetos. O alvo `clean` remove todos os `.o`, `MyShellProject` e `MyShellProject.exe`.
- **[.gitignore](file:///c:/Users/tomas/Downloads/MyShellProject-HOGO/MyShellProject-HOGO/.gitignore)**: Evita enviar ficheiros compilados (`*.o`, `MyShellProject`, `MyShellProject.exe`) para o repositório GitHub.
