#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include <fcntl.h>
#include <sys/types.h>
#include <dirent.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#define ERR_ABRIC_PROC "Error! No se pudo abrir archivo proc/\n"
#define ERR_NOMBRE_PROCESO "Error! No se pudo obtener nombre del proceso con PID %s\n"
#define FORMATO_PID_NOMBRE "%s %s"
#define ERR_FORMATO_RUTA "Error! No se pudo formatear ruta\n"
#define MAX_LEN_NOMBRE_PROC 250

DIR *abrir_proc() {
    DIR *proc = opendir("/proc");

    if (!proc) {
        fprintf(stderr, ERR_ABRIC_PROC);
        return NULL;
    }

    return proc;
}

char *obtener_nombre(char *pid) {
    size_t len_ruta = strlen("/proc/") + strlen(pid) + strlen("/comm") + 1;
    char buffer_ruta[len_ruta];
    char *formato = "%s%s%s";
    int bytes_escritos = snprintf(buffer_ruta, len_ruta, formato, "/proc/", pid, "/comm");
    if (bytes_escritos < 0) {
        fprintf(stderr, ERR_FORMATO_RUTA);
        return NULL;
    }

    int fd_comm = open(buffer_ruta, O_RDONLY);
    if (fd_comm < 0) {
        fprintf(stderr, ERR_NOMBRE_PROCESO, pid);
        return NULL;
    }

    char *nombre = malloc(MAX_LEN_NOMBRE_PROC);
    ssize_t bytes_leidos = read(fd_comm, nombre, MAX_LEN_NOMBRE_PROC);
    if (bytes_leidos < 0) {
        fprintf(stderr, ERR_NOMBRE_PROCESO, pid);
        free(nombre);
        return NULL;
    }

    close(fd_comm);
    nombre[bytes_leidos] = '\0';
    return nombre;
}

void imprimir_procesos(DIR *procesos) {
    struct dirent *entry;
    
    while ((entry = readdir(procesos)) != NULL) {
        if (isdigit(entry->d_name[0])) {
            char *nombre_proceso = obtener_nombre(entry->d_name);

            if (nombre_proceso != NULL) {
                printf(FORMATO_PID_NOMBRE, entry->d_name, nombre_proceso);
            }
            free(nombre_proceso);
        }
    }
}

int main(void) {
    DIR *proc = abrir_proc();
    if (!proc) {
        return 1;
    }

    imprimir_procesos(proc);
    
    closedir(proc);
    return 0;
}
