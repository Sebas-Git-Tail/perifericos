#include "ventanaprincipal.h"

#include "Tema.h"
#include "paginaauriculares.h"
#include "paginamouse.h"
#include "paginateclado.h"
#include "piezas.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

VentanaPrincipal::VentanaPrincipal(Origen mouse, Origen teclado, Audio *audio, QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("Periféricos"));
    resize(1040, 700);
    mouse_ = new PaginaMouse(new ServicioMouse(std::move(mouse), this));
    teclado_ = new PaginaTeclado(new ServicioTeclado(std::move(teclado), this));
    auriculares_ = new PaginaAuriculares(audio);

    menu_ = new QListWidget;
    menu_->setProperty("lateral", true);
    menu_->setIconSize(QSize(20, 20));
    agregarLateral(menu_, QStringLiteral("mouse"), QStringLiteral("Mouse"));
    agregarLateral(menu_, QStringLiteral("teclado"), QStringLiteral("Teclado"));
    agregarLateral(menu_, QStringLiteral("auriculares"), QStringLiteral("Auriculares"));
    paginas_ = new QStackedWidget;
    paginas_->addWidget(mouse_);
    paginas_->addWidget(teclado_);
    paginas_->addWidget(auriculares_);
    connect(menu_, &QListWidget::currentRowChanged, paginas_, &QStackedWidget::setCurrentIndex);

    auto *version = new QLabel(QStringLiteral("Versión " PERIFERICOS_VERSION));
    version->setProperty("secundario", true);
    auto *pie = new QHBoxLayout;
    pie->addWidget(version);
    pie->addStretch();
    pie->addWidget(tema::botonModo(this));
    auto *lateral = new QVBoxLayout;
    lateral->addWidget(menu_, 1);
    lateral->addLayout(pie);

    auto *capa = new QHBoxLayout(this);
    capa->setContentsMargins(16, 16, 16, 16);
    capa->setSpacing(18);
    capa->addLayout(lateral);
    capa->addWidget(paginas_, 1);
    menu_->setFixedWidth(170);
    menu_->setCurrentRow(0);
}

void VentanaPrincipal::irA(int pagina) { menu_->setCurrentRow(pagina); }

void VentanaPrincipal::closeEvent(QCloseEvent *evento)
{
    if (!mouse_->hayCambios() && !teclado_->hayCambios())
        return evento->accept();
    QMessageBox pregunta(QMessageBox::Question, QStringLiteral("Periféricos"), QStringLiteral("Hay cambios sin aplicar. ¿Cerrar igual?"),
                         QMessageBox::NoButton, this);
    QPushButton *cerrar = pregunta.addButton(QStringLiteral("Cerrar sin aplicar"), QMessageBox::DestructiveRole);
    pregunta.setDefaultButton(pregunta.addButton(QStringLiteral("Seguir editando"), QMessageBox::RejectRole));
    pregunta.exec();
    evento->setAccepted(pregunta.clickedButton() == cerrar);
}
