# Makefile — Falcon Eye (Phase 0)
# Compile chaque src/*.c en obj/*.o puis edite les liens vers ./falcon_eye.

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g -Iinclude
# -lm : le module pathfinding utilise <math.h> (INFINITY, isinf).
LDLIBS  = -lm

SRCDIR  = src
OBJDIR  = obj
TARGET  = falcon_eye

# Decouverte automatique des sources : ajouter un .c ne demande pas de
# modifier le Makefile.
SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(patsubst $(SRCDIR)/%.c,$(OBJDIR)/%.o,$(SOURCES))

# Cible par defaut.
all: $(TARGET)

# Edition des liens.
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# Compilation : la dependance d'ordre "| $(OBJDIR)" garantit que le dossier
# obj/ existe avant de compiler, sans declencher de recompilation inutile.
$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR):
	mkdir -p $(OBJDIR)

clean:
	rm -rf $(OBJDIR) $(TARGET)

re: clean all

run: all
	./$(TARGET)

.PHONY: all clean re run
