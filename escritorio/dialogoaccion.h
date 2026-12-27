// Elegir qué hace un botón del mouse.
#pragma once

#include "acciones.h"

#include <QDialog>

class SelectorTecla;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;
class QStackedWidget;

class DialogoAccion : public QDialog
{
    Q_OBJECT

public:
    DialogoAccion(const QString &boton, const m908::Accion &actual, QWidget *parent = nullptr);
    m908::Accion accion() const { return accion_; }

private:
    QWidget *paginaSimples(const QString &grupo);
    QWidget *paginaDisparo();
    QWidget *paginaFrancotirador();
    QWidget *paginaMacro();
    void agregar(const QString &nombre, const QString &icono, QWidget *pagina);
    void mostrarActual();
    void recalcular();

    m908::Accion accion_;
    QListWidget *tipos_;
    QStackedWidget *paginas_;
    QLabel *resultado_;
    QPushButton *aceptar_;
    QList<QListWidget *> listas_;       // las de acciones simples
    SelectorTecla *tecla_;
    QComboBox *disparoQue_;
    QSpinBox *disparoVeces_, *disparoEspera_;
    QComboBox *francotirador_;
    QComboBox *macro_, *macroComo_;
    QSpinBox *macroVeces_;
};
