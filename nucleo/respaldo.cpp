#include "respaldo.h"

#include <QDateTime>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

namespace respaldo {

namespace {

constexpr int VERSION = 1;
const QString MOUSE = QStringLiteral("redragon-m908");
const QString MOUSE_COMPX = QStringLiteral("redragon-m808-ks");
const QString TECLADO = QStringLiteral("evision-320f-5000");

bool fallar(QString *error, const QString &texto)
{
    if (error)
        *error = texto;
    return false;
}

QString hex(const QByteArray &b) { return QString::fromLatin1(b.toHex()); }

bool abrir(const QByteArray &json, const QString &dispositivo, QJsonObject &raiz, QString *error)
{
    raiz = QJsonDocument::fromJson(json).object();
    if (raiz.value(QStringLiteral("programa")).toString() != QStringLiteral("perifericos"))
        return fallar(error, QStringLiteral("El archivo no es una configuración de Periféricos."));
    if (raiz.value(QStringLiteral("dispositivo")).toString() != dispositivo)
        return fallar(error, QStringLiteral("La configuración es de otro dispositivo."));
    if (raiz.value(QStringLiteral("version")).toInt() > VERSION)
        return fallar(error, QStringLiteral("La configuración es de una versión más nueva del programa."));
    return true;
}

QJsonObject cabecera(const QString &dispositivo)
{
    return {{QStringLiteral("programa"), QStringLiteral("perifericos")},
            {QStringLiteral("version"), VERSION},
            {QStringLiteral("dispositivo"), dispositivo}};
}

// Entero dentro de un rango; si no lo es, marca el archivo como dañado
int entero(const QJsonObject &o, const char *clave, int minimo, int maximo, bool &bien)
{
    const QJsonValue v = o.value(QLatin1String(clave));
    const int n = v.toInt(minimo - 1);
    if (!v.isDouble() || n < minimo || n > maximo)
        bien = false;
    return n;
}

QByteArray crudo(const QJsonValue &v, int largo, bool &bien)
{
    const QByteArray texto = v.toString().toLatin1();
    const QByteArray b = QByteArray::fromHex(texto);
    if (texto.size() != largo * 2 || b.size() != largo)
        bien = false;
    return b.leftJustified(largo, '\0', true);
}

} // namespace

QByteArray aJson(const m908::Config &c)
{
    QJsonObject raiz = cabecera(MOUSE);
    raiz[QStringLiteral("perfil_activo")] = c.perfilActivo + 1;
    QJsonArray perfiles;
    for (const m908::Perfil &p : c.perfiles) {
        QJsonArray dpi, botones;
        for (const m908::NivelDpi &n : p.dpi)
            dpi << QJsonObject{{QStringLiteral("activo"), n.activo}, {QStringLiteral("codigo"), n.codigo}, {QStringLiteral("dpi"), n.dpi()}};
        for (size_t i = 0; i < p.botones.size(); ++i) {
            const m908::Accion &a = p.botones[i];
            botones << QJsonObject{{QStringLiteral("boton"), m908::nombreBotonFisico(int(i))},
                                   {QStringLiteral("hace"), m908::describir(a)},
                                   {QStringLiteral("codigo"), hex(QByteArray(reinterpret_cast<const char *>(a.data()), 4))}};
        }
        perfiles << QJsonObject{{QStringLiteral("color"), p.color.name()},
                                {QStringLiteral("efecto"), p.modoLuz << 8 | p.varianteLuz},
                                {QStringLiteral("velocidad_luz"), p.velocidadLuz},
                                {QStringLiteral("brillo"), p.brillo},
                                {QStringLiteral("nivel_actual"), p.nivelActual + 1},
                                {QStringLiteral("dpi"), dpi},
                                {QStringLiteral("respuesta"), p.respuesta},
                                {QStringLiteral("rueda"), p.rueda},
                                {QStringLiteral("botones"), botones}};
    }
    raiz[QStringLiteral("perfiles")] = perfiles;
    QJsonArray macros;
    for (const QByteArray &m : c.macros)
        macros << hex(m);
    raiz[QStringLiteral("macros")] = macros;
    return QJsonDocument(raiz).toJson();
}

bool desdeJson(const QByteArray &json, m908::Config &config, QString *error)
{
    QJsonObject raiz;
    if (!abrir(json, MOUSE, raiz, error))
        return false;
    m908::Config c = config;
    bool bien = true;
    c.perfilActivo = entero(raiz, "perfil_activo", 1, m908::PERFILES, bien) - 1;
    const QJsonArray perfiles = raiz.value(QStringLiteral("perfiles")).toArray();
    const QJsonArray macros = raiz.value(QStringLiteral("macros")).toArray();
    if (perfiles.size() != m908::PERFILES || macros.size() != m908::MACROS)
        return fallar(error, QStringLiteral("El archivo está incompleto."));
    for (int i = 0; i < m908::PERFILES; ++i) {
        const QJsonObject o = perfiles.at(i).toObject();
        m908::Perfil &p = c.perfiles[size_t(i)];
        p.color = QColor(o.value(QStringLiteral("color")).toString());
        bien = bien && p.color.isValid();
        const int efecto = entero(o, "efecto", 0, 0xffff, bien);
        p.modoLuz = quint8(efecto >> 8);
        p.varianteLuz = quint8(efecto & 0xff);
        p.velocidadLuz = entero(o, "velocidad_luz", 0, 255, bien);
        p.brillo = entero(o, "brillo", 0, 255, bien);
        p.nivelActual = entero(o, "nivel_actual", 1, m908::NIVELES, bien) - 1;
        p.respuesta = quint8(entero(o, "respuesta", 0, 255, bien));
        p.rueda = entero(o, "rueda", 1, 63, bien);
        const QJsonArray dpi = o.value(QStringLiteral("dpi")).toArray(), botones = o.value(QStringLiteral("botones")).toArray();
        if (dpi.size() != m908::NIVELES || botones.size() != m908::BOTONES)
            return fallar(error, QStringLiteral("El archivo está incompleto."));
        for (int j = 0; j < m908::NIVELES; ++j) {
            const QJsonObject n = dpi.at(j).toObject();
            p.dpi[size_t(j)] = {n.value(QStringLiteral("activo")).toBool(), quint16(entero(n, "codigo", 0, 0xffff, bien))};
        }
        for (int j = 0; j < m908::BOTONES; ++j) {
            const QByteArray b = crudo(botones.at(j).toObject().value(QStringLiteral("codigo")), 4, bien);
            std::copy(b.begin(), b.end(), p.botones[size_t(j)].begin());
        }
    }
    for (int i = 0; i < m908::MACROS; ++i)
        c.macros[size_t(i)] = crudo(macros.at(i), m908::BYTES_MACRO, bien);
    if (!bien)
        return fallar(error, QStringLiteral("El archivo tiene valores que no corresponden."));
    config = c;
    return true;
}

QByteArray aJson(const compx::Config &c)
{
    QJsonObject raiz = cabecera(MOUSE_COMPX);
    raiz[QStringLiteral("memoria")] = hex(c.memoria());
    QJsonArray ranuras, dpi, botones;
    for (const QByteArray &r : c.ranuras())
        ranuras << hex(r);
    raiz[QStringLiteral("ranuras")] = ranuras;
    // Lo que sigue es para leerlo: al abrir el archivo se usan los dos de arriba
    for (int i = 0; i < compx::NIVELES; ++i)
        dpi << c.dpi(i);
    for (const compx::BotonFisico &b : compx::botonesFisicos())
        botones << QJsonObject{{QStringLiteral("boton"), QString::fromUtf8(b.nombre)},
                               {QStringLiteral("hace"), compx::describir(c.accion(b.registro))}};
    raiz[QStringLiteral("resumen")] = QJsonObject{{QStringLiteral("respuesta_hz"), c.hz()}, {QStringLiteral("dpi"), dpi},
                                                  {QStringLiteral("botones"), botones}, {QStringLiteral("color"), c.color().name()}};
    return QJsonDocument(raiz).toJson();
}

bool desdeJson(const QByteArray &json, compx::Config &config, QString *error)
{
    QJsonObject raiz;
    if (!abrir(json, MOUSE_COMPX, raiz, error))
        return false;
    bool bien = true;
    const QByteArray memoria = crudo(raiz.value(QStringLiteral("memoria")), compx::BYTES_MEMORIA, bien);
    QList<QByteArray> ranuras;
    for (const QJsonValue &v : raiz.value(QStringLiteral("ranuras")).toArray())
        ranuras << QByteArray::fromHex(v.toString().toLatin1());
    compx::Config c;
    if (!bien || !compx::Config::desde(memoria, ranuras, c, nullptr))
        return fallar(error, QStringLiteral("El archivo tiene valores que no corresponden."));
    config = c;
    return true;
}

QByteArray aJson(const evision::Estado &e)
{
    QJsonObject raiz = cabecera(TECLADO);
    raiz[QStringLiteral("efecto")] = e.efecto;
    raiz[QStringLiteral("brillo")] = e.brillo;
    raiz[QStringLiteral("velocidad")] = e.velocidad;
    raiz[QStringLiteral("direccion")] = e.direccion;
    raiz[QStringLiteral("multicolor")] = e.multicolor;
    raiz[QStringLiteral("color")] = e.color.name();
    raiz[QStringLiteral("colores")] = hex(e.colores);
    return QJsonDocument(raiz).toJson();
}

bool desdeJson(const QByteArray &json, evision::Estado &estado, QString *error)
{
    QJsonObject raiz;
    if (!abrir(json, TECLADO, raiz, error))
        return false;
    evision::Estado e;
    bool bien = true;
    e.efecto = quint8(entero(raiz, "efecto", 0, 255, bien));
    e.brillo = entero(raiz, "brillo", 0, 255, bien);
    e.velocidad = entero(raiz, "velocidad", 0, 255, bien);
    e.direccion = quint8(entero(raiz, "direccion", 0, 255, bien));
    e.multicolor = quint8(entero(raiz, "multicolor", 0, 255, bien));
    e.color = QColor(raiz.value(QStringLiteral("color")).toString());
    e.colores = crudo(raiz.value(QStringLiteral("colores")), evision::BYTES_COLORES, bien);
    if (!bien || !e.color.isValid())
        return fallar(error, QStringLiteral("El archivo tiene valores que no corresponden."));
    estado = e;
    return true;
}

bool guardar(const QString &ruta, const QByteArray &json, QString *error)
{
    QSaveFile archivo(ruta);
    if (!archivo.open(QIODevice::WriteOnly) || archivo.write(json) != json.size() || !archivo.commit())
        return fallar(error, archivo.errorString());
    return true;
}

QString carpeta()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/perifericos/respaldos");
}

QString guardarCopia(const QString &dispositivo, const QByteArray &json, QString *error)
{
    if (!QDir().mkpath(carpeta())) {
        fallar(error, QStringLiteral("No se pudo crear la carpeta %1.").arg(carpeta()));
        return {};
    }
    const QString ruta = QStringLiteral("%1/%2-%3.json").arg(carpeta(), dispositivo,
                                                          QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd-HHmmss")));
    return guardar(ruta, json, error) ? ruta : QString();
}

} // namespace respaldo
