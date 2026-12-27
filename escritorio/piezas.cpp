#include "piezas.h"

#include "teclas.h"

#include <QButtonGroup>
#include <QColorDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QSignalBlocker>
#include <QVBoxLayout>

BotonColor::BotonColor(QWidget *parent) : QPushButton(parent)
{
    setIconSize(QSize(18, 18));
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    ponerColor(Qt::white);
    connect(this, &QPushButton::clicked, this, [this] {
        const QColor nuevo = QColorDialog::getColor(color_, window(), QStringLiteral("Elegir color"));
        if (nuevo.isValid() && nuevo.rgb() != color_.rgb()) {
            ponerColor(nuevo);
            emit elegido(nuevo);
        }
    });
}

void BotonColor::ponerColor(const QColor &color)
{
    color_ = color;
    const qreal escala = devicePixelRatioF();
    QPixmap muestra(QSize(18, 18) * escala);
    muestra.setDevicePixelRatio(escala);
    muestra.fill(Qt::transparent);
    QPainter p(&muestra);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QColor(128, 128, 128, 160));
    p.setBrush(color);
    p.drawRoundedRect(QRectF(0.5, 0.5, 17, 17), 4, 4);
    p.end();
    setIcon(muestra);
    setText(QLatin1Char(' ') + color.name().toUpper());
}

Segmentos::Segmentos(const QStringList &textos, QWidget *parent) : QWidget(parent), grupo_(new QButtonGroup(this))
{
    auto *capa = new QHBoxLayout(this);
    capa->setContentsMargins(0, 0, 0, 0);
    capa->setSpacing(6);
    for (int i = 0; i < textos.size(); ++i) {
        auto *b = new QPushButton(textos.at(i));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        grupo_->addButton(b, i);
        capa->addWidget(b);
    }
    connect(grupo_, &QButtonGroup::idClicked, this, &Segmentos::elegido);
}

int Segmentos::indice() const { return grupo_->checkedId(); }

void Segmentos::ponerIndice(int indice)
{
    if (QAbstractButton *b = grupo_->button(indice)) {
        b->setChecked(true);
    } else if (QAbstractButton *actual = grupo_->checkedButton()) {
        grupo_->setExclusive(false);
        actual->setChecked(false);
        grupo_->setExclusive(true);
    }
}

QPushButton *Segmentos::boton(int indice) const { return static_cast<QPushButton *>(grupo_->button(indice)); }

Deslizador::Deslizador(int minimo, int maximo, std::function<QString(int)> texto, QWidget *parent)
    : QWidget(parent), barra_(new QSlider(Qt::Horizontal)), etiqueta_(new QLabel), texto_(std::move(texto))
{
    barra_->setRange(minimo, maximo);
    barra_->setPageStep(1);
    int ancho = 0;
    for (int v : {minimo, (minimo + maximo) / 2, maximo})
        ancho = qMax(ancho, etiqueta_->fontMetrics().horizontalAdvance(texto_(v)));
    etiqueta_->setMinimumWidth(ancho + 8);
    etiqueta_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    etiqueta_->setText(texto_(minimo));
    auto *capa = new QHBoxLayout(this);
    capa->setContentsMargins(0, 0, 0, 0);
    capa->addWidget(barra_, 1);
    capa->addWidget(etiqueta_);
    connect(barra_, &QSlider::valueChanged, this, [this](int v) {
        etiqueta_->setText(texto_(v));
        emit movido(v);
    });
}

int Deslizador::valor() const { return barra_->value(); }

void Deslizador::ponerValor(int valor)
{
    const QSignalBlocker sinAvisar(barra_);
    barra_->setValue(valor);
    etiqueta_->setText(texto_(barra_->value()));
}

BotonAccion::BotonAccion(const QString &nombre, QWidget *parent) : QPushButton(parent), nombre_(nombre)
{
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
}

void BotonAccion::ponerAccion(const QString &accion)
{
    accion_ = accion;
    setToolTip(accion);
    setAccessibleName(nombre_ + QStringLiteral(": ") + accion);
    update();
}

void BotonAccion::paintEvent(QPaintEvent *evento)
{
    QPushButton::paintEvent(evento);    // el marco, sin texto
    QPainter p(this);
    const tema::Colores &c = tema::colores();
    const QRect dentro = rect().adjusted(12, 7, -12, -7);
    const auto renglon = [&](const QString &texto, const QColor &color, int alineado) {
        p.setPen(isEnabled() ? color : c.texto3);
        p.drawText(dentro, alineado | Qt::AlignLeft, p.fontMetrics().elidedText(texto, Qt::ElideRight, dentro.width()));
    };
    renglon(accion_, c.texto, Qt::AlignBottom);
    QFont chica = font();
    chica.setPointSizeF(chica.pointSizeF() * 0.88);
    p.setFont(chica);
    renglon(nombre_, c.texto2, Qt::AlignTop);
}

CapturaTecla::CapturaTecla(QWidget *parent) : QLineEdit(parent)
{
    setReadOnly(true);
    setContextMenuPolicy(Qt::NoContextMenu);
}

bool CapturaTecla::event(QEvent *evento)
{
    switch (evento->type()) {
    case QEvent::ShortcutOverride:      // que Tab, Esc, Ctrl+C… lleguen acá y no a la ventana
        evento->accept();
        return true;
    case QEvent::FocusOut:
        modificadores_ = 0;
        break;
    case QEvent::KeyPress:
    case QEvent::KeyRelease: {
        auto *tecla = static_cast<QKeyEvent *>(evento);
        const bool abajo = evento->type() == QEvent::KeyPress;
        evento->accept();
        if (tecla->isAutoRepeat())
            return true;
        // En X11 y en Wayland, el código nativo es el de Linux + 8
        const quint8 hid = hidDesdeEvdev(int(tecla->nativeScanCode()) - 8);
        if (!hid)
            return true;
        if (continua_) {
            emit this->tecla(hid, abajo);
            return true;
        }
        for (const Modificador &m : modificadores()) {
            if (m.hid == hid) {
                // Un modificador solo cuenta al soltarlo, si no se usó con otra tecla
                const bool estaba = modificadores_ & m.bit;
                modificadores_ = abajo ? modificadores_ | m.bit : modificadores_ & ~m.bit;
                if (!abajo && estaba && modificadores_ == 0 && property("sola").toBool())
                    emit combinacion(hid, 0);
                setProperty("sola", abajo);
                return true;
            }
        }
        if (abajo) {
            setProperty("sola", false);
            emit combinacion(hid, modificadores_);
        }
        return true;
    }
    default:
        break;
    }
    return QLineEdit::event(evento);
}

QLabel *etiquetaGris(const QString &texto, QWidget *parent)
{
    auto *e = new QLabel(texto, parent);
    e->setProperty("secundario", true);
    e->setWordWrap(true);
    return e;
}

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

QWidget *columna(std::initializer_list<QWidget *> partes)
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

void agregarLateral(QListWidget *lista, const QString &icono, const QString &texto)
{
    auto *item = new QListWidgetItem(tema::icono(icono), texto, lista);
    item->setSizeHint(QSize(0, 38));    // si no, se mide antes de tener el estilo y los renglones se pisan
}

void estiloPropio()
{
    Q_INIT_RESOURCE(perifericos);   // los recursos de una biblioteca estática no se cargan solos
    tema::agregarEstilo([](const tema::Colores &c) {
        // Deja planos los controles que en Fusion no lo son
        return QStringLiteral(R"(
BotonAccion { min-height: 40px; }
QListView[opciones="true"]::item { padding: 6px 8px; border-radius: 6px; margin: 1px 4px; }
QListView[opciones="true"]::item:hover { background: %1; }
QListView[opciones="true"]::item:selected { background: %8; color: %2; }
QComboBox, QSpinBox { background: %1; color: %2; border: 1px solid %3; border-radius: 6px; padding: 5px 10px; min-height: 20px; }
QComboBox:hover, QSpinBox:hover, QComboBox:focus, QSpinBox:focus { border-color: %4; }
QComboBox:disabled, QSpinBox:disabled { color: %5; border-color: %6; background: %7; }
QComboBox::drop-down { border: none; width: 26px; }
QComboBox::down-arrow { image: url(:/comun/iconos/flecha-abajo.svg); width: 14px; height: 14px; }
QSpinBox::up-button, QSpinBox::down-button { border: none; background: transparent; width: 22px; }
QSpinBox::up-arrow { image: url(:/comun/iconos/flecha-arriba.svg); width: 11px; height: 11px; }
QSpinBox::down-arrow { image: url(:/comun/iconos/flecha-abajo.svg); width: 11px; height: 11px; }
QSlider::groove:horizontal { height: 4px; border-radius: 2px; background: %3; }
QSlider::sub-page:horizontal { height: 4px; border-radius: 2px; background: %4; }
QSlider::handle:horizontal { width: 16px; height: 16px; margin: -6px 0; border-radius: 8px; background: %4; }
QSlider::handle:horizontal:hover { background: %2; }
QSlider::sub-page:horizontal:disabled, QSlider::handle:horizontal:disabled { background: %5; }
)").arg(c.superficie2.name(), c.texto.name(), c.bordeFuerte.name(), c.acento.name(), c.texto3.name(), c.borde.name(), c.superficie.name(),
             QStringLiteral("rgba(%1, %2, %3, 0.22)").arg(c.acento.red()).arg(c.acento.green()).arg(c.acento.blue()));
    });
}
