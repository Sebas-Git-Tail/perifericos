// Redragon M908 Impact (04d9:fc4d): leer y escribir toda su configuración.
//
// El mouse tiene una memoria a la que se le habla por la interfaz 2 con reportes «feature» de 16, 64 y 256
// bytes (números 2, 3 y 4): [reporte] [f2 leer | f3 escribir] [dirección, 2 bytes] [largo] 0 0 0 [datos…].
// Con f1 02 xx se le avisa qué parte cambió y f5 00 / f5 01 abren y cierran la conversación. El protocolo
// lo descifró mouse_m908 (https://github.com/dokutan/mouse_m908, GPL-3.0); acá se manda la misma secuencia que
// el programa oficial de Windows (tests/tst_mouse.cpp la compara byte por byte con una captura).
#pragma once

#include "acciones.h"
#include "macros.h"

#include <QByteArray>
#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>

#include <array>
#include <functional>

class CanalHid;

namespace m908 {

constexpr quint16 VENDEDOR = 0x04d9, PRODUCTO = 0xfc4d, PAGINA = 0xffa0;
constexpr int PERFILES = 5, NIVELES = 5, BOTONES = 20, MACROS = 15;

// Efecto de las luces: dos bytes, que se guardan separados
struct Efecto
{
    quint8 modo, variante;
    const char *nombre;
    bool usaColor, usaVelocidad;
};
const QList<Efecto> &efectos();

const QList<int> &valoresDpi();                 // 200 a 12400, los que acepta el sensor
constexpr std::array<int, 4> RESPUESTAS_HZ{125, 250, 500, 1000};
QString nombreBotonFisico(int indice);          // 0 a 19, en el orden del mouse

struct NivelDpi
{
    bool activo = true;
    quint16 codigo = 0x0016;    // como lo guarda el mouse (byte bajo primero)
    int dpi() const;            // 0 = un código que no está en valoresDpi()
    void ponerDpi(int dpi);     // tiene que ser uno de valoresDpi()
    bool operator==(const NivelDpi &o) const { return activo == o.activo && codigo == o.codigo; }
};

struct Perfil
{
    QColor color = Qt::white;
    quint8 modoLuz = 0x01, varianteLuz = 0x02;  // fijo
    int velocidadLuz = 8;       // 1 a 8
    int brillo = 3;             // 1 a 3
    int nivelActual = 0;        // nivel de DPI en uso
    std::array<NivelDpi, NIVELES> dpi;
    quint8 respuesta = 0x01;    // 8 = 125 Hz, 4 = 250, 2 = 500, 1 = 1000
    int rueda = 1;              // líneas por paso (1 a 63); el mouse no deja leerlo
    std::array<Accion, BOTONES> botones{};

    int hz() const;             // 0 = valor desconocido
    void ponerHz(int hz);
    bool operator==(const Perfil &o) const;
    bool operator!=(const Perfil &o) const { return !(*this == o); }
};

struct Config
{
    int perfilActivo = 0;       // 0 a 4
    std::array<Perfil, PERFILES> perfiles;
    std::array<QByteArray, MACROS> macros;      // BYTES_MACRO cada una

    static Config deFabrica();
    // Por qué no conviene mandar esta configuración (vacío = está bien): dejaría el mouse sin usar
    QStringList problemas() const;
    bool operator==(const Config &o) const;
    bool operator!=(const Config &o) const { return !(*this == o); }
};

// Los pasos que se le mandan al mouse, en orden (cada uno es un reporte «feature»)
QList<QByteArray> tramasConfig(const Config &config);       // todo menos las macros
QList<QByteArray> tramasPerfilActivo(int perfil);
QList<QByteArray> tramasMacro(int indice, const QByteArray &bytes);

using Avance = std::function<void(int hecho, int total)>;

class Mouse
{
public:
    explicit Mouse(CanalHid &canal) : canal_(canal) {}

    // La velocidad de la rueda no se puede leer: queda la de «config»
    bool leer(Config &config, const Avance &avance = {});
    // Manda la configuración y las macros de «cuales» (índices), y la vuelve a leer para comprobarla
    bool escribir(const Config &config, const QList<int> &cuales, const Avance &avance = {});
    bool usarPerfil(int perfil);
    QString error() const { return error_; }

private:
    QByteArray leerMemoria(quint8 reporte, int direccion, int largo);
    bool mandar(const QList<QByteArray> &tramas, const std::function<void()> &porTrama = {});

    CanalHid &canal_;
    QString error_;
};

} // namespace m908
