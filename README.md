# WaveAurora

A synthesizer for northern landscapes, by Eric Tripper. Four layers of choirs, throat singing, strings, winds, bells, harp,
drum, ice, fire and sea, all of them computed (no samples), moved by drawn curves for level, texture, tone and pitch. A layer holds
a chord, plays one of 104 arpeggios or one drawn by hand, or is played from a keyboard. 72 input sounds, or a file of your own, can be
mixed in and followed. Two effects follow: WaveTape (tape echo) and WaveSky (reverb), then a general filter.

| Edition | Formats |
| --- | --- |
| Plug-in (instrument: MIDI in, optional side chain) | VST3, AU |
| Application | macOS, Windows |
| Browser | [`web/WaveAurora.html`](web/WaveAurora.html): one file, open it in Chrome, Edge, Firefox or Safari |

macOS 10.13+ (Intel) / 11+ (Apple Silicon), universal, `.pkg` installer. Windows 10+ x64, zips. GitHub Actions builds and tests
them (`.github/workflows/build.yml`): the installers of the last build that passed are on the
releases page, as a draft called **Test build**. Installation:
[macOS](docs/INSTALL-macOS.txt), [Windows](docs/INSTALL-Windows.txt). User manual: [docs/WaveAurora-Manual.pdf](docs/WaveAurora-Manual.pdf).

## How it works
The interface is a web page shown in a WebView. In the plug-in the sound never comes from the page: `plugin/Source/WAEngine*.cpp` is a
native translation of the page's engine (`web/src/dsp.js`), and `tests/parity.js` checks that both give the same samples for every
voice, arpeggio, input sound, effect and factory preset. The same page also runs alone in a browser.

- Curves and arpeggios follow the song's tempo and position. When the song is stopped, hold a note, or press Play in the window.
- Input: the side chain (or the audio input of the application), one of the 72 built-in sounds, your own audio file (its first minute
  is saved in the project), or nothing.
- 309 host parameters: every knob, menu and button that shapes the sound. MIDI CC 74 and 71 move Cutoff and Resonance.
- User presets are files in `Documents/TripperMusic/WaveAurora/Presets` (`.waur`), the same as the browser edition's Export / Import.

## Build
```
python3 tools/build.py                      # the page: plugin/Resources/waveaurora.html and web/WaveAurora.html
cmake -B build -DCMAKE_BUILD_TYPE=Release   # downloads JUCE 8.0.15
cmake --build build --config Release
```
Tests: see `.github/workflows/build.yml`. Releases: GitHub > Releases > Draft a new release, tag `vX.Y.Z`; the workflow attaches the files.
