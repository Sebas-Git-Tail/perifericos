#pragma once

#include "servicios.h"

#include <QWidget>

class Audio;
class PaginaAuriculares;
class PaginaMouse;
class PaginaMouseCompx;
class PaginaTeclado;
class QListWidget;
class QStackedWidget;
class Segmentos;

class VentanaPrincipal : public QWidget
{
    Q_OBJECT

public:
    // La ventana se queda con «audio»
    VentanaPrincipal(Origen mouse, Origen mouseCompx, Origen teclado, Audio *audio, QWidget *parent = nullptr);
    void irA(int pagina);

protected:
    void closeEvent(QCloseEvent *evento) override;

private:
    void elegirMouse();             // el que esté conectado; con los dos, elige quien la usa

    ServicioMouse *servicioMouse_;
    ServicioMouseCompx *servicioCompx_;
    PaginaMouse *mouse_;
    PaginaMouseCompx *mouseCompx_;
    Segmentos *cualMouse_;
    QStackedWidget *mouses_;
    PaginaTeclado *teclado_;
    PaginaAuriculares *auriculares_;
    QListWidget *menu_;
    QStackedWidget *paginas_;
};
