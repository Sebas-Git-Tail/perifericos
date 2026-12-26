#include "teclas.h"

#include <QStringList>

const QList<Tecla> &teclas()
{
    static const QList<Tecla> lista{
        // Letras
        {0x04, 30, "A", "Letras"},
        {0x05, 48, "B", "Letras"},
        {0x06, 46, "C", "Letras"},
        {0x07, 32, "D", "Letras"},
        {0x08, 18, "E", "Letras"},
        {0x09, 33, "F", "Letras"},
        {0x0a, 34, "G", "Letras"},
        {0x0b, 35, "H", "Letras"},
        {0x0c, 23, "I", "Letras"},
        {0x0d, 36, "J", "Letras"},
        {0x0e, 37, "K", "Letras"},
        {0x0f, 38, "L", "Letras"},
        {0x10, 50, "M", "Letras"},
        {0x11, 49, "N", "Letras"},
        {0x12, 24, "O", "Letras"},
        {0x13, 25, "P", "Letras"},
        {0x14, 16, "Q", "Letras"},
        {0x15, 19, "R", "Letras"},
        {0x16, 31, "S", "Letras"},
        {0x17, 20, "T", "Letras"},
        {0x18, 22, "U", "Letras"},
        {0x19, 47, "V", "Letras"},
        {0x1a, 17, "W", "Letras"},
        {0x1b, 45, "X", "Letras"},
        {0x1c, 21, "Y", "Letras"},
        {0x1d, 44, "Z", "Letras"},
        // Números
        {0x1e, 2, "1", "Números"},
        {0x1f, 3, "2", "Números"},
        {0x20, 4, "3", "Números"},
        {0x21, 5, "4", "Números"},
        {0x22, 6, "5", "Números"},
        {0x23, 7, "6", "Números"},
        {0x24, 8, "7", "Números"},
        {0x25, 9, "8", "Números"},
        {0x26, 10, "9", "Números"},
        {0x27, 11, "0", "Números"},
        // Funciones
        {0x3a, 59, "F1", "Funciones"},
        {0x3b, 60, "F2", "Funciones"},
        {0x3c, 61, "F3", "Funciones"},
        {0x3d, 62, "F4", "Funciones"},
        {0x3e, 63, "F5", "Funciones"},
        {0x3f, 64, "F6", "Funciones"},
        {0x40, 65, "F7", "Funciones"},
        {0x41, 66, "F8", "Funciones"},
        {0x42, 67, "F9", "Funciones"},
        {0x43, 68, "F10", "Funciones"},
        {0x44, 87, "F11", "Funciones"},
        {0x45, 88, "F12", "Funciones"},
        {0x68, 183, "F13", "Funciones"},
        {0x69, 184, "F14", "Funciones"},
        {0x6a, 185, "F15", "Funciones"},
        {0x6b, 186, "F16", "Funciones"},
        {0x6c, 187, "F17", "Funciones"},
        {0x6d, 188, "F18", "Funciones"},
        {0x6e, 189, "F19", "Funciones"},
        {0x6f, 190, "F20", "Funciones"},
        {0x70, 191, "F21", "Funciones"},
        {0x71, 192, "F22", "Funciones"},
        {0x72, 193, "F23", "Funciones"},
        {0x73, 194, "F24", "Funciones"},
        // Edición y movimiento
        {0x28, 28, "Enter", "Edición y movimiento"},
        {0x29, 1, "Esc", "Edición y movimiento"},
        {0x2a, 14, "Retroceso", "Edición y movimiento"},
        {0x2b, 15, "Tab", "Edición y movimiento"},
        {0x2c, 57, "Espacio", "Edición y movimiento"},
        {0x39, 58, "Bloq Mayús", "Edición y movimiento"},
        {0x46, 99, "Impr Pant", "Edición y movimiento"},
        {0x47, 70, "Bloq Despl", "Edición y movimiento"},
        {0x48, 119, "Pausa", "Edición y movimiento"},
        {0x49, 110, "Insertar", "Edición y movimiento"},
        {0x4a, 102, "Inicio", "Edición y movimiento"},
        {0x4b, 104, "Re Pág", "Edición y movimiento"},
        {0x4c, 111, "Suprimir", "Edición y movimiento"},
        {0x4d, 107, "Fin", "Edición y movimiento"},
        {0x4e, 109, "Av Pág", "Edición y movimiento"},
        {0x4f, 106, "Flecha derecha", "Edición y movimiento"},
        {0x50, 105, "Flecha izquierda", "Edición y movimiento"},
        {0x51, 108, "Flecha abajo", "Edición y movimiento"},
        {0x52, 103, "Flecha arriba", "Edición y movimiento"},
        {0x65, 127, "Menú", "Edición y movimiento"},
        // Símbolos (según la distribución de EE. UU.)
        {0x2d, 12, "- _", "Símbolos (según la distribución de EE. UU.)"},
        {0x2e, 13, "= +", "Símbolos (según la distribución de EE. UU.)"},
        {0x2f, 26, "[ {", "Símbolos (según la distribución de EE. UU.)"},
        {0x30, 27, "] }", "Símbolos (según la distribución de EE. UU.)"},
        {0x31, 43, "\\ |", "Símbolos (según la distribución de EE. UU.)"},
        {0x32, 0, "# ~ (ISO)", "Símbolos (según la distribución de EE. UU.)"},
        {0x33, 39, "; :", "Símbolos (según la distribución de EE. UU.)"},
        {0x34, 40, "' \"", "Símbolos (según la distribución de EE. UU.)"},
        {0x35, 41, "` ~", "Símbolos (según la distribución de EE. UU.)"},
        {0x36, 51, ", <", "Símbolos (según la distribución de EE. UU.)"},
        {0x37, 52, ". >", "Símbolos (según la distribución de EE. UU.)"},
        {0x38, 53, "/ ?", "Símbolos (según la distribución de EE. UU.)"},
        {0x64, 86, "< > (ISO)", "Símbolos (según la distribución de EE. UU.)"},
        // Teclado numérico
        {0x53, 69, "Bloq Num", "Teclado numérico"},
        {0x54, 98, "Num /", "Teclado numérico"},
        {0x55, 55, "Num *", "Teclado numérico"},
        {0x56, 74, "Num -", "Teclado numérico"},
        {0x57, 78, "Num +", "Teclado numérico"},
        {0x58, 96, "Num Enter", "Teclado numérico"},
        {0x59, 79, "Num 1", "Teclado numérico"},
        {0x5a, 80, "Num 2", "Teclado numérico"},
        {0x5b, 81, "Num 3", "Teclado numérico"},
        {0x5c, 75, "Num 4", "Teclado numérico"},
        {0x5d, 76, "Num 5", "Teclado numérico"},
        {0x5e, 77, "Num 6", "Teclado numérico"},
        {0x5f, 71, "Num 7", "Teclado numérico"},
        {0x60, 72, "Num 8", "Teclado numérico"},
        {0x61, 73, "Num 9", "Teclado numérico"},
        {0x62, 82, "Num 0", "Teclado numérico"},
        {0x63, 83, "Num .", "Teclado numérico"},
        {0x67, 117, "Num =", "Teclado numérico"},
        {0x85, 121, "Num ,", "Teclado numérico"},
        // Modificadores
        {0xe0, 29, "Ctrl izquierdo", "Modificadores"},
        {0xe1, 42, "Mayús izquierda", "Modificadores"},
        {0xe2, 56, "Alt izquierdo", "Modificadores"},
        {0xe3, 125, "Super izquierda", "Modificadores"},
        {0xe4, 97, "Ctrl derecho", "Modificadores"},
        {0xe5, 54, "Mayús derecha", "Modificadores"},
        {0xe6, 100, "Alt derecho", "Modificadores"},
        {0xe7, 126, "Super derecha", "Modificadores"},
        // Multimedia y sistema
        {0xe8, 164, "Reproducir / pausar", "Multimedia y sistema"},
        {0xe9, 166, "Detener", "Multimedia y sistema"},
        {0xea, 165, "Pista anterior", "Multimedia y sistema"},
        {0xeb, 163, "Pista siguiente", "Multimedia y sistema"},
        {0xec, 161, "Expulsar", "Multimedia y sistema"},
        {0xed, 115, "Subir volumen", "Multimedia y sistema"},
        {0xee, 114, "Bajar volumen", "Multimedia y sistema"},
        {0xef, 113, "Silenciar", "Multimedia y sistema"},
        {0xf0, 150, "Navegador web", "Multimedia y sistema"},
        {0xf1, 158, "Atrás", "Multimedia y sistema"},
        {0xf2, 159, "Adelante", "Multimedia y sistema"},
        {0xf3, 128, "Parar", "Multimedia y sistema"},
        {0xf4, 136, "Buscar", "Multimedia y sistema"},
        {0xf5, 177, "Subir la página", "Multimedia y sistema"},
        {0xf6, 178, "Bajar la página", "Multimedia y sistema"},
        {0xf7, 176, "Editar", "Multimedia y sistema"},
        {0xf8, 142, "Suspender", "Multimedia y sistema"},
        {0xf9, 152, "Bloquear la pantalla", "Multimedia y sistema"},
        {0xfa, 173, "Actualizar", "Multimedia y sistema"},
        {0xfb, 140, "Calculadora", "Multimedia y sistema"},
        {0x66, 116, "Apagar", "Multimedia y sistema"},
    };
    return lista;
}

QString nombreTecla(quint8 hid)
{
    for (const Tecla &t : teclas())
        if (t.hid == hid)
            return QString::fromUtf8(t.nombre);
    return QStringLiteral("Tecla 0x%1").arg(hid, 2, 16, QLatin1Char('0'));
}

quint8 hidDesdeEvdev(int evdev)
{
    if (evdev > 0)
        for (const Tecla &t : teclas())
            if (t.evdev == evdev)
                return t.hid;
    return 0;
}

const QList<Modificador> &modificadores()
{
    static const QList<Modificador> lista{
        {0x01, 0xe0, "Ctrl"},          {0x02, 0xe1, "Mayús"},         {0x04, 0xe2, "Alt"},          {0x08, 0xe3, "Super"},
        {0x10, 0xe4, "Ctrl derecho"},  {0x20, 0xe5, "Mayús derecha"}, {0x40, 0xe6, "Alt derecho"},  {0x80, 0xe7, "Super derecha"},
    };
    return lista;
}

QString nombreModificadores(quint8 bits)
{
    QString texto;
    for (const Modificador &m : modificadores())
        if (bits & m.bit)
            texto += QString::fromUtf8(m.nombre) + QStringLiteral(" + ");
    return texto;
}
