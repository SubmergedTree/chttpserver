# Compiler and flags
CC      = clang
CFLAGS  = -Wall -Wextra -Werror -std=c17 -g

# Output executable
TARGET  = app

# Explicit source files
SRC     = main.c \
          arena.c \
          json.c \
          str_slice.c \
          http.c \
          map.c 

# Explicit header files (for dependency tracking)
HDR     = arena.h \
          json.h \
          str_slice.h \
          http.h \
          map.h \
          vector.h \
          result.h \
          str_slice_result.h

# Object files
OBJ     = $(SRC:.c=.o)

# Default rule
all: $(TARGET)

# Link step
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# Compile step: each .o depends on its .c and all headers
%.o: %.c $(HDR)
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(OBJ) $(TARGET)

# Optional: build + run
run: $(TARGET)
	./$(TARGET)
