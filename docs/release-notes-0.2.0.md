K-MIDI makes MIDI templates (`.kmt`) for Native Instruments Kontrol S MK3 keyboards from instrument definitions, with full screen reader and keyboard support.

## Getting K-MIDI

K-MIDI is now portable only: there is no installer. On 64-bit Windows 10 or 11, download **K-MIDI-0.2.0-portable.zip** below, unzip it anywhere and run `K-MIDI.exe` from the `K-MIDI-0.2.0` folder. If you installed version 0.1.0, you can remove it from Settings > Apps.

K-MIDI isn't code-signed yet, so Windows SmartScreen may say it doesn't recognise it. Choose **More info**, then **Run anyway**.

On a Mac, download **K-MIDI-0.2.0-mac.zip** (macOS 11 or later), unzip it and move `K-MIDI.app` to your Applications folder. It isn't notarised yet: if macOS won't open it, choose **Done**, then go to **System Settings > Privacy & Security** and choose **Open Anyway**. The Mac version passes its tests, but hasn't been tried on a Mac or with VoiceOver yet.

## New in this version

- Program change, bank select and note controls
- Note names from instrument files: place a drum machine's sounds as named buttons
- Relative knobs, more ways to show a knob's value, and more colours
- A MIDI channel for each control, and a command to move a template's parts to other channels at once
- Keyboard zones, for splits
- Settings for the wheels, touch strip and pedals, the template's picture, and the MIDI output
- Context-sensitive help: F1 for the current item, Shift+F1 for the keyboard shortcuts
- Opening a template and saving it keeps everything K-MIDI doesn't edit
- Finished templates in the `templates` folder of the repository
- One question, Yes or No, when you close with unsaved changes

## Fixed

- Looking through the wheels and pedals could cut the pitch bend wheel's range to 0 to 127
- After Automatic layout, the wheels, touch strip and pedals of an opened template could stop following its MIDI channel

## Not yet tested

The finished templates haven't been tried on the instruments they are for. Reports are welcome.

See the [README](https://github.com/RaisedBar/K-MIDI#readme) for how to use it and for current limitations.
