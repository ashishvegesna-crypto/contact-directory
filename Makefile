# ============================================================
#  Makefile - Simple Contact Directory (Project 16)
#
#  make        -> builds the shared library and the program
#  make run    -> builds (if needed) and runs the program
#  make clean  -> removes all generated files
#
#  Works on Linux, macOS and Windows (MinGW: use mingw32-make).
# ============================================================

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99

LIB_NAME = contacts
LIB      = lib$(LIB_NAME).so

# ---------- Settings that depend on the operating system ----------
ifeq ($(OS),Windows_NT)
    # Windows: program is contacts.exe. The library is linked by its
    # file name, and Windows finds it in the program's own folder.
    TARGET   = contacts.exe
    LINK     = $(LIB)
    LIBFLAGS =
    # 'del' for the normal Windows command prompt, 'rm' for MSYS/Git Bash
    ifeq ($(shell echo %OS%),Windows_NT)
        RM  = del /Q
        RUN = $(TARGET)
    else
        RM  = rm -f
        RUN = ./$(TARGET)
    endif
else
    # Linux / macOS: rpath lets ./contacts find libcontacts.so in its
    # own folder without setting LD_LIBRARY_PATH.
    TARGET = contacts
    RM     = rm -f
    RUN    = ./$(TARGET)
    ifeq ($(shell uname),Darwin)
        LIBFLAGS = -install_name @rpath/$(LIB)
        LINK     = -L. -l$(LIB_NAME) -Wl,-rpath,@executable_path
    else
        LIBFLAGS =
        LINK     = -L. -l$(LIB_NAME) -Wl,-rpath,'$$ORIGIN'
    endif
endif

# Default target: build library first, then the program
all: $(LIB) $(TARGET)

# Step 1: compile library source into position-independent object file
contacts.o: contacts.c contacts.h
	$(CC) $(CFLAGS) -fPIC -c contacts.c -o contacts.o

# Step 2: create the shared (dynamic) library from the object file
$(LIB): contacts.o
	$(CC) -shared $(LIBFLAGS) -o $(LIB) contacts.o

# Step 3: compile main.c and link it with the shared library
$(TARGET): main.c contacts.h $(LIB)
	$(CC) $(CFLAGS) main.c -o $(TARGET) $(LINK)

run: all
	$(RUN)

# Remove generated files (keeps source files and contacts.txt)
clean:
	$(RM) contacts.o $(LIB) $(TARGET)

.PHONY: all run clean
