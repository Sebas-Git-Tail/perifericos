// Redragon M808-KS Storm Pro, inalámbrico (receptor 25a7:fa07, por cable 25a7:fa08).
//
// El chip es de Compx y se le habla por la interfaz 1: un reporte «feature» de 17 bytes y la respuesta por el
// reporte de entrada 9, con el mismo formato:
//   [0]=08 [1]=orden [2]=0 (en la respuesta, 0 = aceptado) [3..4]=dirección [5]=largo [6…15]=datos [16]=suma
// La suma de los 17 bytes da 0x55, y la de cada registro de la memoria también.
//
// El protocolo lo descifraron open-m711pro (https://github.com/mateusands/open-m711pro) y m913-ctl
// (https://github.com/Qehbr/m913-ctl), los dos GPL-3.0. La memoria del M808-KS es igual a la del M711 Pro, y acá se
// mandan solo registros que open-m711pro comprobó en ese mouse. El mismo USB lo usan otros con la memoria
// distinta (M913, E-YOOSO X-33): Config::desde los reconoce y los rechaza.
#pragma once

#include <QByteArray>
#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>

#include <array>
#include <functional>

class CanalHid;

namespace compx {

constexpr quint16 VENDEDOR = 0x25a7, RECEPTOR = 0xfa07, CABLE = 0xfa08, PAGINA = 0xff02;
constexpr int NIVELES = 5, REGISTROS = 16;
constexpr int BYTES_MEMORIA = 0xa8;         // lo que se lee: todos los ajustes conocidos
constexpr std::array<int, 4> RESPUESTAS_HZ{125, 250, 500, 1000};

// Los 8 botones del mouse. «registro» es su lugar en la tabla de 16; los otros no los dispara ningún botón
struct BotonFisico { int registro; const char *nombre; };
const QList<BotonFisico> &botonesFisicos();

// Lo que hace un botón: tres bytes y, si es una tecla o multimedia, los eventos (de 3 bytes) de su ranura
struct Accion
{
    std::array<quint8, 3> codigo{};
    QByteArray eventos;
    bool operator==(const Accion &o) const { return codigo == o.codigo && eventos == o.eventos; }
    bool operator!=(const Accion &o) const { return !(*this == o); }
};
struct AccionConNombre { Accion accion; QString nombre, grupo; };
const QList<AccionConNombre> &accionesSimples();
// Tecla con modificadores (bits de teclas.h). El mouse acepta hasta MAX_TECLAS entre todas; si no entran, Accion{}
constexpr int MAX_TECLAS = 3;
Accion accionTecla(quint8 hid, quint8 modificadores = 0);
bool esTecla(const Accion &accion, quint8 *hid = nullptr, quint8 *modificadores = nullptr);
QString describir(const Accion &accion);

struct Efecto
{
    quint8 codigo;
    const char *nombre;
    bool usaColor, usaVelocidad;
    quint8 velocidad;           // la que pone el programa oficial al elegirlo
};
const QList<Efecto> &efectos();
constexpr int VELOCIDADES = 10;             // de 1 (lenta) a 10; el mouse guarda 0xf0 (lenta) a 0x08 (rápida)

const QList<int> &valoresDpi();             // 100 a 16000, de a 100

struct Trama { int direccion; QByteArray datos; };

// Una copia de la memoria del mouse. Lo que no se conoce queda como estaba y nunca se escribe
class Config
{
public:
    Config() : Config(deFabrica()) {}
    static Config deFabrica();
    // false = la memoria no es la de este mouse, o está dañada («error» lo explica). «ranuras» tiene REGISTROS partes
    static bool desde(const QByteArray &memoria, const QList<QByteArray> &ranuras, Config &config, QString *error);

    const QByteArray &memoria() const { return memoria_; }
    const QList<QByteArray> &ranuras() const { return ranuras_; }

    int hz() const;                         // 0 = valor desconocido
    void ponerHz(int hz);
    int dpi(int nivel) const;
    void ponerDpi(int nivel, int dpi);      // uno de valoresDpi()
    QColor colorNivel(int nivel) const;
    void ponerColorNivel(int nivel, const QColor &color);
    quint8 luzDpi() const;                  // 0 = apagada
    void ponerLuzDpi(quint8 modo);

    quint8 efecto() const;
    void ponerEfecto(quint8 codigo);
    QColor color() const;
    void ponerColor(const QColor &color);
    int brillo() const;                     // 0 a 100
    void ponerBrillo(int porciento);
    int velocidad() const;                  // 1 a VELOCIDADES
    void ponerVelocidad(int velocidad);
    void ponerVelocidadCruda(quint8 valor);

    Accion accion(int registro) const;
    void ponerAccion(int registro, const Accion &accion);

    QStringList problemas() const;          // por qué no conviene mandarla (vacío = está bien)

private:
    explicit Config(const QByteArray &memoria) : memoria_(memoria), ranuras_(REGISTROS) {}
    quint8 en(int direccion) const { return quint8(memoria_.at(direccion)); }
    void ponerRegistro(int direccion, const QByteArray &datos);     // agrega la suma

    QByteArray memoria_;
    QList<QByteArray> ranuras_;             // los eventos de cada botón que los usa, con su suma; si no se entienden, la ranura entera
};

// Lo que hay que escribir para pasar de «actual» a «nueva», con los mismos tamaños que usa el programa oficial
QList<Trama> cambios(const Config &nueva, const Config &actual);
QByteArray pedido(quint8 orden, int direccion = 0, const QByteArray &datos = {}, int largo = -1);

struct Bateria
{
    int porciento = -1;         // de a 10; -1 = no se sabe
    bool cargando = false;
};

using Avance = std::function<void(int hecho, int total)>;

class Mouse
{
public:
    explicit Mouse(CanalHid &canal) : canal_(canal) {}

    bool leer(Config &config, const Avance &avance = {});
    // Relee el mouse (puede ser otro que el de la última lectura), manda solo lo distinto y lo vuelve a leer para comprobarlo
    bool escribir(const Config &nueva, const Avance &avance = {});
    bool escribioAlgo() const { return escribioAlgo_; }     // si «escribir» falló, puede haber quedado a medias
    bool leerBateria(Bateria &bateria);
    QString error() const { return error_; }

private:
    QByteArray pedir(quint8 orden, int direccion = 0, const QByteArray &datos = {}, int largo = -1);
    QByteArray leerMemoria(int direccion, int largo);

    CanalHid &canal_;
    QString error_;
    bool escribioAlgo_ = false;
};

} // namespace compx
