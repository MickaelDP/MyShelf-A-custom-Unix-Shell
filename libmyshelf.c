/* * FILE: libmyshelf.c
 * CONTENT: Library functions for MyShelf Shell.
 * COMPATIBILITY: POSIX (Linux, macOS, WSL(partial))
 * AUTHOR: Mickaël D. PERNET
 * ORIGINAL VERSION: July 2019
 * REFACTORED: 2026 (Documentation & English Translation)
 */

# include "myshelf.h"

/* ---------- Global Variables ---------- */
int MaxPathLength = 512;

/* ---------- Functions ---------- */

/* * decouper: Tokenizes a string based on separators.
 * Returns the number of tokens found.
 */
int decouper(char * ligne, char * separ, char * mot[], int maxmot){
  int i = 0;
  /* Get the first token */
  mot[i] = strtok(ligne, separ);
  if (mot[i] == NULL) return 0;

  /* Continue tokenizing until NULL or limit reached */
  for(i = 1; mot[i - 1] != NULL; i++){
    if (i >= maxmot - 1){
      fprintf(stderr, "Error in 'decouper': too many tokens (max: %d)\n", maxmot);
      mot[i] = NULL;
      return i;
    }
    mot[i] = strtok(NULL, separ);
  }
  /* Returns the count of words (i - 1 because the last one was NULL) */
  return i - 1;
}

/* * cd: Custom directory navigation logic.
 * Handles symbols: '.', '..', and '~' while protecting /home root.
 */
void cd(char * path, char * env,  char * dirs[]) {
  char pathtemp[255];
  char * repertoire[128];

  /* Path reconstruction based on Unix symbols */
  decouper(path, "/", repertoire, 125);
  int maxR = 0;
  while (repertoire[maxR]) {
    maxR++;
  }

  if (!path) {
    strcpy(pathtemp, getenv("HOME"));
  }
  else if ((maxR == 1) && (strcmp (repertoire[0], "~") == 0)) {
    printf("~:\n");
    strcpy(pathtemp, getenv("HOME"));
  }
  else if ((maxR == 1) && (strcmp (repertoire[0], ".") == 0)) {
    strcpy(pathtemp, env);
  }
  else if ((maxR == 1) && (strcmp (repertoire[0], "..") == 0)) {
    strcpy(pathtemp, env);
    /* Root protection example */
    if (strcmp (pathtemp, "/home") == 0) {
        printf("Navigation above /home directory is restricted.\n");
    }
    else {
        char *ret = strrchr(pathtemp, '/');
        if (ret) {
            int end = strlen(pathtemp) - strlen(ret);
            pathtemp[end] = '\0';
        }
    }
  }
  else {
    /* Absolute or Relative path logic */
    if (path[0] == '/') {
      strcpy(pathtemp, "");
    }
    else {
      strcpy(pathtemp, env);
    }
    
    for (int rep=0; rep<maxR; rep++) {
      if ((rep == 0) && (strcmp (repertoire[rep], "~") == 0)) {
        strcpy(pathtemp, getenv("HOME"));
      }
      else if (strcmp(repertoire[rep], ".") ==0 ) {
        if (rep == maxR - 1) break;
        else continue;
      }
      else if (strcmp(repertoire[rep], "..") == 0) { 
        if (strcmp (pathtemp, "/home") == 0) {
          printf("Navigation above /home directory is restricted.\n");
          break;
        }
        else {
          char *ret = strrchr(pathtemp, '/');
          if (ret) {
            int end = strlen(pathtemp) - strlen(ret);
            pathtemp[end] = '\0';
          }
        }
      }
      else {
        strcat(pathtemp, "/");
        strcat(pathtemp, repertoire[rep]);
      }
    }
  }

  /* Verify directory existence before chdir */
  struct stat *buf = malloc(sizeof(struct stat)); 
  if (stat(pathtemp, buf) != 0) {
      printf("Directory does not exist!\n");
      free(buf); // Cleanup
      return;
  }

  int existential_test = S_ISDIR(buf->st_mode);
  free(buf); // Memory cleanup after check 

  if (existential_test) {
    chdir(pathtemp);
    char pathname[MaxPathLength];
    /* Attempt to restart shell in new directory */   
    for(int i = 0; dirs[i] != 0; i++){
      snprintf(pathname, sizeof pathname, "%s/myshelf", dirs[i]);
      execl(pathname, "myshelf", path, "already_init", NULL);
    }    
  }
  else {
    printf("Target is not a directory.\n");   
  }
}

/* * cutstr: Truncates a string at the first occurrence of a character.
 * Note: Returns a newly allocated string that MUST be freed.
 */
char * cutstr(char * str0, char chr_cut) {
    /* Allocate memory for the new string (+2 for safety/null terminator) */
    char * str = malloc(strlen(str0)+2);

    strcpy(str, str0);
    /* Locate the character to perform the cut */
    char * cut = strchr(str, chr_cut);

    if(cut == NULL) {
        /* Free the allocated memory before returning static error string */
        free(str);
        return "echec";
    } 
    /* Calculate the index and truncate the string */
    int i_cut = (int)( cut- str);
    str[i_cut] = '\0';

    return str;
}

/* * selectstr 
   Function to extract a substring between the first two occurrences of specific characters */
char * selectstr(char * str0, char chr_strt, char chr_end) {
    if (str0 == NULL) return "echec";

    char * str = malloc(strlen(str0)+2);
    if (str == NULL) return "echec";

    strcpy(str, str0);

    /* Start of selection */
    char * start_p = strchr(str, chr_strt);
    if(start_p == NULL) {
        printf("No occurrence of %c found\n", chr_strt);
        free(str);
        return "echec";
    } 
    int start = (int)(start_p - str) + 1;

    /* End of selection */
    char * end_p = strchr(str, chr_end);
    if(end_p == NULL) {
        printf("No occurrence of %c found\n", chr_end);
        free(str);
        return "echec";
    }
    int end = (int)(end_p - str);

    /* Extraction process */
    int read = start, rewrite = 0;
    while (read != end) {
        str[rewrite++] = str[read++];
    }
    str[rewrite] = '\0';
    return str; // The pointer is passed to the caller who MUST free it.
}


/* * ifpipe: Manages complex command piping.
 * Supports multi-stage piping by alternating between even and odd buffers.
 */
char * ifpipe(char * mot[], int last_word) {
  int chain = 0;
  for(int simp_pipe = 0; simp_pipe<last_word; simp_pipe++){
    if(strcmp(mot[simp_pipe], "|") == 0) {

      /* ----- initial pipe -----
         Preparing the first communication channel */
      int initial_pipe[2];
      if(pipe(initial_pipe)== -1) {
        fprintf(stderr, "Error: initial_pipe creation failed\n");
        return "err";
      }
      int multi_pipe = 0;

      /* ----- locate other "|" -----
         Detecting if additional pipes exist in the command line */
      for(int j = simp_pipe+1; j<last_word; j++){
        if(strcmp(mot[j], "|") == 0) {
          multi_pipe = j;
          break;
        }
      }

      /* ----- left side -----
         Reconstructing the command on the left side of the pipe */
      char * p_gauche[simp_pipe];
      char * part_p_gauche = (char *) malloc (40);
      strcat(strcat(part_p_gauche, "/bin"), mot[0]);
      for(int x = 0; x<simp_pipe; x++) {
        p_gauche[x] = mot[x];
      }
      p_gauche[simp_pipe] = NULL;

      /* ----- right side -----
         Reconstructing the command on the right side of the pipe */
      int right_side_size;
      if (multi_pipe == 0) {
        right_side_size = last_word - simp_pipe;
      }
      else {
        right_side_size = multi_pipe - simp_pipe;
      }
      char * p_droite[right_side_size];
      char part_p_droite[40] ="";
      strcat(strcat(part_p_droite, "/bin/"), mot[(simp_pipe +1)]);
      int d = 0, end = 0;
      if (multi_pipe != 0) {
        end = multi_pipe;
      }
      else {
        end = last_word;
      }
      for(int x = (simp_pipe + 1); x < end; x++) {
        p_droite[d] = mot[x];
        d++;
      }
      p_droite[right_side_size-1] = NULL;


      /* ----- after side -----
         Handling remaining commands in case of multiple pipes */
      d = 0;
      int right_size;
      if (multi_pipe == 0) {
        right_size = 1;
      }
      else {
        right_size = last_word - multi_pipe;
      }
      char * reste[right_size];
      if (right_size > last_word) reste[0] = NULL;
      else if (right_size == 1) reste[0] = NULL;
      else {
        for(int x = multi_pipe + 1; x < last_word; x++) {
          reste[d] = mot[x];
          d++;
        }
        reste[right_size-1] = NULL;
      }

      /* ----- start pipe ----- 
         Forking for the first left-side process */
      int main = fork();
      int out_pipe = 0;
      if(main < 0){
        fprintf(stderr, "Error: fork failed during piping\n");
        return "err";
      }
      if(main == 0) {
        dup2(initial_pipe[1], STDOUT_FILENO);
        close(initial_pipe[0]); // Best practice: close unused end
        execv(part_p_gauche, p_gauche);
        printf("Error: Execution of the left-side command failed\n");
        return "err";
      }

      /* ----- multi pipe -----
         Handling the chaining logic if multiple pipes are present */
      int cross_pipe_even[2], cross_pipe_odd[2], even, odd;
      int last_word_reste;
      while (reste[0] != NULL) {
        /* Wait for previous child and prepare recursion variables */
        if((odd != 0) || (even !=0)) {
          wait(NULL);
          last_word_reste = 0;
          while (reste[last_word_reste] != NULL) {
            last_word_reste++;
          }

          simp_pipe = 0;
          for(int x=0; x < last_word_reste; x++) {
            if(strcmp(reste[x], "|") == 0 ) {
              simp_pipe = x;
              break;
            }
          }
      
          /* New right side reconstruction */
          char part_p_droite[40] ="";
          strcat(strcat(part_p_droite, "/bin/"), reste[0]); 
          int d = 0, end = 0;
          if (multi_pipe != 0) {
            end = simp_pipe;
          }
          else {
            end = last_word_reste;
          }
            
          for(int x = 0; x < end; x++) {
            p_droite[d] = reste[x];
            d++;
          }
          p_droite[(end-simp_pipe-1)] = NULL;

          /* New 'after' side */ 
          d = 0;
          int right_size = last_word_reste - simp_pipe;
          for(int x = simp_pipe + 1; x < last_word_reste + 1; x++) {
            reste[d] = reste[x];
            d++;
          }
          reste[(right_size - 1)] = NULL;
        }

        /* ----- chained pipe implementation -----
           Modulo logic to alternate between even/odd pipes */
        if ((chain == 0) && (main != 0)) {
          if(pipe(cross_pipe_odd)== -1) {
            fprintf(stderr, "Error: cross_pipe_odd creation failed\n");
            return "err";
          }
          wait(NULL);
          chain ++;
          out_pipe = 1;
          odd = fork();
          if(odd < 0){
            fprintf(stderr, "Error: fork failed at pipe level\n");
            return "err";
          }
          dup2(initial_pipe[0],STDIN_FILENO);
          close(initial_pipe[1]);
          close(initial_pipe[0]);
          if(odd == 0) {
            dup2(cross_pipe_odd[1], STDOUT_FILENO);
            execv(part_p_droite,p_droite);
            printf("Error: execution of the right-hand part of initial_pipe failed\n");
            return "err";
          }
        }
        else if ((chain % 2) == 0) {
          if(pipe(cross_pipe_odd)== -1) {
            fprintf(stderr, "Error: cross_pipe_odd creation failed\n");
            return "err";
          }
          chain ++;
          out_pipe = 1;
          odd = fork();
          if (odd < 0) {
            fprintf(stderr, "Error: fork failed at pipe level\n");
            return "err";
          }
          dup2(cross_pipe_even[0], STDIN_FILENO);
          close(cross_pipe_even[1]);
          close(cross_pipe_even[0]);
          if(odd == 0) {
            dup2(cross_pipe_odd[1], STDOUT_FILENO);
            execv(part_p_droite,p_droite);
            printf("Error: execution of the right-hand part of initial_pipe failed\n");
            return "err";
          }
        } 
        else if ((chain % 2) == 1) {
          if(pipe(cross_pipe_even)== -1) {
            fprintf(stderr, "Error: cross_pipe_even creation failed\n");
            return "err";
          }
          chain++;
          out_pipe = 2;
          even = fork();
          if (even < 0) {
            fprintf(stderr, "Error: fork failed at pipe level\n");
            return "err";
          }
          dup2(cross_pipe_odd[0], STDIN_FILENO);
          close(cross_pipe_odd[1]);
          close(cross_pipe_odd[0]);
          if(even == 0) {
            dup2(cross_pipe_even[1], STDOUT_FILENO);
            execv(part_p_droite,p_droite);
            printf("Error: execution of the right-hand part of initial_pipe failed\n");
            return "err"; 
          }
        }
        else {
          printf("Error in pipe forks\n");
          return "err";
        }
      }

      /* ----- out pipe -----
       Final right-hand part and result output */
      if (out_pipe == 0) {
        dup2(initial_pipe[0], STDIN_FILENO);
        close(initial_pipe[1]);
        close(initial_pipe[0]);
      }
      else if (out_pipe == 1) {
        dup2(cross_pipe_odd[0], STDIN_FILENO);
        close(cross_pipe_odd[1]);
        close(cross_pipe_odd[0]);
      }
      else if (out_pipe == 2) {
        dup2(cross_pipe_even[0], STDIN_FILENO);
        close(cross_pipe_even[1]);
        close(cross_pipe_even[0]);
      }
      else return "err";
      execv(part_p_droite,p_droite);
      printf("Error: execution of the final right-hand part of the pipe failed\n");
      return "err";
    }
  }
  return "not";
}



/* * ifred: Handles standard and advanced I/O redirections.
 * Supports: >, >>, 2>, 2>>, &>, &>>, and <.
 */
int ifred(char * mot[], int last_word) {
  int mod=0, out1=0, out2=0, in=0, spec=0;
  for(int ldc = (last_word - 1); ldc > 0 ; ldc--){
    /* Output Redirection (> & 1>) */
    if ((strcmp(mot[ldc],">") == 0) || (strcmp(mot[ldc],"1>") == 0)) {
      if (freopen(mot[ldc+1], "w", stdout) == NULL) printf("Error: Redirection > failed\n");
      else out1++;           
    }
    /* Append Redirection (>> & 1>>) */
    if ((strcmp(mot[ldc],">>") == 0) || (strcmp(mot[ldc],"1>>") == 0)) {
      if (freopen(mot[ldc+1], "a", stdout) == NULL) printf("Error: Redirection >> failed\n");
      else out1++;            
    }
    /* Standard Error Redirection (2>) */
    if (strcmp(mot[ldc],"2>") == 0) {
      if (freopen(mot[ldc+1], "w", stderr) == NULL) printf("Error: Redirection 2> failed\n");
      else out2++;
    }
    /* Standard Error Append (2>>) */
    if (strcmp(mot[ldc],"2>>") == 0) {
      if (freopen(mot[ldc+1], "a", stderr) == NULL) printf("Error: Redirection 2>> failed\n");
      else out2++;
    }
    /* Combined Output/Error Append (&>>) */
    if (strcmp(mot[ldc],"&>") == 0) {
      if ((freopen(mot[ldc+1], "w", stdout) == NULL) || (freopen(mot[ldc+1], "w", stderr) == NULL)) printf("Error: Combined redirection &> failed\n");
      else {
        out1++;
        out2++;
        spec++;
      }
    }
    /* Redirection &>> */
    if (strcmp(mot[ldc],"&>>") == 0) {
      if ((freopen(mot[ldc+1], "a", stdout) == NULL) || (freopen(mot[ldc+1], "a", stderr) == NULL)) printf("Error: Combined redirection &>> failed\n");
      else {
        out1++;
        out2++;
        spec++;
      }
    }
    /* Input Redirection (<) */
    if (strcmp(mot[ldc],"<") == 0) {
      if(freopen(mot[ldc+1], "r", stdin) == NULL) printf("Error: Redirection < failed\n");
      else in++;
    } 
  }

  /* Return flag modification based on redirects found */
  if (out1>0) mod += 2;
  if (out2>0) mod += 2;
  if (in>0) mod += 2;
  if (spec>0) mod -= 2;
  return mod;
}