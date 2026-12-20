// Lo que el usuario elige y se recuerda entre una vez y otra: SD:/wiiu/greenu/ajustes.txt, una linea
// "clave=valor" por ajuste (se puede editar a mano; lo que no se entiende se ignora).
#pragma once

// Lee el archivo. Si no existe o no dice el idioma, ajustes_idioma() da -1.
void ajustes_cargar(void);

// IDIOMA_... de idioma.h, o -1 si nunca se eligio.
int ajustes_idioma(void);
// Lo cambia y guarda el archivo. 0 si se pudo guardar.
int ajustes_poner_idioma(int i);

// RED_REGION_... de red.h (RED_REGION_AUTOMATICA si nunca se eligio).
int ajustes_region(void);
// La cambia y guarda el archivo. 0 si se pudo guardar.
int ajustes_poner_region(int r);

// Limite de la calidad de video en kbps (0 = automatica, lo de siempre).
int ajustes_calidad(void);
// Lo cambia y guarda el archivo. 0 si se pudo guardar.
int ajustes_poner_calidad(int kbps);

// Intercambia A con B y X con Y del mando de Xbox (por posicion, como en Nintendo o como en Xbox). 0 = normal.
int ajustes_intercambio_ab(void);
int ajustes_poner_intercambio_ab(int v);
int ajustes_intercambio_xy(void);
int ajustes_poner_intercambio_xy(int v);

// 1 = en la partida, tocar la pantalla del GamePad pulsa el boton Guia/Inicio de Xbox (en vez de mostrar los numeros).
int ajustes_tactil_guia(void);
int ajustes_poner_tactil_guia(int v);

// 1 = en la partida se apaga la pantalla del GamePad (sigue siendo el mando; el juego se ve en la TV).
int ajustes_apagar_gamepad(void);
int ajustes_poner_apagar_gamepad(int v);
