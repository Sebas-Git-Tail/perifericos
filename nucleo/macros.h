// Macros del M908: 200 bytes con pasos de 3 bytes (66 como mucho).
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace m908 {

constexpr int BYTES_MACRO = 200;
constexpr int PASOS_MACRO = BYTES_MACRO / 3;
constexpr int MS_ESPERA = 10;          // según los ejemplos de mouse_m908 («time in 10ms»); sin medir en el mouse

struct Paso
{
    enum Tipo { TeclaAbajo, TeclaArriba, BotonAbajo, BotonArriba, Espera, Mover, Repetir, Desconocido };
    Tipo tipo = Espera;        // Espera: «a» va de 1 a 255, en unidades de MS_ESPERA
    int a = 0;      // tecla HID · botón (1 izq, 2 der, 4 medio, 8 atrás, 16 adelante) · espera 1-255 · mover x · repeticiones
    int b = 0;      // mover y (positivo = abajo)
    int crudo = 0;  // solo Desconocido: los 3 bytes, para no perderlos

    bool operator==(const Paso &o) const { return tipo == o.tipo && a == o.a && b == o.b && crudo == o.crudo; }
};

QList<Paso> decodificarMacro(const QByteArray &bytes);
// Siempre BYTES_MACRO bytes, completados con ceros. Lo que no entra se descarta (ver PASOS_MACRO).
QByteArray codificarMacro(const QList<Paso> &pasos);

QString describirPaso(const Paso &paso);
QString nombreBoton(int boton);
// Teclas o botones que quedan apretados al final: el mouse no los suelta solo
QStringList sinSoltar(const QList<Paso> &pasos);

} // namespace m908
