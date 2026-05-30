CC = gcc
CFLAGS = -Wall -Wextra
NAME = monshell

all: $(NAME)

$(NAME): minishell.c
	$(CC) $(CFLAGS) -o $(NAME) minishell.c

clean:
	rm -f $(NAME)

.PHONY: all clean re
