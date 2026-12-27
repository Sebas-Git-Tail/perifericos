// Los auriculares H510-PRO: a diferencia del mouse y el teclado, acá cada cambio se aplica en el momento.
#pragma once

#include "audio.h"

#include <QElapsedTimer>
#include <QWidget>

class Deslizador;
class QCheckBox;
class QFrame;
class QLabel;
class QProgressBar;
class QPushButton;
class QStackedWidget;

class PaginaAuriculares : public QWidget
{
    Q_OBJECT

public:
    explicit PaginaAuriculares(Audio *audio, QWidget *parent = nullptr);

protected:
    void hideEvent(QHideEvent *evento) override;

private:
    struct Control                  // el volumen de la salida o del micrófono
    {
        QFrame *marco;
        Deslizador *volumen;
        QPushButton *silencio, *principal;
        QElapsedTimer movido;
    };
    Control armarControl(Audio::Destino destino, const QString &titulo, const QString &nombreVolumen, int maximo, QLayout *extra);
    void mostrar();
    void mostrarCanal(Control &control, const auriculares::Canal &canal);
    void mostrarNivel(double db);

    Audio *audio_;
    QLabel *chip_, *consejo_;
    QStackedWidget *pila_;
    QProgressBar *nivel_;
    QPushButton *probar_, *grabar_;
    QCheckBox *escucharse_;
    Control salida_, microfono_;
    double pico_ = auriculares::SILENCIO_DB;        // el más fuerte desde que empezó la prueba
};
