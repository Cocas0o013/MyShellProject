#  TODO List: Trabalho Prático 2 - Shell Interativo (AHSO)

##  Estrutura Base do Projeto
- [x] Criar repositório no GitHub e convidar os colaboradores.
- [x] Criar ficheiro `Makefile` (recomendado) para compilar o projeto.
- [x] Criar a estrutura de ficheiros sugerida:
  - [x] `main.c`: Loop principal do shell (leitura de comandos e chamadas).
  - [x] `parser.c` / `parser.h`: Função `parse_command()` para separar comandos, argumentos e detetar caracteres especiais (`&`, `|`, `>`, `<`) e expansão de `$VAR`.
  - [x] `executor.c` / `executor.h`: Funções `execute_command()` (`fork`+`exec`, redirecionamento e pipes) e `execute_builtin()`.
  - [x] `builtins.c` / `builtins.h`: Implementação dos comandos internos (`cd`, `exit`, `quit`, `help`, `clear`, `history`, `export`, `env`).
  - [x] `history.c` / `history.h`: Gestão do histórico de comandos (`history` e `!n`).

##  Parte 1: Funcionalidades Obrigatórias
- [x] Apresentar uma prompt ao utilizador (ex: `myshell:<pasta>> `).
- [x] Ler comandos introduzidos pelo utilizador e fazer o respetivo parse.
- [x] **Execução de comandos externos do SO:**
  - [x] Usar `fork()` para criar um processo filho.
  - [x] Usar família `exec()` (`execvp`) para executar o comando no processo filho.
  - [x] Usar `waitpid()` no processo pai para esperar que o filho termine a execução.
  - [x] Mostrar mensagem de erro clara se o comando introduzido não existir.
- [x] **Comandos Internos (Built-ins - execução sem criar novos processos):**
  - [x] `exit` ou `quit`: Termina o shell.
  - [x] `cd [directoria]`: Muda de diretoria usando `chdir()` do sistema; se a diretoria for omitida, ir para HOME.
  - [x] `help`: Mostra a ajuda sobre os comandos disponíveis.
  - [x] `clear` (opcional): Limpa o ecrã.

##  Parte 2: Funcionalidades Opcionais (Valorização)
- [x] **Comandos em Background (+2 valores):** Permitir `&` no fim do comando sem que o shell espere pelo fim da execução (com recolha de zombies via `waitpid(-1, ..., WNOHANG)`).
- [x] **Histórico de Comandos (+1.5 valores):**
  - [x] Gravar os últimos N comandos executados (`MAX_HISTORY = 100`).
  - [x] Implementar comando `history` para apresentar a lista.
  - [x] Implementar comando `!n` para re-executar o comando *n* do histórico.
- [x] **Redirecionamento de I/O (+2 valores):**
  - [x] Saída (`>` e `>>`): Redirecionar output para ficheiro (usando `dup2()` e `open()`).
  - [x] Entrada (`<`): Redirecionar input a partir de um ficheiro.
- [x] **Pipes (+2.5 valores):** Permitir pipes entre comandos, ex: `ls -la | grep txt` (usando `pipe()` e `dup2()`).
- [x] **Variáveis de Ambiente (+1 valor):**
  - [x] Comando `export VAR=valor` para definir nova variável (`setenv()`).
  - [x] Substituir `$VAR` pelo seu valor correspondente nos comandos.
  - [x] Comando `env` para listar todas as variáveis ativas.

##  Parte 4: Relatório e Entrega
- [ ] **Testar todas as funcionalidades em Linux / WSL / MSYS2 MSYS** (ver `GUIA_TESTES.md` e tirar screenshots para o relatório).
- [ ] **Elaborar Relatório em PDF (máximo 10 páginas):**
  - [ ] 1. Página de capa (nomes e números dos alunos, título do trabalho, data de entrega).
  - [ ] 2. Introdução (breve descrição do trabalho).
  - [ ] 3. Arquitetura e Implementação (diagrama da estrutura, explicação das principais funções, decisões de implementação, dificuldades e soluções).
  - [ ] 4. Funcionalidades Implementadas (lista das obrigatórias e opcionais, screenshots ou exemplos de execução).
  - [ ] 5. Testes Realizados (casos de teste, comandos testados, situações de erro testadas).
  - [ ] 6. Conclusão (resumo do trabalho e principais aprendizagens).
  - [ ] 7. Bibliografia e Referências consultadas.
- [ ] **Preparar Ficheiro ZIP Final (`GrupoX_MiniShell.zip`):**
  - [ ] Ficheiros fonte (`.c` e `.h`).
  - [ ] Ficheiro `Makefile`.
  - [ ] Relatório em formato PDF.
