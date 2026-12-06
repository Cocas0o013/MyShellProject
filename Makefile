# ============================================================================
# Makefile — Compilacao Modular da MiniShell (AHSO)
# ============================================================================
# Comandos principais:
#   make        -> Compila apenas ficheiros modificados e gera MyShellProject
#   make clean  -> Remove ficheiros objeto (.o) e o executavel gerado
# ============================================================================

# Compilador C (GCC POSIX: Linux, WSL ou MSYS2 MSYS)
CC = gcc

# Flags de compilacao:
#   -Wall -Wextra : ativa avisos uteis para detetar erros cedo
#   -g            : inclui simbolos de depuracao (para gdb)
#   -std=gnu11    : norma C11 com extensoes POSIX/GNU (setenv, environ, etc.)
CFLAGS = -Wall -Wextra -g -std=gnu11

# Nome do executavel final e lista de modulos do projeto
TARGET = MyShellProject
SRCS = main.c parser.c executor.c builtins.c history.c
HDRS = parser.h executor.h builtins.h history.h
OBJS = $(SRCS:.c=.o)

# Regra principal: liga todos os ficheiros objeto (.o) no executavel final
#   $@ -> nome do alvo (MyShellProject)
#   $^ -> lista de todas as dependencias (todos os .o)
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Regra de padrao: compila cada .c para o respetivo .o
#   $< -> primeira dependencia (o ficheiro .c)
#   Inclui $(HDRS) para recompilar automaticamente quando um .h e alterado
$(OBJS): %.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

# Alvo falso (nao corresponde a um ficheiro): limpa ficheiros gerados
.PHONY: clean
clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe
