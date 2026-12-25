/**
 * @file EPiano.cpp
 * @brief The Rhodes' and the Wurlitzer's modes, pickups, thump, damper and tremolo (EPiano.h).
 * @note Shared by the generators; its home is in Skybreak: change it there, then run Tools/family/sync_shared.py.
 * @author Rene Weller
 */
#include "parh/synth/EPiano.h"
#include "parh/Params.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace parh
{

namespace
{
constexpr double Tau = 6.283185307179586;   ///< 2 pi
}

void EPiano::prepare( double sr )
{
    m_sr = sr;
    for ( Voice &v : m_v ) v.m_on = v.m_sounding = false;
    m_tremPhase = 0.0;
    m_lpL = m_lpR = 0.0f;
}

void EPiano::update( const float *v )
{
    m_model = static_cast<int>( std::lround( v[epiano::MODEL] ) );
    m_bark = v[epiano::BARK];
    m_bell = v[epiano::BELL];
    m_decay = v[epiano::DECAY];
    m_tremDepth = v[epiano::TREMOLO];
    m_tremRate = v[epiano::TREM_RATE];
    m_tone = v[epiano::TONE];
    m_drive = v[epiano::DRIVE];
}

void EPiano::noteOff( int key )
{
    for ( Voice &v : m_v )
        if ( v.m_on && v.m_key == key ) v.m_on = false;
}

bool EPiano::active() const
{
    return std::any_of( std::begin( m_v ), std::end( m_v ), []( const Voice &v ) { return v.m_sounding; } );
}

void EPiano::noteOn( double hz, float velocity, int64_t length, uint64_t seed, int key )
{
    Voice *v = &m_v[0];
    for ( Voice &c : m_v )
    {
        if ( !c.m_sounding )
        {
            v = &c;
            break;
        }
        if ( c.m_age < v->m_age ) v = &c;
    }
    const bool wurli = m_model == static_cast<int>( EPianoModelE::WURLITZER );
    v->m_rng.seed( seed );
    v->m_on = v->m_sounding = true;
    v->m_hz = hz;
    v->m_key = key;
    v->m_left = std::max<int64_t>( 1, length );
    v->m_age = ++m_clock;
    v->m_prev = 0.0;
    v->m_norm = m_sr / ( Tau * hz );
    v->m_level = 1.0;
    v->m_thump = static_cast<int>( 0.004 * m_sr );
    v->m_thumpLp = 0.0f;
    // The modes: the fundamental, the octave, the twelfth, the bell (the Wurlitzer's reed mode at 6.27).
    const double vel = std::pow( clampv( static_cast<double>( velocity ), 0.0, 1.0 ), 1.4 );
    const double octaves = std::log2( hz / 261.63 );
    const double ring = m_decay * ( wurli ? 2.0 : 4.5 ) * std::pow( 0.55, octaves );   // T60 of the fundamental, s
    const double ratio[Modes] = { 1.0, 2.0, 3.0, wurli ? 6.27 : 7.1 + 0.4 * v->m_rng.uniform() };
    const double amp[Modes] = { 1.0, wurli ? 0.12 : 0.08, wurli ? 0.06 : 0.025,
                                ( wurli ? 0.08 : 0.25 * m_bell ) * ( 0.4 + 0.6 * vel ) };
    const double t60[Modes] = { ring, ring * 0.5, ring * 0.3, wurli ? 0.12 : 0.03 + 0.05 * ( 1.0 - m_bell ) };
    for ( int k = 0; k < Modes; ++k )
    {
        const double f = std::min( hz * ratio[k], 0.45 * m_sr );
        const double r = std::pow( 0.001, 1.0 / ( std::max( 0.005, t60[k] ) * m_sr ) );
        const double rr = std::pow( 0.001, 1.0 / ( std::min( t60[k], 0.18 ) * m_sr ) );   // the damper
        v->m_cr[k] = r * std::cos( Tau * f / m_sr );
        v->m_ci[k] = r * std::sin( Tau * f / m_sr );
        v->m_relCr[k] = rr * std::cos( Tau * f / m_sr );
        v->m_relCi[k] = rr * std::sin( Tau * f / m_sr );
        // Struck: the displacement starts at 0, the velocity at the stroke's.
        v->m_zr[k] = 0.6 * vel * amp[k];
        v->m_zi[k] = 0.0;
    }
}

void EPiano::render( float *L, float *R, int n )
{
    const bool  wurli = m_model == static_cast<int>( EPianoModelE::WURLITZER );
    const float k2 = 1.6f * m_bark;   // the pickup's asymmetry
    const float drive = 1.0f + 3.0f * m_drive;
    const float driveNorm = 1.0f / std::tanh( drive * 0.5f );
    const float lpC = static_cast<float>( 1.0 - std::exp( -Tau * ( 1500.0 + 9000.0 * m_tone ) / m_sr ) );
    for ( int i = 0; i < n; ++i )
    {
        double sum = 0.0;
        for ( Voice &v : m_v )
        {
            if ( !v.m_sounding ) continue;
            if ( v.m_on && --v.m_left <= 0 ) v.m_on = false;
            double x = 0.0;
            for ( int k = 0; k < Modes; ++k )
            {
                const double cr = v.m_on ? v.m_cr[k] : v.m_relCr[k];
                const double ci = v.m_on ? v.m_ci[k] : v.m_relCi[k];
                const double zr = v.m_zr[k] * cr - v.m_zi[k] * ci;
                v.m_zi[k] = v.m_zr[k] * ci + v.m_zi[k] * cr;
                v.m_zr[k] = zr;
                x += v.m_zi[k];
            }
            // The pickup: the Rhodes' flux x + k x^2, the Wurlitzer's x / (1 - c x); its derivative is the voltage.
            const double flux = wurli ? x / std::max( 0.2, 1.0 - 0.8 * k2 * x ) : x + k2 * x * x;
            double       y = ( flux - v.m_prev ) * v.m_norm;
            v.m_prev = flux;
            if ( v.m_thump > 0 )
            {
                --v.m_thump;
                v.m_thumpLp += 0.15f * ( v.m_rng.bipolar() - v.m_thumpLp );
                y += 0.05 * v.m_thumpLp;
            }
            sum += y;
            v.m_level = 0.9995 * v.m_level + 0.0005 * std::fabs( y );
            if ( !v.m_on && v.m_level < 1.0e-5 ) v.m_sounding = false;
        }
        float out = std::tanh( drive * 0.5f * static_cast<float>( sum ) ) * driveNorm;
        // The tremolo: the Suitcase's stereo pan, the Wurlitzer's mono amplitude.
        m_tremPhase += m_tremRate / m_sr;
        m_tremPhase -= std::floor( m_tremPhase );
        const float s = static_cast<float>( std::sin( Tau * m_tremPhase ) );
        float       gl = 1.0f, gr = 1.0f;
        if ( wurli )
            gl = gr = 1.0f - 0.5f * m_tremDepth * ( 1.0f + s );
        else
        {
            gl = 1.0f - m_tremDepth * 0.5f * ( 1.0f + s );
            gr = 1.0f - m_tremDepth * 0.5f * ( 1.0f - s );
        }
        m_lpL += lpC * ( out * gl - m_lpL );
        m_lpR += lpC * ( out * gr - m_lpR );
        L[i] += m_lpL;
        R[i] += m_lpR;
    }
}

}   // namespace parh
