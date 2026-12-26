#include "acciones.h"

#include "teclas.h"

namespace m908 {

namespace {

// DPI de francotirador → código (los mismos del sensor)
const QList<QPair<int, quint8>> &codigosFrancotirador()
{
    static const QList<QPair<int, quint8>> lista{{200, 0x04}, {300, 0x06}, {400, 0x09}, {500, 0x0b}, {600, 0x0d},
                                                 {700, 0x0f}, {800, 0x12}, {900, 0x14}, {1000, 0x16}, {1100, 0x18}};
    return lista;
}

const AccionSimple *buscarSimple(const Accion &accion)
{
    for (const AccionSimple &a : accionesSimples())
        if (a.bytes == accion)
            return &a;
    return nullptr;
}

} // namespace

const QList<AccionSimple> &accionesSimples()
{
    static const QList<AccionSimple> lista{
        {{0x81, 0x00, 0x00, 0x00}, "Clic izquierdo", "Mouse"},
        {{0x82, 0x00, 0x00, 0x00}, "Clic derecho", "Mouse"},
        {{0x83, 0x00, 0x00, 0x00}, "Clic del medio", "Mouse"},
        {{0x84, 0x00, 0x00, 0x00}, "Atrás", "Mouse"},
        {{0x85, 0x00, 0x00, 0x00}, "Adelante", "Mouse"},
        {{0x8b, 0x00, 0x00, 0x00}, "Rueda hacia arriba", "Mouse"},
        {{0x8c, 0x00, 0x00, 0x00}, "Rueda hacia abajo", "Mouse"},

        {{0x8a, 0x00, 0x00, 0x00}, "Subir DPI", "DPI y perfiles"},
        {{0x89, 0x00, 0x00, 0x00}, "Bajar DPI", "DPI y perfiles"},
        {{0x88, 0x00, 0x00, 0x00}, "Pasar al DPI siguiente", "DPI y perfiles"},
        {{0x94, 0x00, 0x00, 0x00}, "Perfil siguiente", "DPI y perfiles"},
        {{0x95, 0x00, 0x00, 0x00}, "Perfil anterior", "DPI y perfiles"},
        {{0x8d, 0x00, 0x00, 0x00}, "Cambiar de perfil", "DPI y perfiles"},
        {{0x97, 0x00, 0x00, 0x00}, "Más respuestas por segundo", "DPI y perfiles"},
        {{0x98, 0x00, 0x00, 0x00}, "Menos respuestas por segundo", "DPI y perfiles"},
        {{0x9b, 0x04, 0x00, 0x00}, "Cambiar el efecto de las luces", "DPI y perfiles"},
        {{0x9b, 0x01, 0x00, 0x00}, "Prender o apagar la luz de DPI", "DPI y perfiles"},
        {{0x9b, 0x02, 0x00, 0x00}, "Volver a la configuración de fábrica", "DPI y perfiles"},

        {{0x8e, 0x01, 0xcd, 0x00}, "Reproducir / pausar", "Multimedia"},
        {{0x8e, 0x01, 0xb7, 0x00}, "Detener", "Multimedia"},
        {{0x8e, 0x01, 0xb6, 0x00}, "Pista anterior", "Multimedia"},
        {{0x8e, 0x01, 0xb5, 0x00}, "Pista siguiente", "Multimedia"},
        {{0x8e, 0x01, 0xe9, 0x00}, "Subir volumen", "Multimedia"},
        {{0x8e, 0x01, 0xea, 0x00}, "Bajar volumen", "Multimedia"},
        {{0x8e, 0x01, 0xe2, 0x00}, "Silenciar", "Multimedia"},
    };
    return lista;
}

TipoAccion tipoDe(const Accion &a)
{
    if (a == ACCION_NADA)
        return TipoAccion::Nada;
    if (buscarSimple(a))
        return TipoAccion::Simple;
    switch (a[0]) {
    case 0x8f:
    case 0x90: return TipoAccion::Tecla;
    case 0x92:                              // otra forma de disparo, con el clic izquierdo fijo
    case 0x99: return TipoAccion::Disparo;
    case 0x9a: return dpiFrancotirador(a) ? TipoAccion::Francotirador : TipoAccion::Desconocida;
    case 0x91: return datosMacro(a).numero ? TipoAccion::Macro : TipoAccion::Desconocida;
    default: return TipoAccion::Desconocida;
    }
}

QString describir(const Accion &a)
{
    switch (tipoDe(a)) {
    case TipoAccion::Nada:
        return QStringLiteral("Nada");
    case TipoAccion::Simple:
        return QString::fromUtf8(buscarSimple(a)->nombre);
    case TipoAccion::Tecla:
        return nombreModificadores(a[0] == 0x8f ? a[1] : 0) + nombreTecla(a[2]);
    case TipoAccion::Disparo: {
        const bool fija = a[0] == 0x92;
        const quint8 codigo = fija ? quint8(Disparo::Izquierdo) : a[1];
        const int veces = fija ? a[1] : a[2];
        QString que;
        if (codigo == quint8(Disparo::Izquierdo))
            que = QStringLiteral("clic izquierdo");
        else if (codigo == quint8(Disparo::Derecho))
            que = QStringLiteral("clic derecho");
        else if (codigo == quint8(Disparo::Medio))
            que = QStringLiteral("clic del medio");
        else
            que = nombreTecla(codigo);
        return QStringLiteral("Disparo: %1 × %2").arg(que).arg(veces);
    }
    case TipoAccion::Francotirador:
        return QStringLiteral("Francotirador: %1 DPI").arg(dpiFrancotirador(a));
    case TipoAccion::Macro: {
        const DatosMacro m = datosMacro(a);
        if (m.como == RepetirMacro::MientrasSeAprieta)
            return QStringLiteral("Macro %1, mientras se aprieta").arg(m.numero);
        if (m.como == RepetirMacro::HastaVolverAApretar)
            return QStringLiteral("Macro %1, hasta volver a apretar").arg(m.numero);
        return m.veces > 1 ? QStringLiteral("Macro %1 × %2").arg(m.numero).arg(m.veces)
                           : QStringLiteral("Macro %1").arg(m.numero);
    }
    case TipoAccion::Desconocida:
        break;
    }
    return QStringLiteral("Otra (%1 %2 %3 %4)").arg(a[0], 2, 16, QLatin1Char('0')).arg(a[1], 2, 16, QLatin1Char('0'))
        .arg(a[2], 2, 16, QLatin1Char('0')).arg(a[3], 2, 16, QLatin1Char('0'));
}

Accion accionTecla(quint8 hid, quint8 mods)
{
    return {quint8(mods ? 0x8f : 0x90), mods, hid, 0};
}

Accion accionDisparo(quint8 codigo, int veces, int espera)
{
    return {0x99, codigo, quint8(qBound(1, veces, 255)), quint8(qBound(0, espera, 255))};
}

Accion accionFrancotirador(int dpi)
{
    for (const auto &[valor, codigo] : codigosFrancotirador())
        if (valor == dpi)
            return {0x9a, 0x01, codigo, codigo};
    return ACCION_NADA;
}

int dpiFrancotirador(const Accion &a)
{
    if (a[0] == 0x9a && a[1] == 0x01 && a[2] == a[3])
        for (const auto &[valor, codigo] : codigosFrancotirador())
            if (codigo == a[2])
                return valor;
    return 0;
}

Accion accionMacro(int numero, RepetirMacro como, int veces)
{
    if (numero < 1 || numero > 15)
        return ACCION_NADA;
    const quint8 indice = quint8(numero - 1);
    switch (como) {
    case RepetirMacro::HastaVolverAApretar: return {0x91, quint8(0x40 + indice), 0xff, 0xff};
    case RepetirMacro::MientrasSeAprieta: return {0x91, quint8(0x80 + indice), 0xff, 0xff};
    case RepetirMacro::Veces: break;
    }
    return {0x91, indice, quint8(qBound(1, veces, 255)), 0};
}

DatosMacro datosMacro(const Accion &a)
{
    DatosMacro m;
    if (a[0] != 0x91)
        return m;
    const int indice = a[1] & 0x3f;
    const int modo = a[1] & 0xc0;
    if (indice > 14 || modo == 0xc0 || (modo == 0 && a[2] == 0))
        return m;
    m.numero = indice + 1;
    m.como = modo == 0x40 ? RepetirMacro::HastaVolverAApretar
             : modo == 0x80 ? RepetirMacro::MientrasSeAprieta : RepetirMacro::Veces;
    m.veces = modo == 0 ? a[2] : 1;
    return m;
}

} // namespace m908
