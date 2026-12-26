#pragma once

#include "paginadispositivo.h"

class BotonColor;
class Deslizador;
class QCheckBox;
class QComboBox;
class QPushButton;
class Segmentos;
class TecladoDibujado;

class PaginaTeclado : public PaginaDispositivo
{
    Q_OBJECT

public:
    explicit PaginaTeclado(ServicioTeclado *servicio, QWidget *parent = nullptr);
    bool hayCambios() const override { return estado_ != leido_; }

protected:
    void pedirLectura() override;
    void aplicar() override;
    void descartar() override;
    QByteArray exportar() const override;
    bool importar(const QByteArray &json, QString *error) override;

private:
    void mostrar();
    void cambio();
    void pintarTodo(const QColor &color);
    void actualizarVista();             // la vista previa en el teclado, si está prendida
    bool porTecla() const { return estado_.efecto == evision::EFECTO_POR_TECLA; }

    ServicioTeclado *servicio_;
    evision::Estado leido_, estado_;
    QColor pincel_;

    QComboBox *efecto_;
    BotonColor *color_, *colorPincel_;
    QCheckBox *multicolor_;
    Deslizador *brillo_, *velocidad_;
    Segmentos *direccion_;
    QLabel *etiquetaDireccion_, *aclaracion_;
    QWidget *herramientas_;
    QPushButton *vista_;
    TecladoDibujado *dibujo_;
};
