# Simple Contact Directory

A menu-driven contact directory for the terminal, written in C (C99). The contact functions are built as a shared library (`libcontacts.so`) that the main program links to.

## Features

- Add, display, search, edit and delete contacts (up to 100)
- Search by full or partial name or phone number
- Checks names, 10-digit phone numbers and emails, and rejects duplicate names and numbers
- Keeps contacts sorted by name
- Saves after every change, using a temporary file so a failed write does not damage existing data
- Backs up the data file if any lines in it cannot be loaded

## Build and run

You need `gcc` and `make`. On Windows with MinGW, use `mingw32-make` instead of `make`.

```
make        # build the library and the program
make run    # build if needed, then run
make clean  # remove built files
```

## Data file

Contacts are stored in `contacts.txt`, one per line:

```
name|phone|email|category
```

The program starts with an empty directory if the file does not exist. To try it with made-up data, copy `contacts.sample.txt` to `contacts.txt`.

## Files

| File | Purpose |
|---|---|
| `main.c` | Menu and program flow |
| `contacts.c` | Library functions |
| `contacts.h` | Contact structure, limits and function declarations |
| `Makefile` | Build rules for Linux, macOS and Windows (MinGW) |
