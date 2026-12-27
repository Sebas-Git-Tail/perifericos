#include "paginaauriculares.h"

#include "Piezas.h"
#include "piezas.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

using namespace auriculares;

namespace {
constexpr int ESPERA_MS = 600;      // después de mover la barra, no hacerle caso a las respuestas atrasadas
constexpr double BAJO_DB = -30, SATURA_DB = -1;
}

PaginaAuriculares::PaginaAuriculares(Audio *audio, QWidget *parent)
    : QWidget(parent), audio_(audio), chip_(new QLabel), consejo_(etiquetaGris({})), pila_(new QStackedWidget), nivel_(new QProgressBar),
      probar_(new QPushButton(tema::icono(QStringLiteral("reproducir")), QStringLiteral(" Probar el nivel"))),
      grabar_(new QPushButton), escucharse_(new QCheckBox(QStringLiteral("Escucharme mientras hablo")))
{
    audio_->setParent(this);
    auto *nombre = new QLabel(QStringLiteral("Redragon H510-PRO"));
    nombre->setProperty("titulo", true);
    auto *encabezado = new QHBoxLayout;
    encabezado->addWidget(nombre);
    encabezado->addSpacing(8);
    encabezado->addWidget(chip_, 0, Qt::AlignVCenter);
    encabezado->addStretch();

    probar_->setObjectName(QStringLiteral("probar"));
    probar_->setCheckable(true);
    grabar_->setObjectName(QStringLiteral("grabar"));
    grabar_->setIcon(tema::icono(QStringLiteral("punto")));
    escucharse_->setObjectName(QStringLiteral("escucharse"));
    nivel_->setObjectName(QStringLiteral("nivel"));
    nivel_->setRange(0, int(-SILENCIO_DB));
    nivel_->setValue(0);
    nivel_->setTextVisible(false);
    nivel_->setFixedHeight(12);
    nivel_->setStyleSheet(QStringLiteral("QProgressBar { min-height: 10px; }"));

    auto *botones = new QHBoxLayout;
    botones->addWidget(probar_);
    botones->addWidget(grabar_);
    botones->addStretch();
    auto *prueba = new QVBoxLayout;
    prueba->setSpacing(10);
    prueba->addWidget(nivel_);
    prueba->addWidget(consejo_);
    prueba->addLayout(botones);
    prueba->addSpacing(4);
    prueba->addWidget(escucharse_);
    prueba->addWidget(etiquetaGris(QStringLiteral("Llega con un pequeño retraso, que por Bluetooth es mucho mayor. Se corta al cerrar la app.")));

    salida_ = armarControl(Audio::Salida, QStringLiteral("Sonido"), QStringLiteral("Volumen"), 100, nullptr);
    microfono_ = armarControl(Audio::Microfono, QStringLiteral("Micrófono"), QStringLiteral("Ganancia"), 150, prueba);

    auto *contenido = new QWidget;
    auto *capaContenido = new QVBoxLayout(contenido);
    capaContenido->setContentsMargins(0, 0, 0, 0);
    capaContenido->setSpacing(12);
    capaContenido->addWidget(salida_.marco);
    capaContenido->addWidget(microfono_.marco);
    capaContenido->addWidget(etiquetaGris(QStringLiteral("Las luces, el 7.1 y el botón del micrófono se manejan en los auriculares: no le avisan nada a la PC. "
                                                         "Tampoco informan la batería.")));
    capaContenido->addStretch();
    auto *vacio = new tema::EstadoVacio(QStringLiteral("auriculares"), QStringLiteral("No están conectados"),
                                        QStringLiteral("Enchufá el cable o el receptor de 2,4 GHz: aparecen solos."), QStringLiteral("Volver a intentar"));
    connect(vacio, &tema::EstadoVacio::accion, audio_, &Audio::actualizar);
    pila_->addWidget(vacio);
    pila_->addWidget(contenido);

    auto *capa = new QVBoxLayout(this);
    capa->setContentsMargins(0, 0, 0, 0);
    capa->setSpacing(14);
    capa->addLayout(encabezado);
    capa->addWidget(pila_, 1);

    connect(probar_, &QPushButton::toggled, this, [this](bool si) {
        probar_->setText(si ? QStringLiteral(" Terminar la prueba") : QStringLiteral(" Probar el nivel"));
        pico_ = SILENCIO_DB;
        nivel_->setValue(0);
        if (si)
            tema::mostrarEstado(consejo_, QStringLiteral("Hablá como hablás siempre…"));
        audio_->medir(si);
    });
    connect(grabar_, &QPushButton::clicked, audio_, &Audio::grabarYReproducir);
    connect(escucharse_, &QCheckBox::clicked, audio_, &Audio::escucharse);
    connect(audio_, &Audio::escucharseCambiado, escucharse_, &QCheckBox::setChecked);
    connect(audio_, &Audio::nivel, this, &PaginaAuriculares::mostrarNivel);
    connect(audio_, &Audio::cambio, this, &PaginaAuriculares::mostrar);
    connect(audio_, &Audio::fallo, this, [this](const QString &error) {
        probar_->setChecked(false);
        if (isVisible())
            tema::avisar(this, error, tema::Estado::Error);
    });
    const auto textoGrabar = [this](Audio::Grabacion g) {
        grabar_->setEnabled(g == Audio::Grabacion::Nada);
        grabar_->setText(g == Audio::Grabacion::Grabando        ? QStringLiteral(" Grabando: hablá…")
                         : g == Audio::Grabacion::Reproduciendo ? QStringLiteral(" Así te escuchan")
                                                                : QStringLiteral(" Grabarme %1 segundos y escuchar").arg(Audio::SEGUNDOS));
        if (g == Audio::Grabacion::Reproduciendo && !probar_->isChecked())
            nivel_->setValue(0);
    };
    connect(audio_, &Audio::grabacionCambiada, this, textoGrabar);
    textoGrabar(Audio::Grabacion::Nada);
    mostrar();
}

PaginaAuriculares::Control PaginaAuriculares::armarControl(Audio::Destino destino, const QString &titulo, const QString &nombreVolumen, int maximo, QLayout *extra)
{
    Control c;
    const QString objeto = destino == Audio::Salida ? QStringLiteral("salida") : QStringLiteral("microfono");
    c.volumen = new Deslizador(0, maximo, [](int v) { return QStringLiteral("%1 %").arg(v); });
    c.volumen->setObjectName(objeto + QStringLiteral("Volumen"));
    c.silencio = new QPushButton(QStringLiteral("Silenciar"));
    c.silencio->setObjectName(objeto + QStringLiteral("Silencio"));
    c.silencio->setCheckable(true);
    c.principal = new QPushButton(destino == Audio::Salida ? QStringLiteral("Usar para todo el sonido") : QStringLiteral("Usar como micrófono principal"));
    c.principal->setObjectName(objeto + QStringLiteral("Principal"));

    auto *fila = new QHBoxLayout;
    fila->setSpacing(12);
    fila->addWidget(new QLabel(nombreVolumen));
    fila->addWidget(c.volumen, 1);
    fila->addWidget(c.silencio);
    auto *capa = new QVBoxLayout;
    capa->setSpacing(12);
    capa->addLayout(fila);
    capa->addWidget(c.principal, 0, Qt::AlignLeft);
    if (extra)
        capa->addLayout(extra);
    c.marco = tarjeta(titulo, capa);

    connect(c.volumen, &Deslizador::movido, this, [this, destino](int v) {
        (destino == Audio::Salida ? salida_ : microfono_).movido.start();
        audio_->ponerVolumen(destino, v);
    });
    connect(c.silencio, &QPushButton::clicked, this, [this, destino](bool si) { audio_->silenciar(destino, si); });
    connect(c.principal, &QPushButton::clicked, this, [this, destino] { audio_->usarComoPrincipal(destino); });
    return c;
}

void PaginaAuriculares::mostrarCanal(Control &control, const Canal &canal)
{
    control.marco->setEnabled(canal.esta());
    if (!control.movido.isValid() || control.movido.elapsed() > ESPERA_MS)
        control.volumen->ponerValor(canal.volumen);
    control.silencio->setChecked(canal.silencio);
    control.silencio->setText(canal.silencio ? QStringLiteral("Silenciado") : QStringLiteral("Silenciar"));
    control.principal->setVisible(canal.esta() && !canal.principal);
}

void PaginaAuriculares::mostrar()
{
    const Estado &e = audio_->estado();
    const bool estan = e.modo != Modo::Desconectados;
    chip_->setText(e.modo == Modo::Cable       ? QStringLiteral("Por cable")
                   : e.modo == Modo::Receptor  ? QStringLiteral("Por el receptor")
                   : e.modo == Modo::Bluetooth ? QStringLiteral("Por Bluetooth")
                                               : QStringLiteral("Desconectados"));
    tema::marcarChip(chip_, estan ? tema::Estado::Ok : tema::Estado::Neutro);
    pila_->setCurrentIndex(estan ? 1 : 0);
    mostrarCanal(salida_, e.salida);
    mostrarCanal(microfono_, e.microfono);
    if (!e.microfono.esta())
        probar_->setChecked(false);
    if (!probar_->isChecked()) {
        if (estan && !e.microfono.esta())
            tema::mostrarEstado(consejo_, QStringLiteral("En este modo no hay micrófono."));
        else
            tema::mostrarEstado(consejo_, QStringLiteral("La grabación queda solo en la memoria: no se guarda en ningún archivo."));
    }
}

void PaginaAuriculares::mostrarNivel(double db)
{
    nivel_->setValue(int(db - SILENCIO_DB));
    if (!probar_->isChecked())
        return;
    pico_ = qMax(pico_, db);
    if (audio_->estado().microfono.silencio)
        tema::mostrarEstado(consejo_, QStringLiteral("El micrófono está silenciado."), tema::Estado::Aviso);
    else if (pico_ >= SATURA_DB)
        tema::mostrarEstado(consejo_, QStringLiteral("Muy fuerte: se distorsiona. Bajá la ganancia."), tema::Estado::Aviso);
    else if (pico_ >= BAJO_DB)
        tema::mostrarEstado(consejo_, QStringLiteral("Buen nivel."), tema::Estado::Ok);
    else
        tema::mostrarEstado(consejo_, QStringLiteral("Hablá como hablás siempre. Si no pasa de acá, subí la ganancia o fijate el botón del micrófono."));
}

void PaginaAuriculares::hideEvent(QHideEvent *evento)
{
    probar_->setChecked(false);         // no dejar el micrófono abierto por una prueba que no se ve
    QWidget::hideEvent(evento);
}
