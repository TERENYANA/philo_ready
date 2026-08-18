NAME        = philo
CC          = cc
CFLAGS      = -Wall -Wextra -Werror -pthread

CFILES      = main.c             \
              parsing.c          \
              init.c             \
              safe_functions.c   \
              get_set.c          \
              utils.c            \
              write.c            \
              eating.c           \
              eating_start.c

OBJECTS     = $(CFILES:.c=.o)

GREEN       = \033[0;32m
YELLOW      = \033[0;33m
RESET       = \033[0m

all: $(NAME)

%.o: %.c philo.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(NAME): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(NAME)
	@echo "$(GREEN)✓ $(NAME) compiled$(RESET)"

# Option A: Using a wildcard (simplest)
asan:
	$(CC) $(CFLAGS) -fsanitize=address -g3 *.c -o $(NAME)

tsan:
	$(CC) $(CFLAGS) -fsanitize=thread -g3 *.c -o $(NAME)

clean:
	@find . -name "*.o" -delete
	@echo "$(YELLOW)Object files removed$(RESET)"

fclean: clean
	@rm -f $(NAME)
	@echo "$(YELLOW)$(NAME) removed$(RESET)"

re: fclean all

.PHONY: all clean fclean re