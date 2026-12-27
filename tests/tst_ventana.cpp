// La ventana entera con dispositivos de mentira: leer, cambiar, aplicar y descartar.
#include "audio.h"
#include "dialogoaccion.h"
#include "paginaauriculares.h"
#include "paginamouse.h"
#include "paginateclado.h"
#include "piezas.h"
#include "respaldo.h"
#include "simulado.h"
#include "tecladodibujado.h"
#include "ventanaprincipal.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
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
        std::shared_ptr<TecladoSimulado> teclado = std::make_shared<TecladoSimulado>();
        AudioSimulado *audio = new AudioSimulado;       // se lo queda la ventana
        VentanaPrincipal ventana{Origen::simulado(mouse), Origen::simulado(teclado), audio};
        PaginaMouse *paginaMouse = ventana.findChild<PaginaMouse *>();
        PaginaTeclado *paginaTeclado = ventana.findChild<PaginaTeclado *>();

        Armada() { ventana.show(); }
        static QPushButton *aplicar(QWidget *pagina) { return pagina->findChild<QPushButton *>(QStringLiteral("aplicar")); }
        static QPushButton *descartar(QWidget *pagina) { return pagina->findChild<QPushButton *>(QStringLiteral("descartar")); }
        bool leidos()
        {
            return QTest::qWaitFor([this] { return paginaMouse->findChild<QTabWidget *>()->isVisibleTo(paginaMouse)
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
