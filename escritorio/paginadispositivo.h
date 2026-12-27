// Lo que comparten la página del mouse y la del teclado: el encabezado con el estado, los avisos de «no está
// conectado» y «falta permiso», el avance, y la barra de abajo con Aplicar y Descartar.
#pragma once

#include "servicios.h"

#include <QWidget>

class QLabel;
class QMenu;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;
namespace tema { class EstadoVacio; }

class PaginaDispositivo : public QWidget
{
    Q_OBJECT

public:
    PaginaDispositivo(const QString &titulo, const QString &queEs, const QString &icono, Servicio *servicio,
                      QWidget *parent = nullptr);
    virtual bool hayCambios() const = 0;

protected:
    virtual void pedirLectura() = 0;
    virtual void aplicar() = 0;
    virtual void descartar() = 0;
    virtual QByteArray exportar() const = 0;
    virtual bool importar(const QByteArray &json, QString *error) = 0;

    void ponerContenido(QWidget *contenido);
    void iniciar();                 // llamar al final del constructor de la página
    void leido();                   // ya hay datos: mostrar el contenido
    void actualizarBarra();
    void avisarProblema(const QString &texto);      // al lado de Aplicar; lo deshabilita (vacío = no hay)
    // Antes de escribir por primera vez guarda lo que tenía el dispositivo. false = no se pudo (y ya avisó)
    bool asegurarCopia(const QString &dispositivo, const QByteArray &json);
    QMenu *menu() const { return menu_; }
    void mostrarDato(const QString &texto, bool aviso = false);     // al lado del estado (vacío = nada)
    void ponerEnchufe(const QString &que) { enchufe_ = que; }       // qué hay que enchufar, si no es el aparato

private:
    void mostrarConexion();
    void abrirArchivo(const QString &carpeta);
    void guardarArchivo();

    Servicio *servicio_;
    QString queEs_, enchufe_;
    QLabel *chip_, *dato_, *nota_;
    QStackedWidget *pila_;
    tema::EstadoVacio *vacio_;
    QProgressBar *progreso_;
    QWidget *espera_, *barra_, *contenido_ = nullptr;
    QPushButton *aplicar_, *descartar_, *archivo_;
    QMenu *menu_;
    QString problema_;
    bool hayDatos_ = false, copiaHecha_ = false;
};
