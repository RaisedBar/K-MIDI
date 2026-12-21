#include "Kmt.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>

#include <nlohmann/json.hpp>

using nlohmann::json;

namespace kmidi {

namespace {

json ccAssignment(int cc, int channel) {
    return {{"cc", {{"midi_cc_number", cc}, {"midi_channel", channel}}}};
}

json programAssignment(int channel) { return {{"program_change", {{"midi_channel", channel}}}}; }

// The parts of a template that this tool doesn't edit, as Komplete Kontrol sets them in a new template
json defaultTemplate() {
    return json::parse(R"({
        "color": "Violet",
        "hide_template_name": false,
        "keyboard_assignments": [],
        "pages": [],
        "pedal_assignments": {
            "PedalAssign1": null,
            "PedalAssign2": null,
            "PedalExpression": {"pedal_continuous_configuration": {
                "configuration": {"invert": false, "swap_tip_ring": false},
                "mapping": {"assignment": {"cc": {"midi_cc_number": 11, "midi_channel": 0}},
                            "behaviour": {"range": {"max": 127, "min": 0}}}}},
            "PedalSustain": {"pedal_switch_configuration": {
                "configuration": {"invert": false},
                "mapping_ring": {"assignment": {"cc": {"midi_cc_number": 65, "midi_channel": 0}},
                                 "behaviour": {"gate": {"off": 0, "on": 127}}},
                "mapping_tip": {"assignment": {"cc": {"midi_cc_number": 64, "midi_channel": 0}},
                                "behaviour": {"gate": {"off": 0, "on": 127}}}}}
        },
        "template_name": "",
        "touchstrip_assignments": {
            "TouchStrip": {"assignment": {"cc": {"midi_cc_number": 5, "midi_channel": 0}},
                           "behaviour": {"range": {"max": 127, "min": 0}}}
        },
        "wheel_assignments": {
            "Modulation": {"assignment": {"cc": {"midi_cc_number": 1, "midi_channel": 0}},
                           "behaviour": {"range": {"max": 127, "min": 0}}},
            "Pitchbend": {"assignment": {"pitch_bend": {"midi_channel": 0}},
                          "behaviour": {"range": {"max": 16383, "min": 0}}}
        }
    })");
}

// A keyboard zone as Komplete Kontrol writes one in a new template
json defaultZone() {
    return json::parse(R"({"color": "Violet", "disable": false, "midi_channel": 0, "priority": "plugin",
                           "semitones_transpose": 0, "upper_key": 127, "velocity_curve": null})");
}

// Changes every "midi_channel" under the node that is 'from' to 'to'
void setChannels(json& node, int from, int to) {
    if (node.is_object()) {
        for (auto& [key, value] : node.items()) {
            if (key == "midi_channel" && value.is_number_integer()) {
                if (value.get<int>() == from) value = to;
            } else {
                setChannels(value, from, to);
            }
        }
    } else if (node.is_array()) {
        for (json& value : node) setChannels(value, from, to);
    }
}

// The CC a control sends, or -1 if it doesn't send a CC
int controlCc(const json& control) {
    if (!control.is_object() || !control.contains("mapping") || !control["mapping"].is_object()) return -1;
    const json& assignment = control["mapping"].value("assignment", json::object());
    if (!assignment.is_object() || !assignment.contains("cc") || !assignment["cc"].is_object()) return -1;
    return assignment["cc"].value("midi_cc_number", -1);
}

// A blank slot's JSON to write back on the channel, or nothing if it should be made afresh: it wasn't read from
// a template, or a placed parameter now sends its CC on that channel
std::optional<json> keptBlank(const Slot& slot, int channel, const std::set<std::pair<int, int>>& placed) {
    if (slot.blank.empty()) return std::nullopt;
    json blank = json::parse(slot.blank, nullptr, false);
    if (blank.is_discarded()) return std::nullopt;
    if (blank.is_null()) return blank;
    int cc = controlCc(blank);
    if (!slot.blankShared && placed.count({channel, cc})) return std::nullopt;
    json& settings = blank["mapping"]["assignment"]["cc"];
    if (settings.contains("midi_channel")) settings["midi_channel"] = channel;
    return blank;
}

// Hands out CCs for empty slots: MIDI's undefined CCs that the instrument and layout don't use; failing those, any
// other CC they don't use, except those with a fixed meaning; failing those, none (-1: the slot is written as null)
class SpareCcs {
public:
    SpareCcs(const Layout& layout, const Instrument& instrument, const std::set<int>& alsoUsed) {
        std::set<int> used = alsoUsed;
        for (const Parameter& p : instrument.parameters)
            if (p.kind == ParamKind::CC) used.insert(p.number);
        for (const Page& page : layout.pages)
            for (int i = 0; i < kControlsPerRow; ++i)
                for (const Slot* slot : {&page.knobs[i], &page.buttons[i]})
                    if (slot->param && slot->param->kind == ParamKind::CC) used.insert(slot->param->number);
        std::vector<int> candidates;
        for (int cc = 14; cc <= 31; ++cc) candidates.push_back(cc);
        for (int cc = 102; cc <= 119; ++cc) candidates.push_back(cc);
        for (int cc = 85; cc <= 90; ++cc) candidates.push_back(cc);
        candidates.push_back(3);
        candidates.push_back(9);
        for (int cc : candidates)
            if (!used.count(cc)) spare_.push_back(cc);
        if (spare_.empty()) {
            // Bank select, modulation, data entry, the pedals, RPN and NRPN numbers, and channel mode messages are
            // left out, as are 65-67, which some instruments read as pedals
            const std::set<int> fixed = {0, 1, 6, 32, 38, 64, 65, 66, 67, 68, 69, 96, 97, 98, 99, 100, 101};
            for (int cc = 1; cc <= 119; ++cc)
                if (!used.count(cc) && !fixed.count(cc)) spare_.push_back(cc);
        }
    }
    int next() { return spare_.empty() ? -1 : spare_[next_++ % spare_.size()]; }

private:
    std::vector<int> spare_;
    size_t next_ = 0;
};

json assignmentJson(const Slot& slot, int cc, int channel) {
    if (slot.param && slot.param->kind == ParamKind::Program) return programAssignment(channel);
    if (slot.param && slot.param->kind == ParamKind::Note)
        return {{"note_on", {{"midi_channel", channel}, {"pitch", std::clamp(slot.pitch, 0, 127)},
                             {"velocity", std::clamp(slot.velocity, 0, 127)}}}};
    return ccAssignment(cc, channel);
}

json knobJson(const Slot& slot, int cc, int channel, bool custom) {
    std::string display = !slot.otherDisplay.empty() ? slot.otherDisplay : knobDisplayInfo(slot.display).kmtName;
    json behaviour;
    switch (slot.knobMode) {
        case KnobMode::Relative: behaviour["relative"] = {{"step", slot.step}}; break;
        case KnobMode::RelativeOffset: behaviour["relative_offset"] = {{"step", slot.step}}; break;
        case KnobMode::Absolute: behaviour["absolute"] = {{"max", slot.maximum}, {"min", slot.minimum}}; break;
    }
    return {{"custom_label", custom},
            {"display_mode", display},
            {"label", slot.label},
            {"mapping", {{"assignment", assignmentJson(slot, cc, channel)}, {"behaviour", behaviour}}}};
}

json buttonJson(const Slot& slot, int cc, int channel, bool custom) {
    json behaviour;
    switch (slot.mode) {
        case ButtonMode::Increment:
            behaviour["increment"] = {{"max", slot.maximum}, {"min", slot.minimum}, {"step", slot.step},
                                      {"wrap", slot.wrap}};
            break;
        case ButtonMode::Trigger: behaviour["trigger"] = {{"value", slot.maximum}}; break;
        case ButtonMode::Gate: behaviour["gate"] = {{"off", slot.minimum}, {"on", slot.maximum}}; break;
        case ButtonMode::Toggle: behaviour["toggle"] = {{"off", slot.minimum}, {"on", slot.maximum}}; break;
    }
    return {{"color", slot.colour},
            {"custom_label", custom},
            {"label", slot.label},
            {"mapping", {{"assignment", assignmentJson(slot, cc, channel)}, {"behaviour", behaviour}}}};
}

std::filesystem::path toPath(const std::string& utf8) {
    return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
}

// The channel a control's assignment sends on, or -1 if it has none
int assignmentChannel(const json& control) {
    if (!control.is_object() || !control.contains("mapping") || !control["mapping"].is_object()) return -1;
    const json& assignment = control["mapping"].value("assignment", json::object());
    if (!assignment.is_object()) return -1;
    for (auto& [kind, settings] : assignment.items())
        if (settings.is_object() && settings.contains("midi_channel") && settings["midi_channel"].is_number_integer())
            return settings["midi_channel"];
    return -1;
}

// Reads one knob or button into a slot. Controls K-MIDI can't represent are kept as their JSON.
Slot readSlot(const json& control, ControlKind kind, int templateChannel) {
    Slot slot;
    if (control.is_null()) {
        slot.blank = "null";
        return slot;
    }
    const json* mapping = control.is_object() && control.contains("mapping") ? &control["mapping"] : nullptr;
    if (!mapping || !mapping->is_object()) {
        slot.kept = control.dump();
        return slot;
    }
    const json& assignment = mapping->value("assignment", json::object());
    const json& behaviour = mapping->value("behaviour", json::object());
    std::string label = control.value("label", std::string());
    bool custom = control.value("custom_label", true);

    auto keep = [&] {
        Slot kept;
        kept.label = label;
        kept.kept = control.dump();
        return kept;
    };
    bool isCc = assignment.contains("cc"), isProgram = assignment.contains("program_change");
    bool isNote = kind == ControlKind::Button && assignment.contains("note_on") && assignment["note_on"].is_object();
    if (!isCc && !isProgram && !isNote) return keep();  // pitch bend, say, or a note on a knob
    int channel = assignmentChannel(control);
    if (channel > 15 || (isCc && (controlCc(control) < 0 || controlCc(control) > 127)))
        return keep();  // CC 128 on channel 17, which some templates use for a control that sends nothing
    int pitch = 60, velocity = 100;
    if (isNote) {
        const json& note = assignment["note_on"];
        pitch = note.value("pitch", -1);
        velocity = note.value("velocity", -1);
        if (pitch < 0 || pitch > 127 || velocity < 0 || velocity > 127) return keep();
    }
    std::string behaviourName = behaviour.is_object() && !behaviour.empty() ? behaviour.begin().key() : "";
    bool relative = behaviourName == "relative" || behaviourName == "relative_offset";
    if (relative) {
        // Only CCs have been seen sent relatively, each with a step and nothing else
        const json& settings = behaviour[behaviourName];
        int step = settings.is_object() ? settings.value("step", 0) : 0;
        if (!isCc || settings.size() != 1 || step < 1 || step > 127) return keep();
    }
    if (kind == ControlKind::Knob ? behaviourName != "absolute" && !relative
                                  : behaviourName != "toggle" && behaviourName != "increment" &&
                                        behaviourName != "trigger" && behaviourName != "gate")
        return keep();  // a behaviour K-MIDI doesn't know

    int cc = isCc ? assignment["cc"].value("midi_cc_number", 0) : 0;
    slot.channel = channel < 0 || channel == templateChannel ? kTemplateChannel : channel;
    // Komplete Kontrol's own unnamed control, "CC n", is read as empty, keeping it to write back
    if (isCc && !custom && label == "CC " + std::to_string(cc)) {
        slot.blank = control.dump();
        return slot;
    }

    slot.param = isCc ? ParamRef{ParamKind::CC, cc}
                 : isNote ? ParamRef{ParamKind::Note, 0}
                          : ParamRef{ParamKind::Program, 0};
    slot.pitch = pitch;
    slot.velocity = velocity;
    slot.label = label;
    slot.customLabel = custom;
    const json& settings = behaviour[behaviourName];
    if (kind == ControlKind::Knob) {
        std::string display = control.value("display_mode", std::string());
        if (auto known = knobDisplayFromKmt(display))
            slot.display = *known;
        else
            slot.otherDisplay = display;
        if (relative) {
            slot.knobMode = behaviourName == "relative" ? KnobMode::Relative : KnobMode::RelativeOffset;
            slot.step = settings.value("step", 1);
        } else {
            slot.minimum = settings.value("min", 0);
            slot.maximum = settings.value("max", 127);
        }
    } else {
        slot.colour = control.value("color", std::string("Mint"));
        if (behaviourName == "increment") {
            slot.mode = ButtonMode::Increment;
            slot.minimum = settings.value("min", 0);
            slot.maximum = settings.value("max", 127);
            slot.step = settings.value("step", 1);
            slot.wrap = settings.value("wrap", true);
        } else if (behaviourName == "trigger") {
            slot.mode = ButtonMode::Trigger;
            slot.minimum = 0;
            slot.maximum = settings.value("value", 127);
        } else {
            slot.mode = behaviourName == "gate" ? ButtonMode::Gate : ButtonMode::Toggle;
            slot.minimum = settings.value("off", 0);
            slot.maximum = settings.value("on", 127);
        }
    }
    return slot;
}

}  // namespace

std::string writeKmt(const Layout& layout, const Instrument& instrument, std::vector<std::string>* warnings) {
    json doc = layout.kmtBase.empty() ? defaultTemplate() : json::parse(layout.kmtBase);
    int channel = std::clamp(layout.midiChannel, 0, 15);
    // The wheels, pedals and touch strip on the template's channel follow it; those on other channels keep theirs
    for (const char* key : {"pedal_assignments", "touchstrip_assignments", "wheel_assignments"})
        if (doc.contains(key) && channel != layout.kmtBaseChannel)
            setChannels(doc[key], layout.kmtBaseChannel, channel);
    doc["template_name"] = layout.name;
    doc["color"] = layout.colour;
    if (warnings && static_cast<int>(layout.pages.size()) > kMaxPages)
        warnings->push_back("The template has " + std::to_string(layout.pages.size()) + " pages, and Native "
                            "Instruments says the keyboard takes up to " + std::to_string(kMaxPages) + ". Remove or "
                            "combine pages so there are " + std::to_string(kMaxPages) + " or fewer.");

    json zones = json::array();
    std::vector<KeyZone> keyZones = layout.zones.empty() ? std::vector<KeyZone>{KeyZone{}} : layout.zones;
    for (const KeyZone& zone : keyZones) {
        json z = defaultZone();
        if (!zone.base.empty()) {
            json base = json::parse(zone.base, nullptr, false);
            if (base.is_object()) z = base;
        }
        z["color"] = zone.followTemplateColour ? layout.colour : zone.colour;
        if (!zone.velocityCurve.empty())
            z["velocity_curve"] = zone.velocityCurve;
        else if (z.contains("velocity_curve"))  // left out if the template leaves it out
            z["velocity_curve"] = nullptr;
        if (zone.priority.empty())
            z.erase("priority");
        else
            z["priority"] = zone.priority;
        z["disable"] = zone.disabled;
        z["midi_channel"] = std::clamp(layout.channelOf(zone.channel), 0, 15);
        z["semitones_transpose"] = zone.transpose;
        z["upper_key"] = std::clamp(zone.highestKey, 0, 127);
        zones.push_back(z);
    }
    doc["keyboard_assignments"] = zones;

    // The CCs placed parameters send, by channel, and the CCs of blank slots kept from the template that don't
    // clash with them, so that new blank slots get other CCs
    std::set<std::pair<int, int>> placed;
    for (const Page& page : layout.pages)
        for (int i = 0; i < kControlsPerRow; ++i)
            for (const Slot* slot : {&page.knobs[i], &page.buttons[i]})
                if (slot->param && slot->param->kind == ParamKind::CC)
                    placed.insert({std::clamp(layout.channelOf(slot->channel), 0, 15), slot->param->number});
    std::set<int> blankCcs;
    for (const Page& page : layout.pages)
        for (int i = 0; i < kControlsPerRow; ++i)
            for (const Slot* slot : {&page.knobs[i], &page.buttons[i]})
                if (slot->empty())
                    if (auto blank = keptBlank(*slot, std::clamp(layout.channelOf(slot->channel), 0, 15), placed))
                        if (int cc = controlCc(*blank); cc >= 0) blankCcs.insert(cc);

    SpareCcs spare(layout, instrument, blankCcs);
    json pages = json::array();
    for (int p = 0; p < static_cast<int>(layout.pages.size()); ++p) {
        const Page& page = layout.pages[p];
        // A row read shorter than 8 controls stays as short, unless something is placed past its end
        int lengths[2] = {page.knobsRead, page.buttonsRead};
        for (int k = 0; k < 2; ++k) {
            const auto& slots = k == 0 ? page.knobs : page.buttons;
            for (int i = lengths[k]; i < kControlsPerRow; ++i)
                if (!slots[i].empty()) lengths[k] = i + 1;
        }
        json knobs = json::array(), buttons = json::array();
        for (int i = 0; i < kControlsPerRow; ++i) {
            for (ControlKind kind : {ControlKind::Knob, ControlKind::Button}) {
                if (i >= lengths[kind == ControlKind::Knob ? 0 : 1]) continue;
                Slot slot = kind == ControlKind::Knob ? page.knobs[i] : page.buttons[i];
                json& row = kind == ControlKind::Knob ? knobs : buttons;
                if (!slot.kept.empty()) {
                    row.push_back(json::parse(slot.kept));
                    continue;
                }
                if (slot.empty())
                    if (auto blank = keptBlank(slot, std::clamp(layout.channelOf(slot.channel), 0, 15), placed)) {
                        row.push_back(*blank);
                        continue;
                    }
                bool custom = slot.customLabel;
                int cc = 0;
                if (slot.param && !canAssign(Parameter{slot.param->kind, slot.param->number})) {
                    if (warnings)
                        warnings->push_back(describe({p, kind, i}) + " (" + slot.label + ") is an " +
                                            kindName(slot.param->kind) +
                                            ", which a Kontrol S MK3 template can't send, so it was left empty.");
                    slot.param.reset();
                }
                if (slot.param) {
                    cc = slot.param->number;
                } else {
                    Slot blank;  // Komplete Kontrol's defaults for an unnamed control
                    blank.colour = slot.colour;
                    slot = blank;
                    cc = spare.next();
                    if (cc < 0) {  // every CC is in use: an empty control that sends nothing
                        row.push_back(nullptr);
                        continue;
                    }
                    slot.label = "CC " + std::to_string(cc);
                    custom = false;
                }
                int slotChannel = std::clamp(layout.channelOf(slot.channel), 0, 15);
                row.push_back(kind == ControlKind::Knob ? knobJson(slot, cc, slotChannel, custom)
                                                        : buttonJson(slot, cc, slotChannel, custom));
            }
        }
        json pageJson = {{"buttons", buttons}, {"knobs", knobs}};
        if (!page.name.empty()) pageJson["name"] = page.name;
        pages.push_back(pageJson);
    }
    doc["pages"] = pages;

    // Komplete Kontrol writes CRLF line endings and no newline at the end
    std::string text = doc.dump(4);
    std::string out;
    out.reserve(text.size() + text.size() / 16);
    for (char c : text) {
        if (c == '\n') out += '\r';
        out += c;
    }
    return out;
}

void saveKmt(const std::string& utf8Path, const Layout& layout, const Instrument& instrument,
             std::vector<std::string>* warnings) {
    std::string text = writeKmt(layout, instrument, warnings);
    std::ofstream out(toPath(utf8Path), std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Can't write " + utf8Path);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!out) throw std::runtime_error("Couldn't write all of " + utf8Path);
}

Layout parseKmt(const std::string& text) {
    json doc;
    try {
        doc = json::parse(text);
    } catch (const json::exception& e) {
        throw std::runtime_error(std::string("Not a valid .kmt file: ") + e.what());
    }
    if (!doc.is_object() || !doc.contains("pages") || !doc["pages"].is_array())
        throw std::runtime_error("Not a MIDI template: it has no pages");

    Layout layout;
    layout.name = doc.value("template_name", std::string());
    // "" is the keyboard's default colour
    layout.colour = doc.contains("color") && doc["color"].is_string() ? doc["color"].get<std::string>() : "Violet";

    // The template's channel is the one most of its controls send on, or else the first keyboard zone's
    const json& keyZones = doc.contains("keyboard_assignments") && doc["keyboard_assignments"].is_array()
                               ? doc["keyboard_assignments"]
                               : json::array();
    std::map<int, int> channelCounts;
    for (const json& pageJson : doc["pages"])
        for (const char* key : {"knobs", "buttons"})
            if (pageJson.is_object() && pageJson.contains(key) && pageJson[key].is_array())
                for (const json& control : pageJson[key])
                    if (int c = assignmentChannel(control); c >= 0) ++channelCounts[c];
    if (!channelCounts.empty())
        layout.midiChannel = std::max_element(channelCounts.begin(), channelCounts.end(),
                                              [](auto& a, auto& b) { return a.second < b.second; })->first;
    else if (!keyZones.empty() && keyZones[0].is_object())
        layout.midiChannel = keyZones[0].value("midi_channel", 0);
    layout.midiChannel = std::clamp(layout.midiChannel, 0, 15);
    layout.kmtBaseChannel = layout.midiChannel;

    layout.zones.clear();
    for (const json& z : keyZones) {
        if (!z.is_object()) continue;
        KeyZone zone;
        zone.highestKey = z.value("upper_key", 127);
        int channel = z.value("midi_channel", layout.midiChannel);
        zone.channel = channel == layout.midiChannel ? kTemplateChannel : channel;
        zone.transpose = z.value("semitones_transpose", 0);
        zone.followTemplateColour = false;
        zone.colour = z.contains("color") && z["color"].is_string() ? z["color"].get<std::string>() : "";
        zone.disabled = z.value("disable", false);
        zone.velocityCurve = z.contains("velocity_curve") && z["velocity_curve"].is_string()
                                 ? z["velocity_curve"].get<std::string>()
                                 : "";
        zone.priority = z.contains("priority") && z["priority"].is_string() ? z["priority"].get<std::string>() : "";
        zone.base = z.dump();
        layout.zones.push_back(zone);
    }
    if (layout.zones.empty()) layout.zones.emplace_back();

    layout.pages.clear();
    for (const json& pageJson : doc["pages"]) {
        Page page;
        for (ControlKind kind : {ControlKind::Knob, ControlKind::Button}) {
            const char* key = kind == ControlKind::Knob ? "knobs" : "buttons";
            int& count = kind == ControlKind::Knob ? page.knobsRead : page.buttonsRead;
            if (!pageJson.is_object() || !pageJson.contains(key) || !pageJson[key].is_array()) {
                count = 0;
                continue;
            }
            const json& controls = pageJson[key];
            count = std::min(kControlsPerRow, static_cast<int>(controls.size()));
            for (int i = 0; i < count; ++i)
                (kind == ControlKind::Knob ? page.knobs : page.buttons)[i] =
                    readSlot(controls[i], kind, layout.midiChannel);
        }
        if (pageJson.is_object() && pageJson.contains("name") && pageJson["name"].is_string())
            page.name = pageJson["name"].get<std::string>();
        layout.pages.push_back(page);
    }
    if (layout.pages.empty()) layout.pages.emplace_back();

    // "CC n" controls that already send the same CC, on the same channel, as a named control are written back
    // as they are even so (Komplete Kontrol's own spare buttons use CC 112 to 119, for one)
    std::set<std::pair<int, int>> named;
    for (const Page& page : layout.pages)
        for (int i = 0; i < kControlsPerRow; ++i)
            for (const Slot* slot : {&page.knobs[i], &page.buttons[i]})
                if (slot->param && slot->param->kind == ParamKind::CC)
                    named.insert({layout.channelOf(slot->channel), slot->param->number});
    for (Page& page : layout.pages)
        for (ControlKind kind : {ControlKind::Knob, ControlKind::Button})
            for (Slot& slot : kind == ControlKind::Knob ? page.knobs : page.buttons)
                if (slot.empty() && !slot.blank.empty())
                    slot.blankShared =
                        named.count({layout.channelOf(slot.channel), controlCc(json::parse(slot.blank))}) > 0;

    json base = doc;
    base["pages"] = json::array();
    base["keyboard_assignments"] = json::array();
    layout.kmtBase = base.dump();
    return layout;
}

namespace {

ControllerMapping readMapping(const json& node, int baseChannel) {
    ControllerMapping m;
    if (!node.is_object() || !node.contains("assignment") || !node.contains("behaviour")) return {false};
    const json& assignment = node["assignment"];
    const json& behaviour = node["behaviour"];
    if (!assignment.is_object() || assignment.size() != 1 || !behaviour.is_object() || behaviour.size() != 1)
        return {false};
    std::string kind = assignment.begin().key();
    const json& a = assignment.begin().value();
    if (!a.is_object() || (kind != "cc" && kind != "pitch_bend")) return {false};
    m.pitchBend = kind == "pitch_bend";
    m.cc = m.pitchBend ? 1 : a.value("midi_cc_number", -1);
    int channel = a.value("midi_channel", -1);
    if (m.cc < 0 || m.cc > 127 || channel < 0 || channel > 15) return {false};
    m.channel = channel == baseChannel ? kTemplateChannel : channel;
    std::string how = behaviour.begin().key();
    const json& b = behaviour.begin().value();
    if (!b.is_object()) return {false};
    if (how == "range") {
        m.minimum = b.value("min", -1);
        m.maximum = b.value("max", -1);
    } else if (how == "gate") {
        m.minimum = b.value("off", -1);
        m.maximum = b.value("on", -1);
    } else {
        return {false};
    }
    int top = m.pitchBend ? 16383 : 127;
    if (m.minimum < 0 || m.maximum > top || m.minimum > m.maximum) return {false};
    return m;
}

json writeMapping(const ControllerMapping& m, int baseChannel, bool gate) {
    int channel = m.channel == kTemplateChannel ? baseChannel : m.channel;
    json assignment = m.pitchBend ? json{{"pitch_bend", {{"midi_channel", channel}}}}
                                  : json{{"cc", {{"midi_cc_number", m.cc}, {"midi_channel", channel}}}};
    json behaviour = gate ? json{{"gate", {{"off", m.minimum}, {"on", m.maximum}}}}
                          : json{{"range", {{"max", m.maximum}, {"min", m.minimum}}}};
    return {{"assignment", assignment}, {"behaviour", behaviour}};
}

PedalSettings readPedal(const json& node, int baseChannel) {
    PedalSettings p;
    p.continuous.cc = 11;
    p.tip.cc = 64;
    p.ring.cc = 65;
    if (node.is_null()) return p;
    p.known = false;
    if (!node.is_object() || node.size() != 1) return p;
    const json& config = node.begin().value();
    if (!config.is_object() || !config.contains("configuration") || !config["configuration"].is_object()) return p;
    const json& settings = config["configuration"];
    if (node.contains("pedal_continuous_configuration")) {
        p.mode = PedalSettings::Mode::Continuous;
        p.continuous = readMapping(config.value("mapping", json()), baseChannel);
        if (config.size() != 2 || !p.continuous.known || p.continuous.pitchBend) return p;
        p.swapTipRing = settings.value("swap_tip_ring", false);
    } else if (node.contains("pedal_switch_configuration")) {
        p.mode = PedalSettings::Mode::Switch;
        p.tip = readMapping(config.value("mapping_tip", json()), baseChannel);
        p.ring = readMapping(config.value("mapping_ring", json()), baseChannel);
        if (config.size() != 3 || !p.tip.known || !p.ring.known || p.tip.pitchBend || p.ring.pitchBend) return p;
    } else {
        return p;
    }
    p.invert = settings.value("invert", false);
    p.known = true;
    return p;
}

json writePedal(const PedalSettings& p, int baseChannel) {
    switch (p.mode) {
        case PedalSettings::Mode::Off: return nullptr;
        case PedalSettings::Mode::Continuous:
            return {{"pedal_continuous_configuration",
                     {{"configuration", {{"invert", p.invert}, {"swap_tip_ring", p.swapTipRing}}},
                      {"mapping", writeMapping(p.continuous, baseChannel, false)}}}};
        case PedalSettings::Mode::Switch:
            return {{"pedal_switch_configuration",
                     {{"configuration", {{"invert", p.invert}}},
                      {"mapping_ring", writeMapping(p.ring, baseChannel, true)},
                      {"mapping_tip", writeMapping(p.tip, baseChannel, true)}}}};
    }
    return nullptr;
}

const json& child(const json& node, const char* a, const char* b) {
    static const json missing;
    if (!node.is_object() || !node.contains(a) || !node[a].is_object() || !node[a].contains(b)) return missing;
    return node[a][b];
}

}  // namespace

namespace {

const char kBase64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64Encode(const std::string& bytes) {
    std::string out;
    out.reserve((bytes.size() + 2) / 3 * 4);
    for (size_t i = 0; i < bytes.size(); i += 3) {
        unsigned n = static_cast<unsigned char>(bytes[i]) << 16;
        if (i + 1 < bytes.size()) n |= static_cast<unsigned char>(bytes[i + 1]) << 8;
        if (i + 2 < bytes.size()) n |= static_cast<unsigned char>(bytes[i + 2]);
        out += kBase64[(n >> 18) & 63];
        out += kBase64[(n >> 12) & 63];
        out += i + 1 < bytes.size() ? kBase64[(n >> 6) & 63] : '=';
        out += i + 2 < bytes.size() ? kBase64[n & 63] : '=';
    }
    return out;
}

std::string base64Decode(const std::string& text) {
    std::string out;
    unsigned n = 0;
    int bits = 0;
    for (char c : text) {
        const char* at = c ? std::strchr(kBase64, c) : nullptr;
        if (!at) continue;  // padding, line breaks
        n = (n << 6) | static_cast<unsigned>(at - kBase64);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out += static_cast<char>((n >> bits) & 0xFF);
        }
    }
    return out;
}

unsigned byteAt(const std::string& s, size_t i) { return i < s.size() ? static_cast<unsigned char>(s[i]) : 0; }
unsigned bigEndian16(const std::string& s, size_t i) { return byteAt(s, i) << 8 | byteAt(s, i + 1); }
unsigned littleEndian16(const std::string& s, size_t i) { return byteAt(s, i) | byteAt(s, i + 1) << 8; }
unsigned littleEndian24(const std::string& s, size_t i) { return littleEndian16(s, i) | byteAt(s, i + 2) << 16; }

}  // namespace

std::optional<PictureInfo> pictureInfo(const std::string& b) {
    if (b.size() >= 24 && b.compare(0, 8, "\x89PNG\r\n\x1a\n") == 0)
        return PictureInfo{"PNG", static_cast<int>(bigEndian16(b, 16) << 16 | bigEndian16(b, 18)),
                           static_cast<int>(bigEndian16(b, 20) << 16 | bigEndian16(b, 22))};
    if (b.size() >= 30 && b.compare(0, 4, "RIFF") == 0 && b.compare(8, 4, "WEBP") == 0) {
        std::string chunk = b.substr(12, 4);
        if (chunk == "VP8 ")
            return PictureInfo{"WebP", static_cast<int>(littleEndian16(b, 26) & 0x3FFF),
                               static_cast<int>(littleEndian16(b, 28) & 0x3FFF)};
        if (chunk == "VP8L") {
            unsigned bits = byteAt(b, 21) | byteAt(b, 22) << 8 | byteAt(b, 23) << 16 | byteAt(b, 24) << 24;
            return PictureInfo{"WebP", static_cast<int>((bits & 0x3FFF) + 1), static_cast<int>(((bits >> 14) & 0x3FFF) + 1)};
        }
        if (chunk == "VP8X")
            return PictureInfo{"WebP", static_cast<int>(littleEndian24(b, 24) + 1),
                               static_cast<int>(littleEndian24(b, 27) + 1)};
        return std::nullopt;
    }
    if (b.size() >= 4 && byteAt(b, 0) == 0xFF && byteAt(b, 1) == 0xD8) {
        // Walk the JPEG's segments to the frame header (SOF0 to SOF15, except DHT, JPG and DAC)
        size_t i = 2;
        while (i + 9 < b.size()) {
            if (byteAt(b, i) != 0xFF) return std::nullopt;
            unsigned marker = byteAt(b, i + 1);
            if (marker == 0xFF) {
                ++i;
                continue;
            }
            if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC)
                return PictureInfo{"JPEG", static_cast<int>(bigEndian16(b, i + 7)), static_cast<int>(bigEndian16(b, i + 5))};
            i += 2 + bigEndian16(b, i + 2);
        }
        return std::nullopt;
    }
    return std::nullopt;
}

std::string pictureDataUrl(const std::string& bytes, const PictureInfo& info) {
    std::string type = info.format == "PNG" ? "png" : info.format == "JPEG" ? "jpeg" : "webp";
    return "data:image/" + type + ";base64," + base64Encode(bytes);
}

std::optional<PictureInfo> dataUrlPictureInfo(const std::string& dataUrl) {
    size_t comma = dataUrl.find(',');
    if (dataUrl.rfind("data:image/", 0) != 0 || comma == std::string::npos) return std::nullopt;
    return pictureInfo(base64Decode(dataUrl.substr(comma + 1)));
}

TemplateOptions readOptions(const Layout& layout) {
    json doc = layout.kmtBase.empty() ? defaultTemplate() : json::parse(layout.kmtBase, nullptr, false);
    TemplateOptions o;
    if (doc.contains("image_data") && doc["image_data"].is_string()) o.picture = doc["image_data"].get<std::string>();
    o.hideName = doc.value("hide_template_name", false);
    if (doc.contains("midi_output_preference") && doc["midi_output_preference"].is_string())
        o.midiOutput = doc["midi_output_preference"].get<std::string>();
    return o;
}

void setOptions(Layout& layout, const TemplateOptions& options) {
    TemplateOptions before = readOptions(layout);
    if (before == options) return;
    json doc = layout.kmtBase.empty() ? defaultTemplate() : json::parse(layout.kmtBase);
    if (options.picture != before.picture) {
        if (!options.picture.empty() || doc.contains("image_data")) doc["image_data"] = options.picture;
    }
    if (options.hideName != before.hideName) doc["hide_template_name"] = options.hideName;
    if (options.midiOutput != before.midiOutput) {
        if (!options.midiOutput.empty())
            doc["midi_output_preference"] = options.midiOutput;
        else if (doc.contains("midi_output_preference"))
            doc["midi_output_preference"] = nullptr;
    }
    layout.kmtBase = doc.dump();
}

Controllers readControllers(const Layout& layout) {
    json doc = layout.kmtBase.empty() ? defaultTemplate() : json::parse(layout.kmtBase, nullptr, false);
    int base = layout.kmtBaseChannel;
    Controllers c;
    c.pitchWheel = readMapping(child(doc, "wheel_assignments", "Pitchbend"), base);
    c.modWheel = readMapping(child(doc, "wheel_assignments", "Modulation"), base);
    c.touchStrip = readMapping(child(doc, "touchstrip_assignments", "TouchStrip"), base);
    c.sustain = readPedal(child(doc, "pedal_assignments", "PedalSustain"), base);
    c.expression = readPedal(child(doc, "pedal_assignments", "PedalExpression"), base);
    c.assign1 = readPedal(child(doc, "pedal_assignments", "PedalAssign1"), base);
    c.assign2 = readPedal(child(doc, "pedal_assignments", "PedalAssign2"), base);
    return c;
}

void setControllers(Layout& layout, const Controllers& controllers) {
    Controllers before = readControllers(layout);
    if (before == controllers) return;
    json doc = layout.kmtBase.empty() ? defaultTemplate() : json::parse(layout.kmtBase);
    // Settle the channels first, so that the template's channel is the base: those following it are written on it
    int channel = std::clamp(layout.midiChannel, 0, 15);
    if (channel != layout.kmtBaseChannel)
        for (const char* key : {"pedal_assignments", "touchstrip_assignments", "wheel_assignments"})
            if (doc.contains(key)) setChannels(doc[key], layout.kmtBaseChannel, channel);
    layout.kmtBaseChannel = channel;

    auto setMapping = [&](const char* section, const char* key, const ControllerMapping& now,
                          const ControllerMapping& was) {
        if (now == was || !now.known || !was.known) return;
        doc[section][key] = writeMapping(now, channel, false);
    };
    setMapping("wheel_assignments", "Pitchbend", controllers.pitchWheel, before.pitchWheel);
    setMapping("wheel_assignments", "Modulation", controllers.modWheel, before.modWheel);
    setMapping("touchstrip_assignments", "TouchStrip", controllers.touchStrip, before.touchStrip);
    auto setPedal = [&](const char* key, const PedalSettings& now, const PedalSettings& was) {
        if (now == was || !now.known || !was.known) return;
        doc["pedal_assignments"][key] = writePedal(now, channel);
    };
    setPedal("PedalSustain", controllers.sustain, before.sustain);
    setPedal("PedalExpression", controllers.expression, before.expression);
    setPedal("PedalAssign1", controllers.assign1, before.assign1);
    setPedal("PedalAssign2", controllers.assign2, before.assign2);
    layout.kmtBase = doc.dump();
}

int blankCc(const Slot& slot) {
    if (!slot.empty() || slot.blank.empty()) return -1;
    return controlCc(json::parse(slot.blank, nullptr, false));
}

Layout loadKmt(const std::string& utf8Path) {
    std::ifstream in(toPath(utf8Path), std::ios::binary);
    if (!in) throw std::runtime_error("Can't open " + utf8Path);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (text.rfind("\xEF\xBB\xBF", 0) == 0) text.erase(0, 3);
    return parseKmt(text);
}

namespace {

const char* const kControllerKeys[] = {"pedal_assignments", "touchstrip_assignments", "wheel_assignments"};

// Every midi_channel value under a JSON node
void collectChannels(const json& node, std::set<int>& out) {
    if (node.is_object()) {
        for (const auto& [key, value] : node.items()) {
            if (key == "midi_channel" && value.is_number_integer()) out.insert(value.get<int>());
            else collectChannels(value, out);
        }
    } else if (node.is_array()) {
        for (const json& value : node) collectChannels(value, out);
    }
}

// Changes every midi_channel value under a JSON node that the map holds; returns whether any changed
bool mapChannels(json& node, const std::map<int, int>& to) {
    bool changed = false;
    if (node.is_object()) {
        for (auto& [key, value] : node.items()) {
            if (key == "midi_channel" && value.is_number_integer()) {
                auto it = to.find(value.get<int>());
                if (it != to.end() && it->second != value.get<int>()) {
                    value = it->second;
                    changed = true;
                }
            } else if (mapChannels(value, to)) {
                changed = true;
            }
        }
    } else if (node.is_array()) {
        for (json& value : node)
            if (mapChannels(value, to)) changed = true;
    }
    return changed;
}

// "1", "1 and 2", "1, 2 and 8 to 12": numbers from 0 shown from 1, runs joined
std::string numberList(const std::vector<int>& numbers) {
    std::vector<std::string> parts;
    for (size_t i = 0; i < numbers.size();) {
        size_t j = i;
        while (j + 1 < numbers.size() && numbers[j + 1] == numbers[j] + 1) ++j;
        std::string part = std::to_string(numbers[i] + 1);
        if (j > i + 1) part += " to " + std::to_string(numbers[j] + 1);
        else if (j == i + 1) parts.push_back(part), part = std::to_string(numbers[j] + 1);
        parts.push_back(part);
        i = j + 1;
    }
    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) out += i + 1 == parts.size() ? " and " : ", ";
        out += parts[i];
    }
    return out;
}

}  // namespace

std::vector<ChannelUse> channelUses(const Layout& layout) {
    std::map<int, ChannelUse> uses;
    auto use = [&](int channel) -> ChannelUse& {
        ChannelUse& u = uses[channel];
        u.channel = channel;
        return u;
    };
    use(layout.midiChannel).templateChannel = true;
    for (int p = 0; p < static_cast<int>(layout.pages.size()); ++p) {
        const Page& page = layout.pages[p];
        for (int i = 0; i < kControlsPerRow; ++i)
            for (const Slot* slot : {&page.knobs[i], &page.buttons[i]}) {
                if (slot->empty()) continue;
                std::set<int> channels;
                if (!slot->kept.empty()) {
                    collectChannels(json::parse(slot->kept, nullptr, false), channels);
                } else {
                    channels.insert(layout.channelOf(slot->channel));
                }
                for (int c : channels) {
                    if (c < 0 || c > 15) continue;
                    ChannelUse& u = use(c);
                    ++u.controls;
                    if (u.pages.empty() || u.pages.back() != p) u.pages.push_back(p);
                }
            }
    }
    for (size_t z = 0; z < layout.zones.size(); ++z) {
        if (layout.zones[z].disabled) continue;
        use(layout.channelOf(layout.zones[z].channel))
            .keys.push_back({layout.zoneLowestKey(static_cast<int>(z)), layout.zones[z].highestKey});
    }
    if (layout.kmtBase.empty()) {
        use(layout.midiChannel).controllers = true;
    } else {
        json doc = json::parse(layout.kmtBase, nullptr, false);
        std::set<int> channels;
        for (const char* key : kControllerKeys)
            if (doc.contains(key)) collectChannels(doc[key], channels);
        for (int c : channels) {
            // Those on the template's channel when it was read follow the template's channel
            int channel = c == layout.kmtBaseChannel ? layout.midiChannel : c;
            if (channel >= 0 && channel <= 15) use(channel).controllers = true;
        }
    }
    std::vector<ChannelUse> out;
    for (auto& [channel, u] : uses) out.push_back(u);
    return out;
}

std::string describeChannelUse(const ChannelUse& use) {
    std::vector<std::string> parts;
    if (use.controls)
        parts.push_back(std::to_string(use.controls) + (use.controls == 1 ? " control" : " controls") +
                        (use.pages.size() == 1 ? " on page " : " on pages ") + numberList(use.pages));
    for (const auto& [low, high] : use.keys)
        parts.push_back(low == high ? "key " + noteName(low) : "keys " + noteName(low) + " to " + noteName(high));
    if (use.controllers) parts.push_back("the wheels, pedals or touch strip");
    std::string text = use.templateChannel ? "the template's channel" : "";
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i == 0) text += text.empty() ? "" : ": ";
        else text += i + 1 == parts.size() ? " and " : ", ";
        text += parts[i];
    }
    return text.empty() ? "nothing" : text;
}

void remapChannels(Layout& layout, const std::map<int, int>& to) {
    auto mapped = [&](int channel) {
        auto it = to.find(channel);
        return it == to.end() ? channel : it->second;
    };
    for (Page& page : layout.pages)
        for (int i = 0; i < kControlsPerRow; ++i)
            for (Slot* slot : {&page.knobs[i], &page.buttons[i]}) {
                if (slot->channel != kTemplateChannel) slot->channel = mapped(slot->channel);
                if (!slot->kept.empty()) {
                    json kept = json::parse(slot->kept, nullptr, false);
                    if (!kept.is_discarded() && mapChannels(kept, to)) slot->kept = kept.dump();
                }
            }
    for (KeyZone& zone : layout.zones)
        if (zone.channel != kTemplateChannel) zone.channel = mapped(zone.channel);
    if (!layout.kmtBase.empty()) {
        // As setControllers does: those that follow the template's channel (on kmtBaseChannel) are first put on
        // the template's present channel, so every channel in the JSON is the one actually sent; then all are moved
        json doc = json::parse(layout.kmtBase, nullptr, false);
        bool changed = false;
        for (const char* key : kControllerKeys) {
            if (!doc.contains(key)) continue;
            if (layout.kmtBaseChannel != layout.midiChannel) {
                setChannels(doc[key], layout.kmtBaseChannel, layout.midiChannel);
                changed = true;
            }
            if (mapChannels(doc[key], to)) changed = true;
        }
        if (changed) layout.kmtBase = doc.dump();
        layout.kmtBaseChannel = mapped(layout.midiChannel);
    }
    layout.midiChannel = mapped(layout.midiChannel);
}

}  // namespace kmidi
