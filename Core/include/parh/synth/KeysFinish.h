/**
 * @file KeysFinish.h
 * @brief What stands behind a piano (27.12.2026): the recording's tone, a preamplifier, a tremolo, a low pass, and the pads'
 *        second body and motion.
 *
 * A model of a grand is one grand: sixty-four presets of its hammers, strings and felt lay so close together that hardly one
 * was heard from another. What makes the pianos of records differ is what comes after them. Four things and a layer:
 *
 * - **Tone** tilts the sound round 1.2 kHz by up to 12 dB; 0.5 leaves it.
 * - **Drive** is a preamplifier or a tape, a little uneven, so that even harmonics come too. Anti-aliased by its integral.
 * - **Tremolo** goes round between the sides, as the Suitcase's.
 * - **Cut** is a low pass of 12 dB an octave.
 * - **The second body** (PadLayer.h) sounds under the keys while they are held -- strings, a choir, a nebula: the piano over a
 *   pad every trance break and every felt piano of a film has -- in tune with them, equal temperament at A = 440 Hz, and its
 *   motion moves both.
 *
 * All of it off, the piano passes untouched. No allocation after prepare().
 * @author Rene Weller
 */
#pragma once

#include "parh/synth/Filters.h"
#include "parh/synth/PadLayer.h"

namespace parh
{

/** @brief The knobs of the second body behind a piano, in the order the modules have them ("cut", "body_..."). */
namespace keysbody
{
enum : int
{
    CUT,   ///< the low pass, Hz
    ATTACK,
    RELEASE,   ///< ms: the body's envelope, held while the key is
    TONE,      ///< PadToneNames, 0 off
    TONE_MIX,
    TONE_COLOUR,
    TONE_WALK,
    TONE_RATE,
    DUST,
    AIR,
    LOW,
    MOTION,   ///< PadMotionNames, 0 off
    MOTION_DEPTH,
    MOTION_RATE,
    MOTION_TINT,
    COUNT
};
}   // namespace keysbody

/** @brief What stands behind a piano. */
class KeysFinish
{
public:
    /**
     * @brief Prepares for a sample rate.
     * @param[in] sampleRate  the sample rate in Hz
     * @param[in] seed        the second body's random numbers
     */
    void prepare( double sampleRate, uint64_t seed );
    /** @brief Silence. */
    void reset();
    /**
     * @brief Takes the knobs.
     * @param[in] tone      0 dark .. 0.5 as it is .. 1 bright
     * @param[in] drive     0..1
     * @param[in] tremolo   0..1, its depth
     * @param[in] tremHz    its rate, Hz
     * @param[in] body      the knobs of keysbody
     * @param[in] level     the piano's level (a gain): the drive works before it, the body follows it
     * @param[in] lowCutHz  the piano's low cut, the body's too
     */
    void set( float tone, float drive, float tremolo, float tremHz, const float *body, float level, float lowCutHz );
    /**
     * @brief A key goes down.
     * @param[in] pitch     MIDI note
     * @param[in] velocity  0..1
     * @param[in] id        the note's own number, for noteOff()
     */
    void noteOn( int pitch, float velocity, int id );
    /**
     * @brief A key comes up.
     * @param[in] id  its number
     */
    void noteOff( int id );
    /** @brief Whether it changes anything. @return it does */
    bool active() const { return m_colour || m_bodyOn || m_body.active(); }
    /**
     * @brief Renders in place.
     * @param[in,out] L  the left side, the piano alone
     * @param[in,out] R  the right side
     * @param[in]     n  samples
     */
    void process( float *L, float *R, int n );

private:
    /** @brief A side of the stereo field. */
    struct Side
    {
        float  m_low = 0.0f;     ///< the tilt's low half
        double m_in = 0.0;       ///< the drive's last input
        float  m_dcIn = 0.0f;    ///< the DC blocker's last input
        float  m_dcOut = 0.0f;   ///< ... and output
        Svf    m_cut;            ///< the low pass
        Svf    m_bodyCut[2];     ///< the body's low cut, in line
    };
    /**
     * @brief The preamplifier.
     * @param[in,out] s  the channel's states
     * @param[in] x  the sample
     * @return the sample after it
     */
    float driven( Side &s, float x ) const;

    double   m_sr = 48000.0;                     ///< the sample rate
    bool     m_colour = false;                   ///< tone, drive, tremolo or cut away from neutral
    bool     m_bodyOn = false;                   ///< a second body or a motion
    bool     m_cutOn = false;                    ///< the low pass
    bool     m_driveOn = false;                  ///< the preamplifier
    float    m_tiltG = 0.1f;                     ///< the tilt's split
    float    m_highTo = 1.0f;                    ///< the high half's gain
    float    m_lowTo = 1.0f;                     ///< the low half's gain
    float    m_high = 1.0f;                      ///< ... smoothed
    float    m_lowGain = 1.0f;                   ///< the low half's gain, smoothed
    double   m_pre = 1.0;                        ///< the drive's gain in
    double   m_bias = 0.0;                       ///< its unevenness
    float    m_post = 1.0f;                      ///< its gain out
    float    m_dc = 0.999f;                      ///< the DC blocker's pole
    float    m_depthTo = 0.0f;                   ///< the tremolo's depth
    float    m_depth = 0.0f;                     ///< the tremolo's depth, smoothed
    double   m_phase = 0.0;                      ///< its phase, 0..1
    double   m_inc = 0.0;                        ///< its step
    float    m_smooth = 0.01f;                   ///< the smoothing's step
    Side     m_side[2];                          ///< left, right
    PadLayer m_body;                             ///< the second body
};

}   // namespace parh
