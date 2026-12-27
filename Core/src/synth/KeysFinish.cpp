/**
 * @file KeysFinish.cpp
 * @brief What stands behind a piano (see KeysFinish.h).
 * @author Rene Weller
 */
#include "parh/synth/KeysFinish.h"
#include <algorithm>
#include <cmath>

namespace parh
{

namespace
{
/** @brief The integral of tanh. @param[in] x  the input @return ln cosh x, also where cosh runs over */
double lnCosh( double x )
{
    const double a = std::fabs( x );
    return a + std::log1p( std::exp( -2.0 * a ) ) - 0.69314718055994531;
}
}   // namespace

void KeysFinish::prepare( double sampleRate, uint64_t seed )
{
    m_sr = sampleRate;
    m_tiltG = static_cast<float>( 1.0 - std::exp( -6.283185307179586 * 1200.0 / m_sr ) );
    m_dc = static_cast<float>( std::exp( -6.283185307179586 * 12.0 / m_sr ) );
    m_smooth = static_cast<float>( 1.0 - std::exp( -1.0 / ( 0.01 * m_sr ) ) );
    m_body.prepare( sampleRate, seed );
    reset();
}

void KeysFinish::reset()
{
    for ( Side &s : m_side )
    {
        s.m_low = s.m_dcIn = s.m_dcOut = 0.0f;
        s.m_in = 0.0;
        s.m_cut.reset();
        for ( Svf &f : s.m_bodyCut ) f.reset();
    }
    m_phase = 0.0;
    m_high = m_highTo;
    m_lowGain = m_lowTo;
    m_depth = m_depthTo;
    m_body.silence();
}

void KeysFinish::set( float tone, float drive, float tremolo, float tremHz, const float *body, float level,
                      float lowCutHz )
{
    const float fs = static_cast<float>( m_sr );
    const float tilt = 24.0f * ( std::clamp( tone, 0.0f, 1.0f ) - 0.5f );   // dB between the halves
    m_highTo = std::pow( 10.0f, tilt / 20.0f );
    m_lowTo = std::pow( 10.0f, -0.25f * tilt / 20.0f );
    m_depthTo = std::clamp( tremolo, 0.0f, 1.0f );
    m_inc = static_cast<double>( tremHz ) / m_sr;
    m_driveOn = drive > 0.004f;
    // (The drive works on the piano at its own level: a fader is not a gain knob.)
    const double pre = 1.0 + 34.0 * static_cast<double>( drive * drive );
    m_pre = pre / std::max( 1.0e-3, static_cast<double>( level ) );
    m_bias = 0.35 * static_cast<double>( drive );
    m_post = static_cast<float>( static_cast<double>( level ) / std::pow( pre, 0.72 ) );
    m_cutOn = body[keysbody::CUT] < 17000.0f;
    if ( m_cutOn )
        for ( Side &s : m_side ) s.m_cut.setQ( std::min( body[keysbody::CUT], 0.42f * fs ), 0.8f, fs );
    m_colour = std::fabs( tone - 0.5f ) > 0.004f || m_driveOn || m_depthTo > 0.004f || m_cutOn;

    PadLayerSettings b;
    b.m_tone = static_cast<int>( std::lround( body[keysbody::TONE] ) );
    b.m_motion = static_cast<int>( std::lround( body[keysbody::MOTION] ) );
    m_bodyOn = b.m_tone > 0 || b.m_motion > 0;
    if ( !m_bodyOn && !m_body.active() ) return;
    b.m_gain = 1.35f * level;   // (testSecondBody: at 2.2 the bodies stood 4 dB over the piano)
    b.m_mix = body[keysbody::TONE_MIX];
    b.m_colour = body[keysbody::TONE_COLOUR];
    b.m_walk = body[keysbody::TONE_WALK];
    b.m_walkHz = body[keysbody::TONE_RATE];
    b.m_dust = body[keysbody::DUST];
    b.m_air = body[keysbody::AIR];
    b.m_low = body[keysbody::LOW];
    b.m_depth = body[keysbody::MOTION_DEPTH];
    b.m_rateHz = body[keysbody::MOTION_RATE];
    b.m_tint = body[keysbody::MOTION_TINT];
    b.m_cutoffHz = std::clamp( body[keysbody::CUT], 300.0f, 6000.0f );
    b.m_envOctaves = 0.0f;
    b.m_attackS = 0.001f * body[keysbody::ATTACK];
    b.m_releaseS = 0.001f * body[keysbody::RELEASE];
    b.m_sustain = 1.0f;
    m_body.set( b );
    for ( Side &s : m_side )
        for ( Svf &f : s.m_bodyCut ) f.setQ( std::max( 25.0f, lowCutHz ), 0.707f, fs );
}

void KeysFinish::noteOn( int pitch, float velocity, int id )
{
    if ( m_bodyOn ) m_body.noteOn( pitch, velocity, id );
}

void KeysFinish::noteOff( int id )
{
    m_body.noteOff( id );
}

float KeysFinish::driven( Side &s, float x ) const
{
    // tanh, averaged over the way from the last sample to this one: half as much folds back.
    const double in = m_pre * static_cast<double>( x ) + m_bias, way = in - s.m_in;
    const double y =
        std::fabs( way ) > 1.0e-4 ? ( lnCosh( in ) - lnCosh( s.m_in ) ) / way : std::tanh( 0.5 * ( in + s.m_in ) );
    s.m_in = in;
    const float out = static_cast<float>( y );
    s.m_dcOut = out - s.m_dcIn + m_dc * s.m_dcOut;
    s.m_dcIn = out;
    return m_post * s.m_dcOut;
}

void KeysFinish::process( float *L, float *R, int n )
{
    if ( m_colour )
        for ( int i = 0; i < n; ++i )
        {
            m_high += m_smooth * ( m_highTo - m_high );
            m_lowGain += m_smooth * ( m_lowTo - m_lowGain );
            m_depth += m_smooth * ( m_depthTo - m_depth );
            const float round = 0.5f * std::sin( 6.2831853f * static_cast<float>( m_phase ) );
            m_phase += m_inc;
            if ( m_phase >= 1.0 ) m_phase -= 1.0;
            for ( int c = 0; c < 2; ++c )
            {
                Side  &s = m_side[c];
                float &x = c == 0 ? L[i] : R[i];
                s.m_low += m_tiltG * ( x - s.m_low );
                x = m_lowGain * s.m_low + m_high * ( x - s.m_low );
                if ( m_driveOn ) x = driven( s, x );
                if ( m_cutOn )
                {
                    float lp, bp, hp;
                    s.m_cut.tick( x, lp, bp, hp );
                    x = lp;
                }
                x *= 1.0f - m_depth * ( 0.5f + ( c == 0 ? round : -round ) );
            }
        }
    if ( !m_bodyOn && !m_body.active() ) return;
    m_body.process( L, R, n );
    for ( int i = 0; i < n; ++i )
        for ( int c = 0; c < 2; ++c )
            for ( Svf &f : m_side[c].m_bodyCut )
            {
                float &x = c == 0 ? L[i] : R[i], lp, bp, hp;
                f.tick( x, lp, bp, hp );
                x = hp;
            }
}

}   // namespace parh
