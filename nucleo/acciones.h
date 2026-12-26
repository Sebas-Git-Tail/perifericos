// Lo que puede hacer un botón del mouse. El M908 lo guarda en 4 bytes; el formato lo descifró mouse_m908
// (https://github.com/dokutan/mouse_m908, GPL-3.0).
#pragma once

#include <QList>
#include <QString>

#include <array>

namespace m908 {

using Accion = std::array<quint8, 4>;

enum class TipoAccion { Nada, Simple, Tecla, Disparo, Francotirador, Macro, Desconocida };

struct AccionSimple      // las que son un código fijo
{
    Accion bytes;
    const char *nombre;
    const char *grupo;
};
const QList<AccionSimple> &accionesSimples();

constexpr Accion ACCION_NADA{0, 0, 0, 0};
constexpr Accion ACCION_CLIC_IZQUIERDO{0x81, 0, 0, 0};

TipoAccion tipoDe(const Accion &accion);
QString describir(const Accion &accion);        // «Ctrl + C», «Clic derecho», «Macro 3, mientras se aprieta»

// Tecla, con o sin modificadores (bits de teclas.h)
Accion accionTecla(quint8 hid, quint8 modificadores = 0);
// Varios clics (o toques de una tecla) con un solo toque
enum class Disparo : quint8 { Izquierdo = 0x81, Derecho = 0x82, Medio = 0x84 };
Accion accionDisparo(quint8 codigo, int veces, int espera);
// Baja los DPI mientras se mantiene apretado (200 a 1100, de a 100)
Accion accionFrancotirador(int dpi);
int dpiFrancotirador(const Accion &accion);     // 0 = no es de francotirador
// Macros 1 a 15
enum class RepetirMacro { Veces, MientrasSeAprieta, HastaVolverAApretar };
Accion accionMacro(int numero, RepetirMacro como, int veces = 1);
struct DatosMacro { int numero = 0; RepetirMacro como = RepetirMacro::Veces; int veces = 1; };
DatosMacro datosMacro(const Accion &accion);    // numero 0 = no es una macro

} // namespace m908
