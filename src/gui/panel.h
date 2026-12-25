/*
    MIT License

    Copyright (c) 2025 Evandro

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

*/

#ifndef PITCHSHIFTER_PANEL_H
#define PITCHSHIFTER_PANEL_H

#include "core/audio/audio_engine.h"
#include "core/audio/preset.h"
#include "core/io/port_audio_driver.h"

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

#include <map>
#include <string>
#include <vector>

//
// What the Vocal 300's front panel does, without how it looks: the QML in view/
// draws these properties and calls these functions, and knows nothing else.
//
// The knobs work as on the unit. With no matrix row selected they are LOW,
// MIDRANGE, HIGH, MASTER LEVEL and INPUT GAIN; SELECT walks down the matrix and
// the first four edit the row it is on.
//
class Panel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString display READ display NOTIFY changed)        // the 6 green characters
    Q_PROPERTY(QString number READ number NOTIFY changed)          // the 2 red digits
    Q_PROPERTY(int row READ row NOTIFY changed)                    // selected matrix row, -1 for none
    Q_PROPERTY(QVariantList leds READ leds NOTIFY changed)         // one bool per matrix row
    Q_PROPERTY(QVariantList knobs READ knobs NOTIFY changed)       // five { name, text, position, used }
    Q_PROPERTY(int voiceType READ voiceType NOTIFY changed)        // -1 while the block is off
    Q_PROPERTY(int fxType READ fxType NOTIFY changed)
    Q_PROPERTY(int reverbType READ reverbType NOTIFY changed)
    Q_PROPERTY(double pedal READ pedal NOTIFY changed)             // 0 heel .. 1 toe
    Q_PROPERTY(bool bypassed READ bypassed NOTIFY changed)
    Q_PROPERTY(bool clipping READ clipping NOTIFY changed)
    Q_PROPERTY(QString presetName READ presetName NOTIFY changed)
    Q_PROPERTY(bool recording READ recording NOTIFY changed)
    Q_PROPERTY(QString recordTime READ recordTime NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)          // a line for the window, not the pedal
    Q_PROPERTY(QStringList formats READ formats CONSTANT)
    Q_PROPERTY(int format READ format NOTIFY changed)

public:
    enum Row { Compressor, Voice, Equalizer, Gate, Effects, Delay, Reverb, Expression, RowCount };

    explicit Panel(QObject* parent = nullptr);
    ~Panel() override;

    QString display() const;
    QString number() const;
    int row() const { return row_; }
    QVariantList leds() const;
    QVariantList knobs() const;
    int voiceType() const { return typeOf("voice"); }
    int fxType() const { return typeOf("fx"); }
    int reverbType() const { return typeOf("reverb"); }
    double pedal() const { return pedal_; }
    bool bypassed() const { return bypassed_; }
    bool clipping() const { return clipTicks_ > 0; }
    QString presetName() const;
    bool recording() const { return engine_.recorder().recording(); }
    QString recordTime() const;
    QString status() const { return status_; }
    QStringList formats() const;
    int format() const { return format_; }

    Q_INVOKABLE void turnKnob(int knob, double position);   // 0 .. 1
    Q_INVOKABLE void nudgeKnob(int knob, int steps);        // mouse wheel
    Q_INVOKABLE void select();                              // SELECT: next row, then none
    Q_INVOKABLE void selectRow(int row);                    // again on the same row: none
    Q_INVOKABLE void toggleRow(int row);
    Q_INVOKABLE void pickType(int row, int type);           // a name printed beside the matrix
    Q_INVOKABLE void changePreset(int by);
    Q_INVOKABLE void toggleBypass();
    Q_INVOKABLE void setPedal(double position);
    Q_INVOKABLE QString store(const QString& name);         // empty, or why it was not stored

    // { inputs: [{ id, name }], outputs: [...], input: index, output: index }
    Q_INVOKABLE QVariantMap devices() const;
    Q_INVOKABLE QString applyAudio(int inputId, int outputId, int format);   // empty, or why not
    Q_INVOKABLE void toggleRecording();

    // For the tests
    PCore::VocalChain& chain() { return engine_.chain(); }

signals:
    void changed();

private:
    struct Knob {
        enum Kind { Number, TypeOrOff, OnOff, CompType, Slot, Target };
        const char* name = nullptr;     // nullptr: this knob does nothing here
        std::string path;               // or the block, for TypeOrOff and OnOff
        double lo = 0, hi = 1;
        const char* format = "%.0f";    // for printf; "%%" kinds are shown times 100
        double step = 0;
        bool log = false;
        Kind kind = Number;
    };

    Knob knob(int index) const;
    std::vector<Knob> rowKnobs(int row) const;
    double value(const Knob& k) const;
    void setValue(const Knob& k, double v);
    QString text(const Knob& k) const;

    float get(const std::string& path, float fallback = 0) const { return engine_.chain().get(path, fallback); }
    void set(const std::string& path, float v);
    int typeOf(const char* block) const;
    void leaveBypass();

    void load(int index);
    int presetCount() const;
    const PCore::Preset& preset(int index) const;
    void say(const QString& text, int ticks = 30);
    void pump();
    void tick();

    mutable PCore::AudioEngine engine_;
    IO::PortAudioDriver driver_;        // declared after the engine, so it stops first
    PCore::PresetBank bank_;
    QTimer timer_;

    int preset_ = 0;
    int row_ = -1;
    int slot_ = 1;                      // which pedal assignment the EXPRESSION row edits
    double pedal_ = 1;
    bool bypassed_ = false;
    std::map<std::string, float> bypassSaved_;

    QString message_;
    int messageTicks_ = 0;
    int ticks_ = 0;
    int clipTicks_ = 0;
    int scroll_ = 0;
    int format_ = 0;
    QString status_;
};

#endif // PITCHSHIFTER_PANEL_H
