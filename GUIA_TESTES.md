# 🧪 Guia de Testes — MiniShell (AHSO)

Usa esta checklist num ambiente **Linux / WSL / MSYS2 MSYS / GitHub Codespaces** para validar todas as funcionalidades obrigatórias, opcionais e casos de erro — e recolher *screenshots* / exemplos para a **Secção 5 (Testes Realizados)** do relatório em PDF.

---

## 0. Compilar e Iniciar

No terminal **Linux / WSL / MSYS2 MSYS**:
```bash
make clean && make
./MyShellProject
```

No **Windows** (com `C:\msys64\usr\bin` no `PATH`):
- Podes fazer duplo clique diretamente em `MyShellProject.exe` ou correr `.\MyShellProject.exe` no PowerShell.
- *(Nota Windows: ao correr fora da app **MSYS2 MSYS**, `C:\Windows\System32\sort.exe` tem prioridade sobre `/usr/bin/sort`, pelo que testes com `sort -r` devem ser feitos no terminal **MSYS2 MSYS** ou em **Linux/WSL**.)*

---

## 1. Comandos Externos Obrigatórios (`fork` + `execvp` + `waitpid`)

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `ls -la` | Lista os ficheiros da diretoria atual com detalhes. |
| `pwd` | Mostra o caminho da diretoria atual. |
| `echo Ola MiniShell` | Imprime `Ola MiniShell`. |
| `ps` *(ou `ps aux` em Linux)* | Lista os processos ativos (mostra a própria shell). |
| `comando_inexistente` | Mostra `myshell: comando nao encontrado: comando_inexistente` sem fechar a shell. |

---

## 2. Comandos Internos (*Built-ins*, sem `fork`/`exec`)

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `help` | Mostra a lista de comandos internos e funcionalidades. |
| `cd ..` | Muda para a diretoria pai e atualiza o caminho na prompt. |
| `cd` | Volta para a diretoria `HOME` do utilizador. |
| `cd ~` | Volta para a diretoria `HOME` do utilizador. |
| `cd ~/Downloads` *(ou subpasta existente)* | Muda diretamente para a subpasta dentro de `HOME`. |
| `cd pasta_que_nao_existe` | Mostra `cd: No such file or directory`. |
| `cd a b` | Mostra `cd: demasiados argumentos`. |
| `clear` | Limpa o ecrã do terminal sem criar processos externos. |
| `exit` (ou `quit` / `Ctrl+D`) | Termina a shell limpamente com código de saída `0`. |

---

## 3. Comandos em Background (`&`) — +2 valores

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `sleep 2 &` | Mostra `[bg] Processo iniciado com PID ...` e devolve a prompt de imediato sem bloquear. |
| *(esperar 2s e premir Enter)* | Mostra `[bg] Processo <PID> terminado` (recolha de *zombies* via `waitpid(-1, ..., WNOHANG)`). |
| `ls \| wc -l &` | Inicia o pipeline em *background* (`[bg] Pipeline iniciado (ultimo PID ...)`). |
| `sleep 2 & echo fim` | Mostra `myshell: erro de sintaxe: '&' deve estar no final do comando`. |

---

## 4. Histórico de Comandos (`history` e `!n`) — +1.5 valores

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `history` | Lista todos os comandos executados nesta sessão numerados a partir de `1`. |
| `!1` | Mostra e re-executa o 1.º comando do histórico (sem guardar `"!1"` literal). |
| `!999` | Mostra `myshell: comando !999 nao encontrado no historico`. |
| `!abc` / `!+1` / `!1 extra` | Mostra `myshell: formato invalido '...' (use !n, ex: !1)`. |

---

## 5. Redirecionamento de Entrada e Saída (`>`, `>>`, `<`) — +2 valores

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `ls -la > lista.txt` | Cria/sobrescreve `lista.txt` sem imprimir no ecrã. |
| `cat < lista.txt` | Lê o conteúdo de `lista.txt` a partir da entrada padrão redirecionada. |
| `echo linha extra >> lista.txt` | Acrescenta `linha extra` ao fim de `lista.txt`. |
| `wc -l < lista.txt` | Conta o número de linhas de `lista.txt`. |
| `cat < ficheiro_inexistente.txt` | Mostra `ficheiro_inexistente.txt: No such file or directory`. |
| `ls >` | Mostra `myshell: falta o nome do ficheiro apos '>'`. |
| `> saida.txt` | Mostra `myshell: erro de sintaxe: comando incompleto`. |

---

## 6. Pipes (`|`) — +2.5 valores

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `ls -la \| grep .c` | Mostra apenas os ficheiros cujo nome contém `.c`. |
| `cat Makefile \| wc -l` | Conta o número de linhas do `Makefile`. |
| `ls \| sort -r \| head -n 3` | Testa múltiplos pipes em cadeia (3 comandos — usar em Linux/WSL/MSYS2 MSYS). |
| `ls -la \| grep .md > guias.txt` | Combina pipe com redirecionamento de saída. |
| `ls \|` | Mostra `myshell: erro de sintaxe: comando incompleto`. |
| `\| ls` | Mostra `myshell: erro de sintaxe perto de '\|'`. |

---

## 7. Variáveis de Ambiente (`export`, `$VAR`, `env`) — +1 valor

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `export DISCIPLINA=AHSO` | Define a variável `DISCIPLINA`. |
| `echo Estou em $DISCIPLINA` | Imprime `Estou em AHSO`. |
| `export FRASE="Shell em C"` | Suporta valores com espaços entre aspas duplas. |
| `echo $FRASE` | Imprime `Shell em C`. |
| `echo "It's $DISCIPLINA"` | Expande `$DISCIPLINA` dentro de aspas duplas mesmo com apóstrofo (`It's AHSO`). |
| `echo '$DISCIPLINA'` | Mantém `$DISCIPLINA` literal dentro de aspas simples. |
| `env \| grep DISCIPLINA` | Mostra `DISCIPLINA=AHSO` (built-in `env` dentro de pipe). |
| `export invalido` | Mostra `export: formato invalido 'invalido' (use VAR=valor)`. |
| `export 123=abc` | Mostra `export: identificador invalido '123'`. |

---

## 8. Sinais (`Ctrl+C`) e Casos de Erro Gerais

| Cenário a testar | Resultado esperado |
| :--- | :--- |
| `echo "texto sem fechar` | Mostra `myshell: erro de sintaxe: aspas nao fechadas`. |
| `sleep 10` e premir **`Ctrl+C`** | Interrompe apenas o `sleep 10` e devolve a prompt `myshell:...>` sem fechar a shell. |
| Premir **`Ctrl+C`** na prompt vazia | A shell continua aberta (não fecha). |
| Linha com mais de 1023 caracteres | Mostra `myshell: linha demasiado longa (maximo 1023 caracteres)` sem executar o resto da linha. |
| `rm -f lista.txt guias.txt` | Limpa os ficheiros temporários gerados durante os testes. |
