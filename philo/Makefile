# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/08/26 15:07:11 by yyuskiv           #+#    #+#              #
#    Updated: 2026/08/26 15:07:13 by yyuskiv          ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME        = philo
CC          = cc
CFLAGS      = -Wall -Wextra -Werror -pthread

CFILES      = main.c             \
              parsing.c          \
              parsing_utils.c    \
              init.c             \
              safe_functions.c   \
              get_set.c          \
              utils.c            \
              write.c            \
              eating.c           \
              fork_utils.c       \
              monitor.c          \
              routine_utils.c    \
              eating_start.c
              
OBJECTS     = $(CFILES:.c=.o)

all: $(NAME)

%.o: %.c philo.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(NAME): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(NAME)
	@echo "✓ $(NAME) compiled"

clean:
	@find . -name "*.o" -delete
	@echo "Object files removed"

fclean: clean
	@rm -f $(NAME)
	@echo "$(NAME) removed"

re: fclean all

.PHONY: all clean fclean re
