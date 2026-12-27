// Controles propios de esta app.
#pragma once

#include "Tema.h"

#include <QColor>
#include <QLineEdit>
#include <QPushButton>
#include <QSlider>
#include <QWidget>

#include <functional>

class QButtonGroup;
class QFormLayout;
class QFrame;
class QLabel;
class QLayout;
class QListWidget;

// Botón con la muestra del color y su código; al tocarlo abre el selector
class BotonColor : public QPushButton
{
    Q_OBJECT

public:
    explicit BotonColor(QWidget *parent = nullptr);
    QColor color() const { return color_; }
    void ponerColor(const QColor &color);       // no emite

signals:
    void elegido(const QColor &color);

private:
    QColor color_;
};

// Fila de opciones pegadas, de las que hay una elegida
class Segmentos : public QWidget
{
    Q_OBJECT

public:
    explicit Segmentos(const QStringList &textos, QWidget *parent = nullptr);
    int indice() const;
    void ponerIndice(int indice);               // no emite; -1 = ninguno
    QPushButton *boton(int indice) const;

signals:
    void elegido(int indice);

private:
    QButtonGroup *grupo_;
};

// Barra deslizante con el valor escrito al lado
class Deslizador : public QWidget
{
    Q_OBJECT

public:
    Deslizador(int minimo, int maximo, std::function<QString(int)> texto, QWidget *parent = nullptr);
    int valor() const;
    void ponerValor(int valor);                 // no emite

signals:
    void movido(int valor);

private:
    QSlider *barra_;
    QLabel *etiqueta_;
    std::function<QString(int)> texto_;
};

// Botón de dos renglones: el nombre del botón del mouse y lo que hace
class BotonAccion : public QPushButton
{
    Q_OBJECT

public:
    explicit BotonAccion(const QString &nombre, QWidget *parent = nullptr);
    void ponerAccion(const QString &accion);
    QString accion() const { return accion_; }

protected:
    void paintEvent(QPaintEvent *evento) override;

private:
    QString nombre_, accion_;
};

// Campo que se queda con la tecla que se aprieta (con sus modificadores), sin mirar la distribución
class CapturaTecla : public QLineEdit
{
    Q_OBJECT

public:
    explicit CapturaTecla(QWidget *parent = nullptr);
    // Cada apretada y soltada por separado, para grabar macros (si no, una sola combinación)
    void ponerContinua(bool continua) { continua_ = continua; }

signals:
    void combinacion(quint8 hid, quint8 modificadores);
    void tecla(quint8 hid, bool abajo);

protected:
    bool event(QEvent *evento) override;

private:
    bool continua_ = false;
    quint8 modificadores_ = 0;
};

// Etiqueta gris para el nombre de un campo o una aclaración
QLabel *etiquetaGris(const QString &texto, QWidget *parent = nullptr);

// Recuadro con un título arriba
QFrame *tarjeta(const QString &titulo, QLayout *contenido);

// Tarjetas una abajo de la otra, para una pestaña
QWidget *columna(std::initializer_list<QWidget *> partes);

// Formulario con el espaciado de la app
QFormLayout *formulario();

// Agrega un renglón con su icono a una lista lateral
void agregarLateral(QListWidget *lista, const QString &icono, const QString &texto);

// Lo que se suma a la hoja de estilo común. Llamar después de tema::aplicar()
void estiloPropio();
