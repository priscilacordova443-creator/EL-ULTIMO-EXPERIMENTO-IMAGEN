# El último experimento

Juego en C++ con SFML 3 hecho como **Proyecto Final de Programación I**.

Un científico queda atrapado en su laboratorio tras un experimento fallido. Para escapar debe
resolver un acertijo de código y luego cruzar un laberinto estilo Pac-Man, esquivando guardias,
recogiendo llaves y llegando a la salida antes de que se acabe el tiempo.

## Cómo se juega

1. **Acertijo:** se muestra un ciclo `for` distinto en cada partida. Escribe cuánto vale `total` al
   terminar y presiona ENTER. Solo hay **un intento**.
2. **Laberinto:** recoge las **3 llaves** (la salida se abre cuando las tienes todas), come los
   puntos para sumar puntaje y llega a la salida antes de que se agoten los **60 segundos**.
3. Tienes **3 vidas**. Si un guardia te atrapa pierdes una y vuelves al inicio con unos segundos
   de protección.

### Controles

| Tecla | Acción |
|---|---|
| W A S D o flechas | Mover al científico |
| ENTER | Comenzar / confirmar la respuesta |
| R | Jugar de nuevo (en la pantalla final) |
| ESC | Salir |

### Finales

| Final | Cómo se llega |
|---|---|
| 1. Terminal bloqueada | Responder mal el acertijo |
| 2. Se agotó el tiempo | Se acaban los 60 segundos |
| 3. Capturado | Perder las 3 vidas |
| 4. ¡Escapaste! (final bueno) | Con las 3 llaves, llegar a la salida |

## Requisitos

- Windows (probado en Windows 10/11).
- Compilador **g++ (MinGW-w64)** con soporte de C++17.
- **SFML 3.x** (probado con SFML 3.1.0, versión GCC 14.2.0 MinGW 64-bit).
  Descarga: https://www.sfml-dev.org/download.php
  > El código **no** es compatible con SFML 2.x: la API cambió.

## Cómo compilar y ejecutar

1. Descarga SFML 3.1.0 (GCC 14.2.0 MinGW 64-bit) y descomprímelo, por ejemplo en `C:\SFML`.
2. Abre una terminal en la carpeta del proyecto y compila (cambia `C:\SFML` por tu ruta):

```
g++ -std=c++17 juego.cpp -o juego -I "C:\SFML\include" -L "C:\SFML\lib" -lsfml-graphics -lsfml-window -lsfml-system
```

3. Copia los archivos `.dll` de `C:\SFML\bin` a la misma carpeta donde quedó `juego.exe`.
4. Ejecuta:

```
.\juego.exe
```

## Imágenes

Esta versión usa imágenes PNG de la carpeta `imagenes`, que debe estar **en la misma carpeta que
`juego.exe`** y se debe ejecutar el juego desde ahí:

```
imagenes/
  cientifico.png      guardia1.png   guardia2.png   guardia3.png   guardia4.png
  llave.png           puerta_cerrada.png   puerta_abierta.png
```

Si la carpeta no se encuentra, el juego avisa en la terminal y se dibuja con figuras, así que
sigue funcionando. Las imágenes se pueden reemplazar por otras usando los mismos nombres.

## Estructura del repositorio

```
juego.cpp     código fuente completo
imagenes/     imágenes del juego (científico, guardias, llave, puertas)
README.md     este archivo
.gitignore    archivos que no se suben (ejecutable, dll, configuración local)
```

## Programación orientada a objetos y algoritmos

| Clase | Responsabilidad |
|---|---|
| `Laberinto` | Guarda el mapa (matriz de caracteres) y los algoritmos sobre él |
| `Cientifico` | El jugador: posición, vidas, puntos y llaves |
| `Guardia` | Enemigo: posición y tipo (perseguidor o patrullero) |
| `Acertijo` | Genera el problema de código y calcula su respuesta |
| `Juego` | Controla estados, teclado, reglas, tiempo y dibujo |

- **Matrices:** mapa del laberinto, matriz de distancias y matriz de celdas visitadas.
- **Vector:** `vector<Guardia>` con los guardias.
- **Recursividad (DFS):** `explorar()` valida que desde el inicio se pueda llegar a las llaves y a la salida.
- **Iteración (BFS):** `calcularDistancias()` calcula la distancia a cada celda; los guardias siguen el camino más corto hacia el jugador.
- **Encapsulamiento:** atributos privados y métodos públicos en todas las clases.

Las constantes ajustables (tiempo, vidas, velocidades, puntos, llaves) están al inicio de `juego.cpp`.

## Créditos

Las imágenes fueron creadas específicamente para este proyecto.
