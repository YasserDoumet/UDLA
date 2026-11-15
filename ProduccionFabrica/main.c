// Sistema de produccion - Fabrica de componentes electronicos
// Programacion I - Actividad evaluativa RC1
// Integrantes: Yasser Doumet y Ana Llumiquinga

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 5     // maximo de productos
#define MAXREC 3  // maximo de tipos de recurso

// variables globales: arreglos paralelos (la posicion i es el mismo producto)
char producto[MAX][50];
float tiempoUnidad[MAX];      // horas para fabricar 1 unidad
float consumo[MAX][MAXREC];   // consumo[i][r] = cantidad del recurso r que usa 1 unidad
int demanda[MAX];             // unidades que se deben producir
int conpro = 0;               // cantidad de productos registrados

char recurso[MAXREC][50];
float recursoDisponible[MAXREC];
int conrec = 0;               // cantidad de recursos (0 = linea sin configurar)
float tiempoDisponible = 0;

// prototipos de funciones
int limpiarLinea(void);
int leerEntero(char mensaje[], int min, int max);
float leerFlotante(char mensaje[], float min);
void leerTexto(char mensaje[], char texto[]);
int buscarProducto(char nombre[]);
void configurarLinea(void);
void leerDatosProducto(int i);
void registrarProducto(void);
void mostrarProductos(void);
void calcularRequerimientos(float *tiempoTotal, float *requerido);
int mostrarFila(char concepto[], float requerido, float disponible);
void verificarDemanda(void);
void editarProducto(void);
void eliminarProducto(void);
void cargarDemo(void);

int main(void)
{
    int op;

    do
    {
        printf("\n===== Sistema de produccion - Fabrica de componentes =====\n");
        printf(" Productos registrados: %d/%d\n", conpro, MAX);
        printf(" 1.- Configurar linea (tiempo y recursos disponibles)\n");
        printf(" 2.- Registrar producto\n");
        printf(" 3.- Mostrar productos\n");
        printf(" 4.- Calcular y verificar demanda\n");
        printf(" 5.- Editar producto\n");
        printf(" 6.- Eliminar producto\n");
        printf(" 7.- Cargar datos DEMO\n");
        printf(" 0.- Salir\n");
        op = leerEntero("Ingrese una opcion entre 0-7: ", 0, 7);

        // sin recursos configurados no se pueden registrar ni calcular productos
        if (conrec == 0 && op >= 2 && op <= 6)
        {
            printf("Primero configure la linea (opcion 1) o cargue la DEMO (opcion 7).\n");
        }
        else
        {
            switch (op)
            {
            case 1:
                configurarLinea();
                break;
            case 2:
                registrarProducto();
                break;
            case 3:
                mostrarProductos();
                break;
            case 4:
                verificarDemanda();
                break;
            case 5:
                editarProducto();
                break;
            case 6:
                eliminarProducto();
                break;
            case 7:
                cargarDemo();
                break;
            case 0:
                printf("Saliendo del sistema...\n");
                break;
            }
        }
    } while (op != 0);

    return 0;
}

// Descarta lo que quedo escrito en la linea.
// Devuelve 0 si habia letras u otros caracteres despues del numero.
int limpiarLinea(void)
{
    int c = getchar();
    int limpio = 1;

    while (c != '\n' && c != EOF)
    {
        if (c != ' ')
        {
            limpio = 0;
        }
        c = getchar();
    }
    return limpio;
}

int leerEntero(char mensaje[], int min, int max)
{
    int numero = 0;
    int correcto;

    printf("%s", mensaje);
    do
    {
        correcto = scanf("%d", &numero);
        if (correcto == EOF)
        {
            exit(0);
        }
        if (limpiarLinea() == 0)
        {
            correcto = 0;
        }
        if (correcto != 1 || numero < min || numero > max)
        {
            printf("  Dato no valido. Ingrese un numero entero entre %d y %d: ", min, max);
        }
    } while (correcto != 1 || numero < min || numero > max);

    return numero;
}

float leerFlotante(char mensaje[], float min)
{
    float numero = 0;
    int correcto;

    printf("%s", mensaje);
    do
    {
        correcto = scanf("%f", &numero);
        if (correcto == EOF)
        {
            exit(0);
        }
        if (limpiarLinea() == 0)
        {
            correcto = 0;
        }
        if (correcto != 1 || numero < min)
        {
            printf("  Dato no valido. Ingrese un numero mayor o igual a %.2f (use punto decimal): ", min);
        }
    } while (correcto != 1 || numero < min);

    return numero;
}

// Lee un texto con espacios (maximo 49 caracteres)
void leerTexto(char mensaje[], char texto[])
{
    printf("%s", mensaje);
    if (scanf(" %49[^\n]", texto) == EOF)
    {
        exit(0);
    }
    limpiarLinea();
}

// Busqueda secuencial: devuelve la posicion del producto o -1 si no existe
int buscarProducto(char nombre[])
{
    for (int i = 0; i < conpro; i++)
    {
        if (strcmp(producto[i], nombre) == 0)
        {
            return i;
        }
    }
    return -1;
}

void configurarLinea(void)
{
    printf("\n--- Configuracion de la linea de produccion ---\n");

    // si ya hay productos no se cambian los recursos, solo sus cantidades
    if (conpro == 0)
    {
        conrec = leerEntero("Cuantos tipos de recurso usa la linea? (1-3): ", 1, MAXREC);
        for (int r = 0; r < conrec; r++)
        {
            printf("Recurso %d, incluya la unidad, ej: Cobre (kg)\n", r + 1);
            leerTexto("  Nombre: ", recurso[r]);
        }
    }
    else
    {
        printf("Hay productos registrados: solo se actualizan las cantidades.\n");
    }

    for (int r = 0; r < conrec; r++)
    {
        printf("Cantidad disponible de %s: ", recurso[r]);
        recursoDisponible[r] = leerFlotante("", 0);
    }
    tiempoDisponible = leerFlotante("Tiempo disponible de produccion (horas): ", 0);
    printf("Linea configurada.\n");
}

void leerDatosProducto(int i)
{
    tiempoUnidad[i] = leerFlotante("Tiempo de fabricacion por unidad (horas): ", 0.01);
    for (int r = 0; r < conrec; r++)
    {
        printf("Consumo de %s por unidad: ", recurso[r]);
        consumo[i][r] = leerFlotante("", 0);
    }
    demanda[i] = leerEntero("Cantidad demandada (unidades): ", 0, 1000000);
}

void registrarProducto(void)
{
    char nombre[50];

    if (conpro >= MAX)
    {
        printf("Ya no hay espacio para mas productos (maximo %d).\n", MAX);
        return;
    }

    printf("\n--- Registro del producto %d ---\n", conpro + 1);
    leerTexto("Nombre del producto: ", nombre);
    while (buscarProducto(nombre) != -1)
    {
        printf("Ya existe un producto con ese nombre.\n");
        leerTexto("Nombre del producto: ", nombre);
    }
    strcpy(producto[conpro], nombre);
    leerDatosProducto(conpro);
    conpro++;
    printf("Producto registrado correctamente.\n");
}

void mostrarProductos(void)
{
    printf("\n--- Capacidad de la linea ---\n");
    printf("Tiempo disponible: %.2f horas\n", tiempoDisponible);
    for (int r = 0; r < conrec; r++)
    {
        printf("%s: %.2f disponibles\n", recurso[r], recursoDisponible[r]);
    }

    printf("\n--- Productos registrados ---\n");
    if (conpro == 0)
    {
        printf("No hay productos registrados.\n");
        return;
    }

    for (int i = 0; i < conpro; i++)
    {
        printf("%d.- %s\n", i + 1, producto[i]);
        printf("     Tiempo por unidad: %.2f horas\n", tiempoUnidad[i]);
        for (int r = 0; r < conrec; r++)
        {
            printf("     %s por unidad: %.2f\n", recurso[r], consumo[i][r]);
        }
        printf("     Demanda: %d unidades\n", demanda[i]);
    }
}

// Calcula el tiempo total y el total de cada recurso.
// Los resultados se devuelven por medio de punteros.
void calcularRequerimientos(float *tiempoTotal, float *requerido)
{
    *tiempoTotal = 0;
    for (int r = 0; r < conrec; r++)
    {
        *(requerido + r) = 0;
    }

    for (int i = 0; i < conpro; i++)
    {
        *tiempoTotal += demanda[i] * tiempoUnidad[i];
        for (int r = 0; r < conrec; r++)
        {
            *(requerido + r) += demanda[i] * consumo[i][r];
        }
    }
}

// Imprime una fila de la comparacion. Devuelve 1 si alcanza y 0 si no.
int mostrarFila(char concepto[], float requerido, float disponible)
{
    printf("%-22s %12.2f %12.2f   ", concepto, requerido, disponible);
    if (requerido <= disponible)
    {
        printf("OK (sobra %.2f)\n", disponible - requerido);
        return 1;
    }
    else
    {
        printf("NO ALCANZA (falta %.2f)\n", requerido - disponible);
        return 0;
    }
}

void verificarDemanda(void)
{
    float tiempoTotal;
    float requerido[MAXREC];
    int cumple = 1;

    if (conpro == 0)
    {
        printf("No hay productos registrados.\n");
        return;
    }

    calcularRequerimientos(&tiempoTotal, requerido);

    printf("\n--- Requerimientos por producto ---\n");
    for (int i = 0; i < conpro; i++)
    {
        printf("%s: %d unidades, %.2f horas", producto[i], demanda[i], demanda[i] * tiempoUnidad[i]);
        for (int r = 0; r < conrec; r++)
        {
            printf(", %.2f de %s", demanda[i] * consumo[i][r], recurso[r]);
        }
        printf("\n");
    }

    printf("\n--- Comparacion con lo disponible ---\n");
    printf("%-22s %12s %12s   %s\n", "Concepto", "Requerido", "Disponible", "Estado");
    if (mostrarFila("Tiempo (horas)", tiempoTotal, tiempoDisponible) == 0)
    {
        cumple = 0;
    }
    for (int r = 0; r < conrec; r++)
    {
        if (mostrarFila(recurso[r], requerido[r], recursoDisponible[r]) == 0)
        {
            cumple = 0;
        }
    }

    // la demanda se cumple solo si alcanzan el tiempo y todos los recursos
    if (cumple == 1)
    {
        printf("\nRESULTADO: La fabrica SI puede cumplir la demanda.\n");
    }
    else
    {
        printf("\nRESULTADO: La fabrica NO puede cumplir la demanda.\n");
    }
}

void editarProducto(void)
{
    char nombre[50];
    int pos;
    int op;

    leerTexto("Ingrese el producto que desea editar: ", nombre);
    pos = buscarProducto(nombre);
    if (pos == -1)
    {
        printf("Producto no encontrado.\n");
        return;
    }

    do
    {
        printf("\nEditando: %s\n", producto[pos]);
        printf(" 1.- Nombre\n");
        printf(" 2.- Tiempo por unidad\n");
        printf(" 3.- Consumo de recursos\n");
        printf(" 4.- Demanda\n");
        printf(" 0.- Terminar\n");
        op = leerEntero("Que desea editar? ", 0, 4);

        switch (op)
        {
        case 1:
            leerTexto("Nuevo nombre: ", nombre);
            // se permite dejar el mismo nombre, pero no repetir el de otro producto
            while (buscarProducto(nombre) != -1 && buscarProducto(nombre) != pos)
            {
                printf("Ya existe un producto con ese nombre.\n");
                leerTexto("Nuevo nombre: ", nombre);
            }
            strcpy(producto[pos], nombre);
            break;
        case 2:
            tiempoUnidad[pos] = leerFlotante("Nuevo tiempo por unidad (horas): ", 0.01);
            break;
        case 3:
            for (int r = 0; r < conrec; r++)
            {
                printf("Nuevo consumo de %s por unidad: ", recurso[r]);
                consumo[pos][r] = leerFlotante("", 0);
            }
            break;
        case 4:
            demanda[pos] = leerEntero("Nueva demanda (unidades): ", 0, 1000000);
            break;
        }
        if (op != 0)
        {
            printf("Dato editado con exito.\n");
        }
    } while (op != 0);
}

void eliminarProducto(void)
{
    char nombre[50];
    char resp;
    int pos;

    leerTexto("Ingrese el producto que desea eliminar: ", nombre);
    pos = buscarProducto(nombre);
    if (pos == -1)
    {
        printf("Producto no encontrado.\n");
        return;
    }

    printf("Seguro que desea eliminar %s? (S/N): ", producto[pos]);
    scanf(" %c", &resp);
    limpiarLinea();
    if (resp != 'S' && resp != 's')
    {
        printf("Eliminacion cancelada.\n");
        return;
    }

    // se recorren todos los arreglos una posicion a la izquierda
    // para que los datos de cada producto sigan en la misma posicion
    for (int i = pos; i < conpro - 1; i++)
    {
        strcpy(producto[i], producto[i + 1]);
        tiempoUnidad[i] = tiempoUnidad[i + 1];
        demanda[i] = demanda[i + 1];
        for (int r = 0; r < conrec; r++)
        {
            consumo[i][r] = consumo[i + 1][r];
        }
    }
    conpro--;
    printf("Producto eliminado.\n");
}

// Datos de EJEMPLO inventados solo para probar el programa (no son datos reales)
void cargarDemo(void)
{
    char resp;

    printf("Esto reemplaza todos los datos actuales. Continuar? (S/N): ");
    scanf(" %c", &resp);
    limpiarLinea();
    if (resp != 'S' && resp != 's')
    {
        printf("Carga cancelada.\n");
        return;
    }

    conrec = 3;
    strcpy(recurso[0], "Materia prima (kg)");
    strcpy(recurso[1], "Componentes (u)");
    strcpy(recurso[2], "Energia (kWh)");
    recursoDisponible[0] = 60;
    recursoDisponible[1] = 6500;
    recursoDisponible[2] = 350;
    tiempoDisponible = 160;

    conpro = 5;
    strcpy(producto[0], "Resistencia 10k");
    tiempoUnidad[0] = 0.02;
    consumo[0][0] = 0.01; consumo[0][1] = 1;  consumo[0][2] = 0.05;
    demanda[0] = 1000;

    strcpy(producto[1], "Capacitor 100uF");
    tiempoUnidad[1] = 0.05;
    consumo[1][0] = 0.02; consumo[1][1] = 2;  consumo[1][2] = 0.10;
    demanda[1] = 400;

    strcpy(producto[2], "Transistor NPN");
    tiempoUnidad[2] = 0.03;
    consumo[2][0] = 0.01; consumo[2][1] = 3;  consumo[2][2] = 0.08;
    demanda[2] = 800;

    strcpy(producto[3], "Placa de control");
    tiempoUnidad[3] = 0.50;
    consumo[3][0] = 0.30; consumo[3][1] = 25; consumo[3][2] = 1.20;
    demanda[3] = 60;

    strcpy(producto[4], "Sensor de temperatura");
    tiempoUnidad[4] = 0.25;
    consumo[4][0] = 0.10; consumo[4][1] = 10; consumo[4][2] = 0.60;
    demanda[4] = 120;

    printf("Datos DEMO cargados (valores de ejemplo).\n");
}
