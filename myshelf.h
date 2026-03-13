#ifndef MYSHELF_H
#define MYSHELF_H

/* * FILE: myshelf.h
 * CONTENT: Header for MyShelf Shell program.
 * COMPATIBILITY: POSIX (Linux, macOS, WSL(partial))
 * AUTHOR: Mickaël D. PERNET
 * ORIGINAL VERSION: July 2019
 * REFACTORED: 2026 (Documentation & English Translation)
 */

/* ---------- Libraries ---------- */
# include <assert.h>
# include <stdio.h>
# include <stdlib.h>
# include <unistd.h>
# include <sys/stat.h>
# include <sys/types.h>
# include <fcntl.h>
# include <sys/wait.h>
# include <string.h>
# include <readline/readline.h>

/* ---------- Function Prototypes ---------- */

/* Splits a string into tokens based on separators */
int decouper(char *, char *, char **, int);

/* Handles directory changes and shell re-initialization */
void cd(char *, char *, char * arr[]);

/* Truncates a string at the first occurrence of a character */
char * cutstr(char *, char);

/* Extracts a substring between two specific characters */
char * selectstr(char *, char, char);

/* Manages the execution logic for single and multiple pipes */
char * ifpipe(char * array[], int);

/* Detects and applies I/O redirections (>, >>, <, 2>, etc.) */
int ifred(char * array[], int);

#endif /* MYSHELF_H */