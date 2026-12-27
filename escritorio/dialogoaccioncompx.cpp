#include "dialogoaccioncompx.h"

#include "Tema.h"
#include "piezas.h"
#include "selectortecla.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QVBoxLayout>

using namespace compx;

namespace {
enum Pagina { PagMouse, PagDpi, PagMultimedia, PagTecla, PagNada };
}

DialogoAccionCompx::DialogoAccionCompx(const QString &boton, const Accion &actual, QWidget *parent)
    : QDialog(parent), accion_(actual), tipos_(new QListWidget), paginas_(new QStackedWidget), tecla_(new SelectorTecla),
      resultado_(new QLabel)
{
    setWindowTitle(boton);
    resize(600, 420);

    tipos_->setProperty("lateral", true);
    tipos_->setIconSize(QSize(18, 18));
    tipos_->setFixedWidth(170);
    const QList<QPair<QString, QString>> grupos{{QStringLiteral("Mouse"), QStringLiteral("mouse")},
                                                {QStringLiteral("DPI y luces"), QStringLiteral("ajustes")},
                                                {QStringLiteral("Multimedia"), QStringLiteral("musica")}};
    for (const auto &[grupo, icono] : grupos) {
        auto *lista = new QListWidget;
        lista->setProperty("opciones", true);
        for (int i = 0; i < accionesSimples().size(); ++i) {
            if (accionesSimples().at(i).grupo != grupo)
                continue;
            auto *item = new QListWidgetItem(accionesSimples().at(i).nombre, lista);
            item->setData(Qt::UserRole, i);
        }
        connect(lista, &QListWidget::currentRowChanged, this, [this] { recalcular(); });
        connect(lista, &QListWidget::itemDoubleClicked, this, &QDialog::accept);
        listas_ << lista;
        agregar(grupo, icono, lista);
    }
    agregar(QStringLiteral("Tecla"), QStringLiteral("teclado"), tecla_);
    connect(tecla_, &SelectorTecla::cambiada, this, [this] { recalcular(); });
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

    auto *medio = new QHBoxLayout;
    medio->setSpacing(14);
    medio->addWidget(tipos_);
    medio->addWidget(paginas_, 1);
    auto *pie = new QHBoxLayout;
    pie->addWidget(resultado_, 1);
    pie->addWidget(botones);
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
            tecla_->enfocar();
    });
    resultado_->setText(QStringLiteral("Ahora: <b>%1</b>").arg(describir(accion_).toHtmlEscaped()));
}

void DialogoAccionCompx::agregar(const QString &nombre, const QString &icono, QWidget *pagina)
{
    agregarLateral(tipos_, icono, nombre);
    paginas_->addWidget(pagina);
}

void DialogoAccionCompx::mostrarActual()
{
    int pagina = PagNada;
    for (int i = 0; i < listas_.size(); ++i)
        for (int fila = 0; fila < listas_.at(i)->count(); ++fila)
            if (accionesSimples().at(listas_.at(i)->item(fila)->data(Qt::UserRole).toInt()).accion == accion_) {
                const QSignalBlocker b(listas_.at(i));
                listas_.at(i)->setCurrentRow(fila);
                pagina = PagMouse + i;
            }
    quint8 hid = 0, mods = 0;
    if (pagina == PagNada && esTecla(accion_, &hid, &mods)) {
        pagina = PagTecla;
        tecla_->poner(hid, mods);
    }
    tipos_->setCurrentRow(pagina);
    paginas_->setCurrentIndex(pagina);
}

void DialogoAccionCompx::recalcular()
{
    const int pagina = tipos_->currentRow();
    QString falta;
    if (pagina <= PagMultimedia) {
        const QListWidgetItem *item = listas_.at(pagina)->currentItem();
        if (item)
            accion_ = accionesSimples().at(item->data(Qt::UserRole).toInt()).accion;
        else
            falta = QStringLiteral("Elegí una acción de la lista.");
    } else if (pagina == PagTecla) {
        accion_ = accionTecla(tecla_->hid(), tecla_->modificadoresElegidos());
        if (accion_ == Accion{})
            falta = QStringLiteral("Este mouse acepta hasta %1 teclas juntas.").arg(MAX_TECLAS);
    } else {
        accion_ = Accion{};
    }
    aceptar_->setEnabled(falta.isEmpty());
    resultado_->setText(falta.isEmpty() ? QStringLiteral("Va a hacer: <b>%1</b>").arg(describir(accion_).toHtmlEscaped()) : falta);
}
