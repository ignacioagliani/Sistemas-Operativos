#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include <stdio.h>
#include <fcntl.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define ERR_PARAMETROS "Error! Cantidad de parametros invalida\n"
#define ERR_ABRIR_ORIGEN "Error! No se pudo abrir archivo origen\n"
#define ERR_OBTENER_LARGO "Error! No se pudo obtener largo archivo origen\n"
#define ERR_MAPEO "Error! No se pudo mapear archivo\n"
#define ERR_CREAR_DESTINO "Error! No se pudo crear archivo destino\n"
#define ERR_TRUNCAR "Error! No se pudo truncar el archivo al tamaño deseado\n"
#define ERR_SINCRONIZAR "Error! No se pudo sincronizar los cambios realizados en la region de memoria mapeada\n"

int abrir_archivo(char *ruta_archivo) {
    int fd = open(ruta_archivo, O_RDONLY);

    if (fd < 0) {
        fprintf(stderr, ERR_ABRIR_ORIGEN);
        return -1;
    }

    return fd;
}

long obtener_tamanio(int fd) {
    struct stat sb;

    if (fstat(fd, &sb) == -1) {
        fprintf(stderr, ERR_OBTENER_LARGO);
        return -1;
    }

    return (long)sb.st_size;
}

char *leer_memoria(int fd, size_t tamanio) {
    char *ptr_memoria = mmap(NULL, tamanio, PROT_READ, MAP_SHARED, fd, 0);

    if (ptr_memoria == MAP_FAILED) {
        fprintf(stderr, ERR_MAPEO);
        return NULL;
    }

    return ptr_memoria;
}

int crear_destino(char *nombre_destino) {
    int fd = open(nombre_destino, O_RDWR | O_CREAT | O_TRUNC, 0644);
    
    if (fd == -1) {
        fprintf(stderr, ERR_CREAR_DESTINO);
        return -1;
    }

    return fd;
}

char *obtener_memoria_destino(int fd, size_t tamanio) {
    if (ftruncate(fd, tamanio) == -1) {
        fprintf(stderr, ERR_TRUNCAR);
        return NULL;
    }

    char *destino = mmap(NULL, tamanio, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (destino == MAP_FAILED) {
        fprintf(stderr, ERR_MAPEO);
        return NULL;
    }

    return destino;    
}

bool copiar_memoria_destino(char *destino, char *origen, size_t tamanio) {
    memcpy(destino, origen, tamanio);

    if (msync(destino, tamanio, MS_SYNC) == -1) {
        fprintf(stderr, ERR_SINCRONIZAR);
        return false;
    }

    return true;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, ERR_PARAMETROS);
        return 1;
    }

    int fd_origen = abrir_archivo(argv[1]);
    if (fd_origen < 0) {
        return 1;
    }

    long tamanio_origen = obtener_tamanio(fd_origen);
    if (tamanio_origen < 0) {
        close(fd_origen);
        return 1;
    }
    size_t tamanio = (size_t)tamanio_origen;

    char *origen = leer_memoria(fd_origen, tamanio);
    if (origen == NULL) {
        close(fd_origen);
        return 1;
    }

    int fd_destino = crear_destino(argv[2]);
    if (fd_destino < 0) {
        munmap(origen, tamanio);
        close(fd_origen);
        return 1;
    }
 
    char *destino = obtener_memoria_destino(fd_destino, tamanio);
    if (destino == NULL) {
        munmap(origen, tamanio);
        close(fd_origen);
        close(fd_destino);
        return 1;
    }

    bool se_pudo_copiar = copiar_memoria_destino(destino, origen, tamanio);
    if (!se_pudo_copiar) {
        munmap(origen, tamanio);
        munmap(destino, tamanio);
        close(fd_origen);
        close(fd_destino);
        return 1;
    }

    munmap(origen, tamanio);
    munmap(destino, tamanio);
    close(fd_origen);
    close(fd_destino);

    return 0;
}
