NAME    = wolf3d

CC      = gcc
CFLAGS  = -W -Wall -Wextra -std=c11 -O2 -Iinclude
LDFLAGS =
LDLIBS  = -lcsfml-graphics -lcsfml-window -lcsfml-system -lcsfml-audio -lm

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    BREW_PREFIX := $(shell brew --prefix 2>/dev/null)
    ifneq ($(BREW_PREFIX),)
        CFLAGS  += -I$(BREW_PREFIX)/include
        LDFLAGS += -L$(BREW_PREFIX)/lib
    endif
endif

SRC_DIR = src
OBJ_DIR = obj

SRC = \
    $(SRC_DIR)/main.c          \
    $(SRC_DIR)/error.c         \
    $(SRC_DIR)/game.c          \
    $(SRC_DIR)/map.c           \
    $(SRC_DIR)/player.c        \
    $(SRC_DIR)/input.c         \
    $(SRC_DIR)/raycast.c       \
    $(SRC_DIR)/render.c        \
    $(SRC_DIR)/texture.c       \
    $(SRC_DIR)/sprite.c        \
    $(SRC_DIR)/weapon.c        \
    $(SRC_DIR)/hud.c           \
    $(SRC_DIR)/menu.c          \
    $(SRC_DIR)/save.c          \
    $(SRC_DIR)/sound.c         \
    $(SRC_DIR)/minimap.c       \
    $(SRC_DIR)/door.c          \
    $(SRC_DIR)/enemy.c         \
    $(SRC_DIR)/settings.c      \
    $(SRC_DIR)/font.c

OBJ = $(SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ) $(LDLIBS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	@mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
