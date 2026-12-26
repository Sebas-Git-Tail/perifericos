// Conversación con un dispositivo HID por /dev/hidraw*. No hace falta soltar el driver del kernel: el
// mouse y el teclado siguen andando mientras se los configura.
//
// CanalHid es la interfaz; CanalHidraw es el dispositivo real y simulado.h trae uno de mentira para las
// pruebas y para «perifericos --simular».
#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

class CanalHid
{
public:
    virtual ~CanalHid() = default;

    // Reportes «feature» (control): datos[0] es el número de reporte
    virtual bool ponerFeature(const QByteArray &datos) = 0;
    virtual QByteArray leerFeature(quint8 reporte, int largo) = 0;   // vacío = falló

    // Reportes de entrada y salida
    virtual bool escribir(const QByteArray &datos) = 0;
    virtual QByteArray leer(int milisegundos) = 0;                   // vacío = no llegó nada a tiempo

    virtual QString error() const = 0;                              // por qué falló lo último
};

struct DispositivoHid
{
    QString ruta;        // /dev/hidrawN
    QString nombre;      // como se presenta por USB
    bool accesible = false;
};

// El hidraw de ese vendedor y producto cuya interfaz de configuración usa la página de uso «pagina»
// (0xFFA0 en el mouse, 0xFF1C en el teclado). Un mismo aparato tiene varios hidraw.
std::optional<DispositivoHid> buscarHid(quint16 vendedor, quint16 producto, quint16 pagina,
                                        const QString &raizSys = QStringLiteral("/sys/class/hidraw"),
                                        const QString &raizDev = QStringLiteral("/dev"));

class CanalHidraw : public CanalHid
{
public:
    explicit CanalHidraw(const QString &ruta);
    ~CanalHidraw() override;
    CanalHidraw(const CanalHidraw &) = delete;
    CanalHidraw &operator=(const CanalHidraw &) = delete;

    bool abierto() const { return fd_ >= 0; }
    bool ponerFeature(const QByteArray &datos) override;
    QByteArray leerFeature(quint8 reporte, int largo) override;
    bool escribir(const QByteArray &datos) override;
    QByteArray leer(int milisegundos) override;
    QString error() const override { return error_; }

private:
    void anotarError(const char *que);

    int fd_ = -1;
    QString error_;
};
