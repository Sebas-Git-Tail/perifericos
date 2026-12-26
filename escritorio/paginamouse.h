#pragma once

#include "paginadispositivo.h"

class BotonAccion;
class BotonColor;
class Deslizador;
class EditorMacros;
class QCheckBox;
class QComboBox;
class QGridLayout;
class QTabWidget;
class Segmentos;

class PaginaMouse : public PaginaDispositivo
{
    Q_OBJECT

public:
    explicit PaginaMouse(ServicioMouse *servicio, QWidget *parent = nullptr);
    bool hayCambios() const override { return config_ != leida_; }

protected:
    void pedirLectura() override;
    void aplicar() override;
    void descartar() override;
    QByteArray exportar() const override;
    bool importar(const QByteArray &json, QString *error) override;

private:
    QWidget *pestaniaLuces();
    QWidget *pestaniaDpi();
    QWidget *pestaniaBotones();
    void mostrarPerfil();
    void cambio();                  // se tocó algo: revisar y actualizar la barra
    m908::Perfil &perfil() { return config_.perfiles[size_t(perfil_)]; }
    void ponerRuedas(m908::Config &config) const;       // las últimas que se aplicaron desde acá

    ServicioMouse *servicio_;
    m908::Config leida_, config_;
    int perfil_ = 0;                // el que se está editando

    Segmentos *perfiles_;
    QPushButton *usar_;
    QLabel *enUso_;
    QTabWidget *pestanias_;
    QComboBox *efecto_;
    BotonColor *color_;
    Deslizador *brillo_, *velocidad_, *rueda_;
    std::array<QCheckBox *, m908::NIVELES> nivelActivo_;
    std::array<Deslizador *, m908::NIVELES> nivelDpi_;
    Segmentos *respuesta_;
    std::array<BotonAccion *, m908::BOTONES> botones_;
    EditorMacros *macros_;
};
