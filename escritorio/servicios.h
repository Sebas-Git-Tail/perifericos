// Los dispositivos, en otro hilo: leer el mouse son unos 170 pedidos y no puede trabar la ventana.
// Las señales llegan siempre al hilo de la ventana.
#pragma once

#include "canalhid.h"
#include "mouse_compx.h"
#include "mouse_m908.h"
#include "teclado_evision.h"

#include <QObject>
#include <QThread>

#include <functional>
#include <memory>

class QTimer;

enum class Conexion { NoConectado, SinPermiso, Conectado };

// De dónde sale un dispositivo: el real o uno simulado
struct Origen
{
    std::function<Conexion()> conexion;
    std::function<std::shared_ptr<CanalHid>(QString *error)> abrir;

    // El primero de «productos» que esté conectado
    static Origen real(quint16 vendedor, const QList<quint16> &productos, quint16 pagina);
    static Origen simulado(std::shared_ptr<CanalHid> canal);
};

class Servicio : public QObject
{
    Q_OBJECT

public:
    explicit Servicio(Origen origen, QObject *parent = nullptr);
    ~Servicio() override;

    Conexion conexion() const { return conexion_; }
    void revisarConexion();         // también se llama sola cada tanto
    bool ocupado() const { return ocupado_; }

signals:
    void conexionCambiada(Conexion conexion);
    void ocupadoCambiado(bool ocupado);
    void avance(int hecho, int total);
    void fallo(const QString &error);

protected:
    // Corre «tarea» en el hilo del dispositivo. Si devuelve true, después corre «alTerminar» en el de la ventana
    using Tarea = std::function<bool(CanalHid &canal, QString &error)>;
    void hacer(Tarea tarea, std::function<void()> alTerminar);
    m908::Avance informador();

    Origen origen_;
    QObject *trabajador_;           // vive en hilo_
    QThread hilo_;

private:
    QTimer *reloj_;
    Conexion conexion_ = Conexion::NoConectado;
    bool ocupado_ = false;
};

class ServicioMouse : public Servicio
{
    Q_OBJECT

public:
    using Servicio::Servicio;
    void leer(const m908::Config &base);
    void escribir(const m908::Config &config, const QList<int> &macros);
    void usarPerfil(int perfil);

signals:
    void leido(const m908::Config &config);
    void escrito(const m908::Config &config);
    void perfilEnUso(int perfil);
};

class ServicioMouseCompx : public Servicio
{
    Q_OBJECT

public:
    using Servicio::Servicio;
    void leer();
    void escribir(const compx::Config &nueva);
    void pedirBateria();            // no cuenta como «ocupado» y, si el mouse duerme, no avisa nada

signals:
    void leido(const compx::Config &config);
    void escrito(const compx::Config &config);
    void escrituraCortada();        // falló con algo ya mandado: no se sabe cómo quedó el mouse (después llega «fallo»)
    void bateria(const compx::Bateria &bateria);
};

class ServicioTeclado : public Servicio
{
    Q_OBJECT

public:
    explicit ServicioTeclado(Origen origen, QObject *parent = nullptr);
    ~ServicioTeclado() override;
    void leer();
    void escribir(const evision::Estado &estado, const evision::Estado &anterior);
    // Vista previa sin grabar; con un arreglo vacío el teclado vuelve a su efecto
    void mostrar(const QByteArray &colores);

signals:
    void leido(const evision::Estado &estado);
    void escrito(const evision::Estado &estado);

private:
    struct Vista;                   // solo se usa en el hilo del dispositivo
    std::shared_ptr<Vista> vista_;
};
