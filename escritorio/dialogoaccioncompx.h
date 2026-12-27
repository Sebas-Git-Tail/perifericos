// Elegir qué hace un botón del M808-KS.
#pragma once

#include "mouse_compx.h"

#include <QDialog>

class QLabel;
class QListWidget;
class QPushButton;
class QStackedWidget;
class SelectorTecla;

class DialogoAccionCompx : public QDialog
{
    Q_OBJECT

public:
    DialogoAccionCompx(const QString &boton, const compx::Accion &actual, QWidget *parent = nullptr);
    compx::Accion accion() const { return accion_; }

private:
    void agregar(const QString &nombre, const QString &icono, QWidget *pagina);
    void mostrarActual();
    void recalcular();

    compx::Accion accion_;
    QListWidget *tipos_;
    QStackedWidget *paginas_;
    QList<QListWidget *> listas_;       // las de acciones simples: el dato es el índice en accionesSimples()
    SelectorTecla *tecla_;
    QLabel *resultado_;
    QPushButton *aceptar_;
};
