#include "teclado_evision.h"

#include "canalhid.h"

#include <QElapsedTimer>

namespace evision {

namespace {

enum Orden : quint8 {
    LeerConfig = 0x05,
    PonerConfig = 0x06,
    LeerColores = 0x10,
    PonerColores = 0x11,
    MostrarColores = 0x12,
    DejarDeMostrar = 0x13,
};

constexpr int LARGO_PAQUETE = 64, CABECERA = 8;
constexpr int BYTES_CONFIG = 8;             // efecto, brillo, velocidad, dirección, multicolor, r, g, b
constexpr int ESPERA_MS = 1000;

QByteArray configEnBytes(const Estado &e)
{
    QByteArray b;
    for (int v : {int(e.efecto), e.brillo, e.velocidad, int(e.direccion), int(e.multicolor), e.color.red(),
                  e.color.green(), e.color.blue()})
        b.append(char(v));
    return b;
}

} // namespace

const QList<Efecto> &efectos()
{
    // Los nombres describen lo que se ve; los códigos y qué usa cada uno, de OpenRGB
    static const QList<Efecto> lista{
        {EFECTO_POR_TECLA, "Un color por tecla", false, false, Direccion::Ninguna},
        {0x06, "Color fijo", true, false, Direccion::Ninguna},
        {0x05, "Respiración", true, true, Direccion::Ninguna},
        {0x04, "Cambio de color", false, true, Direccion::Ninguna},
        {0x02, "Ola larga", true, true, Direccion::Horizontal},
        {0x01, "Ola corta", true, true, Direccion::Horizontal},
        {0x0c, "Ola vertical", true, true, Direccion::Vertical},
        {0x03, "Rueda de colores", true, true, Direccion::Horizontal},
        {0x12, "Círculo arcoíris", false, false, Direccion::Ninguna},
        {0x0b, "Flores", true, true, Direccion::Ninguna},
        {0x0d, "Huracán", true, true, Direccion::Ninguna},
        {0x0e, "Acumulación", true, true, Direccion::Ninguna},
        {0x0a, "Estrellas", true, true, Direccion::Ninguna},
        {0x0f, "Estrellas lentas", true, true, Direccion::Ninguna},
        {0x10, "Ida y vuelta", true, false, Direccion::Ninguna},
        {0x07, "Tecla apretada", true, true, Direccion::Ninguna},
        {0x08, "Onda al apretar", true, true, Direccion::Ninguna},
        {0x09, "Línea al apretar", true, true, Direccion::Ninguna},
    };
    return lista;
}

const Efecto *efectoPorCodigo(quint8 codigo)
{
    for (const Efecto &e : efectos())
        if (e.codigo == codigo)
            return &e;
    return nullptr;
}

const QList<TeclaFisica> &teclasFisicas()
{
    static const QList<TeclaFisica> lista = [] {
        struct T { int luz; qreal ancho; const char *nombre; };
        // La numeración de las luces se comprobó a mano en el teclado (la fila de abajo no sigue la de OpenRGB)
        const QList<QList<T>> filas{
            {{21, 1, "`"}, {22, 1, "1"}, {23, 1, "2"}, {24, 1, "3"}, {25, 1, "4"}, {26, 1, "5"}, {27, 1, "6"}, {28, 1, "7"},
             {29, 1, "8"}, {30, 1, "9"}, {31, 1, "0"}, {32, 1, "-"}, {33, 1, "="}, {34, 2, "Retroceso"}},
            {{42, 1.5, "Tab"}, {43, 1, "Q"}, {44, 1, "W"}, {45, 1, "E"}, {46, 1, "R"}, {47, 1, "T"}, {48, 1, "Y"}, {49, 1, "U"},
             {50, 1, "I"}, {51, 1, "O"}, {52, 1, "P"}, {53, 1, "["}, {54, 1, "]"}, {55, 1.5, "\\"}},
            {{63, 1.75, "Bloq"}, {64, 1, "A"}, {65, 1, "S"}, {66, 1, "D"}, {67, 1, "F"}, {68, 1, "G"}, {69, 1, "H"}, {70, 1, "J"},
             {71, 1, "K"}, {72, 1, "L"}, {73, 1, ";"}, {74, 1, "'"}, {76, 2.25, "Enter"}},
            {{84, 2.25, "Mayús"}, {86, 1, "Z"}, {87, 1, "X"}, {88, 1, "C"}, {89, 1, "V"}, {90, 1, "B"}, {91, 1, "N"}, {92, 1, "M"},
             {93, 1, ","}, {94, 1, "."}, {95, 1, "/"}, {97, 2.75, "Mayús"}},
            {{105, 1.25, "Ctrl"}, {106, 1.25, "Super"}, {107, 1.25, "Alt"}, {108, 6.25, "Espacio"}, {115, 1.25, "Alt"},
             {116, 1.25, "Fn"}, {117, 1.25, "Menú"}, {118, 1.25, "Ctrl"}},
        };
        QList<TeclaFisica> teclas;
        for (int fila = 0; fila < filas.size(); ++fila) {
            qreal x = 0;
            for (const T &t : filas.at(fila)) {
                teclas << TeclaFisica{t.luz, x, t.ancho, fila, t.nombre};
                x += t.ancho;
            }
        }
        return teclas;
    }();
    return lista;
}

QColor Estado::luz(int i) const
{
    return QColor(quint8(colores.at(3 * i)), quint8(colores.at(3 * i + 1)), quint8(colores.at(3 * i + 2)));
}

void Estado::ponerLuz(int i, const QColor &c)
{
    colores[3 * i] = char(c.red());
    colores[3 * i + 1] = char(c.green());
    colores[3 * i + 2] = char(c.blue());
}

bool Estado::mismoEfecto(const Estado &o) const
{
    return configEnBytes(*this) == configEnBytes(o);
}

QByteArray paquete(quint8 orden, const QByteArray &datos, int largo, int posicion)
{
    QByteArray p(LARGO_PAQUETE, '\0');
    p[0] = 0x04;
    p[3] = char(orden);
    p[4] = char(largo);
    p[5] = char(posicion & 0xff);
    p[6] = char(posicion >> 8);
    p.replace(CABECERA, datos.size(), datos);
    quint16 suma = 0;
    for (int i = 3; i < LARGO_PAQUETE; ++i)
        suma = quint16(suma + quint8(p.at(i)));
    p[1] = char(suma & 0xff);
    p[2] = char(suma >> 8);
    return p;
}

QByteArray Teclado::pedir(quint8 orden, const QByteArray &datos, int largo, int posicion)
{
    const QByteArray p = paquete(orden, datos, largo, posicion);
    if (!canal_.escribir(p)) {
        error_ = canal_.error();
        return {};
    }
    // Por el mismo hidraw también llegan las respuestas a otros programas (el de Bad Apple, por ejemplo):
    // se espera la que corresponde a este pedido
    QElapsedTimer reloj;
    reloj.start();
    while (reloj.elapsed() < ESPERA_MS) {
        const QByteArray r = canal_.leer(int(ESPERA_MS - reloj.elapsed()));
        if (r.isEmpty()) {
            error_ = canal_.error();
            return {};
        }
        if (r.size() == LARGO_PAQUETE && r.at(0) == 0x04 && r.mid(3, 4) == p.mid(3, 4))
            return r;
    }
    error_ = QStringLiteral("El teclado no respondió.");
    return {};
}

bool Teclado::leer(Estado &estado)
{
    Estado e;
    QByteArray r = pedir(LeerConfig, {}, BYTES_CONFIG, 0);
    if (r.isEmpty())
        return false;
    const auto en = [&r](int i) { return quint8(r.at(CABECERA + i)); };
    e.efecto = en(0);
    e.brillo = en(1);
    e.velocidad = en(2);
    e.direccion = en(3);
    e.multicolor = en(4);
    e.color = QColor(en(5), en(6), en(7));
    for (int posicion = 0; posicion < BYTES_COLORES; posicion += PAQUETE) {
        if ((r = pedir(LeerColores, {}, PAQUETE, posicion)).isEmpty())
            return false;
        e.colores.replace(posicion, PAQUETE, r.mid(CABECERA, PAQUETE));
    }
    estado = e;
    return true;
}

bool Teclado::escribir(const Estado &estado, const Estado &anterior)
{
    if (!estado.mismoEfecto(anterior) && pedir(PonerConfig, configEnBytes(estado), BYTES_CONFIG, 0).isEmpty())
        return false;
    for (int posicion = 0; posicion < BYTES_COLORES; posicion += PAQUETE) {
        const QByteArray trozo = estado.colores.mid(posicion, PAQUETE);
        if (trozo != anterior.colores.mid(posicion, PAQUETE) && pedir(PonerColores, trozo, PAQUETE, posicion).isEmpty())
            return false;
    }
    Estado leido;
    if (!leer(leido))
        return false;
    if (leido != estado) {
        error_ = QStringLiteral("El teclado no guardó bien las luces.");
        return false;
    }
    return true;
}

bool Teclado::mostrar(const QByteArray &colores, const QByteArray &yaMostrados)
{
    const bool igual = colores == yaMostrados;
    for (int posicion = 0; posicion < BYTES_COLORES; posicion += PAQUETE) {
        const QByteArray trozo = colores.mid(posicion, PAQUETE);
        const bool falta = igual ? posicion == 0 : trozo != yaMostrados.mid(posicion, PAQUETE);
        if (falta && pedir(MostrarColores, trozo, PAQUETE, posicion).isEmpty())
            return false;
    }
    return true;
}

bool Teclado::dejarDeMostrar()
{
    return !pedir(DejarDeMostrar, {}, 0, 0).isEmpty();
}

} // namespace evision
