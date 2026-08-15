#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#define ERR_CANT_ARGUMENTOS "Error! Cantidad de Argumentos Invalida\n"
#define ERR_FLAG_INVALIDA "Error! La Flag no es Valida\n"
#define ERR_ABRIR_DIRECTORIO "Error! No se pudo abrir directorio\n"
#define ERR_FD "Error! No se pudo obtener fd\n"
#define FLAG_ESPERADA "-i"  // No distingue mayusculas

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>

void find(char* ruta_acumulada, DIR *dir_actual, const char* objetivo, char* (*buscar_subcadena)(const char*, const char*)) {
    if (dir_actual == NULL) {
        return;
    }
    
    struct dirent *entry;
    while ((entry = readdir(dir_actual)) != NULL) {
        char nueva_ruta[PATH_MAX];
        int bytes_escritos = snprintf(nueva_ruta, PATH_MAX, "%s/%s", ruta_acumulada, entry->d_name);
        (void)bytes_escritos;

        if (buscar_subcadena(entry->d_name, objetivo) != NULL) {
            printf("%s\n", nueva_ruta + 1);
        }

        if (entry->d_type == DT_DIR && strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
            int fd_padre = dirfd(dir_actual);
            if (fd_padre < 0) {
                fprintf(stderr, ERR_FD);
                return;
            }

            int fd_sub_dir = openat(fd_padre, entry->d_name, O_RDONLY | O_DIRECTORY);
            if (fd_sub_dir < 0) {
                fprintf(stderr, ERR_FD);
                return;
            }

            DIR *sub_dir = fdopendir(fd_sub_dir);
            find(nueva_ruta, sub_dir, objetivo, buscar_subcadena);

            if (sub_dir != NULL) {
                closedir(sub_dir);
            }
        }
    }
}

int main(int argc, char *argv[]) {
    DIR *dir_actual = opendir(".");

    if (!dir_actual) {
        fprintf(stderr, ERR_ABRIR_DIRECTORIO);
        return 1;
    }

    char buffer[PATH_MAX] = "";
    if (argc == 2) {
        find(buffer, dir_actual, argv[1], strstr);
    } else if (argc == 3) {
        if (strcmp(argv[1], FLAG_ESPERADA) != 0) {
            fprintf(stderr, ERR_FLAG_INVALIDA);
            return 1;
        }
        find(buffer, dir_actual, argv[2], strcasestr);
        // char* strstr(const char *cadena, const char *subcadena) 
    } else {
        fprintf(stderr, ERR_CANT_ARGUMENTOS);
        return 1;
    }

    closedir(dir_actual);
    return 0;
}
