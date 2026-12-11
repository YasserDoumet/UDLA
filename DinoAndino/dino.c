// DINO ANDINO - Juego tipo "corredor infinito" en la terminal
// Programacion I - Proyecto: recrear un juego
// Integrantes: Yasser Doumet y Ana Llumiquinga
//
// Un dinosaurio corre por los Andes. Hay que saltar cactus y piedras,
// agacharse para esquivar condores y recoger huevos para ganar puntos extra.
// La velocidad aumenta con el puntaje y cada 700 puntos cambia el dia/noche.
// Los 5 mejores puntajes se guardan en el archivo records.txt
//
// Compilar en macOS / Linux:  gcc -std=c11 -Wall dino.c -o dino     y luego ./dino
// Compilar en Windows:        gcc -std=c11 -Wall dino.c -o dino.exe y luego dino.exe

#define _DEFAULT_SOURCE   // para usleep en Linux (en Mac y Windows no hace nada)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <unistd.h>
#include <termios.h>
#include <signal.h>
#include <sys/ioctl.h>
#endif

// ======================= constantes del juego =======================
#define ANCHO 78          // columnas de la pantalla del juego
#define ALTO 22           // filas de la pantalla del juego
#define SUELO 19          // fila donde el dinosaurio apoya las patas
#define DINO_X 6          // columna fija del dinosaurio
#define MAX_OBS 6         // maximo de obstaculos al mismo tiempo
#define MAX_HUEVOS 3
#define MAX_NUBES 4
#define MAX_ESTRELLAS 14
#define MAX_REC 5         // cantidad de records guardados
#define LARGO_FONDO 240   // largo del dibujo de montanas y del suelo (se repite)
#define MS_CUADRO 33      // milisegundos por cuadro (unos 30 cuadros por segundo)

#define GRAVEDAD 0.08f
#define FUERZA_SALTO 1.1f
#define CUADROS_AGACHADO 14

// tipos de obstaculo
#define CACTUS_CHICO 0
#define CACTUS_GRANDE 1
#define CACTUS_DOBLE 2
#define PIEDRA 3
#define CONDOR 4

// teclas (las letras se devuelven tal cual)
#define T_NADA 0
#define T_ARRIBA 1000
#define T_ABAJO 1001

// colores (posicion dentro de las tablas colorDia / colorNoche)
#define C_TEXTO 0
#define C_DINO 1
#define C_CACTUS 2
#define C_CONDOR 3
#define C_NUBE 4
#define C_SUELO 5
#define C_ROJO 6
#define C_TITULO 7
#define C_MONTANA 8
#define C_HUEVO 9

// codigos ANSI de color de letra para cada elemento (dia y noche)
int colorDia[10]   = {30, 32, 32, 35, 36, 33, 31, 34, 90, 33};
int colorNoche[10] = {97, 92, 92, 95, 90, 93, 91, 96, 37, 93};

// ======================= dibujos (sprites) =======================
// Cada dibujo es un arreglo de cadenas: una cadena por fila.
// Los espacios son transparentes (no se dibujan y no chocan).
// Recordar: en C "\\" es UNA sola barra invertida.

const char *DINO_A[5] = {
    "      ,--. ",
    "      |o _|",
    "\\_____/ |  ",
    " \\__ __/-  ",
    "   |  \\    "};
const char *DINO_B[5] = {
    "      ,--. ",
    "      |o _|",
    "\\_____/ |  ",
    " \\__ __/-  ",
    "   /  |    "};
const char *DINO_MUERTO[5] = {
    "      ,--. ",
    "      |x _|",
    "\\_____/ |  ",
    " \\__ __/-  ",
    "   |  |    "};
const char *AGACHADO_A[3] = {
    "        ,--. ",
    "\\_______/o _|",
    "   |  \\      "};
const char *AGACHADO_B[3] = {
    "        ,--. ",
    "\\_______/o _|",
    "   /  |      "};

const char *CACTUS1[3] = {
    "  |  ",
    "|_|_|",
    "  |  "};
const char *CACTUS2[4] = {
    "  |  ",
    "| | |",
    "|_|_|",
    "  |  "};
const char *CACTUS3[3] = {
    "  |     |  ",
    "|_|_| |_|_|",
    "  |     |  "};
const char *ROCA[3] = {
    "  __  ",
    " /  \\ ",
    "/____\\"};
const char *CONDOR_A[2] = {
    "\\     /",
    " '-v-' "};
const char *CONDOR_B[2] = {
    " .-v-. ",
    "/     \\"};

const char *NUBE[2] = {
    " .--. ",
    "(____)"};
const char *LUNA[3] = {
    " _  ",
    "( `.",
    " `-'"};
const char *HUEVO[2] = {
    " _ ",
    "(_)"};

// letras grandes para el titulo "DINO ANDINO"
const char *GRANDE_D[5] = {" ____  ", "|  _ \\ ", "| | | |", "| |_| |", "|____/ "};
const char *GRANDE_I[5] = {" ___ ", "|_ _|", " | | ", " | | ", "|___|"};
const char *GRANDE_N[5] = {" _   _ ", "| \\ | |", "|  \\| |", "| |\\  |", "|_| \\_|"};
const char *GRANDE_O[5] = {"  ___  ", " / _ \\ ", "| | | |", "| |_| |", " \\___/ "};
const char *GRANDE_A[5] = {"    _    ", "   / \\   ", "  / _ \\  ", " / ___ \\ ", "/_/   \\_\\"};
const char *GRANDE_ESP[5] = {"   ", "   ", "   ", "   ", "   "};

// ======================= variables globales =======================
// pantalla en memoria: primero se dibuja todo aqui y luego se imprime de una vez
char pantalla[ALTO][ANCHO];
int colorCelda[ALTO][ANCHO];
int choque[ALTO][ANCHO];     // 1 si en esa celda hay un obstaculo
int cuerpoDino[ALTO][ANCHO]; // 1 si en esa celda esta el dinosaurio
int noche = 0;

// dinosaurio
float altura;         // cuantas filas esta por encima del suelo
float velocidadY;     // velocidad vertical (positiva = sube)
int agachado;         // cuadros que le quedan agachado
int muerto;

// obstaculos (arreglos paralelos: la posicion i es el mismo obstaculo)
int obsActivo[MAX_OBS];
int obsTipo[MAX_OBS];
float obsX[MAX_OBS];
int obsY[MAX_OBS];    // fila de arriba del dibujo

// huevos (bonus)
int huevoActivo[MAX_HUEVOS];
float huevoX[MAX_HUEVOS];
int huevoY[MAX_HUEVOS];

// decoracion
float nubeX[MAX_NUBES];
int nubeY[MAX_NUBES];
int estrellaX[MAX_ESTRELLAS];
int estrellaY[MAX_ESTRELLAS];
int montana[LARGO_FONDO];   // altura de la cordillera en cada columna
char textura[LARGO_FONDO];  // piedritas del suelo
float desplazaSuelo;
float desplazaMontana;

// partida
float velocidad;      // columnas que avanza el mundo en cada cuadro
float puntaje;
float distanciaSiguiente;  // columnas que faltan para crear otro obstaculo
long cuadro;               // contador de cuadros (sirve para animar)
int destello;              // cuadros que parpadea el puntaje al pasar cada 100
int mensajeBonus;          // cuadros que se muestra el "+25"

// records (arreglos paralelos, ordenados de mayor a menor)
char recNombre[MAX_REC][16];
int recPuntos[MAX_REC];
int numRec = 0;

#ifndef _WIN32
struct termios configOriginal;   // configuracion de la terminal para restaurarla
#endif

// ======================= prototipos =======================
// consola y teclado
void prepararConsola(void);
void restaurarConsola(void);
void modoJuego(void);
void modoTexto(void);
int leerTecla(void);
int esperarTecla(void);
void vaciarTeclado(void);
void dormir(int ms);
void revisarTamano(void);

// dibujo
void limpiarPantalla(void);
void dibujar(const char *spr[], int filas, int x, int y, int color, int capa);
int hayChoque(const char *spr[], int filas, int x, int y);
void escribir(int fila, int col, const char *texto, int color);
void escribirCentrado(int fila, const char *texto, int color);
void caja(int fila, int col, int alto, int ancho, int color);
void mostrarPantalla(void);
const char **letraGrande(char c);
void escribirTitulo(int fila);

// juego
void iniciarPartida(void);
void crearObstaculo(void);
void crearHuevo(void);
void moverMundo(void);
void dibujarFondo(void);
void dibujarSuelo(void);
void dibujarObstaculos(void);
void dibujarDino(void);
void revisarHuevos(void);
void dibujarMarcador(void);
int jugar(void);
int finDePartida(int puntos);

// menu y records
int menu(void);
void instrucciones(void);
void verRecords(void);
void cargarRecords(void);
void guardarRecords(void);
int posicionRecord(int puntos);
void agregarRecord(int pos, char nombre[], int puntos);
int mejorRecord(void);

// =====================================================================
int main(void)
{
    int op, puntos, respuesta;

    srand((unsigned)time(NULL));
    prepararConsola();
    revisarTamano();
    cargarRecords();

    do
    {
        op = menu();
        if (op == '1')
        {
            do
            {
                puntos = jugar();
                if (puntos < 0)   // salio con Q
                    respuesta = 'm';
                else
                    respuesta = finDePartida(puntos);
            } while (respuesta == 'r');
        }
        else if (op == '2')
            verRecords();
        else if (op == '3')
            instrucciones();
    } while (op != '0');

    restaurarConsola();
    printf("Gracias por jugar DINO ANDINO!\n");
    return 0;
}

// ======================= consola y teclado =======================

#ifndef _WIN32
// si el usuario presiona Ctrl+C dejamos la terminal como estaba
void alInterrumpir(int senal)
{
    (void)senal;
    restaurarConsola();
    exit(0);
}
#endif

void prepararConsola(void)
{
#ifdef _WIN32
    // activa los colores ANSI en la consola de Windows 10/11
    HANDLE salida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    GetConsoleMode(salida, &modo);
    SetConsoleMode(salida, modo | 0x0004);  // ENABLE_VIRTUAL_TERMINAL_PROCESSING
#else
    tcgetattr(0, &configOriginal);
    signal(SIGINT, alInterrumpir);
#endif
    modoJuego();
    printf("\033[2J\033[?25l");   // borra la pantalla y oculta el cursor
    fflush(stdout);
}

void restaurarConsola(void)
{
    modoTexto();
    printf("\033[0m\033[2J\033[H\033[?25h");   // colores normales, borra y muestra cursor
    fflush(stdout);
}

// modo juego: las teclas llegan al instante, sin Enter y sin mostrarse
void modoJuego(void)
{
#ifndef _WIN32
    struct termios config = configOriginal;
    config.c_lflag &= ~(ICANON | ECHO);
    config.c_cc[VMIN] = 0;    // read() no espera: si no hay tecla devuelve 0
    config.c_cc[VTIME] = 0;
    tcsetattr(0, TCSANOW, &config);
#endif
}

// modo texto: la terminal normal, para escribir el nombre con Enter
void modoTexto(void)
{
#ifndef _WIN32
    tcsetattr(0, TCSANOW, &configOriginal);
#endif
}

// devuelve la tecla presionada o T_NADA si no hay ninguna (no se queda esperando)
int leerTecla(void)
{
    int c;
#ifdef _WIN32
    if (!_kbhit())
        return T_NADA;
    c = _getch();
    if (c == 0 || c == 224)   // las flechas llegan como dos codigos
    {
        c = _getch();
        if (c == 72) return T_ARRIBA;
        if (c == 80) return T_ABAJO;
        return T_NADA;
    }
#else
    unsigned char ch, a, b;
    if (read(0, &ch, 1) != 1)
        return T_NADA;
    c = ch;
    if (c == 27)   // las flechas llegan como ESC [ A  /  ESC [ B
    {
        if (read(0, &a, 1) == 1 && a == '[' && read(0, &b, 1) == 1)
        {
            if (b == 'A') return T_ARRIBA;
            if (b == 'B') return T_ABAJO;
        }
        return T_NADA;
    }
#endif
    return tolower(c);
}

int esperarTecla(void)
{
    int t;
    do
    {
        dormir(20);
        t = leerTecla();
    } while (t == T_NADA);
    return t;
}

// descarta las teclas que quedaron presionadas
void vaciarTeclado(void)
{
    while (leerTecla() != T_NADA)
        ;
}

void dormir(int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

// avisa si la ventana es muy pequena para el juego
void revisarTamano(void)
{
    int columnas = 200, filas = 200;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
    {
        columnas = info.srWindow.Right - info.srWindow.Left + 1;
        filas = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
#else
    struct winsize w;
    if (ioctl(1, TIOCGWINSZ, &w) == 0 && w.ws_col > 0)
    {
        columnas = w.ws_col;
        filas = w.ws_row;
    }
#endif
    if (columnas < ANCHO + 1 || filas < ALTO + 2)
    {
        printf("\033[H\033[0mLa ventana mide %dx%d. Agrandala a por lo menos %dx%d para verlo bien.\n",
               columnas, filas, ANCHO + 1, ALTO + 2);
        printf("Presiona cualquier tecla para continuar...");
        fflush(stdout);
        esperarTecla();
        printf("\033[2J");
    }
}

// ======================= dibujo =======================

void limpiarPantalla(void)
{
    for (int f = 0; f < ALTO; f++)
        for (int c = 0; c < ANCHO; c++)
        {
            pantalla[f][c] = ' ';
            colorCelda[f][c] = C_TEXTO;
            choque[f][c] = 0;
            cuerpoDino[f][c] = 0;
        }
}

// copia un dibujo a la pantalla con su esquina superior izquierda en (x, y)
// capa 0 = decoracion, capa 1 = obstaculo (se puede chocar), capa 2 = dinosaurio
void dibujar(const char *spr[], int filas, int x, int y, int color, int capa)
{
    for (int f = 0; f < filas; f++)
    {
        int fila = y + f;
        if (fila < 0 || fila >= ALTO)
            continue;
        for (int c = 0; spr[f][c] != '\0'; c++)
        {
            int col = x + c;
            if (col < 0 || col >= ANCHO || spr[f][c] == ' ')
                continue;
            pantalla[fila][col] = spr[f][c];
            colorCelda[fila][col] = color;
            if (capa == 1)
                choque[fila][col] = 1;
            if (capa == 2)
                cuerpoDino[fila][col] = 1;
        }
    }
}

// 1 si algun caracter del dibujo cae sobre una celda de obstaculo
int hayChoque(const char *spr[], int filas, int x, int y)
{
    for (int f = 0; f < filas; f++)
    {
        int fila = y + f;
        if (fila < 0 || fila >= ALTO)
            continue;
        for (int c = 0; spr[f][c] != '\0'; c++)
        {
            int col = x + c;
            if (col >= 0 && col < ANCHO && spr[f][c] != ' ' && choque[fila][col])
                return 1;
        }
    }
    return 0;
}

void escribir(int fila, int col, const char *texto, int color)
{
    if (fila < 0 || fila >= ALTO)
        return;
    for (int i = 0; texto[i] != '\0'; i++)
        if (col + i >= 0 && col + i < ANCHO)
        {
            pantalla[fila][col + i] = texto[i];
            colorCelda[fila][col + i] = color;
        }
}

void escribirCentrado(int fila, const char *texto, int color)
{
    escribir(fila, (ANCHO - (int)strlen(texto)) / 2, texto, color);
}

// recuadro relleno con espacios y borde de +---+
void caja(int fila, int col, int alto, int ancho, int color)
{
    for (int f = 0; f < alto; f++)
        for (int c = 0; c < ancho; c++)
        {
            char ch = ' ';
            int borde_v = (f == 0 || f == alto - 1);
            int borde_h = (c == 0 || c == ancho - 1);
            if (borde_v && borde_h)
                ch = '+';
            else if (borde_v)
                ch = '-';
            else if (borde_h)
                ch = '|';
            if (fila + f < ALTO && col + c < ANCHO)
            {
                pantalla[fila + f][col + c] = ch;
                colorCelda[fila + f][col + c] = color;
            }
        }
}

// imprime la pantalla de memoria de una sola vez (asi no parpadea)
void mostrarPantalla(void)
{
    static char salida[ALTO * ANCHO * 12 + 512];
    int n = 0, colorActual = -1;
    int fondo = noche ? 40 : 107;   // negro de noche, blanco de dia
    int *tabla = noche ? colorNoche : colorDia;

    n += sprintf(salida + n, "\033[H");   // cursor arriba a la izquierda
    for (int f = 0; f < ALTO; f++)
    {
        colorActual = -1;
        for (int c = 0; c < ANCHO; c++)
        {
            if (colorCelda[f][c] != colorActual)
            {
                colorActual = colorCelda[f][c];
                n += sprintf(salida + n, "\033[%d;%dm", tabla[colorActual], fondo);
            }
            salida[n++] = pantalla[f][c];
        }
        n += sprintf(salida + n, "\033[0m\n");
    }
    fwrite(salida, 1, n, stdout);
    fflush(stdout);
}

const char **letraGrande(char c)
{
    switch (c)
    {
    case 'D': return GRANDE_D;
    case 'I': return GRANDE_I;
    case 'N': return GRANDE_N;
    case 'O': return GRANDE_O;
    case 'A': return GRANDE_A;
    default:  return GRANDE_ESP;
    }
}

// arma el titulo con letras grandes y lo centra
void escribirTitulo(int fila)
{
    const char *titulo = "DINO ANDINO";
    int ancho = 0, col;

    for (int i = 0; titulo[i] != '\0'; i++)
        ancho += (int)strlen(letraGrande(titulo[i])[0]);
    col = (ANCHO - ancho) / 2;
    for (int i = 0; titulo[i] != '\0'; i++)
    {
        const char **letra = letraGrande(titulo[i]);
        dibujar(letra, 5, col, fila, C_TITULO, 0);
        col += (int)strlen(letra[0]);
    }
}

// ======================= logica del juego =======================

void iniciarPartida(void)
{
    altura = 0;
    velocidadY = 0;
    agachado = 0;
    muerto = 0;
    velocidad = 0.8f;
    puntaje = 0;
    distanciaSiguiente = 40;
    cuadro = 0;
    destello = 0;
    mensajeBonus = 0;
    noche = 0;
    desplazaSuelo = 0;
    desplazaMontana = 0;

    for (int i = 0; i < MAX_OBS; i++)
        obsActivo[i] = 0;
    for (int i = 0; i < MAX_HUEVOS; i++)
        huevoActivo[i] = 0;
    for (int i = 0; i < MAX_NUBES; i++)
    {
        nubeX[i] = (float)(i * 22 + rand() % 15);
        nubeY[i] = 3 + rand() % 5;
    }
    for (int i = 0; i < MAX_ESTRELLAS; i++)
    {
        estrellaX[i] = rand() % ANCHO;
        estrellaY[i] = 2 + rand() % 9;
    }

    // cordillera: picos que suben de 1 en 1 hasta su cumbre y luego bajan
    int i = 0, h = 1;
    while (i < LARGO_FONDO)
    {
        int cumbre = 3 + rand() % 5;   // altura del pico: 3 a 7
        int valle = 1 + rand() % 2;    // hasta donde baja despues
        while (h < cumbre && i < LARGO_FONDO)
            montana[i++] = h++;
        while (h > valle && i < LARGO_FONDO)
            montana[i++] = h--;
        for (int plano = rand() % 4; plano > 0 && i < LARGO_FONDO; plano--)
            montana[i++] = h;
    }
    // el final baja hasta 1 para que empate con el inicio cuando se repite
    for (i = LARGO_FONDO - 1; i >= 0; i--)
        if (montana[i] > LARGO_FONDO - i)
            montana[i] = LARGO_FONDO - i;

    for (int i = 0; i < LARGO_FONDO; i++)
    {
        int r = rand() % 12;
        textura[i] = (r == 0) ? '.' : (r == 1) ? ',' : (r == 2) ? '-' : ' ';
    }
}

void crearObstaculo(void)
{
    int libre = -1;
    for (int i = 0; i < MAX_OBS; i++)
        if (!obsActivo[i])
            libre = i;
    if (libre == -1)
        return;

    int tipo;
    int r = rand() % 100;
    if (puntaje > 250 && r < 25)
        tipo = CONDOR;                 // los condores aparecen desde los 250 puntos
    else if (puntaje > 150 && r < 40)
        tipo = CACTUS_DOBLE;
    else if (r < 60)
        tipo = CACTUS_CHICO;
    else if (r < 80)
        tipo = CACTUS_GRANDE;
    else
        tipo = PIEDRA;

    obsActivo[libre] = 1;
    obsTipo[libre] = tipo;
    obsX[libre] = ANCHO;

    if (tipo == CONDOR)
    {
        int nivel = rand() % 3;
        if (nivel == 0)
            obsY[libre] = SUELO - 1;   // bajo: hay que saltarlo
        else if (nivel == 1)
            obsY[libre] = SUELO - 4;   // medio: hay que agacharse
        else
            obsY[libre] = SUELO - 7;   // alto: no estorba si no saltas
    }
    else if (tipo == CACTUS_GRANDE)
        obsY[libre] = SUELO - 3;
    else
        obsY[libre] = SUELO - 2;
}

// a veces aparece un huevo flotando: hay que saltar para atraparlo
void crearHuevo(void)
{
    for (int i = 0; i < MAX_HUEVOS; i++)
        if (!huevoActivo[i])
        {
            huevoActivo[i] = 1;
            huevoX[i] = ANCHO;
            huevoY[i] = SUELO - 6 - rand() % 3;
            return;
        }
}

// mueve todo hacia la izquierda y aplica la gravedad al dinosaurio
void moverMundo(void)
{
    // salto: la altura cambia segun la velocidad y la gravedad la frena
    if (altura > 0 || velocidadY > 0)
    {
        altura += velocidadY;
        velocidadY -= GRAVEDAD;
        if (altura <= 0)
        {
            altura = 0;
            velocidadY = 0;
        }
    }
    if (agachado > 0)
        agachado--;

    for (int i = 0; i < MAX_OBS; i++)
        if (obsActivo[i])
        {
            obsX[i] -= velocidad;
            if (obsX[i] < -12)
                obsActivo[i] = 0;
        }
    for (int i = 0; i < MAX_HUEVOS; i++)
        if (huevoActivo[i])
        {
            huevoX[i] -= velocidad;
            if (huevoX[i] < -4)
                huevoActivo[i] = 0;
        }
    for (int i = 0; i < MAX_NUBES; i++)
    {
        nubeX[i] -= 0.15f;
        if (nubeX[i] < -7)
        {
            nubeX[i] = ANCHO + rand() % 20;
            nubeY[i] = 3 + rand() % 5;
        }
    }
    desplazaSuelo += velocidad;
    desplazaMontana += velocidad * 0.25f;   // las montanas van mas lento (efecto de profundidad)

    // nuevo obstaculo cuando se recorrio la distancia de separacion
    distanciaSiguiente -= velocidad;
    if (distanciaSiguiente <= 0)
    {
        crearObstaculo();
        // la separacion minima crece con la velocidad para que siempre se pueda saltar
        distanciaSiguiente = velocidad * 28 + 12 + rand() % 30;
        if (rand() % 4 == 0)
            crearHuevo();
    }
}

void dibujarFondo(void)
{
    if (noche)
    {
        dibujar(LUNA, 3, ANCHO - 12, 2, C_TITULO, 0);
        for (int i = 0; i < MAX_ESTRELLAS; i++)
            if ((cuadro / 20 + i) % 7 != 0)   // algunas titilan
                escribir(estrellaY[i], estrellaX[i], (i % 3 == 0) ? "*" : ".", C_NUBE);
    }
    for (int i = 0; i < MAX_NUBES; i++)
        dibujar(NUBE, 2, (int)nubeX[i], nubeY[i], C_NUBE, 0);

    // cordillera de los Andes: se dibuja solo el borde con / \ y _
    for (int c = 0; c < ANCHO; c++)
    {
        int i = ((int)desplazaMontana + c) % LARGO_FONDO;
        int sig = (i + 1) % LARGO_FONDO;
        int h = montana[i];
        char ch = '_';
        if (montana[sig] > h)
        {
            ch = '/';
            h = montana[sig];
        }
        else if (montana[sig] < h)
            ch = '\\';
        if (h >= 6 && ch == '_')
            ch = '^';   // cumbres nevadas
        pantalla[SUELO - 2 - h][c] = ch;
        colorCelda[SUELO - 2 - h][c] = C_MONTANA;
    }
}

void dibujarSuelo(void)
{
    for (int c = 0; c < ANCHO; c++)
    {
        int i = ((int)desplazaSuelo + c) % LARGO_FONDO;
        pantalla[SUELO][c] = '_';
        colorCelda[SUELO][c] = C_SUELO;
        pantalla[SUELO + 1][c] = textura[i];
        colorCelda[SUELO + 1][c] = C_SUELO;
    }
}

void dibujarObstaculos(void)
{
    for (int i = 0; i < MAX_OBS; i++)
    {
        if (!obsActivo[i])
            continue;
        int x = (int)obsX[i];
        int y = obsY[i];
        switch (obsTipo[i])
        {
        case CACTUS_CHICO:  dibujar(CACTUS1, 3, x, y, C_CACTUS, 1); break;
        case CACTUS_GRANDE: dibujar(CACTUS2, 4, x, y, C_CACTUS, 1); break;
        case CACTUS_DOBLE:  dibujar(CACTUS3, 3, x, y, C_CACTUS, 1); break;
        case PIEDRA:        dibujar(ROCA, 3, x, y, C_SUELO, 1); break;
        case CONDOR:
            // aletea cambiando de dibujo cada 8 cuadros
            if ((cuadro / 8) % 2 == 0)
                dibujar(CONDOR_A, 2, x, y, C_CONDOR, 1);
            else
                dibujar(CONDOR_B, 2, x, y, C_CONDOR, 1);
            break;
        }
    }
}

// elige el dibujo del dinosaurio, revisa si choca y lo dibuja
void dibujarDino(void)
{
    const char **spr;
    int filas = 5;
    int paso = (cuadro / 4) % 2;   // alterna las patas para que parezca que corre
    int alt = (int)(altura + 0.5f);

    if (muerto)
        spr = DINO_MUERTO;
    else if (agachado > 0 && alt == 0)
    {
        spr = paso ? AGACHADO_A : AGACHADO_B;
        filas = 3;
    }
    else if (alt > 0)
        spr = DINO_A;   // en el aire no mueve las patas
    else
        spr = paso ? DINO_A : DINO_B;

    int y = SUELO - (filas - 1) - alt;
    if (hayChoque(spr, filas, DINO_X, y))
    {
        muerto = 1;
        spr = DINO_MUERTO;
        filas = 5;
        y = SUELO - 4 - alt;
    }
    dibujar(spr, filas, DINO_X, y, muerto ? C_ROJO : C_DINO, 2);
}

// si el dinosaurio toca un huevo lo recoge y gana 25 puntos
void revisarHuevos(void)
{
    for (int i = 0; i < MAX_HUEVOS; i++)
    {
        if (!huevoActivo[i])
            continue;
        int x = (int)huevoX[i];
        int y = huevoY[i];
        int tocado = 0;
        for (int f = 0; f < 2; f++)
            for (int c = 0; c < 3; c++)
                if (y + f >= 0 && y + f < ALTO && x + c >= 0 && x + c < ANCHO && cuerpoDino[y + f][x + c])
                    tocado = 1;
        if (tocado && !muerto)
        {
            huevoActivo[i] = 0;
            puntaje += 25;
            mensajeBonus = 25;
        }
        else
            dibujar(HUEVO, 2, x, y, C_HUEVO, 0);
    }
}

void dibujarMarcador(void)
{
    char texto[60];

    escribir(0, 1, "DINO ANDINO", C_TITULO);
    // al pasar cada 100 puntos el numero parpadea
    if (destello > 0 && (destello / 4) % 2 == 0)
        sprintf(texto, "HI %05d       ", mejorRecord());
    else
        sprintf(texto, "HI %05d  %05d", mejorRecord(), (int)puntaje);
    escribir(0, ANCHO - 16, texto, C_TEXTO);

    if (mensajeBonus > 0)
        escribir(1, ANCHO - 16, "      +25 huevo!", C_HUEVO);

    escribir(ALTO - 1, 1, "ESPACIO/W/flecha: saltar   S/flecha abajo: agacharse   P: pausa   Q: salir", C_MONTANA);
}

// una partida completa; devuelve el puntaje (o -1 si el jugador salio con Q)
int jugar(void)
{
    int t, centenaAnterior = 0;

    iniciarPartida();
    vaciarTeclado();
    printf("\033[2J");

    while (!muerto)
    {
        // 1) leer todas las teclas presionadas desde el cuadro anterior
        while ((t = leerTecla()) != T_NADA)
        {
            if (t == ' ' || t == 'w' || t == T_ARRIBA)
            {
                if (altura == 0)
                {
                    velocidadY = FUERZA_SALTO;
                    altura = 0.01f;
                    agachado = 0;
                }
            }
            else if (t == 's' || t == T_ABAJO)
            {
                if (altura > 0)
                    velocidadY = -1.2f;   // en el aire: caida rapida
                agachado = CUADROS_AGACHADO;
            }
            else if (t == 'p')
            {
                caja(8, ANCHO / 2 - 14, 5, 28, C_TITULO);
                escribirCentrado(9, "PAUSA", C_TITULO);
                escribirCentrado(11, "P para continuar", C_TEXTO);
                mostrarPantalla();
                while (esperarTecla() != 'p')
                    ;
            }
            else if (t == 'q')
                return -1;
        }

        // 2) mover el mundo
        moverMundo();

        // 3) puntaje, velocidad y dia/noche
        puntaje += velocidad * 0.35f;
        velocidad = 0.8f + puntaje / 1500.0f;
        if (velocidad > 2.0f)
            velocidad = 2.0f;
        if ((int)puntaje / 100 > centenaAnterior)
        {
            centenaAnterior = (int)puntaje / 100;
            destello = 40;
        }
        if (destello > 0)
            destello--;
        if (mensajeBonus > 0)
            mensajeBonus--;
        noche = ((int)puntaje / 700) % 2;

        // 4) dibujar todo en orden: fondo, suelo, obstaculos, dinosaurio
        limpiarPantalla();
        dibujarFondo();
        dibujarSuelo();
        dibujarObstaculos();
        dibujarDino();
        revisarHuevos();
        dibujarMarcador();
        mostrarPantalla();

        cuadro++;
        dormir(MS_CUADRO);
    }
    return (int)puntaje;
}

// muestra GAME OVER, pide el nombre si hay record y pregunta si se juega otra vez
int finDePartida(int puntos)
{
    char texto[60], nombre[16];
    int pos = posicionRecord(puntos);

    caja(6, ANCHO / 2 - 17, 7, 34, C_ROJO);
    escribirCentrado(7, "G A M E   O V E R", C_ROJO);
    sprintf(texto, "Puntaje: %d", puntos);
    escribirCentrado(9, texto, C_TEXTO);
    if (pos >= 0)
        escribirCentrado(10, pos == 0 ? "NUEVO RECORD!!" : "Entraste al TOP 5!", C_HUEVO);
    mostrarPantalla();

    dormir(700);   // pausa para no reiniciar sin querer
    vaciarTeclado();

    if (pos >= 0)
    {
        modoTexto();
        printf("\033[?25h\033[%d;1H\033[0m\033[K  Escribe tu nombre (max 12 letras): ", ALTO + 2);
        fflush(stdout);
        if (fgets(nombre, sizeof(nombre), stdin) == NULL)
            nombre[0] = '\0';
        nombre[strcspn(nombre, "\n")] = '\0';
        nombre[12] = '\0';
        for (int i = 0; nombre[i] != '\0'; i++)   // sin espacios para guardarlo en el archivo
            if (nombre[i] == ' ')
                nombre[i] = '_';
        if (nombre[0] == '\0')
            strcpy(nombre, "Anonimo");
        agregarRecord(pos, nombre, puntos);
        guardarRecords();
        printf("\033[?25l\033[%d;1H\033[K", ALTO + 2);
        modoJuego();
    }

    escribirCentrado(11, "R: otra vez    M: menu", C_TITULO);
    mostrarPantalla();

    int t;
    do
    {
        t = esperarTecla();
    } while (t != 'r' && t != 'm' && t != ' ');
    return (t == 'm') ? 'm' : 'r';
}

// ======================= menu y pantallas =======================

int menu(void)
{
    int t;
    noche = 0;
    printf("\033[2J");
    do
    {
        limpiarPantalla();
        escribirTitulo(2);
        escribirCentrado(8, "Un dinosaurio corriendo por la cordillera de los Andes", C_MONTANA);
        // primero el suelo (fila 15) y encima los dibujos, igual que en el juego
        for (int c = 0; c < ANCHO; c++)
        {
            pantalla[15][c] = '_';
            colorCelda[15][c] = C_SUELO;
        }
        dibujar(DINO_A, 5, 16, 11, C_DINO, 0);
        dibujar(CACTUS2, 4, 30, 12, C_CACTUS, 0);
        dibujar(CONDOR_A, 2, 54, 10, C_CONDOR, 0);
        dibujar(HUEVO, 2, 44, 10, C_HUEVO, 0);
        escribirCentrado(18, "1. Jugar      2. Records      3. Como jugar      0. Salir", C_TEXTO);
        char texto[40];
        sprintf(texto, "Record actual: %d", mejorRecord());
        escribirCentrado(20, texto, C_HUEVO);
        escribir(ALTO - 1, 1, "Programacion I - UDLA", C_MONTANA);
        mostrarPantalla();

        t = esperarTecla();
        if (t == ' ')
            t = '1';
    } while (t != '1' && t != '2' && t != '3' && t != '0' && t != 'q');
    return (t == 'q') ? '0' : t;
}

void instrucciones(void)
{
    limpiarPantalla();
    escribirCentrado(1, "COMO JUGAR", C_TITULO);
    escribir(3, 6, "ESPACIO, W o flecha arriba ... saltar", C_TEXTO);
    escribir(4, 6, "S o flecha abajo ............. agacharse (en el aire: caer rapido)", C_TEXTO);
    escribir(5, 6, "P ............................ pausa       Q ... volver al menu", C_TEXTO);

    dibujar(CACTUS1, 3, 8, 8, C_CACTUS, 0);
    dibujar(CACTUS2, 4, 15, 7, C_CACTUS, 0);
    dibujar(ROCA, 3, 22, 8, C_SUELO, 0);
    escribir(9, 32, "Cactus y piedras: saltalos", C_TEXTO);

    dibujar(CONDOR_A, 2, 10, 12, C_CONDOR, 0);
    escribir(12, 32, "Condores: saltalos si van bajo,", C_TEXTO);
    escribir(13, 32, "agachate si van a la altura de tu cabeza", C_TEXTO);

    dibujar(HUEVO, 2, 12, 15, C_HUEVO, 0);
    escribir(16, 32, "Huevos: saltar para atraparlos (+25)", C_TEXTO);

    escribirCentrado(18, "La velocidad sube con el puntaje y cada 700 puntos cambia el dia/noche.", C_MONTANA);
    escribirCentrado(ALTO - 1, "Presiona cualquier tecla para volver", C_TITULO);
    printf("\033[2J");
    mostrarPantalla();
    esperarTecla();
}

void verRecords(void)
{
    char texto[60];

    limpiarPantalla();
    escribirTitulo(1);
    caja(7, ANCHO / 2 - 16, 11, 32, C_TITULO);
    escribirCentrado(8, "TOP 5", C_TITULO);
    if (numRec == 0)
        escribirCentrado(11, "Aun no hay records", C_TEXTO);
    for (int i = 0; i < numRec; i++)
    {
        sprintf(texto, "%d. %-14s %6d", i + 1, recNombre[i], recPuntos[i]);
        escribirCentrado(10 + i, texto, i == 0 ? C_HUEVO : C_TEXTO);
    }
    escribirCentrado(ALTO - 1, "Presiona cualquier tecla para volver", C_TITULO);
    printf("\033[2J");
    mostrarPantalla();
    esperarTecla();
}

// ======================= records (archivo records.txt) =======================

void cargarRecords(void)
{
    FILE *archivo = fopen("records.txt", "r");
    numRec = 0;
    if (archivo == NULL)   // la primera vez el archivo no existe
        return;
    while (numRec < MAX_REC &&
           fscanf(archivo, "%15s %d", recNombre[numRec], &recPuntos[numRec]) == 2)
        numRec++;
    fclose(archivo);
}

void guardarRecords(void)
{
    FILE *archivo = fopen("records.txt", "w");
    if (archivo == NULL)
        return;
    for (int i = 0; i < numRec; i++)
        fprintf(archivo, "%s %d\n", recNombre[i], recPuntos[i]);
    fclose(archivo);
}

// devuelve en que puesto entraria el puntaje (0 = primero) o -1 si no entra
int posicionRecord(int puntos)
{
    if (puntos <= 0)
        return -1;
    for (int i = 0; i < numRec; i++)
        if (puntos > recPuntos[i])
            return i;
    if (numRec < MAX_REC)
        return numRec;
    return -1;
}

// inserta el record en su puesto y corre los demas hacia abajo
void agregarRecord(int pos, char nombre[], int puntos)
{
    if (numRec < MAX_REC)
        numRec++;
    for (int i = numRec - 1; i > pos; i--)
    {
        strcpy(recNombre[i], recNombre[i - 1]);
        recPuntos[i] = recPuntos[i - 1];
    }
    strcpy(recNombre[pos], nombre);
    recPuntos[pos] = puntos;
}

int mejorRecord(void)
{
    return numRec > 0 ? recPuntos[0] : 0;
}
