#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#define ERR_PIPE "No se pudo crear pipe!\n"
#define ERR_FORK "Error al crear proceso hijo!\n"

long
generar_aleatorio(void)
{
	srandom((unsigned int) time(NULL));
	return random();
}

void
pingpong(void)
{
	// Genero numero random
	long n_aleatorio = generar_aleatorio();

	int fd1[2];  // Padre -> Hijo
	int fd2[2];  // Hijo -> Padre
	pid_t pid;

	// Creo los pipes
	int id_pipe1 = pipe(fd1);
	int id_pipe2 = pipe(fd2);

	// Salimos si malio sal.
	if (id_pipe1 == -1 || id_pipe2 == -1) {
		fprintf(stderr, ERR_PIPE);
		return;
	}

	printf("Hola, soy PID %i:\n", getpid());
	printf("\t- IDs del primer pipe: [%i, %i]\n", fd1[0], fd1[1]);
	printf("\t- IDs del segundo pipe:  [%i, %i]\n\n", fd2[0], fd2[1]);

	pid = fork();

	if (pid < 0) {
		fprintf(stderr, ERR_FORK);
		return;
	} else if (pid == 0) {
		// Hijo
		printf("Donde fork me devuelve 0:\n");
		printf("\t- getpid me devuelve: %i\n", (int) getpid());
		printf("\t- getppid me devuelve: %i\n", (int) getppid());

		/*
		Cierro fd que el hijo no usa:
		- FD escritura Padre-Hijo.
		- FD lectura Hijo-Padre
		*/
		close(fd1[1]);
		close(fd2[0]);

		// Guarda en recibido lo que está en el fd de lectura Padre -> Hijo.
		long recibido;
		ssize_t bytes_leidos =
		        read(fd1[0], &recibido, sizeof(n_aleatorio));
		printf("\t- recibo valor %li vía fd=%i\n", recibido, fd1[0]);
		(void) bytes_leidos;

		// Respondo al padre
		ssize_t bytes_respuesta =
		        write(fd2[1], &recibido, sizeof(recibido));
		printf("\t- reenvío valor en fd=%i y termino\n\n", fd2[1]);
		(void) bytes_respuesta;

		exit(3);

	} else {
		// Padre
		printf("Donde fork me devuelve %i:\n", pid);
		printf("\t- getpid me devuelve: %i\n", (int) getpid());
		printf("\t- getppid me devuelve: %i\n", (int) getppid());

		/*
		Cerremos fd que no usamos si padre escribe al hijo:
		    * FD lectura padre
		    * FD escritura hijo
		*/
		close(fd1[0]);
		close(fd2[1]);

		printf("\t- valor random: %li\n", n_aleatorio);
		ssize_t bytes_escritos =
		        write(fd1[1], &n_aleatorio, sizeof(n_aleatorio));
		printf("\t- envío valor %li a través de fd=%i\n\n",
		       n_aleatorio,
		       fd1[1]);

		(void) bytes_escritos;  // Casteo a void para que el compilador no me rompa
		                        // las pelotas con variables no usadas.

		// Espero que el hijo termine
		int wstatus;
		int ret = wait(&wstatus);
		(void) ret;

		if (WIFEXITED(wstatus)) {
			long leido;
			ssize_t bytes_leidos =
			        read(fd2[0], &leido, sizeof(leido));
			printf("Hola, de nuevo PID %i:\n", (int) getpid());
			printf("\t- recibí valor %li vía fd=%i\n",
			       leido,
			       fd2[0]);  // Lee por extremo lectura.
			(void) bytes_leidos;
		}

		return;
	}
}

int
main(void)
{
	pingpong();
	return 0;
}