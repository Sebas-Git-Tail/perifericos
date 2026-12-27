// El sonido de los auriculares. AudioPactl usa las órdenes de PipeWire/PulseAudio; AudioSimulado no toca nada.
#pragma once

#include "auriculares.h"

#include <QObject>
#include <QProcess>
#include <QStringList>

#include <functional>

class QTimer;

class Audio : public QObject
{
    Q_OBJECT

public:
    enum Destino { Salida, Microfono };
    enum class Grabacion { Nada, Grabando, Reproduciendo };
    static constexpr int SEGUNDOS = 5;

    using QObject::QObject;
    const auriculares::Estado &estado() const { return estado_; }

    virtual void actualizar() = 0;
    virtual void ponerVolumen(Destino destino, int porcentaje) = 0;
    virtual void silenciar(Destino destino, bool si) = 0;
    virtual void usarComoPrincipal(Destino destino) = 0;
    virtual void medir(bool si) = 0;            // emite nivel() mientras esté prendido
    virtual void grabarYReproducir() = 0;       // unos segundos, solo en la memoria: no se guarda en ningún archivo
    virtual void escucharse(bool si) = 0;

signals:
    void cambio();
    void nivel(double db);
    void grabacionCambiada(Audio::Grabacion grabacion);
    void escucharseCambiado(bool si);           // también si se cortó solo
    void fallo(const QString &error);

protected:
    void ponerEstado(const auriculares::Estado &estado);
    auriculares::Estado estado_;
};

class AudioPactl : public Audio
{
    Q_OBJECT

public:
    explicit AudioPactl(QObject *parent = nullptr);
    ~AudioPactl() override;

    void actualizar() override;
    void ponerVolumen(Destino destino, int porcentaje) override;
    void silenciar(Destino destino, bool si) override;
    void usarComoPrincipal(Destino destino) override;
    void medir(bool si) override;
    void grabarYReproducir() override;
    void escucharse(bool si) override;

private:
    const auriculares::Canal &canal(Destino destino) const { return destino == Salida ? estado_.salida : estado_.microfono; }
    void correr(const QStringList &argumentos, std::function<void(bool, const QByteArray &)> alTerminar = {});
    void avisos();
    void capturar();                    // prende o apaga la captura según si hace falta
    void llegoSonido();
    void reproducir();
    void ponerGrabacion(Grabacion g);
    void mandarVolumen(Destino destino);

    QProcess *avisos_, *captura_, *reproduccion_, *retorno_;
    QTimer *pausa_;
    int faltan_ = 0;                    // respuestas que faltan de la consulta en curso
    bool otraVez_ = false;              // cambió algo mientras se consultaba
    QByteArray respuestas_[3];
    int pendiente_[2] = {-1, -1};       // el último volumen pedido que falta mandar
    bool mandando_[2] = {false, false};
    bool midiendo_ = false;
    Grabacion grabacion_ = Grabacion::Nada;
    QByteArray grabado_;
    QString microfonoEnUso_;
};

class AudioSimulado : public Audio
{
    Q_OBJECT

public:
    explicit AudioSimulado(QObject *parent = nullptr);

    void actualizar() override { emit cambio(); }
    void ponerVolumen(Destino destino, int porcentaje) override;
    void silenciar(Destino destino, bool si) override;
    void usarComoPrincipal(Destino destino) override;
    void medir(bool si) override;
    void grabarYReproducir() override;
    void escucharse(bool si) override;
    void conectar(auriculares::Modo modo);      // como si se cambiara de cable a receptor, o se desenchufara

private:
    auriculares::Canal &canal(Destino destino) { return destino == Salida ? estado_.salida : estado_.microfono; }
    QTimer *reloj_;
    int paso_ = 0;
};
