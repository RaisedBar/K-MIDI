// A Kontrol S MK3 MIDI template being laid out: pages of 8 knobs and 8 buttons, each of which may send one of
// the instrument's parameters, and the keyboard's zones.
#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "Instrument.h"

namespace kmidi {

constexpr int kControlsPerRow = 8;
constexpr int kTemplateChannel = -1;  // a control or zone that uses the template's MIDI channel

enum class ControlKind { Knob, Button };
// How a knob shows its value: .kmt display_mode, in the order of kKnobDisplays
enum class KnobDisplay { Integer, Percent, BipolarInteger, BipolarPercent, BipolarPercent50, VolumeDb };
struct KnobDisplayInfo {
    KnobDisplay display;
    const char* kmtName;  // "unipolar_int"
    const char* label;    // "Whole number", as offered in the Edit control dialog
};
// Every display mode, in the order of KnobDisplay
extern const std::vector<KnobDisplayInfo> kKnobDisplays;
const KnobDisplayInfo& knobDisplayInfo(KnobDisplay display);
// The display mode with this .kmt name, or nothing if it isn't one K-MIDI knows
std::optional<KnobDisplay> knobDisplayFromKmt(const std::string& kmtName);
// .kmt button behaviours: toggle (each press switches between two values), increment (each press sends the next
// value), trigger (each press sends one value) and gate (on while held, off when released)
enum class ButtonMode { Toggle, Increment, Trigger, Gate };
// .kmt knob behaviours: absolute (the knob's travel sends values from its lowest to its highest), and relative and
// relative_offset (turning sends changes, by step, for instruments that expect endless encoders)
enum class KnobMode { Absolute, Relative, RelativeOffset };

// Colour names known to be valid in .kmt files (seen in templates made by Komplete Kontrol)
extern const std::vector<std::string> kConfirmedColours;
// Every colour name offered: "" (the keyboard's default colour), the confirmed ones, then Black (seemingly unlit)
extern const std::vector<std::string> kColours;
// A colour name as it is shown and spoken: "The keyboard's default", "Light orange", "Mint"
std::string colourLabel(const std::string& colour);
// The colours to offer for something whose colour is 'current': kColours, and current at the end if it isn't one
std::vector<std::string> colourChoices(const std::string& current);

struct Slot {
    std::optional<ParamRef> param;  // nothing for an empty slot
    std::string label;              // shown on the keyboard's display
    int minimum = 0;                // knob: absolute range; toggle or gate: off value; increment: first value
    int maximum = 127;              // knob: absolute range; toggle or gate: on value; increment: last value;
                                    // trigger: the value sent
    KnobDisplay display = KnobDisplay::Integer;
    // A knob's .kmt display_mode when it is one K-MIDI doesn't know: it is written back instead of display until
    // display is changed
    std::string otherDisplay;
    ButtonMode mode = ButtonMode::Toggle;
    int step = 1;                   // increment buttons, negative to step down; relative knobs, 1 to 127
    KnobMode knobMode = KnobMode::Absolute;
    int pitch = 60;                 // note buttons: the note, 0-127, where 60 is middle C
    int velocity = 100;             // note buttons: 1-127
    bool wrap = true;               // increment buttons: go back to the first value after the last
    std::string colour = "Mint";    // buttons
    int channel = kTemplateChannel; // 0-15, or the template's channel
    bool customLabel = true;        // .kmt custom_label, as read from a template; new and edited labels are custom
    // A control read from a template that K-MIDI can't edit (a note, or a behaviour such as relative), as its .kmt
    // JSON: it is written back as it was. param is empty then, but the slot isn't.
    std::string kept;
    // An empty slot read from a template, as its .kmt JSON: "null", or a control with Komplete Kontrol's own "CC n"
    // label. It is written back as it was (on the slot's channel) while the slot stays empty, unless a placed
    // parameter now sends that CC and didn't when the template was read (blankShared).
    std::string blank;
    bool blankShared = false;  // the blank already sent the same CC as a named control when it was read

    bool empty() const { return !param.has_value() && kept.empty(); }
    bool editable() const { return param.has_value(); }
    bool operator==(const Slot&) const = default;
};

struct Page {
    std::array<Slot, kControlsPerRow> knobs;
    std::array<Slot, kControlsPerRow> buttons;
    std::string name;  // .kmt page name, kept as read
    // How many knobs and buttons the page had in the template it was read from: shorter rows are written back
    // as short as they were, unless a control is placed past their end
    int knobsRead = kControlsPerRow;
    int buttonsRead = kControlsPerRow;
    bool empty() const;
};

struct SlotId {
    int page = 0;
    ControlKind kind = ControlKind::Knob;
    int index = 0;
    bool operator==(const SlotId&) const = default;
};

// "Page 2, knob 3"
std::string describe(SlotId id);

// One zone of the keyboard: the keys from the one after the previous zone's highest key up to highestKey. A
// template has at least one zone, and the last one ends at key 127.
struct KeyZone {
    int highestKey = 127;
    int channel = kTemplateChannel;
    int transpose = 0;                  // semitones
    bool followTemplateColour = true;   // the keys take the template's colour, as in a new template
    std::string colour;                 // otherwise this colour; "" is the keyboard's default
    bool disabled = false;              // the zone's keys send nothing
    std::string velocityCurve;          // "" for the keyboard's setting (null), or soft1 ... hard3, linear
    std::string priority = "plugin";    // .kmt priority, "plugin" or "keyzone"; "" if a template leaves it out
    // The zone's .kmt JSON as read from a template, so any other settings are kept
    std::string base;
    bool operator==(const KeyZone&) const = default;
};

// Velocity curves for a zone: the .kmt name ("" for the keyboard's setting) and the name shown
struct VelocityCurveInfo {
    const char* kmtName;
    const char* label;
};
extern const std::vector<VelocityCurveInfo> kVelocityCurves;

// Note names as Komplete Kontrol shows them, where middle C (60) is C3: "C3", "F#-1"
std::string noteName(int note);
// A note for choosing from a list: "C3, note 60, middle C", "D3, note 62"
std::string noteDescription(int note);

// A slot set up to send a parameter on a knob or button, with its name as the label and its range clamped to 0-127.
// A button for a parameter with named values steps through them when it has more than two; a program change
// button steps up through the programs. A note button plays middle C, or its own note while held if the parameter is one
// of the instrument's named notes. A bank select button steps through the banks if their numbers are evenly spaced;
// otherwise it sends the first bank's number.
Slot makeSlot(const Parameter& parameter, ControlKind kind);

// Whether a parameter can be sent by a .kmt template: CCs, program changes and notes, not RPNs or NRPNs.
bool canAssign(const Parameter& parameter);
// What a parameter sends, as sendsText(), with the note for a named note: "Note C1 (36)"
std::string parameterSendsText(const Parameter& parameter);

class Layout {
public:
    std::string name;
    std::string colour = "Violet";
    int midiChannel = 0;  // 0-15
    std::vector<Page> pages{1};
    std::vector<KeyZone> zones{KeyZone{}};
    // The .kmt this layout was opened from, if any, as JSON text: its settings for the wheels, pedals, touch strip
    // and picture are kept when the layout is saved.
    std::string kmtBase;
    // The template's channel when it was read: the wheels, pedals and touch strip that sent on it follow the
    // template's channel, and those on other channels keep theirs
    int kmtBaseChannel = 0;

    Slot& at(SlotId id);
    const Slot& at(SlotId id) const;
    // The first slot that sends the parameter, on any channel
    std::optional<SlotId> find(ParamRef ref) const;
    // Every slot that sends the parameter
    std::vector<SlotId> findAll(ParamRef ref) const;
    // Every slot that sends the parameter; for a named note, only the buttons that play that note
    std::vector<SlotId> placesOf(const Parameter& parameter) const;
    // The channel, 0-15, a slot or zone sends on
    int channelOf(int channel) const { return channel == kTemplateChannel ? midiChannel : channel; }

    // Puts the parameter in the slot (replacing what is there), taking it out of any other slot that sends it on the
    // template's channel. Program changes, notes and bank selects aren't taken out of other slots, as a template may have
    // several (a button to step down and another to step up, say).
    void assign(SlotId id, const Parameter& parameter);
    // Puts the parameter in the first empty slot of this kind at or after 'from', adding a page if they're all
    // full, and returns where it went.
    SlotId assignNext(const Parameter& parameter, ControlKind kind, SlotId from);
    // Puts a pair of program change buttons, one stepping down and one stepping up, on the first two empty buttons
    // at or after 'from', and returns where the second went.
    SlotId assignProgramButtons(const Parameter& programChange, SlotId from);
    void clear(SlotId id);

    // Swaps the slot with the next (delta 1) or previous (delta -1) slot of the same kind, counting across pages:
    // knob 8 of page 1 is followed by knob 1 of page 2. Moving past the last page adds a page. Returns the slot's
    // new place, or nothing if it is already the first.
    std::optional<SlotId> move(SlotId id, int delta);
    // Swaps the slot with the same control on the next or previous page, adding a page after the last.
    std::optional<SlotId> moveToPage(SlotId id, int delta);
    // Moves a parameter from a knob to a button or back: to the same position on the page if that is empty, or the
    // first empty one after it. Returns the new place, or nothing if the slot is empty or can't be edited, or is a
    // note (only buttons play notes).
    std::optional<SlotId> switchKind(SlotId id, const Instrument& instrument);

    void addPage();
    // Removes empty pages at the end, keeping at least one page
    void removeEmptyTrailingPages();
    // Adds copies of pages first to last (counting from 0) after the last page, with every control set to send on
    // the channel, for an instrument that plays a second part on another channel. Controls K-MIDI can't edit are
    // copied unchanged; empty slots are copied as new empty slots. Returns the index of the first new page.
    int copyPages(int first, int last, int channel);

    // Splits the keyboard into two zones: keys below 'lowestUpperKey' send on lowerChannel, the rest on
    // upperChannel. Other zone settings are reset.
    void splitKeyboard(int lowestUpperKey, int lowerChannel, int upperChannel);
    // One zone for the whole keyboard, on the channel
    void wholeKeyboard(int channel);
    // The lowest key of a zone: the key after the previous zone's highest
    int zoneLowestKey(int index) const;
    // Splits a zone of two or more keys in two: at middle C if that is inside it, otherwise in the middle. The new
    // upper zone has the same settings, on the channel after the zone's. Returns false if it is one key.
    bool splitZone(int index);
    // Joins a zone with the one after it, which it takes the keys of. Returns false for the last zone.
    bool joinZoneWithNext(int index);

private:
    static int linear(SlotId id) { return id.page * kControlsPerRow + id.index; }
    static SlotId fromLinear(int n, ControlKind kind) { return {n / kControlsPerRow, kind, n % kControlsPerRow}; }
    void ensurePages(int count);
    void takeOut(const Parameter& parameter);
};

// The automatic layout for an instrument: a virtual instrument's macros on the knobs in encoder order; otherwise
// its CCs in number order, switches on buttons and the rest on knobs, leaving out bank select, data entry and
// RPN/NRPN numbers, and names that mean a number is unused. An instrument with presets but no CCs gets program
// change buttons to step down and up, and a knob to choose any program.
Layout autoLayout(const Instrument& instrument);
// The automatic layout again for a template already begun: its controls are replaced, and everything else (name,
// colour, channel, keyboard zones, wheels, pedals and picture) is kept.
Layout layOutAgain(const Layout& current, const Instrument& instrument);

}  // namespace kmidi
