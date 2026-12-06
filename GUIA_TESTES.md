# 🧪 Guia de Testes — MiniShell (AHSO)

Usa esta lista de comandos num ambiente **Linux / WSL / MSYS2 MSYS / GitHub Codespaces** para validar todas as funcionalidades obrigatórias e opcionais (e tirar screenshots para a **Secção 5 — Testes Realizados** do relatório em PDF).

---

## 0. Compilar e Iniciar

```bash
make clean && make
./MyShellProject
```

---

## 1. Comandos Externos Obrigatórios (`fork` + `execvp` + `waitpid`)

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `ls -la` | Lista os ficheiros da diretoria atual com detalhes. |
| `pwd` | Mostra o caminho da diretoria atual. |
| `echo Ola MiniShell` | Imprime `Ola MiniShell`. |
| `ps` | Lista os processos ativos (mostra a própria shell). |
| `comando_inexistente` | Mostra `myshell: comando nao encontrado: comando_inexistente` sem fechar a shell. |

---

## 2. Comandos Internos (*Built-ins*)

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `help` | Mostra a lista de comandos internos e funcionalidades. |
| `cd ..` | Muda para a diretoria pai e atualiza o caminho na prompt. |
| `cd` | Volta para a diretoria `HOME` do utilizador. |
| `cd pasta_que_nao_existe` | Mostra `cd: No such file or directory`. |
| `clear` | Limpa o ecrã do terminal. |
| `exit` (ou `quit`) | Termina a shell limpamente. |

---

## 3. Comandos em Background (`&`)

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `sleep 3 &` | Mostra `[bg] Processo iniciado com PID ...` e devolve a prompt imediatamente sem esperar 3 segundos. |
| *(esperar 3s e premir Enter)* | Mostra `[bg] Processo <PID> terminado` (recolha de zombies via `waitpid(..., WNOHANG)`). |

---

## 4. Histórico de Comandos (`history` e `!n`)

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `history` | Lista todos os comandos executados nesta sessão numerados a partir de 1. |
| `!1` | Mostra e re-executa o 1.º comando do histórico. |
| `!999` | Mostra `myshell: comando !999 nao encontrado no historico`. |
| `!abc` | Mostra erro de formato inválido. |

---

## 5. Redirecionamento de Entrada e Saída (`>`, `>>`, `<`)

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `ls -la > lista.txt` | Cria/sobrescreve `lista.txt` sem imprimir no ecrã. |
| `cat < lista.txt` | Lê o conteúdo de `lista.txt` a partir da entrada padrão redirecionada. |
| `echo linha extra >> lista.txt` | Acrescenta `linha extra` ao fim de `lista.txt`. |
| `wc -l < lista.txt` | Conta o número de linhas de `lista.txt`. |
| `cat < ficheiro_inexistente.txt` | Mostra erro `ficheiro_inexistente.txt: No such file or directory`. |
| `ls >` | Mostra erro de sintaxe `myshell: falta o nome do ficheiro apos '>'`. |

---

## 6. Pipes (`|`)

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `ls -la \| grep .c` | Mostra apenas os ficheiros cujo nome contém `.c`. |
| `cat Makefile \| wc -l` | Conta o número de linhas do `Makefile`. |
| `ls \| sort -r \| head -n 3` | Testa múltiplos pipes em cadeia (3 comandos). |
| `ls -la \| grep .md > guias.txt` | Combina pipe com redirecionamento de saída. |
| `ls \|` | Mostra erro de sintaxe `myshell: erro de sintaxe: comando incompleto`. |

---

## 7. Variáveis de Ambiente (`export`, `$VAR`, `env`)

| Comando a testar | Resultado esperado |
| :--- | :--- |
| `export DISCIPLINA=AHSO` | Define a variável `DISCIPLINA`. |
| `echo Estou em $DISCIPLINA` | Imprime `Estou em AHSO`. |
| `export FRASE="Shell em C"` | Suporta valores com espaços entre aspas. |
| `echo $FRASE` | Imprime `Shell em C`. |
| `env \| grep DISCIPLINA` | Mostra `DISCIPLINA=AHSO` (testa built-in `env` + pipe!). |
| `export invalido` | Mostra erro `export: formato invalido 'invalido' (use VAR=valor)`. |
