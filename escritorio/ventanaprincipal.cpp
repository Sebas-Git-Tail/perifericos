#include "ventanaprincipal.h"

#include "Tema.h"
#include "paginaauriculares.h"
#include "paginamouse.h"
#include "paginamousecompx.h"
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

VentanaPrincipal::VentanaPrincipal(Origen mouse, Origen mouseCompx, Origen teclado, Audio *audio, QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("Periféricos"));
    resize(1040, 700);
    servicioMouse_ = new ServicioMouse(std::move(mouse), this);
    servicioCompx_ = new ServicioMouseCompx(std::move(mouseCompx), this);
    mouse_ = new PaginaMouse(servicioMouse_);
    mouseCompx_ = new PaginaMouseCompx(servicioCompx_);
    cualMouse_ = new Segmentos({QStringLiteral("M908"), QStringLiteral("M808-KS")});
    cualMouse_->setObjectName(QStringLiteral("cualMouse"));
    mouses_ = new QStackedWidget;
    mouses_->addWidget(mouse_);
    mouses_->addWidget(mouseCompx_);
    auto *paginaMouses = new QWidget;
    auto *capaMouses = new QVBoxLayout(paginaMouses);
    capaMouses->setContentsMargins(0, 0, 0, 0);
    capaMouses->setSpacing(12);
    capaMouses->addWidget(cualMouse_, 0, Qt::AlignLeft);
    capaMouses->addWidget(mouses_, 1);
    connect(cualMouse_, &Segmentos::elegido, mouses_, &QStackedWidget::setCurrentIndex);
    connect(servicioMouse_, &Servicio::conexionCambiada, this, &VentanaPrincipal::elegirMouse);
    connect(servicioCompx_, &Servicio::conexionCambiada, this, &VentanaPrincipal::elegirMouse);
    cualMouse_->ponerIndice(0);
    elegirMouse();
    teclado_ = new PaginaTeclado(new ServicioTeclado(std::move(teclado), this));
    auriculares_ = new PaginaAuriculares(audio);

    menu_ = new QListWidget;
    menu_->setProperty("lateral", true);
    menu_->setIconSize(QSize(20, 20));
    agregarLateral(menu_, QStringLiteral("mouse"), QStringLiteral("Mouse"));
    agregarLateral(menu_, QStringLiteral("teclado"), QStringLiteral("Teclado"));
    agregarLateral(menu_, QStringLiteral("auriculares"), QStringLiteral("Auriculares"));
    paginas_ = new QStackedWidget;
    paginas_->addWidget(paginaMouses);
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

void VentanaPrincipal::elegirMouse()
{
    const bool m908 = servicioMouse_->conexion() != Conexion::NoConectado;
    const bool compx = servicioCompx_->conexion() != Conexion::NoConectado;
    cualMouse_->setVisible(m908 && compx);
    if (m908 == compx)
        return;                     // los dos, o ninguno: queda el que se estaba viendo
    cualMouse_->ponerIndice(compx ? 1 : 0);
    mouses_->setCurrentIndex(compx ? 1 : 0);
}

void VentanaPrincipal::closeEvent(QCloseEvent *evento)
{
    if (!mouse_->hayCambios() && !mouseCompx_->hayCambios() && !teclado_->hayCambios())
        return evento->accept();
    QMessageBox pregunta(QMessageBox::Question, QStringLiteral("Periféricos"), QStringLiteral("Hay cambios sin aplicar. ¿Cerrar igual?"),
                         QMessageBox::NoButton, this);
    QPushButton *cerrar = pregunta.addButton(QStringLiteral("Cerrar sin aplicar"), QMessageBox::DestructiveRole);
    pregunta.setDefaultButton(pregunta.addButton(QStringLiteral("Seguir editando"), QMessageBox::RejectRole));
    pregunta.exec();
    evento->setAccepted(pregunta.clickedButton() == cerrar);
}
