#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
 
#define MAX_INPUT   1024
#define MAX_ARGS    64
#define PROMPT      "\033[1;32mmonshell\033[0m> "
 
/* =============================================
   BUILTIN : cd
   Changer de répertoire courant
   ============================================= */
int builtin_cd(char **args)
{
    if (args[1] == NULL)
    {
        // Sans argument -> aller dans HOME
        char *home = getenv("HOME");
        if (home == NULL || chdir(home) != 0)
        {
            perror("monshell: cd");
            return 1;
        }
    }
    else
    {
        if (chdir(args[1]) != 0)
        {
            perror("monshell: cd");
            return 1;
        }
    }
    return 0;
}
 
/* =============================================
   BUILTIN : pwd
   Afficher le répertoire courant
   ============================================= */
int builtin_pwd(char **args)
{
    (void)args; // pas utilisé
    char cwd[MAX_INPUT];
    if (getcwd(cwd, sizeof(cwd)) != NULL)
        printf("%s\n", cwd);
    else
        perror("monshell: pwd");
    return 0;
}
 
/* =============================================
   BUILTIN : exit
   Quitter le shell
   ============================================= */
int builtin_exit(char **args)
{
    int code = 0;
    if (args[1] != NULL)
        code = atoi(args[1]);
    printf("Au revoir!\n");
    exit(code);
}
 
/* =============================================
   BUILTIN : help
   Afficher les commandes disponibles
   ============================================= */
int builtin_help(char **args)
{
    (void)args;
    printf("\033[1;34m=== MonShell - Commandes builtins ===\033[0m\n");
    printf("  cd [dossier]  - Changer de répertoire\n");
    printf("  pwd           - Afficher le répertoire courant\n");
    printf("  help          - Afficher cette aide\n");
    printf("  exit [code]   - Quitter le shell\n");
    printf("Toutes les autres commandes sont lancées via le système.\n");
    return 0;
}
 
/* =============================================
   Vérifier si la commande est un builtin
   Retourne 1 si exécuté, 0 sinon
   ============================================= */
int execute_builtin(char **args)
{
    if (strcmp(args[0], "cd")   == 0) return builtin_cd(args),   1;
    if (strcmp(args[0], "pwd")  == 0) return builtin_pwd(args),  1;
    if (strcmp(args[0], "exit") == 0) return builtin_exit(args), 1;
    if (strcmp(args[0], "help") == 0) return builtin_help(args), 1;
    return 0; // pas un builtin
}
 
/* =============================================
   Exécuter une commande externe
   fork() + execvp() + wait()
   ============================================= */
void execute_external(char **args)
{
    pid_t pid = fork();
 
    if (pid < 0)
    {
        perror("monshell: fork");
    }
    else if (pid == 0)
    {
        // Processus enfant : exécuter la commande
        if (execvp(args[0], args) == -1)
        {
            fprintf(stderr, "monshell: %s: commande introuvable\n", args[0]);
            exit(127);
        }
    }
    else
    {
        // Processus parent : attendre l'enfant
        int status;
        waitpid(pid, &status, 0);
    }
}
 
/* =============================================
   Découper la ligne en tokens (mots)
   Retourne le nombre d'arguments
   ============================================= */
int parse_line(char *line, char **args)
{
    int count = 0;
    char *token = strtok(line, " \t\n");
 
    while (token != NULL && count < MAX_ARGS - 1)
    {
        args[count++] = token;
        token = strtok(NULL, " \t\n");
    }
    args[count] = NULL; // terminer le tableau par NULL
    return count;
}
 
/* =============================================
   MAIN - Boucle REPL principale
   ============================================= */
int main(void)
{
    char  input[MAX_INPUT];
    char *args[MAX_ARGS];
 
    printf("\033[1;34mBienvenue dans MonShell! Tapez 'help' pour l'aide.\033[0m\n");
 
    while (1)
    {
        // 1. Afficher le prompt
        printf(PROMPT);
        fflush(stdout);
 
        // 2. Lire la commande (gérer Ctrl+D = EOF)
        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            printf("\nAu revoir!\n");
            break;
        }
 
        // 3. Ignorer les lignes vides
        if (input[0] == '\n')
            continue;
 
        // 4. Parser la ligne en arguments
        int argc = parse_line(input, args);
        if (argc == 0)
            continue;
 
        // 5. Exécuter : builtin d'abord, sinon commande externe
        if (!execute_builtin(args))
            execute_external(args);
    }
 
    return 0;
}
