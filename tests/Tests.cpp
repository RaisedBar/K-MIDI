// Self-contained tests for KMidiCore.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "History.h"
#include "InsLoader.h"
#include "Kmt.h"
#include "Layout.h"
#include "Library.h"
#include "Reabank.h"
#include "TomlLoader.h"

using namespace kmidi;
using nlohmann::json;

static int g_failures = 0, g_checks = 0;
#define CHECK(cond)                                                       \
    do {                                                                  \
        ++g_checks;                                                       \
        if (!(cond)) {                                                    \
            ++g_failures;                                                 \
            std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                 \
    } while (0)

static const std::string kData = KMIDI_TEST_DATA;
static const std::string kSample = std::string(KMIDI_SAMPLES) + "/kmt/Korg OPSIX Module-SE.kmt";

static std::string readBytes(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

static void testIns() {
    InsLoader loader;
    loader.addFile(kData + "/a-synth.ins");
    loader.addFile(kData + "/b-other.ins");
    CHECK((loader.instrumentNames(0) == std::vector<std::string>{"General MIDI", "Synth", "Looper"}));

    Instrument synth = loader.instrument(0, "Synth");
    CHECK(synth.source == "a-synth");
    // Controllers in number order, then RPNs and NRPNs
    CHECK(synth.parameters.size() == 6);
    CHECK(synth.parameters[0].number == 64 && synth.parameters[0].name == "Sustain");
    CHECK(synth.parameters[1].number == 71 && synth.parameters[1].name == "Resonance");
    CHECK(synth.parameters[3].number == 80 && synth.parameters[3].name == "Chorus On/Off");
    CHECK(synth.parameters[4].kind == ParamKind::RPN && synth.parameters[4].number == 0);
    CHECK(synth.parameters[5].kind == ParamKind::NRPN && synth.parameters[5].number == 1000);

    // Presets: bank 0 (factory), 128 (user, BasedOn factory), then the numbered list for any bank.
    // BankSelMethod=1 is CC 0 only.
    CHECK(synth.presets.size() == 2 + 3 + 128);
    CHECK(synth.presets[0].name == "Fat Bass" && synth.presets[0].bankMsb == 0 && synth.presets[0].bankLsb == -1);
    CHECK(synth.presets[3].name == "My Lead" && synth.presets[3].program == 1);
    CHECK(synth.presets[5].name == "Program 1" && synth.presets[5].bankMsb == -1);

    // Lists BasedOn each other don't loop forever
    Instrument looper = loader.instrument(0, "Looper");
    CHECK(looper.presets.size() == 2);

    // A list from another file
    Instrument borrower = loader.instrument(1, "Borrower");
    CHECK(borrower.presets.size() == 2 && borrower.presets[0].name == "Fat Bass");
    CHECK(borrower.presets[0].bankMsb == -1 && borrower.presets[0].bankLsb == -1);

    // General MIDI has no Patch entries, so uses the patch list of its own name
    CHECK(loader.instrument(0, "General MIDI").presets.size() == 3);
}

static void testToml() {
    Instrument poly = loadTomlInstrument(kData + "/lib/Test Poly.toml");
    CHECK(poly.name == "Test Poly");
    CHECK(poly.parameters.size() == 9);
    const Parameter* resonance = poly.find({ParamKind::CC, 71});
    CHECK(resonance && resonance->name == "Resonance" && resonance->maximum == 100);
    const Parameter* shape = poly.find({ParamKind::CC, 81});
    CHECK(shape && shape->valueNames.size() == 2 && shape->valueNames.at(1) == "saw");
    const Parameter* sync = poly.find({ParamKind::CC, 82});
    CHECK(sync && isToggle(*sync) && sync->valueNames.at(1) == "synced");
    const Parameter* envelope = poly.find({ParamKind::NRPN, 1000});
    CHECK(envelope && envelope->maximum == 164 && !canAssign(*envelope));
    CHECK(poly.presets.size() == 3 && poly.presets[0].bankMsb == 1 && poly.presets[2].name == "Init");

    Instrument virt = loadTomlInstrument(kData + "/virtual.toml");
    CHECK(virt.isVirtual() && virt.basedOn == "test poly" && virt.macros.size() == 4);

    std::vector<std::string> unknown;
    auto resolved = resolveFromLibrary(virt, librarySearchDirs(kData + "/virtual.toml"), &unknown);
    CHECK(resolved.has_value());
    if (resolved) {
        CHECK(resolved->name == "Test Poly (Macros)" && resolved->parameters.size() == 9);
        CHECK(resolved->macros.size() == 3);
        CHECK((unknown == std::vector<std::string>{"No Such Parameter"}));
        Layout layout = autoLayout(*resolved);
        CHECK(layout.pages.size() == 2);
        CHECK(layout.at({0, ControlKind::Knob, 0}).label == "Cutoff");
        CHECK(layout.at({0, ControlKind::Knob, 1}).label == "Resonance");
        CHECK(layout.at({0, ControlKind::Knob, 2}).empty());
        CHECK(layout.at({1, ControlKind::Knob, 1}).label == "Volume");
    }
}

// A folder whose name only starts the same as another's is searched too; a folder inside another isn't searched twice
static void testLibraryFolders() {
    namespace fs = std::filesystem;
    const fs::path base = fs::temp_directory_path() / "k-midi-library-test";
    fs::remove_all(base);
    const fs::path library = base / "data" / "instruments";
    fs::create_directories(library / "Maker");
    fs::create_directories(base / "data" / "instruments 2");
    CHECK(librarySearchDirs((library / "Maker" / "x.toml").string()).size() == 1);
    CHECK(librarySearchDirs((base / "data" / "instruments 2" / "x.toml").string()).size() == 2);
    fs::remove_all(base);
}

static void testReabank() {
    Instrument bank = loadReabank(kData + "/Test.reabank");
    CHECK(bank.name == "Test" && bank.parameters.empty());
    CHECK(bank.presets.size() == 4);
    CHECK(bank.presets[0].name == "Before Any Bank" && bank.presets[0].bankMsb == -1);
    CHECK(bank.presets[1].bankMsb == 0 && bank.presets[1].bankLsb == 1 && bank.presets[1].bankName == "Factory B");
    CHECK(bank.presets[2].name == "Big   Pad" && bank.presets[2].program == 1);
    CHECK(bank.presets[3].bankMsb == -1 && bank.presets[3].program == 127);
    CHECK(loadInstrumentFile(kData + "/Test.reabank").size() == 1);
}

static void testLayout() {
    Instrument poly = loadTomlInstrument(kData + "/lib/Test Poly.toml");
    Layout layout = autoLayout(poly);
    // Bank select and "Reserved" are left out; switches go on buttons
    CHECK(!layout.find({ParamKind::CC, 0}) && !layout.find({ParamKind::CC, 90}));
    CHECK(layout.at({0, ControlKind::Knob, 0}).label == "Volume");
    CHECK(layout.at({0, ControlKind::Knob, 1}).label == "Resonance" && layout.at({0, ControlKind::Knob, 1}).maximum == 100);
    CHECK(layout.at({0, ControlKind::Button, 0}).label == "Chorus On/Off");
    CHECK(layout.at({0, ControlKind::Button, 1}).label == "Sync" && layout.at({0, ControlKind::Button, 1}).maximum == 1);
    CHECK(layout.at({0, ControlKind::Knob, 3}).label == "LFO Shape");
    CHECK(!layout.find({ParamKind::NRPN, 1000}));

    // Moving down swaps with the next knob, and past knob 8 onto a new page
    SlotId volume{0, ControlKind::Knob, 0};
    auto moved = layout.move(volume, 1);
    CHECK(moved && *moved == (SlotId{0, ControlKind::Knob, 1}));
    CHECK(layout.at({0, ControlKind::Knob, 0}).label == "Resonance");
    CHECK(!layout.move(SlotId{0, ControlKind::Knob, 0}, -1));
    auto last = layout.move(SlotId{0, ControlKind::Knob, 7}, 1);
    CHECK(last && last->page == 1 && layout.pages.size() == 2);
    layout.removeEmptyTrailingPages();
    CHECK(layout.pages.size() == 1);
    auto nextPage = layout.moveToPage(SlotId{0, ControlKind::Knob, 1}, 1);
    CHECK(nextPage && *nextPage == (SlotId{1, ControlKind::Knob, 1}) && layout.at(*nextPage).label == "Volume");

    // Switching a knob to a button keeps its label; assigning again moves rather than copies
    auto button = layout.switchKind(*nextPage, poly);
    CHECK(button && button->kind == ControlKind::Button && button->page == 1 && layout.at(*button).label == "Volume");
    SlotId placed = layout.assignNext(*poly.find({ParamKind::CC, 7}), ControlKind::Knob, SlotId{0, ControlKind::Knob, 0});
    CHECK(placed.page == 0 && layout.at(placed).label == "Volume" && layout.at(*button).empty());
}


static void testHistory() {
    Instrument poly = loadTomlInstrument(kData + "/lib/Test Poly.toml");
    Layout layout = autoLayout(poly);
    History history;
    CHECK(history.atSaved() && !history.canUndo() && !history.canRedo());

    // A move, then undo and redo
    Layout before = layout;
    SlotId volume{0, ControlKind::Knob, 0};
    auto moved = layout.move(volume, 1);
    history.record("Move Volume right", before, volume);
    CHECK(history.canUndo() && history.undoDescription() == "Move Volume right" && !history.atSaved());
    HistoryEntry back = history.undo(layout, moved);
    layout = back.layout;
    CHECK(layout.at(volume).label == "Volume" && back.selection == volume);
    CHECK(history.atSaved() && history.canRedo() && history.redoDescription() == "Move Volume right");
    HistoryEntry forward = history.redo(layout, back.selection);
    layout = forward.layout;
    CHECK(layout.at(*moved).label == "Volume" && forward.selection == moved && !history.atSaved());

    // Typing in the name field merges into one change, until the template is saved
    history.markSaved();
    for (const char* name : {"A", "AB", "ABC"}) {
        Layout b = layout;
        layout.name = name;
        history.record("Change template name", b, std::nullopt, true);
    }
    Layout b = layout;
    layout.name = "ABCD";
    history.record("Change template name", b, std::nullopt, true);
    layout = history.undo(layout, std::nullopt).layout;
    CHECK(layout.name == "Test Poly" && history.atSaved());
    CHECK(history.undoDescription() == "Move Volume right");

    // After an undo, a new change starts a new entry rather than joining an older one
    layout = history.redo(layout, std::nullopt).layout;
    CHECK(layout.name == "ABCD");
    layout = history.undo(layout, std::nullopt).layout;
    b = layout;
    layout.name = "X";
    history.record("Change template name", b, std::nullopt, true);
    CHECK(!history.canRedo() && history.undoDescription() == "Change template name");
    layout = history.undo(layout, std::nullopt).layout;
    CHECK(layout.name == "Test Poly" && history.undoDescription() == "Move Volume right");

    // A change made after undoing past the saved state means it can't be reached again
    history.clear();
    b = layout;
    layout.name = "Saved";
    history.record("Change template name", b, std::nullopt);
    history.markSaved();
    layout = history.undo(layout, std::nullopt).layout;
    CHECK(!history.atSaved());
    b = layout;
    layout.colour = "Red";
    history.record("Change colour", b, std::nullopt);
    CHECK(!history.atSaved());
    layout = history.undo(layout, std::nullopt).layout;
    CHECK(!history.atSaved());
}

static void testKmt() {
    // The sample made by Komplete Kontrol reads, and writes back with the same structure
    Layout sample = loadKmt(kSample);
    CHECK(sample.name == "Korg OPSIX Module/SE" && sample.pages.size() == 2);
    CHECK(sample.at({0, ControlKind::Knob, 0}).label == "Volume" && sample.at({0, ControlKind::Knob, 0}).maximum == 100);
    CHECK(sample.at({0, ControlKind::Knob, 1}).minimum == 1);
    CHECK(sample.at({0, ControlKind::Button, 2}).mode == ButtonMode::Increment &&
          sample.at({0, ControlKind::Button, 2}).maximum == 39);
    CHECK(sample.at({0, ControlKind::Button, 0}).colour == "Red");
    CHECK(sample.pages[1].empty());  // its second page has only Komplete Kontrol's own "CC n" controls

    std::string original = readBytes(kSample);
    Instrument none;
    std::string written = writeKmt(sample, none);
    json a = json::parse(original), b = json::parse(written);
    CHECK(a["pages"][0] == b["pages"][0]);
    CHECK(a["image_data"] == b["image_data"] && a["pedal_assignments"] == b["pedal_assignments"]);
    CHECK(written.find("\r\n") != std::string::npos && written.find("\n") == written.find("\r\n") + 1);
    CHECK(written.substr(0, 20) == original.substr(0, 20));  // same indenting and key order

    // A new template from an instrument has the same keys as the sample, at every level
    Instrument poly = loadTomlInstrument(kData + "/lib/Test Poly.toml");
    Layout layout = autoLayout(poly);
    layout.midiChannel = 2;
    layout.assign({0, ControlKind::Knob, 7}, *poly.find({ParamKind::NRPN, 1000}));  // can't be sent
    std::vector<std::string> warnings;
    json fresh = json::parse(writeKmt(layout, poly, &warnings));
    CHECK(warnings.size() == 1);
    std::function<bool(const json&, const json&)> sameKeys = [&](const json& x, const json& y) {
        if (x.is_object() != y.is_object()) return false;
        if (!x.is_object()) return true;
        for (auto& [key, value] : x.items()) {
            if (key == "image_data" || key == "hide_template_name") continue;  // optional in a template
            if (!y.contains(key)) {
                std::printf("missing key %s\n", key.c_str());
                return false;
            }
            if (!y[key].is_null() && !value.is_null() && value.is_object() && !sameKeys(value, y[key])) return false;
        }
        return true;
    };
    CHECK(sameKeys(a, fresh));
    CHECK(sameKeys(a["pages"][0]["knobs"][0], fresh["pages"][0]["knobs"][0]));
    CHECK(sameKeys(a["pages"][0]["buttons"][0], fresh["pages"][0]["buttons"][0]));
    CHECK(fresh["pages"][0]["knobs"][0]["mapping"]["assignment"]["cc"]["midi_channel"] == 2);
    CHECK(fresh["keyboard_assignments"][0]["midi_channel"] == 2);
    CHECK(fresh["pages"][0]["buttons"][0]["mapping"]["behaviour"]["toggle"]["on"] == 127);
    CHECK(fresh["pages"][0]["knobs"][3]["label"] == "LFO Shape");
    // Empty controls get CCs the instrument doesn't use
    const json& blank = fresh["pages"][0]["knobs"][7];
    int cc = blank["mapping"]["assignment"]["cc"]["midi_cc_number"];
    CHECK(blank["custom_label"] == false && blank["label"] == "CC " + std::to_string(cc));
    CHECK(!poly.find({ParamKind::CC, cc}));

    // And reads back as the same layout
    Layout back = parseKmt(fresh.dump());
    CHECK(back.at({0, ControlKind::Knob, 0}).label == "Volume" && back.at({0, ControlKind::Knob, 7}).empty());
    CHECK(back.midiChannel == 2);
}

static const std::string kUdoSample = std::string(KMIDI_SAMPLES) + "/kmt/UDO Super 6.kmt";

static void testProgramChange() {
    // The UDO sample's preset buttons, as Komplete Kontrol wrote them
    Layout udo = loadKmt(kUdoSample);
    const Slot& down = udo.at({0, ControlKind::Button, 6});
    const Slot& up = udo.at({0, ControlKind::Button, 7});
    CHECK(down.param == (ParamRef{ParamKind::Program, 0}) && down.mode == ButtonMode::Increment && down.step == -1);
    CHECK(down.label == "\xC2\xAB Preset" && !down.customLabel && down.wrap && down.maximum == 127);
    CHECK(up.param == (ParamRef{ParamKind::Program, 0}) && up.step == 1);
    // Buttons that send one value, and knobs shown in ways K-MIDI doesn't offer
    for (int i = 4; i < 8; ++i) {
        const Slot& chorus = udo.at({6, ControlKind::Button, i});
        CHECK(chorus.mode == ButtonMode::Trigger && chorus.maximum == (i - 4) * 32);
    }
    CHECK(udo.at({1, ControlKind::Knob, 4}).display == KnobDisplay::BipolarInteger &&
          udo.at({1, ControlKind::Knob, 4}).otherDisplay.empty());
    CHECK(udo.at({0, ControlKind::Knob, 0}).label == "Cutoff");  // not custom, but not Komplete Kontrol's "CC n"

    // Every control the sample has comes back the same
    Instrument none;
    json original = json::parse(readBytes(kUdoSample));
    json written = json::parse(writeKmt(udo, none));
    int compared = 0;
    for (size_t p = 0; p < original["pages"].size(); ++p)
        for (const char* row : {"knobs", "buttons"})
            for (size_t i = 0; i < original["pages"][p][row].size(); ++i) {
                const json& control = original["pages"][p][row][i];
                if (control.is_null()) continue;
                ++compared;
                if (control != written["pages"][p][row][i])
                    std::printf("differs: page %zu %s %zu\n", p + 1, row, i + 1);
                CHECK(control == written["pages"][p][row][i]);
            }
    CHECK(compared > 60);
    CHECK(written["keyboard_assignments"] == original["keyboard_assignments"]);
    CHECK(written["wheel_assignments"] == original["wheel_assignments"]);

    // A program change parameter, with the presets' names when they have one bank
    Instrument bank = loadReabank(kData + "/Test.reabank");
    Parameter program = programChangeParameter(bank);
    CHECK(program.kind == ParamKind::Program && program.maximum == 127 && canAssign(program));
    CHECK(sendsText(program.ref()) == "Program change" && sendsText({ParamKind::CC, 74}) == "CC 74");
    Instrument poly = loadTomlInstrument(kData + "/lib/Test Poly.toml");
    CHECK(programChangeParameter(poly).valueNames.empty());  // two banks both have a program 0
    Instrument oneBank;
    oneBank.presets = {makePreset(BankSelect::ProgramOnly, -1, "", 0, "A1 Horn"),
                       makePreset(BankSelect::ProgramOnly, -1, "", 1, "A2 Bliss")};
    CHECK(programChangeParameter(oneBank).valueNames.at(1) == "A2 Bliss");
    CHECK(makeSlot(program, ControlKind::Button).mode == ButtonMode::Increment);

    // Placing program changes doesn't take them off other controls
    Layout layout = autoLayout(poly);
    SlotId second = layout.assignProgramButtons(program, {0, ControlKind::Button, 0});
    CHECK(layout.findAll(program.ref()).size() == 2);
    SlotId first = layout.findAll(program.ref()).front();
    CHECK(layout.at(first).step == -1 && layout.at(second).step == 1 && layout.at(second).label == "Program +");
    layout.assignNext(program, ControlKind::Knob, {0, ControlKind::Knob, 0});
    CHECK(layout.findAll(program.ref()).size() == 3);
    json fresh = json::parse(writeKmt(layout, poly));
    const json& pc = fresh["pages"][first.page]["buttons"][first.index];
    CHECK(pc["mapping"]["assignment"] == json::parse(R"({"program_change": {"midi_channel": 0}})"));
    CHECK(pc["mapping"]["behaviour"]["increment"]["step"] == -1);
    Layout back = parseKmt(fresh.dump());
    CHECK(back.findAll(program.ref()).size() == 3 && back.at(first).step == -1);

    // An instrument with presets and no controllers gets program change controls
    Layout presetsOnly = autoLayout(bank);
    CHECK(presetsOnly.at({0, ControlKind::Button, 0}).label == "Program -");
    CHECK(presetsOnly.at({0, ControlKind::Button, 1}).label == "Program +");
    CHECK(presetsOnly.at({0, ControlKind::Knob, 0}).label == "Program");
}

static void testStepping() {
    // A button for a parameter with named values steps from band to band
    Parameter wave;
    wave.number = 29;
    wave.maximum = 127;
    wave.valueNames = {{0, "Sine"}, {21, "Saw"}, {43, "Square"}, {64, "Triangle"}, {85, "Noise"}, {107, "Alt"}};
    Slot slot = makeSlot(wave, ControlKind::Button);
    CHECK(slot.mode == ButtonMode::Increment && slot.step == 22 && slot.minimum == 0 && slot.maximum == 110);
    Parameter three = wave;
    three.valueNames = {{0, "Off"}, {43, "1/2"}, {85, "On"}};
    slot = makeSlot(three, ControlKind::Button);
    CHECK(slot.step == 43 && slot.maximum == 86);
    Parameter unison = wave;
    unison.minimum = 1;
    unison.maximum = 4;
    unison.valueNames = {{1, "Half"}, {2, "All"}, {3, "Octave"}, {4, "Fifth"}};
    slot = makeSlot(unison, ControlKind::Button);
    CHECK(slot.step == 1 && slot.minimum == 1 && slot.maximum == 4);
    // Knobs are unchanged
    CHECK(makeSlot(wave, ControlKind::Knob).maximum == 127);
}

static void testChannelsAndZones() {
    Instrument poly = loadTomlInstrument(kData + "/lib/Test Poly.toml");
    Layout layout = autoLayout(poly);
    layout.midiChannel = 4;
    int added = layout.copyPages(0, 0, 5);
    CHECK(added == 1 && layout.pages.size() == 2);
    CHECK(layout.at({1, ControlKind::Knob, 0}).label == "Volume" && layout.at({1, ControlKind::Knob, 0}).channel == 5);
    CHECK(layout.at({0, ControlKind::Knob, 0}).channel == kTemplateChannel);
    CHECK(layout.findAll({ParamKind::CC, 7}).size() == 2);

    // Placing a parameter again moves it on the template's channel, leaving the other channel's copy
    layout.assignNext(*poly.find({ParamKind::CC, 7}), ControlKind::Knob, {0, ControlKind::Knob, 7});
    CHECK(layout.at({0, ControlKind::Knob, 0}).empty() && layout.at({0, ControlKind::Knob, 7}).label == "Volume");
    CHECK(layout.at({1, ControlKind::Knob, 0}).label == "Volume");
    // Switching between knob and button keeps the channel
    auto switched = layout.switchKind({1, ControlKind::Knob, 0}, poly);
    CHECK(switched && layout.at(*switched).channel == 5 && layout.at(*switched).label == "Volume");
    CHECK(layout.at({0, ControlKind::Knob, 7}).label == "Volume");

    layout.splitKeyboard(60, 5, kTemplateChannel);
    CHECK(noteName(60) == "C3" && noteName(0) == "C-2" && noteName(61) == "C#3");
    json written = json::parse(writeKmt(layout, poly));
    const json& zones = written["keyboard_assignments"];
    CHECK(zones.size() == 2 && zones[0]["upper_key"] == 59 && zones[0]["midi_channel"] == 5);
    CHECK(zones[1]["upper_key"] == 127 && zones[1]["midi_channel"] == 4 && zones[1]["priority"] == "plugin");
    CHECK(written["pages"][1]["buttons"][0]["mapping"]["assignment"]["cc"]["midi_channel"] == 5);
    CHECK(written["pages"][0]["knobs"][7]["mapping"]["assignment"]["cc"]["midi_channel"] == 4);
    CHECK(written["wheel_assignments"]["Pitchbend"]["assignment"]["pitch_bend"]["midi_channel"] == 4);

    Layout back = parseKmt(written.dump());
    CHECK(back.midiChannel == 4 && back.zones.size() == 2);
    CHECK(back.zones[0].highestKey == 59 && back.zones[0].channel == 5 && back.zones[1].channel == kTemplateChannel);
    CHECK(back.at(*switched).channel == 5 && back.at({0, ControlKind::Knob, 7}).channel == kTemplateChannel);
    // Writing it again gives the same file
    CHECK(json::parse(writeKmt(back, poly)) == written);

    // Controls K-MIDI can't edit are kept as they are, even when the template's channel changes
    json withNote = written;
    json note = json::parse(R"({"color": "White", "custom_label": true, "label": "PAGE 1", "mapping": {
        "assignment": {"pitch_bend": {"midi_channel": 0}},
        "behaviour": {"toggle": {"off": 0, "on": 127}}}})");
    json relative = json::parse(R"({"custom_label": true, "display_mode": "unipolar_int", "label": "Data",
        "mapping": {"assignment": {"cc": {"midi_cc_number": 20, "midi_channel": 4}},
        "behaviour": {"relative": {}}}})");
    withNote["pages"][0]["buttons"][7] = note;
    withNote["pages"][0]["knobs"][6] = relative;
    Layout kept = parseKmt(withNote.dump());
    CHECK(!kept.at({0, ControlKind::Button, 7}).empty() && !kept.at({0, ControlKind::Button, 7}).editable());
    CHECK(kept.at({0, ControlKind::Button, 7}).label == "PAGE 1");
    CHECK(!kept.at({0, ControlKind::Knob, 6}).editable());
    CHECK(!kept.switchKind({0, ControlKind::Knob, 6}, poly));
    kept.midiChannel = 9;
    json again = json::parse(writeKmt(kept, poly));
    CHECK(again["pages"][0]["buttons"][7] == note && again["pages"][0]["knobs"][6] == relative);
    // Moving a kept control takes it along
    auto movedKept = kept.move({0, ControlKind::Button, 7}, -1);
    CHECK(movedKept && !kept.at(*movedKept).kept.empty());
}

// Templates other people made are written back as they were: null and "CC n" controls, page names, short rows,
// the keyboard's default colour, out-of-range controls, and wheels and pedals on channels of their own
// Empty controls of an instrument that uses MIDI's undefined CCs send CCs it doesn't use, or nothing
static void testSpareCcs() {
    auto sparesOf = [](const Instrument& instrument) {
        Layout layout;  // one page, all empty
        json doc = json::parse(writeKmt(layout, instrument));
        std::set<int> ccs;
        int nulls = 0;
        for (const char* row : {"knobs", "buttons"})
            for (const json& c : doc["pages"][0][row]) {
                if (c.is_null()) ++nulls;
                else ccs.insert(c["mapping"]["assignment"]["cc"]["midi_cc_number"].get<int>());
            }
        return std::make_pair(ccs, nulls);
    };
    Instrument busy;
    for (int cc = 1; cc <= 119; ++cc)
        if (cc != 10 && cc != 74) busy.parameters.push_back(Parameter{ParamKind::CC, cc, "CC " + std::to_string(cc)});
    auto [ccs, nulls] = sparesOf(busy);
    CHECK((ccs == std::set<int>{10, 74}) && nulls == 0);
    busy.parameters.push_back(Parameter{ParamKind::CC, 10, "Pan"});
    busy.parameters.push_back(Parameter{ParamKind::CC, 74, "Cutoff"});
    auto [none, allNull] = sparesOf(busy);
    CHECK(none.empty() && allNull == 16);
}

static void testKeepingTemplates() {
    json doc = json::parse(readBytes(kSample));
    doc["color"] = "";
    doc["pages"][1]["name"] = "Spare";
    doc["pages"][1]["knobs"][0] = nullptr;
    doc["pages"][1]["knobs"].erase(7);                               // a row of 7 knobs
    doc["pages"][0]["buttons"][7]["mapping"]["assignment"]["cc"] = {{"midi_cc_number", 128}, {"midi_channel", 17}};
    doc["wheel_assignments"]["Modulation"]["assignment"]["cc"]["midi_channel"] = 5;
    std::string text = doc.dump(4);
    Instrument none;

    Layout layout = parseKmt(text);
    CHECK(layout.colour.empty() && colourLabel(layout.colour) == "The keyboard's default");
    CHECK(colourLabel("LightOrange") == "Light orange" && colourLabel("Mint") == "Mint");
    CHECK(layout.pages[1].empty() && layout.pages[1].name == "Spare" && layout.pages[1].knobsRead == 7);
    CHECK(blankCc(layout.at({1, ControlKind::Knob, 1})) == 23 && blankCc(layout.at({1, ControlKind::Knob, 0})) == -1);
    CHECK(!layout.at({0, ControlKind::Button, 7}).editable() && !layout.at({0, ControlKind::Button, 7}).empty());
    // Komplete Kontrol's spare buttons send CCs 112 and 113, which named buttons on page 1 send too
    CHECK(layout.at({1, ControlKind::Button, 0}).blankShared);
    CHECK(json::parse(writeKmt(layout, none)) == doc);

    // Changing the template's channel moves the wheels and pedals that were on it, not the modulation wheel
    layout.midiChannel = 2;
    json moved = json::parse(writeKmt(layout, none));
    CHECK(moved["wheel_assignments"]["Modulation"]["assignment"]["cc"]["midi_channel"] == 5);
    CHECK(moved["wheel_assignments"]["Pitchbend"]["assignment"]["pitch_bend"]["midi_channel"] == 2);
    CHECK(moved["pages"][1]["knobs"][1]["mapping"]["assignment"]["cc"]["midi_channel"] == 2);
    layout.midiChannel = 0;

    // Placing a parameter on a CC a kept blank sends gives the blank a new CC; a placed control past a short
    // row's end lengthens it
    Parameter cc23{ParamKind::CC, 23, "Twenty three"};
    layout.assign({0, ControlKind::Knob, 0}, cc23);
    Parameter cc90{ParamKind::CC, 90, "Ninety"};
    layout.assign({1, ControlKind::Knob, 7}, cc90);
    json placed = json::parse(writeKmt(layout, none));
    CHECK(placed["pages"][1]["knobs"][1]["mapping"]["assignment"]["cc"]["midi_cc_number"] != 23);
    CHECK(placed["pages"][1]["knobs"].size() == 8 && placed["pages"][1]["knobs"][0].is_null());
    CHECK(placed["pages"][1]["buttons"][0] == doc["pages"][1]["buttons"][0]);

    // Each knob display mode is read and written by its .kmt name; an unknown one is kept
    for (size_t i = 0; i < kKnobDisplays.size(); ++i) CHECK(static_cast<size_t>(kKnobDisplays[i].display) == i);
    for (const char* mode : {"unipolar_int", "unipolar_percent", "bipolar_int", "bipolar_percent",
                             "bipolar_percent_50", "gm_volume_db", "something_new"}) {
        json one = doc;
        one["pages"][0]["knobs"][0]["display_mode"] = mode;
        Layout read = parseKmt(one.dump(4));
        CHECK(read.at({0, ControlKind::Knob, 0}).otherDisplay.empty() == (std::string(mode) != "something_new"));
        CHECK(json::parse(writeKmt(read, none))["pages"][0]["knobs"][0]["display_mode"] == mode);
    }
    Layout volume = parseKmt(text);
    volume.at({0, ControlKind::Knob, 0}).display = KnobDisplay::VolumeDb;
    CHECK(json::parse(writeKmt(volume, none))["pages"][0]["knobs"][0]["display_mode"] == "gm_volume_db");

    // Note buttons, as in the Behringer Wave template posted in the forum, are read and written; on a knob a note
    // is kept as it is
    json withNotes = doc;
    json noteButton = json::parse(R"({"color": "White", "custom_label": true, "label": "PAGE 1", "mapping": {
        "assignment": {"note_on": {"midi_channel": 0, "pitch": 62, "velocity": 60}},
        "behaviour": {"toggle": {"off": 0, "on": 127}}}})");
    json noteKnob = noteButton;
    noteKnob.erase("color");
    noteKnob["display_mode"] = "unipolar_int";
    withNotes["pages"][0]["buttons"][0] = noteButton;
    withNotes["pages"][0]["knobs"][0] = noteKnob;
    Layout notes = parseKmt(withNotes.dump(4));
    const Slot& readNote = notes.at({0, ControlKind::Button, 0});
    CHECK((readNote.param == ParamRef{ParamKind::Note, 0}) && readNote.pitch == 62 && readNote.velocity == 60);
    CHECK(!notes.at({0, ControlKind::Knob, 0}).editable() && !notes.at({0, ControlKind::Knob, 0}).empty());
    CHECK(json::parse(writeKmt(notes, none)) == withNotes);
    CHECK(!notes.switchKind({0, ControlKind::Button, 0}, none));
    notes.at({0, ControlKind::Button, 0}).pitch = 36;
    CHECK(json::parse(writeKmt(notes, none))["pages"][0]["buttons"][0]["mapping"]["assignment"]["note_on"]["pitch"] == 36);
    // A placed note plays middle C, and notes aren't taken off other buttons
    notes.assign({0, ControlKind::Button, 1}, noteParameter());
    CHECK(notes.at({0, ControlKind::Button, 1}).label == "Note C3" && notes.at({0, ControlKind::Button, 1}).pitch == 60);
    CHECK(notes.findAll(ParamRef{ParamKind::Note, 0}).size() == 2);
    CHECK(noteDescription(60) == "C3, note 60, middle C" && noteDescription(62) == "D3, note 62");

    // Relative knobs, as in templates posted in the forum, are read and written; ones with other settings are kept
    json withRelative = doc;
    withRelative["pages"][0]["knobs"][1]["mapping"]["behaviour"] = json::parse(R"({"relative": {"step": 4}})");
    withRelative["pages"][0]["knobs"][2]["mapping"]["behaviour"] = json::parse(R"({"relative_offset": {"step": 1}})");
    withRelative["pages"][0]["knobs"][3]["mapping"]["behaviour"] = json::parse(R"({"relative": {}})");
    Layout relatives = parseKmt(withRelative.dump(4));
    CHECK(relatives.at({0, ControlKind::Knob, 1}).knobMode == KnobMode::Relative &&
          relatives.at({0, ControlKind::Knob, 1}).step == 4);
    CHECK(relatives.at({0, ControlKind::Knob, 2}).knobMode == KnobMode::RelativeOffset);
    CHECK(!relatives.at({0, ControlKind::Knob, 3}).editable());
    CHECK(json::parse(writeKmt(relatives, none)) == withRelative);
    relatives.at({0, ControlKind::Knob, 1}).knobMode = KnobMode::Absolute;
    CHECK(json::parse(writeKmt(relatives, none))["pages"][0]["knobs"][1]["mapping"]["behaviour"].contains("absolute"));

    // Copied pages get new blanks rather than repeating the originals' CCs
    Layout copied = parseKmt(text);
    copied.copyPages(1, 1, 1);
    CHECK(copied.pages[2].knobs[1].blank.empty());
}

// The wheels, touch strip and pedals: read from a new template and an opened one, set, and only the changed ones
// rewritten
static void testControllers() {
    Instrument none;
    Layout fresh;
    Controllers c = readControllers(fresh);
    CHECK(c.pitchWheel.known && c.pitchWheel.pitchBend && c.pitchWheel.maximum == 16383);
    CHECK(c.modWheel.cc == 1 && c.touchStrip.cc == 5 && c.modWheel.channel == kTemplateChannel);
    CHECK(c.sustain.mode == PedalSettings::Mode::Switch && c.sustain.tip.cc == 64 && c.sustain.ring.cc == 65);
    CHECK(c.expression.mode == PedalSettings::Mode::Continuous && c.expression.continuous.cc == 11);
    CHECK(c.assign1.mode == PedalSettings::Mode::Off && c.assign1.known);

    // Nothing changed: the template is as before
    std::string before = writeKmt(fresh, none);
    setControllers(fresh, c);
    CHECK(writeKmt(fresh, none) == before);

    // A new template on channel 3, with the modulation wheel on channel 5 and an assignable pedal switch
    fresh.midiChannel = 2;
    c.modWheel.cc = 74;
    c.modWheel.channel = 4;
    c.assign1.mode = PedalSettings::Mode::Switch;
    c.assign1.tip = {true, false, 80, kTemplateChannel, 0, 127};
    c.assign1.ring = {true, false, 81, 6, 0, 127};
    c.touchStrip.pitchBend = true;
    c.touchStrip.maximum = 16383;
    setControllers(fresh, c);
    json doc = json::parse(writeKmt(fresh, none));
    CHECK(doc["wheel_assignments"]["Modulation"]["assignment"]["cc"] == json({{"midi_cc_number", 74}, {"midi_channel", 4}}));
    CHECK(doc["wheel_assignments"]["Pitchbend"]["assignment"]["pitch_bend"]["midi_channel"] == 2);
    CHECK(doc["touchstrip_assignments"]["TouchStrip"]["assignment"].contains("pitch_bend"));
    const json& assign = doc["pedal_assignments"]["PedalAssign1"]["pedal_switch_configuration"];
    CHECK(assign["mapping_tip"]["assignment"]["cc"]["midi_channel"] == 2 && assign["mapping_ring"]["assignment"]["cc"]["midi_channel"] == 6);
    CHECK(assign["mapping_tip"]["behaviour"]["gate"] == json({{"off", 0}, {"on", 127}}));
    CHECK(doc["pedal_assignments"]["PedalAssign2"].is_null());
    // Reading them back gives the same; changing the template's channel moves those that follow it
    CHECK(readControllers(parseKmt(writeKmt(fresh, none))) == readControllers(fresh));
    fresh.midiChannel = 9;
    doc = json::parse(writeKmt(fresh, none));
    CHECK(doc["wheel_assignments"]["Pitchbend"]["assignment"]["pitch_bend"]["midi_channel"] == 9);
    CHECK(doc["wheel_assignments"]["Modulation"]["assignment"]["cc"]["midi_channel"] == 4);
    CHECK(doc["pedal_assignments"]["PedalAssign1"]["pedal_switch_configuration"]["mapping_tip"]["assignment"]["cc"]["midi_channel"] == 9);

    // An opened template: settings K-MIDI doesn't know are kept, and only the changed controller is rewritten
    json sample = json::parse(readBytes(kSample));
    sample["touchstrip_assignments"]["TouchStrip"]["behaviour"] = json::parse(R"({"spring": {"centre": 64}})");
    sample["pedal_assignments"]["PedalSustain"]["pedal_switch_configuration"]["mapping_ring"]["assignment"]["cc"]["midi_channel"] = 3;
    Layout opened = parseKmt(sample.dump(4));
    Controllers o = readControllers(opened);
    CHECK(!o.touchStrip.known && o.sustain.known && o.sustain.ring.channel == 3);
    o.expression.invert = true;
    o.touchStrip.cc = 99;  // not known, so not written
    setControllers(opened, o);
    json changed = json::parse(writeKmt(opened, none));
    CHECK(changed["pedal_assignments"]["PedalExpression"]["pedal_continuous_configuration"]["configuration"]["invert"] == true);
    changed["pedal_assignments"]["PedalExpression"]["pedal_continuous_configuration"]["configuration"]["invert"] = false;
    CHECK(changed == sample);
}

// Keyboard zones: splitting and joining, and each zone's transposition, colour, velocity curve, priority and
// turning it off
static void testZones() {
    Instrument none;
    Layout layout;
    layout.midiChannel = 0;
    CHECK(layout.splitZone(0));  // at middle C, the upper zone on the next channel
    CHECK(layout.zones.size() == 2 && layout.zones[0].highestKey == 59 && layout.zones[1].channel == 1);
    CHECK(layout.zoneLowestKey(1) == 60);
    CHECK(layout.splitZone(1));  // 60 to 127 has no middle C inside to split at, so in the middle
    CHECK(layout.zones[1].highestKey == 93 && layout.zones[2].channel == 2);
    CHECK(layout.joinZoneWithNext(1) && layout.zones.size() == 2 && layout.zones[1].highestKey == 127);
    CHECK(!layout.joinZoneWithNext(1));
    Layout oneKey;
    oneKey.zones = {KeyZone{0}, KeyZone{}};
    CHECK(!oneKey.splitZone(0));
    // The upper zone of a split whose lower zone is on channel 16 wraps round to channel 1, the template's
    Layout wrap;
    wrap.zones[0].channel = 15;
    CHECK(wrap.splitZone(0) && wrap.zones[1].channel == kTemplateChannel);

    // A new zone takes the template's colour; set zone settings are written
    layout.colour = "Red";
    KeyZone& upper = layout.zones[1];
    upper.transpose = -12;
    upper.followTemplateColour = false;
    upper.colour = "Blue";
    upper.velocityCurve = "soft2";
    upper.priority = "keyzone";
    upper.disabled = true;
    json doc = json::parse(writeKmt(layout, none));
    const json& z = doc["keyboard_assignments"];
    CHECK(z[0]["color"] == "Red" && z[0]["velocity_curve"].is_null() && z[0]["priority"] == "plugin");
    CHECK(z[1]["color"] == "Blue" && z[1]["semitones_transpose"] == -12 && z[1]["velocity_curve"] == "soft2");
    CHECK(z[1]["priority"] == "keyzone" && z[1]["disable"] == true && z[1]["midi_channel"] == 1);
    // and read back
    Layout back = parseKmt(writeKmt(layout, none));
    CHECK(back.zones[1].velocityCurve == "soft2" && back.zones[1].priority == "keyzone" && back.zones[1].disabled);
    CHECK(!back.zones[0].followTemplateColour && back.zones[0].colour == "Red");
    CHECK(json::parse(writeKmt(back, none)) == doc);

    // A template's zone without a priority or velocity curve is written without them
    json sample = json::parse(readBytes(kSample));
    sample["keyboard_assignments"][0].erase("priority");
    sample["keyboard_assignments"][0].erase("velocity_curve");
    Layout opened = parseKmt(sample.dump(4));
    CHECK(opened.zones[0].priority.empty());
    CHECK(json::parse(writeKmt(opened, none))["keyboard_assignments"] == sample["keyboard_assignments"]);
    CHECK(kVelocityCurves.size() == 8 && std::string(kVelocityCurves[0].kmtName).empty());
}

// The template's picture, hiding its name and its MIDI output
static void testTemplateOptions() {
    Instrument none;
    // Picture sizes from PNG, JPEG and WebP headers
    Layout sample = loadKmt(kSample);
    TemplateOptions o = readOptions(sample);
    auto png = dataUrlPictureInfo(o.picture);
    CHECK(png && png->format == "PNG" && png->width == 1280 && png->height == 212);
    std::string jpeg = std::string("\xFF\xD8\xFF\xE0\x00\x04\x00\x00\xFF\xC0\x00\x11\x08\x00\xD4\x05\x00", 17) +
                       std::string(20, '\0');
    auto j = pictureInfo(jpeg);
    CHECK(j && j->format == "JPEG" && j->width == 1280 && j->height == 212);
    std::string webp = std::string("RIFF\0\0\0\0WEBPVP8X\x0A\0\0\0\0\0\0\0\xFF\x04\0\xD3\0\0", 30) + std::string(10, '\0');
    auto w = pictureInfo(webp);
    CHECK(w && w->format == "WebP" && w->width == 1280 && w->height == 212);
    CHECK(!pictureInfo("not a picture"));
    // A data URL made from a file's bytes reads back
    std::string url = pictureDataUrl(jpeg, *j);
    CHECK(url.rfind("data:image/jpeg;base64,", 0) == 0);
    auto again = dataUrlPictureInfo(url);
    CHECK(again && again->width == 1280);

    // Setting the options: only those changed are rewritten
    std::string before = writeKmt(sample, none);
    setOptions(sample, o);
    CHECK(writeKmt(sample, none) == before);
    o.picture.clear();
    o.hideName = true;
    o.midiOutput = "din_priority";
    setOptions(sample, o);
    json doc = json::parse(writeKmt(sample, none));
    CHECK(doc["image_data"] == "" && doc["hide_template_name"] == true && doc["midi_output_preference"] == "din_priority");
    CHECK(readOptions(parseKmt(writeKmt(sample, none))) == o);
    o.midiOutput.clear();
    setOptions(sample, o);
    CHECK(json::parse(writeKmt(sample, none))["midi_output_preference"].is_null());
    // More pages than the keyboard takes are written, with a warning
    Layout many;
    while (static_cast<int>(many.pages.size()) <= kMaxPages) many.addPage();
    std::vector<std::string> pageWarnings;
    writeKmt(many, none, &pageWarnings);
    CHECK(pageWarnings.size() == 1 && pageWarnings[0].find("17 pages") != std::string::npos);
    // A new template gains a picture, and has no MIDI output setting until one is chosen
    Layout fresh;
    TemplateOptions f = readOptions(fresh);
    CHECK(f.picture.empty() && !f.hideName && f.midiOutput.empty());
    f.picture = url;
    setOptions(fresh, f);
    json freshDoc = json::parse(writeKmt(fresh, none));
    CHECK(freshDoc["image_data"] == url && !freshDoc.contains("midi_output_preference"));
}

static void testTemplates() {
    // The finished templates in templates/ were written by K-MIDI, and read and write back unchanged
    const std::string dir = KMIDI_TEMPLATES;
    for (const char* name : {"UDO Super Gemini.kmt", "UDO Super Gemini Split.kmt"}) {
        std::string original = readBytes(dir + "/" + name);
        Layout layout = parseKmt(original);
        Instrument none;
        CHECK(writeKmt(layout, none) == original);
        CHECK(layout.midiChannel == 0 && layout.pages.size() == 12);
        CHECK(layout.at({0, ControlKind::Button, 0}).param == (ParamRef{ParamKind::Program, 0}));
        CHECK(layout.at({2, ControlKind::Knob, 0}).channel == 1 && layout.at({7, ControlKind::Knob, 0}).channel == kTemplateChannel);
    }
    Layout split = loadKmt(dir + "/UDO Super Gemini Split.kmt");
    CHECK(split.zones.size() == 2 && split.zones[0].highestKey == 59 && split.zones[1].channel == 1);

    std::string voyagerText = readBytes(dir + "/Moog Voyager.kmt");
    Layout voyager = parseKmt(voyagerText);
    Instrument none;
    CHECK(writeKmt(voyager, none) == voyagerText);
    CHECK(voyager.pages.size() == 4 && voyager.at({1, ControlKind::Button, 6}).param == (ParamRef{ParamKind::Program, 0}));

    for (const char* name : {"Groove Synthesis 3rd Wave.kmt", "Groove Synthesis 3rd Wave Multitimbral.kmt",
                             "ASM Hydrasynth Deluxe.kmt", "ASM Hydrasynth Deluxe Multi.kmt", "Moog Taurus 3.kmt",
                             "DSI Prophet 08.kmt", "DSI Prophet 08 Multi.kmt", "Boss DR-880.kmt",
                             "Eventide Blackhole.kmt", "Roland JP-08.kmt",
                             "Roland JX-03.kmt", "Roland SE-02.kmt"}) {
        std::string text = readBytes(dir + "/" + name);
        CHECK(writeKmt(parseKmt(text), none) == text);
    }
    Layout multi = loadKmt(dir + "/Groove Synthesis 3rd Wave Multitimbral.kmt");
    CHECK(multi.pages.size() == 12 && multi.at({9, ControlKind::Knob, 0}).channel == 3 && multi.zones.size() == 2);
}

// KMidiTests --library <dir>: reads every instrument file under dir, lays each instrument out and writes its
// template, reporting files that fail. A check against a real instrument library rather than the fixtures.
static int checkLibrary(const std::string& dir) {
    int files = 0, failed = 0, instruments = 0, virtuals = 0;
    for (auto& entry : std::filesystem::recursive_directory_iterator(std::filesystem::path(std::u8string(dir.begin(), dir.end())))) {
        auto u8 = entry.path().u8string();
        std::string path(u8.begin(), u8.end());
        if (!entry.is_regular_file() || !isInstrumentFile(path)) continue;
        ++files;
        try {
            for (Instrument instrument : loadInstrumentFile(path)) {
                ++instruments;
                if (instrument.isVirtual()) {
                    ++virtuals;
                    std::vector<std::string> unknown;
                    auto resolved = resolveFromLibrary(instrument, librarySearchDirs(path), &unknown);
                    if (!resolved) throw std::runtime_error("base instrument " + instrument.basedOn + " not found");
                    for (const std::string& u : unknown) std::printf("  %s: unknown macro %s\n", path.c_str(), u.c_str());
                    instrument = *resolved;
                }
                (void)json::parse(writeKmt(autoLayout(instrument), instrument));
            }
        } catch (const std::exception& e) {
            ++failed;
            std::printf("FAILED %s: %s\n", path.c_str(), e.what());
        }
    }
    std::printf("%d files, %d instruments (%d virtual), %d files failed\n", files, instruments, virtuals, failed);
    return failed ? 1 : 0;
}

// Lists where two JSON documents differ, as paths such as /pages/2/knobs/5/mapping
static void jsonDifferences(const json& a, const json& b, const std::string& path, std::vector<std::string>& out) {
    if (a.type() != b.type() || (!a.is_object() && !a.is_array() && a != b)) {
        out.push_back(path + ": " + a.dump() .substr(0, 60) + " became " + b.dump().substr(0, 60));
        return;
    }
    if (a.is_object()) {
        for (auto it = a.begin(); it != a.end(); ++it) {
            if (!b.contains(it.key())) out.push_back(path + "/" + it.key() + ": left out");
            else jsonDifferences(it.value(), b[it.key()], path + "/" + it.key(), out);
        }
        for (auto it = b.begin(); it != b.end(); ++it)
            if (!a.contains(it.key())) out.push_back(path + "/" + it.key() + ": added");
    } else if (a.is_array()) {
        if (a.size() != b.size()) out.push_back(path + ": " + std::to_string(a.size()) + " entries became " +
                                                std::to_string(b.size()));
        for (size_t i = 0; i < std::min(a.size(), b.size()); ++i)
            jsonDifferences(a[i], b[i], path + "/" + std::to_string(i), out);
    }
}

// KMidiTests --templates <dir> [--all]: opens every .kmt under dir and writes it back unchanged, reporting files
// that can't be read and the settings the rewrite changes (the first five for each file, or all with --all), and
// wheels, touch strips and pedals the Wheels, touch strip and pedals dialog can't edit. A check against templates other people made.
static int checkTemplates(const std::string& dir, bool all) {
    int files = 0, failed = 0, changed = 0, controllersKept = 0, pictures = 0, unreadablePictures = 0;
    Instrument none;
    for (auto& entry : std::filesystem::recursive_directory_iterator(std::filesystem::path(std::u8string(dir.begin(), dir.end())))) {
        auto u8 = entry.path().u8string();
        std::string path(u8.begin(), u8.end());
        if (!entry.is_regular_file() || entry.path().extension() != ".kmt") continue;
        ++files;
        try {
            std::ifstream in(entry.path(), std::ios::binary);
            std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (text.rfind("\xEF\xBB\xBF", 0) == 0) text.erase(0, 3);
            json original = json::parse(text);
            Layout layout = parseKmt(text);
            json written = json::parse(writeKmt(layout, none));
            if (std::string picture = readOptions(layout).picture; !picture.empty()) {
                ++pictures;
                if (auto info = dataUrlPictureInfo(picture))
                    std::printf("PICTURE %s %dx%d in %s\n", info->format.c_str(), info->width, info->height, path.c_str());
                else {
                    ++unreadablePictures;
                    std::printf("UNREADABLE picture in %s\n", path.c_str());
                }
            }
            Controllers c = readControllers(layout);
            for (bool known : {c.pitchWheel.known, c.modWheel.known, c.touchStrip.known, c.sustain.known,
                               c.expression.known, c.assign1.known, c.assign2.known})
                if (!known) {
                    ++controllersKept;
                    std::printf("KEPT controller in %s\n", path.c_str());
                }
            std::vector<std::string> diffs;
            jsonDifferences(original, written, "", diffs);
            if (!diffs.empty()) {
                ++changed;
                std::printf("CHANGED %s\n", path.c_str());
                for (size_t i = 0; i < diffs.size() && (all || i < 5); ++i) std::printf("  %s\n", diffs[i].c_str());
                if (!all && diffs.size() > 5) std::printf("  and %zu more\n", diffs.size() - 5);
            }
        } catch (const std::exception& e) {
            ++failed;
            std::printf("FAILED %s: %s\n", path.c_str(), e.what());
        }
    }
    std::printf("%d templates, %d changed by writing back, %d failed; %d wheels, touch strips or pedals set up in "
                "ways K-MIDI can't edit; %d pictures, %d that K-MIDI can't read\n",
                files, changed, failed, controllersKept, pictures, unreadablePictures);
    return failed || changed ? 1 : 0;
}

static void collectChannelValues(const json& node, std::set<int>& out) {
    if (node.is_object()) {
        for (const auto& [key, value] : node.items()) {
            if (key == "midi_channel" && value.is_number_integer()) out.insert(value.get<int>());
            else collectChannelValues(value, out);
        }
    } else if (node.is_array()) {
        for (const json& value : node) collectChannelValues(value, out);
    }
}

static void testRemapChannels() {
    const std::string dir = KMIDI_TEMPLATES;
    Instrument none;
    // Moving every channel up one and back again leaves each finished template as it was
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (entry.path().extension() != ".kmt") continue;
        std::string original = readBytes(entry.path().string());
        Layout layout = parseKmt(original);
        std::map<int, int> up, down;
        for (int c = 0; c < 16; ++c) up[c] = (c + 1) % 16, down[(c + 1) % 16] = c;
        remapChannels(layout, up);
        remapChannels(layout, down);
        CHECK(writeKmt(layout, none) == original);
    }

    // The Super Gemini split, from channels 1 and 2 to 5 and 6
    Layout split = loadKmt(dir + "/UDO Super Gemini Split.kmt");
    std::vector<ChannelUse> uses = channelUses(split);
    CHECK(uses.size() == 2 && uses[0].channel == 0 && uses[0].templateChannel && uses[0].controllers &&
          uses[0].keys.size() == 1 && uses[1].channel == 1 && !uses[1].templateChannel && uses[1].keys.size() == 1);
    CHECK(describeChannelUse(uses[1]).find("keys C3 to G8") != std::string::npos);
    remapChannels(split, {{0, 4}, {1, 5}});
    CHECK(split.midiChannel == 4 && split.zones[1].channel == 5);
    std::set<int> channels;
    collectChannelValues(json::parse(writeKmt(split, none)), channels);
    CHECK((channels == std::set<int>{4, 5}));

    // Swapping two channels, and wording
    Layout two;
    two.pages[0].knobs[0] = Slot{ParamRef{ParamKind::CC, 74}, "Cutoff"};
    two.pages[0].knobs[1] = Slot{ParamRef{ParamKind::CC, 74}, "Cutoff 2"};
    two.pages[0].knobs[1].channel = 1;
    two.pages.push_back(two.pages[0]);
    two.pages.push_back(two.pages[0]);
    remapChannels(two, {{0, 1}, {1, 0}});
    CHECK(two.midiChannel == 1 && two.pages[0].knobs[1].channel == 0);
    uses = channelUses(two);
    CHECK(uses.size() == 2 && uses[0].channel == 0 && uses[0].controls == 3);
    CHECK(describeChannelUse(uses[0]) == "3 controls on pages 1 to 3");
    CHECK(describeChannelUse(uses[1]) ==
          "the template's channel: 3 controls on pages 1 to 3, keys C-2 to G8 and the wheels, pedals or touch strip");
}

static void testNamedNotes() {
    Instrument poly = loadTomlInstrument(kData + "/lib/Test Poly.toml");
    CHECK((poly.notes == std::map<int, std::string>{{36, "Bass Drum"}, {38, "Snare"}}));
    // A virtual instrument has its base's notes
    auto virt = resolveFromLibrary(loadTomlInstrument(kData + "/virtual.toml"),
                                   librarySearchDirs(kData + "/virtual.toml"), nullptr);
    CHECK(virt && virt->notes == poly.notes);
    // Key[*,*] in an .ins file; the names for one preset aren't the instrument's
    InsLoader loader;
    loader.addFile(kData + "/a-synth.ins");
    CHECK((loader.instrument(0, "Synth").notes == std::map<int, std::string>{{36, "Kick"}, {38, "Snare"}}));

    std::vector<Parameter> offered = offeredParameters(poly);
    CHECK(offered[0].kind == ParamKind::Program && offered[1].kind == ParamKind::Note && offered[1].pitch == -1);
    const Parameter& snare = offered.back();
    CHECK(snare.name == "Snare" && snare.pitch == 38 && canAssign(snare) && parameterSendsText(snare) == "Note D1 (38)");
    CHECK(parameterSendsText(offered[1]) == "Note");

    Layout layout = autoLayout(poly);
    SlotId first = layout.assignNext(snare, ControlKind::Button, {0, ControlKind::Button, 0});
    const Parameter& kick = offered[offered.size() - 2];
    layout.assignNext(kick, ControlKind::Button, first);
    CHECK(layout.at(first).label == "Snare" && layout.at(first).pitch == 38 && layout.at(first).mode == ButtonMode::Gate);
    CHECK((layout.placesOf(snare) == std::vector<SlotId>{first}) && layout.placesOf(offered[1]).size() == 2);
    json written = json::parse(writeKmt(layout, poly));
    CHECK(written["pages"][first.page]["buttons"][first.index]["mapping"]["assignment"]["note_on"]["pitch"] == 38);
}

static void testBankSelect() {
    // Test Poly has one bank, number 1, and lists CC 0 itself: it keeps its name and place
    Instrument poly = loadTomlInstrument(kData + "/lib/Test Poly.toml");
    std::vector<Parameter> banks = bankSelectParameters(poly);
    CHECK(banks.size() == 1 && banks[0].number == 0 && banks[0].name == "Bank Select" && banks[0].exactValues);
    CHECK((banks[0].valueNames == std::map<int, std::string>{{1, "User"}}));
    CHECK(offeredParameters(poly).size() == poly.parameters.size() + 2 + poly.notes.size());
    Slot one = makeSlot(banks[0], ControlKind::Button);
    CHECK(one.mode == ButtonMode::Trigger && one.maximum == 1 && one.label == "User");

    // Banks by MSB and LSB
    Instrument synth;
    for (int lsb : {64, 65, 66})
        synth.presets.push_back(makePreset(BankSelect::CC0_CC32, 87 * 128 + lsb, "Preset " + std::to_string(lsb), 0, "A"));
    banks = bankSelectParameters(synth);
    CHECK(banks.size() == 2 && banks[0].name == "Bank select MSB" && banks[1].number == 32);
    CHECK(banks[0].valueNames.at(87) == "several banks" && banks[1].valueNames.at(65) == "Preset 65");
    Slot step = makeSlot(banks[1], ControlKind::Button);
    CHECK(step.mode == ButtonMode::Increment && step.minimum == 64 && step.maximum == 66 && step.step == 1);
    CHECK(offeredParameters(synth).size() == 4);

    // Bank numbers with gaps aren't stepped through, which would send numbers between them
    synth.presets.push_back(makePreset(BankSelect::CC0_CC32, 87 * 128 + 80, "Card", 0, "A"));
    banks = bankSelectParameters(synth);
    step = makeSlot(banks[1], ControlKind::Button);
    CHECK(step.mode == ButtonMode::Trigger && step.maximum == 64);
    // A button for each bank: placing another keeps the first
    Layout layout;
    layout.assignNext(banks[1], ControlKind::Button, {0, ControlKind::Button, 0});
    layout.assignNext(banks[1], ControlKind::Button, {0, ControlKind::Button, 0});
    CHECK(layout.placesOf(banks[1]).size() == 2);

    // Banks listed without their presets
    Instrument listed;
    listed.banks = {{0, -1, "A"}, {1, -1, "B"}};
    CHECK(bankSelectParameters(listed).size() == 1 && bankSelectParameters(listed)[0].valueNames.at(1) == "B");

    // One bank numbered 0, or no banks, needs none
    Instrument plain;
    CHECK(bankSelectParameters(plain).empty());
    plain.presets = {makePreset(BankSelect::CC0_CC32, 0, "Only", 0, "A")};
    CHECK(bankSelectParameters(plain).empty());
}

static void testLayOutAgain() {
    // A template read on channel 3: its wheels go on following its channel after the automatic layout
    Instrument poly = loadTomlInstrument(kData + "/lib/Test Poly.toml");
    Layout layout = autoLayout(poly);
    layout.midiChannel = 2;
    layout = parseKmt(writeKmt(layout, poly));
    layout.name = "Kept";
    layout = layOutAgain(layout, poly);
    CHECK(layout.name == "Kept" && layout.midiChannel == 2 &&
          layout.pages.size() == autoLayout(poly).pages.size());
    layout.midiChannel = 6;
    std::set<int> channels;
    collectChannelValues(json::parse(writeKmt(layout, poly)), channels);
    CHECK((channels == std::set<int>{6}));
}

int main(int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--library") return checkLibrary(argv[2]);
    if ((argc == 3 || (argc == 4 && std::string(argv[3]) == "--all")) && std::string(argv[1]) == "--templates")
        return checkTemplates(argv[2], argc == 4);
    struct Test {
        const char* name;
        void (*run)();
    };
    for (const Test& test : {Test{"ins", testIns}, Test{"toml", testToml}, Test{"library folders", testLibraryFolders},
                             Test{"reabank", testReabank},
                             Test{"layout", testLayout}, Test{"history", testHistory}, Test{"kmt", testKmt},
                             Test{"program change", testProgramChange}, Test{"stepping", testStepping},
                             Test{"channels and zones", testChannelsAndZones}, Test{"templates", testTemplates},
                             Test{"keeping templates", testKeepingTemplates},
                             Test{"spare CCs", testSpareCcs},
                             Test{"wheels, touch strip and pedals", testControllers},
                             Test{"keyboard zones", testZones},
                             Test{"picture and MIDI output", testTemplateOptions},
                             Test{"changing channels", testRemapChannels},
                             Test{"named notes", testNamedNotes}, Test{"bank select", testBankSelect},
                             Test{"laying out again", testLayOutAgain}}) {
        try {
            test.run();
        } catch (const std::exception& e) {
            ++g_failures;
            std::printf("FAILED %s: exception: %s\n", test.name, e.what());
        }
    }
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
