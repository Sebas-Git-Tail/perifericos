#include "canalhid.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <cerrno>
#include <cstring>

#include <fcntl.h>
#include <linux/hidraw.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace {

QByteArray leerArchivo(const QString &ruta)
{
    QFile archivo(ruta);
    return archivo.open(QIODevice::ReadOnly) ? archivo.readAll() : QByteArray();
}

} // namespace

std::optional<DispositivoHid> buscarHid(quint16 vendedor, quint16 producto, quint16 pagina,
                                        const QString &raizSys, const QString &raizDev)
{
    // HID_ID=0003:000004D9:0000FC4D
    const QByteArray id = QStringLiteral(":%1:%2").arg(vendedor, 8, 16, QLatin1Char('0'))
                              .arg(producto, 8, 16, QLatin1Char('0')).toUpper().toLatin1();
    // «Usage Page» de 16 bits en el descriptor: 06 lo hi
    QByteArray marca(3, '\x06');
    marca[1] = char(pagina & 0xff);
    marca[2] = char(pagina >> 8);

    const QStringList nombres = QDir(raizSys).entryList({QStringLiteral("hidraw*")}, QDir::AllEntries, QDir::Name);
    for (const QString &nombre : nombres) {
        const QString base = raizSys + QLatin1Char('/') + nombre + QStringLiteral("/device/");
        const QByteArray evento = leerArchivo(base + QStringLiteral("uevent"));
        if (!evento.contains(id) || !leerArchivo(base + QStringLiteral("report_descriptor")).contains(marca))
            continue;
        DispositivoHid encontrado;
        encontrado.ruta = raizDev + QLatin1Char('/') + nombre;
        for (const QByteArray &linea : evento.split('\n'))
            if (linea.startsWith("HID_NAME="))
                encontrado.nombre = QString::fromUtf8(linea.mid(9)).trimmed();
        encontrado.accesible = ::access(QFile::encodeName(encontrado.ruta).constData(), R_OK | W_OK) == 0;
        return encontrado;
    }
    return std::nullopt;
}

CanalHidraw::CanalHidraw(const QString &ruta)
{
    fd_ = ::open(QFile::encodeName(ruta).constData(), O_RDWR | O_CLOEXEC | O_NONBLOCK);
    if (fd_ < 0)
        anotarError("abrir");
}

CanalHidraw::~CanalHidraw()
{
    if (fd_ >= 0)
        ::close(fd_);
}

void CanalHidraw::anotarError(const char *que)
{
    const int codigo = errno;
    if (codigo == EACCES || codigo == EPERM)
        error_ = QStringLiteral("Falta permiso para usar el dispositivo.");
    else if (codigo == ENODEV || codigo == ENOENT || codigo == EIO)
        error_ = QStringLiteral("El dispositivo se desconectó.");
    else
        error_ = QStringLiteral("No se pudo %1: %2").arg(QString::fromUtf8(que), QString::fromLocal8Bit(std::strerror(codigo)));
}

bool CanalHidraw::ponerFeature(const QByteArray &datos)
{
    QByteArray copia = datos;     // el ioctl pide un puntero no constante
    if (::ioctl(fd_, HIDIOCSFEATURE(copia.size()), copia.data()) == copia.size())
        return true;
    anotarError("mandar la configuración");
    return false;
}

QByteArray CanalHidraw::leerFeature(quint8 reporte, int largo)
{
    QByteArray datos(largo, '\0');
    datos[0] = char(reporte);
    const int recibido = ::ioctl(fd_, HIDIOCGFEATURE(largo), datos.data());
    if (recibido <= 0) {
        anotarError("leer la configuración");
        return {};
    }
    datos.truncate(recibido);
    return datos;
}

bool CanalHidraw::escribir(const QByteArray &datos)
{
    if (::write(fd_, datos.constData(), size_t(datos.size())) == datos.size())
        return true;
    anotarError("mandar los datos");
    return false;
}

QByteArray CanalHidraw::leer(int milisegundos)
{
    pollfd espera{fd_, POLLIN, 0};
    const int listo = ::poll(&espera, 1, milisegundos);
    if (listo <= 0 || (espera.revents & (POLLERR | POLLHUP | POLLNVAL))) {
        error_ = listo == 0 ? QStringLiteral("El dispositivo no respondió.")
                            : QStringLiteral("El dispositivo se desconectó.");
        return {};
    }
    QByteArray datos(256, '\0');
    const ssize_t recibido = ::read(fd_, datos.data(), size_t(datos.size()));
    if (recibido <= 0) {
        anotarError("leer los datos");
        return {};
    }
    datos.truncate(int(recibido));
    return datos;
}
