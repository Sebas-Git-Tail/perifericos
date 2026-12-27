#include "mouse_m908.h"

#include "canalhid.h"

#include <algorithm>

namespace m908 {

namespace {

// Direcciones de la memoria del mouse
constexpr int DIR_RUEDA = 0x0020;       // 5 × 2 bytes
constexpr int DIR_PERFIL = 0x002c;
constexpr int DIR_RESPUESTA = 0x0032;   // 5 × 2 bytes
constexpr int DIR_LUZ = 0x0449;         // 8 bytes por perfil: r g b modo velocidad variante brillo
constexpr int DIR_MACROS = 0x0478;      // 200 bytes por macro
// Bloque de cada perfil: +0 nivel de DPI en uso, +2 niveles (6 bytes cada uno), +0x40 botones (4 bytes)
constexpr std::array<int, PERFILES> DIR_BLOQUE{0x0042, 0x0102, 0x01b2, 0x0262, 0x0312};

constexpr int CABECERA = 8;
constexpr int INTENTOS = 3;

int dirBoton(int perfil, int boton)
{
    // Los dos sentidos de la rueda están aparte de los otros 18
    return DIR_BLOQUE[size_t(perfil)] + (boton < 18 ? 0x40 + 4 * boton : 0x98 + 4 * (boton - 18));
}

int largoReporte(quint8 reporte)
{
    return reporte == 2 ? 16 : reporte == 3 ? 64 : 256;
}

QByteArray trama(quint8 reporte, quint8 orden, int direccion, const QByteArray &datos, int largo = -1)
{
    QByteArray t(largoReporte(reporte), '\0');
    t[0] = char(reporte);
    t[1] = char(orden);
    t[2] = char(direccion & 0xff);
    t[3] = char(direccion >> 8);
    t[4] = char(largo < 0 ? datos.size() : largo);
    t.replace(CABECERA, datos.size(), datos);
    return t;
}

QByteArray bytes(std::initializer_list<int> valores)
{
    QByteArray b;
    for (int v : valores)
        b.append(char(v));
    return b;
}

QByteArray escribirEn(int direccion, std::initializer_list<int> valores)
{
    return trama(2, 0xf3, direccion, bytes(valores));
}

// «Cambió esta parte»: 1 perfil, 2 y 10 DPI, 4 botones, 8 luces (lo que se ve en el programa de Windows)
QByteArray avisar(quint8 parte)
{
    QByteArray t(16, '\0');
    t[0] = 0x02;
    t[1] = char(0xf1);
    t[2] = 0x02;
    t[3] = char(parte);
    return t;
}

QByteArray sesion(bool cerrar)
{
    QByteArray t(16, '\0');
    t[0] = 0x02;
    t[1] = char(0xf5);
    t[2] = cerrar ? 1 : 0;
    return t;
}

struct CodigoDpi { int dpi; quint16 codigo; };
const QList<CodigoDpi> &codigosDpi()
{
    static const QList<CodigoDpi> lista{
        {200, 0x0004}, {300, 0x0006}, {400, 0x0009}, {500, 0x000b}, {600, 0x000d}, {700, 0x000f},
        {800, 0x0012}, {900, 0x0014}, {1000, 0x0016}, {1100, 0x0018}, {1200, 0x001b}, {1300, 0x001d},
        {1400, 0x001f}, {1500, 0x0021}, {1600, 0x0024}, {1700, 0x0026}, {1800, 0x0028}, {1900, 0x002b},
        {2000, 0x002d}, {2100, 0x002f}, {2200, 0x0031}, {2300, 0x0034}, {2400, 0x0036}, {2500, 0x0038},
        {2600, 0x003a}, {2700, 0x003d}, {2800, 0x003f}, {2900, 0x0041}, {3000, 0x0043}, {3100, 0x0046},
        {3200, 0x0048}, {3300, 0x004a}, {3400, 0x004d}, {3500, 0x004f}, {3600, 0x0051}, {3700, 0x0053},
        {3800, 0x0056}, {3900, 0x0058}, {4000, 0x005a}, {4100, 0x005c}, {4200, 0x005f}, {4300, 0x0061},
        {4400, 0x0063}, {4500, 0x0066}, {4600, 0x0068}, {4700, 0x006a}, {4800, 0x006c}, {4900, 0x006f},
        {5000, 0x0071}, {5100, 0x0073}, {5200, 0x0075}, {5300, 0x0078}, {5400, 0x007a}, {5500, 0x007c},
        {5600, 0x007f}, {5700, 0x0081}, {5800, 0x0083}, {5900, 0x0085}, {6000, 0x0087}, {6100, 0x008a},
        {6200, 0x008c}, {6400, 0x0148}, {6600, 0x014a}, {6800, 0x014d}, {7000, 0x014f}, {7200, 0x0151},
        {7400, 0x0153}, {7600, 0x0156}, {7800, 0x0158}, {8000, 0x015a}, {8200, 0x015c}, {8400, 0x015f},
        {8600, 0x0161}, {8800, 0x0163}, {9000, 0x0166}, {9200, 0x0168}, {9400, 0x016a}, {9600, 0x016c},
        {9800, 0x016f}, {10000, 0x0171}, {10200, 0x0173}, {10400, 0x0175}, {10600, 0x0178}, {10800, 0x017a},
        {11000, 0x017c}, {11200, 0x017f}, {11400, 0x0181}, {11600, 0x0183}, {11800, 0x0185}, {12000, 0x0187},
        {12200, 0x018a}, {12400, 0x018c},
    };
    return lista;
}

} // namespace

const QList<Efecto> &efectos()
{
    static const QList<Efecto> lista{
        {0x01, 0x02, "Color fijo", true, false},
        {0x01, 0x04, "Respiración", true, true},
        {0x01, 0x01, "Respiración arcoíris", false, true},
        {0x01, 0x08, "Arcoíris", false, true},
        {0x01, 0x10, "Destello", true, true},
        {0x02, 0x00, "Ola", true, true},
        {0x06, 0x00, "Alternado", true, true},
        {0x07, 0x00, "Al hacer clic", true, true},
        {0x03, 0x00, "Botón apretado", true, true},
        {0x04, 0x00, "Al azar", true, true},
        {0x00, 0x00, "Apagadas", false, false},
    };
    return lista;
}

const QList<int> &valoresDpi()
{
    static const QList<int> lista = [] {
        QList<int> v;
        for (const CodigoDpi &c : codigosDpi())
            v << c.dpi;
        return v;
    }();
    return lista;
}

QString nombreBotonFisico(int indice)
{
    static const QStringList nombres{
        QStringLiteral("Clic izquierdo"), QStringLiteral("Clic derecho"), QStringLiteral("Clic de la rueda"),
        QStringLiteral("Botón de disparo"), QStringLiteral("DPI +"), QStringLiteral("DPI −")};
    if (indice < nombres.size())
        return nombres.at(indice);
    if (indice < 18)
        return QStringLiteral("Lateral %1").arg(indice - 5);
    return indice == 18 ? QStringLiteral("Rueda hacia arriba") : QStringLiteral("Rueda hacia abajo");
}

int NivelDpi::dpi() const
{
    for (const CodigoDpi &c : codigosDpi())
        if (c.codigo == codigo)
            return c.dpi;
    return 0;
}

void NivelDpi::ponerDpi(int valor)
{
    for (const CodigoDpi &c : codigosDpi())
        if (c.dpi == valor)
            codigo = c.codigo;
}

int Perfil::hz() const
{
    return respuesta == 8 || respuesta == 4 || respuesta == 2 || respuesta == 1 ? 1000 / respuesta : 0;
}

void Perfil::ponerHz(int valor)
{
    for (int hz : RESPUESTAS_HZ)
        if (hz == valor)
            respuesta = quint8(1000 / hz);
}

bool Perfil::operator==(const Perfil &o) const
{
    return color.rgb() == o.color.rgb() && modoLuz == o.modoLuz && varianteLuz == o.varianteLuz
           && velocidadLuz == o.velocidadLuz && brillo == o.brillo && nivelActual == o.nivelActual && dpi == o.dpi
           && respuesta == o.respuesta && rueda == o.rueda && botones == o.botones;
}

bool Config::operator==(const Config &o) const
{
    return perfilActivo == o.perfilActivo && perfiles == o.perfiles && macros == o.macros;
}

Config Config::deFabrica()
{
    Config c;
    const std::array<QColor, PERFILES> colores{QColor(255, 0, 0), QColor(0, 0, 255), QColor(0, 255, 0),
                                               QColor(255, 0, 255), QColor(255, 255, 0)};
    const std::array<int, NIVELES> niveles{500, 1000, 2000, 3000, 6200};
    for (int i = 0; i < PERFILES; ++i) {
        Perfil &p = c.perfiles[size_t(i)];
        p.color = colores[size_t(i)];
        p.modoLuz = 0x02;       // ola
        p.varianteLuz = 0x00;
        p.brillo = 2;
        p.ponerHz(500);
        p.nivelActual = i;
        for (int j = 0; j < NIVELES; ++j)
            p.dpi[size_t(j)].ponerDpi(niveles[size_t(j)]);
        p.botones = {ACCION_CLIC_IZQUIERDO, Accion{0x82, 0, 0, 0}, Accion{0x83, 0, 0, 0},
                     accionDisparo(quint8(Disparo::Izquierdo), 3, 0), Accion{0x8a, 0, 0, 0}, Accion{0x89, 0, 0, 0}};
        const std::array<quint8, 12> laterales{0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x57, 0x56};
        for (size_t j = 0; j < laterales.size(); ++j)
            p.botones[6 + j] = accionTecla(laterales[j]);
        p.botones[18] = {0x8b, 0, 0, 0};
        p.botones[19] = {0x8c, 0, 0, 0};
    }
    c.macros.fill(QByteArray(BYTES_MACRO, '\0'));
    return c;
}

QStringList Config::problemas() const
{
    QStringList lista;
    for (int i = 0; i < PERFILES; ++i) {
        const Perfil &p = perfiles[size_t(i)];
        const bool conDpi = std::any_of(p.dpi.begin(), p.dpi.end(), [](const NivelDpi &n) { return n.activo; });
        if (!conDpi)        // el puntero deja de moverse
            lista << QStringLiteral("El perfil %1 no tiene ningún nivel de DPI prendido.").arg(i + 1);
        if (std::find(p.botones.begin(), p.botones.end(), ACCION_CLIC_IZQUIERDO) == p.botones.end())
            lista << QStringLiteral("El perfil %1 se queda sin clic izquierdo.").arg(i + 1);
    }
    return lista;
}

QList<QByteArray> tramasConfig(const Config &c)
{
    QList<QByteArray> t;
    const auto perfil = [&c](int i) -> const Perfil & { return c.perfiles[size_t(i)]; };

    t << sesion(false);
    t << escribirEn(0x003e, {0, 0}) << escribirEn(0x0446, {0, 0});
    for (int i = 0; i < PERFILES; ++i) {
        const Perfil &p = perfil(i);
        t << escribirEn(DIR_LUZ + 8 * i, {p.color.red(), p.color.green(), p.color.blue(), p.modoLuz, p.velocidadLuz, p.varianteLuz});
        t << escribirEn(DIR_LUZ + 8 * i + 6, {p.brillo});
    }
    t << escribirEn(DIR_RESPUESTA, {perfil(0).respuesta, 0, perfil(1).respuesta, 0, perfil(2).respuesta, 0});
    t << escribirEn(DIR_RESPUESTA + 6, {perfil(3).respuesta, 0, perfil(4).respuesta, 0});

    QByteArray ruedas;
    for (int i = 0; i < PERFILES; ++i)
        ruedas += bytes({perfil(i).rueda, 0});
    t << trama(3, 0xf3, DIR_RUEDA, ruedas);

    for (int i = 0; i < PERFILES; ++i)
        t << escribirEn(DIR_BLOQUE[size_t(i)], {perfil(i).nivelActual});
    t << avisar(0x02) << avisar(0x10);
    for (int nivel = 0; nivel < NIVELES; ++nivel) {
        for (int i = 0; i < PERFILES; ++i) {
            const NivelDpi &n = perfil(i).dpi[size_t(nivel)];
            t << escribirEn(DIR_BLOQUE[size_t(i)] + 2 + 6 * nivel, {n.activo ? 1 : 0, n.codigo & 0xff, n.codigo >> 8, 0});
        }
    }
    t << avisar(0x10);
    t << escribirEn(DIR_PERFIL, {c.perfilActivo, 0}) << avisar(0x01);
    for (int i = 0; i < PERFILES; ++i) {
        for (int j = 0; j < BOTONES; ++j) {
            const Accion &a = perfil(i).botones[size_t(j)];
            t << escribirEn(dirBoton(i, j), {a[0], a[1], a[2], a[3]});
        }
    }
    t << avisar(0x04) << avisar(0x01) << avisar(0x02) << avisar(0x08) << sesion(true);
    return t;
}

QList<QByteArray> tramasPerfilActivo(int perfil)
{
    return {escribirEn(DIR_PERFIL, {perfil, 0}), avisar(0x01), avisar(0x08), avisar(0x04), avisar(0x02), avisar(0x08)};
}

QList<QByteArray> tramasMacro(int indice, const QByteArray &datos)
{
    return {sesion(false), trama(4, 0xf3, DIR_MACROS + BYTES_MACRO * indice, datos.leftJustified(BYTES_MACRO, '\0', true)),
            sesion(true)};
}

QByteArray Mouse::leerMemoria(quint8 reporte, int direccion, int largo)
{
    const QByteArray pedido = trama(reporte, 0xf2, direccion, {}, largo);
    for (int intento = 0; intento < INTENTOS; ++intento) {
        if (!canal_.ponerFeature(pedido)) {
            error_ = canal_.error();
            return {};
        }
        const QByteArray r = canal_.leerFeature(reporte, largoReporte(reporte));
        if (r.isEmpty()) {
            error_ = canal_.error();
            return {};
        }
        // Contesta [reporte] 08 [dirección] [largo] 00 fa fa [datos]. La dirección vuelve redondeada a par y con 0x6000
        // sumado, aunque los datos son los de la dirección pedida. Si no es esa, es una respuesta vieja
        if (r.size() >= CABECERA + largo && r.at(0) == pedido.at(0) && int(quint8(r.at(4))) == largo
            && ((quint8(r.at(2)) | quint8(r.at(3)) << 8) & 0x1ffe) == (direccion & 0x1ffe))
            return r.mid(CABECERA, largo);
    }
    error_ = QStringLiteral("El mouse contestó algo que no se entiende (dirección 0x%1).").arg(direccion, 4, 16, QLatin1Char('0'));
    return {};
}

bool Mouse::mandar(const QList<QByteArray> &tramas, const std::function<void()> &porTrama)
{
    for (const QByteArray &t : tramas) {
        if (!canal_.ponerFeature(t)) {
            error_ = canal_.error();
            return false;
        }
        if (porTrama)
            porTrama();
    }
    return true;
}

bool Mouse::leer(Config &config, const Avance &avance)
{
    constexpr int TOTAL = 1 + PERFILES + 2 + PERFILES + MACROS * 4 + PERFILES * BOTONES;
    int hecho = 0;
    Config c = config;
    const auto pedir = [&](quint8 reporte, int direccion, int largo) {
        const QByteArray r = leerMemoria(reporte, direccion, largo);
        if (!r.isEmpty() && avance)
            avance(++hecho, TOTAL);
        return r;
    };
    const auto en = [](const QByteArray &b, int i) { return quint8(b.at(i)); };

    if (!mandar({sesion(false)}))
        return false;
    const bool bien = [&] {
        QByteArray r = pedir(2, DIR_PERFIL, 1);
        if (r.isEmpty())
            return false;
        c.perfilActivo = qMin<int>(en(r, 0), PERFILES - 1);
        for (int i = 0; i < PERFILES; ++i) {
            if ((r = pedir(2, DIR_LUZ + 8 * i, 7)).isEmpty())
                return false;
            Perfil &p = c.perfiles[size_t(i)];
            p.color = QColor(en(r, 0), en(r, 1), en(r, 2));
            p.modoLuz = en(r, 3);
            p.velocidadLuz = en(r, 4);
            p.varianteLuz = en(r, 5);
            p.brillo = en(r, 6);
        }
        const QByteArray hz1 = pedir(2, DIR_RESPUESTA, 5);
        const QByteArray hz2 = hz1.isEmpty() ? QByteArray() : pedir(2, DIR_RESPUESTA + 6, 3);
        if (hz2.isEmpty())
            return false;
        for (int i = 0; i < PERFILES; ++i)
            c.perfiles[size_t(i)].respuesta = i < 3 ? en(hz1, 2 * i) : en(hz2, 2 * (i - 3));
        for (int i = 0; i < PERFILES; ++i) {
            if ((r = pedir(3, DIR_BLOQUE[size_t(i)], 0x20)).isEmpty())
                return false;
            Perfil &p = c.perfiles[size_t(i)];
            p.nivelActual = qMin<int>(en(r, 0), NIVELES - 1);
            for (int j = 0; j < NIVELES; ++j)
                p.dpi[size_t(j)] = {en(r, 2 + 6 * j) != 0, quint16(en(r, 3 + 6 * j) | en(r, 4 + 6 * j) << 8)};
        }
        for (int m = 0; m < MACROS; ++m) {
            QByteArray &macro = c.macros[size_t(m)];
            macro.clear();
            for (int parte = 0; parte < 4; ++parte) {
                if ((r = pedir(3, DIR_MACROS + BYTES_MACRO * m + 50 * parte, 50)).isEmpty())
                    return false;
                macro += r;
            }
        }
        for (int i = 0; i < PERFILES; ++i) {
            for (int j = 0; j < BOTONES; ++j) {
                if ((r = pedir(2, dirBoton(i, j), 4)).isEmpty())
                    return false;
                c.perfiles[size_t(i)].botones[size_t(j)] = {en(r, 0), en(r, 1), en(r, 2), en(r, 3)};
            }
        }
        return true;
    }();
    const QString fallo = error_;
    const bool cerro = mandar({sesion(true)});      // se cierra aunque haya fallado
    if (!bien) {
        error_ = fallo;
        return false;
    }
    if (!cerro)
        return false;
    config = c;
    return true;
}

bool Mouse::escribir(const Config &config, const QList<int> &cuales, const Avance &avance)
{
    const QStringList problemas = config.problemas();
    if (!problemas.isEmpty()) {
        error_ = problemas.join(QLatin1Char('\n'));
        return false;
    }
    QList<QByteArray> tramas = tramasConfig(config);
    for (int indice : cuales)
        tramas += tramasMacro(indice, config.macros[size_t(indice)]);
    constexpr int LECTURAS = 1 + PERFILES + 2 + PERFILES + MACROS * 4 + PERFILES * BOTONES;
    const int total = int(tramas.size()) + LECTURAS;
    int hecho = 0;
    if (!mandar(tramas, [&] { if (avance) avance(++hecho, total); })) {
        const QString fallo = error_;
        mandar({sesion(true)});
        error_ = fallo;
        return false;
    }

    // Comprobar: leer de nuevo y comparar lo que se mandó
    Config leida = config;
    if (!leer(leida, [&](int n, int) { if (avance) avance(hecho + n, total); }))
        return false;
    QStringList distinto;
    if (leida.perfilActivo != config.perfilActivo)
        distinto << QStringLiteral("el perfil en uso");
    for (int i = 0; i < PERFILES; ++i)
        if (leida.perfiles[size_t(i)] != config.perfiles[size_t(i)])
            distinto << QStringLiteral("el perfil %1").arg(i + 1);
    for (int indice : cuales)
        if (leida.macros[size_t(indice)] != config.macros[size_t(indice)])
            distinto << QStringLiteral("la macro %1").arg(indice + 1);
    if (!distinto.isEmpty()) {
        error_ = QStringLiteral("El mouse no guardó bien %1.").arg(distinto.join(QStringLiteral(", ")));
        return false;
    }
    return true;
}

bool Mouse::usarPerfil(int perfil)
{
    return mandar(tramasPerfilActivo(perfil));
}

} // namespace m908
