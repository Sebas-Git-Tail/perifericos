#include "dialogoaccion.h"

#include "Tema.h"
#include "piezas.h"
#include "teclas.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QVBoxLayout>

using namespace m908;

namespace {
enum Pagina { PagMouse, PagDpi, PagMultimedia, PagTecla, PagDisparo, PagFrancotirador, PagMacro, PagNada };
constexpr int DATO_ACCION = Qt::UserRole;

quint32 empaquetar(const Accion &a) { return quint32(a[0]) << 24 | quint32(a[1]) << 16 | quint32(a[2]) << 8 | a[3]; }
Accion desempaquetar(quint32 v) { return {quint8(v >> 24), quint8(v >> 16), quint8(v >> 8), quint8(v)}; }
} // namespace

void llenarTeclas(QComboBox *lista)
{
    QString grupo;
    auto *modelo = qobject_cast<QStandardItemModel *>(lista->model());
    for (const Tecla &t : teclas()) {
        const QString suGrupo = QString::fromUtf8(t.grupo);
        if (suGrupo != grupo) {
            grupo = suGrupo;
            lista->addItem(grupo);
            modelo->item(lista->count() - 1)->setFlags(Qt::NoItemFlags);
        }
        lista->addItem(QString::fromUtf8(t.nombre), int(t.hid));
    }
    lista->setCurrentIndex(1);
    lista->setMaxVisibleItems(18);
}

DialogoAccion::DialogoAccion(const QString &boton, const Accion &actual, QWidget *parent)
    : QDialog(parent), accion_(actual), tipos_(new QListWidget), paginas_(new QStackedWidget), resultado_(new QLabel)
{
    setWindowTitle(boton);
    resize(620, 440);

    tipos_->setProperty("lateral", true);
    tipos_->setIconSize(QSize(18, 18));
    tipos_->setFixedWidth(190);
    agregar(QStringLiteral("Mouse"), QStringLiteral("mouse"), paginaSimples(QStringLiteral("Mouse")));
    agregar(QStringLiteral("DPI y perfiles"), QStringLiteral("ajustes"), paginaSimples(QStringLiteral("DPI y perfiles")));
    agregar(QStringLiteral("Multimedia"), QStringLiteral("musica"), paginaSimples(QStringLiteral("Multimedia")));
    agregar(QStringLiteral("Tecla"), QStringLiteral("teclado"), paginaTecla());
    agregar(QStringLiteral("Disparo"), QStringLiteral("repetir"), paginaDisparo());
    agregar(QStringLiteral("Francotirador"), QStringLiteral("buscar"), paginaFrancotirador());
    agregar(QStringLiteral("Macro"), QStringLiteral("reproducir"), paginaMacro());
    auto *nada = new QWidget;
    auto *capaNada = new QVBoxLayout(nada);
    capaNada->addWidget(etiquetaGris(QStringLiteral("El botón no hace nada.")));
    capaNada->addStretch();
    agregar(QStringLiteral("Nada"), QStringLiteral("cerrar"), nada);

    auto *botones = new QDialogButtonBox;
    aceptar_ = botones->addButton(QStringLiteral("Usar esta acción"), QDialogButtonBox::AcceptRole);
    tema::marcarPrimario(aceptar_);
    botones->addButton(QStringLiteral("Cancelar"), QDialogButtonBox::RejectRole);
    connect(botones, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(botones, &QDialogButtonBox::rejected, this, &QDialog::reject);

    resultado_->setWordWrap(true);
    auto *pie = new QHBoxLayout;
    pie->addWidget(resultado_, 1);
    pie->addWidget(botones);

    auto *medio = new QHBoxLayout;
    medio->setSpacing(14);
    medio->addWidget(tipos_);
    medio->addWidget(paginas_, 1);
    auto *capa = new QVBoxLayout(this);
    capa->setContentsMargins(16, 16, 16, 16);
    capa->setSpacing(14);
    capa->addLayout(medio, 1);
    capa->addLayout(pie);

    mostrarActual();
    connect(tipos_, &QListWidget::currentRowChanged, this, [this](int fila) {
        paginas_->setCurrentIndex(fila);
        recalcular();
        if (fila == PagTecla)
            captura_->setFocus();
    });
    resultado_->setText(QStringLiteral("Ahora: <b>%1</b>").arg(describir(accion_).toHtmlEscaped()));
}

void DialogoAccion::agregar(const QString &nombre, const QString &icono, QWidget *pagina)
{
    agregarLateral(tipos_, icono, nombre);
    paginas_->addWidget(pagina);
}

QWidget *DialogoAccion::paginaSimples(const QString &grupo)
{
    auto *lista = new QListWidget;
    lista->setProperty("opciones", true);
    for (const AccionSimple &a : accionesSimples()) {
        if (QString::fromUtf8(a.grupo) != grupo)
            continue;
        auto *item = new QListWidgetItem(QString::fromUtf8(a.nombre));
        item->setData(DATO_ACCION, empaquetar(a.bytes));
        lista->addItem(item);
    }
    connect(lista, &QListWidget::currentRowChanged, this, [this] { recalcular(); });
    connect(lista, &QListWidget::itemDoubleClicked, this, &QDialog::accept);
    listas_ << lista;
    return lista;
}

QWidget *DialogoAccion::paginaTecla()
{
    captura_ = new CapturaTecla;
    captura_->setPlaceholderText(QStringLiteral("Hacé clic acá y apretá la tecla o la combinación"));
    tecla_ = new QComboBox;
    llenarTeclas(tecla_);
    auto *cuadricula = new QGridLayout;
    int i = 0;
    for (const Modificador &m : modificadores()) {
        auto *c = new QCheckBox(QString::fromUtf8(m.nombre));
        cuadricula->addWidget(c, i % 4, i / 4);
        connect(c, &QCheckBox::toggled, this, [this] { recalcular(); });
        mods_ << c;
        ++i;
    }
    connect(tecla_, &QComboBox::currentIndexChanged, this, [this] { recalcular(); });
    connect(captura_, &CapturaTecla::combinacion, this, [this](quint8 hid, quint8 bits) {
        tecla_->setCurrentIndex(tecla_->findData(int(hid)));
        for (int j = 0; j < mods_.size(); ++j)
            mods_.at(j)->setChecked(bits & modificadores().at(j).bit);
        captura_->setText(nombreModificadores(bits) + nombreTecla(hid));
    });

    auto *pagina = new QWidget;
    auto *capa = new QVBoxLayout(pagina);
    capa->setContentsMargins(0, 0, 0, 0);
    capa->setSpacing(10);
    capa->addWidget(captura_);
    capa->addWidget(etiquetaGris(QStringLiteral("O elegila de la lista, para las que se queda el sistema (como Super):")));
    capa->addWidget(tecla_);
    capa->addLayout(cuadricula);
    capa->addStretch();
    return pagina;
}

QWidget *DialogoAccion::paginaDisparo()
{
    disparoQue_ = new QComboBox;
    disparoQue_->addItem(QStringLiteral("Clic izquierdo"), int(Disparo::Izquierdo));
    disparoQue_->addItem(QStringLiteral("Clic derecho"), int(Disparo::Derecho));
    disparoQue_->addItem(QStringLiteral("Clic del medio"), int(Disparo::Medio));
    for (const Tecla &t : teclas())
        if (t.hid < 0x81)               // más arriba el código se confunde con los clics
            disparoQue_->addItem(QStringLiteral("Tecla %1").arg(QString::fromUtf8(t.nombre)), int(t.hid));
    disparoQue_->setMaxVisibleItems(18);
    disparoVeces_ = new QSpinBox;
    disparoVeces_->setRange(1, 255);
    disparoVeces_->setValue(3);
    disparoEspera_ = new QSpinBox;
    disparoEspera_->setRange(0, 255);
    connect(disparoQue_, &QComboBox::currentIndexChanged, this, [this] { recalcular(); });
    connect(disparoVeces_, &QSpinBox::valueChanged, this, [this] { recalcular(); });
    connect(disparoEspera_, &QSpinBox::valueChanged, this, [this] { recalcular(); });

    auto *pagina = new QWidget;
    auto *f = new QFormLayout(pagina);
    f->setContentsMargins(0, 0, 0, 0);
    f->setVerticalSpacing(10);
    f->addRow(etiquetaGris(QStringLiteral("Con un solo toque, el botón hace varios clics seguidos.")));
    f->addRow(QStringLiteral("Qué repite"), disparoQue_);
    f->addRow(QStringLiteral("Cuántas veces"), disparoVeces_);
    f->addRow(QStringLiteral("Espera entre clics"), disparoEspera_);
    return pagina;
}

QWidget *DialogoAccion::paginaFrancotirador()
{
    francotirador_ = new QComboBox;
    for (int dpi = 200; dpi <= 1100; dpi += 100)
        francotirador_->addItem(QStringLiteral("%1 DPI").arg(dpi), dpi);
    connect(francotirador_, &QComboBox::currentIndexChanged, this, [this] { recalcular(); });
    auto *pagina = new QWidget;
    auto *f = new QFormLayout(pagina);
    f->setContentsMargins(0, 0, 0, 0);
    f->setVerticalSpacing(10);
    f->addRow(etiquetaGris(QStringLiteral("Mientras lo mantenés apretado, el puntero va más lento para apuntar mejor.")));
    f->addRow(QStringLiteral("Velocidad"), francotirador_);
    return pagina;
}

QWidget *DialogoAccion::paginaMacro()
{
    macro_ = new QComboBox;
    for (int i = 1; i <= 15; ++i)
        macro_->addItem(QStringLiteral("Macro %1").arg(i), i);
    macroComo_ = new QComboBox;
    macroComo_->addItem(QStringLiteral("Una cantidad de veces"), int(RepetirMacro::Veces));
    macroComo_->addItem(QStringLiteral("Mientras se mantiene apretado"), int(RepetirMacro::MientrasSeAprieta));
    macroComo_->addItem(QStringLiteral("Hasta volver a apretarlo"), int(RepetirMacro::HastaVolverAApretar));
    macroVeces_ = new QSpinBox;
    macroVeces_->setRange(1, 255);
    connect(macro_, &QComboBox::currentIndexChanged, this, [this] { recalcular(); });
    connect(macroComo_, &QComboBox::currentIndexChanged, this, [this] { recalcular(); });
    connect(macroVeces_, &QSpinBox::valueChanged, this, [this] { recalcular(); });
    auto *pagina = new QWidget;
    auto *f = new QFormLayout(pagina);
    f->setContentsMargins(0, 0, 0, 0);
    f->setVerticalSpacing(10);
    f->addRow(etiquetaGris(QStringLiteral("Los pasos de cada macro se arman en la pestaña Macros.")));
    f->addRow(QStringLiteral("Macro"), macro_);
    f->addRow(QStringLiteral("Se repite"), macroComo_);
    f->addRow(QStringLiteral("Veces"), macroVeces_);
    return pagina;
}

void DialogoAccion::mostrarActual()
{
    int pagina = PagNada;
    switch (tipoDe(accion_)) {
    case TipoAccion::Simple:
        for (int i = 0; i < listas_.size(); ++i) {
            for (int fila = 0; fila < listas_.at(i)->count(); ++fila) {
                if (listas_.at(i)->item(fila)->data(DATO_ACCION).toUInt() == empaquetar(accion_)) {
                    const QSignalBlocker b(listas_.at(i));
                    listas_.at(i)->setCurrentRow(fila);
                    pagina = PagMouse + i;
                }
            }
        }
        break;
    case TipoAccion::Tecla: {
        pagina = PagTecla;
        const QSignalBlocker b(tecla_);
        tecla_->setCurrentIndex(qMax(1, tecla_->findData(int(accion_[2]))));
        for (int i = 0; i < mods_.size(); ++i) {
            const QSignalBlocker bm(mods_.at(i));
            mods_.at(i)->setChecked(accion_[0] == 0x8f && (accion_[1] & modificadores().at(i).bit));
        }
        break;
    }
    case TipoAccion::Disparo: {
        pagina = PagDisparo;
        const bool fija = accion_[0] == 0x92;
        const QSignalBlocker b1(disparoQue_), b2(disparoVeces_), b3(disparoEspera_);
        disparoQue_->setCurrentIndex(qMax(0, disparoQue_->findData(fija ? int(Disparo::Izquierdo) : int(accion_[1]))));
        disparoVeces_->setValue(fija ? accion_[1] : accion_[2]);
        disparoEspera_->setValue(fija ? accion_[2] : accion_[3]);
        break;
    }
    case TipoAccion::Francotirador: {
        pagina = PagFrancotirador;
        const QSignalBlocker b(francotirador_);
        francotirador_->setCurrentIndex(francotirador_->findData(dpiFrancotirador(accion_)));
        break;
    }
    case TipoAccion::Macro: {
        pagina = PagMacro;
        const DatosMacro d = datosMacro(accion_);
        const QSignalBlocker b1(macro_), b2(macroComo_), b3(macroVeces_);
        macro_->setCurrentIndex(d.numero - 1);
        macroComo_->setCurrentIndex(macroComo_->findData(int(d.como)));
        macroVeces_->setValue(d.veces);
        break;
    }
    case TipoAccion::Nada:
    case TipoAccion::Desconocida:
        break;
    }
    macroVeces_->setEnabled(macroComo_->currentData().toInt() == int(RepetirMacro::Veces));
    tipos_->setCurrentRow(pagina);
    paginas_->setCurrentIndex(pagina);
}

void DialogoAccion::recalcular()
{
    const int pagina = tipos_->currentRow();
    bool elegida = true;
    switch (pagina) {
    case PagMouse:
    case PagDpi:
    case PagMultimedia: {
        const QListWidgetItem *item = listas_.at(pagina)->currentItem();
        elegida = item;
        if (item)
            accion_ = desempaquetar(item->data(DATO_ACCION).toUInt());
        break;
    }
    case PagTecla: {
        quint8 bits = 0;
        for (int i = 0; i < mods_.size(); ++i)
            if (mods_.at(i)->isChecked())
                bits |= modificadores().at(i).bit;
        accion_ = accionTecla(quint8(tecla_->currentData().toInt()), bits);
        break;
    }
    case PagDisparo:
        accion_ = accionDisparo(quint8(disparoQue_->currentData().toInt()), disparoVeces_->value(), disparoEspera_->value());
        break;
    case PagFrancotirador:
        accion_ = accionFrancotirador(francotirador_->currentData().toInt());
        break;
    case PagMacro: {
        const auto como = RepetirMacro(macroComo_->currentData().toInt());
        macroVeces_->setEnabled(como == RepetirMacro::Veces);
        accion_ = accionMacro(macro_->currentData().toInt(), como, macroVeces_->value());
        break;
    }
    default:
        accion_ = ACCION_NADA;
    }
    aceptar_->setEnabled(elegida);
    resultado_->setText(elegida ? QStringLiteral("Va a hacer: <b>%1</b>").arg(describir(accion_).toHtmlEscaped())
                                : QStringLiteral("Elegí una acción de la lista."));
}
