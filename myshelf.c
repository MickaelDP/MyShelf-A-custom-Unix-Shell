/* * FILE: myshelf.c
 * CONTENT: Shell program with integrated kernel-level functions. Final version.
 * COMPATIBILITY: POSIX (Linux, macOS, WSL(partial))
 * AUTHOR: Mickaël D. PERNET
 * ORIGINAL VERSION: July 2019
 * REFACTORED: 2026 (Documentation & English Translation)
 */

/* ---------- Libraries ---------- */
# include "myshelf.h"

/* ---------- Global Settings ---------- */
enum {
  MaxLigne = 1024,              // Max length of a command line
  MaxMot = MaxLigne / 2,        // Max number of words per line
  MaxDirs = 100,	            	// Max directories in PATH
  MaxPathLength = 512,		      // Max length of a file path
};
char * env;

/* ---------- Driver (Main) ---------- */
int main(int argc, char * argv[]){
  char pathname[MaxPathLength], prompt[255] = {};
  char *ligne, *pipe_status="nul", *mot[MaxMot], *mot8[MaxMot - 1], *dirs[MaxDirs];
  int i, tmp, etat, simupid = 0, mod = 0;

/* ----- Format Prompt ----- */
if (argc < 2 || !argv[1]) {
    env = getenv("PWD");
  } else {
    env = argv[1];
  }
  snprintf(prompt, sizeof(prompt), "%s$ ", env);

  /* ----- Split PATH copy into searchable directories ----- */
  decouper(strdup(getenv("PATH")), ":", dirs, MaxDirs);

  /* ----- Welcome Message ----- */
  if (argc < 3 || strcmp(argv[2], "already_init") != 0) {
      printf("\nWelcome to MyShelf (Final Version 2026)\n");
      printf("Integrated commands:\n");
      printf("\tcd\tNavigate directories (supports ., .., ~)\n");
      printf("\texit\tExit the shell\n");
      printf("\t>\tRedirections (1>, 2>, &>, >>, <)\n");
      printf("\t|\tPiping support\n\n");
  }
  
  /* ----- Main Shell Loop ----- */
  for(printf("%s",prompt); strcmp((ligne = readline("")), "exit") != 0 ; printf("%s", prompt)) {
    decouper(ligne, " ", mot, MaxMot);
    if (mot[0] == 0) continue;

    /* ----- Internal Command: cd ----- */
    if (strcmp(mot[0],"cd") == 0) cd(mot[1], env, dirs);

    /* ----- Count words in command ----- */
    int last_word = 0;
    while (mot[last_word] != 0) {
      last_word++;
    }

    /* ----- Process Execution Loop ----- */
    tmp = fork();               
    if (tmp < 0){
      perror("fork");
      continue;
    }

    /* ----- Parent Process ----- */
    if (tmp !=0) { 
      /* Check for Background execution (&) */
      if (strcmp(mot[(last_word -1)], "&") == 0) {
        ++simupid;
        printf("[%d] %d\n", simupid, tmp);
        continue;
      }
      else {
        /* Standard wait for foreground process */
        while(wait(0) != tmp);
        continue;
      }
    }

    /* ----- Child Process: Execution ----- */
    for(i = 0; (dirs[i] != 0); i++){
      mod = 0; // Reset modification flag for each path attempt

      /* Background mode reformatting */
      if (last_word > 0 && strcmp(mot[(last_word - 1)], "&") == 0) {
        char *cmd_save = (char *) calloc(255, 1);
        for (int j = 0; j < (last_word - 1); j++) {
          mot8[j] = mot[j];
          strcat(cmd_save, mot[j]);
          strcat(cmd_save, " ");
        } 
        mot8[last_word - 1] = NULL;
        
        mod = 1 + ifred(mot8, (last_word - 1));
        pipe_status = ifpipe(mot8, (last_word - mod));

        if(strcmp(pipe_status, "err") == 0) exit(-1);
        snprintf(pathname, sizeof(pathname), "%s/%s", dirs[i], mot8[0]);

        /* Execution tracking */
        int tmp2 = fork();
        assert(tmp2 != -1);
        if (tmp2 == 0) {
          execv(pathname, mot8);
          return -1;
        }
        wait(&etat);
        if (etat == 0){  
          fprintf(stderr, "[%d]+ Done\t\t\t\t%s\n", simupid, cmd_save);
          free(cmd_save);
          exit(0);
        }
        free(cmd_save);
      }
      /* Standard mode */
      else {
        mod += ifred(mot, last_word);
        for(int j = 0; j < (last_word-mod); j++) {
          mot8[j] = mot[j];
        }
        mot8[last_word - mod] = NULL;

        pipe_status = ifpipe(mot8, (last_word - mod));
        if(strcmp(pipe_status, "err") == 0) exit(-1);

        snprintf(pathname, sizeof(pathname), "%s/%s", dirs[i], mot8[0]);
        execv(pathname, mot8);
      }
    }

    /* If no execution succeeded */
    fprintf(stderr, "%s: command not found\n", mot[0]);
    exit(1);
  }

  printf("Bye\n");
  return 0;
}

