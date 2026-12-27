#include "selectortecla.h"

#include "piezas.h"
#include "teclas.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QVBoxLayout>

// En un desplegable, separadas por grupos; el dato de cada una es su código HID
static void llenarTeclas(QComboBox *lista)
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

SelectorTecla::SelectorTecla(QWidget *parent) : QWidget(parent), captura_(new CapturaTecla), tecla_(new QComboBox)
{
    captura_->setPlaceholderText(QStringLiteral("Hacé clic acá y apretá la tecla o la combinación"));
    llenarTeclas(tecla_);
    auto *cuadricula = new QGridLayout;
    int i = 0;
    for (const Modificador &m : modificadores()) {
        auto *c = new QCheckBox(QString::fromUtf8(m.nombre));
        cuadricula->addWidget(c, i % 4, i / 4);
        connect(c, &QCheckBox::toggled, this, &SelectorTecla::cambiada);
        mods_ << c;
        ++i;
    }
    connect(tecla_, &QComboBox::currentIndexChanged, this, &SelectorTecla::cambiada);
    connect(captura_, &CapturaTecla::combinacion, this, [this](quint8 hid, quint8 bits) {
        poner(hid, bits);
        captura_->setText(nombreModificadores(bits) + nombreTecla(hid));
        emit cambiada();
    });

    auto *capa = new QVBoxLayout(this);
    capa->setContentsMargins(0, 0, 0, 0);
    capa->setSpacing(10);
    capa->addWidget(captura_);
    capa->addWidget(etiquetaGris(QStringLiteral("O elegila de la lista, para las que se queda el sistema (como Super):")));
    capa->addWidget(tecla_);
    capa->addLayout(cuadricula);
    capa->addStretch();
}

void SelectorTecla::poner(quint8 hid, quint8 bits)
{
    const QSignalBlocker b(tecla_);
    tecla_->setCurrentIndex(qMax(1, tecla_->findData(int(hid))));
    for (int i = 0; i < mods_.size(); ++i) {
        const QSignalBlocker bm(mods_.at(i));
        mods_.at(i)->setChecked(bits & modificadores().at(i).bit);
    }
}

quint8 SelectorTecla::hid() const { return quint8(tecla_->currentData().toInt()); }

quint8 SelectorTecla::modificadoresElegidos() const
{
    quint8 bits = 0;
    for (int i = 0; i < mods_.size(); ++i)
        if (mods_.at(i)->isChecked())
            bits |= modificadores().at(i).bit;
    return bits;
}

void SelectorTecla::enfocar() { captura_->setFocus(); }
