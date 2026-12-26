#include "simulado.h"
#include "teclado_evision.h"

#include <QSet>
#include <QtTest>

using namespace evision;

class TstTeclado : public QObject
{
    Q_OBJECT

private slots:
    void paquetes()
    {
        // Respuestas del teclado real al pedir la configuración y los colores: repiten orden, largo, posición y suma
        QCOMPARE(paquete(0x05, {}, 0x10, 0).left(8), QByteArray::fromHex("0415000510000000"));
        QCOMPARE(paquete(0x05, {}, 0x10, 0x10).left(8), QByteArray::fromHex("0425000510100000"));
        QCOMPARE(paquete(0x10, {}, 0x36, 0).left(8), QByteArray::fromHex("0446001036000000"));
        QCOMPARE(paquete(0x11, QByteArray(54, '\xff'), 54, 324).size(), 64);
    }

    void leeLoQueEscribe()
    {
        TecladoSimulado canal;
        Teclado teclado(canal);
        Estado antes;
        QVERIFY(teclado.leer(antes));
        QCOMPARE(int(antes.efecto), int(EFECTO_POR_TECLA));
        QCOMPARE(antes.color, QColor(0x00, 0xaa, 0xe4));
        Estado e = antes;
        e.efecto = 0x02;
        e.brillo = 1;
        e.velocidad = 5;
        e.direccion = 1;
        e.multicolor = 1;
        e.color = QColor(1, 2, 3);
        e.ponerLuz(118, QColor(200, 100, 50));
        QVERIFY2(teclado.escribir(e, antes), qPrintable(teclado.error()));
        QCOMPARE(canal.escrituras, 2);          // la configuración y un solo paquete de colores
        Estado leido;
        QVERIFY(teclado.leer(leido));
        QVERIFY(leido == e);
        QCOMPARE(leido.luz(118), QColor(200, 100, 50));
        QVERIFY(teclado.escribir(e, e));        // sin cambios no graba nada
        QCOMPARE(canal.escrituras, 2);
    }

    void mostrarNoGraba()
    {
        TecladoSimulado canal;
        Teclado teclado(canal);
        const QByteArray colores = canal.colores;
        QVERIFY(teclado.mostrar(QByteArray(BYTES_COLORES, '\x7f')));
        QCOMPARE(canal.mostrados, QByteArray(BYTES_COLORES, '\x7f'));
        QVERIFY(teclado.dejarDeMostrar());
        QVERIFY(canal.mostrados.isEmpty());
        QCOMPARE(canal.colores, colores);
        QCOMPARE(canal.escrituras, 0);
    }

    void ignoraRespuestasAjenas()
    {
        TecladoSimulado canal;
        canal.cola << paquete(0x12, {}, 54, 108) << QByteArray::fromHex("0201");
        Estado e;
        Teclado teclado(canal);
        QVERIFY2(teclado.leer(e), qPrintable(teclado.error()));
        QCOMPARE(e.colores, canal.colores);
    }

    void teclasSinRepetir()
    {
        QSet<int> luces;
        QList<qreal> anchos(FILAS, 0);
        for (const TeclaFisica &t : teclasFisicas()) {
            QVERIFY(!luces.contains(t.luz) && t.luz >= 0 && t.luz < LUCES);
            luces << t.luz;
            anchos[t.fila] += t.ancho;
        }
        QCOMPARE(luces.size(), 61);
        QCOMPARE(anchos, QList<qreal>(FILAS, UNIDADES_ANCHO));
        QSet<int> codigos;
        for (const Efecto &e : efectos())
            codigos << e.codigo;
        QCOMPARE(codigos.size(), efectos().size());
    }
};

QTEST_GUILESS_MAIN(TstTeclado)
#include "tst_teclado.moc"
