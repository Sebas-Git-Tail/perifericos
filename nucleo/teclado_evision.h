// Teclados Evision (320f:5000): el efecto de las luces y el color de cada tecla.
//
// Se habla por la interfaz 1 con paquetes de 64 bytes:
//   [0]=04 [1..2]=suma [3]=orden [4]=largo [5..6]=posición [8…]=datos
// y el teclado contesta repitiendo la orden, el largo y la posición. El protocolo sale del driver de OpenRGB
// (GPL-2.0-or-later); el modo directo, de los EVision V2, y anda igual en este teclado.
//
// Las teclas NO se reasignan a propósito: rgb_keyboard avisa que escribir ese mapa puede arruinar el teclado.
#pragma once

#include <QByteArray>
#include <QColor>
#include <QList>
#include <QString>

class CanalHid;

namespace evision {

constexpr quint16 VENDEDOR = 0x320f, PRODUCTO = 0x5000, PAGINA = 0xff1c;
constexpr int LUCES = 126;
constexpr int BYTES_COLORES = LUCES * 3;
constexpr int PAQUETE = 54;                 // 18 luces por paquete

enum class Direccion { Ninguna, Horizontal, Vertical };
struct Efecto
{
    quint8 codigo;
    const char *nombre;
    bool usaColor, usaVelocidad;
    Direccion direccion;
};
constexpr quint8 EFECTO_POR_TECLA = 0x14;
const QList<Efecto> &efectos();
const Efecto *efectoPorCodigo(quint8 codigo);

// Dónde está cada tecla en el teclado de 60 % (ANSI): luz, posición y ancho en unidades de tecla
struct TeclaFisica
{
    int luz;
    qreal x, ancho;
    int fila;
    const char *nombre;
};
constexpr int UNIDADES_ANCHO = 15, FILAS = 5;
const QList<TeclaFisica> &teclasFisicas();

struct Estado
{
    quint8 efecto = 0x06;
    int brillo = 4;             // 0 a 4
    int velocidad = 3;          // 0 rápido … 5 lento, como lo guarda el teclado
    quint8 direccion = 0;       // horizontal: 0 y 1 · vertical: 2 y 3
    quint8 multicolor = 0;      // distinto de 0 = colores al azar en vez de «color»
    QColor color = Qt::white;
    QByteArray colores = QByteArray(BYTES_COLORES, '\0');   // r g b de cada luz, para el efecto «por tecla»

    QColor luz(int indice) const;
    void ponerLuz(int indice, const QColor &color);
    bool mismoEfecto(const Estado &o) const;
    bool operator==(const Estado &o) const { return mismoEfecto(o) && colores == o.colores; }
    bool operator!=(const Estado &o) const { return !(*this == o); }
};

QByteArray paquete(quint8 orden, const QByteArray &datos, int largo, int posicion);

class Teclado
{
public:
    explicit Teclado(CanalHid &canal) : canal_(canal) {}

    bool leer(Estado &estado);
    // Manda solo lo que cambió respecto de «anterior» (los colores se graban en el teclado) y lo comprueba
    bool escribir(const Estado &estado, const Estado &anterior);
    // Muestra colores sin grabarlos. Si no llega nada en ~200 ms, el teclado vuelve solo a su efecto
    // Con «yaMostrados» manda solo los paquetes que cambiaron (o uno cualquiera, para que no se corte)
    bool mostrar(const QByteArray &colores, const QByteArray &yaMostrados = {});
    bool dejarDeMostrar();
    QString error() const { return error_; }

private:
    QByteArray pedir(quint8 orden, const QByteArray &datos, int largo, int posicion);

    CanalHid &canal_;
    QString error_;
};

} // namespace evision
