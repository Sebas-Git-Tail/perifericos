// El protocolo del M908, contra una captura de lo que manda el programa oficial y contra un mouse simulado.
#include "acciones.h"
#include "canalhid.h"
#include "macros.h"
#include "mouse_m908.h"
#include "simulado.h"
#include "teclas.h"

#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

using namespace m908;

namespace {

QList<QByteArray> captura(const QString &nombre)
{
    QFile archivo(QStringLiteral(DATOS "/") + nombre);
    QList<QByteArray> tramas;
    if (archivo.open(QIODevice::ReadOnly))
        for (const QByteArray &linea : archivo.readAll().split('\n'))
            if (!linea.isEmpty() && !linea.startsWith('#'))
                tramas << QByteArray::fromHex(linea);
    return tramas;
}

Config distinta()
{
    Config c = Config::deFabrica();
    c.perfilActivo = 2;
    for (int i = 0; i < PERFILES; ++i) {
        Perfil &p = c.perfiles[size_t(i)];
        p.color = QColor(10 + i, 20 + i, 30 + i);
        const Efecto &e = efectos().at(i * 2);
        p.modoLuz = e.modo;
        p.varianteLuz = e.variante;
        p.velocidadLuz = 1 + i;
        p.brillo = 1 + i % 3;
        p.nivelActual = 4 - i;
        p.ponerHz(RESPUESTAS_HZ[size_t(i % 4)]);
        for (int j = 0; j < NIVELES; ++j) {
            p.dpi[size_t(j)].activo = j != i;
            p.dpi[size_t(j)].ponerDpi(valoresDpi().at(i * 17 + j));
        }
        p.botones[size_t(6 + i)] = accionTecla(0x06, 0x01);
    }
    c.macros[4] = codificarMacro({{Paso::TeclaAbajo, 0x04}, {Paso::Espera, 10}, {Paso::TeclaArriba, 0x04}});
    c.macros[14] = QByteArray(BYTES_MACRO, '\x04');
    return c;
}

} // namespace

class TstMouse : public QObject
{
    Q_OBJECT

private slots:
    void mandaLoMismoQueElProgramaOficial()
    {
        const QList<QByteArray> oficial = captura(QStringLiteral("m908-fabrica.txt"));
        QVERIFY(oficial.size() > 150);
        const QList<QByteArray> propias = tramasConfig(Config::deFabrica());
        QCOMPARE(propias.size(), oficial.size());
        for (qsizetype i = 0; i < oficial.size(); ++i)
            QVERIFY2(propias.at(i) == oficial.at(i),
                     qPrintable(QStringLiteral("trama %1: %2 en vez de %3").arg(i).arg(QString::fromLatin1(propias.at(i).toHex(' ')),
                                                                                     QString::fromLatin1(oficial.at(i).toHex(' ')))));
    }

    void mandaLoMismoQueMouseM908()
    {
        // Se aplican sus tramas a un mouse de mentira, se lee la configuración y se vuelve a armar con lo propio
        const QList<QByteArray> suyas = captura(QStringLiteral("m908-ejemplo.txt"));
        MouseSimulado canal;
        for (const QByteArray &t : suyas)
            QVERIFY(canal.ponerFeature(t));
        Mouse mouse(canal);
        Config c = Config::deFabrica();
        QVERIFY2(mouse.leer(c), qPrintable(mouse.error()));
        QCOMPARE(c.perfilActivo, 2);
        const Perfil &p = c.perfiles[0];
        QCOMPARE(p.velocidadLuz, 1);            // «speed=1» en su archivo; al leer, mouse_m908 dice 2
        QCOMPARE(p.color, QColor(0x50, 0xff, 0x00));
        QCOMPARE(p.hz(), 500);
        QVERIFY(!p.dpi[0].activo && p.dpi[1].activo && p.dpi[1].dpi() == 1000);
        QCOMPARE(describir(p.botones[8]), QStringLiteral("Macro 1"));
        QCOMPARE(describir(p.botones[13]), QStringLiteral("Disparo: A × 5"));
        QCOMPARE(describir(p.botones[15]), QStringLiteral("Mayús + Super + 2"));

        const QList<QByteArray> propias = tramasConfig(c) + tramasPerfilActivo(2);
        QCOMPARE(propias.size(), suyas.size());
        for (qsizetype i = 0; i < suyas.size(); ++i) {
            // Única diferencia: mouse_m908 manda siempre el perfil 1 y lo cambia después; acá va directo el que está en uso
            if (suyas.at(i).startsWith(QByteArray::fromHex("02f32c0002000000")) && i < tramasConfig(c).size()) {
                QCOMPARE(int(propias.at(i).at(8)), 2);
                QCOMPARE(int(suyas.at(i).at(8)), 0);
                continue;
            }
            QVERIFY2(propias.at(i) == suyas.at(i), qPrintable(QStringLiteral("trama %1").arg(i)));
        }
    }

    void macrosIgualesAMouseM908()
    {
        const QList<QByteArray> suyas = captura(QStringLiteral("m908-ejemplo-macros.txt"));
        MouseSimulado canal;
        for (const QByteArray &t : suyas)
            QVERIFY(canal.ponerFeature(t));
        QList<QByteArray> propias;
        for (int i = 0; i < MACROS; ++i) {
            const QList<Paso> pasos = decodificarMacro(canal.memoria.mid(0x478 + BYTES_MACRO * i, BYTES_MACRO));
            QCOMPARE(pasos.size(), i < 3 ? 12 : 0);
            propias += tramasMacro(i, codificarMacro(pasos));
        }
        QCOMPARE(propias, suyas);
        QCOMPARE(describirPaso({Paso::Espera, 25}), QStringLiteral("Esperar 250 ms"));
    }

    void leeLoQueEscribe()
    {
        MouseSimulado canal;
        Mouse mouse(canal);
        const Config c = distinta();
        int ultimo = 0, total = 0;
        QVERIFY2(mouse.escribir(c, {4, 14}, [&](int h, int t) { QCOMPARE(h, ultimo + 1); ultimo = h; total = t; }), qPrintable(mouse.error()));
        QCOMPARE(ultimo, total);
        Config leida = Config::deFabrica();
        QVERIFY(mouse.leer(leida));
        for (Perfil &p : leida.perfiles)
            QCOMPARE(p.rueda, 1);
        QVERIFY(leida == c);
    }

    void soloMandaLasMacrosPedidas()
    {
        MouseSimulado canal;
        QVERIFY(Mouse(canal).escribir(Config::deFabrica(), {}));
        QVERIFY(std::none_of(canal.recibidas.begin(), canal.recibidas.end(), [](const QByteArray &t) { return t.at(0) == 4; }));
    }

    void leerNoEscribe()
    {
        MouseSimulado canal;
        const QByteArray antes = canal.memoria;
        Config c;
        QVERIFY(Mouse(canal).leer(c));
        QCOMPARE(canal.memoria, antes);
        for (const QByteArray &t : canal.recibidas)
            QVERIFY2(quint8(t.at(1)) == 0xf2 || quint8(t.at(1)) == 0xf5, t.toHex(' ').constData());
        QCOMPARE(canal.recibidas.first(), QByteArray::fromHex("02f50000000000000000000000000000"));
        QCOMPARE(canal.recibidas.last(), QByteArray::fromHex("02f50100000000000000000000000000"));
    }

    void noMandaNadaSiDejariaElMouseInutil()
    {
        MouseSimulado canal;
        Mouse mouse(canal);
        Config c = Config::deFabrica();
        for (NivelDpi &n : c.perfiles[1].dpi)
            n.activo = false;
        c.perfiles[3].botones[0] = ACCION_NADA;
        QCOMPARE(c.problemas().size(), 2);
        QVERIFY(!mouse.escribir(c, {}));
        QVERIFY(mouse.error().contains(QStringLiteral("perfil 2")) && mouse.error().contains(QStringLiteral("perfil 4")));
        QVERIFY(canal.recibidas.isEmpty());
        // Si otro botón hace de clic izquierdo, sirve
        c = Config::deFabrica();
        c.perfiles[0].botones[0] = ACCION_NADA;
        c.perfiles[0].botones[1] = ACCION_CLIC_IZQUIERDO;
        QVERIFY(c.problemas().isEmpty());
    }

    void avisaSiSeDesconecta()
    {
        MouseSimulado canal;
        Mouse mouse(canal);
        Config c = distinta();
        const Config antes = c;
        canal.fallarEn = 60;
        QVERIFY(!mouse.leer(c));
        QVERIFY(c == antes);        // una lectura cortada no deja datos a medias
        QVERIFY(!mouse.error().isEmpty());
        canal.recibidas.clear();
        QVERIFY(!mouse.escribir(c, {}));
        QVERIFY(!mouse.error().isEmpty());
    }

    void usarPerfil()
    {
        MouseSimulado canal;
        QVERIFY(Mouse(canal).usarPerfil(3));
        QCOMPARE(canal.recibidas.size(), 6);
        QCOMPARE(canal.recibidas.first(), QByteArray::fromHex("02f32c00020000000300000000000000"));
        Config c;
        QVERIFY(Mouse(canal).leer(c));
        QCOMPARE(c.perfilActivo, 3);
    }

    void dpi()
    {
        QCOMPARE(valoresDpi().size(), 92);
        QCOMPARE(valoresDpi().first(), 200);
        QCOMPARE(valoresDpi().last(), 12400);
        for (int v : valoresDpi()) {
            NivelDpi n;
            n.ponerDpi(v);
            QCOMPARE(n.dpi(), v);
        }
        QCOMPARE((NivelDpi{true, 0x7777}).dpi(), 0);
    }

    void acciones()
    {
        // Bytes de keymap.md y data.cpp de mouse_m908
        QCOMPARE(accionTecla(0x04), (Accion{0x90, 0, 0x04, 0}));
        QCOMPARE(accionTecla(0x04, 0x02 | 0x08), (Accion{0x8f, 0x0a, 0x04, 0}));
        QCOMPARE(accionDisparo(0x81, 5, 1), (Accion{0x99, 0x81, 5, 1}));
        QCOMPARE(accionFrancotirador(200), (Accion{0x9a, 1, 4, 4}));
        QCOMPARE(accionMacro(1, RepetirMacro::Veces), (Accion{0x91, 0x00, 1, 0}));
        QCOMPARE(accionMacro(15, RepetirMacro::Veces, 25), (Accion{0x91, 0x0e, 25, 0}));
        QCOMPARE(accionMacro(1, RepetirMacro::HastaVolverAApretar), (Accion{0x91, 0x40, 0xff, 0xff}));
        QCOMPARE(accionMacro(15, RepetirMacro::MientrasSeAprieta), (Accion{0x91, 0x8e, 0xff, 0xff}));
        for (int n = 1; n <= 15; ++n) {
            for (auto como : {RepetirMacro::Veces, RepetirMacro::MientrasSeAprieta, RepetirMacro::HastaVolverAApretar}) {
                const DatosMacro d = datosMacro(accionMacro(n, como, 7));
                QCOMPARE(d.numero, n);
                QVERIFY(d.como == como);
                QCOMPARE(d.veces, como == RepetirMacro::Veces ? 7 : 1);
            }
        }
        QCOMPARE(accionMacro(16, RepetirMacro::Veces), ACCION_NADA);
        QCOMPARE(describir(accionTecla(0x06, 0x01)), QStringLiteral("Ctrl + C"));
        QCOMPARE(describir({0x82, 0, 0, 0}), QStringLiteral("Clic derecho"));
        QCOMPARE(describir({0x92, 3, 1, 0}), QStringLiteral("Disparo: clic izquierdo × 3"));
        QCOMPARE(describir(ACCION_NADA), QStringLiteral("Nada"));
        QCOMPARE(describir({0x8e, 0x01, 0xff, 0x11}), QStringLiteral("Otra (8e 01 ff 11)"));
        QVERIFY(tipoDe({0x91, 0x4f, 0xff, 0xff}) == TipoAccion::Desconocida);
    }

    void macros()
    {
        const QList<Paso> pasos{{Paso::TeclaAbajo, 0xe0}, {Paso::TeclaAbajo, 0x04}, {Paso::Espera, 255}, {Paso::TeclaArriba, 0x04},
                                {Paso::TeclaArriba, 0xe0}, {Paso::BotonAbajo, 2}, {Paso::BotonArriba, 2}, {Paso::Mover, -120, 0},
                                {Paso::Mover, 0, 120}, {Paso::Repetir, 65535}};
        const QByteArray b = codificarMacro(pasos);
        QCOMPARE(b.size(), BYTES_MACRO);
        QVERIFY(b.startsWith(QByteArray::fromHex("84e00084040006ff0004040004e000810200010200028800020078ffffff")));
        QCOMPARE(decodificarMacro(b), pasos);
        QVERIFY(decodificarMacro(QByteArray(BYTES_MACRO, '\0')).isEmpty());
        QVERIFY(sinSoltar(pasos).isEmpty());
        QCOMPARE(sinSoltar(pasos.first(4)), QStringList{QStringLiteral("Ctrl izquierdo")});
        // Lo que no se entiende se conserva igual
        const QByteArray raro = QByteArray::fromHex("8404005566770404000000").leftJustified(BYTES_MACRO, '\0');
        QCOMPARE(codificarMacro(decodificarMacro(raro)), raro);
        // Y lo que no entra se corta sin pasarse
        QCOMPARE(codificarMacro(QList<Paso>(100, Paso{Paso::Espera, 1})).size(), BYTES_MACRO);
        QCOMPARE(decodificarMacro(codificarMacro(QList<Paso>(100, Paso{Paso::Espera, 1}))).size(), PASOS_MACRO);
    }

    void teclas()
    {
        QCOMPARE(nombreTecla(0x04), QStringLiteral("A"));
        QCOMPARE(int(hidDesdeEvdev(30)), 0x04);     // KEY_A
        QCOMPARE(int(hidDesdeEvdev(28)), 0x28);     // KEY_ENTER
        QCOMPARE(int(hidDesdeEvdev(0)), 0);
        QCOMPARE(int(hidDesdeEvdev(9999)), 0);
        QCOMPARE(nombreTecla(0x31), QStringLiteral("\\ |"));
        QCOMPARE(nombreTecla(0x34), QStringLiteral("' \""));
    }

    void buscarDispositivo()
    {
        // Un /sys de mentira con dos interfaces del mouse: la de configuración es la que tiene la página 0xFFA0
        QTemporaryDir raiz;
        const auto poner = [&raiz](const QString &nombre, const QByteArray &id, const QByteArray &descriptor) {
            const QString base = raiz.path() + QStringLiteral("/sys/") + nombre + QStringLiteral("/device/");
            QVERIFY(QDir().mkpath(base));
            QFile evento(base + QStringLiteral("uevent")), desc(base + QStringLiteral("report_descriptor"));
            QVERIFY(evento.open(QIODevice::WriteOnly) && desc.open(QIODevice::WriteOnly));
            evento.write("DRIVER=hid-generic\nHID_ID=0003:" + id + "\nHID_NAME=USB Gaming Mouse\n");
            desc.write(descriptor);
        };
        poner(QStringLiteral("hidraw2"), "000004D9:0000FC4D", QByteArray::fromHex("05010902a101"));
        poner(QStringLiteral("hidraw4"), "000004D9:0000FC4D", QByteArray::fromHex("050c0901a10106a0ff0901"));
        poner(QStringLiteral("hidraw5"), "00000B05:00001939", QByteArray::fromHex("06a0ff0901"));
        const QString sys = raiz.path() + QStringLiteral("/sys"), dev = raiz.path();
        const auto mouse = buscarHid(VENDEDOR, PRODUCTO, PAGINA, sys, dev);
        QVERIFY(mouse.has_value());
        QCOMPARE(mouse->ruta, dev + QStringLiteral("/hidraw4"));
        QCOMPARE(mouse->nombre, QStringLiteral("USB Gaming Mouse"));
        QVERIFY(!mouse->accesible);
        QVERIFY(!buscarHid(0x1234, 0x5678, PAGINA, sys, dev).has_value());
    }
};

QTEST_GUILESS_MAIN(TstMouse)
#include "tst_mouse.moc"
