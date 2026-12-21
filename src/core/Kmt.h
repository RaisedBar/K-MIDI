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

}  // namespace kmidi
