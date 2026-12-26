#pragma once

#include "servicios.h"

#include <QWidget>

class PaginaMouse;
class PaginaTeclado;
class QListWidget;
class QStackedWidget;

class VentanaPrincipal : public QWidget
{
    Q_OBJECT

public:
    VentanaPrincipal(Origen mouse, Origen teclado, QWidget *parent = nullptr);
    void irA(int pagina);

protected:
    void closeEvent(QCloseEvent *evento) override;

private:
    PaginaMouse *mouse_;
    PaginaTeclado *teclado_;
    QListWidget *menu_;
    QStackedWidget *paginas_;
};
