#include "paginateclado.h"

#include "Piezas.h"
#include "piezas.h"
#include "respaldo.h"
#include "tecladodibujado.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

using namespace evision;

namespace {
constexpr int MAS_LENTO = 5;            // el teclado guarda la velocidad al revés: 0 es la más rápida
}

PaginaTeclado::PaginaTeclado(ServicioTeclado *servicio, QWidget *parent)
    : PaginaDispositivo(QStringLiteral("Teclado Evision"), QStringLiteral("teclado"), QStringLiteral("teclado"), servicio, parent),
      servicio_(servicio), pincel_(0x00, 0xaa, 0xe4)
{
    efecto_ = new QComboBox;
    efecto_->setObjectName(QStringLiteral("efecto"));
    efecto_->setMaxVisibleItems(20);
    for (const Efecto &e : efectos())
        efecto_->addItem(QString::fromUtf8(e.nombre), int(e.codigo));
    color_ = new BotonColor;
    multicolor_ = new QCheckBox(QStringLiteral("Varios colores"));
    multicolor_->setObjectName(QStringLiteral("multicolor"));
    brillo_ = new Deslizador(0, 4, [](int v) { return v ? QStringLiteral("%1 de 4").arg(v) : QStringLiteral("Apagado"); });
    velocidad_ = new Deslizador(0, MAS_LENTO, [](int v) { return QStringLiteral("%1 de 5").arg(v); });
    direccion_ = new Segmentos({QString(), QString()});
    etiquetaDireccion_ = new QLabel(QStringLiteral("Dirección"));

    auto *filaColor = new QHBoxLayout;
    filaColor->addWidget(color_);
    filaColor->addSpacing(12);
    filaColor->addWidget(multicolor_);
    filaColor->addStretch();
    auto *izquierda = new QFormLayout, *derecha = new QFormLayout;
    for (QFormLayout *f : {izquierda, derecha}) {
        f->setVerticalSpacing(12);
        f->setHorizontalSpacing(18);
        f->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    }
    izquierda->addRow(QStringLiteral("Efecto"), efecto_);
    izquierda->addRow(QStringLiteral("Color"), filaColor);
    izquierda->addRow(etiquetaDireccion_, direccion_);
    derecha->addRow(QStringLiteral("Brillo"), brillo_);
    derecha->addRow(QStringLiteral("Velocidad"), velocidad_);
    auto *opciones = new QFrame;
    opciones->setProperty("tarjeta", true);
    auto *capaOpciones = new QHBoxLayout(opciones);
    capaOpciones->setContentsMargins(16, 16, 16, 16);
    capaOpciones->setSpacing(28);
    capaOpciones->addLayout(izquierda, 1);
    capaOpciones->addLayout(derecha, 1);

    // Pinceles rápidos y uno a elección
    herramientas_ = new QWidget;
    auto *capaHerramientas = new QHBoxLayout(herramientas_);
    capaHerramientas->setContentsMargins(0, 0, 0, 0);
    capaHerramientas->addWidget(new QLabel(QStringLiteral("Pintar con")));
    colorPincel_ = new BotonColor;
    colorPincel_->setObjectName(QStringLiteral("pincel"));
    colorPincel_->ponerColor(pincel_);
    capaHerramientas->addWidget(colorPincel_);
    for (const char *hex : {"#ff0000", "#ff8000", "#ffff00", "#00ff00", "#00ffff", "#0050ff", "#a000ff", "#ff00a0", "#ffffff", "#000000"}) {
        const QColor c(QString::fromLatin1(hex));
        auto *b = new QToolButton;
        b->setFixedSize(24, 24);
        b->setCursor(Qt::PointingHandCursor);
        b->setToolTip(c.value() ? c.name().toUpper() : QStringLiteral("Apagada"));
        b->setStyleSheet(QStringLiteral("QToolButton { background: %1; border: 1px solid rgba(128,128,128,160); border-radius: 6px; }").arg(c.name()));
        connect(b, &QToolButton::clicked, this, [this, c] {
            pincel_ = c;
            colorPincel_->ponerColor(c);
        });
        capaHerramientas->addWidget(b);
    }
    capaHerramientas->addStretch();
    auto *todo = new QPushButton(QStringLiteral("Pintar todo"));
    todo->setObjectName(QStringLiteral("pintarTodo"));
    capaHerramientas->addWidget(todo);
    vista_ = new QPushButton(tema::icono(QStringLiteral("ojo")), QStringLiteral(" Ver en el teclado"));
    vista_->setObjectName(QStringLiteral("vista"));
    vista_->setCheckable(true);
    vista_->setToolTip(QStringLiteral("Muestra los colores en el teclado mientras pintás, sin grabarlos"));
    capaHerramientas->addWidget(vista_);

    dibujo_ = new TecladoDibujado;
    dibujo_->setObjectName(QStringLiteral("dibujo"));
    aclaracion_ = etiquetaGris({});
    aclaracion_->setAlignment(Qt::AlignCenter);

    auto *contenido = new QWidget;
    auto *capa = new QVBoxLayout(contenido);
    capa->setContentsMargins(0, 0, 0, 0);
    capa->setSpacing(14);
    capa->addWidget(opciones);
    capa->addWidget(herramientas_);
    capa->addWidget(dibujo_, 1);
    capa->addWidget(aclaracion_);
    ponerContenido(contenido);

    connect(efecto_, &QComboBox::activated, this, [this] {
        estado_.efecto = quint8(efecto_->currentData().toInt());
        // Cada efecto usa un par de direcciones distinto
        const Efecto *e = efectoPorCodigo(estado_.efecto);
        if (e && e->direccion == Direccion::Vertical && estado_.direccion < 2)
            estado_.direccion = 2;
        else if (e && e->direccion == Direccion::Horizontal && estado_.direccion > 1)
            estado_.direccion = 0;
        cambio();
    });
    connect(color_, &BotonColor::elegido, this, [this](const QColor &c) { estado_.color = c; cambio(); });
    connect(multicolor_, &QCheckBox::clicked, this, [this](bool si) {
        // Si ya venía prendido se conserva el número que tenía el teclado
        estado_.multicolor = si ? (leido_.multicolor ? leido_.multicolor : quint8(1)) : quint8(0);
        cambio();
    });
    connect(brillo_, &Deslizador::movido, this, [this](int v) { estado_.brillo = v; cambio(); });
    connect(velocidad_, &Deslizador::movido, this, [this](int v) { estado_.velocidad = MAS_LENTO - v; cambio(); });
    connect(direccion_, &Segmentos::elegido, this, [this](int i) {
        const Efecto *e = efectoPorCodigo(estado_.efecto);
        estado_.direccion = quint8((e && e->direccion == Direccion::Vertical ? 2 : 0) + i);
        cambio();
    });
    connect(colorPincel_, &BotonColor::elegido, this, [this](const QColor &c) { pincel_ = c; });
    connect(dibujo_, &TecladoDibujado::tocada, this, [this](int luz) {
        estado_.ponerLuz(luz, pincel_);
        cambio();
    });
    connect(dibujo_, &TecladoDibujado::elegidoColorDe, this, [this](int luz) {
        pincel_ = estado_.luz(luz);
        colorPincel_->ponerColor(pincel_);
    });
    connect(todo, &QPushButton::clicked, this, [this] { pintarTodo(pincel_); });
    connect(vista_, &QPushButton::toggled, this, &PaginaTeclado::actualizarVista);
    connect(servicio_, &Servicio::fallo, this, [this] { vista_->setChecked(false); });
    connect(servicio_, &ServicioTeclado::leido, this, [this](const Estado &e) {
        leido_ = estado_ = e;
        cambio();
        PaginaDispositivo::leido();
    });
    connect(servicio_, &ServicioTeclado::escrito, this, [this](const Estado &e) {
        leido_ = e;
        cambio();
        tema::avisar(this, QStringLiteral("Listo: el teclado guardó las luces."), tema::Estado::Ok);
    });
    tema::alCambiarModo(this, [this] { dibujo_->update(); });
    mostrar();
    iniciar();
}

void PaginaTeclado::pintarTodo(const QColor &color)
{
    for (const TeclaFisica &t : teclasFisicas())
        estado_.ponerLuz(t.luz, color);
    cambio();
}

void PaginaTeclado::mostrar()
{
    const Efecto *e = efectoPorCodigo(estado_.efecto);
    while (efecto_->count() > efectos().size())
        efecto_->removeItem(efecto_->count() - 1);
    if (!e)
        efecto_->addItem(QStringLiteral("Otro (%1)").arg(estado_.efecto, 2, 16, QLatin1Char('0')), int(estado_.efecto));
    efecto_->setCurrentIndex(efecto_->findData(int(estado_.efecto)));
    const bool usaColor = !e || e->usaColor;
    color_->ponerColor(estado_.color);
    color_->setEnabled(usaColor && !estado_.multicolor);
    multicolor_->setChecked(estado_.multicolor != 0);
    multicolor_->setEnabled(usaColor);
    brillo_->ponerValor(estado_.brillo);
    velocidad_->ponerValor(MAS_LENTO - estado_.velocidad);
    velocidad_->setEnabled(!e || e->usaVelocidad);
    const Direccion d = e ? e->direccion : Direccion::Ninguna;
    direccion_->boton(0)->setText(d == Direccion::Vertical ? QStringLiteral("Arriba") : QStringLiteral("Izquierda"));
    direccion_->boton(1)->setText(d == Direccion::Vertical ? QStringLiteral("Abajo") : QStringLiteral("Derecha"));
    direccion_->ponerIndice(estado_.direccion & 1);
    direccion_->setEnabled(d != Direccion::Ninguna);
    etiquetaDireccion_->setEnabled(d != Direccion::Ninguna);

    herramientas_->setVisible(porTecla());
    dibujo_->ponerEditable(porTecla());
    if (porTecla()) {
        dibujo_->ponerColores(estado_.colores);
        aclaracion_->setText(QStringLiteral("Clic o arrastrar para pintar · clic derecho para tomar el color de una tecla"));
    } else {
        // Una idea de los colores del efecto; el movimiento se ve recién en el teclado
        Estado idea;
        for (const TeclaFisica &t : teclasFisicas())
            idea.ponerLuz(t.luz, usaColor && !estado_.multicolor
                                     ? estado_.color
                                     : QColor::fromHsvF(float((t.x + t.ancho / 2) / UNIDADES_ANCHO), 0.85f, 1.0f));
        dibujo_->ponerColores(idea.colores);
        aclaracion_->setText(QStringLiteral("Para pintar tecla por tecla, elegí el efecto «Un color por tecla»."));
    }
}

void PaginaTeclado::cambio()
{
    mostrar();
    actualizarVista();
    actualizarBarra();
}

void PaginaTeclado::actualizarVista()
{
    if (!porTecla() && vista_->isChecked())
        vista_->setChecked(false);          // vuelve a entrar acá
    else
        servicio_->mostrar(vista_->isChecked() ? estado_.colores : QByteArray());
}

void PaginaTeclado::pedirLectura() { servicio_->leer(); }

void PaginaTeclado::aplicar()
{
    if (!asegurarCopia(QStringLiteral("teclado"), respaldo::aJson(leido_)))
        return;
    vista_->setChecked(false);
    servicio_->escribir(estado_, leido_);
}

void PaginaTeclado::descartar()
{
    estado_ = leido_;
    cambio();
}

QByteArray PaginaTeclado::exportar() const { return respaldo::aJson(estado_); }

bool PaginaTeclado::importar(const QByteArray &json, QString *error)
{
    if (!respaldo::desdeJson(json, estado_, error))
        return false;
    cambio();
    return true;
}
