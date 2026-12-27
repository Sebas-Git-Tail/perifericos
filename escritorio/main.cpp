// Periféricos: configurar los mouses Redragon M908 y M808-KS, las luces de los teclados Evision y los auriculares H510-PRO.
#include "Piezas.h"
#include "Tema.h"
#include "audio.h"
#include "piezas.h"
#include "respaldo.h"
#include "simulado.h"
#include "ventanaprincipal.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

#include <cstdio>

namespace {

Origen m908Real() { return Origen::real(m908::VENDEDOR, {m908::PRODUCTO}, m908::PAGINA); }
// Por cable primero: con el cable puesto, el receptor sigue enchufado pero el mouse no contesta por ahí
Origen compxReal() { return Origen::real(compx::VENDEDOR, {compx::CABLE, compx::RECEPTOR}, compx::PAGINA); }
Origen tecladoReal() { return Origen::real(evision::VENDEDOR, {evision::PRODUCTO}, evision::PAGINA); }

int leerMouseCompx()
{
    QString error;
    const auto canal = compxReal().abrir(&error);
    if (canal) {
        compx::Mouse mouse(*canal);
        compx::Config config;
        if (mouse.leer(config)) {
            std::fputs(respaldo::aJson(config).constData(), stdout);
            return 0;
        }
        error = mouse.error();
    }
    std::fprintf(stderr, "Mouse: %s\n", qPrintable(error));
    return 1;
}

int leerMouse()
{
    if (m908Real().conexion() == Conexion::NoConectado && compxReal().conexion() != Conexion::NoConectado)
        return leerMouseCompx();
    QString error;
    const auto canal = m908Real().abrir(&error);
    m908::Config config = m908::Config::deFabrica();
    if (canal) {
        m908::Mouse mouse(*canal);
        if (mouse.leer(config)) {
            std::fputs(respaldo::aJson(config).constData(), stdout);
            return 0;
        }
        error = mouse.error();
    }
    std::fprintf(stderr, "Mouse: %s\n", qPrintable(error));
    return 1;
}

int leerTeclado()
{
    QString error;
    const auto canal = tecladoReal().abrir(&error);
    if (canal) {
        evision::Teclado teclado(*canal);
        evision::Estado estado;
        if (teclado.leer(estado)) {
            std::fputs(respaldo::aJson(estado).constData(), stdout);
            return 0;
        }
        error = teclado.error();
    }
    std::fprintf(stderr, "Teclado: %s\n", qPrintable(error));
    return 1;
}

} // namespace

int main(int argc, char *argv[])
{
    // Las opciones de lectura no abren la ventana: sirven también sin escritorio
    for (int i = 1; i < argc; ++i) {
        if (qstrcmp(argv[i], "--leer-mouse") == 0)
            return leerMouse();
        if (qstrcmp(argv[i], "--leer-teclado") == 0)
            return leerTeclado();
    }

    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("perifericos"));
    QApplication::setApplicationName(QStringLiteral("perifericos"));
    QApplication::setApplicationDisplayName(QStringLiteral("Periféricos"));
    QApplication::setApplicationVersion(QStringLiteral(PERIFERICOS_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("perifericos"));
    QLocale::setDefault(QLocale(QLocale::Spanish, QLocale::Argentina));
    QTranslator qtbase;     // botones estándar en español
    if (qtbase.load(QLocale(), QStringLiteral("qtbase"), QStringLiteral("_"), QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&qtbase);

    QCommandLineParser opciones;
    opciones.setApplicationDescription(QStringLiteral("Configurar los mouses Redragon M908 y M808-KS, las luces de los teclados Evision y los auriculares H510-PRO."));
    opciones.addHelpOption();
    opciones.addVersionOption();
    const QCommandLineOption simular(QStringLiteral("simular"), QStringLiteral("Usar mouses, teclado y auriculares de mentira."));
    opciones.addOption(simular);
    opciones.addOption({QStringLiteral("leer-mouse"), QStringLiteral("Mostrar la configuración del mouse en JSON y salir.")});
    opciones.addOption({QStringLiteral("leer-teclado"), QStringLiteral("Mostrar la configuración del teclado en JSON y salir.")});
    opciones.process(app);

    tema::aplicar(app, QColor(0x9b, 0x7b, 0xf5));
    estiloPropio();
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("perifericos"), tema::icono(QStringLiteral("mouse"))));

    const bool falsos = opciones.isSet(simular);
    VentanaPrincipal ventana(falsos ? Origen::simulado(std::make_shared<MouseSimulado>()) : m908Real(),
                             falsos ? Origen::simulado(std::make_shared<MouseCompxSimulado>()) : compxReal(),
                             falsos ? Origen::simulado(std::make_shared<TecladoSimulado>()) : tecladoReal(),
                             falsos ? static_cast<Audio *>(new AudioSimulado) : new AudioPactl);
    tema::recordarVentana(&ventana);
    ventana.show();
    return app.exec();
}
