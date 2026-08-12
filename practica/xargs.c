#define _DEFAULT_SOURCE
#define NARGS 4
#define ERR_CNT_ARGUMENTOS "ERROR: se esperan dos argumentos\n"
#define ERR_FORK "Error al ejeutar fork\n"

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, ERR_CNT_ARGUMENTOS);
        return 1;
    }

    while (true) {
        char* lineas[NARGS + 2];
        lineas[0] = argv[1];
        lineas[NARGS+1] = NULL;

        for (int i = 1; i <= NARGS; i++) {
            lineas[i] = NULL;
        }

        int i = 1;
        ssize_t nread;
        size_t size = 0;
        int cant_leidas = 0;

        while ((nread = getline(&lineas[i], &size, stdin)) != -1) {
            lineas[i][strlen(lineas[i]) - 1] = 0;

            if (i == NARGS) {
                break;
            }
            i++;
            cant_leidas++;
        }

        if (cant_leidas == 0) {
            return 0;
        }

        pid_t pid = fork();

        if (pid < 0) {
            fprintf(stderr, ERR_FORK);
            return 1;
        } else if (pid == 0) {
            execvp(argv[1], lineas);
            exit(3);
        } else {
            wait((int *) 0);

            for (int i = 1; i <= NARGS; i++) {
                free(lineas[i]);
            }

        }
    }

    return 0;
}
