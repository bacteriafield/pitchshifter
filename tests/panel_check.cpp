//
// Works the QML panel through real mouse and key events, without a display.
// Presets go to $PITCHSHIFTER_DATA, which must be "." so a run by hand can't
// touch your own.
//
//   panel_check [screenshot.png]
//

#include "gui/panel.h"

#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtTest>

#include <cstdio>
#include <functional>
#include <string>

static int failures = 0;
static int warnings = 0;

static void check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok" : "FAIL", what);
    std::fflush(stdout);
    if (!ok) ++failures;
}

static void onMessage(QtMsgType type, const QMessageLogContext&, const QString& text) {
    std::fprintf(stderr, "%s\n", qPrintable(text));
    if (type != QtDebugMsg && type != QtInfoMsg && text.contains("qrc:")) ++warnings;
}

int main(int argc, char** argv) {
    if (qgetenv("PITCHSHIFTER_DATA") != ".") {
        std::fprintf(stderr, "run with PITCHSHIFTER_DATA=. or this would write to your own presets\n");
        return 2;
    }
    QFile::remove("presets.txt");
    qInstallMessageHandler(onMessage);
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Basic");

    Panel panel;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("panel", &panel);
    engine.load(QUrl("qrc:/view/Main.qml"));
    if (engine.rootObjects().isEmpty()) { check(false, "the QML loads"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    window->resize(1580, 1076);
    QTest::qWait(400);

    // The visual tree, because what a Repeater makes is nobody's QObject child
    std::function<QQuickItem*(QQuickItem*, const QString&)> under = [&](QQuickItem* in, const QString& name) -> QQuickItem* {
        if (in->objectName() == name) return in;
        for (QQuickItem* child : in->childItems())
            if (QQuickItem* found = under(child, name)) return found;
        return nullptr;
    };
    const auto at = [&](const char* name) {
        QQuickItem* item = under(window->contentItem()->parentItem() ? window->contentItem()->parentItem() : window->contentItem(), name);
        if (!item) { std::printf("FAIL  no item called %s\n", name); std::exit(1); }
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    };
    const auto click = [&](const char* name) { QTest::mouseClick(window, Qt::LeftButton, {}, at(name)); };
    const auto drag = [&](const char* name, int dy) {
        const QPoint p = at(name);
        QTest::mousePress(window, Qt::LeftButton, {}, p);
        for (int i = 1; i <= 4; ++i) QTest::mouseMove(window, p + QPoint(0, dy * i / 4));
        QTest::mouseRelease(window, Qt::LeftButton, {}, p + QPoint(0, dy));
    };
    auto& chain = panel.chain();

    check(panel.number() == "01" && panel.row() == -1, "starts on preset 1 with no row selected");
    if (argc > 1) window->grabWindow().save(argv[1]);

    drag("knob0", -40);
    check(chain.get("eq.band0") > 0 && chain.get("eq.on") == 1, "LOW turns the bass up and the EQ on");
    drag("knob4", -40);
    check(chain.get("in.level") > 0, "INPUT GAIN reaches the engine");
    drag("knob3", 40);
    check(chain.get("out.level") < 0, "MASTER LEVEL reaches the engine");

    for (int r = 0; r < Panel::RowCount; ++r) {
        click("selectArea");
        if (panel.row() != r) check(false, "SELECT walks down the matrix");
        for (const char* k : { "knob0", "knob1", "knob2", "knob3" }) { drag(k, 30); drag(k, -60); }
    }
    click("selectArea");
    check(panel.row() == -1, "SELECT goes through every row and back to none");

    click("row5");
    check(panel.row() == Panel::Delay, "a click selects a row");
    chain.set("delay.time_ms", 100);
    drag("knob1", -50);
    check(chain.get("delay.time_ms") > 150, "the knobs edit the selected row");

    const bool was = panel.leds()[Panel::Gate].toBool();
    click("led3");
    check(panel.leds()[Panel::Gate].toBool() != was, "an LED switches its block");

    click("type1_4");
    check(panel.voiceType() == PCore::Voice::Monster && chain.get("voice.drive") == 10, "a printed name picks that voice");
    click("type6_7");
    check(panel.reverbType() == PCore::Reverb::Space, "and that reverb");
    for (int t = 0; t < PCore::VocalChain::FxTypeCount; ++t) {
        click(qPrintable(QStringLiteral("type4_%1").arg(t)));
        if (panel.fxType() != t) check(false, "and every effect");
        drag("knob1", -20);
        drag("knob3", -20);
    }

    drag("pedalArea", -200);
    check(panel.pedal() > 0.6 && chain.get("fx.pedal") > 0.6, "the pedal bends the Whammy");

    const auto before = chain.snapshot("").values;
    click("bypassArea");
    bool off = true;
    for (int r = 0; r < Panel::Expression; ++r) off = off && !panel.leds()[r].toBool();
    check(off && panel.bypassed(), "BYPASS switches everything off");
    click("bypassArea");
    check(chain.snapshot("").values == before, "and brings everything back");

    // STORE, typing over the suggested name and pressing Enter
    click("storeArea");
    QTest::qWait(400);
    for (const char c : std::string("Minha Voz")) QTest::keyClick(window, c);
    QTest::keyClick(window, Qt::Key_Return);
    QTest::qWait(400);
    check(panel.presetName() == "Minha Voz" && QFile::exists("presets.txt"), "STORE and Enter save the preset");
    const auto stored = chain.snapshot("").values;
    click("upArea");
    check(panel.number() == "01", "the up footswitch goes round to preset 1");
    click("downArea");
    check(panel.presetName() == "Minha Voz" && chain.snapshot("").values == stored, "the stored preset comes back exactly");
    {
        PCore::PresetBank again;
        std::string err;
        check(again.loadUser(&err) && again.user().size() == 1 && again.user()[0].values == stored, "and is the same in another session");
    }
    check(!panel.store("  ").isEmpty() && !panel.store("[x]").isEmpty(), "a bad name is refused with a reason");

    click("audioButton");
    QTest::qWait(400);
    if (argc > 2) window->grabWindow().save(argv[2]);
    QTest::keyClick(window, Qt::Key_Escape);
    QTest::qWait(300);
    check(!panel.applyAudio(9999, -1, 3).isEmpty() && panel.format() == 3, "a device that doesn't exist is refused");
    click("recordButton");
    if (panel.recording()) {
        QTest::qWait(300);
        click("recordButton");
        check(!panel.recording() && panel.status().startsWith("Saved"), "REC records and stops");
    } else {
        check(panel.status().contains("not running"), "REC says there is no audio");
    }

    window->resize(700, 900);
    QTest::qWait(100);
    check(warnings == 0, "no QML warnings");

    QFile::remove("presets.txt");
    std::printf(failures ? "panel check FAILED (%d)\n" : "panel check OK\n", failures);
    return failures != 0;
}
