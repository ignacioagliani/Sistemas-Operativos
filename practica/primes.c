#define _DEFAULT_SOURCE
#define ERR_CANT_ARGUMENTOS "Error: cantidad de argumentos inválida!\n"
#define MSG_ERR_CREAR_PIPE "Error: no se creó pipe\n"
#define MSG_ERR_FORK "Error en la invocacion a fork()\n"

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

void filtro(int fd) {
    int n_padre;
    ssize_t bytes_leidos = read(fd, &n_padre, sizeof(n_padre));

    if (bytes_leidos == 0) {
        return;
    }

    printf("primo %d\n", n_padre);
    
    int fd2[2];

    if (pipe(fd2) == -1) {
        fprintf(stderr, MSG_ERR_CREAR_PIPE);
        return;
    }

    pid_t pid = fork();

    if (pid == -1) {
        fprintf(stderr, MSG_ERR_FORK);
        return;
    } else if (pid == 0) {
        // Hijo
        close(fd2[1]);

        filtro(fd2[0]);
    } else {
        // Padre
        close(fd2[0]);
        
        int leido;
        ssize_t bytes_leidos = read(fd, &leido, sizeof(leido));
        while (bytes_leidos != 0) {
            
            if (leido % n_padre != 0) {
                ssize_t bytes_escritos = write(fd2[1], &leido, sizeof(leido));
                (void)bytes_escritos;
            }

            bytes_leidos = read(fd, &leido, sizeof(leido));
        }
        close(fd2[1]);

        wait((int *) 0);
    }
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, ERR_CANT_ARGUMENTOS);
        return 1;
    }

    int n = atoi(argv[1]);
    int fd[2];

    if (pipe(fd) == -1) {
        fprintf(stderr, MSG_ERR_CREAR_PIPE);
        return 1;
    }

    pid_t pid = fork();

    if (pid == -1) {
        fprintf(stderr, MSG_ERR_FORK);
        return 1;
    } else if (pid == 0) {
        // Hijo
        close(fd[1]);

        filtro(fd[0]);
    } else {
        // Padre
        close(fd[0]);

        for (int i = 2; i <= n; i++) {
            ssize_t bytes_escritos = write(fd[1], &i, sizeof(i));
            (void)bytes_escritos;
        }

        close(fd[1]);

        wait((int *) 0);
    }

    return 0;
}
