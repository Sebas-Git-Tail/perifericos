#include "respaldo.h"

#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

class TstRespaldo : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir datos_;       // propia: las pruebas corren a la vez y no se tocan las copias de verdad

private slots:
    void initTestCase() { qputenv("XDG_DATA_HOME", datos_.path().toLocal8Bit()); }

    void mouseIdaYVuelta()
    {
        m908::Config c = m908::Config::deFabrica(), leida;
        c.perfilActivo = 4;
        c.perfiles[2].rueda = 20;
        c.perfiles[2].dpi[3].activo = false;
        c.perfiles[1].botones[7] = {0x8e, 0x01, 0xff, 0x11};
        c.macros[9] = m908::codificarMacro({{m908::Paso::Espera, 9}});
        QString error;
        QVERIFY2(respaldo::desdeJson(respaldo::aJson(c), leida, &error), qPrintable(error));
        QVERIFY(leida == c);
    }

    void tecladoIdaYVuelta()
    {
        evision::Estado e, leido;
        e.efecto = 0x0b;
        e.multicolor = 0xff;
        e.color = QColor(0x8c, 0x8d, 0x8e);
        e.ponerLuz(22, Qt::yellow);
        QString error;
        QVERIFY2(respaldo::desdeJson(respaldo::aJson(e), leido, &error), qPrintable(error));
        QVERIFY(leido == e);
    }

    void archivosQueNoSirven()
    {
        m908::Config c = m908::Config::deFabrica();
        const m908::Config antes = c;
        evision::Estado e;
        QString error;
        QVERIFY(!respaldo::desdeJson("hola", c, &error));
        QVERIFY(!respaldo::desdeJson(respaldo::aJson(e), c, &error));       // el del teclado, en el mouse
        QVERIFY(error.contains(QStringLiteral("otro dispositivo")));
        QJsonObject o = QJsonDocument::fromJson(respaldo::aJson(c)).object();
        o[QStringLiteral("perfil_activo")] = 9;
        QVERIFY(!respaldo::desdeJson(QJsonDocument(o).toJson(), c, &error));
        o = QJsonDocument::fromJson(respaldo::aJson(c)).object();
        o[QStringLiteral("version")] = 99;
        QVERIFY(!respaldo::desdeJson(QJsonDocument(o).toJson(), c, &error));
        o = QJsonDocument::fromJson(respaldo::aJson(e)).object();
        o[QStringLiteral("colores")] = QStringLiteral("00ff");
        QVERIFY(!respaldo::desdeJson(QJsonDocument(o).toJson(), e, &error));
        QVERIFY(c == antes);
    }

    void copia()
    {
        QString error;
        const QString ruta = respaldo::guardarCopia(QStringLiteral("mouse"), respaldo::aJson(m908::Config::deFabrica()), &error);
        QVERIFY2(!ruta.isEmpty(), qPrintable(error));
        QVERIFY(ruta.startsWith(datos_.path()));
        QFile archivo(ruta);
        QVERIFY(archivo.open(QIODevice::ReadOnly));
        m908::Config c;
        QVERIFY(respaldo::desdeJson(archivo.readAll(), c, &error));
        archivo.remove();
    }
};

QTEST_GUILESS_MAIN(TstRespaldo)
#include "tst_respaldo.moc"
