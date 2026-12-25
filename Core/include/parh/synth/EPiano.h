/**
 * @file EPiano.h
 * @brief The electric piano (PLAN 5.4; Dok. 2, 5): the Rhodes and the Wurlitzer as a few modes and a nonlinear
 *        pickup.
 *
 * **The Rhodes**: a steel tine struck by a neoprene hammer, tuned by its tonebar; an electromagnetic pickup in front of
 * the tine. The tine's motion is a few damped modes -- the fundamental with its long ring (eight seconds low, one high),
 * a weak octave and twelfth, and the **bell**: the tine's own high mode (about seven times the note) that rings for
 * 30 to 80 ms and gives the attack its metal. The pickup turns the motion into a voltage nonlinearly (Dok. 2, 5: "Zunge
 * und Tonabnehmer verhalten sich nichtlinear"; Novak et al.: a Hammerstein structure -- a static nonlinearity, then a
 * derivative): the flux through the coil is a function of the tine's displacement, f(x) = x + k x^2 with k the pickup's
 * offset (epiano.bark), and the voltage is its time derivative. The quadratic term's second harmonic grows with the
 * amplitude (Dok. 2: k A / 2), so a hard stroke **barks** and a soft one is round.
 *
 * **The Wurlitzer**: a steel reed struck from below, an electrostatic pickup: the reed is one plate of a capacitor,
 * the signal x / (1 - c x) -- asymmetric, reedier, the bark from both even and odd harmonics; the reed's second mode at
 * 6.27 times the note (a cantilever's), a shorter ring.
 *
 * The hammer's thump (a few milliseconds of low-passed noise), the damper when a key is let go (a fast decay and its
 * felt's noise), a preamp's soft drive, the tone (a low pass), and the **tremolo**: the Suitcase's stereo vibrato (the
 * sound panned by a sine) or the Wurlitzer's mono tremolo. Sixteen notes; every note counts its own samples.
 * @note Shared by the generators; its home is in Skybreak: change it there, then run Tools/family/sync_shared.py.
 * @author Rene Weller
 */
#pragma once
#include "parh/Dsp.h"
#include <cstdint>

namespace parh
{

/** @brief The electric piano (see the file comment). */
class EPiano
{
public:
    static constexpr int Voices = 16;   ///< notes at once
    static constexpr int Modes = 4;     ///< modes a note

    /**
     * @brief Sets the rate and silences.
     * @param[in] sr  the sample rate
     */
    void prepare( double sr );
    /**
     * @brief Reads the electric piano module's values (epiano::).
     * @param[in] v  the values
     */
    void update( const float *v );
    /**
     * @brief Strikes a key.
     * @param[in] hz        its frequency
     * @param[in] velocity  0..1
     * @param[in] length    samples until it is let go
     * @param[in] seed      the hammer's noise
     * @param[in] key       what noteOff() finds it by, -1 nothing
     */
    void noteOn( double hz, float velocity, int64_t length, uint64_t seed, int key = -1 );
    /**
     * @brief Lets a key go before its length is over (Parhelion's keys, whose end the player knows).
     * @param[in] key  the key noteOn() was given
     */
    void noteOff( int key );
    /**
     * @brief Whether anything sounds.
     * @return true while a key rings
     */
    bool active() const;
    /**
     * @brief Adds the next @p n samples.
     * @param[in,out] L  left
     * @param[in,out] R  right
     * @param[in]     n  samples
     */
    void render( float *L, float *R, int n );

private:
    /** @brief One key. */
    struct Voice
    {
        bool     m_on = false;          ///< held
        bool     m_sounding = false;    ///< audible
        double   m_zr[Modes] = {};      ///< the modes' states, real
        double   m_zi[Modes] = {};      ///< ... imaginary (the displacement)
        double   m_cr[Modes] = {};      ///< their rotators, real
        double   m_ci[Modes] = {};      ///< ... imaginary
        double   m_relCr[Modes] = {};   ///< the rotators after the damper, real
        double   m_relCi[Modes] = {};   ///< ... imaginary
        double   m_hz = 220.0;          ///< the note
        double   m_prev = 0.0;          ///< the pickup's last flux (the derivative)
        double   m_norm = 1.0;          ///< the derivative's gain (1 / the note's angular step)
        double   m_level = 0.0;         ///< how loud it still is (for its end)
        int64_t  m_left = 0;            ///< samples until the key is let go
        int      m_key = -1;            ///< what noteOff() finds it by
        int      m_thump = 0;           ///< samples of hammer noise left
        float    m_thumpLp = 0.0f;      ///< the noise's low pass
        Rng      m_rng;                 ///< its noise
        uint64_t m_age = 0;             ///< when it began
    };
    double   m_sr = 48000.0;      ///< the rate
    Voice    m_v[Voices];         ///< the keys
    uint64_t m_clock = 0;         ///< counts the notes
    double   m_tremPhase = 0.0;   ///< the tremolo's phase, cycles
    float    m_lpL = 0.0f;        ///< the tone's state, left
    float    m_lpR = 0.0f;        ///< ... right
    // Settings.
    int   m_model = 0;          ///< EPianoModelE
    float m_bark = 0.5f;        ///< the pickup's asymmetry
    float m_bell = 0.5f;        ///< the bell mode's level
    float m_decay = 1.0f;       ///< factor on the modes' rings
    float m_tremDepth = 0.3f;   ///< the tremolo's depth
    float m_tremRate = 4.5f;    ///< its rate, Hz
    float m_tone = 0.7f;        ///< 0 dark .. 1 bright
    float m_drive = 0.2f;       ///< the preamp
};

}   // namespace parh
