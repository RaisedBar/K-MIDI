// An instrument's parameters, as read from a Cakewalk .ins, Asp .toml or REAPER .reabank file.
#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace kmidi {

// Program is a program change: it has no number of its own (the number is always 0), as the value sent is the
// program. Instrument files don't list it; programChangeParameter() makes one. Note is a button that plays a note:
// its number is always 0 too, as each button has its own note (Slot::pitch); noteParameter() makes one.
enum class ParamKind { CC, RPN, NRPN, Program, Note };

// "CC", "RPN", "NRPN", "Program change" or "Note"
const char* kindName(ParamKind kind);

struct ParamRef {
    ParamKind kind = ParamKind::CC;
    int number = 0;
    bool operator==(const ParamRef&) const = default;
    auto operator<=>(const ParamRef&) const = default;
};

// What a parameter sends, for people: "CC 74", "NRPN 1000" or "Program change"
std::string sendsText(ParamRef ref);

struct Parameter {
    ParamKind kind = ParamKind::CC;
    int number = 0;
    std::string name;
    int minimum = 0;
    int maximum = 127;
    std::map<int, std::string> valueNames;  // optional names of values, e.g. 0 = "off"
    int pitch = -1;            // one of the instrument's named notes: which note, 0-127
    bool exactValues = false;  // only the named values mean anything (bank numbers), not those between them

    ParamRef ref() const { return {kind, number}; }
};

// A program (patch) in a bank, as selected by bank select MSB/LSB and program change.
struct Preset {
    int bankMsb = -1;  // -1 when the file gives no bank select value
    int bankLsb = -1;
    std::string bankName;
    int program = 0;
    std::string name;
};

// A bank an instrument has, whether or not its presets are known; -1 as for Preset
struct Bank {
    int msb = -1;
    int lsb = -1;
    std::string name;
};

// How an instrument selects banks; the values are Cakewalk's BankSelMethod numbers.
enum class BankSelect { CC0_CC32 = 0, CC0 = 1, CC32 = 2, ProgramOnly = 3 };

// A preset in bank number 'bank' (-1 for presets in no bank), with its bank select MSB/LSB filled in.
Preset makePreset(BankSelect method, int bank, const std::string& bankName, int program, const std::string& name);

struct Instrument;

// The program change "parameter" offered for every instrument: programs 0 to 127, with the presets' names as the
// names of their program numbers when no two presets share a number (so when there is only one bank).
Parameter programChangeParameter(const Instrument& instrument);
// The note "parameter" offered for every instrument, for buttons that play a note
Parameter noteParameter();
// Bank select parameters (CC 0, CC 32 or both) for an instrument with banks, with the banks' names as
// the names of their values. A bank select CC the instrument lists itself keeps its name and place.
std::vector<Parameter> bankSelectParameters(const Instrument& instrument);
// Everything offered for placing: program change, note, bank select, the instrument's own parameters, then a note
// button for each note it names.
std::vector<Parameter> offeredParameters(const Instrument& instrument);

struct Instrument {
    std::string name;
    std::string source;  // the file it came from, without its extension
    std::vector<Parameter> parameters;  // CCs, then RPNs, then NRPNs, each in number order
    std::vector<Preset> presets;
    std::vector<Bank> banks;  // those the file lists apart from their presets (Asp .toml)
    std::map<int, std::string> notes;  // names of notes 0-127, such as a drum machine's sounds

    // A virtual instrument (Asp .toml with based_on) copies another instrument and names the parameters to put
    // on the encoders: encoder index (from 0) = parameter name.
    std::string basedOn;
    std::map<int, std::string> macros;

    bool isVirtual() const { return !basedOn.empty(); }
    const Parameter* find(ParamRef ref) const;
    // The parameter with this name, ignoring case and surrounding spaces, or nullptr
    const Parameter* findByName(const std::string& name) const;
};

// Asp's rules (asp/instruments/live_controls.py) for names that mean an on/off switch, or that a number has no
// parameter ("*** undefined", "Reserved", ...).
bool isToggleName(const std::string& name);
bool isUnassignedName(const std::string& name);
// Whether a parameter is best on a button: a switch by name, or a range of two values.
bool isToggle(const Parameter& parameter);

// A copy of base with the virtual instrument's name and macros. Macros that name no parameter of base are left
// out and returned in unknownMacros.
Instrument resolveVirtual(const Instrument& virtualInstrument, const Instrument& base,
                          std::vector<std::string>* unknownMacros = nullptr);

// Reads a text file as UTF-8: a file that isn't valid UTF-8 is read as Windows-1252, as older .ins files are.
// A UTF-8 byte order mark is dropped. Throws std::runtime_error if it can't be read.
std::string readTextFile(const std::string& utf8Path);

// Lower case ASCII copy of s
std::string lower(std::string s);
std::string trim(const std::string& s);

}  // namespace kmidi
