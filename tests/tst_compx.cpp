// El protocolo del M808-KS. Las tramas esperadas son capturas del programa oficial con un M711 Pro, que tiene la
// misma memoria: salen de las pruebas de open-m711pro (https://github.com/mateusands/open-m711pro, GPL-3.0).
#include "mouse_compx.h"
#include "respaldo.h"
#include "simulado.h"
#include "teclas.h"

#include <QtTest>

using namespace compx;

namespace {

QStringList enHex(const Config &nueva, const Config &actual)
{
    QStringList lista;
    for (const Trama &t : cambios(nueva, actual))
        lista << QString::fromLatin1(pedido(0x07, t.direccion, t.datos).toHex());
    return lista;
}

} // namespace

class TstCompx : public QObject
{
    Q_OBJECT

private slots:
    void leeElMouseReal()
    {
        // La memoria de fábrica es la que se leyó del M808-KS
        MouseCompxSimulado canal;
        Config c;
        c.ponerHz(125);
        Mouse mouse(canal);
        QVERIFY2(mouse.leer(c), qPrintable(mouse.error()));
        QVERIFY(canal.escrituras.isEmpty());
        QCOMPARE(c.hz(), 1000);
        const QList<int> dpi{1000, 2000, 4000, 8000, 16000};
        for (int i = 0; i < NIVELES; ++i)
            QCOMPARE(c.dpi(i), dpi.at(i));
        QCOMPARE(c.colorNivel(1), QColor(0, 0, 255));
        QCOMPARE(c.efecto(), quint8(0x00));
        QCOMPARE(c.color(), QColor(255, 0, 0));
        QCOMPARE(c.brillo(), 100);
        QCOMPARE(c.velocidad(), VELOCIDADES);
        QStringList acciones;
        for (const BotonFisico &b : botonesFisicos())
            acciones << describir(c.accion(b.registro));
        QCOMPARE(acciones, QStringList({"Clic izquierdo", "Clic derecho", "Clic del medio", "Subir DPI", "Bajar DPI",
                                        "Cambiar la frecuencia de respuesta", "Adelante", "Atrás"}));
        QVERIFY(c.problemas().isEmpty());
        Bateria b;
        QVERIFY(mouse.leerBateria(b));
        QCOMPARE(b.porciento, 40);
        QVERIFY(!b.cargando);
    }

    void mismasTramasQueElProgramaOficial()
    {
        const Config base;
        Config c = base;
        QVERIFY(enHex(c, base).isEmpty());

        c.ponerEfecto(0x02);                    // fijo, rojo
        c.ponerVelocidadCruda(0x96);
        QCOMPARE(enHex(c, base), QStringList{"08070000a00702ff000096ffbf0000004a"});
        c.ponerColor(QColor(0, 255, 0));
        QCOMPARE(enHex(c, base), QStringList{"08070000a0070200ff0096ffbf0000004a"});
        c.ponerBrillo(50);
        QCOMPARE(enHex(c, base), QStringList{"08070000a0070200ff0096328c0000004a"});
        c = base;
        c.ponerEfecto(0x01);
        c.ponerVelocidadCruda(0xbe);
        QCOMPARE(enHex(c, base), QStringList{"08070000a00701ff0000beff980000004a"});

        c = base;
        c.ponerDpi(0, 10000);
        QCOMPARE(enHex(c, base), QStringList({"080700000c087777006717170027000088", "0807000014082f2f00f75f5f0097000080",
                                              "080700001c04bdbd00db000000000000d1"}));
        c.ponerDpi(0, 700);
        QCOMPARE(enHex(c, base).first(), QStringLiteral("080700000c080707004717170027000088"));

        c = base;
        c.ponerColorNivel(0, Qt::black);
        QCOMPARE(enHex(base, c), QStringList({"080700002c08ff0000560000ff56000068", "08070000340800ff0056ffff0057000060",
                                              "080700003c04ff8000d6000000000000b1"}));
        c = base;
        c.ponerLuzDpi(0);
        QCOMPARE(enHex(c, base), QStringList{"080700004c0200550000000000000000a3"});

        c = base;
        c.ponerAccion(9, accionesSimples().at(14).accion);      // pista anterior
        QCOMPARE(describir(c.accion(9)), QStringLiteral("Pista anterior"));
        QCOMPARE(enHex(c, base), QStringList({"0807000220080282b60042b600230000c7", "0807000080080000005505000050000014"}));
        QCOMPARE(QString::fromLatin1(pedido(0x04).toHex()), QStringLiteral("0804000000000000000000000000000049"));
    }

    void teclasYCombinaciones()
    {
        const auto ranura = [](const Accion &a) {
            Config c;
            c.ponerAccion(11, a);
            return QString::fromLatin1(c.ranuras().at(11).toHex());
        };
        QCOMPARE(ranura(accionTecla(0x1f)), QStringLiteral("02811f00411f0053"));
        QCOMPARE(ranura(accionTecla(0x06, 0x01)), QStringLiteral("0480010081060040010041060" "0c1"));
        // Ctrl + Alt + A: captura de otro mouse del mismo fabricante (M686, en mouse_m908)
        QCOMPARE(ranura(accionTecla(0x04, 0x05)), QStringLiteral("06800100800400810400400100400400410400fb"));
        QCOMPARE(accionTecla(0x04, 0x07), Accion{});            // no entran cuatro
        for (const auto &[hid, mods] : QList<QPair<quint8, quint8>>{{0x04, 0}, {0x04, 0x01}, {0x4c, 0x05}, {0xe0, 0}, {0x65, 0x40}, {0xe1, 0x01}, {0xe6, 0x03}}) {
            quint8 h = 0, m = 0;
            QVERIFY(esTecla(accionTecla(hid, mods), &h, &m));
            QCOMPARE(h, hid);
            QCOMPARE(m, mods);
        }
        QCOMPARE(describir(accionTecla(0x06, 0x01)), QStringLiteral("Ctrl + C"));
        for (const AccionConNombre &a : accionesSimples())
            QVERIFY(!esTecla(a.accion));
    }

    void escribeSoloLoQueCambioYLoComprueba()
    {
        MouseCompxSimulado canal;
        const QByteArray antes = canal.memoria;
        Mouse mouse(canal);
        Config leida, c;
        QVERIFY(mouse.leer(leida));
        c = leida;
        c.ponerAccion(4, accionTecla(0x06, 0x01));
        c.ponerHz(500);
        canal.perder = 2;                                       // el receptor pierde respuestas
        QVERIFY2(mouse.escribir(c), qPrintable(mouse.error()));
        for (int i = 0; i < canal.memoria.size(); ++i) {
            const bool tocado = i < 2 || (i >= 0x70 && i < 0x78) || (i >= 0x180 && i < 0x18e);
            QVERIFY2(tocado || canal.memoria.at(i) == antes.at(i), qPrintable(QString::number(i, 16)));
        }
        Config otra;
        QVERIFY(mouse.leer(otra));
        QVERIFY(cambios(otra, c).isEmpty());
        QCOMPARE(describir(otra.accion(4)), QStringLiteral("Ctrl + C"));

        canal.noGuardarEn = 0;                                  // contesta que sí pero no guarda
        c.ponerHz(250);
        QVERIFY(!mouse.escribir(c));
        QVERIFY(mouse.error().contains(QStringLiteral("no guardó")));
    }

    void dormidoNoContesta()
    {
        MouseCompxSimulado canal;
        canal.dormido = true;
        Mouse mouse(canal);
        Config c;
        QVERIFY(!mouse.leer(c));
        QVERIFY(mouse.error().contains(QStringLiteral("Movelo")));
        Bateria b;
        QVERIFY(!mouse.leerBateria(b));
        QCOMPARE(b.porciento, -1);
    }

    void rechazaOtrosMousesDelMismoReceptor()
    {
        // Como el M913: los clics están en los registros 6 y 7
        MouseCompxSimulado canal;
        canal.memoria.replace(0x78, 8, QByteArray::fromHex("0102005201010053"));
        Mouse mouse(canal);
        Config c;
        c.ponerHz(125);
        QVERIFY(!mouse.leer(c));
        QVERIFY(mouse.error().contains(QStringLiteral("otro mouse")));
        QCOMPARE(c.hz(), 125);                                  // no toca lo que recibe
        canal.memoria.fill('\xff');
        QVERIFY(!mouse.leer(c));
        QVERIFY(!mouse.escribir(c));                            // lo cambiaron después de leer
        QVERIFY(!mouse.escribioAlgo());
        QVERIFY(canal.escrituras.isEmpty());
    }

    void cortadaNoDejaSinClicIzquierdo()
    {
        Config c;
        c.ponerAccion(0, accionesSimples().at(1).accion);
        c.ponerAccion(3, accionesSimples().first().accion);
        const int tramas = int(cambios(c, Config()).size());
        QCOMPARE(tramas, 2);
        for (int cortar = 1; cortar <= tramas; ++cortar) {
            MouseCompxSimulado canal;
            canal.dormirTras = cortar;
            Mouse mouse(canal);
            QVERIFY(!mouse.escribir(c));
            QVERIFY(mouse.escribioAlgo());
            canal.dormido = false;
            Config quedo;
            QVERIFY(mouse.leer(quedo));
            QVERIFY(quedo.problemas().isEmpty());
        }
    }

    void devuelveUnaRanuraQueNoEntiende()
    {
        MouseCompxSimulado canal;
        canal.memoria.replace(0x60 + 4 * 4, 4, QByteArray::fromHex("05000050"));
        const QByteArray rara = QByteArray(32, '\x33');
        canal.memoria.replace(0x100 + 0x20 * 4, 32, rara);
        Mouse mouse(canal);
        Config antes, copia;
        QVERIFY(mouse.leer(antes));
        QVERIFY(respaldo::desdeJson(respaldo::aJson(antes), copia, nullptr));
        Config c = antes;
        c.ponerAccion(4, c.accion(4));                          // aceptar el diálogo sin tocar nada
        QVERIFY(cambios(c, antes).isEmpty());
        c.ponerAccion(4, accionTecla(0x06, 0x01));
        QVERIFY(mouse.escribir(c));
        QVERIFY(canal.memoria.mid(0x180, 32) != rara);
        QVERIFY(mouse.escribir(copia));
        QCOMPARE(canal.memoria.mid(0x180, 32), rara);
    }

    void sinClicIzquierdoNoSeManda()
    {
        MouseCompxSimulado canal;
        Mouse mouse(canal);
        Config c;
        c.ponerAccion(0, Accion{});
        QVERIFY(!c.problemas().isEmpty());
        QVERIFY(!mouse.escribir(c));
        QVERIFY(canal.escrituras.isEmpty());
        c.ponerAccion(3, accionesSimples().first().accion);     // el clic pasa a otro botón
        QVERIFY(c.problemas().isEmpty());
        c.ponerAccion(3, Accion{});
        c.ponerAccion(5, accionesSimples().first().accion);     // a este registro no lo dispara ningún botón
        QVERIFY(!c.problemas().isEmpty());
    }

    void valores()
    {
        Config c;
        for (int dpi : valoresDpi()) {
            c.ponerDpi(2, dpi);
            QCOMPARE(c.dpi(2), dpi);
        }
        QCOMPARE(valoresDpi().last(), 16000);
        for (int hz : RESPUESTAS_HZ) {
            c.ponerHz(hz);
            QCOMPARE(c.hz(), hz);
        }
        for (int v = 1; v <= VELOCIDADES; ++v) {
            c.ponerVelocidad(v);
            QCOMPARE(c.velocidad(), v);
        }
        for (int b : {0, 1, 50, 99, 100}) {
            c.ponerBrillo(b);
            QCOMPARE(c.brillo(), b);
        }
    }

    void archivoIdaYVuelta()
    {
        Config c, leida;
        c.ponerAccion(3, accionTecla(0x19, 0x01));
        c.ponerDpi(4, 3200);
        QString error;
        QVERIFY2(respaldo::desdeJson(respaldo::aJson(c), leida, &error), qPrintable(error));
        QVERIFY(cambios(leida, c).isEmpty());
        QCOMPARE(leida.memoria(), c.memoria());
        QVERIFY(!respaldo::desdeJson(respaldo::aJson(m908::Config::deFabrica()), leida, &error));
        QVERIFY(error.contains(QStringLiteral("otro dispositivo")));
        QVERIFY(!respaldo::desdeJson(respaldo::aJson(c).replace("\"0154", "\"0254"), leida, &error));
    }
};

QTEST_GUILESS_MAIN(TstCompx)
#include "tst_compx.moc"
