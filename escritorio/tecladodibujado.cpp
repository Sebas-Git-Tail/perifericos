#include "tecladodibujado.h"

#include "Tema.h"
#include "teclado_evision.h"

#include <QMouseEvent>
#include <QPainter>
#include <QtMath>

using namespace evision;

TecladoDibujado::TecladoDibujado(QWidget *parent) : QWidget(parent), colores_(BYTES_COLORES, '\0')
{
    setMouseTracking(true);
    setMinimumSize(540, 180);
    QSizePolicy p(QSizePolicy::Expanding, QSizePolicy::Preferred);
    p.setHeightForWidth(true);
    setSizePolicy(p);
    ponerEditable(true);
}

void TecladoDibujado::ponerColores(const QByteArray &colores)
{
    colores_ = colores;
    update();
}

void TecladoDibujado::ponerEditable(bool editable)
{
    editable_ = editable;
    setCursor(editable ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

QRectF TecladoDibujado::rectangulo(int indice) const
{
    const TeclaFisica &t = teclasFisicas().at(indice);
    const qreal lado = qMin(width() / qreal(UNIDADES_ANCHO), height() / qreal(FILAS));
    const qreal x0 = (width() - lado * UNIDADES_ANCHO) / 2, y0 = (height() - lado * FILAS) / 2;
    const qreal hueco = qMax(1.5, lado * 0.05);
    return QRectF(x0 + t.x * lado, y0 + t.fila * lado, t.ancho * lado, lado).adjusted(hueco, hueco, -hueco, -hueco);
}

int TecladoDibujado::teclaEn(const QPointF &punto) const
{
    for (int i = 0; i < teclasFisicas().size(); ++i)
        if (rectangulo(i).contains(punto))
            return i;
    return -1;
}

void TecladoDibujado::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const tema::Colores &c = tema::colores();
    Estado estado;
    estado.colores = colores_;
    for (int i = 0; i < teclasFisicas().size(); ++i) {
        const TeclaFisica &t = teclasFisicas().at(i);
        const QRectF r = rectangulo(i);
        const QColor luz = estado.luz(t.luz);
        const bool apagada = luz.value() == 0;
        // La luz no se ve tan fuerte como el color puro: se dibuja como un brillo sobre la tecla
        QColor relleno = c.superficie2;
        if (!apagada) {
            const qreal f = 0.30 + 0.45 * luz.valueF();
            relleno = QColor::fromRgbF(float(relleno.redF() * (1 - f) + luz.redF() * f), float(relleno.greenF() * (1 - f) + luz.greenF() * f),
                                       float(relleno.blueF() * (1 - f) + luz.blueF() * f));
        }
        const bool marcada = editable_ && i == encima_;
        p.setPen(QPen(marcada ? c.texto : apagada ? c.borde : luz, marcada ? 2 : 1.4));
        p.setBrush(relleno);
        const qreal radio = r.height() * 0.16;
        p.drawRoundedRect(r, radio, radio);

        const QString nombre = QString::fromUtf8(t.nombre);
        QFont letra = font();
        letra.setPixelSize(qMax(8, int(r.height() * (nombre.size() > 2 ? 0.25 : 0.34))));
        p.setFont(letra);
        const double claridad = 0.299 * relleno.redF() + 0.587 * relleno.greenF() + 0.114 * relleno.blueF();
        p.setPen(claridad > 0.55 ? QColor(0x14, 0x14, 0x18) : QColor(0xf2, 0xf2, 0xf5));
        p.drawText(r, Qt::AlignCenter, nombre);
    }
}

void TecladoDibujado::mousePressEvent(QMouseEvent *evento)
{
    const int i = teclaEn(evento->position());
    if (!editable_ || i < 0)
        return;
    if (evento->button() == Qt::LeftButton)
        emit tocada(teclasFisicas().at(i).luz);
    else if (evento->button() == Qt::RightButton)
        emit elegidoColorDe(teclasFisicas().at(i).luz);
}

void TecladoDibujado::mouseMoveEvent(QMouseEvent *evento)
{
    const int i = teclaEn(evento->position());
    if (i == encima_)
        return;
    encima_ = i;
    update();
    if (editable_ && i >= 0 && (evento->buttons() & Qt::LeftButton))
        emit tocada(teclasFisicas().at(i).luz);
}

void TecladoDibujado::leaveEvent(QEvent *)
{
    encima_ = -1;
    update();
}
