# 📖 Guia Explicativo dos Ficheiros e do Código Atual

Este documento explica, **módulo a módulo**, todos os ficheiros que existem atualmente no nosso projeto **MiniShell (AHSO)**, como comunicam entre si e como cada funcionalidade obrigatória e opcional foi implementada.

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

    M->>E: reap_background_processes() (limpa zombies)
    M->>M: Mostra "myshell:<pasta>> " e lê linha (fgets)
    opt Começa por !n
        M->>H: history_get(n)
        H-->>M: Devolve comando antigo
    end
    M->>H: history_add(line)
    M->>P: expand_env_vars(line, expanded) ($VAR)
    M->>P: parse_command(expanded, &cmdline)
    P-->>M: Preenche CommandLine (args, <, >, |, &)
    M->>E: execute_command(&cmdline)
    alt 1 comando interno sem redirecionamento/background
        E->>B: execute_builtin(args) -> handle_builtin(args)
        B-->>E: 1 (executado) ou -1 (sair)
    else Comando externo, redirecionamento ou pipes
        E->>E: fork() + pipe() + open()/dup2() + execvp() + waitpid()
    end
    E-->>M: 1 (continuar loop) ou 0 (terminar shell)
```

---

## 1. `main.c` — O Loop Principal

O `main.c` coordena todo o ciclo da shell (*REPL*):

1. **Recolha de processos em *background* (`reap_background_processes()`):**
   Antes de cada prompt, verifica sem bloquear (`WNOHANG`) se algum processo lançado com `&` já terminou, evitando processos *zombie*.
2. **Prompt com a diretoria atual (`getcwd()`):**
   Mostra `myshell:<caminho_atual>> ` (com `fflush(stdout)` para aparecer imediatamente).
3. **Leitura da linha (`fgets()`):**
   Lê o comando do teclado (`stdin`). Se o utilizador premir **`Ctrl+D`** (`NULL`), termina o loop limpamente.
4. **Re-execução do histórico (`!n`):**
   Se a linha começar por `!`, converte `n` com `strtol()`, procura o comando com `history_get(n)`, imprime-o no ecrã e substitui `line` por esse comando.
5. **Registo no histórico (`history_add()`):**
   Guarda o comando na lista de histórico antes de o executar.
6. **Expansão de variáveis de ambiente (`expand_env_vars()`):**
   Substitui todas as ocorrências de `$VAR` (fora de aspas simples) pelo respetivo valor obtido com `getenv()`.
7. **Parse e Execução:**
   Chama `parse_command(expanded, &cmdline)` e passa a estrutura `CommandLine` resultante a `execute_command(&cmdline)`.

---

## 2. `parser.h` e `parser.c` — Variáveis `$VAR` e Separador de Comandos

### Estruturas de Dados (`parser.h`):
- **`Command`**: Representa um único comando dentro da linha:
  - `char *args[MAX_ARGS]`: Lista de argumentos terminada em `NULL` (formato exigido pelo `execvp`).
  - `char *input_file`: Ficheiro de entrada após `<` (ou `NULL`).
  - `char *output_file`: Ficheiro de saída após `>` ou `>>` (ou `NULL`).
  - `int append_output`: `1` se for `>>` (acrescentar ao fim), `0` se for `>` (sobrescrever).
- **`CommandLine`**: Representa a linha completa:
  - `Command commands[MAX_CMDS]`: Array de comandos ligados por pipes `|` (até 16 comandos em cadeia).
  - `int num_commands`: Quantidade de comandos (`1` se não houver pipes).
  - `int background`: `1` se terminar com `&`, `0` caso contrário.
  - `char raw_buf[MAX_LINE * 4]`: Buffer interno onde os tokens são guardados sem necessidade de `malloc`/`free`.

### Funções (`parser.c`):
- **`expand_env_vars()`**: Percorre o texto e substitui `$NOME_VAR` pelo valor devolvido por `getenv("NOME_VAR")` (ignora `$VAR` dentro de aspas simples `'...'`, como no bash).
- **`next_token()`**: Extrai palavra a palavra, suportando aspas (`"ola mundo"`, `'texto'`) e separando automaticamente operadores (`|`, `<`, `>`, `>>`, `&`) mesmo quando escritos sem espaços (ex: `ls|grep txt`).
- **`parse_command()`**: Constrói a estrutura `CommandLine` e valida erros de sintaxe comuns (ex: `ls >` sem ficheiro, `| ls`, `ls |` incompleto, ou `&` a meio do comando).

---

## 3. `history.h` e `history.c` — Histórico de Comandos

Módulo dedicado à gestão dos últimos `MAX_HISTORY` (100) comandos executados:

- **`history_add(const char *line)`**: Guarda o comando no array interno `history_entries`. Quando atinge os 100 comandos, desloca os mais antigos para abrir espaço para o novo.
- **`history_print(void)`**: Imprime o histórico numerado a partir de 1 (chamado pelo comando interno `history`).
- **`history_get(int index)`**: Devolve o comando na posição `index` (1-based) para suportar a re-execução com `!n`, ou `NULL` se o número não existir.

---

## 4. `builtins.h` e `builtins.c` — Comandos Internos (Sem `fork`/`exec`)

Estes comandos correm diretamente no processo da própria shell:

| Comando | Função em `builtins.c` | Como funciona |
| :--- | :--- | :--- |
| `exit` / `quit` | `handle_builtin()` | Devolve `-1`, fazendo `execute_command()` devolver `0` e terminar o `while` do `main.c`. |
| `cd [dir]` | `builtin_cd()` | Chama `chdir(dir)` (`<unistd.h>`). Sem argumento (ou `cd ~`), vai para `getenv("HOME")`. Mostra erros com `perror("cd")`. |
| `help` | `builtin_help()` | Imprime todos os comandos internos e funcionalidades suportadas pela MiniShell. |
| `clear` | `builtin_clear()` | Limpa o ecrã com sequências ANSI (`\033[H\033[2J\033[3J`) sem criar processos. |
| `history` | `history_print()` | Lista os últimos comandos executados numerados. |
| `export VAR=val` | `builtin_export()` | Separa o nome e o valor pelo `=` e chama `setenv(name, value, 1)`. |
| `env` | `builtin_env()` | Percorre `extern char **environ` e imprime todas as variáveis de ambiente ativas. |

- **`is_builtin(const char *cmd)`**: Permite ao `executor.c` verificar se um comando é interno (e até executá-lo com redirecionamento ou pipes, como `env | grep PATH` ou `history > hist.txt`).

---

## 5. `executor.h` e `executor.c` — Processos, Redirecionamento e Pipes

É o núcleo de Sistemas Operativos do projeto:

- **`reap_background_processes()`**: Usa `waitpid(-1, &status, WNOHANG)` em ciclo para recolher filhos em *background* que já terminaram, evitando processos *zombie* e avisando o utilizador (`[bg] Processo PID terminado`).
- **`execute_builtin(char **args)`**: Encaminha a execução de comandos internos para `handle_builtin()`.
- **`apply_redirections(const Command *cmd)`**:
  - **`< ficheiro`**: Abre com `open(ficheiro, O_RDONLY)` e liga à entrada padrão com `dup2(fd_in, STDIN_FILENO)`.
  - **`> ficheiro` / `>> ficheiro`**: Abre com `open(ficheiro, O_WRONLY | O_CREAT | O_TRUNC/O_APPEND, 0644)` e liga à saída padrão com `dup2(fd_out, STDOUT_FILENO)`.
- **`execute_single()`** (1 comando sem pipes):
  - Se for comando interno sem redirecionamento nem `&`, corre diretamente no processo pai.
  - Caso contrário, cria um filho com **`fork()`**.
  - No **filho (`pid == 0`)**: aplica redirecionamentos e executa **`execvp(args[0], args)`**. Se `execvp` falhar (`ENOENT`), imprime `myshell: comando nao encontrado: <cmd>` e termina com `_exit(127)`.
  - No **pai (`pid > 0`)**: se `background == 1`, imprime o PID e volta logo à prompt; caso contrário, espera pelo filho com **`waitpid(pid, NULL, 0)`**.
- **`execute_pipeline()`** (2 ou mais comandos ligados por `|`):
  - Para cada par de comandos cria um canal com **`pipe(pipefd)`**.
  - Em cada filho, liga a entrada ao descritor de leitura do pipe anterior (`dup2(prev_fd, STDIN_FILENO)`) e a saída ao descritor de escrita do pipe seguinte (`dup2(pipefd[1], STDOUT_FILENO)`), fechando sempre os descritores não usados para evitar *deadlocks* (esperas infinitas).
  - No pai, guarda todos os PIDs e espera por todos com `waitpid()` (exceto se terminar em `&`).

---

## 6. `Makefile` e `.gitignore`

```makefile
CC = gcc
CFLAGS = -Wall -Wextra -g -std=gnu11
TARGET = MyShellProject
SRCS = main.c parser.c executor.c builtins.c history.c
HDRS = parser.h executor.h builtins.h history.h
OBJS = $(SRCS:.c=.o)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJS): %.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe
```

- **`HDRS`**: Garante que, sempre que alterarem um `.h`, o `make` recompila automaticamente os ficheiros `.o` dependentes.
- **`.gitignore`**: Impede que ficheiros `.o` e o executável `MyShellProject` sejam enviados por engano para o GitHub.
