#include "audio.h"

#include <QProcessEnvironment>
#include <QTimer>

#include <csignal>
#include <sys/prctl.h>

using namespace auriculares;

namespace {

constexpr int HZ = 16000;       // alcanza para la voz, y es lo que da el micrófono por el receptor
constexpr int BYTES_GRABACION = Audio::SEGUNDOS * HZ * 2;
const QStringList FORMATO{QStringLiteral("--raw"), QStringLiteral("--format=s16le"), QStringLiteral("--rate=%1").arg(HZ), QStringLiteral("--channels=1")};

QProcess *proceso(QObject *padre)
{
    auto *p = new QProcess(padre);
    QProcessEnvironment entorno = QProcessEnvironment::systemEnvironment();
    entorno.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));    // los avisos de pactl cambian con el idioma; sin UTF-8, no acepta «Periféricos»
    p->setProcessEnvironment(entorno);
    // Si la app se corta de golpe, que no quede nadie escuchando el micrófono
    p->setChildProcessModifier([] { ::prctl(PR_SET_PDEATHSIG, SIGTERM); });
    return p;
}

void cortar(QProcess *p)
{
    if (p->state() == QProcess::NotRunning)
        return;
    p->terminate();
    if (!p->waitForFinished(500)) {
        p->kill();
        p->waitForFinished(500);
    }
}

} // namespace

void Audio::ponerEstado(const Estado &estado)
{
    if (estado == estado_)
        return;
    estado_ = estado;
    emit cambio();
}

AudioPactl::AudioPactl(QObject *parent)
    : Audio(parent), avisos_(proceso(this)), captura_(proceso(this)), reproduccion_(proceso(this)), retorno_(proceso(this)), pausa_(new QTimer(this))
{
    pausa_->setSingleShot(true);
    pausa_->setInterval(100);           // los cambios vienen de a varios avisos juntos
    connect(pausa_, &QTimer::timeout, this, &AudioPactl::actualizar);

    connect(avisos_, &QProcess::readyReadStandardOutput, this, [this] {
        while (avisos_->canReadLine())
            if (interesa(avisos_->readLine()))
                pausa_->start();
    });
    // Si el servicio de sonido se reinicia, se vuelve a escuchar
    connect(avisos_, &QProcess::finished, this, [this] { QTimer::singleShot(3000, this, &AudioPactl::avisos); });
    connect(captura_, &QProcess::readyReadStandardOutput, this, &AudioPactl::llegoSonido);
    const auto sinCaptura = [this] {
        if (!midiendo_ && grabacion_ != Grabacion::Grabando)
            return;             // se cortó porque ya no hacía falta
        midiendo_ = false;
        ponerGrabacion(Grabacion::Nada);
        emit fallo(QStringLiteral("No se pudo usar el micrófono. %1").arg(QString::fromUtf8(captura_->readAllStandardError()).trimmed()).trimmed());
    };
    connect(captura_, &QProcess::finished, this, sinCaptura);
    connect(captura_, &QProcess::errorOccurred, this, [sinCaptura](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            sinCaptura();
    });
    connect(reproduccion_, &QProcess::finished, this, [this] { ponerGrabacion(Grabacion::Nada); });
    connect(retorno_, &QProcess::stateChanged, this, [this](QProcess::ProcessState s) {
        if (s != QProcess::Starting)
            emit escucharseCambiado(s == QProcess::Running);
    });
    connect(retorno_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            emit fallo(QStringLiteral("Falta pw-loopback: viene en el paquete pipewire-audio."));
    });
    avisos();
}

AudioPactl::~AudioPactl()
{
    for (QProcess *p : {avisos_, captura_, reproduccion_, retorno_}) {
        p->disconnect(this);
        cortar(p);
    }
}

void AudioPactl::avisos()
{
    avisos_->start(QStringLiteral("pactl"), {QStringLiteral("subscribe")});
    actualizar();
}

void AudioPactl::correr(const QStringList &argumentos, std::function<void(bool, const QByteArray &)> alTerminar)
{
    QProcess *p = proceso(this);
    connect(p, &QProcess::finished, this, [p, alTerminar](int codigo, QProcess::ExitStatus como) {
        p->deleteLater();
        if (alTerminar)
            alTerminar(codigo == 0 && como == QProcess::NormalExit, p->readAllStandardOutput());
    });
    connect(p, &QProcess::errorOccurred, this, [this, p, alTerminar](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart)
            return;             // los demás también terminan con finished
        p->deleteLater();
        emit fallo(QStringLiteral("Falta pactl: viene en el paquete libpulse."));
        if (alTerminar)
            alTerminar(false, {});
    });
    p->start(QStringLiteral("pactl"), argumentos);
}

void AudioPactl::actualizar()
{
    if (faltan_ > 0) {
        otraVez_ = true;
        return;
    }
    const QString json = QStringLiteral("json"), f = QStringLiteral("-f"), lista = QStringLiteral("list");
    const QList<QStringList> consultas{{f, json, lista, QStringLiteral("sinks")}, {f, json, lista, QStringLiteral("sources")}, {f, json, QStringLiteral("info")}};
    faltan_ = int(consultas.size());
    for (int i = 0; i < consultas.size(); ++i) {
        correr(consultas.at(i), [this, i](bool bien, const QByteArray &salida) {
            respuestas_[i] = bien ? salida : QByteArray();
            if (--faltan_ > 0)
                return;
            ponerEstado(interpretar(respuestas_[0], respuestas_[1], respuestas_[2]));
            // Al pasar de cable a receptor cambian los nombres: lo que estaba usando el micrófono se corta
            if (!microfonoEnUso_.isEmpty() && estado_.microfono.nombre != microfonoEnUso_) {
                midiendo_ = false;
                if (grabacion_ == Grabacion::Grabando)
                    ponerGrabacion(Grabacion::Nada);
                escucharse(false);
                cortar(captura_);
                microfonoEnUso_.clear();
            }
            if (otraVez_) {
                otraVez_ = false;
                actualizar();
            }
        });
    }
}

void AudioPactl::ponerVolumen(Destino destino, int porcentaje)
{
    pendiente_[destino] = porcentaje;
    if (!mandando_[destino])
        mandarVolumen(destino);
}

void AudioPactl::mandarVolumen(Destino destino)
{
    if (pendiente_[destino] < 0 || !canal(destino).esta())
        return;
    const QString valor = QStringLiteral("%1%").arg(pendiente_[destino]);
    pendiente_[destino] = -1;
    mandando_[destino] = true;
    correr({destino == Salida ? QStringLiteral("set-sink-volume") : QStringLiteral("set-source-volume"), canal(destino).nombre, valor}, [this, destino](bool, const QByteArray &) {
        mandando_[destino] = false;
        mandarVolumen(destino);         // el que se pidió mientras tanto, si hay
    });
}

void AudioPactl::silenciar(Destino destino, bool si)
{
    if (canal(destino).esta())
        correr({destino == Salida ? QStringLiteral("set-sink-mute") : QStringLiteral("set-source-mute"), canal(destino).nombre, si ? QStringLiteral("1") : QStringLiteral("0")});
}

void AudioPactl::usarComoPrincipal(Destino destino)
{
    if (canal(destino).esta())
        correr({destino == Salida ? QStringLiteral("set-default-sink") : QStringLiteral("set-default-source"), canal(destino).nombre});
}

void AudioPactl::medir(bool si)
{
    midiendo_ = si;
    capturar();
}

void AudioPactl::capturar()
{
    const bool hace_falta = (midiendo_ || grabacion_ == Grabacion::Grabando) && estado_.microfono.esta();
    if (!hace_falta) {
        cortar(captura_);
    } else if (captura_->state() == QProcess::NotRunning) {
        microfonoEnUso_ = estado_.microfono.nombre;
        captura_->start(QStringLiteral("parec"), QStringList{QStringLiteral("--device=%1").arg(microfonoEnUso_), QStringLiteral("--latency-msec=40"),
                                                             QStringLiteral("--client-name=Periféricos")} + FORMATO);
    }
}

void AudioPactl::llegoSonido()
{
    const QByteArray trozo = captura_->readAllStandardOutput();
    if (midiendo_ || grabacion_ == Grabacion::Grabando)
        emit nivel(picoDb(trozo));
    if (grabacion_ != Grabacion::Grabando)
        return;
    grabado_ += trozo;
    if (grabado_.size() >= BYTES_GRABACION)
        reproducir();
}

void AudioPactl::grabarYReproducir()
{
    if (grabacion_ != Grabacion::Nada || !estado_.microfono.esta() || !estado_.salida.esta())
        return;
    grabado_.clear();
    ponerGrabacion(Grabacion::Grabando);
    capturar();
}

void AudioPactl::reproducir()
{
    ponerGrabacion(Grabacion::Reproduciendo);
    capturar();
    reproduccion_->start(QStringLiteral("pacat"), QStringList{QStringLiteral("--playback"), QStringLiteral("--device=%1").arg(estado_.salida.nombre),
                                                              QStringLiteral("--client-name=Periféricos")} + FORMATO);
    if (!reproduccion_->waitForStarted(1000)) {
        ponerGrabacion(Grabacion::Nada);
        return;
    }
    reproduccion_->write(grabado_.left(BYTES_GRABACION));
    reproduccion_->closeWriteChannel();
    grabado_.clear();
}

void AudioPactl::ponerGrabacion(Grabacion g)
{
    if (g == grabacion_)
        return;
    grabacion_ = g;
    emit grabacionCambiada(g);
}

void AudioPactl::escucharse(bool si)
{
    if (!si) {
        cortar(retorno_);
    } else if (retorno_->state() == QProcess::NotRunning && estado_.microfono.esta() && estado_.salida.esta()) {
        microfonoEnUso_ = estado_.microfono.nombre;
        retorno_->start(QStringLiteral("pw-loopback"), {QStringLiteral("--name"), QStringLiteral("perifericos-escucharse"),
                                                        QStringLiteral("--capture"), microfonoEnUso_,
                                                        QStringLiteral("--playback"), estado_.salida.nombre,
                                                        QStringLiteral("--channels"), QStringLiteral("1"),
                                                        QStringLiteral("--channel-map"), QStringLiteral("[ MONO ]"),
                                                        QStringLiteral("--latency"), QStringLiteral("10")});
    }
}

AudioSimulado::AudioSimulado(QObject *parent) : Audio(parent), reloj_(new QTimer(this))
{
    reloj_->setInterval(50);
    connect(reloj_, &QTimer::timeout, this, [this] {
        static constexpr double DB[]{-42, -30, -21, -16, -13, -15, -22, -18, -12, -17, -28, -38};
        emit nivel(DB[size_t(paso_++) % std::size(DB)]);
    });
    conectar(Modo::Receptor);
}

void AudioSimulado::conectar(Modo modo)
{
    Estado e;
    e.modo = modo;
    if (modo != Modo::Desconectados) {
        e.salida = {QStringLiteral("salida-simulada"), 30, false, true};
        e.microfono = {QStringLiteral("microfono-simulado"), 100, false, true};
    } else {
        medir(false);
        escucharse(false);
    }
    ponerEstado(e);
}

void AudioSimulado::ponerVolumen(Destino destino, int porcentaje)
{
    canal(destino).volumen = porcentaje;
    emit cambio();
}

void AudioSimulado::silenciar(Destino destino, bool si)
{
    canal(destino).silencio = si;
    emit cambio();
}

void AudioSimulado::usarComoPrincipal(Destino destino)
{
    canal(destino).principal = true;
    emit cambio();
}

void AudioSimulado::medir(bool si) { si ? reloj_->start() : reloj_->stop(); }

void AudioSimulado::grabarYReproducir()
{
    emit grabacionCambiada(Grabacion::Grabando);
    QTimer::singleShot(200, this, [this] { emit grabacionCambiada(Grabacion::Reproduciendo); });
    QTimer::singleShot(400, this, [this] { emit grabacionCambiada(Grabacion::Nada); });
}

void AudioSimulado::escucharse(bool si) { emit escucharseCambiado(si); }
