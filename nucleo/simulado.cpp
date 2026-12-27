#include "simulado.h"

#include "mouse_compx.h"
#include "mouse_m908.h"
#include "teclado_evision.h"

MouseSimulado::MouseSimulado() : memoria(0x1800, '\0')
{
    for (const QByteArray &t : m908::tramasConfig(m908::Config::deFabrica()))
        ponerFeature(t);
    recibidas.clear();
}

bool MouseSimulado::ponerFeature(const QByteArray &d)
{
    if (fallarEn >= 0 && recibidas.size() >= fallarEn)
        return false;
    const int largoEsperado = d.at(0) == 2 ? 16 : d.at(0) == 3 ? 64 : d.at(0) == 4 ? 256 : 0;
    if (d.size() != largoEsperado)
        return false;
    recibidas << d;
    const int direccion = quint8(d.at(2)) | quint8(d.at(3)) << 8;
    const int largo = quint8(d.at(4));
    if (quint8(d.at(1)) == 0xf3)
        memoria.replace(direccion, largo, d.mid(8, largo));
    else if (quint8(d.at(1)) == 0xf2)
        pedido_ = d;
    return true;
}

QByteArray MouseSimulado::leerFeature(quint8 reporte, int largo)
{
    if ((fallarEn >= 0 && recibidas.size() >= fallarEn) || pedido_.isEmpty() || quint8(pedido_.at(0)) != reporte)
        return {};
    const int direccion = quint8(pedido_.at(2)) | quint8(pedido_.at(3)) << 8;
    const int cuantos = quint8(pedido_.at(4));
    // El encabezado, como el del mouse real
    const QByteArray cabecera{std::initializer_list<char>{char(reporte), 0x08, char(direccion & 0xfe), char(direccion >> 8 | 0x60),
                                                          char(cuantos), 0, char(0xfa), char(0xfa)}};
    const QByteArray r = cabecera + memoria.mid(direccion, cuantos);
    return r.leftJustified(largo, '\0', true);
}

MouseCompxSimulado::MouseCompxSimulado() : memoria(0x300, '\xff')
{
    const QByteArray fabrica = compx::Config::deFabrica().memoria();
    memoria.replace(0, fabrica.size(), fabrica);
}

bool MouseCompxSimulado::ponerFeature(const QByteArray &d)
{
    const auto cerrar = [](QByteArray r) {
        quint8 suma = 0x55;
        for (char c : std::as_const(r))
            suma = quint8(suma - quint8(c));
        return r + char(suma);
    };
    if (d.size() != 17 || d.at(0) != 0x08 || cerrar(d.left(16)) != d)
        return false;
    if (dormido)
        return true;                // el receptor lo acepta, pero nadie contesta
    const int direccion = quint8(d.at(3)) << 8 | quint8(d.at(4)), largo = quint8(d.at(5));
    QByteArray r = d.left(16);
    r[0] = 0x09;
    switch (quint8(d.at(1))) {
    case 0x04:                      // batería: 40 %, sin cargar
        r[5] = 2;
        r[6] = 4;
        break;
    case 0x07:
        escrituras << d;
        if (direccion != noGuardarEn)
            memoria.replace(direccion, largo, d.mid(6, largo));
        if (dormirTras > 0 && --dormirTras == 0)
            dormido = true;
        break;
    case 0x08: r.replace(6, largo, memoria.mid(direccion, largo)); break;
    default: r[2] = 1;              // no lo conoce
    }
    cola << QByteArray::fromHex("0200000000000000");    // otro reporte de la misma interfaz, que hay que saltear
    if (perder > 0)
        --perder;
    else
        cola << cerrar(r);
    return true;
}

TecladoSimulado::TecladoSimulado() : colores(evision::BYTES_COLORES, '\0')
{
    config = QByteArray::fromHex("140403000000aae4");
    evision::Estado e;
    // Un degradé, para que se vea algo al abrirla
    for (const evision::TeclaFisica &t : evision::teclasFisicas())
        e.ponerLuz(t.luz, QColor::fromHsvF(float((t.x + t.ancho / 2) / evision::UNIDADES_ANCHO) * 0.35f + 0.5f, 0.85f, 1.0f));
    colores = e.colores;
}

bool TecladoSimulado::escribir(const QByteArray &d)
{
    if (d.size() != 64 || d.at(0) != 0x04)
        return false;
    const int largo = quint8(d.at(4)), posicion = quint8(d.at(5)) | quint8(d.at(6)) << 8;
    QByteArray r = d;
    switch (quint8(d.at(3))) {
    case 0x05: r.replace(8, largo, config.leftJustified(posicion + largo, '\0').mid(posicion, largo)); break;
    case 0x06: config.replace(posicion, largo, d.mid(8, largo)); ++escrituras; break;
    case 0x10: r.replace(8, largo, colores.mid(posicion, largo)); break;
    case 0x11: colores.replace(posicion, largo, d.mid(8, largo)); ++escrituras; break;
    case 0x12:
        if (mostrados.isEmpty())
            mostrados = QByteArray(evision::BYTES_COLORES, '\0');
        mostrados.replace(posicion, largo, d.mid(8, largo));
        break;
    case 0x13: mostrados.clear(); break;
    default: return true;       // no contesta
    }
    cola << r;
    return true;
}

QByteArray TecladoSimulado::leer(int)
{
    return cola.isEmpty() ? QByteArray() : cola.takeFirst();
}
