"""The second round of Parhelion's factory banks (25.12.2026): groups appended behind the sixteen of bank_spec.py.

The user (25.12.2026): "Bitte generiere fuer die internen Synth ... noch deutlich mehr, jeweils den an die Genres
angepasste Presets, so dass wir dort deutlich mehr Vielfalt bekommen."

Counted first (the knobs the first sixteen groups of every bank set): nearly every one was a single oscillator through a
low pass. The band pass, the high pass, the notch and the poles' mixes, the all-pass chain (disperser), the second
oscillator, the filter envelope's attack and sustain, the delay's times, the slow movement and all but six wavetables
stood unused. So the new groups begin there, each with a name a producer would give the sound, at home in the styles that
play it: the slide guitar of the Balearic hits, the club organ of dream house, the chirped plucks and the phased arps of
the progressive floor, the vowels of the uplifting breakdown, the folded and the growling waves of the harder side.

An index stays the sound it was: new groups go to the end of a bank, never between. The drawn tables (WaveTableDrawn.cpp)
stand behind the library's indices, so they are counted from the library's list.
"""
import os
import re

from bank_spec import *  # noqa: F401,F403

_LIST = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Core", "include", "parh", "synth",
                     "WaveTableList.inl")
_FIRST = 6 + int(re.search(r"#define PARH_WT_LIBRARY_COUNT (\d+)", open(_LIST, encoding="utf8").read()).group(1))
(T_ORGAN, T_BELL, T_STEPS, T_REED, T_SOPRANO, T_GROWL, T_FOLD, T_STACK, T_STAIRS, T_PAIR, T_STRING,
 T_OVERTONE) = range(_FIRST, _FIRST + 12)

# the second oscillator: its engine (poly.osc2) and its interval; the delay's times; the voice filter's responses
O2_SAW, O2_VA, O2_FM, O2_WT = 1, 2, 3, 4
DOWN2, DOWN, FIFTH_DOWN, UNISON, FIFTH, UP1 = range(6)
D16, D8, D316, D4, D38, D2 = range(6)
LOW, BAND, HIGH, NOTCH = range(4)


def two(kind, interval, mix, det=(0, 0)):
    """A second oscillator: its engine, its interval, its share, its cents."""
    return [("osc2", kind, kind, "C"), ("osc2_interval", interval, interval, "C"), ("osc2_mix", mix[0], mix[1], "R"),
            ("osc2_detune", det[0], det[1], "R")]


def adsr(a, d, s, r):
    """An amplitude envelope of its own."""
    return [("amp_attack", a[0], a[1], "R"), ("amp_decay", d[0], d[1], "B"), ("amp_sustain", s[0], s[1], "R"),
            ("amp_release", r[0], r[1], "B")]


def band():
    """The band pass, the voice's own or the Xpander's."""
    return [("filter_model", L(PF_OWN, PF_XPANDER), None, "R"), ("filter_type", BAND, BAND, "C"),
            ("filter_mode", 2 / 7, 2 / 7, "C")]


def high():
    """The high pass, the voice's own or the Xpander's."""
    return [("filter_model", L(PF_OWN, PF_XPANDER), None, "R"), ("filter_type", HIGH, HIGH, "C"),
            ("filter_mode", 4 / 7, 4 / 7, "C")]


def phase():
    """A notch (the voice's own) or the Xpander's phase shifter."""
    return [("filter_model", L(PF_OWN, PF_XPANDER), None, "R"), ("filter_type", NOTCH, NOTCH, "C"), ("filter_mode", 1, 1, "C")]


def echo(left, right, send, feedback):
    """The voice's delay: its two times, its send and its feedback."""
    return [("delay_left", left, left, "C"), ("delay_right", right, right, "C"), ("delay_send", send[0], send[1], "R"),
            ("delay_feedback", feedback[0], feedback[1], "R")]


def body(mix, detune):
    """How wide the unison of a wavetable or an FM voice is (a narrow one sounds like one instrument)."""
    return [("mix", mix[0], mix[1], "R"), ("detune", detune[0], detune[1], "R")]


def filt(res, env, decay):
    """The filter's resonance and envelope for the voices whose helper leaves them alone (wavetable, FM)."""
    return [("resonance", res[0], res[1], "R"), ("env_amount", env[0], env[1], "R"), ("filter_decay", decay[0], decay[1], "B")]


def swell(attack, sustain, env):
    """A filter that opens after the note has begun."""
    return [("filt_attack", attack[0], attack[1], "B"), ("filt_sustain", sustain[0], sustain[1], "R"),
            ("env_amount", env[0], env[1], "R")]


VIBRATO = lfo(.8, P_PITCH, .06, .1, rate=(4.8, 6.2), retrig=1, fade=(.3, 1))
SHORT = adsr((.3, 3), (90, 420), (0, .2), (40, 220))
PLUCKED = adsr((.3, 2), (250, 1400), (0, .08), (120, 600))
CHORD = adsr((.5, 4), (140, 600), (0, .3), (60, 320))

MORE = {}

# ================================================================= the lead
MORE["lead"] = [
    G("Airy Twin Saw", (.8, .9, .5, .5, .4), "Gemini, Castor, Pollux, Binary, Tandem, Duet, Pair, Twofold",
      va(wave=(0, .5), cut=(450, 2600), res=(.1, .4), env=(0, 1), fdec=(150, 900), amp=LEAD_AMP) + two(O2_VA, UP1, (.3, .5), (7, 18)) + high()
      + [("drift", 1, 3, "R")],
      [lfo(.7, P_PITCH, .04, .08, rate=(4.8, 6), fade=(.3, .9)), lfo(.7, P_CUT, .08, .2, sync=BARS2, shape=TRI), src(.4, VEL, P_CUT, -.2, -.1)]),
    G("Layered Anthem", UP, "Crescendo, Fortissimo, Tutti, Finale, Encore, Curtain Call, Ovation, Standing Wave",
      saw(det=(.4, .75), cut=(1500, 9000)) + two(O2_FM, UP1, (.45, .65)) + [("fm_ratio", L(2, 3, 5, 7), None, "R"), ("fm_index", 2, 6, "B"), ("fm_decay", 300, 2000, "B"), FILT(PF_OWN, PF_JUNO)],
      [lfo(.5, P_CUT, .05, .12, sync=BARS4), src(.5, ENERGY, P_FMI, .1, .3), src(.4, VEL, P_CUT, .1, .25)]),
    G("Full-Bodied Anthem", (1, .5, .4, .3, .2), "Colossus, Titan, Atlas, Goliath, Leviathan, Behemoth, Monolith, Obelisk",
      saw(det=(.4, .8)) + two(O2_FM, DOWN, (.25, .45)) + [("fm_ratio", 1, 1, "C"), ("fm_index", .1, .7, "R"), FILT(PF_OWN, PF_PROPHET)],
      [lfo(.6, P_CUT, .06, .16, sync=BARS4, shape=TRI), src(.5, ENERGY, P_CUT, .1, .3)]),
    G("Slide Guitar Lead", (.8, .6, .9, .05, .5), "Bottleneck, Lap Steel, Pedal Steel, Slide Guitar, Nylon Lead, Twang, Tremolo Arm, Surf",
      wt([T_STRING, T_PAIR], pos=(.1, .7), cut=(1400, 8000), amp=adsr((.5, 3), (1200, 3500), (.2, .45), (200, 700))) + body((.2, .5), (.15, .4))
      + filt((.1, .3), (.5, 2), (300, 1200)) + [("glide", 50, 170, "B"), FILT(PF_MOOG, PF_PROPHET, PF_OWN)] + echo(D316, D4, (.3, .5), (.35, .55)),
      [menv(.8, P_PITCH, -.32, -.18, decay=(50, 160)), lfo(.9, P_PITCH, .08, .13, rate=(4.5, 6), retrig=1, fade=(.3, .9)), src(.5, VEL, P_TP, .1, .25)]),
    G("Whistle Lead", (.5, .4, 1, .05, .7), "Theremin, Ondes, Musical Saw, Wine Glass, Kettle, Siren Song, Night Train, Blade",
      fm(ratio=(1, 1), cut=(3000, 14000), amp=adsr((30, 140), (500, 1500), (.8, 1), (150, 500))) + [("fm_index", 0, 1.1, "A"), ("glide", 50, 200, "B")]
      + body((0, .3), (0, .2)) + echo(D4, D38, (.25, .45), (.3, .5)),
      [lfo(1, P_PITCH, .09, .14, rate=(4.6, 6.2), retrig=1, fade=(.3, 1.2)), lfo(.5, P_LVL, .05, .15, rate=(4.6, 6.2)), src(.4, PRESS, P_FMI, .2, .4)]),
    G("Soprano Lead", (.8, .5, .9, .1, .5), "Aria, Cantabile, Vocalise, Coloratura, Diva, Prima Donna, Arioso, Bel Canto",
      wt([T_SOPRANO], pos=(.05, .95), cut=(2500, 14000), amp=adsr((15, 80), (500, 1500), (.8, 1), (200, 600))) + body((.3, .7), (.2, .5)) + [FILT(PF_OWN, PF_SEM)],
      [lfo(1, P_TP, .1, .3, shape=SMOOTH, rate=(.2, 1.2)), VIBRATO, src(.4, PRESS, P_TP, .1, .3)]),
    G("Reed Lead", (.3, .6, .9, .1, 1), "Duduk, Oboe, Clarinet, Cor Anglais, Shawm, Chalumeau, Bassoon, Zurna",
      wt([T_REED], pos=(.05, .75), cut=(1500, 9000), amp=adsr((12, 60), (400, 1200), (.75, .95), (120, 400))) + body((.1, .4), (.1, .3))
      + [("glide", 20, 70, "R"), FILT(PF_OWN, PF_JUNO, PF_MOOG)],
      [VIBRATO, src(.6, VEL, P_TP, .1, .3), lfo(.5, P_LVL, .05, .15, rate=(4, 6)), src(.4, PRESS, P_TP, .15, .35)]),
    G("Phaser Lead", (.6, 1, .4, .6, .5), "Tide, Riptide, Undertow, Spring Tide, Neap Tide, Ebb, Eddy, Maelstrom",
      saw(det=(.3, .7), cut=(500, 3500), res=(.3, .65), env=(0, 1)) + phase(),
      [lfo(1, P_CUT, .2, .45, sync=BARS4, shape=TRI), lfo(.4, P_PITCH, .04, .07, rate=(4.8, 5.8), fade=(.4, 1)), src(.4, ENERGY, P_DET, .1, .3)]),
    G("Radio Lead", (.3, .9, .2, .9, .7), "Transistor Radio, Wireless, Shortwave, Longwave, Crystal Set, Static, Ham Radio, Broadcast",
      va(wave=(0, 1), cut=(600, 3800), res=(.25, .6), env=(.3, 1.8), fdec=(150, 900), amp=LEAD_AMP) + two(O2_VA, UNISON, (.3, .5), (6, 16)) + band(),
      [lfo(.7, P_CUT, .08, .2, sync=BARS2, shape=TRI), src(.6, ENERGY, P_CUT, .1, .3), lfo(.4, P_PW, .2, .5, rate=(.2, 1.5))]),
    G("Growl Lead", (.5, .7, 0, 1, .1), "Grizzly, Mastiff, Rottweiler, Wolfhound, Dire Wolf, Hyena, Jackal, Wolverine",
      wt([T_GROWL], pos=(.1, .9), cut=(1200, 9000)) + body((.3, .7), (.2, .5)) + [("resonance", .1, .4, "R"), FILT(PF_MOOG, PF_KORG, PF_DIODE)],
      [lfo(1, P_TP, .2, .45, sync=QUARTER, shape=TRI), lfo(.5, P_CUT, .08, .2, sync=EIGHTH), src(.4, WHEEL, P_TP, .3, .5)]),
    G("Folded Lead", (.3, .9, .3, .7, .6), "Origami, Pleat, Crease, Fold, Ruffle, Tuck, Paper Fan, Concertina",
      wt([T_FOLD], pos=(.05, .4), cut=(2000, 12000)) + body((.1, .5), (.1, .4)) + [("pos_env", .2, .6, "R"), ("pos_decay", 200, 1500, "B"), FILT(PF_OWN, PF_MOOG)],
      [src(.7, VEL, P_TP, .1, .3), lfo(.6, P_TP, .05, .2, sync=BARS2, shape=TRI), VIBRATO]),
    G("Digital Steps", (.5, .9, .2, .8, .3), "Binary Code, Hexadecimal, Octal, Byte, Nibble, Register, Opcode, Bitstream",
      wt([T_STEPS, T_STAIRS], pos=(.05, .95), cut=(700, 6000)) + body((0, .4), (0, .3)) + filt((.3, .6), (1, 3), (60, 300)) + [FILT(PF_PROPHET, PF_KORG, PF_XPANDER)],
      [lfo(1, P_TP, .3, .6, shape=SH, sync=SIXTEENTH), lfo(.6, P_CUT, .15, .3, shape=SH, sync=EIGHTH), src(.5, RND, P_TP, .1, .3)]),
    G("Overtone Lead", (.2, .8, .5, .4, 1), "Khoomei, Sygyt, Kargyraa, Steppe Wind, Tuva, Altai, Harmonic Chant, Throat Song",
      wt([T_OVERTONE], pos=(.1, .9), cut=(2500, 14000)) + body((.1, .5), (.1, .35)), [lfo(1, P_TP, .1, .3, sync=HALF, shape=TRI), VIBRATO, src(.4, WHEEL, P_TP, .3, .6)]),
    G("Snarling Filter Lead", (.3, .6, 0, 1, .2), "Sputnik, Vostok, Soyuz, Voskhod, Lunokhod, Molniya, Baikonur, Zarya",
      va(wave=(0, 1), cut=(600, 4500), res=(.4, .7), env=(1.5, 3.5), fdec=(100, 600), amp=LEAD_AMP) + [FILT(PF_POLIVOKS, PF_WASP)],
      [lfo(.6, P_CUT, .06, .18, sync=QUARTER, shape=TRI), src(.5, VEL, P_CUT, .1, .25), lfo(.4, P_PW, .2, .5, rate=(.3, 2))]),
    G("Triplet Lead", (1, .8, .3, .5, .3), "Quaver, Tremor, Shudder, Shiver, Twitch, Ripple, Flutter, Pulsation",
      wt([T_PAIR, T_FOLD], pos=(.05, .7), cut=(700, 5000)) + body((.3, .7), (.25, .55)) + filt((.2, .5), (0, 1), (150, 600)) + band(),
      [lfo(1, P_LVL, .5, .9, sync=ET, shape=SAWDN), lfo(.8, P_CUT, .15, .35, sync=ET, shape=SAWDN), lfo(.3, P_PAN, .2, .4, sync=HALF)]),
    G("Club Organ Lead", (.3, .7, .9, .2, 1), "Jackin, Speakeasy, Loft, Ballroom, Dance Hall, Terrace, Dancefloor, After Hours",
      wt([T_ORGAN], pos=(0, 1), cut=(1500, 10000), amp=adsr((.5, 3), (200, 900), (.4, .8), (50, 200))) + body((0, .4), (0, .25))
      + filt((.05, .3), (.5, 2), (60, 300)) + [FILT(PF_OWN, PF_MOOG)],
      [lfo(.6, P_PITCH, .04, .08, rate=(5.5, 7)), lfo(.5, P_LVL, .05, .2, rate=(5.5, 7)), src(.5, VEL, P_CUT, .1, .25)]),
]

# ================================================================= the counter line
MORE["counter"] = [
    G("Organ Answer", (.3, .7, .8, .3, .9), "Percussive Stop, Quint, Nazard, Tierce, Larigot, Sifflet, Octavin, Bourdon",
      wt([T_ORGAN], pos=(0, 1), cut=(1500, 9000), amp=SHORT) + body((0, .4), (0, .25)) + filt((.05, .3), (.5, 2.5), (50, 300)),
      [src(.6, VEL, P_CUT, .1, .3), lfo(.4, P_PAN, .2, .5, sync=BAR1)]),
    G("Reed Answer", (.3, .6, .9, .1, .8), "Piccolo Oboe, Musette, Crumhorn, Bombarde, Hornpipe, Launeddas, Mizmar, Suona",
      wt([T_REED], pos=(.1, .8), cut=(1500, 9000), amp=adsr((6, 25), (200, 700), (.3, .7), (60, 250))) + body((.1, .4), (.1, .3)) + [FILT(PF_OWN, PF_SEM)],
      [src(.7, VEL, P_TP, .1, .3), VIBRATO]),
    G("Plucked Answer", (.6, .7, .9, .2, .6), "Balalaika, Bouzouki, Charango, Ukulele, Cittern, Vihuela, Theorbo, Bandura",
      wt([T_STRING], pos=(.05, .9), cut=(1500, 10000), amp=PLUCKED) + body((.1, .4), (.1, .35)) + filt((.05, .25), (1, 3), (80, 500)) + [FILT(PF_OWN, PF_MOOG)],
      [src(.7, VEL, P_TP, .1, .3), src(.4, RND, P_CUT, .05, .15), lfo(.3, P_PAN, .2, .5, sync=HALF)]),
    G("Random Digital", (.4, .8, .2, .8, .4), "Dice, Raffle, Lottery, Roulette, Coin Toss, Wild Card, Joker, Jackpot",
      wt([T_STEPS], pos=(.2, .8), cut=(1800, 12000), amp=SHORT) + body((.1, .5), (.1, .4)) + filt((.1, .4), (.5, 2), (60, 300)) + [FILT(PF_PROPHET, PF_OWN)],
      [src(1, RND, P_TP, .3, .6), src(.5, RND, P_PAN, .2, .5)]),
    G("Chip Answer", (.4, .6, .3, .7, .1), "Cartridge, Joystick, Sprite, Tilemap, Power-Up, Extra Life, High Score, Bonus Stage",
      wt([T_STAIRS], pos=(.05, .9), cut=(2500, 14000), amp=SHORT) + body((0, .3), (0, .3)),
      [lfo(.6, P_TP, .1, .3, sync=EIGHTH, shape=SQUARE), menv(.4, P_PITCH, .15, .28, decay=(10, 35))]),
    G("Overtone Answer", (.2, .7, .5, .4, 1), "Jaw Harp, Vargan, Morsing, Kouxian, Guimbarde, Khomus, Dan Moi, Marranzano",
      wt([T_OVERTONE], pos=(.1, .9), cut=(2000, 12000), amp=adsr((.5, 5), (150, 700), (.1, .4), (60, 300))) + body((0, .3), (0, .2)),
      [lfo(.8, P_TP, .15, .4, sync=EIGHTH, shape=TRI), menv(.6, P_TP, .2, .5, decay=(60, 400)), src(.4, RND, P_TP, .1, .3)]),
    G("Radio Answer", (.4, .8, .3, .7, .7), "Walkie-Talkie, Intercom, Megaphone, Tannoy, Dispatch, Cockpit, Control Tower, Mission Control",
      va(wave=(0, 1), cut=(700, 4000), res=(.3, .65), env=(.5, 2.5), fdec=(60, 400), amp=SHORT) + band(),
      [src(.6, VEL, P_CUT, .1, .3), lfo(.5, P_CUT, .1, .25, sync=BARS2)]),
    G("Phased Answer", (.4, .9, .4, .5, .6), "Moire, Interference, Ripple Line, Diffraction, Refraction, Standing Line, Beat Note, Phase Line",
      va(wave=(0, .4), cut=(400, 3000), res=(.3, .6), env=(0, 1.5), fdec=(80, 500), amp=SHORT) + two(O2_VA, UNISON, (.35, .5), (6, 16)) + phase(),
      [lfo(1, P_CUT, .2, .45, sync=BARS2, shape=TRI), lfo(.4, P_PAN, .3, .6, sync=BAR1)]),
    G("Growl Answer", (.4, .7, 0, 1, .2), "Snarl, Grunt, Gnarl, Rasp, Croak, Grumble, Rumble Line, Mutter",
      wt([T_GROWL], pos=(.1, .9), cut=(1000, 8000), amp=SHORT) + body((.1, .5), (.1, .4)) + filt((.1, .45), (.5, 2.5), (60, 350)) + [FILT(PF_KORG, PF_MOOG, PF_DIODE)],
      [menv(.8, P_TP, -.5, -.2, decay=(60, 400)), src(.5, VEL, P_TP, .1, .3)]),
    G("Folded Answer", (.3, .9, .3, .7, .6), "Hinge, Gusset, Dart Fold, Hem, Seam, Cuff, Lapel, Placket",
      wt([T_FOLD], pos=(.02, .3), cut=(2000, 12000), amp=SHORT) + body((0, .4), (0, .3)) + [("pos_env", .2, .7, "R"), ("pos_decay", 40, 400, "B")],
      [src(.8, VEL, P_TP, .1, .35), lfo(.4, P_TP, .05, .2, sync=BARS2)]),
    G("Laser Answer", (.8, .7, .1, .8, .2), "Phaser Gun, Blaster, Raygun, Ion Bolt, Tracer Line, Pulse Rifle, Plasma Shot, Zapper",
      va(wave=(0, .5), cut=(2500, 14000), res=(.05, .3), env=(.5, 2), fdec=(60, 300), amp=SHORT) + [("disperse", 6, 28, "B"), ("disperse_freq", 900, 4500, "R")],
      [src(.5, VEL, P_CUT, .1, .25), lfo(.4, P_PAN, .3, .6, sync=HALF)]),
    G("Flanged Answer", (.6, .8, .3, .6, .3), "Jet, Turbine Line, Contrail, Afterglow, Slipstream, Sonic Boom, Mach, Fly-by",
      wt([T_PAIR], pos=(.1, .9), cut=(2000, 12000), amp=SHORT) + body((.2, .6), (.2, .5)) + filt((.05, .3), (1, 2.5), (80, 400)) + [FILT(PF_JUNO, PF_OWN)],
      [lfo(1, P_TP, .25, .5, sync=BARS2, shape=TRI), src(.4, VEL, P_CUT, .1, .25)]),
    G("Sliding Answer", (.5, .6, .4, .8, .4), "Glissando, Portamento, Slur, Swoop, Scoop, Dip, Fall-off, Smear",
      va(wave=(0, .6), cut=(1000, 8000), res=(.15, .45), env=(1, 3), fdec=(80, 400), amp=adsr((1, 6), (200, 700), (.2, .6), (60, 250)))
      + [("glide", 60, 180, "B"), FILT(PF_MOOG, PF_KORG, PF_SEM)],
      [menv(.7, P_PITCH, -.38, -.2, decay=(40, 140)), VIBRATO]),
    G("Twin Pulse Answer", (.6, .8, .5, .5, .5), "Twin Pulse, Double Reed, Couplet, Doublet, Dyad, Duplex, Two-Step, Both Hands",
      va(wave=(.8, 1), cut=(900, 7000), res=(.1, .35), env=(1, 3), amp=SHORT, extra=[("pulse_width", .12, .5, "B")]) + two(O2_VA, DOWN, (.3, .5), (-6, 6))
      + [FILT(PF_SEM, PF_JUNO, PF_PROPHET)], [lfo(.8, P_PW, .2, .5, shape=TRI, rate=(.3, 2)), src(.5, VEL, P_CUT, .1, .3)]),
    G("Soprano Answer", (.7, .5, .9, .1, .4), "Humming, Solfege, Refrain, Antiphon, Responsory, Amen Voice, Hallelujah, Descant Voice",
      wt([T_SOPRANO], pos=(0, 1), cut=(2500, 13000), amp=adsr((6, 30), (200, 800), (.3, .7), (100, 400))) + body((.2, .6), (.2, .45)),
      [menv(.7, P_TP, -.4, .4, decay=(80, 500)), src(.5, RND, P_TP, .1, .3), VIBRATO]),
    G("Bell Answer", (.6, .6, .9, .1, .5), "Triangle Bell, Crotale, Finger Cymbal, Singing Bowl, Wind Chime, Doorbell, Jingle, Altar Bell",
      wt([T_BELL], pos=(.6, .1), cut=(3000, 16000), amp=adsr((.3, 2), (300, 1800), (0, .1), (200, 900))) + body((0, .3), (0, .2)) + [("pos_env", .1, .4, "R"), ("pos_decay", 200, 1500, "B")],
      [src(.6, VEL, P_TP, -.3, -.1), lfo(.4, P_PAN, .3, .6, sync=BAR1)]),
]

# ================================================================= the pluck
MORE["pluck"] = [
    G("Layered Pluck", (1, .5, .5, .3, .1), "Anthem Pluck, Festival, Mainstage, Fireworks, Confetti, Pyro, Laser Show, Hands Up",
      saw(det=(.35, .7), cut=(700, 4500), env=(2, 4), fdec=(60, 250), amp=SHORT) + two(O2_FM, UP1, (.45, .65))
      + [("fm_ratio", L(3, 5, 7), None, "R"), ("fm_index", 2, 6, "B"), ("fm_decay", 20, 120, "B"), FILT(PF_OWN, PF_JUNO)],
      [src(.7, VEL, P_CUT, .15, .3), src(.5, ENERGY, P_CUT, .1, .3)]),
    G("Nylon Pluck", (.5, .6, 1, .05, .8), "Flamenco, Bossa, Rasgueado, Tremolo Pluck, Siesta, Terrace Pluck, Cafe Pluck, Sunset Strip",
      wt([T_STRING], pos=(.02, .55), cut=(900, 6000), amp=PLUCKED) + body((0, .3), (0, .25)) + filt((.03, .2), (1, 3), (80, 500)) + [FILT(PF_OWN, PF_MOOG)],
      [src(.8, VEL, P_TP, .1, .3), src(.6, VEL, P_CUT, .1, .3), src(.4, RND, P_TP, .05, .15)]),
    G("Steel Pluck", (.7, .7, .6, .3, .3), "Twelve String, Banjo, Steel Guitar, Bluegrass, Hammered, Capo, Open Tuning, Fingerpick",
      wt([T_STRING], pos=(.5, 1), cut=(2000, 14000), amp=PLUCKED) + two(O2_WT, UP1, (.1, .3), (-4, 4)) + body((.2, .5), (.15, .4)) + filt((.05, .25), (1, 2.5), (100, 600)),
      [src(.7, VEL, P_TP, .1, .3), lfo(.3, P_PAN, .2, .5, sync=HALF)]),
    G("House Organ Pluck", (.3, .7, .8, .3, 1), "Church Basement, Sunday, Revival, Testify, Preacher, Soul Stop, Deep Stop, Choir Stop",
      wt([T_ORGAN], pos=(0, .8), cut=(700, 7000), amp=SHORT) + body((0, .3), (0, .2)) + filt((.05, .3), (1, 3.5), (50, 260)) + [FILT(PF_MOOG, PF_OWN, PF_JUNO)],
      [src(.7, VEL, P_CUT, .1, .3), src(.3, KEY, P_CUT, .05, .15)]),
    G("Digital Pluck", (.4, .9, .2, .8, .4), "Cipher, Encoder, Decoder, Modem, Packet, Socket, Datagram, Checksum",
      wt([T_STEPS], pos=(0, .9), cut=(500, 5000), amp=SHORT) + body((0, .3), (0, .25)) + filt((.35, .65), (1.5, 4), (30, 160))
      + [("pos_env", .3, .9, "R"), ("pos_decay", 30, 200, "B"), FILT(PF_PROPHET, PF_KORG, PF_XPANDER)],
      [lfo(1, P_TP, .3, .6, shape=SH, sync=SIXTEENTH), src(.6, RND, P_TP, .1, .3), src(.6, VEL, P_CUT, .1, .3)]),
    G("Stacked FM Pluck", (.4, .8, .5, .5, .6), "Operator, Carrier, Modulator, Sideband, Bessel, Index, Algorithm, Feedback",
      wt([T_STACK], pos=(0, .25), cut=(2500, 14000), amp=SHORT) + body((0, .4), (0, .3)) + [("pos_env", .25, .75, "R"), ("pos_decay", 40, 400, "B")],
      [src(.8, VEL, P_TP, .1, .35), src(.3, KEY, P_TP, -.2, -.05)]),
    G("Folded Pluck", (.3, .9, .4, .5, .7), "Paper Crane, Pinwheel, Kirigami, Paper Plane, Envelope Fold, Fan, Lampion, Kite",
      wt([T_FOLD], pos=(0, .15), cut=(1200, 9000), amp=SHORT) + body((0, .3), (0, .2)) + filt((.03, .2), (1, 3), (60, 350))
      + [("pos_env", .2, .6, "R"), ("pos_decay", 50, 350, "B"), FILT(PF_OWN, PF_SEM)], [src(.8, VEL, P_TP, .1, .3), lfo(.4, P_TP, .05, .15, sync=BARS4)]),
    G("Low Pass Gate", (.2, .8, .7, .2, 1), "Bongo Pluck, Wooden Drop, Vactrol, Tabla Pluck, Bamboo, Gourd, Pebble Drop, Acorn",
      fm(ratio=(1, 3), index=(.2, 1.4), fdecay=(20, 120), cut=(400, 3500), amp=adsr((.3, 2), (120, 600), (0, 0), (80, 400))) + body((0, .2), (0, .15))
      + filt((0, .15), (1.5, 4), (60, 320)) + [FILT(PF_SEM, PF_MOOG)], [src(.8, VEL, P_CUT, .15, .35), src(.5, VEL, P_FMI, .2, .5), src(.4, RND, P_CUT, .05, .15)]),
    G("Dispersed Pluck", (.6, 1, .2, .7, .5), "Splash, Drip, Water Drop, Plop, Sploosh, Puddle, Trickle, Dribble",
      va(wave=(0, .6), cut=(500, 3500), res=(.4, .7), env=(2, 4.5), fdec=(20, 90), amp=SHORT) + [("disperse", 14, 48, "B"), ("disperse_freq", 400, 2500, "R"), FILT(PF_OWN, PF_KORG, PF_SEM)],
      [src(.6, VEL, P_CUT, .1, .3), src(.6, RND, P_CUT, .1, .3), lfo(.4, P_CUT, .06, .15, sync=BARS4)]),
    G("Talking Pluck", (.4, .9, .3, .7, .6), "Wah, Cocked Wah, Quack, Mouth Harp, Talk Box, Duck Call, Kazoo, Yap",
      saw(det=(.15, .5), cut=(500, 3000), res=(.35, .65), env=(1.5, 3.5), fdec=(50, 300), amp=SHORT) + band(),
      [src(.7, VEL, P_CUT, .1, .3), lfo(.5, P_CUT, .08, .2, sync=BARS2, shape=TRI)]),
    G("Airy Pluck", (.7, .6, .7, .2, .4), "Feather Pluck, Down, Plume, Thistle, Dandelion, Gossamer Pluck, Cotton, Tinsel",
      saw(det=(.5, .9), cut=(500, 3000), res=(.1, .4), env=(0, 1), amp=adsr((.3, 3), (120, 500), (0, .1), (100, 500))) + high(),
      [lfo(.6, P_CUT, .08, .2, sync=BARS4, shape=TRI), lfo(.4, P_PAN, .3, .6, sync=BAR1), src(.4, VEL, P_LVL, .1, .3)]),
    G("Vocal Pluck", (.7, .6, .9, .2, .4), "Scat, Doo-Wop, Syllabic, Yodel, Chirrup, Cooing, Lalala, Beatbox",
      wt([T_SOPRANO, T_VOCAL], pos=(0, 1), cut=(1800, 12000), amp=SHORT) + body((.1, .5), (.1, .4)) + filt((.03, .2), (.5, 2), (80, 400)),
      [menv(.8, P_TP, -.5, .5, decay=(40, 250)), src(.6, RND, P_TP, .1, .4)]),
    G("Octave Pluck", (.9, .7, .4, .5, .2), "Ladder, Rung, Staircase, Escalator, Elevator, Trampoline, Pogo, Leapfrog",
      va(wave=(0, .3), cut=(900, 7000), res=(.1, .4), env=(2, 4), fdec=(60, 300), amp=SHORT) + two(O2_VA, UP1, (.25, .5), (-8, 8)) + [FILT(PF_PROPHET, PF_JUNO, PF_OWN)],
      [src(.6, VEL, P_CUT, .15, .3), lfo(.4, P_CUT, .06, .15, sync=BARS4)]),
    G("Struck Bar", (.5, .6, 1, .1, .6), "Vibes, Crotales, Metallophone, Saron, Bonang, Gender, Slentem, Tingsha",
      wt([T_BELL], pos=(.8, .1), cut=(2500, 16000), amp=adsr((.3, 2), (400, 2200), (0, .05), (300, 1200))) + body((0, .25), (0, .15)) + [("pos_env", .1, .35, "R"), ("pos_decay", 150, 1200, "B")],
      [src(.7, VEL, P_TP, -.3, -.1), lfo(.5, P_LVL, .1, .3, rate=(3.5, 6.5)), lfo(.3, P_PAN, .3, .6, sync=BAR1)]),
    G("Chip Pluck", (.4, .6, .2, .9, .1), "Arcade Pluck, Coin-Op, Pixel Coin, Platformer, Boss Fight, Level Up, Game Over, Insert Coin",
      va(wave=(1, 1), cut=(5000, 16000), res=(0, .1), env=(0, .5), amp=adsr((.3, .6), (60, 260), (.25, .5), (10, 40)), extra=[("pulse_width", .06, .25, "B")])
      + body((0, .1), (0, .1)) + two(O2_WT, DOWN, (.3, .5)) + [("table", T_STAIRS, T_STAIRS, "C"), ("position", 0, .6, "B"), FILT(PF_OWN)],
      [menv(.4, P_PITCH, .15, .28, decay=(10, 35)), src(.5, VEL, P_PW, .1, .3)]),
    G("Flanged Pluck", (.6, .9, .3, .6, .3), "Zipper, Velcro, Corduroy, Twill, Serge, Tweed, Denim, Herringbone",
      wt([T_PAIR], pos=(0, .9), cut=(500, 4000), amp=SHORT) + body((.1, .5), (.15, .45)) + filt((.35, .65), (0, 1.5), (60, 320)) + phase(),
      [lfo(1, P_TP, .3, .6, sync=BARS4, shape=TRI), lfo(.8, P_CUT, .2, .4, sync=BARS2, shape=TRI), src(.6, VEL, P_CUT, .15, .3)]),
]

# ================================================================= the arpeggio
MORE["arp"] = [
    G("Twin Saw Arp", (.8, .9, .5, .4, .3), "Tandem Arp, Relay Arp, Carousel, Ferris Wheel, Merry-go-round, Roundabout, Windmill, Waterwheel",
      va(wave=(0, .2), cut=(900, 7000), res=(.15, .45), env=(1.5, 3.5), fdec=(60, 260), amp=SHORT) + two(O2_VA, UNISON, (.4, .5), (8, 20)) + [FILT(PF_JUNO, PF_PROPHET, PF_MOOG)],
      [lfo(.9, P_CUT, .1, .25, sync=BARS4, shape=TRI), src(.5, VEL, P_CUT, .1, .25)]),
    G("Organ Arp", (.3, .7, .8, .3, .9), "Calliope, Barrel Organ, Fairground, Hurdy-Gurdy, Orchestrion, Pianola, Steam Organ, Street Organ",
      wt([T_ORGAN], pos=(0, 1), cut=(1000, 8000), amp=SHORT) + body((0, .35), (0, .25)) + filt((.05, .3), (.5, 2.5), (50, 250)),
      [lfo(.8, P_TP, .1, .35, sync=BARS4, shape=TRI), src(.5, VEL, P_CUT, .1, .3)]),
    G("Plucked Arp", (.5, .7, 1, .05, .6), "Arpeggione, Harp Guitar, Aeolian Harp, Santur, Qanun, Cimbalom, Autoharp, Kora",
      wt([T_STRING], pos=(.05, .9), cut=(1200, 9000), amp=PLUCKED) + body((.05, .35), (.05, .3)) + filt((.03, .2), (1, 3), (80, 450)),
      [lfo(.6, P_TP, .1, .3, sync=BARS4, shape=TRI), src(.7, VEL, P_TP, .1, .3), lfo(.4, P_PAN, .3, .6, sync=HALF)]),
    G("Random Digital Arp", (.4, .9, .2, .7, .4), "Scatter, Shuffle Arp, Permutation, Anagram, Jumble, Scramble, Kaleidoscope, Randomiser",
      wt([T_STEPS], pos=(.2, .8), cut=(1500, 11000), amp=SHORT) + body((.1, .5), (.1, .4)) + filt((.1, .45), (.5, 2.5), (50, 260)) + [FILT(PF_PROPHET, PF_XPANDER)],
      [lfo(1, P_TP, .3, .6, sync=SIXTEENTH, shape=SH), lfo(.6, P_CUT, .08, .2, sync=BARS4), src(.4, RND, P_PAN, .2, .5)]),
    G("Stacked FM Arp", (.5, .8, .4, .6, .5), "Lattice Arp, Molecule, Atom, Isotope, Ion Arp, Polymer, Catalyst Arp, Valence",
      wt([T_STACK], pos=(.05, .6), cut=(2000, 13000), amp=SHORT) + body((0, .4), (0, .35)),
      [lfo(1, P_TP, .15, .4, sync=BARS4, shape=TRI), src(.6, VEL, P_TP, .1, .3), lfo(.3, P_PAN, .3, .6, sync=BAR1)]),
    G("Folded Arp", (.3, .9, .3, .6, .6), "Zigzag, Chevron, Fishbone, Sawtooth Arp, Serration, Crenel, Dogtooth, Bunting",
      wt([T_FOLD], pos=(.02, .5), cut=(1500, 10000), amp=SHORT) + body((0, .35), (0, .3)) + filt((.03, .25), (.5, 2.5), (60, 300)),
      [lfo(1, P_TP, .15, .35, sync=BARS2, shape=TRI), src(.7, VEL, P_TP, .1, .3)]),
    G("Phased Arp", (.6, 1, .5, .4, .6), "Aurora Arp, Airglow, Northern Light, Halo Arp, Corona Arp, Nimbus Arp, Gleam, Glimmer",
      saw(det=(.25, .6), cut=(400, 2800), res=(.3, .65), env=(0, 1), amp=SHORT) + phase(),
      [lfo(1, P_CUT, .25, .5, sync=BARS4, shape=TRI), lfo(.4, P_PAN, .3, .6, sync=HALF)]),
    G("Telescope Arp", (.4, .9, .2, .8, .7), "Funnel, Aperture, Iris, Keyhole, Slit, Pinhole, Porthole, Spyhole",
      va(wave=(0, 1), cut=(800, 3800), res=(.3, .65), env=(.5, 2), fdec=(50, 260), amp=SHORT) + band(),
      [lfo(1, P_CUT, .2, .45, sync=BARS4, shape=TRI), src(.5, VEL, P_CUT, .1, .25)]),
    G("Flanged Arp", (.7, .8, .3, .5, .3), "Propeller, Rotorblade, Fan Arp, Airscrew, Vane, Impeller, Centrifuge, Gyroscope",
      wt([T_PAIR], pos=(.05, .95), cut=(1500, 10000), amp=SHORT) + body((.2, .6), (.2, .5)) + filt((.1, .35), (1, 3), (60, 300)) + [FILT(PF_JUNO, PF_OWN)],
      [lfo(1, P_TP, .25, .5, sync=BAR1, shape=SINE), lfo(.5, P_CUT, .1, .2, sync=BARS4)]),
    G("Triplet Arp", (.7, .7, .6, .4, .3), "Waltz, Tarantella, Gigue, Siciliana, Barcarolle, Hemiola, Triplet, Shuffle Step",
      va(wave=(0, .4), cut=(1000, 7000), res=(.15, .45), env=(1, 3), fdec=(60, 260), amp=adsr((.3, 3), (150, 500), (.1, .4), (60, 250))) + [FILT(PF_SEM, PF_JUNO, PF_MOOG)]
      + echo(D316, D38, (.25, .5), (.35, .6)), [lfo(1, P_CUT, .1, .25, sync=QT, shape=SAWDN), lfo(.6, P_LVL, .2, .5, sync=ET, shape=SAWDN)]),
    G("Dispersed Arp", (.6, .9, .1, .7, .4), "Sonar, Echo Sounder, Depth Charge, Bathyscaphe, Submarine, Periscope, Torpedo, Hydrophone",
      va(wave=(0, .5), cut=(1500, 10000), res=(.05, .3), env=(1, 3), fdec=(50, 220), amp=SHORT) + [("disperse", 6, 30, "B"), ("disperse_freq", 500, 3500, "R"), FILT(PF_OWN, PF_PROPHET)],
      [lfo(.8, P_CUT, .1, .25, sync=BARS4, shape=TRI), src(.5, VEL, P_CUT, .1, .25)]),
    G("Reed Arp", (.2, .6, .9, .1, .8), "Snake Charmer, Pungi, Bansuri, Ney, Duduk Arp, Minaret, Oasis, Caravan Arp",
      wt([T_REED], pos=(.05, .8), cut=(1500, 9000), amp=adsr((4, 15), (120, 450), (.2, .5), (50, 200))) + body((.05, .35), (.05, .3)) + [FILT(PF_OWN, PF_SEM)],
      [src(.8, VEL, P_TP, .15, .35), lfo(.6, P_TP, .1, .25, sync=BARS4, shape=TRI)]),
    G("Overtone Arp", (.2, .8, .5, .4, 1), "Resonance Arp, Formant, Harmonic Series, Flageolet, Partial, Node, Antinode, Eigenmode",
      wt([T_OVERTONE], pos=(.05, .95), cut=(2500, 13000), amp=adsr((.5, 5), (120, 500), (.05, .4), (60, 260))) + body((0, .3), (0, .25)),
      [lfo(1, P_TP, .2, .5, sync=BARS2, shape=TRI), src(.5, RND, P_TP, .1, .25)]),
    G("Chip Arp", (.5, .6, .2, .8, .1), "Eight-Bit, Joypad, Console, Handheld, Sidescroller, Maze, Pellet, Invader",
      wt([T_STAIRS], pos=(0, .9), cut=(2000, 13000), amp=SHORT) + body((0, .25), (0, .25)),
      [lfo(.8, P_TP, .15, .4, sync=BARS2, shape=SQUARE), src(.5, VEL, P_TP, .1, .3)]),
    G("Pumping Arp", (.9, .9, .3, .3, .4), "Bellows, Billow, Heave, Surge Arp, Inhale, Exhale, Breather, Piston Arp",
      saw(det=(.35, .7), cut=(700, 4500), res=(.1, .35), env=(.5, 2), fdec=(60, 260), amp=adsr((.5, 4), (150, 500), (.2, .5), (60, 250))) + [FILT(PF_JUNO, PF_OWN, PF_MOOG)],
      [lfo(1, P_CUT, .15, .35, sync=QUARTER, shape=SAWUP), lfo(.8, P_LVL, .3, .6, sync=QUARTER, shape=SAWUP), src(.4, ENERGY, P_CUT, .1, .3)]),
    G("Soprano Arp", (.7, .5, .8, .1, .4), "Nereid, Naiad, Dryad, Sylph, Undine, Oread, Lorelei, Melusine",
      wt([T_SOPRANO], pos=(0, 1), cut=(2500, 13000), amp=adsr((2, 12), (120, 500), (.1, .4), (80, 300))) + body((.15, .5), (.15, .4)),
      [lfo(1, P_TP, .2, .5, sync=BARS4, shape=TRI), lfo(.5, P_TP, .1, .25, sync=EIGHTH, shape=SH)]),
]

# ================================================================= the pad
SLOW = [("slow_mod", .2, .7, "R")]
MORE["pad"] = [
    G("Soprano Pad", (.9, .5, .9, .1, .6), "Vesper, Matins, Compline, Evensong, Lauds, Requiem, Magnificat, Kyrie",
      wt([T_SOPRANO], pos=(.05, .95), cut=(2000, 12000), amp=PAD_AMP) + body((.5, .85), (.3, .6)) + SLOW,
      [lfo(1, P_TP, .15, .4, sync=BARS4, shape=TRI), lfo(.6, P_PITCH, .05, .09, rate=(4.5, 5.8), fade=(.5, 1.5))]),
    G("Drawbar Pad", (.3, .7, .8, .3, 1), "Swell Box, Tremulant, Vox Humana, Celeste Stop, Gedackt, Salicional, Gamba Stop, Dulciana",
      wt([T_ORGAN], pos=(0, 1), cut=(900, 9000), amp=adsr((20, 200), (800, 2500), (.8, 1), (200, 1200))) + body((.2, .6), (.1, .35)) + [FILT(PF_OWN, PF_JUNO)],
      [lfo(.8, P_TP, .1, .4, sync=BARS4, shape=TRI), lfo(.6, P_LVL, .08, .25, rate=(4.5, 6.8)), lfo(.5, P_PITCH, .04, .07, rate=(4.5, 6.8))]),
    G("Reed Pad", (.2, .7, .8, .1, .9), "Harmonium, Accordion, Concertina Pad, Bandoneon, Melodeon, Shruti Box, Sheng, Harmonica",
      wt([T_REED], pos=(.05, .7), cut=(1200, 8000), amp=adsr((60, 500), (800, 2500), (.75, 1), (250, 1500))) + body((.4, .8), (.2, .45)) + SLOW + [FILT(PF_OWN, PF_SEM)],
      [lfo(.8, P_TP, .08, .25, sync=BARS2, shape=SMOOTH), src(.6, ENERGY, P_TP, .1, .3), lfo(.4, P_LVL, .05, .15, rate=(.2, .6))]),
    G("Overtone Pad", (.2, .8, .5, .3, 1), "Monastery, Stupa, Temple Pad, Prayer Wheel, Lama, Himalaya, Plateau Pad, Shrine",
      wt([T_OVERTONE], pos=(.05, .85), cut=(2500, 13000), amp=PAD_AMP) + body((.3, .7), (.15, .4)) + SLOW,
      [lfo(1, P_TP, .2, .45, sync=BARS4, shape=TRI), lfo(.5, P_PAN, .2, .5, rate=(.03, .15), shape=SMOOTH)]),
    G("Phaser Pad", (.7, 1, .6, .4, .6), "Aurora Borealis, Aurora Australis, Curtain Light, Solar Wind, Magnetosphere, Plasma Pad, Van Allen, Arcus",
      saw(det=(.35, .75), cut=(350, 2500), res=(.25, .6), env=(0, .8), amp=PAD_AMP) + phase(),
      [lfo(1, P_CUT, .3, .55, rate=(.03, .12)), lfo(.4, P_PAN, .2, .5, rate=(.03, .12), shape=SMOOTH)]),
    G("Flanged Pad", (.6, .9, .4, .6, .5), "Monsoon, Sirocco, Mistral, Zephyr, Chinook, Trade Wind, Bora, Levanter",
      wt([T_PAIR], pos=(.1, .9), cut=(1000, 9000), amp=PAD_AMP) + body((.4, .8), (.3, .6)) + [("resonance", .05, .25, "R"), FILT(PF_JUNO, PF_OWN)],
      [lfo(1, P_TP, .3, .6, rate=(.04, .2), shape=TRI), lfo(.6, P_CUT, .08, .2, sync=BARS4)]),
    G("Stepped Pad", (.3, .9, .3, .7, .6), "Terrace Pad, Stratum, Plinth, Ziggurat, Parapet, Scaffold, Stairwell, Mezzanine",
      wt([T_STEPS], pos=(.1, .9), cut=(1200, 9000), amp=PAD_AMP) + body((.4, .8), (.25, .55)) + [("resonance", .05, .3, "R"), FILT(PF_PROPHET, PF_SEM)],
      [lfo(.8, P_TP, .2, .5, sync=QUARTER, shape=SH), lfo(.6, P_CUT, .1, .25, sync=BARS4, shape=TRI)]),
    G("Bell Pad", (.7, .6, 1, .05, .6), "Carillon Pad, Belfry, Campanile, Angelus, Tintinnabuli, Chimes Pad, Steeple, Toll",
      wt([T_BELL], pos=(.1, .8), cut=(2000, 14000), amp=adsr((5, 120), (1500, 4000), (.3, .7), (800, 3500))) + two(O2_SAW, UNISON, (.2, .45), (-5, 5)) + body((.3, .7), (.2, .45)),
      [lfo(.8, P_TP, .1, .3, sync=BARS2, shape=SMOOTH), lfo(.4, P_PAN, .2, .5, rate=(.05, .2))]),
    G("Swelling Pad", (1, .7, .5, .3, .4), "Swell, Groundswell, Breaker, Billow Pad, High Tide, Flood Pad, Upwelling, Rising Sea",
      saw(det=(.4, .8), cut=(300, 1600), res=(.1, .4), amp=PAD_AMP) + swell((800, 3500), (.7, 1), (2, 4)) + [("filt_release", 800, 3000, "R"), FILT(PF_OWN, PF_JUNO, PF_MOOG)],
      [lfo(.5, P_PAN, .2, .5, rate=(.03, .15), shape=SMOOTH), src(.6, ENERGY, P_CUT, .1, .3)]),
    G("Thin Air Pad", (.9, .6, .8, .1, .6), "Contrail Pad, Cirrostratus, Vapour Trail, Sylph Pad, Gossamer Pad, Thistledown, Ether, Summit Air",
      saw(det=(.5, .9), cut=(500, 3000), res=(.05, .3), env=(0, .5), amp=PAD_AMP) + high(),
      [lfo(1, P_CUT, .1, .3, sync=BARS4, shape=TRI), lfo(.5, P_PAN, .3, .6, rate=(.04, .2), shape=SMOOTH)]),
    G("Twin Pulse Pad", (.6, .8, .8, .5, .7), "Two Moons, Twin Peaks, Twin Rivers, Double Rainbow, Parallel, Symmetry, Reflection, Mirror Lake",
      va(wave=(.8, 1), cut=(500, 5000), res=(.05, .3), env=(0, 1.5), fdec=(500, 2500), amp=PAD_AMP, extra=[("pulse_width", .2, .5, "B"), ("drift", 1, 3, "R")])
      + two(O2_VA, DOWN, (.25, .45), (-8, 8)) + [FILT(PF_JUNO, PF_SEM)], [lfo(1, P_PW, .3, .7, shape=TRI, rate=(.15, .8)), lfo(.5, P_CUT, .08, .2, sync=BARS4)]),
    G("Layered String Pad", (1, .6, .8, .2, .3), "Philharmonic, Symphony Hall, Concert Pad, Orchestra Pit, Conservatoire, Balcony, Proscenium, Grand Tier",
      saw(det=(.35, .65), cut=(900, 7000), res=(.03, .2), env=(0, 1), amp=adsr((120, 900), (1000, 3000), (.8, 1), (500, 2500))) + two(O2_VA, UP1, (.15, .35), (-6, 6)) + [FILT(PF_JUNO, PF_OWN)],
      [lfo(.7, P_PITCH, .04, .07, rate=(4.8, 6), fade=(.5, 1.5)), src(.7, ENERGY, P_CUT, .15, .35)]),
    G("Drifting FM Pad", (.2, .8, .5, .4, 1), "Nebular, Interstellar, Deep Space, Void Pad, Dark Matter, Event Horizon, Cosmic Dust, Parallax",
      wt([T_STACK], pos=(.02, .5), cut=(1500, 11000), amp=PAD_AMP) + body((.3, .7), (.15, .45)) + SLOW,
      [lfo(1, P_TP, .15, .4, rate=(.03, .15), shape=TRI), lfo(.5, P_CUT, .1, .2, sync=BARS4), lfo(.4, P_PAN, .3, .6, rate=(.03, .1), shape=SMOOTH)]),
    G("Pulsing Pad", (.9, .9, .4, .4, .5), "Heartbeat, Respiration, Tidal Pulse, Lighthouse, Beacon Pad, Metronomic, Semaphore Pad, Signal Fire",
      saw(det=(.35, .7), cut=(600, 5000), res=(.1, .35), env=(0, 1), amp=adsr((20, 200), (800, 2500), (.8, 1), (300, 1500))) + [FILT(PF_OWN, PF_JUNO, PF_SEM)],
      [lfo(1, P_LVL, .3, .7, sync=EIGHTH, shape=SAWDN), lfo(.7, P_CUT, .1, .25, sync=EIGHTH, shape=SAWDN), lfo(.5, P_CUT, .1, .25, sync=BARS4, shape=TRI)]),
    G("Vowel Pad", (.5, .8, .6, .5, .8), "Diphthong, Vowel Pad, Sonant, Murmuration, Whispering Gallery, Hum, Undertone, Sotto Voce",
      saw(det=(.35, .7), cut=(450, 2200), res=(.35, .65), env=(0, .8), amp=PAD_AMP) + band(),
      [lfo(1, P_CUT, .15, .4, sync=BARS2, shape=TRI), lfo(.5, P_RES, .05, .15, rate=(.05, .2))]),
    G("Dark Growl Pad", (.2, .7, 0, 1, .6), "Catacomb, Dungeon, Oubliette, Mineshaft, Quarry, Tunnel, Culvert, Sinkhole",
      wt([T_GROWL], pos=(.05, .95), cut=(400, 3500), amp=PAD_AMP) + body((.4, .8), (.25, .55)) + [("resonance", .1, .35, "R"), FILT(PF_MOOG, PF_KORG, PF_DIODE)],
      [lfo(1, P_TP, .25, .5, sync=BARS4, shape=TRI), lfo(.6, P_CUT, .1, .3, sync=BARS2)]),
]

# ================================================================= the stab
MORE["stab"] = [
    G("Layered Stab", (1, .5, .4, .4, .1), "Festival Stab, Arena, Stadium, Encore Stab, Pyrotechnic, Confetti Stab, Mainstage Stab, Headliner",
      saw(det=(.4, .8), cut=(1500, 9000), env=(1.5, 3.5), fdec=(80, 400), amp=CHORD) + two(O2_FM, UP1, (.15, .35))
      + [("fm_ratio", L(1, 2, 3), None, "R"), ("fm_index", 1, 3.5, "B"), ("fm_decay", 40, 250, "B"), FILT(PF_OWN, PF_JUNO)], [src(.6, VEL, P_CUT, .15, .3), src(.6, ENERGY, P_CUT, .1, .3)]),
    G("Twin Saw Stab", (.7, .8, .5, .6, .5), "Double Tap, One-Two, Left-Right, Combination, Uppercut, Hook, Cross, Knockout",
      va(wave=(0, .3), cut=(800, 7000), res=(.1, .4), env=(1.5, 3.5), fdec=(80, 400), amp=CHORD) + two(O2_VA, UNISON, (.4, .5), (8, 22)) + [FILT(PF_PROPHET, PF_JUNO, PF_MOOG)],
      [src(.6, VEL, P_CUT, .15, .3), lfo(.5, P_CUT, .08, .2, sync=BARS4)]),
    G("Club Organ Stab", (.3, .7, .8, .4, 1), "Chicago Stab, Jersey, Gospel House, Jackmaster, Sunday School, Vestry, Pew, Choirstall",
      wt([T_ORGAN], pos=(0, 1), cut=(700, 8000), amp=CHORD) + body((0, .35), (0, .25)) + filt((.05, .3), (1, 3), (60, 300)) + [FILT(PF_MOOG, PF_OWN)],
      [src(.6, VEL, P_CUT, .1, .3), lfo(.4, P_LVL, .05, .2, rate=(5.5, 7))]),
    G("Italo Keys Stab", (.6, .5, 1, .3, .4), "Italo, Riviera, Rimini, Ibiza, Adriatic, Promenade, Lido, Beach Club",
      wt([T_STRING, T_STACK], pos=(.1, .5), cut=(1800, 12000), amp=adsr((.3, 2), (300, 1200), (0, .15), (80, 400))) + two(O2_WT, UP1, (.15, .35), (-5, 5)) + body((.1, .4), (.1, .3))
      + filt((.03, .2), (.5, 2), (120, 600)), [src(.7, VEL, P_TP, .1, .3), src(.6, VEL, P_CUT, .1, .3)]),
    G("Sweeping Stab", (.4, .9, .2, .8, .8), "Swipe, Windscreen, Brushstroke, Sweep Stab, Scythe, Sickle, Slash, Swath",
      saw(det=(.3, .7), cut=(500, 3000), res=(.3, .65), env=(1, 3), fdec=(80, 500), amp=CHORD) + band(),
      [lfo(.9, P_CUT, .15, .4, sync=BARS4, shape=TRI), src(.5, VEL, P_CUT, .1, .25)]),
    G("Phased Stab", (.4, .9, .4, .5, .9), "Ripple Stab, Undulation, Wavefront, Meander, Oxbow, Delta Stab, Estuary, Tideway",
      saw(det=(.3, .7), cut=(400, 2800), res=(.3, .6), env=(0, 1.5), amp=adsr((.5, 5), (200, 900), (0, .3), (100, 500))) + phase(),
      [lfo(1, P_CUT, .25, .5, sync=BARS4, shape=TRI), lfo(.4, P_PAN, .2, .5, sync=BARS2)]),
    G("Digital Stab", (.4, .8, .1, .9, .3), "Data Burst, Error Code, Stack Trace, Kernel, Buffer, Overflow, Segfault, Interrupt",
      wt([T_STEPS, T_STAIRS], pos=(.05, .95), cut=(1200, 10000), amp=CHORD) + body((.2, .6), (.15, .45)) + filt((.1, .4), (1, 3), (60, 320)) + [FILT(PF_PROPHET, PF_KORG)],
      [src(.7, RND, P_TP, .15, .4), src(.6, VEL, P_CUT, .1, .3)]),
    G("Vocal Stab", (.8, .5, .8, .3, .3), "Choir Hit, Gasp, Exclamation, Outcry, Interjection, Acclaim, Chorus Hit, Proclaim",
      wt([T_SOPRANO], pos=(0, 1), cut=(2000, 12000), amp=adsr((2, 15), (180, 700), (.1, .4), (100, 450))) + body((.4, .8), (.25, .55)),
      [menv(.7, P_TP, -.4, .4, decay=(60, 400)), src(.5, VEL, P_CUT, .1, .3)]),
    G("Reed Stab", (.2, .6, .9, .2, .8), "Musette Stab, Bal, Tango, Milonga, Bistro, Montmartre, Seine, Cabaret",
      wt([T_REED], pos=(.05, .85), cut=(1200, 9000), amp=adsr((3, 15), (150, 600), (.2, .5), (60, 300))) + body((.3, .7), (.2, .45)) + [FILT(PF_OWN, PF_SEM)],
      [src(.8, VEL, P_TP, .1, .3), lfo(.5, P_TP, .08, .2, sync=BARS2)]),
    G("Dispersed Stab", (.7, .9, 0, .8, .3), "Rebar, Girder, Anvil Stab, Sheet Metal, Spring Steel, Pipeline, Scaffold Stab, Gantry",
      saw(det=(.3, .7), cut=(1500, 9000), env=(1, 3), fdec=(60, 300), amp=CHORD) + [("disperse", 6, 26, "B"), ("disperse_freq", 400, 2500, "R"), FILT(PF_OWN, PF_PROPHET)],
      [src(.6, VEL, P_CUT, .1, .3), lfo(.4, P_CUT, .08, .2, sync=BARS4)]),
    G("Reversed Stab", (.7, .7, .5, .4, .6), "Backspin, Rewind, Reverse, Suction, Intake, Inhale Stab, Undertow Stab, Retrograde",
      saw(det=(.3, .7), cut=(500, 3000), res=(.1, .4), amp=adsr((40, 130), (300, 900), (.6, .9), (15, 60))) + swell((60, 220), (.5, .9), (1.5, 3)) + [FILT(PF_OWN, PF_JUNO)],
      [src(.5, ENERGY, P_CUT, .1, .3), lfo(.4, P_CUT, .08, .2, sync=BARS4)]),
    G("Growl Stab", (.5, .6, 0, 1, .1), "Bark, Snap Jaw, Fang, Claw, Talon, Tusk, Horn Butt, Maul",
      wt([T_GROWL], pos=(.1, .9), cut=(1000, 8000), amp=CHORD) + body((.3, .7), (.2, .5)) + filt((.1, .45), (1, 3), (60, 350)) + [FILT(PF_KORG, PF_MOOG, PF_DIODE)],
      [menv(.8, P_TP, -.5, -.2, decay=(60, 350)), src(.6, VEL, P_CUT, .1, .3)]),
    G("Folded Stab", (.3, .9, .3, .7, .6), "Crumple, Crush, Dent, Buckle, Warp, Kink, Pucker, Wrinkle",
      wt([T_FOLD], pos=(.02, .3), cut=(1500, 10000), amp=CHORD) + body((.2, .6), (.15, .4)) + [("pos_env", .2, .6, "R"), ("pos_decay", 60, 450, "B")],
      [src(.8, VEL, P_TP, .1, .3), lfo(.5, P_TP, .08, .2, sync=BARS4, shape=TRI)]),
    G("Bell Stab", (.5, .6, .9, .2, .5), "Gong Stab, Chime Stab, Toll Stab, Tam-tam, Church Stab, Clang, Peal, Knell",
      wt([T_BELL], pos=(.7, .05), cut=(2500, 15000), amp=adsr((.3, 3), (300, 1500), (0, .15), (200, 900))) + two(O2_SAW, UNISON, (.15, .4), (-6, 6)) + body((.2, .5), (.15, .35)),
      [src(.6, VEL, P_TP, -.3, -.1), lfo(.3, P_PAN, .2, .5, sync=BAR1)]),
    G("Flanged Stab", (.6, .8, .2, .8, .3), "Jetwash, Flypast, Barrel Roll, Loop-the-loop, Immelmann, Nosedive, Tailspin, Wingover",
      wt([T_PAIR], pos=(.1, .9), cut=(1200, 9000), amp=CHORD) + body((.3, .7), (.25, .55)) + filt((.1, .35), (1, 3), (80, 400)) + [FILT(PF_JUNO, PF_PROPHET)],
      [lfo(1, P_TP, .25, .5, sync=BARS2, shape=TRI), src(.6, VEL, P_CUT, .15, .3)]),
    G("Long Dub Stab", (.2, .7, .5, .3, 1), "Fathom Stab, Sounding, Mooring, Buoy, Anchorage, Harbour, Foghorn Stab, Breakwater",
      saw(det=(.2, .55), cut=(400, 3000), res=(.2, .5), env=(1, 2.5), fdec=(200, 1200), amp=adsr((1, 10), (600, 2200), (0, .15), (300, 1200))) + [FILT(PF_MOOG, PF_SEM, PF_JUNO)]
      + echo(D316, D4, (.35, .6), (.5, .7)) + [("delay_low_pass", 1500, 5000, "R")], [lfo(.8, P_CUT, .1, .3, sync=BARS4, shape=SMOOTH), src(.4, RND, P_CUT, .05, .15)]),
]

# ================================================================= the bass
SOFT_AMP = ((1, 5), (250, 900), (.6, .95), (60, 200))
MORE["bass"] = [
    # (No sub oscillator in this bank: the sub is a voice of its own here, at the very octave it would double.)
    G("Narrow Pulse", (.8, .9, .4, .6, .3), "Slit Bass, Sliver Bass, Splinter Bass, Blade Bass, Razor, Lancet, Scalpel, Stiletto",
      ms((.9, 1), (450, 2400), (.1, .35), (1, 2.5), (50, 180), L(M_PROPHET, M_SEM, M_JUNO), extra=[("pulse_width", .07, .2, "B")]),
      [src(.5, VEL, S_CUT, .1, .25), lfo(.5, S_PW, .08, .2, sync=BARS2, shape=TRI)]),
    G("Breathing Width", (.5, .9, .3, .6, .7), "Undercurrent, Rip Bass, Drag Bass, Churn, Turbid, Whirlpool, Gyre Bass, Backwash",
      ms((.8, 1), (300, 1300), (.1, .35), (.5, 2), (100, 300), L(M_JUNO, M_SEM), amp=((1, 4), (200, 600), (.4, .8), (40, 120)), extra=[("pulse_width", .3, .5, "R")]),
      [lfo(1, S_PW, .4, .8, shape=TRI, rate=(.3, 2.2)), lfo(.5, S_CUT, .06, .15, sync=BARS2)]),
    G("Gliding Bass", (.3, .7, .5, .4, 1), "Glider, Skater, Slalom, Toboggan, Luge, Bobsleigh, Sled, Curling",
      ms((0, .7), (250, 1000), (.1, .35), (.8, 2.2), (100, 300), L(M_MOOG, M_SEM, M_JUNO), amp=((1, 4), (200, 600), (.4, .8), (60, 160)), extra=[("glide", 40, 130, "B")]),
      [src(.5, VEL, S_CUT, .1, .2), lfo(.4, S_CUT, .05, .12, sync=BAR1)]),
    G("Accented Bass", (.6, .8, .2, .9, .3), "Stress, Emphasis, Downbeat, Upbeat, Syncope, Backbeat, Anacrusis, Marcato",
      ms((0, .4), (220, 900), (.25, .5), (1.5, 3.5), (50, 180), L(M_DIODE, M_PROPHET, M_MOOG), extra=[("accent", .5, .95, "B")]),
      [src(.9, VEL, S_CUT, .2, .4), src(.6, VEL, S_ENV, .1, .3)]),
    G("Clicking Short Bass", (1, .7, .2, .6, .2), "Tick Bass, Tack, Snapper, Clicker, Trigger, Latch, Flint Bass, Beetle",
      ms((0, .2), (250, 900), (.15, .4), (3.5, 5.5), (15, 50), L(M_PROPHET, M_JUNO, M_MOOG), amp=((.5, 1), (60, 180), (0, .25), (15, 40))), [src(.6, VEL, S_ENV, .1, .3)]),
    G("Held Bass", (.3, .8, .8, .2, 1), "Pedal Point, Fundament, Tenuto, Drone Bass, Long Bow, Organ Point, Sostenuto, Legato",
      ms((0, .6), (200, 900), (.05, .25), (.2, 1), (200, 900), L(M_SEM, M_JUNO, M_MOOG), amp=SOFT_AMP), [lfo(.9, S_CUT, .08, .2, sync=BARS4, shape=TRI), lfo(.4, S_PW, .2, .5, rate=(.1, .5))]),
    G("Wah Bass", (.3, .8, .4, .8, .7), "Quack Bass, Yoi, Wow Bass, Auto-Wah, Mouth Bass, Yawn, Gulp, Chew",
      ms((0, .4), (150, 500), (.35, .6), (0, .5), (100, 300), L(M_MOOG, M_KORG, M_SEM), amp=((.5, 3), (200, 500), (.3, .7), (40, 120))),
      [menv(1, S_CUT, .35, .65, decay=(80, 350), attack=(15, 90)), src(.5, VEL, S_CUT, .1, .2)]),
    G("Driven Pulse", (.6, .6, 0, 1, .1), "Bulldozer, Excavator, Steamroller, Jackhammer, Piledriver, Wrecking Ball, Backhoe, Forklift",
      ms((.7, 1), (300, 1300), (.15, .4), (1, 3), (60, 200), L(M_DIODE, M_PROPHET, M_WASP), drive=(.55, .9), extra=[("pulse_width", .15, .5, "B")]), [src(.6, VEL, S_DRIVE, .1, .3), lfo(.4, S_PW, .2, .4, sync=BAR1)]),
    G("Punching Bass", (.9, .7, .2, .5, .3), "Jab, Haymaker, Body Blow, Kick Bass, Thump, Wallop, Thwack, Clout",
      ms((0, .3), (250, 900), (.1, .3), (1.5, 3), (40, 130), L(M_JUNO, M_MOOG, M_PROPHET)), [menv(1, S_PITCH, .35, .6, decay=(8, 24)), src(.5, VEL, S_CUT, .1, .25)]),
    G("Patch Bay Bass", (.3, .7, .1, 1, .3), "Patchbay, Patch Cord, Banana Plug, Jack Plug, Breadboard, Solder, Flux Bass, Eurorack",
      ms((0, 1), (180, 800), (.4, .7), (1.5, 3.5), (50, 220), L(M_KORG, M_POLIVOKS), drive=(.3, .7)), [lfo(.6, S_CUT, .08, .2, sync=EIGHTH, shape=SH), src(.5, VEL, S_CUT, .1, .25)]),
    G("Velvet Bass", (.7, .9, .7, .1, .7), "Velvet Bass, Satin Bass, Silk Bass, Suede, Chenille, Cashmere, Velour, Plush",
      ms((0, .5), (250, 1000), (0, .15), (.8, 2.2), (80, 250), L(M_XPANDER, M_JUNO, M_SEM), drive=(0, .1), extra=[("key_track", .6, 1, "R")]), [lfo(.6, S_CUT, .05, .15, sync=BARS4, shape=TRI)]),
    G("Tremolo Bass", (.7, .8, .2, .7, .3), "Helicopter, Propeller Bass, Rotor Bass, Paddle Wheel, Outboard, Diesel, Two-Stroke, Idle",
      ms((0, .4), (300, 1200), (.1, .35), (.5, 1.5), (150, 400), L(M_JUNO, M_MOOG, M_PROPHET), amp=((.5, 2), (300, 700), (.6, .9), (30, 90))),
      [lfo(1, S_LVL, .3, .55, sync=SIXTEENTH, shape=SAWDN), lfo(.6, S_CUT, .1, .2, sync=SIXTEENTH, shape=SAWDN)]),
    G("Restless Filter Bass", (.4, .9, .2, .8, .6), "Will-o'-the-wisp, Poltergeist, Imp, Goblin, Kobold, Gremlin, Sprite Bass, Pixie",
      ms((0, .5), (250, 1000), (.25, .55), (1, 2.5), (50, 180), L(M_SEM, M_XPANDER, M_KORG)), [lfo(1, S_CUT, .12, .3, shape=SH, sync=EIGHTH), lfo(.5, S_ENV, .1, .3, sync=BARS2)]),
    G("Felt Bass", (.1, .5, .7, .1, 1), "Blanket, Duvet, Quilt, Pillow, Mattress, Eiderdown, Cushion, Bolster",
      ms((0, 1), (150, 500), (0, .15), (.3, 1.2), (80, 250), L(M_MOOG, M_SEM), drive=(0, .15), amp=((1, 5), (200, 600), (.3, .7), (60, 160)), extra=[("high_cut", 700, 2200, "A")]),
      [src(.5, VEL, S_CUT, .05, .15)]),
    G("Rising Power", (.9, .8, .2, .6, .3), "Kilowatt, Megawatt, Gigawatt, Reactor, Turbogenerator, Transformer, Substation, Power Grid",
      ms((0, .3), (200, 700), (.15, .4), (1.5, 3), (60, 200), L(M_JUNO, M_PROPHET, M_DIODE)), [src(1, ENERGY, S_CUT, .2, .45), src(.7, ENERGY, S_DRIVE, .1, .35), src(.5, VEL, S_CUT, .1, .2)]),
    G("Morphing Pulse Bass", (.5, 1, .3, .6, .5), "Chrysalis, Pupa, Larva, Imago, Cocoon, Tadpole, Fledgling, Hatchling",
      ms((.3, 1), (300, 1200), (.15, .4), (1, 2.5), (60, 220), L(M_XPANDER, M_PROPHET, M_JUNO), extra=[("pulse_width", .1, .5, "R")]),
      [lfo(1, S_PW, .3, .7, sync=BARS4, shape=TRI), lfo(.8, S_CUT, .1, .25, sync=BARS4, shape=TRI)]),
]

# ================================================================= the 303
MORE["acid"] = [
    G("Overclocked", (.2, .4, 0, 1, .1), "Piranha, Barracuda, Anglerfish, Moray, Stingray, Lionfish, Viperfish, Pufferfish",
      ms((0, .2), (250, 1500), (.6, .85), (3, 6), (25, 200), L(M_DIODE), drive=(.4, .8), extra=[("accent", .7, 1, "R")]), [src(.9, VEL, S_ENV, .2, .5), src(.5, VEL, S_RES, .05, .12)]),
    G("Fuzz Acid", (.2, .3, 0, 1, .1), "Fuzz Box, Distortion Acid, Overload, Clipping, Feedback Acid, Stompbox, Rectifier, Valve Acid",
      ms((0, .5), (350, 1400), (.45, .7), (2, 4), (80, 300), L(M_DIODE, M_WASP), drive=(.65, .9), extra=[("high_cut", 3000, 9000, "A")]), [lfo(.6, S_CUT, .08, .2, sync=BARS2, shape=TRI)]),
    G("Ladder Acid", (.2, .6, .1, .8, .4), "Rung Acid, Stepladder, Trellis Acid, Gangway, Companionway, Rope Ladder, Stile, Fire Escape",
      ms((0, .4), (200, 1000), (.5, .8), (2, 4.5), (80, 350), L(M_MOOG), drive=(.15, .5)), [src(.6, VEL, S_CUT, .1, .3), lfo(.5, S_CUT, .08, .2, sync=BARS4)]),
    G("Velvet Acid", (.3, .7, .4, .6, .7), "Velvet Acid, Satin Acid, Silk Acid, Cream, Butter, Custard, Syrup Acid, Nectar",
      ms((0, .3), (250, 1100), (.4, .7), (1.5, 3.5), (100, 400), L(M_JUNO, M_XPANDER), drive=(0, .2)), [lfo(.8, S_CUT, .1, .25, sync=BARS4, shape=TRI)]),
    G("Siberian Acid", (.1, .4, 0, 1, .2), "Steppenwolf, Taiga Acid, Permafrost, Icebreaker, Siberia, Kolyma, Norilsk, Baikal",
      ms((0, 1), (320, 1300), (.45, .7), (2, 4), (70, 280), L(M_POLIVOKS), drive=(.3, .6)), [lfo(.6, S_CUT, .08, .22, sync=HALF, shape=TRI), src(.6, VEL, S_CUT, .1, .3)]),
    G("Low Acid", (.2, .6, .1, .8, .6), "Submersible, Keel, Ballast, Bilge, Hull, Anchor Acid, Fathom Acid, Plumb",
      ms((.2, .8), (220, 700), (.4, .65), (1.5, 3), (150, 500), L(M_DIODE, M_MOOG), drive=(.2, .5)), [src(.6, VEL, S_CUT, .1, .25), lfo(.5, S_PW, .1, .3, sync=BARS2)]),
    G("Long Acid", (.3, .7, .2, .7, .5), "Sustain, Long Exposure, Slow Burn, Marathon, Linger, Drawl, Prolong, Adagio",
      ms((0, .3), (200, 900), (.55, .8), (2.5, 4.5), (400, 1600), L(M_DIODE, M_MOOG), amp=((.5, 2), (400, 1200), (.4, .8), (40, 120))), [lfo(.6, S_RES, .05, .12, sync=BARS4)]),
    G("Tick Acid", (.3, .7, .1, .8, .4), "Tick Acid, Ping Acid, Pip, Blink, Dot, Dash, Morse, Telegraph",
      ms((0, .4), (300, 1500), (.65, .88), (2.5, 5), (18, 70), L(M_DIODE, M_KORG, M_MOOG), amp=((.5, 1), (60, 200), (0, .1), (15, 50))), [src(.7, VEL, S_CUT, .1, .3), src(.5, RND, S_CUT, .05, .15)]),
    G("Sliding Acid", (.2, .5, .1, 1, .3), "Slither, Serpent, Viper, Cobra, Python, Mamba, Adder, Anaconda",
      ms((0, .4), (250, 1200), (.5, .8), (2, 4), (100, 350), L(M_DIODE, M_KORG), extra=[("glide", 70, 160, "B")]), [lfo(.6, S_CUT, .1, .25, sync=BAR1, shape=TRI)]),
    G("Triplet Acid", (.3, .6, .1, .9, .3), "Triplet Acid, Cross-Rhythm, Polymeter, Hemiola Acid, Shuffle Acid, Three-Step, Jig, Reel",
      ms((0, .4), (520, 1600), (.5, .72), (1.5, 3), (80, 260), L(M_DIODE, M_MOOG)), [lfo(1, S_CUT, .1, .22, sync=ET, shape=TRI), src(.5, VEL, S_CUT, .1, .2)]),
    G("Wandering Acid", (.3, .7, .2, .8, .6), "Nomad, Rover, Drifter, Vagabond, Wayfarer, Pilgrim, Rambler, Itinerant",
      ms((0, .4), (250, 1000), (.5, .8), (2, 4), (80, 320), L(M_DIODE, M_SEM, M_MOOG)), [lfo(1, S_CUT, .2, .45, rate=(.05, .3), shape=SMOOTH), lfo(.6, S_RES, .06, .15, rate=(.05, .3), shape=SMOOTH)]),
    G("Accordion Acid", (.2, .6, .1, .9, .3), "Accordion Acid, Bellows Acid, Gills, Lungs, Diaphragm, Inflate, Deflate, Bladder",
      ms((.8, 1), (250, 1100), (.5, .8), (2, 4), (80, 300), L(M_DIODE, M_PROPHET), extra=[("pulse_width", .2, .5, "B")]), [lfo(1, S_PW, .4, .8, sync=BAR1, shape=TRI), src(.5, VEL, S_CUT, .1, .25)]),
    G("Squealing Acid", (.2, .4, 0, 1, .1), "Squeal, Squeak, Tyre, Brake, Hinge Acid, Chalk, Whistle Acid, Kettle Acid",
      ms((0, .4), (500, 2400), (.78, .92), (1.5, 3.5), (100, 400), L(M_DIODE, M_KORG), drive=(.2, .5)), [lfo(.8, S_CUT, .1, .25, sync=QUARTER, shape=SMOOTH), src(.6, VEL, S_CUT, .1, .3)]),
    G("Citrus Acid", (.3, .7, .6, .4, .8), "Lemon, Lime, Citrus, Sherbet, Grapefruit, Yuzu, Tangerine, Bergamot",
      ms((0, .5), (300, 1300), (.3, .55), (1.5, 3), (70, 260), L(M_DIODE, M_JUNO, M_SEM), drive=(0, .2)), [src(.7, VEL, S_CUT, .1, .3), lfo(.5, S_CUT, .06, .15, sync=BARS4)]),
    G("Hands-On Acid", ACID, "Knob Twist, Hands-On, Tweaker, Fader, Ride, Automation, Gesture, Filter Ride",
      ms((0, .3), (320, 1100), (.5, .75), (1, 2.5), (60, 250), L(M_DIODE)), [lfo(1, S_ENV, .3, .7, sync=BARS4, shape=TRI), lfo(.7, S_CUT, .1, .25, sync=BARS4, shape=SAWUP), lfo(.4, S_RES, .05, .12, sync=BARS2)]),
    G("Tremolo Acid", (.4, .6, .1, .9, .2), "Machine Gun, Sprinkler, Woodpecker, Ratchet Acid, Rattle, Sewing Machine, Typewriter, Teleprinter",
      ms((0, .4), (300, 1300), (.5, .8), (2, 4), (100, 400), L(M_DIODE, M_PROPHET), amp=((.5, 1), (250, 600), (.5, .9), (30, 90))), [lfo(1, S_LVL, .4, .8, sync=SIXTEENTH, shape=SAWDN), lfo(.5, S_CUT, .1, .2, sync=HALF)]),
]

# ================================================================= the kick
MORE["kick"] = [
    G("Held Body", (.9, .6, .2, .3, .2), "Plateau, Tableland, Escarpment, Bluff, Headland, Promontory, Cape, Peninsula",
      kk(2, (48, 56), (240, 400), (12, 20), (180, 300), (.3, .5), (.2, .45), [("amp_hold", 50, 110, "B"), ("punch", .4, .65, "R"), ("top_level", -16, -9, "R")])),
    G("Tight Gate", (.8, .7, .1, .6, .2), "Gatepost, Turnstile, Barrier, Checkpoint, Roadblock, Bollard, Kerb, Speed Bump",
      kk(2, (50, 58), (240, 380), (12, 18), (180, 280), (.3, .5), (.25, .5), [("tail_limit", -16, -8, "R"), ("punch", .5, .7, "R")])),
    G("Sound System", (.2, .5, .5, .2, 1), "Boomer, Low Rider, Trunk, Bassbin, Cabinet, Speaker Stack, Horn Loaded, Scoop",
      kk(1, (42, 50), (110, 200), (20, 34), (500, 850), (.1, .3), (.05, .2), [("top_level", -40, -24, "R"), ("dip", -5, -2, "R")])),
    G("Machine Shop", (.3, .1, 0, 1, 0), "Buzzsaw, Grinder, Chainsaw, Drill, Mill, Lathe, Router, Sander",
      kk(2, (50, 60), (280, 520), (10, 16), (240, 360), (.7, .95), (.3, .6), [("clip", 1, 1, "C"), ("top_drive", .7, 1, "R"), ("top_level", -10, -4, "R"), ("dip_freq", 300, 800, "R"), ("dip", -8, -3, "R")])),
    G("Small Click", (.3, 1, .4, .3, .6), "Pebble, Marble, Button, Bead, Cap, Cork, Stopper, Peg",
      kk(0, (46, 54), (180, 300), (12, 20), (220, 340), (.1, .3), (.3, .6), [("click_decay", 1, 4, "B"), ("click_tone", 4500, 11000, "A"), ("top_level", -50, -30, "R")])),
    G("Record Crate", (.2, .6, 1, .2, .8), "Crate, Sleeve, Dustcover, Slipmat, Turntable, Tonearm, Cartridge, Groove",
      kk(2, (46, 54), (180, 300), (16, 26), (280, 420), (.2, .45), (.05, .25), [("tone", 1200, 5000, "A"), ("top_level", -18, -10, "R"), ("top_cut", 80, 200, "R")])),
    G("Knuckle Layer", (.7, .8, .3, .5, .3), "Knuckle, Fist, Elbow, Shoulder, Heel, Boot, Stomp, Clog",
      kk(2, (48, 56), (220, 360), (14, 20), (280, 400), (.25, .45), (.2, .45), [("top_level", -8, -3, "R"), ("top_pitch", -12, -2, "R"), ("top_decay", 35, 110, "B"), ("top_cut", 150, 500, "R")])),
    G("Round Sine", (.1, .5, .7, 0, 1), "Heartbeat, Pulse Beat, Footfall, Footstep, Tread, Pace, Stride, Gait",
      kk(0, (42, 52), (90, 170), (18, 32), (300, 520), (0, .12), (0, .08), [("top_level", -60, -40, "R"), ("tone", 800, 4000, "A"), ("amp_attack", .3, 2, "R")])),
]

# ================================================================= the sub
MORE["sub"] = [
    G("Half-Beat Hold", (.5, .9, .5, .4, .7), "Landing Strip, Quay, Wharf, Pier, Berth, Slipway, Causeway, Pontoon", sb((1, 4), (150, 350), (.5, .85), (40, 90), (70, 140), (.1, .3))),
    G("Growling Octave", (.6, .4, .1, .9, .2), "Gnash, Snort, Bristle, Hackle, Mane, Hoof, Hide, Horn", sb((.5, 2), (60, 160), (.2, .5), (30, 80), (160, 300), (.4, .8), (1, 1))),
    G("Slow Tide", (.2, .5, .8, .1, 1), "Low Water, Slack Water, Backwater, Millpond, Tarn, Loch, Mere, Lagoon", sb((10, 40), (300, 900), (.7, 1), (200, 500), (50, 110), (0, .1))),
    G("Clean Click", (.9, .6, .3, .6, .2), "Dot, Point, Speck, Fleck, Notch, Nick, Tab, Stub", sb((.5, 1), (25, 55), (0, 0), (15, 30), (140, 280), (0, .15))),
]

# ================================================================= a lane of the kit
MORE["perc"] = [
    G("Box Hats", (.4, .9, .5, .6, .8), "Sequin, Bugle Bead, Spangle, Glitter, Foil, Tinsel, Stud, Rhinestone",
      pc(1, (4500, 8500), (15, 55), (4000, 11000), 1, [("metal_scale", 1.6, 2.8, "R"), ("noise", 0, .1, "R"), ("resonance", .4, .75, "R")]), roles=[CH, RH]),
    G("Circuit Hats", (.4, .8, .2, .9, .4), "Circuit Hat, Solder, Diode Hat, Resistor, Capacitor, Relay Hat, Fuse, Wire",
      pc(4, (3500, 8000), (15, 60), (6000, 15000), 2, [("fm_ratio", 1.3, 4.7, "R"), ("fm_index", 1.5, 6, "B"), ("noise", .1, .4, "R"), ("noise_decay", 15, 50, "B")]), roles=[CH, RH, SHAKER]),
    G("Dusty Hats", (.2, .6, .9, .2, 1), "Crackle Hat, Dust Hat, Groove Hat, Needle Drop, Runout, Lead-In, Surface, Scratch",
      pc(0, (3000, 7000), (25, 80), (3500, 9000), 1, [("noise", .8, 1, "R"), ("noise_decay", 25, 80, "B"), ("resonance", .1, .35, "R")]), roles=[CH, RH]),
    G("Foot Hats", (.7, .8, .6, .6, .5), "Foot Hat, Half Open, Sloshy, Trashy, Loose, Clutch, Chick, Pedal Hat",
      pc(1, (4500, 8000), (90, 220), (5500, 14000), 2, [("noise", .3, .6, "R"), ("noise_decay", 80, 200, "B"), ("noise_type", 1, 1, "C"), ("metal_scale", .8, 1.3, "R")]), roles=[OH, RH]),
    G("Open Wash", (1, .7, .5, .5, .4), "Surge Hat, Sheet Rain, Steam Hat, Geyser, Fountain, Sprinkler, Jetspray, Waterjet",
      pc(0, (6000, 11000), (250, 700), (3500, 11000), 1, [("noise", 1, 1, "C"), ("noise_decay", 250, 700, "B"), ("resonance", .65, .92, "R")]), roles=[OH]),
    G("Box Clap", (.3, .8, .6, .6, .9), "Handclap, Palm, High Five, Slap Hand, Clap Trap, Flamenco Clap, Snap Clap, Crowd",
      pc(2, (650, 1500), (25, 75), (1000, 4500), 1, [("bursts", 2, 4, "R"), ("burst_spacing", 9, 24, "R"), ("mode_set", 1, 1, "C"), ("mode_damp", .4, .8, "R"), ("noise", .35, .7, "R"), ("noise_decay", 10, 45, "B"), ("resonance", .3, .65, "R")]), roles=[CLAP, CLAPG]),
    G("Layered Clap", (1, .5, .3, .6, .2), "Thunderclap, Whipcrack, Backhand, Firecracker, Cap Gun, Paper Bag, Plank, Ruler",
      pc(2, (180, 320), (120, 300), (3000, 13000), 0, [("bursts", 2, 4, "R"), ("burst_spacing", 6, 14, "R"), ("noise", .7, 1, "R"), ("noise_decay", 150, 350, "B"), ("drive", .1, .4, "R")]), roles=[CLAP, CLAPG, SNARE]),
    G("Finger Snaps", (.3, .8, .8, .2, .9), "Finger Snap, Thumb, Knuckle Snap, Castanet, Clave, Woodblock, Rimshot, Sidestick",
      pc(2, (900, 2400), (20, 70), (2500, 12000), 0, [("mode_set", 1, 1, "C"), ("mode_damp", .5, .9, "B"), ("noise", .2, .6, "R"), ("noise_decay", 8, 40, "B")]), roles=[RIM, CLAP]),
    G("Metal Rim", (.5, .8, .2, .9, .4), "Rivet, Bolt, Spoke, Hubcap, Spanner, Crowbar, Bracket, Hinge",
      pc(4, (900, 2600), (15, 70), (3000, 13000), 1, [("fm_ratio", 1.4, 5.3, "R"), ("fm_index", 1, 5, "B"), ("resonance", .1, .4, "R")]), roles=[RIM, CONGA]),
    G("Wood Blocks", (.3, .9, .7, .2, 1), "Log Drum, Temple Block, Slit Drum, Claves, Guiro, Marimbula, Balafon, Txalaparta",
      pc(2, (300, 1100), (60, 220), (2000, 9000), 0, [("mode_set", 1, 1, "C"), ("mode_damp", .3, .8, "B"), ("tune", 1, 1, "C")]), roles=[CONGA, RIM, TOM]),
    G("Disco Toms", (.8, .7, .4, .7, .4), "Syndrum, Zap Tom, Disco Tom, Space Tom, Laser Tom, Roto Tom, Sweep Tom, Robot Tom",
      pc(3, (110, 320), (150, 450), (2000, 9000), 0, [("pitch_amount", 2.5, 6, "R"), ("pitch_decay", 60, 220, "B"), ("tune", 1, 1, "C"), ("noise", 0, .15, "R")]), roles=[TOM]),
    G("Frame Drums", (.3, .8, .7, .1, 1), "Bodhran, Riq, Darbuka, Doumbek, Daf, Bendir, Tar Drum, Kanjira",
      pc(2, (110, 340), (120, 420), (1500, 7000), 0, [("mode_set", 0, 0, "C"), ("mode_damp", .2, .6, "B"), ("noise", .1, .3, "R"), ("noise_decay", 10, 50, "B"), ("tune", 1, 1, "C")]), roles=[CONGA, TOM]),
    G("Bells and Cowbells", (.4, .8, .7, .6, .6), "Cowbell, Agogo, Bell Block, Triangle, Vibraslap, Flexatone, Cencerro, Gankogui",
      pc(1, (500, 1500), (60, 350), (2000, 11000), 1, [("metal_scale", .5, 1.1, "R"), ("resonance", .2, .5, "R"), ("tune", 1, 1, "C")]), roles=[CONGA, RIM, TAMB]),
    G("Broad Snare", (1, .5, .4, .4, .3), "Snare Wash, Gated Snare, Plate Snare, Arena Snare, Power Snare, Rock Snare, Tin Snare, Ballad Snare",
      pc(3, (120, 190), (140, 330), (1500, 7000), 0, [("pitch_amount", 2, 4.5, "R"), ("pitch_decay", 15, 60, "B"), ("noise", .45, .8, "R"), ("noise_decay", 200, 480, "B"), ("drive", .35, .8, "R")]), roles=[SNARE]),
    G("Seed Shakers", (.4, .9, .8, .3, .9), "Egg, Cabasa, Caxixi, Shekere, Ganza, Chocalho, Rainstick, Afuche",
      pc(0, (4500, 8500), (15, 60), (1800, 5500), 1, [("noise", 1, 1, "C"), ("noise_decay", 15, 60, "B"), ("resonance", .55, .88, "R"), ("bursts", 2, 5, "R"), ("burst_spacing", 14, 34, "B")]), roles=[SHAKER, TAMB]),
    G("Trash Cymbals", (.8, .6, .2, .8, .3), "Stack, Trash Cymbal, Sizzle Cymbal, Swish, Pang, Gong Crash, Dark Crash, Lid",
      pc(4, (420, 1300), (450, 1600), (2500, 12000), 1, [("fm_ratio", 1.4, 3.6, "R"), ("fm_index", 4, 8, "R"), ("noise", .2, .5, "R"), ("noise_decay", 400, 1500, "B"), ("resonance", .1, .4, "R")]), roles=[CRASH, RIDE]),
    G("Ping Ride", (.6, 1, .6, .5, .6), "Ping, Stick Ride, Cup, Bow Ride, Jazz Ride, Dry Ride, Flat Ride, Tip",
      pc(1, (3500, 7000), (250, 700), (4000, 9500), 2, [("metal_scale", .9, 1.2, "R"), ("noise", .05, .25, "R"), ("noise_decay", 100, 400, "B"), ("resonance", .2, .5, "R")]), roles=[RIDE]),
    G("Steam", (.6, .8, .4, .8, .7), "Steam, Exhaust, Airlock, Pressure Valve, Hydraulic, Vent, Aerosol, Bellows",
      pc(0, (1500, 6000), (90, 420), (900, 5000), 1, [("noise", 1, 1, "C"), ("noise_decay", 90, 420, "B"), ("resonance", .3, .65, "R"), ("bursts", 2, 6, "R"), ("burst_spacing", 22, 40, "R")]), roles=[NOISE]),
]
for _g in MORE["perc"]:
    _g["mods"] = []

# ================================================================= the piano
MORE["piano"] = [
    G("Italo House", (.6, .5, 1, .3, .4), "Italo Piano, Riviera Piano, Club Piano, Terrace Piano, Festival Piano, Sunrise Piano, Balearic Piano, Anthem Piano",
      pn(L(0, 1), (1.6, 3.2), strike=(-.6, -.1), unison=(.3, 1.4), cond=(.1, .5), extra=[("sympathetic", 0, .4, "R"), ("mechanics", 0, .2, "R")]), [src(.6, VEL, PN_HARD, .1, .3)]),
    G("Pirate Radio", (.6, .3, .5, .7, .2), "Rave Piano, Warehouse Piano, Breakbeat Piano, Hardcore Piano, Pirate Piano, White Label, Dubplate Piano, Acetate",
      pn(L(1, 2), (1.8, 3.6), strike=(-.5, 0), unison=(2, 4.2), cond=(.6, 1.4), extra=[("width", 0, .5, "R")]), [src(.5, VEL, PN_HARD, .1, .25)]),
    G("Close Microphones", (.3, .6, .7, .05, 1), "Close Mic, Pedal Creak, Bench, Key Bed, Action, Hammer Rail, Whippen, Escapement Keys",
      pn(L(2, 3), (.3, .9), strike=(0, .5), extra=[("mechanics", .6, 1, "R"), ("damper_noise", .5, 1, "R"), ("width", .7, 1, "R")]), [src(.5, VEL, PN_HARD, .05, .2)]),
    G("Open Lid", (.7, .5, .9, .05, .8), "Open Lid, Sustain Pedal, Resonance Keys, Halo Keys, Wash Keys, Ring Keys, Aftersound, Afterimage",
      pn(L(0, 1), (.6, 1.6), extra=[("sympathetic", 1.4, 2, "R"), ("phantom", 1, 2.2, "R"), ("width", .7, 1, "R")]), [src(.6, VEL, PN_HARD, .1, .25)]),
    G("Swaying Keys", (.3, .8, .6, .2, .9), "Tremolo Keys, Rotary, Stereo Keys, Panned Keys, Swirl Keys, Vibrato Keys, Wobble Keys, Shimmer Keys",
      pn(L(1, 2, 3), (.5, 1.5)), [lfo(1, PN_PAN, .3, .7, sync=QUARTER), lfo(.8, PN_LVL, .1, .3, sync=QUARTER), lfo(.3, PN_PITCH, .02, .04, rate=(3, 6))]),
    G("Prepared Strings", (.2, .8, .3, .4, .8), "Prepared, Bolt and Screw, Rubber Wedge, Paper Strips, Coin on String, Plectrum Keys, Harp Keys, Dulcimer Keys",
      pn(L(0, 2), (1.6, 4), strike=(.5, 1), inharm=(1.3, 2.2), imped=(1.4, 2.6), extra=[("sympathetic", 0, .8, "R")]), [src(.6, VEL, PN_HARD, .1, .3)]),
    G("Dark Grand", CINE, "Nocturne, Elegy, Lament, Threnody, Dirge, Reverie Keys, Berceuse, Arabesque",
      pn(L(0), (.35, 1), strike=(.1, .5), imped=(.4, .8), extra=[("sympathetic", 1, 1.8, "R"), ("width", .8, 1, "R")]), [src(.6, VEL, PN_HARD, .1, .25)]),
    G("Clipped Keys", (.7, .8, .3, .5, .4), "Staccato Keys, Short Keys, Marcato Keys, Secco, Spiccato Keys, Clipped Keys, Choked Keys, Muted Grand",
      pn(L(0, 1, 2), (1, 2.4), imped=(1.9, 3), extra=[("sympathetic", 0, .3, "R"), ("damper_noise", .1, .5, "R")]), [src(.7, VEL, PN_HARD, .15, .3)]),
]

# the electric pianos (26.12.2026; EPiano.h, from Skybreak): in the piano's place, picked where the composer wants one
def ep(instrument, bark, bell=(.2, .7), ring=(.8, 1.8), tremolo=(0, .4), rate=(2.5, 6), tone=(.3, .8), drive=(0, .3)):
    return [("instrument", instrument, None, "R"), ("tone", tone[0], tone[1], "A"), ("bark", bark[0], bark[1], "B"),
            ("bell", bell[0], bell[1], "R"), ("ring", ring[0], ring[1], "R"), ("tremolo", tremolo[0], tremolo[1], "R"),
            ("trem_rate", rate[0], rate[1], "R"), ("drive", drive[0], drive[1], "R")]
RHODES, WURLITZER, ELECTRIC = 4, 5, [1]
MORE["piano"] += [
    G("Stage Rhodes", (.4, .9, .6, .2, 1), "Suitcase, Sparkletop, Seventy-Three, Eighty-Eight, Tine Piano, Tonebar, Harp Cover, Silver Top",
      ep(L(RHODES), (.25, .7), tremolo=(.1, .45)), roles=ELECTRIC),
    G("Reed Piano", (.3, .8, .6, .3, .7), "Reed, Two-Hundred, Classroom, Butterscotch, Beige Case, Flip-Top, Student Model, Reed Bar",
      ep(L(WURLITZER), (.3, .8), tremolo=(0, .4), rate=(4.5, 6.5), drive=(.1, .4)), roles=ELECTRIC),
    G("Ring Road Keys", (.2, .7, .4, .3, 1), "Underpass, Ring Road, Taillight, Dashboard, Toll Booth, Overpass, Slip Road, Lay-By",
      ep(L(RHODES, WURLITZER), (.1, .5), bell=(0, .3), ring=(1.2, 2.4), tremolo=(.3, .7), rate=(.4, 1.6), tone=(.05, .4)), roles=ELECTRIC),
    G("Bell Tines", (.6, .8, .8, .1, .8), "Wind Chime, Snow Globe, Icicle, Chandelier, Prism Keys, Dew Drop, Glass Bead, Spun Sugar",
      ep(L(RHODES), (0, .3), bell=(.75, 1), ring=(1.2, 2.6), tone=(.5, 1), drive=(0, .1)), roles=ELECTRIC),
    G("Barking Tines", (.3, .7, .4, .7, .5), "Terrier, Foxhound, Beagle, Mastiff, Lurcher, Collie, Whippet, Kelpie",
      ep(L(RHODES, WURLITZER), (.7, 1), ring=(.6, 1.4), tone=(.4, .9), drive=(.3, .8)), roles=ELECTRIC),
    G("Slow Suitcase", (.4, .8, .7, .1, 1), "Ferry, Gondola, Hammock, Porch Swing, Rocking Chair, Lullaby Boat, Carousel, Rowboat",
      ep(L(RHODES), (.15, .5), ring=(1.4, 2.8), tremolo=(.6, 1), rate=(.3, 1.4)), roles=ELECTRIC),
    G("Dub Reed", (.1, .6, .2, .5, 1), "Versioned, Rubadub, Riddim, Echo Chamber, Sound System, Steppa, Dub Siren, Selector",
      ep(L(WURLITZER, RHODES), (.3, .8), bell=(0, .4), ring=(.3, .7), tremolo=(0, .2), tone=(.15, .6), drive=(.2, .6)), roles=ELECTRIC),
    G("Contrail Keys", (.6, 1, .7, .1, .9), "Contrail, Vapour, Horizon Keys, Skyline, Jetstream, Cirrus Keys, Meridian, Afterburn",
      ep(L(RHODES), (.05, .4), bell=(.4, .8), ring=(2, 3), tremolo=(.2, .6), rate=(1, 3), tone=(.35, .85), drive=(0, .15)), roles=ELECTRIC),
]

# ================================================================= the strings
MORE["strings"] = [
    G("Disco Section", (.6, .4, 1, .2, .4), "Disco Bow, Philly Strings, Falling Strings, Ballroom Strings, Mirrorball, Roller Rink, Sequin Bow, Platform",
      st((5, 6), (.9, 1.4), (1, 1.5), (-.1, .4), (1.1, 1.6), (12, 60), (80, 220)), [src(.6, VEL, ST_SPEED, .1, .25)]),
    G("Short Bow", (.9, .7, .3, .3, .3), "Spiccato, Sautille, Ricochet Bow, Jete, Martele, Detache, Marcato Bow, Staccato Bow",
      st((4, 6), (.2, .7), (1.2, 2), (-.1, .4), (1.1, 1.7), (5, 18), (35, 110)), [src(.8, VEL, ST_PRESS, .15, .3)]),
    G("Slow Chorale", (.5, .5, .9, .05, 1), "Chorale Strings, Vesper Strings, Candle Strings, Snowfall, First Light, Long Shadow, Afterglow Strings, Dusk Strings",
      st((5, 6), (.4, .9), (.5, 1), (-.7, -.1), (.6, .9), (450, 800), (700, 1500)), [lfo(.8, ST_PRESS, .1, .25, sync=BARS2, shape=SMOOTH)]),
    G("Northern Section", (.3, .8, .5, .1, .9), "Fjord Strings, Tundra Strings, Glacier Strings, Birch Strings, Lichen Strings, Moor Strings, Heath Strings, Frost Strings",
      st((2, 4), (0, .3), (.45, .95), (-.4, .5), (.7, 1.1), (120, 400), (300, 900)), [lfo(.7, ST_POS, .15, .35, rate=(.05, .2), shape=SMOOTH), src(.5, RND, ST_PAN, .2, .4)]),
    G("Driving Low Bows", (.9, .6, .2, .4, .3), "Engine Bow, Piston Bow, Locomotive, Gear Train, Flywheel, Conveyor, Treadmill, Stampede",
      st((5, 6), (.3, .8), (1.4, 2.4), (0, .5), (1, 1.5), (8, 35), (60, 180)), [src(.8, ENERGY, ST_PRESS, .15, .35), src(.5, VEL, ST_SPEED, .1, .3)]),
    G("Harmonics", (.7, .7, .7, .05, .8), "Flageolet, Overtone Bow, Natural Harmonic, Artificial Harmonic, Whistle Tone, Glass Bow, Air Bow, Thin Bow",
      st((3, 6), (.1, .6), (.3, .55), (.6, 1), (1.4, 2.4), (80, 300), (200, 700)), [lfo(.6, ST_SPEED, .1, .3, rate=(.1, .4), shape=SMOOTH)]),
    G("Pulsing Bow", (.8, .9, .4, .3, .4), "Pulse Bow, Eighth Bow, Rocking Bow, Swaying Bow, Tidal Bow, Breathing Bow, Beating Bow, Throbbing Bow",
      st((5, 6), (.4, 1), (.9, 1.5), (-.2, .3), (.9, 1.3), (20, 90), (100, 300)), [lfo(1, ST_LVL, .3, .6, sync=EIGHTH, shape=SAWDN), lfo(.7, ST_PRESS, .15, .35, sync=EIGHTH, shape=SAWDN)]),
    G("Slow Bend", (.3, .5, .6, .3, .8), "Lean, Tilt, List, Slant, Camber, Veer, Drape, Sag",
      st((4, 6), (.6, 1.2), (.7, 1.2), (-.4, .2), (.7, 1.1), (150, 450), (300, 900)), [menv(1, ST_PITCH, -.3, -.15, decay=(200, 700)), lfo(.5, ST_VIB, .1, .3, rate=(.1, .3))]),
]

# ================================================================= the choir
MORE["choir"] = [
    G("Children at Dusk", (.8, .4, 1, .05, .6), "Carol, Nursery, Cradle, Playground, School Choir, Chorister, Lantern Walk, Bedtime",
      cr((4, 6), (0, .4), (0, .4), (.3, .55), (.05, .3), (120, 400), (300, 900)), [lfo(.5, CH_VOWEL, .05, .15, rate=(.05, .2), shape=SMOOTH)]),
    G("Shouted Accents", (.9, .7, .3, .5, .2), "Shout Choir, Hey Choir, Staccato Voice, Chopped Voice, Accent Voice, Call Choir, Hit Voice, War Cry",
      cr((5, 6), (0, .4), (0, .5), (.1, .3), (.55, .95), (5, 30), (70, 200)), [src(.7, VEL, CH_TENSION, .15, .3)]),
    G("Pulsing Voices", (.9, .9, .4, .3, .4), "Throb Choir, Eighth Choir, Rocking Choir, Tidal Choir, Beating Choir, Swaying Choir, Lapping Choir, Rowing Choir",
      cr((5, 6), (0, .5), (.4, 1), (.15, .35), (.3, .6), (30, 150), (200, 600)), [lfo(1, CH_LVL, .3, .65, sync=EIGHTH, shape=SAWDN), lfo(.5, CH_VOWEL, .1, .3, sync=BARS4, shape=TRI)]),
    G("Breathing Choir", (.4, .7, .7, .1, 1), "Respiration, Lungful, Slow Breath, Deep Breath, Second Wind, Bated Breath, Catch Breath, Long Breath",
      cr((4, 6), (.1, .6), (.4, .9), (.3, .6), (.1, .35), (300, 800), (600, 1500)), [lfo(1, CH_BREATH, .3, .6, sync=BARS2), lfo(.6, CH_LVL, .1, .25, sync=BARS2)]),
    G("Opening Vowel", (.7, .8, .6, .3, .5), "Wow, Yawn, Bloom Voice, Unfold Voice, Dawn Voice, Rise Voice, Awakening, Blossom Voice",
      cr((4, 6), (.6, 1), (.4, 1), (.15, .35), (.3, .6), (60, 250), (300, 800)), [menv(1, CH_VOWEL, -.8, -.45, decay=(400, 1800), attack=(100, 600), sustain=.6)]),
    G("Two Singers", (.5, .5, 1, .1, .7), "Duet, Sisters, Twins, Canon Voice, Harmony Pair, Echo Pair, Thirds, Call and Answer",
      cr((2, 2), (0, .6), (.9, 1.5), (.2, .4), (.2, .5), (80, 300), (200, 700)), [src(.6, VEL, CH_TENSION, .1, .25), lfo(.4, CH_VOWEL, .05, .2, rate=(.1, .4), shape=SMOOTH)]),
    G("Mountain Monks", (.1, .6, .3, .4, 1), "Lama Choir, Monastery Choir, Rinpoche, Gompa, Sutra, Vajra, Stupa Choir, Bodhi",
      cr((4, 6), (.3, .8), (0, .2), (.05, .2), (.6, 1), (300, 900), (800, 2000)), [lfo(.9, CH_FORMANT, .2, .5, rate=(.04, .15), shape=SMOOTH), lfo(.6, CH_VOWEL, .1, .3, sync=BARS4)]),
    G("Rising Energy Choir", UP, "Ascent Choir, Crest Choir, Summit Choir, Surge Choir, Triumph Choir, Zenith Choir, Dawn Choir, Victory Choir",
      cr((6, 6), (0, .35), (.8, 1.3), (.15, .3), (.3, .6), (150, 500), (400, 1000)), [src(1, ENERGY, CH_TENSION, .2, .4), src(.7, ENERGY, CH_VOWEL, -.3, -.1), src(.5, WHEEL, CH_VIB, .3, .5)]),
]

# ================================================================= the brass
MORE["brass"] = [
    G("Short Low Marcato", (.9, .5, .2, .3, .2), "Marcato, Sforzando, Staccatissimo, Accent, Tenuto Brass, Martial, Drill, March",
      bs((3, 4), (1.2, 1.9), (.5, .85), (5, 20), (70, 180), (0, 2)), [src(.8, VEL, BR_BLARE, .1, .3)]),
    G("Pulsing Brass", (.8, .8, .4, .3, .3), "Pulse Brass, Eighth Brass, Beating Brass, Throb Brass, Rowing Brass, Engine Brass, Oar, Galley",
      bs((3, 4), (.9, 1.5), (.3, .65), (15, 60), (120, 350), (0, 4)), [lfo(1, BR_LVL, .3, .6, sync=EIGHTH, shape=SAWDN), lfo(.6, BR_BREATH, .1, .25, sync=EIGHTH, shape=SAWDN)]),
    G("Faraway Fanfare", (.6, .5, .8, .05, .7), "Across the Valley, Over the Hill, Beyond the Bay, Far Shore, Distant Tower, Old Harbour, Evening Call, Lighthouse Horn",
      bs((1, 3), (.7, 1.1), (.1, .3), (50, 160), (400, 1100), (3, 9)), [lfo(.6, BR_BREATH, .05, .15, rate=(.1, .4), shape=SMOOTH), src(.4, RND, BR_PAN, .2, .5)]),
    G("Opening Blare", (.8, .6, .2, .5, .3), "Flare Brass, Bloom Horn, Unfurl, Dawn Horn, Banner, Standard, Pennant, Ensign",
      bs((3, 4), (.9, 1.5), (.05, .3), (30, 120), (250, 700), (1, 5)), [menv(1, BR_BLARE, .4, .8, decay=(1200, 4000), attack=(400, 1800), sustain=.7), src(.5, ENERGY, BR_BREATH, .1, .2)]),
]

# ================================================================= the effects
MORE["sfx"] = [
    G("Airy Risers", (.8, .7, .8, .1, .7), "Thermal, Updraught, Hot Air, Balloon, Kite FX, Soaring FX, Skylark, Feather FX",
      fx((.5, .9), (.1, .35), (.1, .6), (1000, 2500), (.2, .7), (1500, 4000), (.7, 1), (-32, -20), [("preset_riser", 1, 64, 0)])),
    G("Metallic Impacts", (.6, .7, .1, .9, .4), "Girder FX, Anvil FX, Ship Hull, Bulkhead, Boiler Plate, Freight Car, Container, Trapdoor",
      fx((.3, .7), (.5, .9), (.2, .8), (1200, 3500), (0, .3), (800, 2500), (.6, 1), (-16, -8), [("preset_impact", 65, 128, 0)])),
    G("Quick Passes", (.7, .9, .3, .7, .4), "Fly-Past, Drive-By, Bypass, Slip Road, Overtake, Swerve, Dodge, Darting",
      fx((.6, 1), (.3, .7), (.3, 1), (400, 1200), (0, .4), (400, 1200), (.7, 1), (-34, -24), [("preset_sweep", 1, 96, 0), ("preset_downlifter", 1, 64, 0)])),
    G("Long Tides", (.4, .8, .7, .1, 1), "High Water FX, Low Water FX, Moonrise, Tideline, Estuary FX, Salt Marsh, Mudflat, Sandbar",
      fx((.3, .7), (.1, .45), (.1, .6), (1500, 4000), (.1, .6), (3000, 6000), (.7, 1), (-32, -22), [("preset_sweep", 97, 256, 0), ("preset_atmosphere", 1, 512, 0)])),
    G("Choir Reverses", (.9, .4, .9, .1, .5), "Backward Voice, Returning Voice, Ghost Choir FX, Seance, Medium, Oracle FX, Echo Chamber FX, Whispered Reverse",
      fx((.1, .4), (.4, .8), (.2, .8), (800, 2000), (.4, 1), (1500, 5000), (.6, 1), (-32, -22), [("preset_reverse_swell", 1, 256, 0), ("preset_formant_shot", 1, 96, 0)])),
    G("Broken Circuits", (.2, .7, 0, 1, .4), "Short Circuit, Brownout, Blown Fuse, Bad Contact, Loose Wire, Dead Pixel, Bit Rot, Bus Error",
      fx((0, .4), (.5, .95), (.4, 1), (200, 800), (0, .6), (200, 800), (.3, .8), (-34, -24), [("preset_zap", 1, 96, 0), ("preset_squelch", 1, 128, 0), ("preset_bubble", 1, 64, 0)])),
    G("Night Air", (.3, .6, .8, .1, 1), "Night Air, Cicadas FX, Moonlit, Midnight FX, Small Hours, Before Dawn, Open Window, Rooftop",
      fx((.2, .5), (.1, .4), (.05, .45), (1500, 4000), (0, .5), (3000, 6000), (.8, 1), (-36, -26), [("preset_atmosphere", 1, 512, 0)])),
    G("Full Launch", UP, "Countdown, Ignition FX, Main Stage FX, Afterburner FX, Booster, Escape Velocity, Stage Separation, Orbit Insertion",
      fx((.6, 1), (.3, .6), (.5, 1), (1200, 3000), (0, .4), (1200, 3500), (.8, 1), (-16, -8), [("preset_riser", 1, 256, 0), ("preset_impact", 1, 128, 0), ("preset_reverse_crash", 1, 128, 0)])),
]

# ================================================================= the granular cloud
MORE["cloud"] = [
    G("Stutter Grains", (.4, .9, .3, .6, .6), "Stammer, Hiccup, Skip, Jitter, Judder, Falter, Hesitation, Glitch Cloud", cl((25, 60), (60, 160), (.1, .4), (.05, .3))),
    G("Slow Snow", DREAM, "Snow Cloud, Flurry Cloud, Powder Snow, Sleet Cloud, Snowdrift, Blizzard, Whiteout, Thaw", cl((2, 8), (250, 700), (.4, .8), (2, 4.5))),
    G("Harbour Fog", DEEP, "Sea Fret, Sea Smoke, Harbour Fog, Foghorn Cloud, Morning Fog, River Mist, Low Cloud, Ground Fog", cl((20, 45), (500, 1000), (0, .25), (2, 4.5))),
    G("Octave Rain", (.7, .6, .9, .1, .6), "Rain Cloud, Cloudburst, Spring Rain, Summer Rain, Sunshower, April Shower, Mist Rain, Rainbow", cl((15, 45), (60, 180), (.7, 1), (2, 4.5))),
    G("Tape Smear", (.2, .8, .6, .2, .9), "Smear, Blur, Smudge, Stain, Bleed, Wash Cloud, Watercolour, Sfumato", cl((12, 30), (400, 900), (.05, .3), (.5, 1.8))),
    G("Distant Bells", (.6, .6, 1, .05, .7), "Far Bells, Chime Cloud, Belfry Cloud, Tinkle Cloud, Sleigh Cloud, Temple Cloud, Harbour Bell, Buoy Bell", cl((3, 12), (120, 400), (.6, 1), (2.5, 4.5))),
    G("Granular Swarm", (.3, .8, .2, .8, .6), "Locusts, Gnats, Midges, Starling Cloud, Bees Cloud, Fireflies Cloud, Krill, Plankton", cl((40, 60), (20, 70), (.3, .8), (.3, 2))),
    G("Breathing Cloud", ALL, "Inhalation, Exhalation, Suspiration, Sighing Cloud, Heave Cloud, Lull Cloud, Repose, Stillness", cl((6, 18), (250, 600), (.1, .5), (1, 3))),
]
