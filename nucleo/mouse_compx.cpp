#include "mouse_compx.h"

#include "canalhid.h"
#include "teclas.h"

#include <QElapsedTimer>

#include <algorithm>
#include <cmath>

namespace compx {

namespace {

constexpr quint8 ORDEN_BATERIA = 0x04, ORDEN_ESCRIBIR = 0x07, ORDEN_LEER = 0x08;
constexpr int BYTES_PEDIDO = 17, CABECERA = 6, MAX_DATOS = 10;
constexpr int INTENTOS = 3, ESPERA_MS = 400;

// Direcciones de la memoria del mouse
constexpr int DIR_RESPUESTA = 0x00;     // valor, suma
constexpr int DIR_DPI = 0x0c;           // 5 × (x y 0 suma)
constexpr int DIR_COLORES = 0x2c;       // 5 × (r g b suma)
constexpr int DIR_LUZ_DPI = 0x4c;       // modo, suma; siguen el brillo y la velocidad, cada uno con su suma
constexpr int DIR_BOTONES = 0x60;       // 16 × (tipo a b suma)
constexpr int DIR_LUZ = 0xa0;           // efecto r g b velocidad brillo suma
constexpr int DIR_RANURAS = 0x100;      // 32 bytes por botón: cantidad, eventos de 3 bytes, suma
constexpr int LARGO_LUZ = 7, LARGO_RANURA = 0x20;
constexpr int MAX_EVENTOS = 2 * MAX_TECLAS;     // con más, el mouse contesta que sí pero no lo guarda (m913ctl)

constexpr quint8 TIPO_CLIC = 0x01, TIPO_DPI = 0x02, TIPO_REPETIR = 0x04, TIPO_EVENTOS = 0x05, TIPO_MACRO = 0x06,
                 TIPO_RESPUESTA = 0x07, TIPO_LUCES = 0x08, TIPO_FABRICA = 0x09;
constexpr std::array<quint8, 3> CLIC_IZQUIERDO{TIPO_CLIC, 0x01, 0x00};
// El registro 6 trae «volver a fábrica» y ningún botón lo dispara. En el M913 ahí está el clic derecho
constexpr int REGISTRO_FABRICA = 6;

constexpr quint8 MODIFICADOR = 0x80, TECLA = 0x81, MULTIMEDIA = 0x82;     // apretar; soltar es 0x40, 0x41 y 0x42
constexpr quint8 soltar(quint8 apretar) { return quint8((apretar & 0x0f) | 0x40); }

quint8 suma(const QByteArray &datos)
{
    quint8 s = 0x55;
    for (char c : datos)
        s = quint8(s - quint8(c));
    return s;
}

QByteArray cerrado(const QByteArray &datos) { return datos + char(suma(datos)); }
bool sumaBien(const QByteArray &registro) { return suma(registro) == 0; }

QByteArray bytes(std::initializer_list<int> valores)
{
    QByteArray b;
    for (int v : valores)
        b.append(char(v));
    return b;
}

// La tabla del sensor (PMW3335), como la escribe el programa oficial. No es una fórmula: 200 DPI no la sigue
const QByteArray &codigosDpi()
{
    static const QByteArray tabla = QByteArray::fromHex(
        "00020304050607090a0b0c0d0e1011121314161718191a1b1d1e1f20212325262728292a2c2d2e2f"
        "30323334353638393a3b3c3e3f40414244454647484a4b4c4d4e5051525354565758595a5c5d5e5f"
        "60626364656668696a6b6c6e6f70717274757677787a7b7c7d7e8081828384868788898a8c8d8e8f"
        "90929394959698999a9b9c9e9fa0a1a2a4a5a6a7a8aaabacadaeb0b1b2b3b4b5b6b7b8b9babbbcbd");
    return tabla;
}

// Largo del registro de eventos (con su cantidad y su suma), o 0 si no es uno válido
int largoRanura(const QByteArray &ranura)
{
    const int cantidad = ranura.isEmpty() ? 0 : quint8(ranura.at(0));
    const int largo = 1 + 3 * cantidad + 1;
    return cantidad >= 1 && cantidad <= MAX_EVENTOS && ranura.size() >= largo && sumaBien(ranura.left(largo)) ? largo : 0;
}

Accion conEventos(const QList<QPair<quint8, quint16>> &apretar)
{
    Accion a{{TIPO_EVENTOS, 0, 0}, {}};
    for (const auto &[tipo, codigo] : apretar)
        a.eventos += bytes({tipo, codigo & 0xff, codigo >> 8});
    for (const auto &[tipo, codigo] : apretar)
        a.eventos += bytes({soltar(tipo), codigo & 0xff, codigo >> 8});
    return a;
}

bool fallar(QString *error, const QString &texto)
{
    if (error)
        *error = texto;
    return false;
}

} // namespace

const QList<BotonFisico> &botonesFisicos()
{
    static const QList<BotonFisico> lista{
        {0, "Clic izquierdo"}, {1, "Clic derecho"}, {2, "Clic de la rueda"}, {10, "DPI +"},
        {11, "DPI −"}, {9, "Frecuencia (Hz)"}, {4, "Lateral adelante"}, {3, "Lateral atrás"},
    };
    return lista;
}

const QList<Efecto> &efectos()
{
    // El Neon (3) del programa oficial falta a propósito: nadie lo comprobó
    static const QList<Efecto> lista{
        {0x02, "Color fijo", true, false, 0x96},
        {0x01, "Respiración", true, true, 0xbe},
        {0x00, "Arcoíris", false, true, 0x13},
        {0x04, "Apagadas", false, false, 0x96},
    };
    return lista;
}

const QList<int> &valoresDpi()
{
    static const QList<int> lista = [] {
        QList<int> v;
        for (int i = 0; i < codigosDpi().size(); ++i)
            v << (i + 1) * 100;
        return v;
    }();
    return lista;
}

const QList<AccionConNombre> &accionesSimples()
{
    static const QList<AccionConNombre> lista = [] {
        const QString mouse = QStringLiteral("Mouse"), dpi = QStringLiteral("DPI y luces"), multimedia = QStringLiteral("Multimedia");
        QList<AccionConNombre> l{
            {{CLIC_IZQUIERDO, {}}, QStringLiteral("Clic izquierdo"), mouse},
            {{{TIPO_CLIC, 0x02, 0}, {}}, QStringLiteral("Clic derecho"), mouse},
            {{{TIPO_CLIC, 0x04, 0}, {}}, QStringLiteral("Clic del medio"), mouse},
            {{{TIPO_CLIC, 0x08, 0}, {}}, QStringLiteral("Atrás"), mouse},
            {{{TIPO_CLIC, 0x10, 0}, {}}, QStringLiteral("Adelante"), mouse},
            {{{TIPO_REPETIR, 0x32, 2}, {}}, QStringLiteral("Doble clic"), mouse},
            {{{TIPO_REPETIR, 0x32, 3}, {}}, QStringLiteral("Triple clic"), mouse},
            {{{TIPO_DPI, 0x02, 0}, {}}, QStringLiteral("Subir DPI"), dpi},
            {{{TIPO_DPI, 0x03, 0}, {}}, QStringLiteral("Bajar DPI"), dpi},
            {{{TIPO_DPI, 0x01, 0}, {}}, QStringLiteral("Pasar al DPI siguiente"), dpi},
            {{{TIPO_RESPUESTA, 0, 0}, {}}, QStringLiteral("Cambiar la frecuencia de respuesta"), dpi},
            {{{TIPO_LUCES, 0, 0}, {}}, QStringLiteral("Prender o apagar las luces"), dpi},
        };
        const QList<QPair<quint16, QString>> usos{
            {quint16(0x00cd), QStringLiteral("Reproducir / pausar")}, {quint16(0x00b7), QStringLiteral("Detener")},
            {quint16(0x00b6), QStringLiteral("Pista anterior")},      {quint16(0x00b5), QStringLiteral("Pista siguiente")},
            {quint16(0x00e9), QStringLiteral("Subir volumen")},       {quint16(0x00ea), QStringLiteral("Bajar volumen")},
            {quint16(0x00e2), QStringLiteral("Silenciar")}};
        for (const auto &[uso, nombre] : usos)
            l << AccionConNombre{conEventos({{MULTIMEDIA, uso}}), nombre, multimedia};
        return l;
    }();
    return lista;
}

Accion accionTecla(quint8 hid, quint8 mods)
{
    // Un modificador solo (Ctrl, por ejemplo) también va como modificador
    if (hid >= 0xe0 && hid <= 0xe7) {
        mods |= quint8(1 << (hid - 0xe0));
        hid = 0;
    }
    QList<QPair<quint8, quint16>> apretar;
    for (const Modificador &m : modificadores())
        if (mods & m.bit)
            apretar << qMakePair(MODIFICADOR, quint16(m.bit));
    if (hid)
        apretar << qMakePair(TECLA, quint16(hid));
    return apretar.isEmpty() || apretar.size() > MAX_TECLAS ? Accion{} : conEventos(apretar);
}

bool esTecla(const Accion &a, quint8 *hid, quint8 *modificadoresUsados)
{
    if (a.codigo[0] != TIPO_EVENTOS)
        return false;
    quint8 tecla = 0, mods = 0;
    for (int i = 0; i + 2 < a.eventos.size() / 2; i += 3) {
        const quint8 tipo = quint8(a.eventos.at(i)), codigo = quint8(a.eventos.at(i + 1));
        if (tipo == MODIFICADOR)
            mods |= codigo;
        else if (tipo == TECLA)
            tecla = codigo;
    }
    if (!tecla && mods) {                               // solo modificadores: el último hace de tecla
        const auto ultimo = std::find_if(modificadores().rbegin(), modificadores().rend(), [mods](const Modificador &m) { return mods & m.bit; });
        tecla = ultimo->hid;
        mods &= quint8(~ultimo->bit);
    }
    if (!tecla || accionTecla(tecla, mods) != a)        // cualquier otra secuencia no es una tecla sola
        return false;
    if (hid)
        *hid = tecla;
    if (modificadoresUsados)
        *modificadoresUsados = mods;
    return true;
}

QString describir(const Accion &a)
{
    for (const AccionConNombre &s : accionesSimples())
        if (s.accion == a)
            return s.nombre;
    quint8 hid = 0, mods = 0;
    if (esTecla(a, &hid, &mods))
        return nombreModificadores(mods) + nombreTecla(hid);
    switch (a.codigo[0]) {
    case 0x00: return QStringLiteral("Nada");
    case TIPO_REPETIR: return QStringLiteral("Disparo: %1 clics").arg(a.codigo[2]);
    case TIPO_MACRO: return QStringLiteral("Macro del programa de Windows");
    case TIPO_FABRICA: return QStringLiteral("Volver a la configuración de fábrica");
    default: break;
    }
    return QStringLiteral("Otra (%1 %2 %3)").arg(a.codigo[0], 2, 16, QLatin1Char('0')).arg(a.codigo[1], 2, 16, QLatin1Char('0'))
        .arg(a.codigo[2], 2, 16, QLatin1Char('0'));
}

Config Config::deFabrica()
{
    // Leída de un M808-KS sin configurar. Los DPI, sus colores y la luz son los que open-m711pro da como de fábrica
    return Config(QByteArray::fromHex(
        "0154055001540055005500550b0b003f171700272f2f00f75f5f0097bdbd00dbbdbd00dbbdbd00dbbdbd00dbff000056"
        "0000ff5600ff0056ffff0057ff8000d6ff00ff57ff7d7d5c7d7dff5c025380d503520055ff00ff57035280d503520055"
        "0101005301020052010400500108004c01100044000000550900004c00000055000000550700004e0202005102030050"
        "0000005500000055000000550000005500ff000013ff4400"));
}

bool Config::desde(const QByteArray &memoria, const QList<QByteArray> &ranuras, Config &config, QString *error)
{
    if (memoria.size() != BYTES_MEMORIA || ranuras.size() != REGISTROS)
        return fallar(error, QStringLiteral("La configuración está incompleta."));
    Config c(memoria);
    bool bien = sumaBien(memoria.mid(DIR_RESPUESTA, 2)) && sumaBien(memoria.mid(DIR_LUZ, LARGO_LUZ));
    for (int i = 0; i < NIVELES; ++i)
        bien = bien && sumaBien(memoria.mid(DIR_DPI + 4 * i, 4)) && sumaBien(memoria.mid(DIR_COLORES + 4 * i, 4));
    for (int i = 0; i < 3; ++i)
        bien = bien && sumaBien(memoria.mid(DIR_LUZ_DPI + 2 * i, 2));
    for (int i = 0; i < REGISTROS; ++i)
        bien = bien && sumaBien(memoria.mid(DIR_BOTONES + 4 * i, 4));
    if (!bien || c.accion(REGISTRO_FABRICA).codigo != std::array<quint8, 3>{TIPO_FABRICA, 0, 0})
        return fallar(error, QStringLiteral("Es otro mouse que usa el mismo receptor, y esta app todavía no lo conoce. "
                                            "No se le cambió nada."));
    for (int i = 0; i < REGISTROS; ++i) {
        if (c.en(DIR_BOTONES + 4 * i) != TIPO_EVENTOS)
            continue;
        // La que no se entiende se guarda entera, para poder devolverla tal cual desde una copia
        const int largo = largoRanura(ranuras.at(i));
        c.ranuras_[i] = ranuras.at(i).left(largo ? largo : LARGO_RANURA);
        if (!largo && c.ranuras_.at(i).size() != LARGO_RANURA)
            return fallar(error, QStringLiteral("La configuración está incompleta."));
    }
    config = c;
    return true;
}

void Config::ponerRegistro(int direccion, const QByteArray &datos)
{
    memoria_.replace(direccion, datos.size() + 1, cerrado(datos));
}

int Config::hz() const
{
    const int v = en(DIR_RESPUESTA);
    return v == 1 || v == 2 || v == 4 || v == 8 ? 1000 / v : 0;
}

void Config::ponerHz(int valor)
{
    for (int hz : RESPUESTAS_HZ)
        if (hz == valor)
            ponerRegistro(DIR_RESPUESTA, bytes({1000 / hz}));
}

int Config::dpi(int nivel) const
{
    const quint8 codigo = en(DIR_DPI + 4 * nivel);
    const qsizetype i = codigosDpi().indexOf(char(codigo));
    // Un código que no está en la tabla: el paso del sensor es de 250/3 DPI
    return i >= 0 ? int(i + 1) * 100 : int(std::lround((codigo + 1) * 250 / 3.0));
}

void Config::ponerDpi(int nivel, int dpi)
{
    if (dpi % 100 || dpi < 100 || dpi / 100 > codigosDpi().size())
        return;
    const quint8 codigo = quint8(codigosDpi().at(dpi / 100 - 1));
    ponerRegistro(DIR_DPI + 4 * nivel, bytes({codigo, codigo, 0}));
}

QColor Config::colorNivel(int nivel) const
{
    const int d = DIR_COLORES + 4 * nivel;
    return QColor(en(d), en(d + 1), en(d + 2));
}

void Config::ponerColorNivel(int nivel, const QColor &c)
{
    ponerRegistro(DIR_COLORES + 4 * nivel, bytes({c.red(), c.green(), c.blue()}));
}

quint8 Config::luzDpi() const { return en(DIR_LUZ_DPI); }
void Config::ponerLuzDpi(quint8 modo) { ponerRegistro(DIR_LUZ_DPI, bytes({modo})); }

quint8 Config::efecto() const { return en(DIR_LUZ); }
void Config::ponerEfecto(quint8 codigo) { ponerRegistro(DIR_LUZ, char(codigo) + memoria_.mid(DIR_LUZ + 1, 5)); }

QColor Config::color() const { return QColor(en(DIR_LUZ + 1), en(DIR_LUZ + 2), en(DIR_LUZ + 3)); }
void Config::ponerColor(const QColor &c)
{
    ponerRegistro(DIR_LUZ, memoria_.mid(DIR_LUZ, 1) + bytes({c.red(), c.green(), c.blue()}) + memoria_.mid(DIR_LUZ + 4, 2));
}

// Hasta 99 el brillo es el porcentaje; al 100 el programa oficial manda 0xff
int Config::brillo() const { return qMin<int>(en(DIR_LUZ + 5), 100); }
void Config::ponerBrillo(int porciento)
{
    ponerRegistro(DIR_LUZ, memoria_.mid(DIR_LUZ, 5) + char(porciento >= 100 ? 0xff : qMax(0, porciento)));
}

int Config::velocidad() const
{
    return qBound(1, 1 + int(std::lround((0xf0 - en(DIR_LUZ + 4)) * (VELOCIDADES - 1) / double(0xf0 - 0x08))), VELOCIDADES);
}

void Config::ponerVelocidad(int v)
{
    ponerVelocidadCruda(quint8(0xf0 - std::lround((qBound(1, v, VELOCIDADES) - 1) * double(0xf0 - 0x08) / (VELOCIDADES - 1))));
}

void Config::ponerVelocidadCruda(quint8 valor)
{
    ponerRegistro(DIR_LUZ, memoria_.mid(DIR_LUZ, 4) + char(valor) + memoria_.mid(DIR_LUZ + 5, 1));
}

Accion Config::accion(int registro) const
{
    const int d = DIR_BOTONES + 4 * registro;
    Accion a{{en(d), en(d + 1), en(d + 2)}, {}};
    const QByteArray &ranura = ranuras_.at(registro);
    if (a.codigo[0] == TIPO_EVENTOS && largoRanura(ranura))
        a.eventos = ranura.mid(1, ranura.size() - 2);
    return a;
}

void Config::ponerAccion(int registro, const Accion &a)
{
    if (a == accion(registro))
        return;                     // conserva también una ranura que no se entiende
    ponerRegistro(DIR_BOTONES + 4 * registro, bytes({a.codigo[0], a.codigo[1], a.codigo[2]}));
    ranuras_[registro] = a.eventos.isEmpty() ? QByteArray() : cerrado(char(a.eventos.size() / 3) + a.eventos);
}

QStringList Config::problemas() const
{
    const QList<BotonFisico> &botones = botonesFisicos();
    if (std::none_of(botones.begin(), botones.end(), [this](const BotonFisico &b) { return accion(b.registro).codigo == CLIC_IZQUIERDO; }))
        return {QStringLiteral("El mouse se queda sin clic izquierdo.")};
    return {};
}

QList<Trama> cambios(const Config &nueva, const Config &actual)
{
    QList<Trama> t;
    const auto distinto = [&](int direccion, int largo) {
        return nueva.memoria().mid(direccion, largo) != actual.memoria().mid(direccion, largo);
    };
    const auto mandar = [&](int direccion, int largo) { t << Trama{direccion, nueva.memoria().mid(direccion, largo)}; };

    if (distinto(DIR_RESPUESTA, 2))
        mandar(DIR_RESPUESTA, 2);
    for (int tabla : {DIR_DPI, DIR_COLORES}) {              // el programa oficial las manda siempre enteras
        if (distinto(tabla, 4 * NIVELES)) {
            mandar(tabla, 8);
            mandar(tabla + 8, 8);
            mandar(tabla + 16, 4);
        }
    }
    if (distinto(DIR_LUZ_DPI, 2))
        mandar(DIR_LUZ_DPI, nueva.luzDpi() ? 6 : 2);
    if (distinto(DIR_LUZ, LARGO_LUZ))
        mandar(DIR_LUZ, LARGO_LUZ);
    // Los eventos antes que el botón que los usa
    for (int i = 0; i < REGISTROS; ++i) {
        const QByteArray &ranura = nueva.ranuras().at(i);
        if (ranura != actual.ranuras().at(i))
            for (int j = 0; j < ranura.size(); j += MAX_DATOS)
                t << Trama{DIR_RANURAS + LARGO_RANURA * i + j, ranura.mid(j, MAX_DATOS)};
    }
    // Primero los que quedan con el clic izquierdo: si se corta a la mitad, el mouse nunca se queda sin él
    const auto conClic = [&](int i) {
        return std::any_of(botonesFisicos().begin(), botonesFisicos().end(), [&](const BotonFisico &b) {
            return b.registro / 2 == i / 2 && nueva.accion(b.registro).codigo == CLIC_IZQUIERDO; });
    };
    for (bool clic : {true, false})
        for (int i = 0; i < REGISTROS; i += 2)
            if (conClic(i) == clic && distinto(DIR_BOTONES + 4 * i, 8))
                mandar(DIR_BOTONES + 4 * i, 8);
    return t;
}

QByteArray pedido(quint8 orden, int direccion, const QByteArray &datos, int largo)
{
    QByteArray p = bytes({0x08, orden, 0, direccion >> 8, direccion & 0xff, largo < 0 ? int(datos.size()) : largo}) + datos;
    return cerrado(p.leftJustified(BYTES_PEDIDO - 1, '\0', true));
}

QByteArray Mouse::pedir(quint8 orden, int direccion, const QByteArray &datos, int largo)
{
    const QByteArray p = pedido(orden, direccion, datos, largo);
    for (int intento = 0; intento < INTENTOS; ++intento) {      // el receptor a veces pierde una respuesta
        if (!canal_.ponerFeature(p)) {
            error_ = canal_.error();
            return {};
        }
        QElapsedTimer reloj;
        reloj.start();
        while (reloj.elapsed() < ESPERA_MS) {
            const QByteArray r = canal_.leer(int(ESPERA_MS - reloj.elapsed()));
            if (r.isEmpty())
                break;
            // Por la misma interfaz llegan otros reportes; se busca la respuesta a este pedido
            if (r.size() != BYTES_PEDIDO || r.at(0) != 0x09 || r.at(1) != p.at(1) || !sumaBien(r))
                continue;
            if (orden != ORDEN_BATERIA && r.mid(3, 3) != p.mid(3, 3))
                continue;
            if (r.at(2) != 0) {
                error_ = QStringLiteral("El mouse rechazó el pedido (orden %1, dirección 0x%2).").arg(orden).arg(direccion, 4, 16, QLatin1Char('0'));
                return {};
            }
            return r.mid(CABECERA, MAX_DATOS);
        }
    }
    error_ = QStringLiteral("El mouse no contesta: está dormido o apagado. Movelo y volvé a intentar.");
    return {};
}

QByteArray Mouse::leerMemoria(int direccion, int largo)
{
    QByteArray todo;
    while (todo.size() < largo) {
        const int parte = qMin(MAX_DATOS, largo - int(todo.size()));
        const QByteArray r = pedir(ORDEN_LEER, direccion + int(todo.size()), {}, parte);
        if (r.isEmpty())
            return {};
        todo += r.left(parte);
    }
    return todo;
}

bool Mouse::leer(Config &config, const Avance &avance)
{
    constexpr int TOTAL = 1 + REGISTROS;
    const QByteArray memoria = leerMemoria(0, BYTES_MEMORIA);
    if (memoria.isEmpty())
        return false;
    if (avance)
        avance(1, TOTAL);
    QList<QByteArray> ranuras(REGISTROS);
    for (int i = 0; i < REGISTROS; ++i) {
        if (quint8(memoria.at(DIR_BOTONES + 4 * i)) == TIPO_EVENTOS) {
            ranuras[i] = leerMemoria(DIR_RANURAS + LARGO_RANURA * i, LARGO_RANURA);
            if (ranuras.at(i).isEmpty())
                return false;
        }
        if (avance)
            avance(2 + i, TOTAL);
    }
    return Config::desde(memoria, ranuras, config, &error_);
}

bool Mouse::escribir(const Config &nueva, const Avance &avance)
{
    escribioAlgo_ = false;
    const QStringList problemas = nueva.problemas();
    if (!problemas.isEmpty()) {
        error_ = problemas.join(QLatin1Char('\n'));
        return false;
    }
    Config actual;
    if (!leer(actual))
        return false;
    const QList<Trama> tramas = cambios(nueva, actual);
    const int total = 2 * int(tramas.size());
    int hecho = 0;
    for (const Trama &t : tramas) {
        escribioAlgo_ = true;
        if (pedir(ORDEN_ESCRIBIR, t.direccion, t.datos).isEmpty())
            return false;
        if (avance)
            avance(++hecho, total);
    }
    Bateria bateria;
    leerBateria(bateria);       // el programa oficial cierra cada escritura con este pedido; si falla no importa

    // Comprobar: el mouse contesta que sí también a lo que no guarda
    for (const Trama &t : tramas) {
        const QByteArray guardado = leerMemoria(t.direccion, int(t.datos.size()));
        if (guardado.isEmpty())
            return false;
        if (guardado != t.datos) {
            error_ = QStringLiteral("El mouse no guardó bien los cambios (dirección 0x%1).").arg(t.direccion, 4, 16, QLatin1Char('0'));
            return false;
        }
        if (avance)
            avance(++hecho, total);
    }
    return true;
}

bool Mouse::leerBateria(Bateria &bateria)
{
    const QByteArray r = pedir(ORDEN_BATERIA);
    if (r.isEmpty())
        return false;
    const int nivel = quint8(r.at(0));
    bateria.porciento = nivel <= 10 ? nivel * 10 : qMin(nivel, 100);
    bateria.cargando = r.at(1) == 1;
    return true;
}

} // namespace compx
