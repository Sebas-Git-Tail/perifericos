// El teclado de 60 % dibujado, con el color de cada tecla. Se pinta con clic o arrastrando.
#pragma once

#include <QByteArray>
#include <QColor>
#include <QWidget>

class TecladoDibujado : public QWidget
{
    Q_OBJECT

public:
    explicit TecladoDibujado(QWidget *parent = nullptr);
    void ponerColores(const QByteArray &colores);       // r g b de cada luz
    void ponerEditable(bool editable);
    QSize sizeHint() const override { return {780, 260}; }
    int heightForWidth(int ancho) const override { return ancho / 3; }

signals:
    void tocada(int luz);               // clic izquierdo, o se pasó por encima con el botón apretado
    void elegidoColorDe(int luz);       // clic derecho: tomar el color de esa tecla

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *evento) override;
    void mouseMoveEvent(QMouseEvent *evento) override;
    void leaveEvent(QEvent *) override;

private:
    QRectF rectangulo(int tecla) const;
    int teclaEn(const QPointF &punto) const;            // índice en teclasFisicas(); -1 = ninguna

    QByteArray colores_;
    bool editable_ = true;
    int encima_ = -1;
};
