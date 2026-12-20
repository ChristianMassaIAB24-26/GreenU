#include "nombres.h"

#include <string.h>

#define VERSION_ARCHIVO "GUN1"
#define LINEA 512 // productId (24) + nombre (96) + direccion (200), con margen

int nombres_leer(const char *ruta, void (*fn)(const char *productId, const char *nombre, const char *imagen))
{
   FILE *f = fopen(ruta, "rb");
   if (!f) {
      return -1;
   }
   char l[LINEA];
   if (!fgets(l, sizeof(l), f) || strcmp(l, VERSION_ARCHIVO "\n") != 0) {
      fclose(f);
      return -1;
   }
   int n = 0, saltar = 0;
   while (fgets(l, sizeof(l), f)) {
      char *fin = strchr(l, '\n');
      if (!fin || saltar) {
         saltar = !fin; // mas larga que l (o la ultima, cortada): no sirve, hasta su salto de linea
         continue;
      }
      *fin = 0;
      char *nombre = strchr(l, '\t');
      char *imagen = nombre ? strchr(nombre + 1, '\t') : NULL;
      if (!imagen || strchr(imagen + 1, '\t')) {
         continue;
      }
      *nombre++ = 0;
      *imagen++ = 0;
      if (l[0] && nombre[0]) {
         fn(l, nombre, imagen);
         n++;
      }
   }
   fclose(f);
   return n;
}

int nombres_empezar(NombresSalida *s, const char *ruta)
{
   snprintf(s->ruta, sizeof(s->ruta), "%s", ruta);
   snprintf(s->tmp, sizeof(s->tmp), "%s.tmp", s->ruta);
   s->f = fopen(s->tmp, "wb");
   s->ok = s->f && fputs(VERSION_ARCHIVO "\n", s->f) >= 0;
   return s->f ? 0 : -1;
}

// Un campo sin los caracteres que separan campos y lineas.
static int campo(FILE *f, const char *s, char fin)
{
   for (; *s; s++) {
      if (fputc((unsigned char)*s < 0x20 ? ' ' : (unsigned char)*s, f) == EOF) {
         return 0;
      }
   }
   return fputc(fin, f) != EOF;
}

void nombres_agregar(NombresSalida *s, const char *productId, const char *nombre, const char *imagen)
{
   s->ok = s->ok && campo(s->f, productId, '\t') && campo(s->f, nombre, '\t') && campo(s->f, imagen, '\n');
}

int nombres_terminar(NombresSalida *s)
{
   if (!s->f) {
      return -1;
   }
   int ok = fclose(s->f) == 0 && s->ok;
   s->f = NULL;
   if (ok) {
      remove(s->ruta); // rename no reemplaza en la SD
      ok = rename(s->tmp, s->ruta) == 0;
   }
   if (!ok) {
      remove(s->tmp);
   }
   return ok ? 0 : -1;
}
