// Teclas por su código HID (página 7 de USB): el nombre que se muestra y el código de Linux (evdev), para
// reconocer la que se aprieta sin depender de la distribución del teclado.
#pragma once

#include <QList>
#include <QString>

struct Tecla
{
    quint8 hid;
    int evdev;           // 0 = sin equivalente
    const char *nombre;
    const char *grupo;
};

const QList<Tecla> &teclas();
QString nombreTecla(quint8 hid);            // «Tecla 0x9c» si no está en la lista
quint8 hidDesdeEvdev(int evdev);            // 0 = no está

// Modificadores, como los guarda el mouse en un byte: Ctrl 1, Mayús 2, Alt 4, Super 8 (los de la derecha, × 16)
struct Modificador
{
    quint8 bit;
    quint8 hid;
    const char *nombre;
};
const QList<Modificador> &modificadores();
QString nombreModificadores(quint8 bits);   // «Ctrl + Mayús + » (vacío si no hay)
