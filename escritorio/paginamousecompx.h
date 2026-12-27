#pragma once

#include "paginadispositivo.h"

class BotonAccion;
class BotonColor;
class Deslizador;
class QCheckBox;
class QComboBox;
class Segmentos;

class PaginaMouseCompx : public PaginaDispositivo
{
    Q_OBJECT

public:
    explicit PaginaMouseCompx(ServicioMouseCompx *servicio, QWidget *parent = nullptr);
    bool hayCambios() const override { return aMedias_ || !compx::cambios(config_, leida_).isEmpty(); }

protected:
    void pedirLectura() override { servicio_->leer(); }
    void aplicar() override;
    void descartar() override;
    QByteArray exportar() const override;
    bool importar(const QByteArray &json, QString *error) override;

private:
    QWidget *pestaniaLuces();
    QWidget *pestaniaDpi();
    QWidget *pestaniaBotones();
    void usar(const compx::Config &config);     // la pone en los controles, sin mandarla
    void mostrar();
    void cambio();

    ServicioMouseCompx *servicio_;
    compx::Config leida_, config_;
    bool aMedias_ = false;          // se cortó una escritura: «leida_» puede no ser lo que tiene el mouse

    QComboBox *efecto_;
    BotonColor *color_;
    Deslizador *brillo_, *velocidad_;
    QCheckBox *luzDpi_;
    std::array<BotonColor *, compx::NIVELES> colorNivel_;
    std::array<Deslizador *, compx::NIVELES> dpi_;
    Segmentos *respuesta_;
    QList<BotonAccion *> botones_;
};
