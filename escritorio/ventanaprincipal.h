#pragma once

#include "servicios.h"

#include <QWidget>

class Audio;
class PaginaAuriculares;
class PaginaMouse;
class PaginaTeclado;
class QListWidget;
class QStackedWidget;

class VentanaPrincipal : public QWidget
{
    Q_OBJECT

public:
    // La ventana se queda con «audio»
    VentanaPrincipal(Origen mouse, Origen teclado, Audio *audio, QWidget *parent = nullptr);
    void irA(int pagina);

protected:
    void closeEvent(QCloseEvent *evento) override;

private:
    PaginaMouse *mouse_;
    PaginaTeclado *teclado_;
    PaginaAuriculares *auriculares_;
    QListWidget *menu_;
    QStackedWidget *paginas_;
};
