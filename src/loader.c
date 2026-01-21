#include <stdio.h>
#include <stdlib.h>
#include <argp.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#include "utils.h"

const char *foo() { return "I'm foo"; }
const char *bar() { return "I'm bar"; }

/* Program documentation. */
static char doc[] =
    "A simple program that loads a shared library and calls a function from it.";

/* A description of the arguments we accept. */
static char args_doc[] = "shared_library function1 [function2 ...]";

/* The options we understand. */
static struct argp_option options[] = {
    {0}};

/* Used by main to communicate with parse_opt. */
struct arguments
{
    char **args;
    int nb_args;
};

/* Parse a single option. */
static error_t parse_opt(int key, char *arg, struct argp_state *state)
{
    struct arguments *arguments = state->input;
    switch (key)
    {
    case ARGP_KEY_ARG:
        arguments->args = realloc(arguments->args, (state->arg_num + 1) * sizeof(char *));
        if (!arguments->args)
        {
            printf("Erreur d'allocation mémoire\n");
            exit(1);
        }
        arguments->args[state->arg_num] = arg;
        break;
    case ARGP_KEY_END:
        arguments->nb_args = state->arg_num;
        if (state->arg_num < 2)
            argp_usage(state);
        break;
    default:
        return ARGP_ERR_UNKNOWN;
    }
    return 0;
}

/* Our argp parser. */
static struct argp argp = {options, parse_opt, args_doc, doc, NULL, NULL, NULL};

typedef const char *(*func_t)();

int main(int argc, char **argv)
{
    struct arguments arguments = {0}; // Initialisation à zéro.
    arguments.args = NULL;

    // On envoie les arguments à arg_parse pour les parser
    argp_parse(&argp, argc, argv, 0, 0, &arguments);

    const char *library = arguments.args[0];

    void *handle = my_dlopen(library);
    if (!handle)
    {
        printf("my_dlopen a échoué pour %s\n", library);
        return EXIT_FAILURE;
    }

    for (int i = 1; i < arguments.nb_args; i++)
    {
        const char *func_name = arguments.args[i];

        func_t func = (func_t)my_dlsym(handle, func_name);
        if (!func)
        {
            printf("Symbole %s introuvable\n", func_name);
            continue;
        }

        const char *result = func();
        printf("Symbole trouvé : %s() la fonction renvoie : %s\n", func_name, result);
    }

    // Bonus 2
#if BONUS2
    printf("Bonus 2, using my_dlopen_embedded :\n");

    void *handle_emb = my_dlopen_embedded(argv[0]);

    for (int i = 1; i < arguments.nb_args; i++)
    {
        const char *func_name = arguments.args[i];

        func_t func = (func_t)my_dlsym(handle_emb, func_name);
        if (!func)
        {
            printf("Symbole %s introuvable\n", func_name);
            continue;
        }

        const char *result = func();
        printf("Symbole trouvé : %s() la fonction renvoie : %s\n", func_name, result);
    }
#endif

    free(arguments.args);
    return 0;
}
