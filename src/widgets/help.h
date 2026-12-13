#pragma once

#include <QByteArray>
#include <QString>
#include <functional>
#include <initializer_list>

class QWidget;
class QComboBox;

namespace Help {
enum class Topic {
    Physical, Logical, Input, Auto, Disable, Invert, ShiftKey, Shift, Delay, Press, Timers,
    Debounce, ZoneDelay, EncoderPress, Polling, Action, Normal, Toggle, Both, On, Off, Pov,
    PovCenter, EncoderPair, Radio, CycleHold, CyclePulse, Source, EncoderAxis, HideAxis,
    Output, Reverse, Calibrate, Endpoints, Center, SetCenter, ResetCal, Monitor, Zones,
    Extended, Channel, Address, Filter, Dead, Dynamic, Resolution, Offset, Scale, Mix, Plus,
    Minus, Equal, Aux, EnableMix, EnableScale, Recenter, TrimReset, Trim, Curve, SelectAxis,
    Preset, StoreCurve, ResetCurve, Registers, Latch, Clock, Data, PullDown, PullUp, Fast,
    Slow, Rate, Pwm, PwmAxis, Mono, Host, LedNormal, LedInverse, Blink, Strip, Static, Rainbow,
    Flow, Interval, SimHub, Color, LedButton, Board, Matrix, Total, LedTotal, Device, Read,
    Write, Profile, Folder, Open, Save, Clear, Debug, Wiki, Log, ButtonLog, Packets, LogFile,
    UsbName, UsbPeriod, UsbId, RemoveName, Boot, Flash, Language, Restart, Theme, Font,
    About
};

enum class Diagram {
    Mapping, Inverse, Shift, Delay, Pulse, Debounce, Zones, Normal,
    Toggle, Both, On, Off, Pov, Encoder, Radio, Cycle, Axis, Reverse,
    Range, Filter, Dead, Steps, Offset, Scale, Mix, Plus, Minus, Equal,
    Curve, Chain, Down, Up, Pwm, Blink, Strip, Rainbow, Flow, Matrix,
    Read, Write, Open, Save, Indicator
};
QByteArray illustration(Diagram diagram);

struct Content {
    QString title, meaning, next;
    QByteArray svg{};
    QString badge{}, caption{};
};

Content describe(Topic topic);
void setToolTipsEnabled(bool enabled);
void attach(Topic topic, std::initializer_list<QWidget *> targets);
// Called lazily, so a change of language or a rebuilt list is reflected immediately.
void options(QComboBox *combo, std::function<Content(int)> content);
void choices(QComboBox *combo, std::initializer_list<Topic> topics);
}
