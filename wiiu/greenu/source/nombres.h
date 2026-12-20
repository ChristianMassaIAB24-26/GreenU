// Nombres de los juegos y direccion de sus caratulas guardados en la SD, para no pedirlos en cada arranque.
// Un archivo de texto por idioma: la primera linea es la version y cada una de las demas un juego, con los campos
// separados por tabuladores (productId, nombre, direccion). Sin nada de la consola: tambien se prueba en la PC
// (tools/rtc_pc/prueba_nombres.c).
#pragma once
#include <stdio.h>

// Llama a fn por cada juego guardado. Una linea cortada o danada se salta. Devuelve cuantos leyo, -1 si no hay
// archivo o es de otra version.
int nombres_leer(const char *ruta, void (*fn)(const char *productId, const char *nombre, const char *imagen));

// Para escribirlo: empezar, agregar cada juego y terminar. Se escribe aparte y solo al final reemplaza al de antes.
typedef struct
{
   FILE *f;
   char ruta[160], tmp[168];
   int ok;
} NombresSalida;

int nombres_empezar(NombresSalida *s, const char *ruta); // 0 si se pudo abrir
void nombres_agregar(NombresSalida *s, const char *productId, const char *nombre, const char *imagen);
int nombres_terminar(NombresSalida *s); // 0 si quedo guardado; si no, se queda el de antes
