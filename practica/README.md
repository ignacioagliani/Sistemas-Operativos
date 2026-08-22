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

## Primes

La criba de Eratóstenes (*sieve of Eratosthenes*) es un algoritmo milenario para calcular todos los números primos menores a un determinado número natural, \(n\).

Si bien la visualización del algoritmo suele hacerse “tachando” en una grilla, el concepto de criba (*sieve*: cedazo, tamiz, colador) debe hacernos pensar más en un filtro. En particular, puede pensarse en \(n\) filtros apilados, donde el primero filtra los enteros múltiplos de **2**, el segundo los múltiplos de **3**, el tercero los múltiplos de **5**, y así sucesivamente.

Si modelásemos cada filtro como un proceso, y la transición de un filtro al siguiente mediante tuberías (*pipes*), se puede implementar el algoritmo con el siguiente pseudo-código:

```text
p := <leer valor de pipe izquierdo>

imprimir p // asumiendo que es primo

mientras <pipe izquierdo no cerrado>:
    n = <leer siguiente valor de pipe izquierdo>
    si n % p != 0:
        escribir <n> en el pipe derecho
```

> **Nota:** El único proceso que es distinto es el primero, que tiene que simplemente generar la secuencia de números naturales de `2` a `n` (no tiene lado izquierdo).

---

### Requisitos

#### Interfaz
El programa se debe ejecutar desde la línea de comandos con la siguiente interfaz:
```bash
\$ ./primes <n>
```
Donde `<n>` será un número natural mayor o igual a 2.

#### Detalles de Implementación
El código debe crear una estructura de procesos de tal manera que:
* **Generador inicial:** El primer proceso crea un proceso derecho, con el que se comunica mediante un pipe. Escribe en el pipe la secuencia de números de `2` a `n`, para a continuación cerrar el pipe y esperar la finalización del proceso derecho.
* **Procesos sucesivos:** Todos los procesos sucesivos aplican el pseudo-código mostrado anteriormente, con la salvedad de que son responsables de crear a su “hermano” derecho y la tubería (*pipe*) que los comunica.
* **Restricciones estrictas:**
  * Se debe utilizar **recursividad** para modelar la lógica de filtros. **NO** se aceptarán soluciones iterativas.
  * No se debe realizar ninguna clase de optimización que simplifique el algoritmo.
  * Se debe poder ejecutar correctamente el programa con un $N \ge 10000$.
  * Debe compilar **sin warnings**.

#### Llamadas al sistema permitidas
* `fork(2)`
* `pipe(2)`
* `wait(2)`

---

#### Ejemplo de uso

```bash
\$ ./primes 35
primo 2
primo 3
primo 5
primo 7
primo 11
primo 13
primo 17
primo 19
primo 23
primo 29
primo 31
```

## Xargs

La utilidad `xargs(1)` permite ejecutar un binario una o más veces pasándole como argumentos los elementos leídos desde la entrada estándar. Los argumentos suelen estar separados por un delimitador como el espacio o el `\n`.

Por ejemplo, si se invoca:

```bash
\$ seq 10 | xargs -n 4 /bin/echo
```

El resultado será:

```text
1 2 3 4
5 6 7 8
9 10
```

El comando `seq(1)` genera una secuencia de números hasta N y `-n 4` le indica a `xargs` que tiene que empaquetar los argumentos leídos de a 4. Finalmente, por cada paquete ejecuta el comando `/bin/echo`. Esto sería equivalente a ejecutar manualmente:

```bash
\$ /bin/echo 1 2 3 4
\$ /bin/echo 5 6 7 8
\$ /bin/echo 9 10
```

---

### Requisitos

#### Interfaz
El programa se debe ejecutar desde la línea de comandos con la siguiente interfaz:
```bash
\$ ./xargs <comando>
```
Donde `<comando>` es un binario que no recibe argumentos extras en su invocación inicial (como por ejemplo `ls` o `echo`).

#### Detalles de Implementación
El código debe satisfacer estrictamente los siguientes puntos:

* **Lectura línea a línea:** Los argumentos se leen línea a línea, **nunca** separados por espacios (se recomienda usar la función `getline(3)`). Es necesario eliminar el carácter `\n` final para obtener el argumento limpio.
* **Manejo del Buffer:** Almacenar cuanto mucho `NARGS` argumentos en un buffer. Se debe asumir que el stream de datos de entrada podría ser “infinito”.
* **Empaquetado:** El tamaño del paquete viene definido por un valor entero positivo disponible en la macro `NARGS` (provista en el esqueleto del proyecto).
* **Paso de argumentos:** Siempre se pasan exactamente `NARGS` argumentos al comando ejecutado, exceptuando la última ejecución que puede contener menos.
* **Sincronización:** Se debe esperar siempre a que termine la ejecución del comando hijo actual antes de procesar el siguiente paquete.
* **Restricciones de diseño:** 
  * **NO** se deben utilizar pipes ni soluciones recursivas (debe ser iterativo).
  * Debe correr **sin pérdidas de memoria** (cero *memory leaks* en el reporte de `valgrind(1)`).
  * Debe compilar **sin warnings**.

#### Llamadas al sistema permitidas
* `fork(2)`
* `wait(2)`
* `execvp(3)`

---

### Ejemplo de uso

Asumiendo que `NARGS` está definido en `4`:

```bash
\$ seq 10 | ./xargs /bin/echo
1 2 3 4
5 6 7 8
9 10
```

## find

Se solicita escribir una versión muy simplificada de la utilidad `find(1)`. Esta herramienta acepta múltiples opciones en sistemas GNU/Linux, pero en este laboratorio se implementará únicamente la búsqueda por coincidencia de nombre.

### Sinopsis
```bash
\$ ./find [-i] <cadena>
```

* **Invocación estándar (`./find xyz`):** El programa buscará y mostrará por pantalla todos los archivos del directorio actual (y sus subdirectorios) cuyo nombre contenga o sea igual a `xyz`.
* **Invocación case-insensitive (`./find -i xyz`):** Realizará la misma búsqueda, pero sin distinguir entre mayúsculas y minúsculas.

---

### Ejemplo de Estructura y Salida

Si en el directorio actual se cuenta con la siguiente estructura:

```text
.
├── Makefile
├── find.c
├── xargs.c
├── antiguo
│   ├── find.c
│   ├── xargs.c
│   ├── pingpong.c
│   ├── basurarghh
│   │   ├── find0.c
│   │   ├── find1.c
│   │   ├── pongg.c
│   │   └── findddddddd.c
│   ├── planes.txt
│   └── pingpong2.c
├── antinoo.jpg
└── GNUmakefile
```

Los resultados de las distintas ejecuciones deben ser los siguientes (no importa el orden de impresión de los archivos dentro de un mismo directorio):

```bash
\$ ./find akefile
Makefile
GNUmakefile

\$ ./find Makefile
Makefile

\$ ./find -i Makefile
Makefile
GNUmakefile

\$ ./find arg
xargs.c
antiguo/xargs.c
antiguo/basurarghh

\$ ./find pong
antiguo/pingpong.c
antiguo/basurarghh/pongg.c
antiguo/pingpong2.c

\$ ./find an
antiguo
antiguo/planes.txt
antinoo.jpg

\$ ./find d.c
find.c
antiguo/find.c
antiguo/basurarghh/findddddddd.c
```

---

### Requisitos y Detalles Técnicas

* **Recursividad obligatoria:** Se debe utilizar recursividad para descender a los distintos subdirectorios.
* **Directorios especiales:** Nunca se debe descender a los directorios especiales `.` y `..` para evitar bucles infinitos.
* **Enlaces simbólicos:** No es necesario preocuparse por ciclos en enlaces simbólicos.
* **Estructura de directorio:** En el resultado de `readdir(3)`, se puede asumir que el campo `d_type` siempre está presente y es válido.
* **Abstracción de búsqueda:** La diferencia entre la búsqueda *case-sensitive* y *case-insensitive* (`-i`) se puede resolver limpiamente utilizando un **puntero a función** como abstracción (ver `strstr(3)` y `strcasestr(3)`).
* **Manejo de descriptores y apertura:**
  * Llamar a la función `opendir(3)` **una sola vez**, al principio del programa utilizando el argumento `"."`.
  * Para abrir subdirectorios, usar exclusivamente la función `openat(2)` con el flag `O_DIRECTORY` como precaución. No se permite realizar concatenación de cadenas para la apertura de subdirectorios.
  * Se permite concatenar cadenas únicamente para formatear y mostrar los paths resultantes por pantalla. No se debe usar memoria dinámica para esto; basta con un único buffer estático de longitud `PATH_MAX` (definido en `<limits.h>`).

#### Funciones de asistencia útiles
* `dirfd(3)`
* `fdopendir(3)`

#### Llamadas al sistema permitidas
* `openat(2)`
* `readdir(3)`

## cp

La syscall mmap permite mapear una región de los contenidos de un archivo a memoria, y acceder a los mismos directamente como si fuera un array de bytes. Si se utilizan los flags apropiados (MAP_SHARED, ver mmap(2)) los cambios en la memoria correspondiente al archivo se verán reflejados en el mismo.

Si bien el uso de las syscall de entrada y salida básicas es la implementación más común para cp, también es posible utilizar mmap para copiar archivos. La idea es crear un archivo nuevo, y mapear tanto el archivo origen como el destino a regiones de memoria distintas, luego copiar los datos en memoria de una región a la otra (por ejemplo, utilizando memcpy).

Implementar cp1, que debe tener la misma funcionalidad que cp0 pero implementada mediante mmap y memcpy.

Syscalls recomendadas: mmap(2), memcpy(2), open(2)

### Consigna `cp0`

cp (*copy*) es el comando de Unix que permite copiar archivos. La sintaxis toma como parámetros dos archivos regulares, y copia los contenidos del primero al segundo. Si el segundo archivo no existe, es creado; y si ya existía, sus contenidos se sobreescriben.

El uso de *cp* sin flags adicionales sólo permite copiar archivos regulares, aunque puede especificarse el flag `-r` para copiar directorios de manera recursiva. La implementación de *cp0* sólo tendrá en cuenta el caso de copiar archivos regulares.

Ejemplo:

```bash
$ cat archivo1
Sistemas Operativos, 1er cuatrimestre 2018
$ ls
archivo1 cp0
$ ./cp0 archivo1 archivo2
$ ls
archivo1 archivo2 cp0
$ cat archivo2
Sistemas Operativos, 1er cuatrimestre 2018
```

**Se pide:** Implementar cp0 que copia los contenidos de un archivo a otro. Utilizar para esta implementación las syscalls básicas de entrada y salida, esto es: open(2), read(2), write(2) y close(2).

**Pre-condición:** el archivo de origen existe y es regular. El archivo destino no existe.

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

Luego, se llama a `fork()` para crear un proceso hijo. En el caso de que el PID devuelto por `fork()` sea `-1`, algo salió mal.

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

Se valida que se ingresen dos y solo dos argumentos (el /xargs y un *comando*). Luego, se llama a la función `xargs`. Una vez esta termina de ejecutarse, si `xargs` devuelve `true` (salió bien), el `main` devuelve 0. Si algo salió mal, devuelve 1.

`xargs`:

Para que `execvp` pueda ser ejecutado, al arreglo `linea` se le pone como primer elemento el archivo a ejecutar (el *comando*) y como último elemento `NULL`. El resto de los espacios están destinados a los caracteres que se va a escribir en esa linea.

Después se inicia un ciclo, el cual va a terminar cuando no halla más lineas a leer por la entrada estandar. En este, se inicializan todas las líneas (menos la primera) con `NULL`.

Mientras `i` (la posición en el arreglo `linea`) sea menor o igual a `NARGS` (la máxima cantidad de lineas permitidas a escribir) y la cantidad de `chars_leidos` sea distinta a `-1` (se devuelve `-1` cuando se terminó de leer). En este ciclo, se remplaza el caracter de salto de linea `\n` por el de fin de linea `\0`. Por ejemplo, nos ponen `6\n`. Accedemos a la posición `i`. Luego accedemos a la ultima posicion `len - 1 = 2 - 1 = 1` y ponemos el caracter `\0`. Aumentamos `i`.

Si `i == 1` (no leyó ninguna linea), libera la memoria usada y sale con `true`.

Si `chars_leidos == -1`, libero la memoria en la posicion suguiente donde quedó la ultima palabra escrita, le asigno `NULL` y cambio el valor de `termino_leer`.

Desupués de esto, se crea un proceso hijo.

El proceso padre espera a que el hijo termine para liberar memoria.

El proceso hijo es remplazado por el proceso que surje de ejecutar el *comando* con los argumentos dados en la variable `linea`.

Si `pid == -1` hubo un error: se imprime un mensaje informativo, se libera memoria y devulve `false`.

___

### find

Lo primero que se hace en el `main` es abrir el directorio actual, usando la función `opendir`. Si `opendir` es `NULL`, imprimimos un mensaje y retornamos 1.

Luego, se inicia un buffer (el cual va a contener la ruta de un directorio o archivo a imprimir).

Dependiendo del caso, se pueden ejecutar tres cosas:

1. Argumentos recibidos == 2: se buscar la aprición del segundo parametro de `argv`, pero distinguiendo mayusculas.

2. Argumentos recibidos == 3: si el argumento de `argv` en la posición `1` no es `-i`, ocurre un error: se imprime mensaje por salida de error y devuelve `-1`. En otro caso, se buscan todas las apariciones de `argv[2]` en los subdirectorios de la carpeta actual, obviando mayusculas.

3. Otro caso: error; imprime mensaje por salida de error y devuelve `-1`.

Cerramos directorio y devolvemos 0.

`find()`:

Si el directorio actual es `NULL`, se imprime un mensaje por la salida de error y sale.

En otro caso, mientras hallar archivos a leer en el directorio pasado por parametro a `readdir`, se hace uso de la función `snprintf` para escribir en `nueva_ruta` la ruta formateada.

Si se encuentra la subcadena `objetivo` en el nombre del archivo, se imprime la ruta (se hace uso de un `+ 1` para ignorar la / inicial) y se usa el puntero a la función pasada por parametro para comparar.

Si el archivo es de tipo directorio y no es `.` ni `..` (para evitar recursividad infinita), se obtiene el `fd` del directorio padre (validando si falla). Esto lo hacemos para usar la función `openat`, el cual devuelve el file descriptor del subdirectorio (si sale bien). En caso de error, imprimimos un mensaje por la salida de error y salimos.

Obtenemos un puntero al subdirectorio usando la función `fdopendir` y el fd del subdirectorio y realizamos la llamada recursiva a `find`.

Por último, cerramos el subdirectorio si el puntero no es `NULL`.

___

## `cp.c`

Antes de codear:

* ¿Qué hace `mmap`? Es una syscall usada para *mapear* archivos en el espacio de memoria virtual del proceso.

* ¿Qué es *mapear*? Es asignar un archivo determinado a una región específica de la mamoria virtual del programa.

* ¿Cómo puedo usar esta información mapeada para lograr lo que pide el enunciado? A diferencia de las syscall `read` que lee el contenido del archivo, usando `mmap` le decís al programa: *che loco, el archivo arranca en la dirección 0xABCD123. Leelo ahí*.

Video que usé parcialmente para resolver ejercicio: https://www.youtube.com/watch?v=m7E9piHcfr4
Otra fuente: https://man7.org/tlpi/code/online/dist/mmap/mmcopy.c.html