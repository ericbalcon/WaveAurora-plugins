#pragma once
// The page's state object S (JSON: g, L[4] with point curves A G T P A2 G2 T2 P2 and drawn arpeggios, fx.T, fx.K) <->
// engine settings and the host parameters. S is the source of truth (saved with the project); the knobs are automatable.
#include "WAEngine.h"
#include <juce_core/juce_core.h>

namespace wa
{
constexpr int NL = WA_L;

/** What the audio thread works on: the engine settings, plus what is combined just before they are used. */
struct Live
{
    Settings s; bool on[NL] {}, solo[NL] {};
    bool setRoot = false;                       // the page chose the root (a preset): it replaces the last note played
    bool soloInput = false;                     // Solo in the menu of input sounds: the layers are silent
    double pitch = 0; bool match = false, fileMinor = false; int fileKey = -1;   // Pitch knob of the input; the key of the user's file
};

enum class Kind { real, integer, choice, toggle, list };
enum class Unit { percent, dB, hz, ms, sec, semi, octaves, bipolar, plain, toneHz, ringSec, skyDecay, skyDB };

/** One automatable parameter. path: where it lives in S ("g.heat", "L0.cut", "T.fb", "K.mix", "fx.to"). */
struct ParamSpec
{
    juce::String id, name, path;
    double min = 0, max = 1; Kind kind = Kind::real; bool log = false; Unit unit = Unit::percent;
    juce::StringArray choices;                  // Kind::choice: the value is min + index. Kind::list: values[index]
    std::vector<double> values;
    std::function<void (Live&, double)> apply;  // audio thread: plain assignments only
    juce::String text (double v) const;
    /** The host's number (an index for choices and lists) <-> the page's value. */
    double fromHost (float v) const { return kind == Kind::choice ? v + min : kind == Kind::list ? values[(size_t) juce::jlimit (0, (int) values.size() - 1, juce::roundToInt (v))] : v; }
    float toHost (double v) const;
};
const std::vector<ParamSpec>& paramSpecs();

/** Page curve evaluation (ui.html table()): 513 values of a point list [{x,y,t}]. */
void compileCurve (const juce::var& pts, float* out);
/** An arpeggio drawn on the page (ui.html udFig()). False: none. */
bool compileFigure (const juce::var& ud, Fig& out);
/** S -> everything the engine needs (ui.html compiled()). */
void compileState (const juce::var& S, Live& out);
/** After any change: ON and SOLO of the layers, Solo of the input menu, the key of the user's file. */
void finish (Live& l);

/** Value at a path of S, in the page's units. */
double getValue (const juce::var& S, const ParamSpec& p, double fallback);
/** Writes a parameter into S and returns what was stored (bool / int kept as the page stores them). */
juce::var setValue (juce::var& S, const ParamSpec& p, double v);
/** Copies what an older or hand-made state lacks from another one (objects, and arrays of objects). */
void fillMissing (juce::var& v, const juce::var& base);
bool validState (const juce::var& S);
double num (const juce::var& v, double fallback);
} // namespace wa
