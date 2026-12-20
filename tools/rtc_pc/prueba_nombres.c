// Prueba de wiiu/greenu/source/nombres.c (los nombres de los juegos guardados en la SD) en la PC.
//   prueba_nombres.exe [carpeta donde escribir, la actual si no se dice]
#include "nombres.h"

#include <stdio.h>
#include <string.h>

static int sFallos, sLeidos;
static char sPid[8][64], sNombre[8][256], sImagen[8][256];

static void leido(const char *pid, const char *nombre, const char *imagen)
{
   if (sLeidos < 8) {
      snprintf(sPid[sLeidos], sizeof(sPid[0]), "%s", pid);
      snprintf(sNombre[sLeidos], sizeof(sNombre[0]), "%s", nombre);
      snprintf(sImagen[sLeidos], sizeof(sImagen[0]), "%s", imagen);
   }
   sLeidos++;
}

static void revisar(const char *que, int bien)
{
   printf("%s: %s\n", bien ? "bien" : "MAL ", que);
   sFallos += !bien;
}

static int leer(const char *ruta)
{
   sLeidos = 0;
   return nombres_leer(ruta, leido);
}

static void escribir(const char *ruta, const char *texto)
{
   FILE *f = fopen(ruta, "wb");
   if (f) {
      fputs(texto, f);
      fclose(f);
   }
}

int main(int argc, char **argv)
{
   char ruta[128], tmp[140], largo[1400];
   snprintf(ruta, sizeof(ruta), "%s/nombres-prueba.txt", argc > 1 ? argv[1] : ".");
   snprintf(tmp, sizeof(tmp), "%s.tmp", ruta);
   remove(ruta);
   revisar("sin archivo", leer(ruta) == -1);

   NombresSalida s;
   revisar("empezar", nombres_empezar(&s, ruta) == 0);
   nombres_agregar(&s, "9NBLGGH1", "Pokémon™: Edición Ñandú", "//store-images.s-microsoft.com/image/a?x=1");
   nombres_agregar(&s, "BT5P2X99", "Con\ttabulador y\nsalto", "");
   revisar("terminar", nombres_terminar(&s) == 0);
   revisar("leer los dos", leer(ruta) == 2);
   revisar("acentos y direccion", strcmp(sPid[0], "9NBLGGH1") == 0 && strcmp(sNombre[0], "Pokémon™: Edición Ñandú") == 0
                                     && strcmp(sImagen[0], "//store-images.s-microsoft.com/image/a?x=1") == 0);
   revisar("separadores dentro del nombre", strcmp(sNombre[1], "Con tabulador y salto") == 0 && !sImagen[1][0]);

   revisar("empezar otra vez", nombres_empezar(&s, ruta) == 0);
   nombres_agregar(&s, "NUEVO", "Otro", "i");
   revisar("a medias, sigue el de antes", leer(ruta) == 2);
   revisar("terminar lo reemplaza", nombres_terminar(&s) == 0 && leer(ruta) == 1 && strcmp(sPid[0], "NUEVO") == 0);
   FILE *f = fopen(tmp, "rb");
   revisar("no queda el temporal", f == NULL);
   if (f) {
      fclose(f);
   }

   escribir(ruta, "GUN1\nA\tuno\ti\nsin campos\nB\tdos\nC\t\ti\n\tsin id\ti\nD\tcuatro\ti\tsobra\nE\tcinco\ti\nF\tcortada\tx");
   revisar("lineas danadas o cortadas se saltan", leer(ruta) == 2 && strcmp(sPid[1], "E") == 0);
   memset(largo, 'x', sizeof(largo));
   memcpy(largo, "GUN1\nL\t", 7);
   strcpy(largo + 1300, "\ti\nA\tuno\ti\n");
   escribir(ruta, largo);
   revisar("una linea demasiado larga se salta entera", leer(ruta) == 1 && strcmp(sPid[0], "A") == 0);
   escribir(ruta, "GUN2\nA\tuno\ti\n");
   revisar("otra version", leer(ruta) == -1);
   escribir(ruta, "");
   revisar("vacio", leer(ruta) == -1);
   remove(ruta);
   printf("RESULTADO: %s\n", sFallos ? "MAL" : "BIEN");
   return sFallos != 0;
}
