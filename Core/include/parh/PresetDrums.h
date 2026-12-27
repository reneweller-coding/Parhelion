/**
 * @file PresetDrums.h
 * @brief Free draws for the percussion's bank (27.12.2026): a drum over its whole voice (Kit.h), not over the few knobs its
 *        group names.
 * @author Rene Weller
 */
#pragma once

#include "parh/PresetDraw.h"
#include <cmath>
#include <cstdint>

namespace parh
{

/**
 * @brief A drum drawn over its whole voice (27.12.2026). The groups name five to eight knobs in narrow ranges, and eighty
 *        closed hats were one hat: its neighbour 0.05 away where 1.0 is a clear difference.
 * @param[in,out] d      the preset, as its group makes it
 * @param[in]     roles  the lanes it is for (bits of PercRoleE)
 */
inline void widenPerc( PresetDraw &d, uint32_t roles )
{
    enum : int
    {
        NOISE,
        METAL,
        MODAL,
        TONE,
        FM
    };
    const int      engine = static_cast<int>( std::lround( d.get( "engine" ) ) );
    const bool     pitched = engine >= MODAL;
    const uint32_t metals = 0x310Fu, claps = 0x00F0u,
                   sweeps = 0x0800u;   // hats, rides, shakers; claps, snares, rims; noise
    auto           body = [&]( float lo, float hi, float ratio )
    {
        d.set( "pitch", d.ratio( lo, hi ) );
        d.set( "fm_ratio", d.between( 0.5f, ratio ) );
        d.set( "fm_index", d.between( 0.5f, 5.0f ) );
        d.set( "mode_set", static_cast<float>( d.below( 3 ) ) );
        d.set( "mode_damp", d.between( 0.0f, 1.0f ) );
    };
    d.scale( "decay", 0.5f, 2.0f );
    d.scale( "noise_decay", 0.4f, 2.2f );
    if ( d.chance( 0.4f ) ) d.set( "drive", d.between( 0.05f, 0.7f ) );
    if ( d.chance( 0.35f ) ) d.set( "noise_type", 1.0f - d.get( "noise_type" ) );
    if ( pitched )
    {
        // Toms, congas, blocks, bells: the skin, the bar or the string, how far its pitch falls, the stick on it.
        if ( d.chance( 0.5f ) ) d.set( "engine", static_cast<float>( MODAL + d.below( 3 ) ) );
        d.set( "mode_set", static_cast<float>( d.below( 3 ) ) );
        d.set( "mode_damp", d.between( 0.0f, 1.0f ) );
        d.set( "fm_ratio", d.between( 0.5f, 5.0f ) );
        d.set( "fm_index", d.between( 0.3f, 4.0f ) );
        d.set( "pitch_amount", d.ratio( 1.0f, 5.0f ) );
        d.set( "pitch_decay", d.ratio( 6.0f, 140.0f ) );
        d.set( "noise", d.chance( 0.6f ) ? d.between( 0.05f, 0.5f ) : 0.0f );
        d.set( "noise_decay", d.ratio( 4.0f, 90.0f ) );
        d.set( "filter", d.chance( 0.7f ) ? 0.0f : 1.0f );
        d.set( "cutoff", d.ratio( 900.0f, 12000.0f ) );
        d.set( "resonance", d.between( 0.0f, 0.6f ) );
        d.set( "low_cut", d.ratio( 150.0f, 260.0f ) );
        return;
    }
    if ( ( roles & sweeps ) != 0 )
    {
        d.set( "filter", static_cast<float>( d.below( 3 ) ) );
        d.set( "cutoff", d.ratio( 700.0f, 9000.0f ) );
        d.set( "resonance", d.between( 0.0f, 0.85f ) );
        if ( d.chance( 0.25f ) ) d.set( "bursts", static_cast<float>( 2 + d.below( 4 ) ) );
        d.set( "burst_spacing", d.ratio( 8.0f, 40.0f ) );
        d.set( "low_cut", d.ratio( 150.0f, 1200.0f ) );
        return;
    }
    if ( ( roles & metals ) != 0 )
    {
        static constexpr int Engines[] = { NOISE, METAL, METAL, FM, FM, MODAL };
        if ( d.chance( 0.5f ) )
        {
            const int e = Engines[d.below( 6 )];
            d.set( "engine", static_cast<float>( e ) );
            if ( e >= MODAL ) body( 2200.0f, 9000.0f, 7.5f );
        }
        d.set( "noise", d.between( 0.0f, 1.0f ) );
        d.set( "metal_scale", d.ratio( 0.5f, 2.4f ) );
        const bool band = d.chance( 0.35f );
        d.set( "filter", band ? 1.0f : 2.0f );
        d.set( "cutoff", band ? d.ratio( 2500.0f, 13000.0f ) : d.ratio( 1500.0f, 11000.0f ) );
        d.set( "resonance", d.between( 0.0f, 0.75f ) );
        d.set( "low_cut", d.ratio( 800.0f, 7000.0f ) );
        if ( d.chance( ( roles & 0x2100u ) != 0 ? 0.35f : 0.12f ) )
        {
            d.set( "bursts", static_cast<float>( 2 + d.below( 3 ) ) );
            d.set( "burst_spacing", d.ratio( 4.0f, 28.0f ) );
        }
        return;
    }
    if ( ( roles & claps ) != 0 )
    {
        if ( d.chance( 0.45f ) )
        {
            d.set( "engine", static_cast<float>( MODAL + d.below( 3 ) ) );
            body( 150.0f, 520.0f, 4.0f );
            d.set( "noise", d.between( 0.35f, 1.0f ) );
            d.set( "pitch_amount", d.ratio( 1.0f, 3.0f ) );
            d.set( "pitch_decay", d.ratio( 4.0f, 60.0f ) );
        }
        const bool clap = ( roles & 0x0030u ) != 0;
        d.set( "bursts", static_cast<float>( clap ? 2 + d.below( 5 ) : ( d.chance( 0.25f ) ? 2 + d.below( 3 ) : 1 ) ) );
        d.set( "burst_spacing", d.ratio( 4.0f, 22.0f ) );
        d.set( "filter", static_cast<float>( d.below( 3 ) ) );
        d.set( "cutoff", d.ratio( 700.0f, 7000.0f ) );
        d.set( "resonance", d.between( 0.0f, 0.7f ) );
        d.set( "low_cut", d.ratio( 150.0f, 900.0f ) );
    }
}

}   // namespace parh
