/**
 * @file Harmony.h
 * @brief The harmony of a track (PLAN 6.5, Dok. 4): the key, the progression per section, the chord of every bar, the
 *        voicings.
 *
 * **Key.** Minor by the profile's chance (Knees et al.: 84.8 %), its mode by the profile's weights; the tonic weighted
 * towards D .. A, where the bass and the kick share a window (Dok. 4: A and F minor the workhorses).
 *
 * **Chords.** Triads stacked in thirds on the degrees of a seven-note scale: natural minor's for Aeolian, harmonic minor
 * and the pentatonic (the "VII" of trance is the flat seventh, G in A minor), the mode's own for Dorian, Phrygian and
 * Ionian; harmonic minor lends its major V to the Tension progression in a breakdown (Dok. 4: "V7 aus harmonisch Moll").
 *
 * **Harmonic rhythm** (25.12.2026, measured on 153 whole trance pieces). A progression of the profile per track (the
 * Anthem's i-VI-III-VII, the circling i-VII-VI-VII, the melancholic i-iv-VI-VII, the minor dominant's i-VI-VII-v), laid
 * over units of barsPerChord bars -- twice as many by the profile's chance (m_slow) -- in one of seven shapes
 * (LoopShapeE): the real pieces change the root in one bar of three, and of the four-bar groups with four different
 * chords there are 7 in 100, of those with two 17. The tonic opens (openingEnd): in the first eighth of a piece the root
 * changes in one bar of ten, from the third on in four, so the loop comes with the first break. In breakdowns a chord
 * lasts barsPerChordBreak; the last two bars before a drop hold VII and the drop resolves to i on its first beat (Dok. 4:
 * "Halten der bVII ueber die letzten zwei Takte"). Acid: one chord for 16 bars, a fourth or a fifth away every 16 (Dok.
 * 4). Cinematic: after the second breakdown a minor third up (the "Epic" key change), by the profile's chance.
 * @author Rene Weller
 */
#pragma once
#include "parh/Dsp.h"
#include "parh/Params.h"
#include "parh/compose/Planner.h"
#include "parh/compose/Style.h"
#include <array>
#include <vector>

namespace parh
{

/** @brief A chord: its three tones in semitones above the key's root (root, third, fifth; they may pass 12). */
struct Chord
{
    int m_degree = 0;      ///< scale degree of the root (0-based)
    int m_tones[3] = {};   ///< semitones above the key's root
    /**
     * @brief The root, semitones above the key's root.
     * @return the root in semitones above the key's root
     */
    int root() const { return m_tones[0]; }
};

/**
 * @brief A second half of its own for the loop (26.12.2026). Agres, Herremans, Bigo and Conklin (2017) had twenty listeners
 *        rate fourteen patterns of eight chords in uplifting trance: the liked ones repeat the first four chords as they are
 *        or answer them with other ones (ABCD-BCDB, ABCD-EFAB, ABCD-EFGH, all above 4.2 of 7); a second half with fewer
 *        chords than the first was liked least. Until now ours changed one chord of four (the turn).
 */
enum class AnswerE : int
{
    NONE = 0,   ///< the loop as it is, or its turn
    ROTATE,     ///< ABCD-BCDB: the loop's own chords, begun at the second
    RETURN,     ///< ABCD-EFAB: two new ones, then back into the loop
    OTHER       ///< ABCD-EFGH: four new ones
};

/** @brief The harmony of a whole track. */
struct Harmony
{
    int                m_key = 9;           ///< pitch class of the tonic
    int                m_scale = 0;         ///< compose.scale
    int                m_progression = 0;   ///< Progression
    std::vector<Chord> m_bars;              ///< the chord of every bar
    std::vector<int>   m_shift;   ///< the key change in semitones from each bar on (0, or 3 after the Cinematic change)
    int                m_changeBar = -1;   ///< where the key changes (-1: never)
    int                m_turnBar = -1;     ///< from where every second pass of the loop takes the turn (-1: never)
    int                m_answer = 0;       ///< the loop's second half from there on: 0 the turn (or none), else AnswerE
    int                m_shape = 0;        ///< LoopShapeE: how the loop's chords lie over its bars
    int                m_pass = 4;         ///< the bars of one pass of the loop
    int                m_unit = 1;         ///< the bars of one unit of it (a chord's, in the even shape)
    int  m_openBar = 0;     ///< from where the loop plays: before it the opening on the tonic (0: from the start)
    bool m_pedal = false;   ///< the opening's chords move over the bass that stays (else they stay as well)
    /**
     * @brief The absolute pitch class of the chord's tone @p i at @p bar.
     * @param[in] bar  the bar
     * @param[in] i    the chord tone's index
     * @return its pitch class
     */
    int pc( int bar, int i ) const;
    /**
     * @brief The pitch class the bass stands on at @p bar: the chord's root, the tonic in the opening (25.12.2026).
     * @param[in] bar  the bar
     * @return its pitch class
     */
    int bassPc( int bar ) const;
    /**
     * @brief Whether the bass stays on the tonic under the chords at @p bar.
     * @param[in] bar  the bar
     * @return true in an opening whose chords move
     */
    bool pedalAt( int bar ) const { return m_pedal && bar < m_openBar; }
};

/**
 * @brief Draws a key and a mode from the profile; @p key and @p scale are set (compose.auto).
 * @param[in]     prof   the profile
 * @param[in,out] r      the random stream
 * @param[out]    key    the key's root
 * @param[out]    scale  the mode
 */
void drawKey( const StyleProfile &prof, Rng &r, int &key, int &scale );
/**
 * @brief The chord on @p degree of @p scale (triads in thirds on the chord scale described above); a diminished one
 *        gives way to the major triad a third below (Dorian's vi to IV, Phrygian's v to III; 03.12.2026).
 * @param[in] scale      the mode
 * @param[in] degree     the degree
 * @param[in] majorFive  true for a major chord on the fifth
 * @return the chord
 * @author Rene Weller
 */
Chord chordOn( int scale, int degree, bool majorFive = false );
/**
 * @brief The harmony of @p plan in @p key and @p scale, from the stream @p seed.
 * @param[in] plan   the plan
 * @param[in] prof   the profile
 * @param[in] key    the key's root
 * @param[in] scale  the mode
 * @param[in] seed   the stream's seed
 * @return the harmony
 */
Harmony composeHarmony( const Plan &plan, const StyleProfile &prof, int key, int scale, uint64_t seed );
/**
 * @brief The pitch of pitch class @p pc at or above @p floor.
 * @param[in] pc     the pitch class
 * @param[in] floor  the lowest note
 * @return the MIDI note
 */
int atOrAbove( int pc, int floor );
/// C#3: the middle of the pad's chords (29.12.2026), which puts their mean on D#3. The chords went down an octave on 26.12.2026
/// and stayed as close as they were, twelve semitones from E2: a third whose lower tone lay between C3 and E3 in two thirds
/// of the time or more (in 191 trance arrangements 5 %, under C3 15 %), which only beats. They keep the place and are open
/// now, as the transcribed ones are (twenty semitones wide). (The first open ones stood around G3, a fifth over the place the
/// user asked for, the next, with E3 for the middle, on F#3, three semitones over the close ones; 30.12.2026.)
constexpr int PadCentre = 49;
constexpr int PadLowest = 40;         ///< E2: no voice of a chord lies under it
constexpr int OrchestraCentre = 62;   ///< D4: the middle of the strings' and the choir's chords
/**
 * @brief The pad's four voices over the chord of @p bar, in open position (29.12.2026): the root or the fifth at the bottom,
 *        the third no nearer to a voice under E3 than a sixth or a tenth, 15 to 24 semitones from the lowest voice to the
 *        highest, the smallest movement from @p prev.
 * @param[in] h       the harmony
 * @param[in] bar     the bar
 * @param[in] prev    the voices before
 * @param[in] first   true for the first chord
 * @param[in] under   the note that sounds under the chord (the bass's, the low root's), 0 for none: no third stands close over
 *                    it, and the pad leaves its pitch to it where it can
 * @param[in] centre  the middle of the chord's voices
 * @return the four voices, from the lowest up
 */
std::array<int, 4> voicePad( const Harmony &h, int bar, const std::array<int, 4> &prev, bool first, int under = 0,
                             int centre = PadCentre );

}   // namespace parh
