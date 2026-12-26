// Mouse y teclado de mentira, en memoria: para las pruebas y para «perifericos --simular» (abrir la app sin
// tener los aparatos, o sin tocarlos).
#pragma once

#include "canalhid.h"

#include <QList>

class MouseSimulado : public CanalHid
{
public:
    MouseSimulado();        // con la configuración de fábrica
    bool ponerFeature(const QByteArray &datos) override;
    QByteArray leerFeature(quint8 reporte, int largo) override;
    bool escribir(const QByteArray &) override { return false; }
    QByteArray leer(int) override { return {}; }
    QString error() const override { return QStringLiteral("El dispositivo se desconectó."); }

    QByteArray memoria;
    QList<QByteArray> recibidas;    // todo lo que le mandaron
    int fallarEn = -1;              // simula que se desenchufa después de tantas tramas

private:
    QByteArray pedido_;
};

class TecladoSimulado : public CanalHid
{
public:
    TecladoSimulado();
    bool ponerFeature(const QByteArray &) override { return false; }
    QByteArray leerFeature(quint8, int) override { return {}; }
    bool escribir(const QByteArray &datos) override;
    QByteArray leer(int milisegundos) override;
    QString error() const override { return QStringLiteral("El dispositivo no respondió."); }

    QByteArray config, colores, mostrados;      // mostrados: modo directo (vacío = no está)
    QList<QByteArray> cola;                     // respuestas que faltan leer
    int escrituras = 0;                         // paquetes que graban algo
};
