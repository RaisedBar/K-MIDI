// Native Instruments Kontrol S MK3 MIDI template (.kmt) files: UTF-8 JSON with CRLF line endings and 4-space
// indents, keys in alphabetical order. See samples/kmt for a template made by Komplete Kontrol.
#pragma once

#include <map>
#include <optional>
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
constexpr int kMaxPages = 16;  // the most pages the keyboard takes, according to Native Instruments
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

// A picture's format and size, worked out from its file's first bytes
struct PictureInfo {
    std::string format;  // "PNG", "JPEG" or "WebP"
    int width = 0;
    int height = 0;
};
constexpr int kPictureWidth = 1280, kPictureHeight = 212;  // the size Komplete Kontrol expects
// The format and size of a PNG, JPEG or WebP file's bytes, or nothing if it isn't one
std::optional<PictureInfo> pictureInfo(const std::string& bytes);
// A picture file's bytes as a data URL, as .kmt image_data holds it: "data:image/png;base64,..."
std::string pictureDataUrl(const std::string& bytes, const PictureInfo& info);
// The format and size of a data URL's picture, or nothing if it can't be read
std::optional<PictureInfo> dataUrlPictureInfo(const std::string& dataUrl);

// The template's picture, whether its name is hidden over the picture, and the MIDI port it sends from
struct TemplateOptions {
    std::string picture;     // the data URL; "" for none
    bool hideName = false;
    std::string midiOutput;  // "" for the keyboard's setting, or usb_priority, din_priority, dual
    bool operator==(const TemplateOptions&) const = default;
};
TemplateOptions readOptions(const Layout& layout);
// Sets them in the layout (in kmtBase); those not changed are left as they were
void setOptions(Layout& layout, const TemplateOptions& options);

// The layout's wheels, touch strip and pedals: as in the template it was opened from, or as in a new template
Controllers readControllers(const Layout& layout);
// Sets them in the layout (in kmtBase). Settings that aren't known, and any the call doesn't change, are left as
// they were.
void setControllers(Layout& layout, const Controllers& controllers);

// A MIDI channel the template sends on, and what sends on it
struct ChannelUse {
    int channel = 0;                          // 0-15
    bool templateChannel = false;             // it is the template's channel
    int controls = 0;                         // knobs and buttons (not empty ones)
    std::vector<int> pages;                   // the pages (from 0) with controls on it
    std::vector<std::pair<int, int>> keys;    // the keyboard zones' keys on it: lowest and highest
    bool controllers = false;                 // some of the wheels, pedals and touch strip
};
// The channels the template sends on, in order
std::vector<ChannelUse> channelUses(const Layout& layout);
// What sends on a channel, as a phrase: "the template's channel: 40 controls on pages 1, 2 and 8 to 12, keys C-1 to
// B2, and the wheels, pedals or touch strip"
std::string describeChannelUse(const ChannelUse& use);
// Moves everything that sends on each channel in the map (0-15) to the channel it maps to, all at once: controls,
// keyboard zones, the template's channel, and the wheels, pedals and touch strip. Channels not in the map stay.
void remapChannels(Layout& layout, const std::map<int, int>& to);

}  // namespace kmidi
