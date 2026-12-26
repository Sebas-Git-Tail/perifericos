#include "paginamouse.h"

#include "Piezas.h"
#include "dialogoaccion.h"
#include "editormacros.h"
#include "piezas.h"
#include "respaldo.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QVBoxLayout>

using namespace m908;

namespace {

QString claveRueda(int perfil) { return QStringLiteral("mouse/rueda%1").arg(perfil + 1); }

QFrame *tarjeta(const QString &titulo, QLayout *contenido)
{
    auto *marco = new QFrame;
    marco->setProperty("tarjeta", true);
    auto *capa = new QVBoxLayout(marco);
    capa->setContentsMargins(16, 14, 16, 16);
    capa->setSpacing(12);
    auto *etiqueta = new QLabel(titulo);
    QFont f = etiqueta->font();
    f.setWeight(QFont::DemiBold);
    etiqueta->setFont(f);
    capa->addWidget(etiqueta);
    capa->addLayout(contenido);
    return marco;
}

QWidget *pagina(std::initializer_list<QWidget *> partes)
{
    auto *p = new QWidget;
    auto *capa = new QVBoxLayout(p);
    capa->setContentsMargins(14, 14, 14, 14);
    capa->setSpacing(12);
    for (QWidget *w : partes)
        capa->addWidget(w);
    capa->addStretch();
    return p;
}

QFormLayout *formulario()
{
    auto *f = new QFormLayout;
    f->setVerticalSpacing(12);
    f->setHorizontalSpacing(18);
    f->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return f;
}

} // namespace

PaginaMouse::PaginaMouse(ServicioMouse *servicio, QWidget *parent)
    : PaginaDispositivo(QStringLiteral("Redragon M908"), QStringLiteral("mouse"), QStringLiteral("mouse"), servicio, parent),
      servicio_(servicio), leida_(Config::deFabrica()), config_(leida_)
{
    QStringList numeros;
    for (int i = 1; i <= PERFILES; ++i)
        numeros << QString::number(i);
    perfiles_ = new Segmentos(numeros);
    perfiles_->setObjectName(QStringLiteral("perfiles"));
    usar_ = new QPushButton(QStringLiteral("Usar este perfil"));
    usar_->setObjectName(QStringLiteral("usar"));
    enUso_ = new QLabel(QStringLiteral("En uso"));
    tema::marcarChip(enUso_, tema::Estado::Acento);
    auto *fila = new QHBoxLayout;
    fila->addWidget(new QLabel(QStringLiteral("Perfil")));
    fila->addSpacing(6);
    fila->addWidget(perfiles_);
    fila->addSpacing(6);
    fila->addWidget(enUso_);
    fila->addWidget(usar_);
    fila->addStretch();

    macros_ = new EditorMacros;
    pestanias_ = new QTabWidget;
    pestanias_->setObjectName(QStringLiteral("pestanias"));
    pestanias_->addTab(pestaniaLuces(), QStringLiteral("Luces"));
    pestanias_->addTab(pestaniaDpi(), QStringLiteral("DPI y respuesta"));
    pestanias_->addTab(pestaniaBotones(), QStringLiteral("Botones"));
    pestanias_->addTab(macros_, QStringLiteral("Macros"));

    auto *contenido = new QWidget;
    auto *capa = new QVBoxLayout(contenido);
    capa->setContentsMargins(0, 0, 0, 0);
    capa->setSpacing(12);
    capa->addLayout(fila);
    capa->addWidget(pestanias_, 1);
    ponerContenido(contenido);

    menu()->addAction(QStringLiteral("Poner la de fábrica"), this, [this] {
        config_ = Config::deFabrica();
        mostrarPerfil();
        macros_->mostrar(config_.macros);
        cambio();
        tema::avisar(this, QStringLiteral("Esta es la configuración de fábrica. Tocá Aplicar para mandarla."), tema::Estado::Neutro);
    });

    connect(perfiles_, &Segmentos::elegido, this, [this](int i) {
        perfil_ = i;
        mostrarPerfil();
    });
    connect(pestanias_, &QTabWidget::currentChanged, this, [this](int i) {
        perfiles_->setEnabled(pestanias_->widget(i) != macros_);        // las macros son de los 5 perfiles
    });
    connect(usar_, &QPushButton::clicked, this, [this] { servicio_->usarPerfil(perfil_); });
    connect(macros_, &EditorMacros::cambiada, this, [this](int i, const QByteArray &bytes) {
        config_.macros[size_t(i)] = bytes;
        cambio();
    });
    connect(servicio_, &ServicioMouse::leido, this, [this](const Config &c) {
        leida_ = config_ = c;
        perfil_ = c.perfilActivo;
        mostrarPerfil();
        macros_->mostrar(config_.macros);
        cambio();
        leido();
    });
    connect(servicio_, &ServicioMouse::escrito, this, [this](const Config &c) {
        leida_ = c;
        QSettings ajustes;
        for (int i = 0; i < PERFILES; ++i)
            ajustes.setValue(claveRueda(i), c.perfiles[size_t(i)].rueda);
        cambio();
        tema::avisar(this, QStringLiteral("Listo: el mouse guardó los cambios."), tema::Estado::Ok);
    });
    connect(servicio_, &ServicioMouse::perfilEnUso, this, [this](int i) {
        leida_.perfilActivo = config_.perfilActivo = i;
        mostrarPerfil();
        cambio();
    });
    mostrarPerfil();
    iniciar();
}

QWidget *PaginaMouse::pestaniaLuces()
{
    efecto_ = new QComboBox;
    efecto_->setObjectName(QStringLiteral("efecto"));
    for (const Efecto &e : efectos())
        efecto_->addItem(QString::fromUtf8(e.nombre));
    color_ = new BotonColor;
    color_->setObjectName(QStringLiteral("color"));
    brillo_ = new Deslizador(1, 3, [](int v) { return QStringLiteral("%1 de 3").arg(v); });
    velocidad_ = new Deslizador(1, 8, [](int v) { return QStringLiteral("%1 de 8").arg(v); });

    connect(efecto_, &QComboBox::activated, this, [this](int i) {
        if (i >= efectos().size())
            return;                 // el que no se conoce: queda como estaba
        perfil().modoLuz = efectos().at(i).modo;
        perfil().varianteLuz = efectos().at(i).variante;
        mostrarPerfil();
        cambio();
    });
    connect(color_, &BotonColor::elegido, this, [this](const QColor &c) { perfil().color = c; cambio(); });
    connect(brillo_, &Deslizador::movido, this, [this](int v) { perfil().brillo = v; cambio(); });
    connect(velocidad_, &Deslizador::movido, this, [this](int v) { perfil().velocidadLuz = v; cambio(); });

    auto *f = formulario();
    f->addRow(QStringLiteral("Efecto"), efecto_);
    f->addRow(QStringLiteral("Color"), color_);
    f->addRow(QStringLiteral("Brillo"), brillo_);
    f->addRow(QStringLiteral("Velocidad"), velocidad_);
    return pagina({tarjeta(QStringLiteral("Luces del perfil"), f)});
}

QWidget *PaginaMouse::pestaniaDpi()
{
    auto *grilla = new QGridLayout;
    grilla->setHorizontalSpacing(16);
    grilla->setVerticalSpacing(10);
    grilla->setColumnStretch(1, 1);
    for (int j = 0; j < NIVELES; ++j) {
        auto *activo = new QCheckBox(QStringLiteral("Nivel %1").arg(j + 1));
        auto *dpi = new Deslizador(0, int(valoresDpi().size()) - 1, [](int i) { return QStringLiteral("%1 DPI").arg(valoresDpi().at(i)); });
        nivelActivo_[size_t(j)] = activo;
        nivelDpi_[size_t(j)] = dpi;
        grilla->addWidget(activo, j, 0);
        grilla->addWidget(dpi, j, 1);
        connect(activo, &QCheckBox::toggled, this, [this, j](bool si) {
            perfil().dpi[size_t(j)].activo = si;
            nivelDpi_[size_t(j)]->setEnabled(si);
            // El nivel en uso tiene que ser uno prendido
            Perfil &p = perfil();
            if (!p.dpi[size_t(p.nivelActual)].activo)
                for (int k = 0; k < NIVELES; ++k)
                    if (p.dpi[size_t(k)].activo) {
                        p.nivelActual = k;
                        break;
                    }
            cambio();
        });
        connect(dpi, &Deslizador::movido, this, [this, j](int i) {
            perfil().dpi[size_t(j)].ponerDpi(valoresDpi().at(i));
            cambio();
        });
    }

    QStringList hz;
    for (int v : RESPUESTAS_HZ)
        hz << QStringLiteral("%1 Hz").arg(v);
    respuesta_ = new Segmentos(hz);
    connect(respuesta_, &Segmentos::elegido, this, [this](int i) { perfil().ponerHz(RESPUESTAS_HZ[size_t(i)]); cambio(); });
    rueda_ = new Deslizador(1, 63, [](int v) { return QString::number(v); });
    connect(rueda_, &Deslizador::movido, this, [this](int v) { perfil().rueda = v; cambio(); });
    auto *f = formulario();
    f->addRow(QStringLiteral("Frecuencia de respuesta"), respuesta_);
    f->addRow(QStringLiteral("Velocidad de la rueda"), rueda_);
    f->addRow(etiquetaGris(QStringLiteral("El mouse no deja leer la velocidad de la rueda: se muestra la última que se aplicó desde acá. "
                                          "Al aplicar cualquier cambio se manda también este valor.")));
    return pagina({tarjeta(QStringLiteral("Niveles de DPI"), grilla), tarjeta(QStringLiteral("Respuesta y rueda"), f)});
}

QWidget *PaginaMouse::pestaniaBotones()
{
    auto *principales = new QGridLayout, *laterales = new QGridLayout;
    for (QGridLayout *g : {principales, laterales}) {
        g->setSpacing(8);
        for (int c = 0; c < 4; ++c)
            g->setColumnStretch(c, 1);
    }
    for (int i = 0; i < BOTONES; ++i) {
        auto *b = new BotonAccion(nombreBotonFisico(i));
        b->setObjectName(QStringLiteral("boton%1").arg(i));
        botones_[size_t(i)] = b;
        if (i >= 6 && i < 18) {
            laterales->addWidget(b, (i - 6) / 4, (i - 6) % 4);
        } else {
            const int lugar = i < 6 ? i : i - 12;
            principales->addWidget(b, lugar / 4, lugar % 4);
        }
        connect(b, &QPushButton::clicked, this, [this, i] {
            DialogoAccion dialogo(nombreBotonFisico(i), perfil().botones[size_t(i)], this);
            if (dialogo.exec() != QDialog::Accepted)
                return;
            perfil().botones[size_t(i)] = dialogo.accion();
            mostrarPerfil();
            cambio();
        });
    }
    return pagina({tarjeta(QStringLiteral("Arriba"), principales), tarjeta(QStringLiteral("Costado"), laterales)});
}

void PaginaMouse::mostrarPerfil()
{
    const Perfil &p = perfil();
    perfiles_->ponerIndice(perfil_);
    const bool enUso = perfil_ == leida_.perfilActivo;
    enUso_->setVisible(enUso);
    usar_->setVisible(!enUso);

    int indice = -1;
    for (int i = 0; i < efectos().size(); ++i)
        if (efectos().at(i).modo == p.modoLuz && efectos().at(i).variante == p.varianteLuz)
            indice = i;
    while (efecto_->count() > efectos().size())
        efecto_->removeItem(efecto_->count() - 1);
    if (indice < 0) {
        efecto_->addItem(QStringLiteral("Otro (%1 %2)").arg(p.modoLuz, 2, 16, QLatin1Char('0')).arg(p.varianteLuz, 2, 16, QLatin1Char('0')));
        indice = efecto_->count() - 1;
    }
    efecto_->setCurrentIndex(indice);
    const bool conocido = indice < efectos().size();
    color_->ponerColor(p.color);
    color_->setEnabled(!conocido || efectos().at(indice).usaColor);
    brillo_->ponerValor(p.brillo);
    brillo_->setEnabled(p.modoLuz != 0);
    velocidad_->ponerValor(p.velocidadLuz);
    velocidad_->setEnabled(!conocido || efectos().at(indice).usaVelocidad);

    for (int j = 0; j < NIVELES; ++j) {
        const NivelDpi &n = p.dpi[size_t(j)];
        const QSignalBlocker b(nivelActivo_[size_t(j)]);
        nivelActivo_[size_t(j)]->setChecked(n.activo);
        nivelDpi_[size_t(j)]->ponerValor(qMax(0, int(valoresDpi().indexOf(n.dpi()))));
        nivelDpi_[size_t(j)]->setEnabled(n.activo);
    }
    respuesta_->ponerIndice(int(std::find(RESPUESTAS_HZ.begin(), RESPUESTAS_HZ.end(), p.hz()) - RESPUESTAS_HZ.begin()));
    rueda_->ponerValor(p.rueda);
    for (int i = 0; i < BOTONES; ++i)
        botones_[size_t(i)]->ponerAccion(describir(p.botones[size_t(i)]));
}

void PaginaMouse::cambio()
{
    avisarProblema(config_.problemas().join(QLatin1Char(' ')));
    actualizarBarra();
}

void PaginaMouse::ponerRuedas(Config &c) const
{
    const QSettings ajustes;
    for (int i = 0; i < PERFILES; ++i)
        c.perfiles[size_t(i)].rueda = qBound(1, ajustes.value(claveRueda(i), 1).toInt(), 63);
}

void PaginaMouse::pedirLectura()
{
    Config base = Config::deFabrica();
    ponerRuedas(base);
    servicio_->leer(base);
}

void PaginaMouse::aplicar()
{
    if (!asegurarCopia(QStringLiteral("mouse"), respaldo::aJson(leida_)))
        return;
    QList<int> macros;
    for (int i = 0; i < MACROS; ++i)
        if (config_.macros[size_t(i)] != leida_.macros[size_t(i)])
            macros << i;
    servicio_->escribir(config_, macros);
}

void PaginaMouse::descartar()
{
    config_ = leida_;
    mostrarPerfil();
    macros_->mostrar(config_.macros);
    cambio();
}

QByteArray PaginaMouse::exportar() const { return respaldo::aJson(config_); }

bool PaginaMouse::importar(const QByteArray &json, QString *error)
{
    if (!respaldo::desdeJson(json, config_, error))
        return false;
    mostrarPerfil();
    macros_->mostrar(config_.macros);
    cambio();
    return true;
}
