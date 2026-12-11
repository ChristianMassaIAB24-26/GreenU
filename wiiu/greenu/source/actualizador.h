// Actualizacion de GreenU desde la ultima release de GitHub (github.com/ChristianMassaIAB24-26/GreenU/releases).
// Todo corre en un hilo propio; la pantalla lee el estado con act_estado().
#pragma once

typedef enum
{
   ACT_INACTIVO,    // todavia no se pregunto
   ACT_BUSCANDO,    // preguntando a GitHub cual es la ultima version
   ACT_AL_DIA,      // esta es la ultima
   ACT_HAY,         // hay una version mas nueva: act_version()
   ACT_DESCARGANDO, // bajando e instalando la nueva
   ACT_LISTO,       // instalada: hay que abrir GreenU de nuevo
   ACT_ERROR,       // algo fallo: act_error()
} ActEstado;

// Una vez, desde el hilo principal. 0 si arranco.
int act_iniciar(void);
// Pregunta cual es la ultima version (si no hay otra consulta o descarga en curso).
void act_buscar(void);
// Baja e instala la version que dijo act_buscar (solo si el estado es ACT_HAY).
void act_instalar(void);

ActEstado act_estado(void);
// Version nueva sin la "v" ("1.2.0"), o "" si no se sabe.
void act_version(char *d, int n);
// Por que fallo (ACT_ERROR). Ya viene en el idioma de la app.
void act_error(char *d, int n);
