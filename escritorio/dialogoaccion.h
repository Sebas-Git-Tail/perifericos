// Elegir qué hace un botón del mouse.
#pragma once

#include "acciones.h"

#include <QDialog>

class CapturaTecla;
class QCheckBox;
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
    QWidget *paginaTecla();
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
    CapturaTecla *captura_;
    QComboBox *tecla_;
    QList<QCheckBox *> mods_;
    QComboBox *disparoQue_;
    QSpinBox *disparoVeces_, *disparoEspera_;
    QComboBox *francotirador_;
    QComboBox *macro_, *macroComo_;
    QSpinBox *macroVeces_;
};

// Las teclas en un desplegable, separadas por grupos; el dato de cada una es su código HID
void llenarTeclas(QComboBox *lista);
