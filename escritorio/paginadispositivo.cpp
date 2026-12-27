#include "paginadispositivo.h"

#include "Piezas.h"
#include "piezas.h"
#include "respaldo.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

PaginaDispositivo::PaginaDispositivo(const QString &titulo, const QString &queEs, const QString &icono, Servicio *servicio, QWidget *parent)
    : QWidget(parent), servicio_(servicio), queEs_(queEs), enchufe_(QStringLiteral("el %1").arg(queEs)), chip_(new QLabel), dato_(new QLabel), nota_(new QLabel), pila_(new QStackedWidget),
      vacio_(new tema::EstadoVacio(icono, QStringLiteral("No está conectado"), QStringLiteral("Buscando…"), QStringLiteral("Volver a intentar"))), progreso_(new QProgressBar),
      espera_(new QWidget), barra_(new QWidget), menu_(new QMenu(this))
{
    auto *nombre = new QLabel(titulo);
    nombre->setProperty("titulo", true);
    archivo_ = new QPushButton(tema::icono(QStringLiteral("respaldo")), QStringLiteral(" Configuración"));
    menu_->addAction(QStringLiteral("Guardar en un archivo…"), this, &PaginaDispositivo::guardarArchivo);
    menu_->addAction(QStringLiteral("Abrir un archivo…"), this, [this] { abrirArchivo(QDir::homePath()); });
    menu_->addAction(QStringLiteral("Abrir una copia automática…"), this, [this] { abrirArchivo(respaldo::carpeta()); });
    menu_->addSeparator();
    menu_->addAction(QStringLiteral("Volver a leer el %1").arg(queEs), this, [this] { pedirLectura(); });
    archivo_->setMenu(menu_);
    auto *encabezado = new QHBoxLayout;
    encabezado->addWidget(nombre);
    encabezado->addSpacing(8);
    encabezado->addWidget(chip_, 0, Qt::AlignVCenter);
    encabezado->addWidget(dato_, 0, Qt::AlignVCenter);
    dato_->hide();
    encabezado->addStretch();
    encabezado->addWidget(archivo_);

    auto *capaEspera = new QVBoxLayout(espera_);
    progreso_->setFixedWidth(280);
    progreso_->setTextVisible(false);
    auto *textoEspera = etiquetaGris(QStringLiteral("Leyendo el %1…").arg(queEs));
    textoEspera->setAlignment(Qt::AlignCenter);
    capaEspera->addStretch();
    capaEspera->addWidget(textoEspera);
    capaEspera->addWidget(progreso_, 0, Qt::AlignHCenter);
    capaEspera->addStretch();
    pila_->addWidget(vacio_);
    pila_->addWidget(espera_);

    aplicar_ = new QPushButton(QStringLiteral("Aplicar"));
    aplicar_->setObjectName(QStringLiteral("aplicar"));
    tema::marcarPrimario(aplicar_);
    descartar_ = new QPushButton(QStringLiteral("Descartar"));
    descartar_->setObjectName(QStringLiteral("descartar"));
    nota_->setWordWrap(true);
    auto *capaBarra = new QHBoxLayout(barra_);
    capaBarra->setContentsMargins(0, 0, 0, 0);
    capaBarra->addWidget(nota_, 1);
    capaBarra->addWidget(descartar_);
    capaBarra->addWidget(aplicar_);

    auto *capa = new QVBoxLayout(this);
    capa->setContentsMargins(0, 0, 0, 0);
    capa->setSpacing(14);
    capa->addLayout(encabezado);
    capa->addWidget(pila_, 1);
    capa->addWidget(barra_);

    connect(aplicar_, &QPushButton::clicked, this, [this] { aplicar(); });
    connect(descartar_, &QPushButton::clicked, this, [this] { descartar(); });
    connect(vacio_, &tema::EstadoVacio::accion, this, [this] {
        servicio_->revisarConexion();
        mostrarConexion();
        if (servicio_->conexion() == Conexion::Conectado)
            pedirLectura();
    });
    connect(servicio_, &Servicio::conexionCambiada, this, [this](Conexion c) {
        if (c == Conexion::Conectado && !hayDatos_)
            pedirLectura();
        mostrarConexion();
    });
    connect(servicio_, &Servicio::ocupadoCambiado, this, [this] {
        progreso_->setRange(0, 0);
        mostrarConexion();
    });
    connect(servicio_, &Servicio::avance, this, [this](int hecho, int total) {
        progreso_->setRange(0, total);
        progreso_->setValue(hecho);
        if (hayDatos_)
            nota_->setText(QStringLiteral("Hablando con el %1… %2 %").arg(queEs_).arg(100 * hecho / qMax(1, total)));
    });
    connect(servicio_, &Servicio::fallo, this, [this](const QString &error) {
        if (hayDatos_) {
            tema::avisar(this, error, tema::Estado::Error);
        } else {
            vacio_->setTextos(QStringLiteral("No se pudo leer el %1").arg(queEs_), error);
            pila_->setCurrentWidget(vacio_);
        }
    });
}

void PaginaDispositivo::ponerContenido(QWidget *contenido)
{
    contenido_ = contenido;
    pila_->addWidget(contenido);
}

void PaginaDispositivo::iniciar()
{
    mostrarConexion();
    // Cuando la ventana ya está armada, para que las señales encuentren todo conectado
    QTimer::singleShot(0, this, [this] {
        if (servicio_->conexion() == Conexion::Conectado)
            pedirLectura();
    });
}

void PaginaDispositivo::leido()
{
    hayDatos_ = true;
    mostrarConexion();
}

void PaginaDispositivo::mostrarConexion()
{
    const Conexion c = servicio_->conexion();
    if (c == Conexion::Conectado) {
        chip_->setText(QStringLiteral("Conectado"));
        tema::marcarChip(chip_, tema::Estado::Ok);
    } else if (c == Conexion::SinPermiso) {
        chip_->setText(QStringLiteral("Falta permiso"));
        tema::marcarChip(chip_, tema::Estado::Aviso);
        vacio_->setTextos(QStringLiteral("Falta permiso para configurar el %1").arg(queEs_),
                          QStringLiteral("El paquete de Periféricos trae la regla que lo da. Si lo acabás de instalar, "
                                         "desenchufá %1 y volvé a enchufarlo.").arg(enchufe_));
    } else {
        chip_->setText(QStringLiteral("Desconectado"));
        tema::marcarChip(chip_, tema::Estado::Neutro);
        vacio_->setTextos(QStringLiteral("No está conectado"),
                          QStringLiteral("Enchufá %1 por USB: aparece solo.").arg(enchufe_));
    }
    // Con datos ya leídos se sigue viendo lo que había aunque se desenchufe: los cambios no se pierden
    if (hayDatos_ && contenido_)
        pila_->setCurrentWidget(contenido_);
    else if (c == Conexion::Conectado && servicio_->ocupado())
        pila_->setCurrentWidget(espera_);
    else if (c != Conexion::Conectado)
        pila_->setCurrentWidget(vacio_);
    actualizarBarra();
}

void PaginaDispositivo::mostrarDato(const QString &texto, bool aviso)
{
    dato_->setText(texto);
    dato_->setVisible(!texto.isEmpty());
    tema::marcarChip(dato_, aviso ? tema::Estado::Aviso : tema::Estado::Neutro);
}

void PaginaDispositivo::avisarProblema(const QString &texto)
{
    problema_ = texto;
}

void PaginaDispositivo::actualizarBarra()
{
    barra_->setVisible(hayDatos_);
    archivo_->setEnabled(hayDatos_ && !servicio_->ocupado());
    if (!hayDatos_)
        return;
    const bool libre = !servicio_->ocupado() && servicio_->conexion() == Conexion::Conectado;
    const bool cambios = hayCambios();
    contenido_->setEnabled(!servicio_->ocupado());
    aplicar_->setEnabled(libre && cambios && problema_.isEmpty());
    descartar_->setEnabled(!servicio_->ocupado() && cambios);
    if (!problema_.isEmpty())
        tema::mostrarEstado(nota_, problema_, tema::Estado::Error);
    else
        tema::mostrarEstado(nota_, cambios ? QStringLiteral("Hay cambios sin aplicar.") : QString(), tema::Estado::Aviso);
}

bool PaginaDispositivo::asegurarCopia(const QString &dispositivo, const QByteArray &json)
{
    if (copiaHecha_)
        return true;
    QString error;
    copiaHecha_ = !respaldo::guardarCopia(dispositivo, json, &error).isEmpty();
    if (!copiaHecha_)
        QMessageBox::warning(this, QStringLiteral("Periféricos"),
                             QStringLiteral("No se cambió nada: antes hay que guardar una copia de la configuración actual y no se pudo.\n\n%1").arg(error));
    return copiaHecha_;
}

void PaginaDispositivo::abrirArchivo(const QString &carpeta)
{
    const QString ruta = QFileDialog::getOpenFileName(this, QStringLiteral("Abrir configuración"), carpeta,
                                                      QStringLiteral("Configuración de Periféricos (*.json)"));
    if (ruta.isEmpty())
        return;
    QFile archivo(ruta);
    QString error;
    if (!archivo.open(QIODevice::ReadOnly))
        error = archivo.errorString();
    else if (importar(archivo.readAll(), &error))
        return tema::avisar(this, QStringLiteral("Configuración abierta. Revisala y tocá Aplicar."), tema::Estado::Ok);
    QMessageBox::warning(this, QStringLiteral("Periféricos"), QStringLiteral("No se pudo abrir la configuración.\n\n%1").arg(error));
}

void PaginaDispositivo::guardarArchivo()
{
    const QString ruta = QFileDialog::getSaveFileName(this, QStringLiteral("Guardar configuración"),
                                                      QDir::homePath() + QStringLiteral("/%1.json").arg(queEs_),
                                                      QStringLiteral("Configuración de Periféricos (*.json)"));
    if (ruta.isEmpty())
        return;
    QString error;
    if (respaldo::guardar(ruta, exportar(), &error))
        tema::avisar(this, QStringLiteral("Configuración guardada."), tema::Estado::Ok);
    else
        QMessageBox::warning(this, QStringLiteral("Periféricos"), QStringLiteral("No se pudo guardar.\n\n%1").arg(error));
}
