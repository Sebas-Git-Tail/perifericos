#include "servicios.h"

#include <QTimer>

namespace {
constexpr int REVISAR_MS = 2000;
constexpr int REFRESCO_MS = 120;        // sin nada nuevo en ~200 ms, el teclado corta la vista previa
}

Origen Origen::real(quint16 vendedor, const QList<quint16> &productos, quint16 pagina)
{
    const auto buscar = [=]() -> std::optional<DispositivoHid> {
        for (quint16 producto : productos)
            if (const auto d = buscarHid(vendedor, producto, pagina))
                return d;
        return std::nullopt;
    };
    Origen o;
    o.conexion = [=] {
        const auto d = buscar();
        return !d ? Conexion::NoConectado : d->accesible ? Conexion::Conectado : Conexion::SinPermiso;
    };
    o.abrir = [=](QString *error) -> std::shared_ptr<CanalHid> {
        const auto d = buscar();
        if (!d) {
            *error = QStringLiteral("El dispositivo no está conectado.");
            return nullptr;
        }
        auto canal = std::make_shared<CanalHidraw>(d->ruta);
        if (!canal->abierto()) {
            *error = canal->error();
            return nullptr;
        }
        return canal;
    };
    return o;
}

Origen Origen::simulado(std::shared_ptr<CanalHid> canal)
{
    return {[] { return Conexion::Conectado; }, [canal](QString *) { return canal; }};
}

Servicio::Servicio(Origen origen, QObject *parent)
    : QObject(parent), origen_(std::move(origen)), trabajador_(new QObject), reloj_(new QTimer(this))
{
    trabajador_->moveToThread(&hilo_);
    connect(&hilo_, &QThread::finished, trabajador_, &QObject::deleteLater);
    hilo_.start();
    conexion_ = origen_.conexion();
    connect(reloj_, &QTimer::timeout, this, &Servicio::revisarConexion);
    reloj_->start(REVISAR_MS);
}

Servicio::~Servicio()
{
    hilo_.quit();
    hilo_.wait();
}

void Servicio::revisarConexion()
{
    const Conexion nueva = origen_.conexion();
    if (nueva == conexion_)
        return;
    conexion_ = nueva;
    emit conexionCambiada(nueva);
}

void Servicio::hacer(Tarea tarea, std::function<void()> alTerminar)
{
    if (ocupado_)
        return;
    ocupado_ = true;
    emit ocupadoCambiado(true);
    QMetaObject::invokeMethod(trabajador_, [this, tarea = std::move(tarea), alTerminar = std::move(alTerminar)] {
        QString error;
        const std::shared_ptr<CanalHid> canal = origen_.abrir(&error);
        const bool bien = canal && tarea(*canal, error);
        QMetaObject::invokeMethod(this, [this, bien, error, alTerminar] {
            ocupado_ = false;
            emit ocupadoCambiado(false);
            if (bien) {
                alTerminar();
            } else {
                revisarConexion();
                emit fallo(error);
            }
        });
    });
}

m908::Avance Servicio::informador()
{
    return [this](int hecho, int total) {
        QMetaObject::invokeMethod(this, [this, hecho, total] { emit avance(hecho, total); });
    };
}

void ServicioMouse::leer(const m908::Config &base)
{
    auto config = std::make_shared<m908::Config>(base);
    hacer([config, informar = informador()](CanalHid &canal, QString &error) {
        m908::Mouse mouse(canal);
        const bool bien = mouse.leer(*config, informar);
        error = mouse.error();
        return bien;
    }, [this, config] { emit leido(*config); });
}

void ServicioMouse::escribir(const m908::Config &config, const QList<int> &macros)
{
    hacer([config, macros, informar = informador()](CanalHid &canal, QString &error) {
        m908::Mouse mouse(canal);
        const bool bien = mouse.escribir(config, macros, informar);
        error = mouse.error();
        return bien;
    }, [this, config] { emit escrito(config); });
}

void ServicioMouse::usarPerfil(int perfil)
{
    hacer([perfil](CanalHid &canal, QString &error) {
        m908::Mouse mouse(canal);
        const bool bien = mouse.usarPerfil(perfil);
        error = mouse.error();
        return bien;
    }, [this, perfil] { emit perfilEnUso(perfil); });
}

void ServicioMouseCompx::leer()
{
    auto config = std::make_shared<compx::Config>();
    hacer([config, informar = informador()](CanalHid &canal, QString &error) {
        compx::Mouse mouse(canal);
        const bool bien = mouse.leer(*config, informar);
        error = mouse.error();
        return bien;
    }, [this, config] { emit leido(*config); });
}

void ServicioMouseCompx::escribir(const compx::Config &nueva)
{
    hacer([this, nueva, informar = informador()](CanalHid &canal, QString &error) {
        compx::Mouse mouse(canal);
        const bool bien = mouse.escribir(nueva, informar);
        error = mouse.error();
        if (!bien && mouse.escribioAlgo())
            QMetaObject::invokeMethod(this, [this] { emit escrituraCortada(); });
        return bien;
    }, [this, nueva] { emit escrito(nueva); });
}

void ServicioMouseCompx::pedirBateria()
{
    QMetaObject::invokeMethod(trabajador_, [this] {
        QString error;
        const std::shared_ptr<CanalHid> canal = origen_.abrir(&error);
        compx::Bateria b;
        if (canal && compx::Mouse(*canal).leerBateria(b))
            QMetaObject::invokeMethod(this, [this, b] { emit bateria(b); });
    });
}

struct ServicioTeclado::Vista
{
    std::shared_ptr<CanalHid> canal;
    QByteArray colores;             // lo que se está mostrando
    QTimer *reloj = nullptr;

    void cortar()
    {
        if (canal && !colores.isEmpty())
            evision::Teclado(*canal).dejarDeMostrar();
        canal.reset();
        colores.clear();
        if (reloj)
            reloj->stop();
    }
};

ServicioTeclado::ServicioTeclado(Origen origen, QObject *parent)
    : Servicio(std::move(origen), parent), vista_(std::make_shared<Vista>())
{
    QMetaObject::invokeMethod(trabajador_, [vista = vista_, trabajador = trabajador_] {
        vista->reloj = new QTimer(trabajador);
        vista->reloj->setInterval(REFRESCO_MS);
        QObject::connect(vista->reloj, &QTimer::timeout, trabajador, [vista] {
            if (!vista->canal || !evision::Teclado(*vista->canal).mostrar(vista->colores, vista->colores))
                vista->cortar();
        });
    });
}

ServicioTeclado::~ServicioTeclado()
{
    // Antes de que se detenga el hilo: el teclado vuelve a su efecto
    QMetaObject::invokeMethod(trabajador_, [vista = vista_] { vista->cortar(); }, Qt::BlockingQueuedConnection);
}

void ServicioTeclado::leer()
{
    auto estado = std::make_shared<evision::Estado>();
    hacer([estado](CanalHid &canal, QString &error) {
        evision::Teclado teclado(canal);
        const bool bien = teclado.leer(*estado);
        error = teclado.error();
        return bien;
    }, [this, estado] { emit leido(*estado); });
}

void ServicioTeclado::escribir(const evision::Estado &estado, const evision::Estado &anterior)
{
    hacer([estado, anterior, vista = vista_](CanalHid &canal, QString &error) {
        vista->cortar();
        evision::Teclado teclado(canal);
        const bool bien = teclado.escribir(estado, anterior);
        error = teclado.error();
        return bien;
    }, [this, estado] { emit escrito(estado); });
}

void ServicioTeclado::mostrar(const QByteArray &colores)
{
    QMetaObject::invokeMethod(trabajador_, [this, colores, vista = vista_] {
        if (colores.isEmpty()) {
            vista->cortar();
            return;
        }
        QString error;
        if (!vista->canal)
            vista->canal = origen_.abrir(&error);
        if (vista->canal) {
            evision::Teclado teclado(*vista->canal);
            if (teclado.mostrar(colores, vista->colores)) {
                vista->colores = colores;
                vista->reloj->start();
                return;
            }
            error = teclado.error();
        }
        vista->cortar();
        QMetaObject::invokeMethod(this, [this, error] {
            revisarConexion();
            emit fallo(error);
        });
    });
}
