#include "Layout.h"

#include <algorithm>
#include <utility>

namespace kmidi {

// Every one of these is used in templates posted in the Native Instruments forum, made with Komplete Kontrol
const std::vector<std::string> kConfirmedColours = {"Violet", "Fuchsia",  "Red",     "Mint",      "Orange",
                                                    "LightOrange", "WarmYellow", "Yellow", "Lime", "Green",
                                                    "Cyan",   "Turquoise", "Blue",   "Plum",      "Purple",
                                                    "Magenta", "White"};
const std::vector<std::string> kColours = [] {
    std::vector<std::string> all{""};
    all.insert(all.end(), kConfirmedColours.begin(), kConfirmedColours.end());
    all.push_back("Black");
    return all;
}();

// The display modes used in templates posted in the Native Instruments forum, named as kmtHelper (a template
// editor posted there) names them where it isn't plain what they show
const std::vector<KnobDisplayInfo> kKnobDisplays = {
    {KnobDisplay::Integer, "unipolar_int", "Whole number"},
    {KnobDisplay::Percent, "unipolar_percent", "Percent"},
    {KnobDisplay::BipolarInteger, "bipolar_int", "Whole number either side of the middle"},
    {KnobDisplay::BipolarPercent, "bipolar_percent", "Percent either side of the middle"},
    {KnobDisplay::BipolarPercent50, "bipolar_percent_50", "Percent either side of the middle, to 50"},
    {KnobDisplay::VolumeDb, "gm_volume_db", "Volume in decibels"},
};

const KnobDisplayInfo& knobDisplayInfo(KnobDisplay display) {
    return kKnobDisplays[static_cast<size_t>(display)];
}

std::optional<KnobDisplay> knobDisplayFromKmt(const std::string& kmtName) {
    for (const KnobDisplayInfo& info : kKnobDisplays)
        if (kmtName == info.kmtName) return info.display;
    return std::nullopt;
}

std::vector<std::string> colourChoices(const std::string& current) {
    std::vector<std::string> choices = kColours;
    if (std::find(choices.begin(), choices.end(), current) == choices.end()) choices.push_back(current);
    return choices;
}

std::string colourLabel(const std::string& colour) {
    if (colour.empty()) return "The keyboard's default";
    std::string label;
    for (size_t i = 0; i < colour.size(); ++i) {
        char c = colour[i];
        if (i > 0 && c >= 'A' && c <= 'Z') {
            label += ' ';
            c = static_cast<char>(c - 'A' + 'a');
        }
        label += c;
    }
    return label;
}

bool Page::empty() const {
    for (int i = 0; i < kControlsPerRow; ++i)
        if (!knobs[i].empty() || !buttons[i].empty()) return false;
    return true;
}

std::string describe(SlotId id) {
    return "Page " + std::to_string(id.page + 1) + (id.kind == ControlKind::Knob ? ", knob " : ", button ") +
           std::to_string(id.index + 1);
}

bool canAssign(const Parameter& parameter) {
    return parameter.kind == ParamKind::CC || parameter.kind == ParamKind::Program || parameter.kind == ParamKind::Note;
}

std::string noteDescription(int note) {
    return noteName(note) + ", note " + std::to_string(note) + (note == 60 ? ", middle C" : "");
}

std::string parameterSendsText(const Parameter& parameter) {
    if (parameter.kind == ParamKind::Note && parameter.pitch >= 0)
        return "Note " + noteName(parameter.pitch) + " (" + std::to_string(parameter.pitch) + ")";
    return sendsText(parameter.ref());
}

std::string noteName(int note) {
    static const char* const names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    note = std::clamp(note, 0, 127);
    return names[note % 12] + std::to_string(note / 12 - 2);
}

namespace {

// For a parameter whose named values each start a band of its range (0 = Off, 43 = 1/2, 85 = On), the smallest
// step that lands in each band in turn, starting from the first value; 0 if there is none.
int stepThroughBands(const Parameter& parameter) {
    std::vector<int> values;
    for (const auto& [value, name] : parameter.valueNames) values.push_back(value);
    if (values.size() < 3 || values.front() < 0 || values.back() > 127) return 0;
    int top = std::clamp(parameter.maximum, values.back(), 127);
    for (int step = 1; step <= 127; ++step) {
        bool fits = true;
        for (size_t k = 1; k < values.size() && fits; ++k) {
            int value = values.front() + static_cast<int>(k) * step;
            int end = k + 1 < values.size() ? values[k + 1] : top + 1;
            fits = value >= values[k] && value < end;
        }
        if (fits) return step;
    }
    return 0;
}

// The distance between a parameter's named values if it is the same between each, or 0 if it isn't or there is only one
int evenStep(const Parameter& parameter) {
    int step = 0, previous = 0;
    bool first = true;
    for (const auto& [value, name] : parameter.valueNames) {
        if (!first) {
            if (step && value - previous != step) return 0;
            step = value - previous;
        }
        previous = value;
        first = false;
    }
    return step;
}

}  // namespace

Slot makeSlot(const Parameter& parameter, ControlKind kind) {
    Slot slot;
    slot.param = parameter.ref();
    slot.label = trim(parameter.name);
    slot.minimum = std::clamp(parameter.minimum, 0, 127);
    slot.maximum = std::clamp(parameter.maximum, slot.minimum, 127);
    if (parameter.kind == ParamKind::Note) {
        // As in the note buttons of templates posted in the Native Instruments forum: toggling 0 and 127
        slot.label = "Note " + noteName(slot.pitch);
        slot.minimum = 0;
        slot.maximum = 127;
        if (parameter.pitch >= 0) {
            slot.pitch = std::clamp(parameter.pitch, 0, 127);
            slot.label = trim(parameter.name);
            slot.mode = ButtonMode::Gate;  // like the pad or key it stands for
        }
        return slot;
    }
    if (kind != ControlKind::Button) return slot;
    if (parameter.exactValues && !parameter.valueNames.empty()) {
        int step = evenStep(parameter);
        slot.minimum = std::clamp(parameter.valueNames.begin()->first, 0, 127);
        if (step > 0) {
            slot.mode = ButtonMode::Increment;
            slot.step = step;
            slot.maximum = std::clamp(parameter.valueNames.rbegin()->first, slot.minimum, 127);
        } else {
            slot.mode = ButtonMode::Trigger;
            slot.maximum = slot.minimum;
            slot.minimum = 0;
            slot.label = parameter.valueNames.begin()->second;
        }
        return slot;
    }
    if (parameter.kind == ParamKind::Program) {
        slot.mode = ButtonMode::Increment;
        return slot;
    }
    // Named values (more than two) are stepped through, one press for each
    if (int step = stepThroughBands(parameter)) {
        int count = static_cast<int>(parameter.valueNames.size());
        slot.mode = ButtonMode::Increment;
        slot.minimum = parameter.valueNames.begin()->first;
        slot.step = step;
        slot.maximum = std::min(127, slot.minimum + (count - 1) * step);
        return slot;
    }
    // A switch toggles between its two values; anything else with a few values steps through them
    int count = slot.maximum - slot.minimum + 1;
    slot.mode = isToggle(parameter) || count <= 2 || count > 32 ? ButtonMode::Toggle : ButtonMode::Increment;
    return slot;
}

Slot& Layout::at(SlotId id) {
    ensurePages(id.page + 1);
    Page& page = pages[id.page];
    return id.kind == ControlKind::Knob ? page.knobs[id.index] : page.buttons[id.index];
}

const Slot& Layout::at(SlotId id) const {
    const Page& page = pages.at(id.page);
    return id.kind == ControlKind::Knob ? page.knobs[id.index] : page.buttons[id.index];
}

std::optional<SlotId> Layout::find(ParamRef ref) const {
    std::vector<SlotId> all = findAll(ref);
    if (all.empty()) return std::nullopt;
    return all.front();
}

std::vector<SlotId> Layout::findAll(ParamRef ref) const {
    std::vector<SlotId> result;
    for (int p = 0; p < static_cast<int>(pages.size()); ++p)
        for (ControlKind kind : {ControlKind::Knob, ControlKind::Button})
            for (int i = 0; i < kControlsPerRow; ++i)
                if (at({p, kind, i}).param == ref) result.push_back(SlotId{p, kind, i});
    return result;
}

std::vector<SlotId> Layout::placesOf(const Parameter& parameter) const {
    std::vector<SlotId> places = findAll(parameter.ref());
    if (parameter.kind == ParamKind::Note && parameter.pitch >= 0)
        std::erase_if(places, [&](SlotId id) { return at(id).pitch != parameter.pitch; });
    return places;
}

void Layout::ensurePages(int count) {
    while (static_cast<int>(pages.size()) < count) pages.emplace_back();
}

void Layout::takeOut(const Parameter& parameter) {
    if (parameter.kind == ParamKind::Program || parameter.kind == ParamKind::Note || parameter.exactValues)
        return;
    for (SlotId id : findAll(parameter.ref()))
        if (at(id).channel == kTemplateChannel) clear(id);
}

void Layout::assign(SlotId id, const Parameter& parameter) {
    takeOut(parameter);
    at(id) = makeSlot(parameter, id.kind);
}

SlotId Layout::assignNext(const Parameter& parameter, ControlKind kind, SlotId from) {
    takeOut(parameter);
    int n = from.kind == kind ? linear(from) : from.page * kControlsPerRow;
    while (!at(fromLinear(n, kind)).empty()) ++n;  // at() adds pages as needed
    SlotId id = fromLinear(n, kind);
    at(id) = makeSlot(parameter, kind);
    return id;
}

SlotId Layout::assignProgramButtons(const Parameter& programChange, SlotId from) {
    SlotId down = assignNext(programChange, ControlKind::Button, from);
    Slot& downSlot = at(down);
    downSlot.label = "Program -";
    downSlot.step = -1;
    SlotId up = assignNext(programChange, ControlKind::Button, down);
    at(up).label = "Program +";
    return up;
}

void Layout::clear(SlotId id) { at(id) = Slot{}; }

std::optional<SlotId> Layout::move(SlotId id, int delta) {
    int target = linear(id) + delta;
    if (target < 0) return std::nullopt;
    SlotId to = fromLinear(target, id.kind);
    std::swap(at(id), at(to));
    return to;
}

std::optional<SlotId> Layout::moveToPage(SlotId id, int delta) {
    int page = id.page + delta;
    if (page < 0) return std::nullopt;
    SlotId to{page, id.kind, id.index};
    std::swap(at(id), at(to));
    return to;
}

std::optional<SlotId> Layout::switchKind(SlotId id, const Instrument& instrument) {
    const Slot& slot = at(id);
    if (!slot.editable() || slot.param->kind == ParamKind::Note) return std::nullopt;
    ControlKind other = id.kind == ControlKind::Knob ? ControlKind::Button : ControlKind::Knob;
    std::string label = slot.label;
    int channel = slot.channel;
    Parameter parameter;
    if (slot.param->kind == ParamKind::Program) {
        parameter = programChangeParameter(instrument);
    } else if (const Parameter* known = instrument.find(*slot.param)) {
        parameter = *known;
    } else {
        parameter.kind = slot.param->kind;
        parameter.number = slot.param->number;
        parameter.name = label;
    }
    clear(id);
    // Placed by hand rather than with assignNext, which would take the parameter out of another channel's slot
    int n = linear(SlotId{id.page, other, id.index});
    while (!at(fromLinear(n, other)).empty()) ++n;
    SlotId to = fromLinear(n, other);
    Slot& moved = at(to) = makeSlot(parameter, other);
    moved.label = label;  // keep a label the user has edited
    moved.channel = channel;
    return to;
}

void Layout::addPage() { pages.emplace_back(); }

void Layout::removeEmptyTrailingPages() {
    while (pages.size() > 1 && pages.back().empty()) pages.pop_back();
}

int Layout::copyPages(int first, int last, int channel) {
    int count = static_cast<int>(pages.size());
    first = std::clamp(first, 0, count - 1);
    last = std::clamp(last, first, count - 1);
    int start = count;
    for (int p = first; p <= last; ++p) {
        Page page = pages[p];
        for (int i = 0; i < kControlsPerRow; ++i)
            for (Slot* slot : {&page.knobs[i], &page.buttons[i]})
                if (slot->editable())
                    slot->channel = channel == midiChannel ? kTemplateChannel : channel;
                else if (slot->empty())
                    *slot = Slot{};  // a fresh blank, so the copy doesn't send the original blank's CC as well
        pages.push_back(page);
    }
    return start;
}

void Layout::splitKeyboard(int lowestUpperKey, int lowerChannel, int upperChannel) {
    KeyZone lower, upper;
    lower.highestKey = std::clamp(lowestUpperKey, 1, 127) - 1;
    lower.channel = lowerChannel;
    upper.highestKey = 127;
    upper.channel = upperChannel;
    zones = {lower, upper};
}

void Layout::wholeKeyboard(int channel) {
    KeyZone zone;
    zone.channel = channel;
    zones = {zone};
}

int Layout::zoneLowestKey(int index) const { return index <= 0 ? 0 : zones[index - 1].highestKey + 1; }

bool Layout::splitZone(int index) {
    if (index < 0 || index >= static_cast<int>(zones.size())) return false;
    int lowest = zoneLowestKey(index), highest = zones[index].highestKey;
    if (highest <= lowest) return false;
    int lowerTop = lowest < 60 && 60 <= highest ? 59 : (lowest + highest) / 2;
    KeyZone upper = zones[index];
    upper.channel = (channelOf(upper.channel) + 1) % 16;
    if (upper.channel == midiChannel) upper.channel = kTemplateChannel;
    zones[index].highestKey = lowerTop;
    zones.insert(zones.begin() + index + 1, upper);
    return true;
}

bool Layout::joinZoneWithNext(int index) {
    if (index < 0 || index + 1 >= static_cast<int>(zones.size())) return false;
    zones[index].highestKey = zones[index + 1].highestKey;
    zones.erase(zones.begin() + index + 1);
    return true;
}

// As kmtHelper, a template editor posted in the Native Instruments forum, lists them
const std::vector<VelocityCurveInfo> kVelocityCurves = {
    {"", "The keyboard's setting"}, {"soft1", "Soft 1"}, {"soft2", "Soft 2"}, {"soft3", "Soft 3"},
    {"linear", "Linear"},           {"hard1", "Hard 1"}, {"hard2", "Hard 2"}, {"hard3", "Hard 3"},
};

Layout autoLayout(const Instrument& instrument) {
    Layout layout;
    layout.name = instrument.name;

    if (!instrument.macros.empty()) {
        for (const auto& [encoder, name] : instrument.macros) {
            const Parameter* p = instrument.findByName(name);
            if (!p || !canAssign(*p) || layout.find(p->ref())) continue;
            layout.assign({encoder / kControlsPerRow, ControlKind::Knob, encoder % kControlsPerRow}, *p);
        }
        return layout;
    }

    SlotId nextKnob{0, ControlKind::Knob, 0}, nextButton{0, ControlKind::Button, 0};
    bool anyCc = false;
    for (const Parameter& p : instrument.parameters) {
        if (p.kind != ParamKind::CC || isUnassignedName(p.name)) continue;
        // Bank select, data entry and RPN/NRPN selection aren't useful on a knob
        if (p.number == 0 || p.number == 32 || p.number == 6 || p.number == 38 || (p.number >= 98 && p.number <= 101))
            continue;
        anyCc = true;
        if (isToggle(p))
            nextButton = layout.assignNext(p, ControlKind::Button, nextButton);
        else
            nextKnob = layout.assignNext(p, ControlKind::Knob, nextKnob);
    }
    if (!anyCc && !instrument.presets.empty()) {
        Parameter program = programChangeParameter(instrument);
        layout.assignProgramButtons(program, nextButton);
        layout.at(layout.assignNext(program, ControlKind::Knob, nextKnob)).label = "Program";
    }
    return layout;
}

Layout layOutAgain(const Layout& current, const Instrument& instrument) {
    Layout layout = current;
    layout.pages = autoLayout(instrument).pages;
    return layout;
}

}  // namespace kmidi
