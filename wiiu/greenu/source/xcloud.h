// Cuenta de Xbox Cloud Gaming: inicio de sesion con codigo (microsoft.com/link), tokens de Xbox Live,
// entrada al portal de juego en la nube (gssv) y lista de juegos que la cuenta puede jugar.
// Mismo protocolo que green-nx (GPL-3.0) y que tools/xcloud_restest.py. Todo corre en un hilo propio;
// la pantalla lee una copia del estado con xc_info().
#pragma once
#include <stdint.h>

typedef enum
{
   XC_TRABAJANDO,  // conectando: ver 'paso'
   XC_CODIGO,      // esperando que el usuario escriba el codigo en la pagina
   XC_LISTO,       // sesion iniciada: se puede usar el menu (las listas se cargan aparte: cargaJuegos, cargaConsolas)
   XC_ERROR,
   XC_PREPARANDO,  // pidiendo la consola en la nube y conectando el video de 'juego': ver 'paso'
   XC_JUGANDO,     // llega el video (stream.h)
   XC_FIN_JUEGO,   // la partida termino o no se pudo empezar: 'error' y 'detalle' (vacios si la cerro el usuario)
} XcEstado;

// Las dos listas se piden por separado, cuando el usuario elige verlas (xc_cargar).
typedef enum
{
   XC_JUEGOS,   // los juegos en la nube
   XC_CONSOLAS, // las Xbox de la cuenta (juego a distancia)
   XC_LISTAS
} XcLista;

typedef enum
{
   XC_SIN_CARGAR,
   XC_CARGANDO,    // los juegos van llegando por partes: ya se pueden usar los que hay
   XC_CARGADA,
   XC_CARGA_FALLO, // el motivo, en falloJuegos / falloConsolas (o en 'nube')
} XcCarga;

// Muy por encima de lo que ofrece el catalogo (con 200 la lista salia cortada). Cada juego ocupa ~370 bytes en
// XcInfo y hay tres copias (la lista que se arma, la compartida y la de la pantalla): unos 5 MB en total.
#define XC_MAX_JUEGOS 4000
#define XC_MAX_CONSOLAS 4

typedef struct
{
   char titleId[48];
   char productId[24];
   char nombre[96];
   char imagen[200]; // caratula en el catalogo de Microsoft ("//store-images.s-microsoft.com/..."; "" si no hay)
   uint8_t conNombre; // como va su nombre (solo lo usa el hilo de red)
} XcJuego;

// Una Xbox de la cuenta con las funciones remotas activadas (juego a distancia, la oferta "xhome").
typedef struct
{
   char serverId[48];
   char nombre[64];  // el que se le puso en la consola ("" si no tiene)
   char tipo[32];    // "XboxSeriesX", "XboxOne"...
   char estado[24];  // "On", "ConnectedStandby", "Off"...
} XcConsola;

typedef struct
{
   uint32_t version;     // cambia cada vez que cambia algo
   XcEstado estado;
   char paso[96];        // que esta haciendo (XC_TRABAJANDO)
   char codigo[24];      // XC_CODIGO: el codigo a escribir
   char pagina[96];      // XC_CODIGO: donde escribirlo ("microsoft.com/link")
   uint64_t venceMs;     // XC_CODIGO: cuando vence (mismo reloj que xc_ahora_ms)
   char error[128];      // XC_ERROR: que fallo
   char detalle[320];    // XC_ERROR: detalle tecnico
   char juego[96];       // XC_PREPARANDO / XC_JUGANDO / XC_FIN_JUEGO: el nombre del juego (o de la consola)
   int casa;             // XC_PREPARANDO / XC_JUGANDO / XC_FIN_JUEGO: 1 si es una Xbox propia y no la nube
   char gamertag[48];
   char region[48];
   char nube[480];       // XC_LISTO: por que no hay juegos en la nube, si el portal no dejo entrar ("" = si entro).
                         // Pasa cuando la cuenta solo puede jugar a distancia con su Xbox.
   uint32_t versionListas; // cambia cada vez que cambia alguna de las dos listas
   XcCarga cargaJuegos, cargaConsolas;
   char falloJuegos[480], falloConsolas[480];
   int juegosTotal;      // XC_CARGANDO: cuantos van a ser (0 = todavia no se sabe); numJuegos son los que ya estan
   int numJuegos;
   XcJuego juegos[XC_MAX_JUEGOS];
   int numConsolas;
   XcConsola consolas[XC_MAX_CONSOLAS];
} XcInfo;

// Crea el hilo de red. Llamar despues de red_iniciar().
int xc_iniciar(void);
// Inicia sesion (con la sesion guardada en la SD o pidiendo codigo). Las listas que ya se habian pedido con xc_cargar
// se vuelven a leer (por ejemplo, con los nombres en otro idioma).
void xc_conectar(void);
// Igual, y ademas vuelve a pedir los nombres de todos los juegos en vez de usar los guardados en la SD.
void xc_actualizar(void);
// Pide una lista: se carga en segundo plano en cuanto haya sesion (si ya se pidio, no hace nada). Con reintentar, si
// habia fallado se pide otra vez. La carga se detiene mientras se juega y despues continua.
void xc_cargar(XcLista lista, int reintentar);
// Borra la sesion guardada y vuelve a pedir codigo.
void xc_cerrar_sesion(void);
// Copia el estado actual a *info si cambio desde la ultima vez (compara info->version).
void xc_info(XcInfo *info);
// Empieza a jugar ese juego de la lista (XC_LISTO -> XC_PREPARANDO -> XC_JUGANDO). Por su titleId y no por su lugar,
// que puede cambiar mientras la lista se carga.
void xc_jugar(const char *titleId);
// Igual, pero con una Xbox de la lista de consolas: se juega a lo que tenga abierto (juego a distancia).
void xc_jugar_consola(const char *serverId);
// Deja de jugar (o cancela mientras se prepara): cierra la sesion en la nube y vuelve a XC_LISTO.
void xc_dejar(void);
// En XC_FIN_JUEGO: volver a la lista.
void xc_volver(void);
// Detiene el hilo (para salir de la app): espera hasta 3 s a que se cierre la partida en la nube y hasta 5 s al
// hilo. -1 si el hilo no termino.
int xc_terminar(void);

uint64_t xc_ahora_ms(void);
