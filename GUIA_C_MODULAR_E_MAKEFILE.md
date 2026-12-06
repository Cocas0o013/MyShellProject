# 🛠️ Guia Prático: C com Vários Ficheiros (`.c` e `.h`) e `Makefile`

Este guia explica, do zero, como organizámos o nosso projeto **MiniShell (AHSO)** em vários módulos (`.c` e `.h`), como funciona o **`Makefile`** e como compilar/executar o projeto tanto em **Linux** como no **Windows (MSYS2 / WSL)**.

---

## 1. Porque não fazemos tudo apenas no `main.c`?

1. **Trabalho em Equipa no GitHub:** Se várias pessoas editarem o `main.c` ao mesmo tempo, o Git gera conflitos (*merge conflicts*). Dividindo o projeto por módulos (`main`, `parser`, `executor`, `builtins`, `history`), cada membro pode trabalhar no seu ficheiro com clareza.
2. **Requisito do Enunciado (Parte 3 e Parte 4):** O enunciado sugere exatamente esta divisão (`main.c`, `parser.c/.h`, `executor.c/.h`, `builtins.c/.h`, `history.c/.h`) e recomenda a entrega com `Makefile`.

---

## 2. Como funcionam os ficheiros `.h` (Headers) e `.c` (Source)?

Em C modular, cada componente tem **dois ficheiros**:

| Tipo de Ficheiro | Nome | Para que serve? |
| :--- | :--- | :--- |
| **Cabeçalho (Header)** | `modulo.h` | É a **interface pública** ("menu"). Declara as `structs`, constantes e assinaturas das funções que outros módulos podem chamar. **Não leva o corpo das funções.** |
| **Código-Fonte (Source)** | `modulo.c` | É a **implementação** ("cozinha"). Contém o código real das funções prometidas no `.h` e eventuais funções privadas marcadas com `static`. |

### Exemplo Prático: Módulo `builtins`

#### Passo 1: Declarar no `builtins.h` (com *Header Guards*)
```c
#ifndef BUILTINS_H
#define BUILTINS_H

int is_builtin(const char *cmd);
int handle_builtin(char **args);
void builtin_help(void);

#endif
```
> **O que são `#ifndef`, `#define` e `#endif`?**
> São **Header Guards**: garantem que, mesmo que vários ficheiros façam `#include "builtins.h"`, o compilador só processa esse cabeçalho uma vez, evitando erros de redefinição.

#### Passo 2: Implementar no `builtins.c`
```c
#include <stdio.h>
#include <unistd.h>
#include "builtins.h" /* Confirma que a implementacao bate certo com o .h */
```

#### Passo 3: Usar noutro módulo (ex: `main.c` ou `executor.c`)
```c
#include <stdio.h>      /* Bibliotecas do sistema levam < > */
#include "builtins.h"   /* Ficheiros do nosso projeto levam " " */
```
> **Regra de Ouro:** Nunca se faz `#include "builtins.c"`. Faz-se sempre `#include` do **`.h`** — quem junta todos os `.c` compilados é o linker através do `Makefile`.

---

## 3. Como compilar vários ficheiros? (O papel do `Makefile`)

Como o projeto tem **5 ficheiros `.c`** (`main.c`, `parser.c`, `executor.c`, `builtins.c`, `history.c`), compilar só `gcc main.c` falha com `undefined reference to...`.

Sem `Makefile`, teríamos de escrever sempre:
```bash
gcc -Wall -Wextra -g -std=gnu11 main.c parser.c executor.c builtins.c history.c -o MyShellProject
```

Com o **`Makefile`** na raiz do projeto, o processo fica automatizado e incremental:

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

### O que significa cada símbolo no `Makefile`?
- **`-Wall -Wextra`**: Ativa avisos importantes do compilador (o nosso projeto compila com **0 warnings**).
- **`-g`**: Inclui informação de depuração para usar com `gdb`.
- **`-std=gnu11`**: Norma C11 com extensões POSIX/GNU (`setenv`, `environ`, `waitpid`, etc.).
- **`$@`**: Nome do alvo (ex: `MyShellProject` ou `main.o`).
- **`$^`**: Todas as dependências da regra (todos os `.o`).
- **`$<`**: Primeira dependência da regra (o respetivo `.c`).
- **`$(HDRS)`**: Garante que, se mudares um `.h`, os `.o` são recompilados automaticamente.

> **⚠️ Atenção ao editar o `Makefile`:** As linhas de comando dentro das regras têm obrigatoriamente de começar com um **`TAB`** (não espaços).

### Comandos do dia a dia
1. **`make`** → Compila apenas o que mudou e gera `./MyShellProject` (ou `MyShellProject.exe` em MSYS2).
2. **`./MyShellProject`** → Inicia a MiniShell (`make && ./MyShellProject` compila e arranca logo).
3. **`make clean`** → Apaga todos os `.o` e o executável para fazer uma compilação limpa do zero (`make clean && make`).

---

## 4. ⚠️ Compilar e Correr em Linux vs. Windows (MSYS2 / WSL)

Este trabalho de Sistemas Operativos usa chamadas de sistema **POSIX/Linux**:
- `fork()`, `execvp()`, `waitpid()`, `pipe()`, `dup2()`, `open()`, `chdir()`, `setenv()`, `signal()`
- Cabeçalhos `<unistd.h>` e `<sys/wait.h>`

Estas chamadas **não existem nativamente no MinGW64/UCRT64 puro do Windows** (compilar com `C:\msys64\mingw64\bin\gcc.exe` falha com `sys/wait.h: No such file or directory` e `setenv` implícito).

### Opções válidas para compilar e testar:

1. **Linux nativo ou WSL (Ubuntu) — ideal para avaliação final:**
   ```bash
   sudo apt update && sudo apt install build-essential
   make clean && make
   ./MyShellProject
   ```
2. **Windows com MSYS2 (subsistema `MSYS` — testado e a funcionar neste PC):**
   - Abre o terminal **MSYS2 MSYS** (⚠️ **não** UCRT64 nem MINGW64) e instala o compilador POSIX + `make`:
     ```bash
     pacman -S --needed gcc make
     ```
   - Compila e executa na pasta do projeto:
     ```bash
     cd /c/Users/tomas/Downloads/MyShellProject-HOGO/MyShellProject-HOGO
     make clean && make
     ./MyShellProject
     ```
   - **Para abrir `MyShellProject.exe` por duplo clique ou no PowerShell sem erro de `msys-2.0.dll`:**
     - Adiciona `C:\msys64\usr\bin` ao `PATH` de utilizador do Windows (já configurado neste computador).
     - Isso resolve automaticamente a `msys-2.0.dll` e disponibiliza comandos Unix (`ls`, `cat`, `grep`, `wc`, `ps`, `sleep`) dentro da shell.
     - *(Se quiseres compilar no PowerShell com o `gcc` POSIX sem abrir a janela do MSYS2, corre antes: `$env:PATH = "C:\msys64\usr\bin;$env:PATH"` e depois `make clean; make`.)*
3. **GitHub Codespaces:** No repositório do GitHub, clicar em **Code → Codespaces → Create codespace on main** abre um ambiente Linux no browser pronto a correr `make && ./MyShellProject`.
