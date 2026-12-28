#!/usr/bin/env python3
"""Single source of truth for RMXXXL's parameters.

    python3 tools/gen_params.py      -> params.json (for mpc-vst-plugins' gen_vst.py) and src/param_table.h (engine)

The list order IS the VST parameter index. MPC stores project values by index, so once a version is shared:
append only, never reorder or delete (CLAUDE.md "Parameters").
"""
import json
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")


def knob(key, name, lo=0.0, hi=1.0, default=0.0, unit=None, **kw):
    p = {"key": key, "name": name, "min": float(lo), "max": float(hi), "default": float(default)}
    if unit:
        p["unit"] = unit
    p.update(kw)
    return p


def opt(key, name, options, default=0, **kw):
    # qlink_ticks (1.2): MPC sends a Q-Link turn as many small nudges, and each used to step a whole option, so a
    # short turn raced through a list (Force test of 1.1.1). Lists step once per 3 nudges, and the engine also holds
    # each one-step move to one per 0.2 s. On/off switches take every nudge: the engine flips them once per turn.
    p = {"key": key, "name": name, "options": list(options), "default": default}
    if len(options) > 2 or key in ("kill_mode", "switch_mode", "echo_mode", "echo_style", "kill_buttons"):
        p["qlink_ticks"] = 3
    p.update(kw)
    return p


def trig(key, name, **kw):
    p = {"key": key, "name": name, "min": 0.0, "max": 1.0, "momentary": True, "type": "trigger", "default": 0.0}
    p.update(kw)
    return p


ONOFF = ["Off", "On"]

# Each section is one row of 8 controls = one Q-Link bank; two sections per tab.
SECTIONS = [
    ("Scene", [
        knob("build_up", "Build"),
        knob("break_down", "Break"),
        knob("filter", "Filter", -1.0, 1.0, 0.0, dynamic_display=True),
        knob("filter_res", "Res", 0.0, 1.0, 0.25, dynamic_display=True),
        knob("echo_send", "Echo"),
        opt("echo_div", "Echo Beat", ["1/32", "1/16", "1/8", "3/16", "1/4", "3/8", "1/2", "3/4", "1 Bar"], 4),
        opt("release_fx", "Release FX", ["Echo Out", "Vinyl Brake", "Backspin"], 1),
        opt("release", "Release", ONOFF, 0),   # 1.2: the kill switch (was a trigger, now Release FX Go)
    ]),
    ("Isolator", [
        knob("iso_low", "Low", default=0.5, dynamic_display=True),
        knob("iso_mid", "Mid", default=0.5, dynamic_display=True),
        knob("iso_high", "High", default=0.5, dynamic_display=True),
        opt("release_len", "Release Beats", ["1/2", "1", "2", "4"], 1),
        knob("echo_fb", "Fdback", default=0.45),
        knob("scene_noise", "Riser Noise", default=0.5),
        knob("in_gain", "In Gain", -18.0, 6.0, 0.0, "dB"),
        knob("lim_ceiling", "Ceiling", -12.0, 0.0, -0.3, "dB"),
    ]),
    ("Clouds", [
        opt("cl_on", "Clouds", ONOFF, 0),
        opt("cl_mode", "Mode", ["Granular", "Stretch", "Looping Delay", "Spectral", "Oliverb", "Resonestor"], 2),
        knob("cl_position", "Position", default=0.5, dynamic_name=True),
        knob("cl_size", "Size", default=0.5, dynamic_name=True),
        knob("cl_pitch", "Pitch", -24.0, 24.0, 0.0, "st", dynamic_name=True),
        knob("cl_density", "Density", default=0.7, dynamic_name=True),
        knob("cl_texture", "Texture", default=0.5, dynamic_name=True),
        knob("cl_blend", "Blend", default=0.5, dynamic_name=True),
    ]),
    ("Clouds More", [
        knob("cl_spread", "Spread", default=0.5, dynamic_name=True),
        knob("cl_feedback", "Fdback", dynamic_name=True),
        knob("cl_reverb", "Cl Verb", dynamic_name=True),
        opt("cl_freeze", "Freeze", ONOFF, 0),
        opt("cl_reverse", "Reverse", ONOFF, 0),
        opt("cl_quality", "Quality", ["16-bit Stereo", "16-bit Mono", "8-bit Stereo", "8-bit Mono"], 0),
        trig("cl_trigger", "Trigger"),
        knob("cl_scene", "Scene Depth", default=0.5),
    ]),
    ("Reverb", [
        opt("rv_type", "Type", ["Plate", "Room", "Hall", "Clouds"], 0),
        knob("rv_send", "Verb"),
        knob("rv_decay", "Decay", default=0.65, dynamic_display=True),
        knob("rv_size", "Size", default=0.5, dynamic_display=True),
        knob("rv_tone", "Tone", default=0.6, dynamic_display=True),
        knob("rv_predelay", "Predelay", 0.0, 100.0, 10.0, "ms"),
        knob("rv_width", "Width", 50.0, 150.0, 100.0, "%"),
        knob("rv_scene", "Scene Depth", default=0.7),
    ]),
    ("X-Pad", [
        trig("pad_kick", "Pad 1"),
        trig("pad_snare", "Pad 2"),
        trig("pad_clap", "Pad 3"),
        trig("pad_hat", "Pad 4"),
        knob("pad_level", "Pad Lvl", default=0.7),
        knob("pad_tune", "Pad Tun", -12.0, 12.0, 0.0, "st", display="int"),
        opt("pad_roll", "Roll Beat", ["1/8", "1/8T", "1/16", "1/16T", "1/32"], 2),
        knob("pad_root", "MIDI Root", 0.0, 115.0, 36.0, display="int", dynamic_display=True),
    ]),
    ("Setup", [
        knob("iso_lo_freq", "Lo Xov", 50.0, 500.0, 246.0, "Hz", display="int"),
        knob("iso_hi_freq", "Hi Xov", 1000.0, 8000.0, 2484.0, "Hz", display="int"),
        knob("build_hpf", "Bld HPF", 200.0, 4000.0, 1500.0, "Hz", display="int"),
        knob("break_lpf", "Brk LPF", 80.0, 2000.0, 300.0, "Hz", display="int"),
        knob("lim_drive", "Lim Drv", 0.0, 18.0, 0.0, "dB"),
        knob("lim_release", "Limiter Release", 10.0, 500.0, 80.0, "ms", display="int"),
    ]),
    # 1.1: the PADS page. Edit Pad picks the pad the ADSR / Sound controls show and change (the engine keeps all four).
    ("Pad Edit", [
        opt("pad_sel", "Edit Pad", ["PAD 1", "PAD 2", "PAD 3", "PAD 4"], 0),
        knob("env_a", "Attack", default=0.0, dynamic_display=True),
        knob("env_d", "Decay", default=0.5, dynamic_display=True),
        knob("env_s", "Sustain", default=1.0, dynamic_display=True),
        knob("env_r", "Release", default=0.3, dynamic_display=True),
        opt("pad_sound", "Sound", ["BUILT-IN"] + ["SLOT %d" % i for i in range(1, 17)], 0),
        knob("pad_file", "Loaded Sound", dynamic_display=True),
        trig("pad_reload", "Reload Samples"),
    ]),
    ("Pad Rolls", [
        opt("roll_1", "Roll 1", ONOFF, 0),
        opt("roll_2", "Roll 2", ONOFF, 0),
        opt("roll_3", "Roll 3", ONOFF, 0),
        opt("roll_4", "Roll 4", ONOFF, 0),
    ]),
    # 1.2: Release became a kill switch (Hard: a 5 ms cut to dry, Smooth: a fade over Release Beats; nothing else moves);
    # the Release FX (Echo Out / Vinyl Brake / Backspin) has its own button; Panic; riser Tune / Duck; user presets.
    ("Release / Presets", [
        opt("kill_mode", "Release Mode", ["Hard", "Smooth"], 0),
        trig("release_go", "Release FX Go"),
        trig("panic", "Panic"),
        knob("noise_tune", "Rise T", -24.0, 24.0, 0.0, "st", display="int"),
        knob("noise_mod", "Rise D", default=0.0, dynamic_display=True),
        opt("preset_slot", "Preset", [str(i) for i in range(1, 17)], 0),
        trig("preset_save", "Save Preset"),
        trig("preset_load", "Load Preset"),
        knob("preset_info", "Preset Status", dynamic_display=True),
    ]),
    # 1.3: EQ Kill switches (a band cut to zero at once), Switch Mode (Toggle / Momentary: with Momentary, Release and
    # the Kills follow the controller's button: on while it is held), and what Panic recalls (Factory settings, the
    # last preset used, or one of the 16 slots).
    ("Kills / Panic", [
        opt("kill_low", "Kill Low", ONOFF, 0),
        opt("kill_mid", "Kill Mid", ONOFF, 0),
        opt("kill_high", "Kill High", ONOFF, 0),
        opt("switch_mode", "Switch Mode", ["Toggle", "Momentary"], 0),
        opt("panic_recall", "Panic Recall", ["Factory", "Last Used"] + [str(i) for i in range(1, 17)], 0),
    ]),
    # 1.4: the ECHO page. Sync (Echo Beat, crossfades on a change) or Free (Time in ms, glides like a tape echo's speed
    # knob, for build-ups), and master-friendly tone controls. The defaults keep the 1.3.1 sound, plus a 120 Hz Low Cut
    # and a touch of Drive.
    ("Echo", [
        opt("echo_mode", "Echo Mode", ["Sync", "Free"], 0),
        knob("echo_time", "Time", 20.0, 2000.0, 375.0, "ms", display="int", dynamic_display=True),
        knob("echo_drive", "Drive", default=0.25),
        knob("echo_tone", "Tone", 1000.0, 12000.0, 4800.0, "Hz", display="int"),
        knob("echo_lowcut", "Low Cut", 20.0, 600.0, 120.0, "Hz", display="int"),
        knob("echo_wow", "Wow", default=0.3),
        knob("echo_width", "Width", 0.0, 200.0, 100.0, "%", display="int"),
        knob("echo_duck", "Duck", default=0.0),
    ]),
    # 1.4: Echo Thru Release. On: Release cuts the effect chain to dry but the echo keeps ringing on top, so a build-up
    # can end on Release with its repeats carrying on. Panic still clears it.
    ("Echo Thru", [
        opt("echo_thru", "Echo Thru Release", ONOFF, 0),
    ]),
    # 1.5 (Delay T3-style and Isolator First): a bipolar loop filter, Freeze, the Free mode style, and the isolator
    # moved in front of everything, so its kills also cut the dry signal Release falls back to (like an EQ in the
    # slot before RMXXXL). Echo Beat gains 1/32 at the front (older saves are moved up one on load).
    ("T3 and Isolator First", [
        knob("echo_filter", "Echo Filter", -1.0, 1.0, 0.0, dynamic_display=True),
        opt("echo_freeze", "Echo Freeze", ONOFF, 0),
        opt("echo_style", "Free Style", ["Tape", "Skip"], 0),
        opt("iso_first", "Isolator First", ONOFF, 0),
    ]),
    # 1.5.1: Kill Buttons, Toggle / Momentary for the three isolator kills only (Switch Mode still sets Release and
    # the kills together). Momentary: the kill follows the controller button, on while it is held, for micro-cuts.
    ("Kill Buttons", [
        opt("kill_buttons", "Kill Buttons", ["Toggle", "Momentary"], 0),
    ]),
    # Kills page (1.6): how long a kill takes (Low; Mid half of it, High a third) and the crossover type.
    ("Kills", [
        opt("kill_fade", "Kill Fade", ["2 ms", "5 ms", "10 ms", "20 ms", "25 ms", "30 ms"], 4),
        opt("iso_xover", "Isolator Crossover", ["LR8", "LR4"], 0),
    ]),
]


def main():
    params = [p for _, ps in SECTIONS for p in ps]
    keys = [p["key"] for p in params]
    assert len(keys) == len(set(keys)), "duplicate key"
    doc = {"name": "RMXXXL", "params": params,
           "sections": [{"label": label, "keys": [p["key"] for p in ps]} for label, ps in SECTIONS]}
    with open(os.path.join(ROOT, "params.json"), "w") as f:
        json.dump(doc, f, indent=2)
        f.write("\n")

    lines = ["// GENERATED by tools/gen_params.py -- edit that, not this file.",
             "#pragma once", "",
             "enum ParamKind { K_CONT, K_OPTION, K_TRIGGER };",
             "struct ParamDef { const char* key; float min, max, def; ParamKind kind; int nopts; };", "",
             "enum ParamId {"]
    for k in keys:
        lines.append("  P_%s," % k.upper())
    lines += ["  P_COUNT", "};", "", "static const ParamDef kParamDefs[P_COUNT] = {"]
    for p in params:
        if "options" in p:
            lines.append('  { "%s", 0.0f, %d.0f, %d.0f, K_OPTION, %d },' %
                         (p["key"], len(p["options"]) - 1, p["default"], len(p["options"])))
        elif p.get("momentary"):
            lines.append('  { "%s", 0.0f, 1.0f, 0.0f, K_TRIGGER, 0 },' % p["key"])
        else:
            lines.append('  { "%s", %rf, %rf, %rf, K_CONT, 0 },' % (p["key"], p["min"], p["max"], p["default"]))
    lines += ["};", ""]
    with open(os.path.join(ROOT, "src", "param_table.h"), "w") as f:
        f.write("\n".join(lines))
    print("%d params -> params.json, src/param_table.h" % len(params))


if __name__ == "__main__":
    main()
