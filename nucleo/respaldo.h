// Configuraciones guardadas en archivos .json: las que se exportan a mano y la copia que se hace sola antes
// de escribir por primera vez en cada dispositivo.
#pragma once

#include "mouse_compx.h"
#include "mouse_m908.h"
#include "teclado_evision.h"

#include <QString>

namespace respaldo {

QByteArray aJson(const m908::Config &config);
QByteArray aJson(const compx::Config &config);
QByteArray aJson(const evision::Estado &estado);
// false = no es un archivo de ese dispositivo o está dañado («error» dice qué pasó); no toca lo que recibe
bool desdeJson(const QByteArray &json, m908::Config &config, QString *error);
bool desdeJson(const QByteArray &json, compx::Config &config, QString *error);
bool desdeJson(const QByteArray &json, evision::Estado &estado, QString *error);

bool guardar(const QString &ruta, const QByteArray &json, QString *error);
QString carpeta();                              // ~/.local/share/perifericos/respaldos
// Guarda la copia en carpeta() con la fecha en el nombre. Devuelve la ruta (vacía = no se pudo)
QString guardarCopia(const QString &dispositivo, const QByteArray &json, QString *error);

} // namespace respaldo
