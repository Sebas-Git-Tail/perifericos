#include "editormacros.h"

#include "Tema.h"
#include "dialogoaccion.h"
#include "piezas.h"
#include "teclas.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

using namespace m908;

namespace {

// Elegir una opción de una lista corta; devuelve su posición (-1 = canceló)
int elegirDe(QWidget *padre, const QString &titulo, const QString &texto, const QStringList &opciones)
{
    bool bien = false;
    const QString elegida = QInputDialog::getItem(padre, titulo, texto, opciones, 0, false, &bien);
    return bien ? int(opciones.indexOf(elegida)) : -1;
}

} // namespace

EditorMacros::EditorMacros(QWidget *parent)
    : QWidget(parent), lista_(new QListWidget), listaPasos_(new QListWidget), grabacion_(new QWidget), captura_(new CapturaTecla),
      espera_(new QSpinBox), nota_(etiquetaGris({}))
{
    macros_.fill(QByteArray(BYTES_MACRO, '\0'));
    lista_->setProperty("lateral", true);
    listaPasos_->setProperty("opciones", true);
    lista_->setFixedWidth(190);
    for (int i = 0; i < MACROS; ++i)
        lista_->addItem(QString());

    const auto boton = [](const QString &texto, const QString &icono) {
        auto *b = new QPushButton(tema::icono(icono), texto);
        b->setCursor(Qt::PointingHandCursor);
        return b;
    };
    grabar_ = boton(QStringLiteral("Grabar teclas"), QStringLiteral("punto"));
    grabar_->setCheckable(true);
    agregar_ = boton(QStringLiteral("Agregar"), QStringLiteral("agregar"));
    subir_ = boton({}, QStringLiteral("subir"));
    subir_->setToolTip(QStringLiteral("Subir el paso"));
    bajar_ = boton({}, QStringLiteral("descargar"));
    bajar_->setToolTip(QStringLiteral("Bajar el paso"));
    quitar_ = boton({}, QStringLiteral("borrar"));
    quitar_->setToolTip(QStringLiteral("Quitar el paso"));
    vaciar_ = boton(QStringLiteral("Vaciar"), QStringLiteral("cerrar"));

    captura_->ponerContinua(true);
    captura_->setPlaceholderText(QStringLiteral("Grabando: apretá las teclas acá"));
    grabacion_->hide();
    espera_->setRange(0, 255 * MS_ESPERA);
    espera_->setSingleStep(MS_ESPERA);
    espera_->setSuffix(QStringLiteral(" ms"));
    espera_->setToolTip(QStringLiteral("Lo que se agrega entre un paso y otro al grabar, de a 10 ms (0 = nada)"));

    auto *menu = new QMenu(this);
    menu->addAction(QStringLiteral("Tocar una tecla…"), this, [this] {
        QStringList nombres;
        for (const Tecla &t : teclas())
            nombres << QString::fromUtf8(t.nombre);
        const int i = elegirDe(this, QStringLiteral("Tocar una tecla"), QStringLiteral("Tecla:"), nombres);
        if (i >= 0)
            insertar({{Paso::TeclaAbajo, teclas().at(i).hid}, {Paso::TeclaArriba, teclas().at(i).hid}});
    });
    menu->addAction(QStringLiteral("Hacer clic…"), this, [this] {
        const QList<int> botones{1, 2, 4, 8, 16};
        QStringList nombres;
        for (int b : botones)
            nombres << nombreBoton(b);
        const int i = elegirDe(this, QStringLiteral("Hacer clic"), QStringLiteral("Botón:"), nombres);
        if (i >= 0)
            insertar({{Paso::BotonAbajo, botones.at(i)}, {Paso::BotonArriba, botones.at(i)}});
    });
    menu->addAction(QStringLiteral("Esperar…"), this, [this] {
        bool bien = false;
        const int n = QInputDialog::getInt(this, QStringLiteral("Esperar"), QStringLiteral("Milisegundos, de a 10 (hasta 2550):"),
                                           100, MS_ESPERA, 255 * MS_ESPERA, MS_ESPERA, &bien);
        if (bien)
            insertar({{Paso::Espera, qRound(n / double(MS_ESPERA))}});
    });
    menu->addAction(QStringLiteral("Mover el puntero…"), this, [this] {
        const int i = elegirDe(this, QStringLiteral("Mover el puntero"), QStringLiteral("Hacia:"),
                               {QStringLiteral("Derecha"), QStringLiteral("Izquierda"), QStringLiteral("Abajo"), QStringLiteral("Arriba")});
        if (i < 0)
            return;
        bool bien = false;
        const int n = QInputDialog::getInt(this, QStringLiteral("Mover el puntero"), QStringLiteral("Cuánto (1 a 120):"), 50, 1, 120, 1, &bien);
        if (bien)
            insertar({{Paso::Mover, i == 0 ? n : i == 1 ? -n : 0, i == 2 ? n : i == 3 ? -n : 0}});
    });
    agregar_->setMenu(menu);

    auto *barra = new QHBoxLayout;
    barra->addWidget(grabar_);
    barra->addWidget(agregar_);
    barra->addStretch();
    for (QPushButton *b : {subir_, bajar_, quitar_, vaciar_})
        barra->addWidget(b);

    auto *capaGrabacion = new QHBoxLayout(grabacion_);
    capaGrabacion->setContentsMargins(0, 0, 0, 0);
    capaGrabacion->addWidget(captura_, 1);
    capaGrabacion->addWidget(new QLabel(QStringLiteral("Espera entre pasos")));
    capaGrabacion->addWidget(espera_);

    auto *derecha = new QVBoxLayout;
    derecha->setSpacing(10);
    derecha->addLayout(barra);
    derecha->addWidget(grabacion_);
    derecha->addWidget(listaPasos_, 1);
    derecha->addWidget(nota_);
    auto *capa = new QHBoxLayout(this);
    capa->setContentsMargins(14, 14, 14, 14);
    capa->setSpacing(14);
    capa->addWidget(lista_);
    capa->addLayout(derecha, 1);

    connect(lista_, &QListWidget::currentRowChanged, this, [this] {
        grabar_->setChecked(false);
        mostrarPasos();
    });
    connect(listaPasos_, &QListWidget::currentRowChanged, this, [this] { habilitar(); });
    connect(grabar_, &QPushButton::toggled, this, &EditorMacros::grabar);
    connect(captura_, &CapturaTecla::tecla, this, [this](quint8 hid, bool abajo) {
        QList<Paso> nuevos;
        const int espera = qRound(espera_->value() / double(MS_ESPERA));
        if (espera > 0 && !pasos_.isEmpty())
            nuevos << Paso{Paso::Espera, espera};
        nuevos << Paso{abajo ? Paso::TeclaAbajo : Paso::TeclaArriba, hid};
        insertar(nuevos);
    });
    connect(subir_, &QPushButton::clicked, this, [this] { mover(-1); });
    connect(bajar_, &QPushButton::clicked, this, [this] { mover(1); });
    connect(quitar_, &QPushButton::clicked, this, [this] {
        const int fila = listaPasos_->currentRow();
        if (fila < 0)
            return;
        pasos_.removeAt(fila);
        guardar(qMin(fila, int(pasos_.size()) - 1));
    });
    connect(vaciar_, &QPushButton::clicked, this, [this] {
        pasos_.clear();
        guardar(-1);
    });
    for (int i = 0; i < MACROS; ++i)
        actualizarNombre(i);
    lista_->setCurrentRow(0);
}

void EditorMacros::mostrar(const std::array<QByteArray, MACROS> &macros)
{
    grabar_->setChecked(false);
    macros_ = macros;
    for (int i = 0; i < MACROS; ++i)
        actualizarNombre(i);
    mostrarPasos();
}

void EditorMacros::actualizarNombre(int indice)
{
    const qsizetype pasos = decodificarMacro(macros_[size_t(indice)]).size();
    lista_->item(indice)->setText(pasos == 0 ? QStringLiteral("Macro %1").arg(indice + 1)
                                             : QStringLiteral("Macro %1  ·  %2 %3").arg(indice + 1).arg(pasos)
                                                   .arg(pasos == 1 ? QStringLiteral("paso") : QStringLiteral("pasos")));
}

void EditorMacros::mostrarPasos(int elegir)
{
    pasos_ = decodificarMacro(macros_[size_t(qMax(0, lista_->currentRow()))]);
    listaPasos_->clear();
    for (const Paso &p : std::as_const(pasos_))
        listaPasos_->addItem(describirPaso(p));
    if (elegir >= 0)
        listaPasos_->setCurrentRow(elegir);
    const QStringList apretadas = sinSoltar(pasos_);
    if (!apretadas.isEmpty())
        tema::mostrarEstado(nota_, QStringLiteral("Quedan apretadas al terminar: %1.").arg(apretadas.join(QStringLiteral(", "))), tema::Estado::Aviso);
    else if (pasos_.isEmpty())
        tema::mostrarEstado(nota_, QStringLiteral("Macro vacía. Grabá teclas o agregá pasos; después asignala a un botón."));
    else
        tema::mostrarEstado(nota_, QStringLiteral("%1 de %2 pasos.").arg(pasos_.size()).arg(PASOS_MACRO));
    habilitar();
}

void EditorMacros::guardar(int elegir)
{
    const int indice = lista_->currentRow();
    macros_[size_t(indice)] = codificarMacro(pasos_);
    actualizarNombre(indice);
    mostrarPasos(elegir);
    emit cambiada(indice, macros_[size_t(indice)]);
}

void EditorMacros::insertar(const QList<Paso> &nuevos)
{
    if (pasos_.size() + nuevos.size() > PASOS_MACRO) {
        grabar_->setChecked(false);
        tema::mostrarEstado(nota_, QStringLiteral("No entran más pasos: el máximo es %1.").arg(PASOS_MACRO), tema::Estado::Error);
        return;
    }
    int donde = listaPasos_->currentRow() < 0 ? int(pasos_.size()) : listaPasos_->currentRow() + 1;
    for (const Paso &p : nuevos)
        pasos_.insert(donde++, p);
    guardar(donde - 1);
}

void EditorMacros::mover(int cuanto)
{
    const int de = listaPasos_->currentRow(), a = de + cuanto;
    if (de < 0 || a < 0 || a >= pasos_.size())
        return;
    pasos_.move(de, a);
    guardar(a);
}

void EditorMacros::grabar(bool si)
{
    grabacion_->setVisible(si);
    grabar_->setText(si ? QStringLiteral("Terminar") : QStringLiteral("Grabar teclas"));
    if (si)
        captura_->setFocus();
}

void EditorMacros::habilitar()
{
    const int fila = listaPasos_->currentRow();
    subir_->setEnabled(fila > 0);
    bajar_->setEnabled(fila >= 0 && fila < pasos_.size() - 1);
    quitar_->setEnabled(fila >= 0);
    vaciar_->setEnabled(!pasos_.isEmpty());
}
