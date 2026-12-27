// Redragon H510-PRO: cómo están conectados y cómo está su sonido, a partir de lo que cuenta «pactl -f json».
// Los auriculares no informan batería, luces ni 7.1 por USB, y su canal HID propio no está documentado: no se usa.
#pragma once

#include <QByteArray>
#include <QString>

namespace auriculares {

enum class Modo { Desconectados, Cable, Receptor, Bluetooth };

struct Canal
{
    QString nombre;             // el del sistema de sonido; vacío = no está (por Bluetooth puede faltar el micrófono)
    int volumen = 0;            // en %, el del canal más fuerte
    bool silencio = false;
    bool principal = false;     // es el que usan los programas

    bool esta() const { return !nombre.isEmpty(); }
    bool operator==(const Canal &o) const
    {
        return nombre == o.nombre && volumen == o.volumen && silencio == o.silencio && principal == o.principal;
    }
};

struct Estado
{
    Modo modo = Modo::Desconectados;
    Canal salida, microfono;

    bool operator==(const Estado &o) const { return modo == o.modo && salida == o.salida && microfono == o.microfono; }
};

// Las respuestas de «pactl -f json list sinks», «… list sources» y «… info»
Estado interpretar(const QByteArray &salidas, const QByteArray &entradas, const QByteArray &info);

// Un renglón de «pactl subscribe»: ¿puede haber cambiado algo de lo que se muestra?
bool interesa(const QByteArray &aviso);

// Pico de un trozo de sonido (16 bits, mono) en dB: 0 = lo máximo, SILENCIO_DB = nada
constexpr double SILENCIO_DB = -60;
double picoDb(const QByteArray &muestras);

} // namespace auriculares
