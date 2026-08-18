# Practica

## Ping-Pong

Vamos a escribir un programa en C que use `fork(2)` y `pipe(2)` para enviar y recibir (ping-pong) un determinado valor entero (creado con random(3)), entre dos procesos.

El programa debe imprimir por pantalla la secuencia de eventos de ambos procesos, en el formato que se especifica a continuación:

```bash
$ ./pingpong
Hola, soy PID <x>:
  - IDs del primer pipe: [3, 4]
  - IDs del segundo pipe: [6, 7]

Donde fork me devuelve <y>:
  - getpid me devuelve: <?>
  - getppid me devuelve: <?>
  - valor random: <v>
  - envío valor <v> a través de fd=?

Donde fork me devuelve 0:
  - getpid me devuelve: <?>
  - getppid me devuelve: <?>
  - recibo valor <v> vía fd=?
  - reenvío valor en fd=? y termino

Hola, de nuevo PID <x>:
  - recibí valor <v> vía fd=?
```

Tips:

* Nótese que como las tuberías —pipes— son unidireccionales, se necesitarán dos para poder transmitir el valor en una dirección y en otra.

* Para obtener números aleatorios que varíen en cada ejecución del programa, se debe inicializar el PRNG (generador de números pseudo-aleatorios) mediante la función `srandom(3)` (típicamente con el valor de `time(2)`).

* Si `fork(2)` fallase, simplemente se imprime un mensaje por salida de error estándar (`stderr`), y el programa termina.

* Tener en cuenta el tipo de los valores de retorno para cada una de las syscalls/funciones de libc a utilizar (por ejemplo: `random(3)`)

* Utilizar `wait(2)` con el único propósito de no dejar al proceso hijo en estado zombie.

* No se puede utilizar ninguna función similar a sleep(3) para sincronizar a los procesos.

Llamadas al sistema: `fork(2)`, `pipe(2)`, `wait(2)`, `getpid(2)`, `getppid(2)`.

___

## Explicación de Cada Programa

### `pingpong.c`

Empezando por el `main`, solo hay una llamada a la función `pingpong`, la cual contiene la lógica del algoritmo.

En la función `pingpong`, primero generamos un número aleatorio usando la breve función `generar_aleatorio`. Luego, **inicializamos dos arreglos de enteros**, los cuales harán las veces de *file descriptors* (arreglos que permiten la comunicación entre dos procesos. En el extremo `fd[0]` se lee; en el extremos `fd[1]` se lee). También **inicializamos una variable** que va a contener el `pid` (process ID) del proceso.

Usamos la función `pipe(fd)` para que nuestros ordinarios **arreglos pasen a ser file descriptors**. Si al invocar a `pipe(fd)` esta nos devuelve `-1`, algo salió mal.

Luego de eso, hacemos los primeros tres prints:

1. Imprime un mensaje de saludo, mostrando el PID del proceso actual, el cuál se obtiene llamando a `getpid()`.

2. Imprime los IDs del primer pipe (el primer y segundo elemento).

3. Imprime los IDs del segundo pipe.

Luego, se crea un proceso hijo, que en primera instancia es identico al padre. Si el PID es -1, algo salió mal.

Bloque Proceso Padre (PID $\neq$ 0):
* Se imprime el PID que devuelve `fork()`, el PID que devuelve `getpid()` y el PID del proceso padre, obtenida con `getppid()`.

* Luego, cerramos los File Descriptors que no usamos: el padre no lee y el hijo no escribe.

* Imprimimos el valor random; usamos la función `write(fd, &contenido, sizeof(contenido))` para escribir en el file descriptor el contenido que queremos; imprimimos un mensaje avisando el envio de información.

* Casteamos a `void` la variable `bytes_escritos` para anular advertencias del compilador.

* Se ejecuta el hijo.

* [Ir a leer qué hace el hijo]

* Una vez terminó el hijo, se lee lo que fue enviado por en el file descriptor hijo -> padre `fd2[0]` y se imprime un mensaje.

* Fin.

Bloque Proceso Padre (PID $=$ 0):

* Imprime el mensaje 'Donde fork me devuelve 0:', seguido de su PID y el de su padre.

* El hijo cierra files descriptors que no usa: el padre no escribe y el hijo no lee (no lee de el file descriptor hijo -> padre, pero sí desde el fd del padre -> hijo).

* Creamos la variable `recibido`, donde se va a almacenar lo enviado por el padre. Esta variable se va a completar usando la función `read(fd, &recibido, sizeof(recibido))`, la cual deja en `recibido` lo que está en el extremo de lectura del file descriptor padre -> hijo `fd1[0]`. Ese valor se imprime.

* Luego, escribe el mismo valor en el file descriptor hijo -> padre `fd2[1]` e imprime un mensaje.

* El hijo termina con `exit(3)`, que significa que termina normalmente.

___

### `primes`

`main`: el programa, al ser ejecutado por la terminal, debe <u>recibir dos argumentos</u>:

$$ \underbrace{./primes}_{\text{Primer Argumento}} \underbrace{100}_{\text{Segundo Argumento}} $$

Si la **cantidad de argumentos es distinta a 2**, imprimimos mensaje y salimos.

Si no hay problema, se convierte a `int` el parametro. Luego, se crea un arreglo de enteros, el cuál hará las veces de file descriptor. Se llama a la función `pipe(fd)` para crear el file descriptor, validando el caso de error.

Luego, se llama a `fork()` para crear un proceso hijo. En el caso de que el PID devuelto por `fork()` sea `1`, algo salió mal.

<u>Rama ejecutada por padre (`else`):</u>

* Cierra extremo de lectura.

* Escribe en el extremo de escritura del file descriptor `fd[1]` los números del 2 al $n$ inclusive, los cuales iremos filtrando.

* Se cierra extremo de escritura y espera a que se termine de ejecutar el proceso hijo.

<u>Rama ejecutada por hijo ($\texttt{pid = 0}$):</u>

* Se cierra extremo de escritura.

* Se llama a `primes`, pasandole el extremo de lectura del fd.

`filtro`:

* Al ser una función recursiva, es preciso tener un **caso base**. Este caso se va a dar cuando *no queden números en el `fd`*, es decir, cuando `read` devuelve que leyó 0 bytes.

* La variable `n`, va a contener el último número leido. Este, a su vez, va a ser impreso como un primo.

* Creamos un arreglo y lo convertimos en `fd`, haciendo la respectiva validación.

* Creamos proceso hijo:
  * Caso $\texttt{pid = -1}$: error: imprimimos mensaje informativo y salimos.

  * Caso $\texttt{pid } \neq \texttt{ 0}$ (padre): 

    * Cerramos el extremo de lectura de `fd2`.

    * Iteramos todos los números escritos en el `fd` que le fue pasado por parametro a la función. Solo serán escritos en el `fd2` aquellos que no sean divisibles por `n`.

    * Cerramos extremo de escritura.

    * Esperamos que el hijo termine.

  * Caso $\texttt{pid = 0}$ (hijo):
  
    * Cerramos el extremo de escritura de `fd2`.

    * Llamamos recursivamente a `filtro`, pasandole el extremo de lectura del `fd2`.

___

### xargs

Al inicio se define la constante global `NARGS`, la cual va a indicar la cantidad de elementos que contiene como máximo cada linea a imprimir.

Se valida que se ingresen dos y solo dos argumentos (el /xargs y un *comando*).

Para que `execvp` pueda ser ejecutado, al arreglo `lineas` se le pone como primer elemento el archivo a ejecutar (el *comando*) y como último elemento un `NULL`. El resto de las lineas son contenido a escribir.

Se inicializan todas las líneas (menos la primera) con `NULL`.

Luego, mientras halla caracteres por leer, usamos la función `getline` para guardar en `lineas[i]` la linea leida, añadiendo también el caracter de fin de línea. El ciclo termina cuando la cantidad de caracteres leidos sea 0. Si no se leyó nada, se sale de la función.

Luego, se crea un proceso hijo. Este proceso hijo se encarga que llamar a `execvp` con los parametros pertinentes; el padre espera a que el hijo termine con éxito y se encarga de liberar la memoria alocada; en caso de error (PID = -1), se imprime un mensaje por la salida estandar y termina el programa.

___

### find

Lo primero que se hace en el `main` es abrir el directorio actual, usando la función `opendir`. Si `opendir` es `NULL`, imprimimos un mensaje y salimos.

Luego, se inicia un buffer (el cual va a contener la ruta de un directorio o archivo a imprimir).

Dependiendo del caso, se pueden ejecutar tres cosas:

1. Argumentos recibidos == 2: se buscar la aprición del segundo parametro de `argv`, pero distinguiendo mayusculas.

2. Argumentos recibidos == 3: si el argumento de `argv` en la posición `1` no es `-i`, ocurre un error. En otro caso, se buscan todas las apariciones de `argv[2]` en los subdirectorios de la carpeta actual, obviando mayusculas.

3. Otro caso: error.

Cuando se termina de ejecutar cualquiera de los tres casos, se cierra el directorio actual y se devuelve 0.

`find()`:

Como la función es recursiva, necesita de un caso base. Este es: si el directorio actual es `NULL`, salí.

En otro caso, mientras hallar archivos a leer en el directorio pasado por parametro a `readdir`, se hace uso de la función `snprintf` para escribir en `nueva_ruta` la ruta formateada.

Si se encuentra la subcadena `objetivo` en el nombre del archivo, se imprime la ruta (se hace uso de un `+ 1` para ignorar la / inicial).

Si el archivo es de tipo directorio y no es `.` ni `..`, se abre dicho subdirectorio, realizando las comprobaciones pertinentes para llamar a la función `find` con este subdirectorio.
