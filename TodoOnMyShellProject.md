# ✅ TODO List: Trabalho Prático 2 — Shell Interativo (AHSO 2026/2027)

## Parte 1: Funcionalidades Obrigatórias
- [x] Apresentar uma prompt interativa ao utilizador (`myshell:<pasta>> `).
- [x] Ler comandos introduzidos pelo utilizador (`fgets`) com tratamento de `EOF` (`Ctrl+D`) e limite `MAX_LINE`.
- [x] Fazer parse de comandos, argumentos, aspas e operadores especiais (`parser.c`).
- [x] **Execução de comandos externos do SO:**
  - [x] Usar `fork()` para criar processo filho.
  - [x] Usar família `exec()` (`execvp`) para executar o comando no filho.
  - [x] Usar `waitpid()` no pai para esperar pelo fim do filho (com retry em `EINTR`).
  - [x] Mostrar mensagem de erro clara se o comando não existir (`ENOENT`).
- [x] **Comandos Internos (*Built-ins* — execução sem `fork`/`exec`):**
  - [x] `exit` ou `quit`: Termina a shell limpamente.
  - [x] `cd [directoria]`: Muda de diretoria com `chdir()`; sem argumento (ou `~` / `~/subpasta`) usa `HOME`.
  - [x] `help`: Mostra a ajuda sobre os comandos e funcionalidades disponíveis.
  - [x] `clear` (opcional): Limpa o ecrã com sequências ANSI sem criar processos.

## Parte 2: Funcionalidades Opcionais (Valorização: +9 valores no total)
- [x] **1. Comandos em Background (+2 valores):** Suporte a `&` no fim do comando/pipeline sem bloquear + recolha de *zombies* via `waitpid(-1, &status, WNOHANG)`.
- [x] **2. Histórico de Comandos (+1.5 valores):**
  - [x] Guardar os últimos N comandos executados (`MAX_HISTORY = 100`, política FIFO).
  - [x] Comando `history` para listar o histórico numerado.
  - [x] Comando `!n` para re-executar o comando *n* do histórico (com validação rigorosa de formato).
- [x] **3. Redirecionamento de Entrada/Saída (+2 valores):**
  - [x] Saída (`>` e `>>`): Redirecionar `STDOUT_FILENO` via `open()` e `dup2()`.
  - [x] Entrada (`<`): Redirecionar `STDIN_FILENO` via `open()` e `dup2()`.
- [x] **4. Pipes (+2.5 valores):** Encadeamento de múltiplos comandos com `|` usando `pipe()` e `dup2()` (com fecho correto de descritores).
- [x] **5. Variáveis de Ambiente (+1 valor):**
  - [x] Comando `export VAR=valor` com validação de identificador e `setenv()`.
  - [x] Expansão de `$VAR` (respeitando aspas simples vs. aspas duplas).
  - [x] Comando `env` para listar todas as variáveis ativas (`extern char **environ`).

## Parte 3: Estrutura Modular, Robustez e Documentação
- [x] Estrutura de ficheiros conforme sugestão do enunciado:
  - [x] `main.c` — Loop REPL, proteção `SIGINT` (`Ctrl+C`), prompt e `!n`.
  - [x] `parser.c` / `parser.h` — `expand_env_vars()`, `parse_command()`, deteção de aspas por fechar e erros de sintaxe.
  - [x] `executor.c` / `executor.h` — `execute_command()`, `execute_builtin()`, `reap_background_processes()`, pipes e redirecionamentos.
  - [x] `builtins.c` / `builtins.h` — Implementação de todos os comandos internos.
  - [x] `history.c` / `history.h` — Gestão completa do histórico.
  - [x] `Makefile` — Compilação modular sem warnings (`-Wall -Wextra -g -std=gnu11`).
- [x] Comentários explícitos e documentação completa em todos os `.c`, `.h`, `Makefile` e guias `.md`.
- [x] Compilação e bateria de testes automatizados validados em ambiente POSIX (MSYS2 MSYS).

## Parte 4: Relatório e Entrega Final
- [ ] **Recolher screenshots / exemplos de execução** para a Secção 4 e Secção 5 do relatório (seguir `GUIA_TESTES.md`, idealmente em Linux/WSL ou MSYS2 MSYS).
- [ ] **Elaborar Relatório em PDF (máximo 10 páginas):**
  - [ ] 1. Página de capa (nomes e números dos alunos, título do trabalho, data de entrega).
  - [ ] 2. Introdução (breve descrição do trabalho).
  - [ ] 3. Arquitetura e Implementação (diagrama, explicação das principais funções, decisões de implementação, dificuldades e soluções — base já pronta em `GUIA_ARQUITETURA_SHELL.md` e `GUIA_CODIGO_DOS_FICHEIROS.md`).
  - [ ] 4. Funcionalidades Implementadas (obrigatórias + opcionais + screenshots/exemplos).
  - [ ] 5. Testes Realizados (casos de teste, comandos testados, situações de erro testadas — base em `GUIA_TESTES.md`).
  - [ ] 6. Conclusão (resumo do trabalho e principais aprendizagens).
  - [ ] 7. Bibliografia e Referências consultadas (man pages POSIX, etc.).
- [ ] **Preparar Ficheiro ZIP Final (`GrupoX_MiniShell.zip`):**
  - [ ] Ficheiros fonte (`.c` e `.h`).
  - [ ] Ficheiro `Makefile`.
  - [ ] Relatório em formato PDF (sem incluir `.o` nem executáveis).
