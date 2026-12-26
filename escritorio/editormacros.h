// Las 15 macros del mouse y los pasos de la que está elegida.
#pragma once

#include "mouse_m908.h"

#include <QWidget>

class CapturaTecla;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;

class EditorMacros : public QWidget
{
    Q_OBJECT

public:
    explicit EditorMacros(QWidget *parent = nullptr);
    void mostrar(const std::array<QByteArray, m908::MACROS> &macros);

signals:
    void cambiada(int indice, const QByteArray &bytes);

private:
    void mostrarPasos(int elegir = -1);
    void guardar(int elegir);
    void insertar(const QList<m908::Paso> &pasos);
    void mover(int cuanto);
    void grabar(bool si);
    void actualizarNombre(int indice);
    void habilitar();

    std::array<QByteArray, m908::MACROS> macros_;
    QList<m908::Paso> pasos_;
    QListWidget *lista_, *listaPasos_;
    QWidget *grabacion_;            // lo que se ve solo mientras graba
    CapturaTecla *captura_;
    QSpinBox *espera_;
    QPushButton *grabar_, *agregar_, *quitar_, *subir_, *bajar_, *vaciar_;
    QLabel *nota_;
};
