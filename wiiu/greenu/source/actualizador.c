#include "actualizador.h"

#include "idioma.h"
#include "json.h"
#include "red.h"
#include "version.h"

#include <coreinit/dynload.h>
#include <coreinit/mutex.h>
#include <coreinit/thread.h>
#include <whb/log.h>

#include <errno.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define REPO_API "https://api.github.com/repos/ChristianMassaIAB24-26/GreenU/releases/latest"
#define ARCHIVO_WUHB "greenu.wuhb"
#define SD_APPS "fs:/vol/external01/wiiu/apps"
#define SD_NUEVA "fs:/vol/external01/wiiu/greenu/greenu_nueva.wuhb"
#define PILA (256 * 1024)
#define TAMANO_MIN (100 * 1024) // un .wuhb de verdad pesa mas que esto

enum
{
   PEDIDO_NADA,
   PEDIDO_BUSCAR,
   PEDIDO_INSTALAR,
};

static OSThread *sHilo;
static uint8_t *sPila;
static OSMutex sMutex;
static volatile int sPedido;

// protegido por sMutex
static ActEstado sEstado = ACT_INACTIVO;
static char sVersion[24];
static char sUrl[300];
static long sTamano;
static char sError[160];

static void poner_estado(ActEstado e)
{
   OSLockMutex(&sMutex);
   sEstado = e;
   OSUnlockMutex(&sMutex);
}

static void fallar(const char *msg)
{
   OSLockMutex(&sMutex);
   snprintf(sError, sizeof(sError), "%s", msg);
   sEstado = ACT_ERROR;
   OSUnlockMutex(&sMutex);
   WHBLogPrintf("actualizador: %s", msg);
}

// "v1.2.0" -> 1, 2, 0
static void partes(const char *v, int p[3])
{
   p[0] = p[1] = p[2] = 0;
   if (*v == 'v' || *v == 'V') {
      v++;
   }
   for (int i = 0; i < 3 && *v; i++) {
      p[i] = atoi(v);
      while (*v && *v != '.') {
         v++;
      }
      if (*v == '.') {
         v++;
      }
   }
}

// > 0 si 'a' es mas nueva que 'b'
static int comparar(const char *a, const char *b)
{
   int x[3], y[3];
   partes(a, x);
   partes(b, y);
   for (int i = 0; i < 3; i++) {
      if (x[i] != y[i]) {
         return x[i] - y[i];
      }
   }
   return 0;
}

static void buscar(void)
{
   poner_estado(ACT_BUSCANDO);
   static const char *const cab[] = {"Accept: application/vnd.github+json", NULL};
   RedRespuesta r;
   if (red_pedir_en(RED_ACTUALIZAR, "GET", REPO_API, NULL, NULL, cab, &r) != 0) {
      fallar(T("No se pudo conectar con GitHub"));
      return;
   }
   if (r.estado != 200 || !r.cuerpo) {
      char m[160];
      snprintf(m, sizeof(m), "%s (%ld)", T("GitHub no dio la última versión"), r.estado);
      red_liberar(&r);
      fallar(m);
      return;
   }
   Json *j = json_leer(r.cuerpo);
   red_liberar(&r);
   const char *tag = j ? json_texto(j, "tag_name") : NULL;
   if (!tag || !*tag) {
      json_liberar(j);
      fallar(T("GitHub no dio la última versión"));
      return;
   }
   char url[300] = "";
   long tam = 0;
   Json *assets = json_campo(j, "assets");
   for (int i = 0; i < json_cuantos(assets); i++) {
      Json *a = json_elemento(assets, i);
      const char *nombre = json_texto(a, "name");
      const char *u = json_texto(a, "browser_download_url");
      if (nombre && u && strcmp(nombre, ARCHIVO_WUHB) == 0) {
         snprintf(url, sizeof(url), "%s", u);
         tam = (long)json_numero(a, "size", 0);
      }
   }
   char version[24];
   snprintf(version, sizeof(version), "%s", (*tag == 'v' || *tag == 'V') ? tag + 1 : tag);
   json_liberar(j);
   WHBLogPrintf("actualizador: ultima %s, esta %s", version, VERSION);
   if (comparar(version, VERSION) <= 0) {
      poner_estado(ACT_AL_DIA);
      return;
   }
   if (!url[0]) {
      fallar(T("La última versión no trae greenu.wuhb"));
      return;
   }
   OSLockMutex(&sMutex);
   snprintf(sVersion, sizeof(sVersion), "%s", version);
   snprintf(sUrl, sizeof(sUrl), "%s", url);
   sTamano = tam;
   sEstado = ACT_HAY;
   OSUnlockMutex(&sMutex);
}

static int existe(const char *ruta)
{
   struct stat st;
   return stat(ruta, &st) == 0;
}

// Donde esta instalado GreenU en la SD (el .wuhb que Aroma abre). 0 si lo encontro.
static int donde_esta(char *d, size_t n)
{
   static const char *const RUTAS[] = {
      SD_APPS "/greenu.wuhb",
      SD_APPS "/GreenU.wuhb",
      SD_APPS "/greenu/greenu.wuhb",
      SD_APPS "/GreenU/greenu.wuhb",
      SD_APPS "/GreenU/GreenU.wuhb",
   };
   for (unsigned i = 0; i < sizeof(RUTAS) / sizeof(RUTAS[0]); i++) {
      if (existe(RUTAS[i])) {
         snprintf(d, n, "%s", RUTAS[i]);
         return 0;
      }
   }
   return -1;
}

// Aroma tiene montado (y abierto) el .wuhb que se esta ejecutando, y asi la SD no deja renombrarlo.
// Se le pide que lo suelte, igual que hace Aroma Updater. GreenU ya esta en memoria y no usa /vol/content.
static void soltar_paquete(void)
{
   OSDynLoad_Module mod = NULL;
   int32_t (*desmontar)(void) = NULL;
   OSDynLoad_Error e = OSDynLoad_Acquire("homebrew_rpx_loader", &mod);
   if (e != OS_DYNLOAD_OK) {
      WHBLogPrintf("actualizador: sin RPXLoader (%d)", (int)e);
      return;
   }
   e = OSDynLoad_FindExport(mod, OS_DYNLOAD_EXPORT_FUNC, "RL_UnmountCurrentRunningBundle", (void **)&desmontar);
   if (e == OS_DYNLOAD_OK && desmontar) {
      WHBLogPrintf("actualizador: paquete soltado (%d)", (int)desmontar());
   } else {
      WHBLogPrintf("actualizador: RPXLoader no sabe soltar el paquete (%d)", (int)e);
   }
   OSDynLoad_Release(mod);
}

// paso 1: apartar la vieja; paso 2: poner la nueva
static void fallar_reemplazo(int paso, int err)
{
   char m[160];
   snprintf(m, sizeof(m), "%s (%d, errno %d)", T("No se pudo reemplazar greenu.wuhb"), paso, err);
   fallar(m);
}

static void instalar(void)
{
   char url[300];
   long tam;
   OSLockMutex(&sMutex);
   snprintf(url, sizeof(url), "%s", sUrl);
   tam = sTamano;
   OSUnlockMutex(&sMutex);
   poner_estado(ACT_DESCARGANDO);

   RedRespuesta r;
   if (red_pedir_en(RED_ACTUALIZAR, "GET", url, NULL, NULL, NULL, &r) != 0) {
      fallar(T("No se pudo descargar la actualización"));
      return;
   }
   // se comprueba que sea lo que GitHub dijo (tamano) y que sea un .wuhb de verdad ("WUHB" al principio)
   if (r.estado != 200 || !r.cuerpo || r.largo < TAMANO_MIN || (tam > 0 && (long)r.largo != tam)
       || memcmp(r.cuerpo, "WUHB", 4) != 0) {
      red_liberar(&r);
      fallar(T("La descarga llegó incompleta o dañada"));
      return;
   }
   mkdir("fs:/vol/external01/wiiu/greenu", 0777);
   FILE *f = fopen(SD_NUEVA, "wb");
   if (!f) {
      red_liberar(&r);
      fallar(T("No se pudo escribir en la SD"));
      return;
   }
   size_t escrito = fwrite(r.cuerpo, 1, r.largo, f);
   int cerrado = fclose(f);
   size_t largo = r.largo;
   red_liberar(&r);
   if (escrito != largo || cerrado != 0) {
      remove(SD_NUEVA);
      fallar(T("No se pudo escribir en la SD"));
      return;
   }

   char destino[160];
   if (donde_esta(destino, sizeof(destino)) != 0) {
      // no se sabe donde esta instalada: queda al lado de los ajustes para copiarla a mano
      fallar(T("No encontré greenu.wuhb en SD:/wiiu/apps. La nueva quedó en SD:/wiiu/greenu/greenu_nueva.wuhb"));
      return;
   }
   // se guarda la vieja antes de poner la nueva, por si algo falla a la mitad
   char vieja[200];
   snprintf(vieja, sizeof(vieja), "%s.vieja", destino);
   soltar_paquete();
   remove(vieja);
   if (rename(destino, vieja) != 0) {
      fallar_reemplazo(1, errno);
      return;
   }
   if (rename(SD_NUEVA, destino) != 0) {
      int err = errno;
      rename(vieja, destino);
      fallar_reemplazo(2, err);
      return;
   }
   remove(vieja);
   WHBLogPrintf("actualizador: instalada en %s", destino);
   poner_estado(ACT_LISTO);
}

static int hilo(int argc, void *argv)
{
   (void)argc;
   (void)argv;
   for (;;) {
      int p = sPedido;
      if (p == PEDIDO_NADA) {
         OSSleepTicks(OSMillisecondsToTicks(100));
         continue;
      }
      sPedido = PEDIDO_NADA;
      if (p == PEDIDO_BUSCAR) {
         buscar();
      } else if (p == PEDIDO_INSTALAR) {
         instalar();
      }
   }
   return 0;
}

int act_iniciar(void)
{
   OSInitMutex(&sMutex);
   sHilo = memalign(16, sizeof(OSThread));
   sPila = memalign(16, PILA);
   if (!sHilo || !sPila) {
      return -1;
   }
   memset(sHilo, 0, sizeof(OSThread));
   if (!OSCreateThread(sHilo, hilo, 0, NULL, sPila + PILA, PILA, 17, OS_THREAD_ATTRIB_AFFINITY_CPU2)) {
      return -1;
   }
   OSSetThreadName(sHilo, "GreenU actualizador");
   OSResumeThread(sHilo);
   return 0;
}

void act_buscar(void)
{
   ActEstado e = act_estado();
   if (e != ACT_BUSCANDO && e != ACT_DESCARGANDO && e != ACT_LISTO) {
      poner_estado(ACT_BUSCANDO);
      sPedido = PEDIDO_BUSCAR;
   }
}

void act_instalar(void)
{
   if (act_estado() == ACT_HAY) {
      poner_estado(ACT_DESCARGANDO);
      sPedido = PEDIDO_INSTALAR;
   }
}

ActEstado act_estado(void)
{
   OSLockMutex(&sMutex);
   ActEstado e = sEstado;
   OSUnlockMutex(&sMutex);
   return e;
}

void act_version(char *d, int n)
{
   OSLockMutex(&sMutex);
   snprintf(d, (size_t)n, "%s", sVersion);
   OSUnlockMutex(&sMutex);
}

void act_error(char *d, int n)
{
   OSLockMutex(&sMutex);
   snprintf(d, (size_t)n, "%s", sError);
   OSUnlockMutex(&sMutex);
}
