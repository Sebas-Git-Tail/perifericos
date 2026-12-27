#include "auriculares.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cmath>
#include <cstring>

namespace auriculares {

namespace {

constexpr double VOLUMEN_NORMAL = 65536;    // el 100 % de PulseAudio

bool sonEstos(const QJsonObject &p)
{
    if (p.value(QLatin1String("device.class")).toString() == QLatin1String("monitor"))
        return false;           // lo que suena en la salida, visto como si fuera un micrófono
    if (p.value(QLatin1String("device.vendor.id")).toString() == QLatin1String("0x040b")
        && p.value(QLatin1String("device.product.id")).toString() == QLatin1String("0x0897"))
        return true;
    return p.value(QLatin1String("device.api")).toString() == QLatin1String("bluez5")
           && p.value(QLatin1String("device.description")).toString().contains(QLatin1String("H510-PRO"), Qt::CaseInsensitive);
}

Modo modoDe(const QJsonObject &p)
{
    if (p.value(QLatin1String("device.api")).toString() == QLatin1String("bluez5"))
        return Modo::Bluetooth;
    return p.value(QLatin1String("device.product.name")).toString().contains(QLatin1String("Wireless")) ? Modo::Receptor : Modo::Cable;
}

Canal buscar(const QByteArray &json, const QString &principal, Modo &modo)
{
    const QJsonArray lista = QJsonDocument::fromJson(json).array();
    for (const QJsonValue &v : lista) {
        const QJsonObject o = v.toObject(), p = o.value(QLatin1String("properties")).toObject();
        if (!sonEstos(p))
            continue;
        modo = modoDe(p);
        Canal c;
        c.nombre = o.value(QLatin1String("name")).toString();
        c.silencio = o.value(QLatin1String("mute")).toBool();
        c.principal = c.nombre == principal;
        double fuerte = 0;
        const QJsonObject volumenes = o.value(QLatin1String("volume")).toObject();
        for (const QJsonValue &canal : volumenes)
            fuerte = qMax(fuerte, canal.toObject().value(QLatin1String("value")).toDouble());
        c.volumen = int(std::lround(100 * fuerte / VOLUMEN_NORMAL));
        return c;
    }
    return {};
}

} // namespace

Estado interpretar(const QByteArray &salidas, const QByteArray &entradas, const QByteArray &info)
{
    const QJsonObject i = QJsonDocument::fromJson(info).object();
    Estado e;
    e.microfono = buscar(entradas, i.value(QLatin1String("default_source_name")).toString(), e.modo);
    e.salida = buscar(salidas, i.value(QLatin1String("default_sink_name")).toString(), e.modo);
    return e;
}

bool interesa(const QByteArray &aviso)
{
    // «Event 'change' on sink #42»; los de cada programa son «sink-input» y «client»
    for (const char *que : {" on sink #", " on source #", " on server", " on card #"})
        if (aviso.contains(que))
            return true;
    return false;
}

double picoDb(const QByteArray &muestras)
{
    int pico = 0;
    for (qsizetype i = 0; i + 1 < muestras.size(); i += 2) {
        qint16 m;
        std::memcpy(&m, muestras.constData() + i, 2);
        pico = qMax(pico, qAbs(int(m)));
    }
    return pico == 0 ? SILENCIO_DB : qMax(SILENCIO_DB, 20 * std::log10(pico / 32768.0));
}

} // namespace auriculares
