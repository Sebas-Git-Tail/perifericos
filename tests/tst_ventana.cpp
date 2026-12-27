// La ventana entera con dispositivos de mentira: leer, cambiar, aplicar y descartar.
#include "audio.h"
#include "dialogoaccion.h"
#include "dialogoaccioncompx.h"
#include "paginaauriculares.h"
#include "paginamouse.h"
#include "paginamousecompx.h"
#include "paginateclado.h"
#include "piezas.h"
#include "respaldo.h"
#include "simulado.h"
#include "tecladodibujado.h"
#include "ventanaprincipal.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QLabel>
#include <QListWidget>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class TstVentana : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir datos_;       // propia: las pruebas corren a la vez y no se tocan las copias ni los ajustes de verdad

    struct Armada
    {
        std::shared_ptr<MouseSimulado> mouse = std::make_shared<MouseSimulado>();
        std::shared_ptr<MouseCompxSimulado> compx = std::make_shared<MouseCompxSimulado>();
        std::shared_ptr<TecladoSimulado> teclado = std::make_shared<TecladoSimulado>();
        AudioSimulado *audio = new AudioSimulado;       // se lo queda la ventana
        VentanaPrincipal ventana{Origen::simulado(mouse), Origen::simulado(compx), Origen::simulado(teclado), audio};
        PaginaMouse *paginaMouse = ventana.findChild<PaginaMouse *>();
        PaginaMouseCompx *paginaCompx = ventana.findChild<PaginaMouseCompx *>();
        PaginaTeclado *paginaTeclado = ventana.findChild<PaginaTeclado *>();

        Armada() { ventana.show(); }
        static QPushButton *aplicar(QWidget *pagina) { return pagina->findChild<QPushButton *>(QStringLiteral("aplicar")); }
        static QPushButton *descartar(QWidget *pagina) { return pagina->findChild<QPushButton *>(QStringLiteral("descartar")); }
        bool leidos()
        {
            return QTest::qWaitFor([this] { return paginaMouse->findChild<QTabWidget *>()->isVisibleTo(paginaMouse)
                                                && paginaCompx->findChild<QTabWidget *>()->isVisibleTo(paginaCompx)
                                                && paginaTeclado->findChild<TecladoDibujado *>()->isVisibleTo(paginaTeclado); });
        }
    };

private slots:
    void initTestCase()
    {
        qputenv("XDG_DATA_HOME", datos_.path().toLocal8Bit());
        QVERIFY(respaldo::carpeta().startsWith(datos_.path()));
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, datos_.path());
        QCoreApplication::setOrganizationName(QStringLiteral("perifericos-prueba"));
        QCoreApplication::setApplicationName(QStringLiteral("perifericos-prueba"));
    }

    void leeAlAbrirSinEscribirNada()
    {
        Armada a;
        const QByteArray antes = a.mouse->memoria;
        QVERIFY(a.leidos());
        QVERIFY(!a.paginaMouse->hayCambios());
        QVERIFY(!a.paginaTeclado->hayCambios());
        QVERIFY(!a.paginaCompx->hayCambios());
        QVERIFY(a.compx->escrituras.isEmpty());
        QVERIFY(!Armada::aplicar(a.paginaMouse)->isEnabled());
        QCOMPARE(a.mouse->memoria, antes);
        QCOMPARE(a.teclado->escrituras, 0);
        QVERIFY(a.teclado->mostrados.isEmpty());
    }

    void cambiaElMouse()
    {
        Armada a;
        QVERIFY(a.leidos());
        const QByteArray antes = a.mouse->memoria;
        auto *efecto = a.paginaMouse->findChild<QComboBox *>(QStringLiteral("efecto"));
        const int otro = efecto->currentIndex() == 0 ? 1 : 0;
        efecto->setCurrentIndex(otro);
        emit efecto->activated(otro);
        QVERIFY(a.paginaMouse->hayCambios());
        QCOMPARE(a.mouse->memoria, antes);              // nada se manda hasta Aplicar

        Armada::descartar(a.paginaMouse)->click();
        QVERIFY(!a.paginaMouse->hayCambios());
        QVERIFY(efecto->currentIndex() != otro);

        efecto->setCurrentIndex(otro);
        emit efecto->activated(otro);
        QVERIFY(Armada::aplicar(a.paginaMouse)->isEnabled());
        Armada::aplicar(a.paginaMouse)->click();
        QTRY_VERIFY(!a.paginaMouse->hayCambios());
        QVERIFY(a.mouse->memoria != antes);
        QCOMPARE(QDir(respaldo::carpeta()).entryList({QStringLiteral("mouse*.json")}).size(), 1);
    }

    void cambiaElMouseCompx()
    {
        Armada a;
        QVERIFY(a.leidos());
        auto *cual = a.ventana.findChild<Segmentos *>(QStringLiteral("cualMouse"));
        QVERIFY(cual->isVisibleTo(&a.ventana));             // están los dos
        QVERIFY(a.paginaMouse->isVisible());
        cual->boton(1)->click();
        QVERIFY(a.paginaCompx->isVisible());
        const auto dice = [&a](const QString &texto) {
            const QList<QLabel *> etiquetas = a.paginaCompx->findChildren<QLabel *>();
            return std::any_of(etiquetas.begin(), etiquetas.end(), [&](const QLabel *e) { return e->text() == texto; });
        };
        QTRY_VERIFY(dice(QStringLiteral("Batería 40 %")));

        const QByteArray antes = a.compx->memoria;
        auto *luzDpi = a.paginaCompx->findChild<QCheckBox *>(QStringLiteral("luzDpi"));
        QVERIFY(luzDpi->isChecked());
        luzDpi->click();
        QVERIFY(a.paginaCompx->hayCambios());
        luzDpi->click();
        QVERIFY(!a.paginaCompx->hayCambios());              // vuelve al modo que tenía, no a otro
        a.paginaCompx->findChild<Segmentos *>(QStringLiteral("respuesta"))->boton(0)->click();
        auto *efecto = a.paginaCompx->findChild<QComboBox *>(QStringLiteral("efecto"));
        efecto->setCurrentIndex(0);
        emit efecto->activated(0);
        QCOMPARE(a.compx->memoria, antes);                  // nada se manda hasta Aplicar
        Armada::aplicar(a.paginaCompx)->click();
        QTRY_VERIFY(!a.paginaCompx->hayCambios());
        QCOMPARE(a.compx->escrituras.size(), 2);            // la respuesta y la luz, nada más
        QCOMPARE(quint8(a.compx->memoria.at(0)), quint8(8));
        QCOMPARE(QDir(respaldo::carpeta()).entryList({QStringLiteral("mouse-m808-ks*.json")}).size(), 1);
    }

    void siSeCortaLaEscrituraDescartarRelee()
    {
        Armada a;
        QVERIFY(a.leidos());
        auto *respuesta = a.paginaCompx->findChild<Segmentos *>(QStringLiteral("respuesta"));
        auto *luzDpi = a.paginaCompx->findChild<QCheckBox *>(QStringLiteral("luzDpi"));
        auto *descartar = a.paginaCompx->findChild<QPushButton *>(QStringLiteral("descartar"));
        respuesta->boton(0)->click();
        luzDpi->click();
        a.compx->dormirTras = 1;                            // guarda la respuesta y no la luz
        Armada::aplicar(a.paginaCompx)->click();
        QTRY_VERIFY(a.compx->dormido);
        QTRY_VERIFY(descartar->isEnabled());
        a.compx->dormido = false;
        descartar->click();
        QTRY_VERIFY(!a.paginaCompx->hayCambios());
        QCOMPARE(respuesta->indice(), 0);                   // lo que quedó en el mouse, no lo de antes
        QVERIFY(luzDpi->isChecked());
    }

    void muestraElMouseConectado()
    {
        auto uno = std::make_shared<Conexion>(Conexion::NoConectado), otro = std::make_shared<Conexion>(Conexion::NoConectado);
        const auto origen = [](std::shared_ptr<Conexion> c, std::shared_ptr<CanalHid> canal) {
            return Origen{[c] { return *c; }, [canal](QString *) { return canal; }};
        };
        VentanaPrincipal v(origen(uno, std::make_shared<MouseSimulado>()), origen(otro, std::make_shared<MouseCompxSimulado>()),
                           Origen::simulado(std::make_shared<TecladoSimulado>()), new AudioSimulado);
        v.show();
        auto *m908 = v.findChild<PaginaMouse *>();
        auto *compx = v.findChild<PaginaMouseCompx *>();
        auto *cual = v.findChild<Segmentos *>(QStringLiteral("cualMouse"));
        const auto revisar = [&v] {
            for (Servicio *s : v.findChildren<Servicio *>())
                s->revisarConexion();
        };
        QVERIFY(m908->isVisible() && !cual->isVisible());
        *otro = Conexion::Conectado;
        revisar();
        QVERIFY(compx->isVisible() && !cual->isVisible());
        *uno = Conexion::Conectado;
        revisar();
        QVERIFY(compx->isVisible() && cual->isVisible());   // no salta solo al otro
        *otro = Conexion::NoConectado;
        revisar();
        QVERIFY(m908->isVisible() && !cual->isVisible());
    }

    void siElMouseDuermeAvisaYSePuedeReintentar()
    {
        Armada a;
        a.compx->dormido = true;
        QTRY_VERIFY(!a.paginaCompx->findChildren<QLabel *>().isEmpty());
        const auto avisa = [&a] {
            for (const QLabel *e : a.paginaCompx->findChildren<QLabel *>())
                if (e->text().contains(QStringLiteral("Movelo")))
                    return true;
            return false;
        };
        QTRY_VERIFY(avisa());
        a.compx->dormido = false;
        for (QPushButton *b : a.paginaCompx->findChildren<QPushButton *>())
            if (b->text() == QStringLiteral("Volver a intentar"))
                b->click();
        QVERIFY(a.leidos());
    }

    void usaOtroPerfil()
    {
        Armada a;
        QVERIFY(a.leidos());
        auto *perfiles = a.paginaMouse->findChild<Segmentos *>(QStringLiteral("perfiles"));
        auto *usar = a.paginaMouse->findChild<QPushButton *>(QStringLiteral("usar"));
        QVERIFY(!usar->isVisibleTo(a.paginaMouse));
        perfiles->boton(2)->click();
        QVERIFY(usar->isVisibleTo(a.paginaMouse));
        QVERIFY(!a.paginaMouse->hayCambios());          // mirar otro perfil no cambia nada
        usar->click();
        QTRY_VERIFY(!usar->isVisibleTo(a.paginaMouse));
        QCOMPARE(int(quint8(a.mouse->memoria.at(0x2c))), 2);
    }

    void siSeDesenchufaNoPierdeLosCambios()
    {
        Armada a;
        QVERIFY(a.leidos());
        auto *efecto = a.paginaMouse->findChild<QComboBox *>(QStringLiteral("efecto"));
        const int otro = efecto->currentIndex() == 0 ? 1 : 0;
        efecto->setCurrentIndex(otro);
        emit efecto->activated(otro);
        a.mouse->fallarEn = int(a.mouse->recibidas.size()) + 5;
        Armada::aplicar(a.paginaMouse)->click();
        QTRY_VERIFY(Armada::aplicar(a.paginaMouse)->isEnabled());
        QVERIFY(a.paginaMouse->hayCambios());
        a.mouse->fallarEn = -1;
        Armada::aplicar(a.paginaMouse)->click();
        QTRY_VERIFY(!a.paginaMouse->hayCambios());
    }

    void pintaElTeclado()
    {
        Armada a;
        a.ventana.irA(1);
        QVERIFY(a.leidos());
        const QByteArray antes = a.teclado->colores;
        auto *dibujo = a.paginaTeclado->findChild<TecladoDibujado *>();
        auto *vista = a.paginaTeclado->findChild<QPushButton *>(QStringLiteral("vista"));
        vista->click();
        QTRY_VERIFY(!a.teclado->mostrados.isEmpty());
        // La barra espaciadora: abajo, al medio
        QTest::mouseClick(dibujo, Qt::LeftButton, {}, QPoint(dibujo->width() / 2 - 20, dibujo->height() / 2 + int(1.9 * qMin(dibujo->width() / 15.0, dibujo->height() / 5.0))));
        QVERIFY(a.paginaTeclado->hayCambios());
        QTRY_VERIFY(a.teclado->mostrados != antes);
        QCOMPARE(a.teclado->escrituras, 0);             // la vista previa no graba
        Armada::aplicar(a.paginaTeclado)->click();
        QTRY_VERIFY(!a.paginaTeclado->hayCambios());
        QVERIFY(a.teclado->mostrados.isEmpty());        // y se corta al aplicar
        QCOMPARE(a.teclado->escrituras, 1);             // un solo paquete de colores
        QVERIFY(a.teclado->colores != antes);
    }

    void manejaLosAuriculares()
    {
        Armada a;
        a.ventana.irA(2);
        auto *pagina = a.ventana.findChild<PaginaAuriculares *>();
        auto *volumen = pagina->findChild<Deslizador *>(QStringLiteral("microfonoVolumen"));
        auto *probar = pagina->findChild<QPushButton *>(QStringLiteral("probar"));
        auto *escucharse = pagina->findChild<QCheckBox *>(QStringLiteral("escucharse"));
        QCOMPARE(volumen->valor(), 100);
        volumen->findChild<QSlider *>()->setValue(120);
        QCOMPARE(a.audio->estado().microfono.volumen, 120);
        a.audio->ponerVolumen(Audio::Microfono, 90);    // recién se movió: no salta por una respuesta atrasada
        QCOMPARE(volumen->valor(), 120);
        QTest::qWait(650);
        a.audio->actualizar();
        QCOMPARE(volumen->valor(), 90);
        pagina->findChild<QPushButton *>(QStringLiteral("salidaSilencio"))->click();
        QVERIFY(a.audio->estado().salida.silencio);
        QVERIFY(!pagina->findChild<QPushButton *>(QStringLiteral("salidaPrincipal"))->isVisibleTo(pagina));

        QSignalSpy niveles(a.audio, &Audio::nivel);
        probar->click();
        QTRY_VERIFY(niveles.size() > 3);
        escucharse->click();
        QVERIFY(escucharse->isChecked());
        a.ventana.irA(0);                               // al salir de la página se cierra la prueba, pero no el retorno
        QVERIFY(!probar->isChecked());
        QVERIFY(escucharse->isChecked());
        a.audio->conectar(auriculares::Modo::Desconectados);
        QVERIFY(!escucharse->isChecked());
        a.audio->conectar(auriculares::Modo::Cable);
        QCOMPARE(volumen->valor(), 100);
    }

    void elDialogoDevuelveLaMismaAccion()
    {
        using namespace m908;
        QList<Accion> acciones{ACCION_NADA, accionTecla(0x04, 0), accionTecla(0x04, 0x05), accionDisparo(quint8(Disparo::Izquierdo), 3, 10),
                               accionDisparo(0x04, 5, 0), accionFrancotirador(400), accionMacro(3, RepetirMacro::MientrasSeAprieta, 1),
                               accionMacro(15, RepetirMacro::Veces, 7)};
        for (const AccionSimple &a : accionesSimples())
            acciones << a.bytes;
        for (const Accion &a : std::as_const(acciones)) {
            DialogoAccion d(QStringLiteral("Prueba"), a);
            QVERIFY2(d.accion() == a, qPrintable(describir(a)));
            // Ir y volver de página recalcula la acción con los controles
            auto *tipos = d.findChild<QListWidget *>();
            const int fila = tipos->currentRow();
            tipos->setCurrentRow(fila == 0 ? 7 : 0);
            tipos->setCurrentRow(fila);
            QVERIFY2(d.accion() == a, qPrintable(describir(a) + QStringLiteral(" → ") + describir(d.accion())));
        }
    }

    void elDialogoCompxDevuelveLaMismaAccion()
    {
        using namespace compx;
        QList<Accion> acciones{Accion{}, accionTecla(0x04), accionTecla(0x04, 0x05), accionTecla(0xe0)};
        for (const AccionConNombre &a : accionesSimples())
            acciones << a.accion;
        for (const Accion &a : std::as_const(acciones)) {
            DialogoAccionCompx d(QStringLiteral("Prueba"), a);
            QVERIFY2(d.accion() == a, qPrintable(describir(a)));
            auto *tipos = d.findChild<QListWidget *>();
            const int fila = tipos->currentRow();
            tipos->setCurrentRow(fila == 0 ? 4 : 0);
            tipos->setCurrentRow(fila);
            QVERIFY2(d.accion() == a, qPrintable(describir(a) + QStringLiteral(" → ") + describir(d.accion())));
        }
    }

    void capturaTeclas()
    {
        CapturaTecla c;
        QSignalSpy combinaciones(&c, &CapturaTecla::combinacion);
        const auto tecla = [&c](QEvent::Type tipo, quint32 evdev) {
            QKeyEvent e(tipo, 0, Qt::NoModifier, evdev + 8, 0, 0);
            QCoreApplication::sendEvent(&c, &e);
        };
        tecla(QEvent::KeyPress, 29);        // Ctrl izquierdo
        tecla(QEvent::KeyPress, 30);        // A
        tecla(QEvent::KeyRelease, 30);
        tecla(QEvent::KeyRelease, 29);
        QCOMPARE(combinaciones.size(), 1);
        QCOMPARE(combinaciones.at(0).at(0).value<quint8>(), quint8(0x04));
        QCOMPARE(combinaciones.at(0).at(1).value<quint8>(), quint8(0x01));
        tecla(QEvent::KeyPress, 42);        // Mayús sola
        tecla(QEvent::KeyRelease, 42);
        QCOMPARE(combinaciones.size(), 2);
        QCOMPARE(combinaciones.at(1).at(0).value<quint8>(), quint8(0xe1));
        QCOMPARE(combinaciones.at(1).at(1).value<quint8>(), quint8(0));
    }
};

QTEST_MAIN(TstVentana)
#include "tst_ventana.moc"
