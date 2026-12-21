// Native Instruments Kontrol S MK3 MIDI template (.kmt) files: UTF-8 JSON with CRLF line endings and 4-space
// indents, keys in alphabetical order. See samples/kmt for a template made by Komplete Kontrol.
#pragma once

#include <string>
#include <vector>

#include "Instrument.h"
#include "Layout.h"

namespace kmidi {

// The .kmt text for a layout. Empty slots are given CCs that the instrument doesn't use, labelled "CC n" as
// Komplete Kontrol labels unnamed controls, so touching one can't change a parameter. Slots that can't be sent
// (an RPN or NRPN) are left empty and described in warnings. Controls kept from an opened template are written as
// they were, and so are empty slots read from it (null, or "CC n") unless a placed parameter now sends their CC. The
// wheels, pedals and touch strip that sent on the template's channel when it was read follow the template's channel.
std::string writeKmt(const Layout& layout, const Instrument& instrument, std::vector<std::string>* warnings = nullptr);
// Writes the file. Throws std::runtime_error if it can't be written.
void saveKmt(const std::string& utf8Path, const Layout& layout, const Instrument& instrument,
             std::vector<std::string>* warnings = nullptr);

// Reads a .kmt file into a layout. Controls with Komplete Kontrol's own "CC n" labels are read as empty slots, and
// controls K-MIDI can't edit (notes, relative knobs and so on) are kept as they are. The template's channel is the
// one most of its controls send on. Throws std::runtime_error if the file can't be read or isn't a MIDI template.
Layout loadKmt(const std::string& utf8Path);
Layout parseKmt(const std::string& text);

// The CC an empty slot read from a template still sends when written back, or -1 if none (a new or null slot)
int blankCc(const Slot& slot);

// What a wheel, the touch strip or a pedal sends: a CC or pitch bend, on a channel, over a range. For a pedal
// switch, minimum and maximum are the values sent when released and pressed.
struct ControllerMapping {
    bool known = true;       // false if the template sets it up in a way K-MIDI doesn't know: it is left as it is
    bool pitchBend = false;  // pitch bend (range 0 to 16383) rather than a CC (range 0 to 127)
    int cc = 1;
    int channel = kTemplateChannel;  // or 0-15
    int minimum = 0;
    int maximum = 127;
    bool operator==(const ControllerMapping&) const = default;
};

struct PedalSettings {
    enum class Mode { Off, Continuous, Switch };
    bool known = true;
    Mode mode = Mode::Off;
    ControllerMapping continuous;  // a continuous pedal, such as an expression pedal
    ControllerMapping tip, ring;   // a switch pedal: what its tip and ring contacts send
    bool invert = false;           // reverses the pedal
    bool swapTipRing = false;      // continuous pedals: for pedals wired the other way round
    bool operator==(const PedalSettings&) const = default;
};

// The wheels, touch strip and pedals of a template, in the order the dialog lists them
struct Controllers {
    ControllerMapping pitchWheel, modWheel, touchStrip;
    PedalSettings sustain, expression, assign1, assign2;
    bool operator==(const Controllers&) const = default;
};

// The layout's wheels, touch strip and pedals: as in the template it was opened from, or as in a new template
Controllers readControllers(const Layout& layout);
// Sets them in the layout (in kmtBase). Settings that aren't known, and any the call doesn't change, are left as
// they were.
void setControllers(Layout& layout, const Controllers& controllers);

}  // namespace kmidi
