#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>

#define NARGS 4
#define ERR_CNT_ARGUMENTOS "ERROR: se esperan dos argumentos\n"
#define ERR_FORK "Error al ejeutar fork\n"

void
liberar_memoria(char *linea[])
{
	for (int i = 1; i < NARGS + 1; i++) {
		free(linea[i]);
	}
}

bool
xargs(char *argv[])
{
	char *linea[NARGS + 2];
	linea[0] = argv[1];
	bool termino_leer = false;

	while (!termino_leer) {
		for (int i = 1; i < NARGS + 2; i++) {
			linea[i] = NULL;
		}

		int i = 1;
		ssize_t chars_leidos;
		size_t size = 0;

		while ((i <= NARGS) &&
		       (chars_leidos = getline(&linea[i], &size, stdin)) != -1) {
			linea[i][strlen(linea[i]) - 1] = '\0';
			i++;
		}

		if (i == 1) {
			liberar_memoria(linea);
			return true;
		}

		if (chars_leidos == -1) {
			free(linea[i]);
			linea[i] = NULL;
			termino_leer = true;
		}

		pid_t pid = fork();

		if (pid < 0) {
			fprintf(stderr, ERR_FORK);
			liberar_memoria(linea);
			return false;
		} else if (pid == 0) {
			execvp(argv[1], linea);
			exit(1);
		} else {
			wait((int *) 0);
			liberar_memoria(linea);
		}
	}
	return true;
}

int
main(int argc, char *argv[])
{
	if (argc != 2) {
		fprintf(stderr, ERR_CNT_ARGUMENTOS);
		return 1;
	}

	return (xargs(argv)) ? 0 : 1;
}
