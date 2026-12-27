// Lo que se entiende de las respuestas de pactl. Los datos son como los que da con el receptor de 2,4 GHz.
#include "auriculares.h"

#include <QtTest>

using namespace auriculares;

class TstAuriculares : public QObject
{
    Q_OBJECT

private:
    static QByteArray aparato(const char *nombre, const char *clase, const char *producto, int volumen, bool silencio)
    {
        return QStringLiteral(R"({"name":"%1","mute":%2,"volume":{"front-left":{"value":%3},"front-right":{"value":%3}},
            "properties":{"device.class":"%4","device.api":"alsa","device.bus":"usb","device.vendor.id":"0x040b","device.product.id":"0x0897","device.product.name":"%5"}})")
            .arg(QLatin1String(nombre), silencio ? QStringLiteral("true") : QStringLiteral("false")).arg(volumen).arg(QLatin1String(clase), QLatin1String(producto)).toUtf8();
    }
    const QByteArray otra_ = R"({"name":"placa","mute":false,"volume":{"mono":{"value":65536}},"properties":{"device.class":"sound","device.vendor.id":"0x1022","device.product.id":"0x1487"}})";
    const QByteArray info_ = R"({"default_sink_name":"salida","default_source_name":"placa"})";

private slots:
    void receptorYCable()
    {
        const QByteArray entradas = "[" + aparato("salida.monitor", "monitor", "H510-PRO Wireless headset", 65536, false) + "," + otra_ + ","
                                    + aparato("microfono", "sound", "H510-PRO Wireless headset", 98304, true) + "]";
        const Estado e = interpretar("[" + otra_ + "," + aparato("salida", "sound", "H510-PRO Wireless headset", 19661, false) + "]", entradas, info_);
        QVERIFY(e.modo == Modo::Receptor);
        QCOMPARE(e.salida.nombre, QStringLiteral("salida"));
        QCOMPARE(e.salida.volumen, 30);
        QVERIFY(e.salida.principal && !e.salida.silencio);
        QCOMPARE(e.microfono.nombre, QStringLiteral("microfono"));     // no el «monitor» de la salida
        QCOMPARE(e.microfono.volumen, 150);
        QVERIFY(!e.microfono.principal && e.microfono.silencio);

        QVERIFY(interpretar("[" + aparato("salida", "sound", "H510-PRO USB Gaming Headset", 1, false) + "]", "[]", info_).modo == Modo::Cable);
    }

    void bluetoothSinMicrofono()
    {
        const Estado e = interpretar(R"([{"name":"bt","mute":false,"volume":{"front-left":{"value":32768}},"properties":{"device.class":"sound","device.api":"bluez5","device.description":"H510-PRO"}}])",
                                     "[]", info_);
        QVERIFY(e.modo == Modo::Bluetooth);
        QCOMPARE(e.salida.volumen, 50);
        QVERIFY(!e.microfono.esta());
    }

    void sinAuricularesODatosRotos()
    {
        QVERIFY(interpretar("[" + otra_ + "]", "[" + otra_ + "]", info_) == Estado());
        QVERIFY(interpretar("", "no es json", "{") == Estado());
    }

    void avisosQueInteresan()
    {
        QVERIFY(interesa("Event 'change' on sink #42\n"));
        QVERIFY(interesa("Event 'new' on card #7\n"));
        QVERIFY(interesa("Event 'change' on server #4294967295\n"));
        QVERIFY(!interesa("Event 'change' on sink-input #42\n"));
        QVERIFY(!interesa("Event 'new' on source-output #3\n"));
        QVERIFY(!interesa("Event 'new' on client #3\n"));
    }

    void pico()
    {
        QCOMPARE(picoDb({}), SILENCIO_DB);
        QCOMPARE(picoDb(QByteArray(64, '\0')), SILENCIO_DB);
        QCOMPARE(picoDb(QByteArray::fromHex("0000008000")), 0.0);      // -32768, y un byte suelto al final
        QVERIFY(qAbs(picoDb(QByteArray::fromHex("0040")) + 6.02) < 0.01);
    }
};

QTEST_GUILESS_MAIN(TstAuriculares)
#include "tst_auriculares.moc"
