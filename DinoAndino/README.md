# DINO ANDINO 🦖⛰️

Juego tipo "corredor infinito" en C para la terminal. Proyecto de **Programación I** (UDLA).

- **Integrantes:** Yasser Doumet y Ana Llumiquinga
- **Docente:** [COMPLETAR]

## De qué se trata

Un dinosaurio corre por la cordillera de los Andes. Hay que **saltar** cactus, piedras y cóndores que vuelan bajo, **agacharse** cuando un cóndor viene a la altura de la cabeza y **atrapar huevos** en el aire para ganar 25 puntos extra.
La velocidad aumenta con el puntaje y cada 700 puntos el juego pasa de día a noche, con luna y estrellas.
Los 5 mejores puntajes se guardan con el nombre del jugador en `records.txt`.

## Controles

| Tecla | Acción |
|---|---|
| `ESPACIO`, `W` o flecha arriba | Saltar |
| `S` o flecha abajo | Agacharse (en el aire: caer rápido) |
| `P` | Pausa |
| `Q` | Volver al menú |

## Compilar y ejecutar

En macOS / Linux:

```bash
gcc -std=c11 -Wall dino.c -o dino
```

```bash
./dino
```

En Windows (MinGW, Dev-C++ o VS Code), en Windows 10 u 11:

```bash
gcc -std=c11 -Wall dino.c -o dino.exe
```

```bash
dino.exe
```

La ventana de la terminal debe medir por lo menos **79 columnas x 24 filas (el tamaño normal de la Terminal ya sirve)**; si es más pequeña, el juego avisa al iniciar.

## Cómo está hecho (para la exposición)

1. **Pantalla en memoria:** la matriz `pantalla[ALTO][ANCHO]` guarda cada carácter, y `colorCelda` guarda su color. Cada cuadro se dibuja todo en memoria y luego se imprime de una sola vez con `fwrite`, para que la imagen no parpadee.
2. **Dibujos (sprites):** cada figura es un arreglo de cadenas, una por fila. La función `dibujar()` los copia a la pantalla y trata los espacios como transparentes.
3. **Bucle del juego** (`jugar()`), unas 30 veces por segundo:
   leer teclas → mover el mundo → sumar puntaje → dibujar → esperar 33 ms.
4. **Física del salto:** al saltar, `velocidadY = 1.1`. En cada cuadro `altura += velocidadY` y `velocidadY -= GRAVEDAD`, así el dinosaurio sube, se frena y cae.
5. **Choques:** al dibujar un obstáculo se marca la matriz `choque`. Si algún carácter del dinosaurio cae en una celda marcada, el dinosaurio pierde. Se compara carácter por carácter, no con rectángulos, por eso el choque es preciso.
6. **Obstáculos:** se guardan en arreglos paralelos (`obsActivo`, `obsTipo`, `obsX`, `obsY`). La separación mínima entre obstáculos crece con la velocidad, para que siempre se puedan saltar.
7. **Fondo con profundidad:** las montañas avanzan a un cuarto de la velocidad del suelo, lo que da sensación de distancia (efecto *parallax*).
8. **Teclado sin Enter:** en Windows se usa `_kbhit()` y `_getch()` de `conio.h`. En Mac y Linux se configura la terminal con `termios` para leer teclas al instante. Las directivas `#ifdef _WIN32` eligen el código correcto al compilar.
9. **Récords:** se leen y se escriben en `records.txt` con `fscanf` y `fprintf`. Para insertar un nuevo récord, se busca su puesto y se corren los demás hacia abajo.

Temas de la materia que se usan: arreglos y matrices, arreglos paralelos, cadenas, funciones con prototipos, ciclos, condicionales, `switch`, archivos y números aleatorios con `rand()`.
