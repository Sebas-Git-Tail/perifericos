// Elegir una tecla con sus modificadores: apretándola o de la lista.
#pragma once

#include <QList>
#include <QWidget>

class CapturaTecla;
class QCheckBox;
class QComboBox;

class SelectorTecla : public QWidget
{
    Q_OBJECT

public:
    explicit SelectorTecla(QWidget *parent = nullptr);
    void poner(quint8 hid, quint8 modificadores);       // no emite
    quint8 hid() const;
    quint8 modificadoresElegidos() const;
    void enfocar();

signals:
    void cambiada();

private:
    CapturaTecla *captura_;
    QComboBox *tecla_;
    QList<QCheckBox *> mods_;
};
