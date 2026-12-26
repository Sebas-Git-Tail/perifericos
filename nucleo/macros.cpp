#include "macros.h"

#include "teclas.h"

#include <QStringList>

namespace m908 {

QList<Paso> decodificarMacro(const QByteArray &bytes)
{
    QList<Paso> pasos;
    const auto en = [&bytes](int i) { return quint8(bytes.at(i)); };
    for (int i = 0; i + 2 < bytes.size(); i += 3) {
        const quint8 codigo = en(i), x = en(i + 1), y = en(i + 2);
        if (codigo == 0)
            break;
        Paso p;
        const bool boton = x == 1 || x == 2 || x == 4 || x == 8 || x == 16;
        if (codigo == 0x84 && y == 0)
            p = {Paso::TeclaAbajo, x};
        else if (codigo == 0x04 && y == 0)
            p = {Paso::TeclaArriba, x};
        else if (codigo == 0x81 && boton && y == 0)
            p = {Paso::BotonAbajo, x};
        else if (codigo == 0x01 && boton && y == 0)
            p = {Paso::BotonArriba, x};
        else if (codigo == 0x06 && y == 0)
            p = {Paso::Espera, x};
        else if (codigo == 0x02)
            p = {Paso::Mover, qint8(x), qint8(y)};
        else if (codigo == 0xff)
            p = {Paso::Repetir, x + y * 256};
        else
            p = {Paso::Desconocido, 0, 0, codigo << 16 | x << 8 | y};
        pasos << p;
    }
    return pasos;
}

QByteArray codificarMacro(const QList<Paso> &pasos)
{
    QByteArray bytes;
    const auto agregar = [&bytes](int codigo, int x, int y) {
        bytes.append(char(codigo));
        bytes.append(char(x));
        bytes.append(char(y));
    };
    for (const Paso &p : pasos.first(qMin<qsizetype>(pasos.size(), PASOS_MACRO))) {
        switch (p.tipo) {
        case Paso::TeclaAbajo: agregar(0x84, p.a, 0); break;
        case Paso::TeclaArriba: agregar(0x04, p.a, 0); break;
        case Paso::BotonAbajo: agregar(0x81, p.a, 0); break;
        case Paso::BotonArriba: agregar(0x01, p.a, 0); break;
        case Paso::Espera: agregar(0x06, qBound(1, p.a, 255), 0); break;
        case Paso::Mover: agregar(0x02, qBound(-120, p.a, 120), qBound(-120, p.b, 120)); break;
        case Paso::Repetir: {
            const int veces = qBound(1, p.a, 65535);
            agregar(0xff, veces & 0xff, veces >> 8);
            break;
        }
        case Paso::Desconocido: agregar(p.crudo >> 16, p.crudo >> 8, p.crudo); break;
        }
    }
    return bytes.leftJustified(BYTES_MACRO, '\0', true);
}

QString nombreBoton(int boton)
{
    switch (boton) {
    case 1: return QStringLiteral("clic izquierdo");
    case 2: return QStringLiteral("clic derecho");
    case 4: return QStringLiteral("clic del medio");
    case 8: return QStringLiteral("botón Atrás");
    case 16: return QStringLiteral("botón Adelante");
    default: return QStringLiteral("botón %1").arg(boton);
    }
}

QString describirPaso(const Paso &p)
{
    switch (p.tipo) {
    case Paso::TeclaAbajo: return QStringLiteral("Apretar %1").arg(nombreTecla(quint8(p.a)));
    case Paso::TeclaArriba: return QStringLiteral("Soltar %1").arg(nombreTecla(quint8(p.a)));
    case Paso::BotonAbajo: return QStringLiteral("Apretar %1").arg(nombreBoton(p.a));
    case Paso::BotonArriba: return QStringLiteral("Soltar %1").arg(nombreBoton(p.a));
    case Paso::Espera: return QStringLiteral("Esperar %1 ms").arg(p.a * MS_ESPERA);
    case Paso::Mover: {
        QStringList partes;
        if (p.a)
            partes << QStringLiteral("%1 a la %2").arg(qAbs(p.a)).arg(p.a > 0 ? QStringLiteral("derecha") : QStringLiteral("izquierda"));
        if (p.b)
            partes << QStringLiteral("%1 hacia %2").arg(qAbs(p.b)).arg(p.b > 0 ? QStringLiteral("abajo") : QStringLiteral("arriba"));
        return QStringLiteral("Mover ") + (partes.isEmpty() ? QStringLiteral("0") : partes.join(QStringLiteral(" y ")));
    }
    case Paso::Repetir: return QStringLiteral("Repetir %1 veces").arg(p.a);
    case Paso::Desconocido: break;
    }
    return QStringLiteral("Paso desconocido (%1)").arg(p.crudo, 6, 16, QLatin1Char('0'));
}

QStringList sinSoltar(const QList<Paso> &pasos)
{
    QStringList apretadas;
    for (const Paso &p : pasos) {
        const QString nombre = p.tipo == Paso::TeclaAbajo || p.tipo == Paso::TeclaArriba ? nombreTecla(quint8(p.a))
                                                                                       : nombreBoton(p.a);
        if (p.tipo == Paso::TeclaAbajo || p.tipo == Paso::BotonAbajo) {
            if (!apretadas.contains(nombre))
                apretadas << nombre;
        } else if (p.tipo == Paso::TeclaArriba || p.tipo == Paso::BotonArriba) {
            apretadas.removeAll(nombre);
        }
    }
    return apretadas;
}

} // namespace m908
