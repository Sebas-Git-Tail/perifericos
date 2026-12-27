#include "paginamousecompx.h"

#include "Piezas.h"
#include "dialogoaccioncompx.h"
#include "piezas.h"
#include "respaldo.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

using namespace compx;

namespace {
constexpr int BATERIA_MS = 60000;
constexpr int BATERIA_BAJA = 20;
}

PaginaMouseCompx::PaginaMouseCompx(ServicioMouseCompx *servicio, QWidget *parent)
    : PaginaDispositivo(QStringLiteral("Redragon M808-KS Storm Pro"), QStringLiteral("mouse"), QStringLiteral("mouse"), servicio, parent),
      servicio_(servicio)
{
    ponerEnchufe(QStringLiteral("el receptor del mouse"));
    auto *pestanias = new QTabWidget;
    pestanias->addTab(pestaniaLuces(), QStringLiteral("Luces"));
    pestanias->addTab(pestaniaDpi(), QStringLiteral("DPI y respuesta"));
    pestanias->addTab(pestaniaBotones(), QStringLiteral("Botones"));
    ponerContenido(pestanias);

    menu()->addAction(QStringLiteral("Poner la de fábrica"), this, [this] {
        usar(Config::deFabrica());
        tema::avisar(this, QStringLiteral("Esta es la configuración de fábrica. Tocá Aplicar para mandarla."), tema::Estado::Neutro);
    });

    connect(servicio_, &ServicioMouseCompx::leido, this, [this](const Config &c) {
        leida_ = c;
        aMedias_ = false;
        usar(c);
        leido();
        servicio_->pedirBateria();
    });
    connect(servicio_, &ServicioMouseCompx::escrito, this, [this](const Config &c) {
        leida_ = c;
        aMedias_ = false;
        cambio();
        tema::avisar(this, QStringLiteral("Listo: el mouse guardó los cambios."), tema::Estado::Ok);
    });
    connect(servicio_, &ServicioMouseCompx::escrituraCortada, this, [this] { aMedias_ = true; });
    connect(servicio_, &ServicioMouseCompx::bateria, this, [this](const Bateria &b) {
        mostrarDato(QStringLiteral("Batería %1 %%2").arg(b.porciento).arg(b.cargando ? QStringLiteral(", cargando") : QString()),
                    !b.cargando && b.porciento <= BATERIA_BAJA);
    });
    connect(servicio_, &Servicio::conexionCambiada, this, [this](Conexion c) {
        if (c != Conexion::Conectado)
            mostrarDato({});
    });
    auto *reloj = new QTimer(this);
    connect(reloj, &QTimer::timeout, this, [this] {
        if (servicio_->conexion() == Conexion::Conectado)
            servicio_->pedirBateria();
    });
    reloj->start(BATERIA_MS);
    mostrar();
    iniciar();
}

QWidget *PaginaMouseCompx::pestaniaLuces()
{
    efecto_ = new QComboBox;
    efecto_->setObjectName(QStringLiteral("efecto"));
    for (const Efecto &e : efectos())
        efecto_->addItem(QString::fromUtf8(e.nombre));
    color_ = new BotonColor;
    brillo_ = new Deslizador(1, 100, [](int v) { return QStringLiteral("%1 %").arg(v); });
    velocidad_ = new Deslizador(1, VELOCIDADES, [](int v) { return QStringLiteral("%1 de %2").arg(v).arg(VELOCIDADES); });
    luzDpi_ = new QCheckBox(QStringLiteral("Mostrar el nivel de DPI con su color"));
    luzDpi_->setObjectName(QStringLiteral("luzDpi"));

    connect(efecto_, &QComboBox::activated, this, [this](int i) {
        if (i >= efectos().size())
            return;                 // el que no se conoce: queda como estaba
        config_.ponerEfecto(efectos().at(i).codigo);
        config_.ponerVelocidadCruda(efectos().at(i).velocidad);
        mostrar();
        cambio();
    });
    connect(color_, &BotonColor::elegido, this, [this](const QColor &c) { config_.ponerColor(c); cambio(); });
    connect(brillo_, &Deslizador::movido, this, [this](int v) { config_.ponerBrillo(v); cambio(); });
    connect(velocidad_, &Deslizador::movido, this, [this](int v) { config_.ponerVelocidad(v); cambio(); });
    connect(luzDpi_, &QCheckBox::toggled, this, [this](bool si) {
        config_.ponerLuzDpi(!si ? 0 : leida_.luzDpi() ? leida_.luzDpi() : 1);       // prendida hay más de un modo
        cambio();
    });

    auto *f = formulario();
    f->addRow(QStringLiteral("Efecto"), efecto_);
    f->addRow(QStringLiteral("Color"), color_);
    f->addRow(QStringLiteral("Brillo"), brillo_);
    f->addRow(QStringLiteral("Velocidad"), velocidad_);
    auto *indicador = new QVBoxLayout;
    indicador->addWidget(luzDpi_);
    return columna({tarjeta(QStringLiteral("Luces"), f), tarjeta(QStringLiteral("Indicador"), indicador)});
}

QWidget *PaginaMouseCompx::pestaniaDpi()
{
    auto *grilla = new QGridLayout;
    grilla->setHorizontalSpacing(16);
    grilla->setVerticalSpacing(10);
    grilla->setColumnStretch(2, 1);
    for (int j = 0; j < NIVELES; ++j) {
        auto *color = new BotonColor;
        auto *dpi = new Deslizador(0, int(valoresDpi().size()) - 1, [](int i) { return QStringLiteral("%1 DPI").arg(valoresDpi().at(i)); });
        colorNivel_[size_t(j)] = color;
        dpi_[size_t(j)] = dpi;
        grilla->addWidget(new QLabel(QStringLiteral("Nivel %1").arg(j + 1)), j, 0);
        grilla->addWidget(color, j, 1);
        grilla->addWidget(dpi, j, 2);
        connect(color, &BotonColor::elegido, this, [this, j](const QColor &c) { config_.ponerColorNivel(j, c); cambio(); });
        connect(dpi, &Deslizador::movido, this, [this, j](int i) { config_.ponerDpi(j, valoresDpi().at(i)); cambio(); });
    }
    QStringList hz;
    for (int v : RESPUESTAS_HZ)
        hz << QStringLiteral("%1 Hz").arg(v);
    respuesta_ = new Segmentos(hz);
    respuesta_->setObjectName(QStringLiteral("respuesta"));
    connect(respuesta_, &Segmentos::elegido, this, [this](int i) { config_.ponerHz(RESPUESTAS_HZ[size_t(i)]); cambio(); });
    auto *f = formulario();
    f->addRow(QStringLiteral("Frecuencia de respuesta"), respuesta_);
    f->addRow(etiquetaGris(QStringLiteral("Con menos frecuencia, la batería dura más.")));
    return columna({tarjeta(QStringLiteral("Niveles de DPI"), grilla), tarjeta(QStringLiteral("Respuesta"), f)});
}

QWidget *PaginaMouseCompx::pestaniaBotones()
{
    constexpr int COLUMNAS = 4;
    auto *grilla = new QGridLayout;
    grilla->setSpacing(8);
    for (int c = 0; c < COLUMNAS; ++c)
        grilla->setColumnStretch(c, 1);
    for (const BotonFisico &fisico : botonesFisicos()) {
        const QString nombre = QString::fromUtf8(fisico.nombre);
        auto *b = new BotonAccion(nombre);
        b->setObjectName(QStringLiteral("boton%1").arg(fisico.registro));
        grilla->addWidget(b, int(botones_.size()) / COLUMNAS, int(botones_.size()) % COLUMNAS);
        botones_ << b;
        connect(b, &QPushButton::clicked, this, [this, nombre, registro = fisico.registro] {
            DialogoAccionCompx dialogo(nombre, config_.accion(registro), this);
            if (dialogo.exec() != QDialog::Accepted)
                return;
            config_.ponerAccion(registro, dialogo.accion());
            mostrar();
            cambio();
        });
    }
    auto *capa = new QVBoxLayout;
    capa->setSpacing(12);
    capa->addLayout(grilla);
    capa->addWidget(etiquetaGris(QStringLiteral("Los nombres de los botones son por lo que hacen de fábrica. "
                                                "Las macros de este mouse todavía no se pueden armar desde acá.")));
    return columna({tarjeta(QStringLiteral("Botones"), capa)});
}

void PaginaMouseCompx::usar(const Config &c)
{
    config_ = c;
    mostrar();
    cambio();
}

void PaginaMouseCompx::mostrar()
{
    int indice = -1;
    for (int i = 0; i < efectos().size(); ++i)
        if (efectos().at(i).codigo == config_.efecto())
            indice = i;
    while (efecto_->count() > efectos().size())
        efecto_->removeItem(efecto_->count() - 1);
    const bool conocido = indice >= 0;
    if (!conocido) {
        efecto_->addItem(QStringLiteral("Otro (%1)").arg(config_.efecto(), 2, 16, QLatin1Char('0')));
        indice = efecto_->count() - 1;
    }
    efecto_->setCurrentIndex(indice);
    color_->ponerColor(config_.color());
    color_->setEnabled(!conocido || efectos().at(indice).usaColor);
    brillo_->ponerValor(config_.brillo());
    brillo_->setEnabled(!conocido || efectos().at(indice).codigo != 0x04);
    velocidad_->ponerValor(config_.velocidad());
    velocidad_->setEnabled(!conocido || efectos().at(indice).usaVelocidad);
    {
        const QSignalBlocker b(luzDpi_);
        luzDpi_->setChecked(config_.luzDpi() != 0);
    }
    for (int j = 0; j < NIVELES; ++j) {
        colorNivel_[size_t(j)]->ponerColor(config_.colorNivel(j));
        dpi_[size_t(j)]->ponerValor(qBound(0, (config_.dpi(j) + 50) / 100 - 1, int(valoresDpi().size()) - 1));
    }
    respuesta_->ponerIndice(int(std::find(RESPUESTAS_HZ.begin(), RESPUESTAS_HZ.end(), config_.hz()) - RESPUESTAS_HZ.begin()));
    for (int i = 0; i < botones_.size(); ++i)
        botones_.at(i)->ponerAccion(describir(config_.accion(botonesFisicos().at(i).registro)));
}

void PaginaMouseCompx::cambio()
{
    avisarProblema(config_.problemas().join(QLatin1Char(' ')));
    actualizarBarra();
}

void PaginaMouseCompx::aplicar()
{
    if (asegurarCopia(QStringLiteral("mouse-m808-ks"), respaldo::aJson(leida_)))
        servicio_->escribir(config_);
}

void PaginaMouseCompx::descartar()
{
    if (aMedias_)
        pedirLectura();
    else
        usar(leida_);
}

QByteArray PaginaMouseCompx::exportar() const { return respaldo::aJson(config_); }

bool PaginaMouseCompx::importar(const QByteArray &json, QString *error)
{
    Config c;
    if (!respaldo::desdeJson(json, c, error))
        return false;
    usar(c);
    return true;
}
