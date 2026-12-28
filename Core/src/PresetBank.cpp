/**
 * @file PresetBank.cpp
 * @brief The factory banks (Presets.h): sixteen or more groups of sixty-four presets for each of eighteen sound modules,
 *        built from the table Tools/presets/gen_bank.py writes (PresetBankData.inl), with the trims PresetTrims.inl holds.
 * @note The builder follows Phosphene `Core/src/PresetBank.cpp` at 76f7100 (29.09.2026): the grid, the axes in the
 *       normalised space, the recipes' '@' (the next free LFO) and '#' (the next free slot); new are the lists (a knob
 *       drawn from a few values), the kit's roles and the banks of the physical voices.
 * @author Rene Weller
 */
#include "parh/PresetDrums.h"
#include "parh/PresetWiden.h"
#include "parh/Presets.h"
#include "parh/synth/Modulation.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <vector>

namespace parh
{

namespace bank
{

/** @brief One knob of a group: its key inside the module, its range, its axis; or a list of values to draw from. */
struct Knob
{
    const char *m_key;    ///< e.g. "cutoff", "lfo@_rate", "mx#_amount"
    float       m_lo;     ///< the low end of the range (the constant for an axis of C)
    float       m_hi;     ///< the high end of the range
    char        m_axis;   ///< 'A' the row, 'B' the column, 'R' drawn, 'C' constant
    const char *m_list;   ///< "list:2,6,7": one of these (by the axis: the row's, the column's or drawn); else null
};
/** @brief A modulation recipe: its chance and its knobs. */
struct Mod
{
    float             m_chance;   ///< how often a preset of the group gets it, 0..1
    std::vector<Knob> m_knobs;    ///< the knobs it sets
};
/** @brief A group: its name, its eight nouns, its weight in each style, the kit roles it is for, its knobs, its recipes. */
struct Group
{
    const char       *m_name;       ///< the group's name
    const char       *m_nouns[8];   ///< its eight nouns
    float             m_style[5];   ///< Uplifting, Progressive, Dream House, Acid, Deep
    uint32_t          m_roles;      ///< bit PercRole (the kit), 0: any
    std::vector<Knob> m_knobs;      ///< its knobs
    std::vector<Mod>  m_mods;       ///< its modulation recipes
};
/** @brief A bank: its label (the module's key prefix), module and instance, its eight adjectives, its groups. */
struct Bank
{
    const char *m_label;      ///< the bank's label: the module's key prefix
    ModuleE     m_module;     ///< the module
    int         m_instance;   ///< the instance
    const char *m_adj[8];     ///< its eight adjectives
    std::vector<Group>
        m_groups;   ///< its groups, sixteen or more: new ones behind the others, an index stays its sound
};

/** @brief A bank's level corrections (PresetTrims.inl). */
struct Trims
{
    const short *m_tenths;   ///< a preset's correction in tenths of a dB, by index
    int          m_count;    ///< how many were measured
};
/** @brief A bank's draws (PresetPicks.inl). */
struct Picks
{
    const short *m_draws;   ///< the number of the draw at every place
    int          m_count;   ///< how many places have one
};

#include "PresetBankData.inl"
#include "PresetTrims.inl"
#include "PresetPicks.inl"

namespace
{

/**
 * @brief Replaces every @p from in @p s with the number @p to.
 * @param[in] s     the text
 * @param[in] from  the character replaced
 * @param[in] to    the number
 * @return the text replaced
 */
std::string replaceAll( const std::string &s, char from, int to )
{
    std::string out;
    for ( char c : s )
    {
        if ( c == from )
            out += std::to_string( to );
        else
            out += c;
    }
    return out;
}

/**
 * @brief The values of a "list:a,b,c" spec.
 * @param[in] spec  the spec
 * @return its values
 */
std::vector<float> listOf( const char *spec )
{
    std::vector<float> out;
    const std::string  s( spec != nullptr ? spec : "" );
    if ( s.rfind( "list:", 0 ) == 0 )
    {
        size_t i = 5;
        while ( i < s.size() )
        {
            out.push_back( static_cast<float>( std::atof( s.c_str() + i ) ) );
            const size_t comma = s.find( ',', i );
            if ( comma == std::string::npos ) break;
            i = comma + 1;
        }
    }
    if ( out.empty() ) out.push_back( 0.0f );
    return out;
}

/**
 * @brief The key prefix of a bank's knobs ("lead.", "perc1.", "bass.").
 * @param[in] b  the bank
 * @return its key prefix
 */
std::string prefixOf( const Bank &b )
{
    if ( b.m_module == ModuleE::POLY ) return std::string( PolyInstanceNames[b.m_instance] ) + ".";
    if ( b.m_module == ModuleE::PERC ) return "perc1.";
    return std::string( b.m_label ) + ".";
}

/**
 * @brief Sets knob @p key to what its range (or list) and axis give at row @p row, column @p col.
 * @param[in,out] p       the parameters written to
 * @param[in]     prefix  the bank's key prefix
 * @param[in]     key     the knob's key
 * @param[in]     k       the knob's range or list
 * @param[in]     row     the grid's row, -1: a free draw, the axes are drawn too
 * @param[in]     col     the grid's column
 * @param[in,out] rng     the random stream
 * @return false when the key is unknown
 */
bool setKnob( ParamStore &p, const std::string &prefix, const std::string &key, const Knob &k, int row, int col,
              Rng &rng )
{
    const int id = p.find( prefix + key );
    if ( id < 0 ) return false;
    float t = 0.0f;
    switch ( k.m_axis )
    {
    case 'A': t = row < 0 ? rng.uniform() : static_cast<float>( row ) / 7.0f; break;
    case 'B': t = col < 0 ? rng.uniform() : static_cast<float>( col ) / 7.0f; break;
    case 'R': t = rng.uniform(); break;
    default: t = 0.0f; break;
    }
    if ( k.m_list != nullptr )
    {
        const std::vector<float> l = listOf( k.m_list );
        const int                n = static_cast<int>( l.size() );
        const int i = k.m_axis == 'R'   ? std::min( n - 1, static_cast<int>( t * n ) )
                      : k.m_axis == 'C' ? 0
                                        : std::min( n - 1, static_cast<int>( std::lround( t * ( n - 1 ) ) ) );
        p.set( id, l[static_cast<size_t>( i )] );
        return true;
    }
    const ParamDesc &d = p.desc( id );
    if ( d.m_curve == CurveE::CHOICE || d.m_curve == CurveE::INT || d.m_curve == CurveE::TOGGLE )
    {
        p.set( id, std::round( k.m_lo + t * ( k.m_hi - k.m_lo ) ) );
    }
    else if ( k.m_axis == 'C' || k.m_lo == k.m_hi )
    {
        p.set( id, k.m_lo );
    }
    else
    {
        // A free draw goes a little beyond the group's range at both ends.
        if ( row < 0 ) t = 1.3f * t - 0.15f;
        const float a = p.toNormalised( id, k.m_lo ), b = p.toNormalised( id, k.m_hi );
        p.setNormalised( id, std::clamp( a + t * ( b - a ), 0.0f, 1.0f ) );
    }
    return true;
}

/**
 * @brief The bowed strings: from the sul tasto behind a mute to the ponticello, still, trembling (27.12.2026).
 * @param[in,out] d  the preset
 */
void widenBowed( PresetDraw &d )
{
    d.set( "players", static_cast<float>( d.chance( 0.2f ) ? 1 + d.below( 2 ) : 3 + d.below( 4 ) ) );
    d.set( "position", d.between( -1.0f, 0.8f ) );
    d.scale( "pressure", 0.55f, 1.7f );
    d.scale( "speed", 0.6f, 1.6f );
    d.set( "vibrato", d.between( 0.0f, 1.8f ) );
    d.scale( "attack", 0.4f, 3.0f );
    d.scale( "release", 0.5f, 3.0f );
    d.set( "tone", d.ratio( 600.0f, 4500.0f ) );
    if ( d.chance( 0.3f ) )
    {
        d.set( "tremolo", d.between( 0.35f, 1.0f ) );
        d.set( "tremolo_rate", d.ratio( 4.0f, 14.0f ) );
    }
}

/**
 * @brief A piano: the hammers, where they strike, the strings and what rings along, then what stands behind it.
 * @param[in,out] d      the piano's knobs
 * @param[in,out] body   the second body's
 * @param[in]     group  the group's name
 */
void widenPiano( PresetDraw &d, PresetDraw &body, const std::string &group )
{
    // (The unison and the condition stay the group's: a piano is out of tune where its group says so.)
    if ( d.get( "instrument" ) < 3.5f )
    {
        d.scale( "hardness", 0.45f, 2.2f );
        d.set( "strike", d.get( "strike" ) + d.between( -0.5f, 0.5f ) );
        d.scale( "impedance", 0.5f, 2.0f );
        d.scale( "inharm", 0.7f, 1.5f );
        d.set( "sympathetic", d.between( 0.0f, 2.0f ) );
        d.set( "phantom", d.between( 0.0f, 3.0f ) );
        d.set( "damper_noise", d.between( 0.0f, 1.0f ) );
        d.set( "mechanics", d.between( 0.0f, 1.0f ) );
        widenKeysFinish( d, body, group );
        return;
    }
    const float drive = d.get( "drive" ), tremolo = d.get( "tremolo" ), rate = d.get( "trem_rate" );
    widenKeysFinish( d, body, group );
    // The electric ones: their own bark, bell and ring, the preamplifier and the vibrato near where the group has them.
    d.set( "bark", d.get( "bark" ) + d.between( -0.3f, 0.4f ) );
    d.set( "bell", d.get( "bell" ) + d.between( -0.35f, 0.35f ) );
    d.scale( "ring", 0.6f, 1.7f );
    d.set( "drive", drive + d.between( -0.2f, 0.5f ) );
    d.set( "tremolo", d.chance( 0.3f ) ? 0.0f : tremolo + d.between( -0.2f, 0.4f ) );
    d.set( "trem_rate", rate * d.ratio( 0.6f, 1.7f ) );
}

/**
 * @brief One preset.
 * @param[in,out] p     a store to work in
 * @param[in]     b     the bank
 * @param[in]     g     the group
 * @param[in]     at    its place in the group: the row's adjective, the column's noun
 * @param[in]     draw  the number of a free draw (PresetWiden.h), -1 the grid
 * @return the preset, its level not yet corrected
 */
SoundPreset one( ParamStore &p, const Bank &b, size_t g, int at, int draw )
{
    const int         base = p.base( b.m_module, b.m_module == ModuleE::PERC ? 0 : b.m_instance );
    const int         count = ParamStore::moduleCount( b.m_module );
    const std::string prefix = prefixOf( b );
    uint64_t          salt = 0x50415248'42414E4Bull;   // "PARHBANK"
    for ( const char *c = b.m_label; *c != 0; ++c ) salt = mixSeed( salt, static_cast<uint64_t>( *c ) );
    std::vector<bool> named( static_cast<size_t>( count ) );   // the knobs the preset's group sets
    const Group      &grp = b.m_groups[g];
    const int         row = draw < 0 ? at / 8 : -1, col = draw < 0 ? at % 8 : -1;
    for ( int k = 0; k < count; ++k ) p.set( base + k, p.defaultValue( base + k ) );
    std::fill( named.begin(), named.end(), false );
    Rng rng;
    rng.seed( mixSeed( salt, static_cast<uint64_t>( g * 64 ) +
                                 ( draw >= 0 ? 0x100000000ull * static_cast<uint64_t>( draw + 1 )
                                             : static_cast<uint64_t>( row * 8 + col ) ) ) );
    auto put = [&]( const std::string &key, const Knob &k )
    {
        if ( setKnob( p, prefix, key, k, row, col, rng ) )
            named[static_cast<size_t>( p.find( prefix + key ) - base )] = true;
    };
    for ( const Knob &k : grp.m_knobs ) put( k.m_key, k );
    int lfoNext = 1, slotNext = 1;
    for ( const Mod &m : grp.m_mods )
    {
        const float roll = rng.uniform();
        if ( roll >= m.m_chance || slotNext > ModSlots ) continue;
        bool usesLfo = false;
        for ( const Knob &k : m.m_knobs ) usesLfo = usesLfo || std::string( k.m_key ).find( '@' ) != std::string::npos;
        if ( usesLfo && lfoNext > Lfos ) continue;
        for ( const Knob &k : m.m_knobs )
        {
            const std::string key = replaceAll( replaceAll( k.m_key, '@', lfoNext ), '#', slotNext );
            // A source of -1 is the LFO this recipe took (ModSource: LFO n is n).
            if ( key.find( "_src" ) != std::string::npos && k.m_lo < 0.0f )
            {
                const Knob c{ k.m_key, static_cast<float>( lfoNext ), static_cast<float>( lfoNext ), 'C', nullptr };
                put( key, c );
            }
            else
            {
                put( key, k );
            }
        }
        if ( usesLfo ) ++lfoNext;
        ++slotNext;
    }
    if ( draw >= 0 )
    {
        PresetDraw d( p, prefix.substr( 0, prefix.size() - 1 ), rng );
        if ( b.m_module == ModuleE::POLY )
        {
            const std::string voice = PolyInstanceNames[b.m_instance];
            // The second oscillator the voice comes with -- the lead's supersaw in unison -- stays in a third of the draws:
            // widenPoly() leaves one that is there alone, and for a group that asks for none it is no more than a default.
            const int second = p.find( prefix + "osc2" );
            if ( second >= 0 && !named[static_cast<size_t>( second - base )] && p.get( second ) >= 0.5f &&
                 d.chance( 0.67f ) )
                p.set( second, 0.0f );
            widenPoly( d, voice, grp.m_name );
            if ( draw >= SwellDraws && voice == "pad" ) widenSwell( d, false );
        }
        else if ( b.m_module == ModuleE::BASS || b.m_module == ModuleE::ACID )
            widenMono( d, b.m_label );
        else if ( b.m_module == ModuleE::KICK )
            widenKick( d );
        else if ( b.m_module == ModuleE::BRASS )
            widenBrass( d );
        else if ( b.m_module == ModuleE::TIMPANI )
            widenTimpani( d );
        else if ( b.m_module == ModuleE::PERC )
        {
            // (A percussion preset lists only what it sets, the rest is the lane's: a draw sets the whole voice but the tuning.)
            widenPerc( d, grp.m_roles );
            for ( int k = 0; k < count; ++k )
                if ( !presetLeaves( b.m_module, k ) && k != perc::TUNE ) named[static_cast<size_t>( k )] = true;
        }
        else if ( b.m_module == ModuleE::STRINGS )
            widenBowed( d );
        else if ( b.m_module == ModuleE::PIANO )
        {
            PresetDraw body( p, prefix + "body_", rng );
            widenPiano( d, body, grp.m_name );
        }
        else
        {
            const int  matrix = p.find( prefix + "menv_attack" ), end = p.find( prefix + "mx8_amount" );
            const bool drum = b.m_module == ModuleE::KICK || b.m_module == ModuleE::SUB;
            widenAny(
                p, base, count,
                [&]( int k )
                {
                    const int id = base + k;
                    return !presetLeaves( b.m_module, k ) && !( matrix >= 0 && id >= matrix && id <= end ) &&
                           ( named[static_cast<size_t>( k )] || !drum );
                },
                drum ? 0.12f : 0.3f, rng );
        }
        landSweep( d, 1500.0f );   // (the longest its groups name: the slow falls of the effects)
    }
    SoundPreset sp;
    sp.m_group = grp.m_name;
    sp.m_name = std::string( b.m_adj[at / 8] ) + " " + grp.m_nouns[at % 8];
    sp.m_groupIndex = static_cast<int>( g );
    for ( int k = 0; k < 5; ++k ) sp.m_style[k] = grp.m_style[k];
    sp.m_roles = grp.m_roles;
    // A percussion preset lists only what its group names: the rest is the lane's own (presetKnobs). Until
    // 25.12.2026 it carried the first lane's defaults -- the closed hat's low cut at 3 kHz and its noise --
    // onto the toms, the congas, the snares and the rides.
    for ( int k = 0; k < count; ++k )
        if ( !presetLeaves( b.m_module, k ) && ( named[static_cast<size_t>( k )] || b.m_module != ModuleE::PERC ) )
            sp.m_values.emplace_back( k, p.get( base + k ) );
    return sp;
}

/**
 * @brief The presets of one bank. Until 27.12.2026 a grid of eight by eight of every group: sixty-four neighbours a knob's
 *        turn apart, a handful of sounds. A place holds a free draw of its group now, the one PresetPicks.inl names;
 *        Tools/preset_select.py chooses them by how they sound, as far from each other as the bank's size allows, the rows
 *        from dark to bright as before.
 * @param[in] b      the bank
 * @param[in] index  its index
 * @return its presets
 */
std::vector<SoundPreset> build( const Bank &b, int index )
{
    std::vector<SoundPreset> out;
    auto                     p = std::make_unique<ParamStore>();
    out.reserve( b.m_groups.size() * PresetsPerGroup );
    for ( size_t g = 0; g < b.m_groups.size(); ++g )
        for ( int at = 0; at < PresetsPerGroup; ++at )
        {
            const int   i = static_cast<int>( out.size() );
            const bool  drawn = index >= 0 && i < PresetPicks[index].m_count;
            SoundPreset sp = one( *p, b, g, at, drawn ? PresetPicks[index].m_draws[i] : -1 );
            if ( index >= 0 && i < PresetTrims[index].m_count )
                sp.m_trimDb = 0.1f * static_cast<float>( PresetTrims[index].m_tenths[i] );
            out.push_back( std::move( sp ) );
        }
    return out;
}

/**
 * @brief The bank of instance @p instance of module @p m, null for one without presets.
 * @param[in] m         the module
 * @param[in] instance  its instance
 * @return the bank, or null
 */
const Bank *bankOf( ModuleE m, int instance )
{
    for ( const Bank &b : banks() )
        if ( b.m_module == m && ( m != ModuleE::POLY || b.m_instance == instance ) ) return &b;
    return nullptr;
}

}   // namespace

}   // namespace bank

bool hasPresets( ModuleE module )
{
    return bank::bankOf( module, 0 ) != nullptr;
}

int bankIndex( ModuleE module, int instance )
{
    const std::vector<bank::Bank> &all = bank::banks();
    for ( size_t i = 0; i < all.size(); ++i )
        if ( all[i].m_module == module && ( module != ModuleE::POLY || all[i].m_instance == instance ) )
            return static_cast<int>( i );
    return -1;
}

SoundPreset presetCandidate( ModuleE module, int instance, int group, int draw )
{
    const bank::Bank *b = bank::bankOf( module, instance );
    if ( b == nullptr || group < 0 || group >= static_cast<int>( b->m_groups.size() ) ) return {};
    auto p = std::make_unique<ParamStore>();
    return bank::one( *p, *b, static_cast<size_t>( group ), draw < 0 ? ( -1 - draw ) % 64 : 0, draw );
}

const std::vector<SoundPreset> &factoryPresets( ModuleE module, int instance )
{
    static std::mutex                            lock;
    static std::vector<std::vector<SoundPreset>> built( PresetBanks );
    static std::vector<bool>                     done( PresetBanks, false );
    static const std::vector<SoundPreset>        none;
    const int                                    i = bankIndex( module, instance );
    if ( i < 0 || i >= PresetBanks ) return none;
    std::lock_guard<std::mutex> g( lock );
    if ( !done[static_cast<size_t>( i )] )
    {
        built[static_cast<size_t>( i )] = bank::build( bank::banks()[static_cast<size_t>( i )], i );
        done[static_cast<size_t>( i )] = true;
    }
    return built[static_cast<size_t>( i )];
}

bool presetLeaves( ModuleE module, int k )
{
    switch ( module )
    {
    case ModuleE::KICK: return k == kick::LEVEL || k == kick::TUNE || k == kick::LOW_CUT;
    case ModuleE::SUB:
        return k == sub::LEVEL || k == sub::LOCK || k == sub::DUCK || k == sub::DUCK_HOLD || k == sub::DUCK_RELEASE;
    case ModuleE::PERC:
        return k == perc::ACTIVE || k == perc::ROLE || k == perc::LEVEL || k == perc::PAN || k == perc::CHOKE ||
               k == perc::SHIFT || k == perc::DENSITY || k == perc::PAN_DEPTH || k == perc::PAN_BARS ||
               k == perc::CUT_TRACK;
    case ModuleE::BASS:
    case ModuleE::ACID:
        return k == synth::LEVEL || k == synth::PAN || k == synth::PLATE_SEND || k == synth::ROOM_SEND ||
               k == synth::DUCK || k == synth::DUCK_RELEASE || k == synth::LOW_CUT;
    case ModuleE::POLY:
        return k == poly::LEVEL || k == poly::PAN || k == poly::DUCK || ( k >= poly::GATE && k <= poly::GATE_TONE ) ||
               k == poly::ROOM_SEND || k == poly::HALL_SEND || k == poly::PLATE_SEND || k == poly::HP_FLOOR ||
               k == poly::HP_TRACK;
    case ModuleE::PIANO:
        return k == piano::LEVEL || k == piano::PEDAL || k == piano::WIDTH || k == piano::LOW_CUT || k == piano::DUCK ||
               k == piano::ROOM_SEND || k == piano::PLATE_SEND || k == piano::HALL_SEND;
    case ModuleE::STRINGS:
        return k == strings::LEVEL || k == strings::WIDTH || k == strings::LOW_CUT || k == strings::DUCK ||
               k == strings::ROOM_SEND || k == strings::PLATE_SEND || k == strings::HALL_SEND;
    case ModuleE::CHOIR:
        return k == choir::LEVEL || k == choir::WIDTH || k == choir::LOW_CUT || k == choir::DUCK ||
               k == choir::ROOM_SEND || k == choir::PLATE_SEND || k == choir::HALL_SEND;
    case ModuleE::BRASS:
        return k == brass::LEVEL || k == brass::WIDTH || k == brass::LOW_CUT || k == brass::DUCK ||
               k == brass::ROOM_SEND || k == brass::PLATE_SEND || k == brass::HALL_SEND;
    case ModuleE::TIMPANI:
        return k == timpani::LEVEL || k == timpani::WIDTH || k == timpani::LOW_CUT || k == timpani::DUCK ||
               k == timpani::ROOM_SEND || k == timpani::PLATE_SEND || k == timpani::HALL_SEND;
    case ModuleE::SFX:
        return k == sfx::LEVEL || k == sfx::DUCK || k == sfx::ROOM_SEND || k == sfx::HALL_SEND ||
               k == sfx::PLATE_SEND || k == sfx::SUB_DUCK;
    case ModuleE::CLOUD:
        return k == cloud::LEVEL || k == cloud::PAD_SEND || k == cloud::KEYS_SEND || k == cloud::PLATE_SEND;
    default: return true;
    }
}

int presetLevel( ModuleE module )
{
    switch ( module )
    {
    case ModuleE::KICK: return kick::LEVEL;
    case ModuleE::SUB: return sub::LEVEL;
    case ModuleE::PERC: return perc::LEVEL;
    case ModuleE::BASS:
    case ModuleE::ACID: return synth::LEVEL;
    case ModuleE::POLY: return poly::LEVEL;
    case ModuleE::PIANO: return piano::LEVEL;
    case ModuleE::STRINGS: return strings::LEVEL;
    case ModuleE::CHOIR: return choir::LEVEL;
    case ModuleE::BRASS: return brass::LEVEL;
    case ModuleE::TIMPANI: return timpani::LEVEL;
    case ModuleE::SFX: return sfx::LEVEL;
    case ModuleE::CLOUD: return cloud::LEVEL;
    default: return -1;
    }
}

void dropSavedTrims( ParamStore &params )
{
    for ( int id = 0; id < params.count(); )
    {
        const ModuleE m = params.moduleOf( id );
        const int     n = ParamStore::moduleCount( m ), level = presetLevel( m );
        bool          sound = false;
        for ( int k = 0; k < n && level >= 0 && !sound; ++k )
            sound = !presetLeaves( m, k ) && params.get( id + k ) != params.defaultValue( id + k );
        if ( sound ) params.set( id + level, params.defaultValue( id + level ) );
        id += n;   // the next instance, or the next module's first
    }
}

std::vector<std::pair<int, float>> presetKnobs( ModuleE module, int instance, const SoundPreset &preset )
{
    std::vector<std::pair<int, float>> out;
    ParamStore                         defaults;
    const int                          base = defaults.base( module, instance );
    const int                          count = ParamStore::moduleCount( module );
    std::vector<float>                 v( static_cast<size_t>( count ) );
    for ( int k = 0; k < count; ++k ) v[static_cast<size_t>( k )] = defaults.defaultValue( base + k );
    for ( const auto &[k, value] : preset.m_values )
        if ( k >= 0 && k < count ) v[static_cast<size_t>( k )] = value;
    for ( int k = 0; k < count; ++k )
        if ( !presetLeaves( module, k ) ) out.emplace_back( k, v[static_cast<size_t>( k )] );
    return out;
}

void applyPreset( ParamStore &params, ModuleE module, int instance, const SoundPreset &preset )
{
    const int base = params.base( module, instance );
    if ( base < 0 ) return;
    for ( const auto &[k, value] : presetKnobs( module, instance, preset ) ) params.set( base + k, value );
}

std::string moduleText( const ParamStore &params, ModuleE module, int instance )
{
    std::string out;
    const int   base = params.base( module, instance );
    if ( base < 0 ) return out;
    for ( int k = 0; k < ParamStore::moduleCount( module ); ++k )
    {
        if ( presetLeaves( module, k ) ) continue;
        const int id = base + k;
        if ( params.get( id ) == params.defaultValue( id ) ) continue;
        out += params.key( id ) + "=" + std::to_string( params.get( id ) ) + "\n";
    }
    return out;
}

std::string userPresetText( const ParamStore &params, ModuleE module, int instance )
{
    std::string out;
    const int   base = params.base( module, instance );
    if ( base < 0 ) return out;
    for ( int k = 0; k < ParamStore::moduleCount( module ); ++k )
    {
        if ( presetLeaves( module, k ) ) continue;
        const int          id = base + k;
        const std::string &key = params.key( id );
        char               value[32];
        std::snprintf( value, sizeof value, "%.9g", static_cast<double>( params.get( id ) ) );
        out += key.substr( key.find( '.' ) + 1 ) + "=" + value + "\n";
    }
    return out;
}

std::vector<std::pair<int, float>> userPresetKnobs( const ParamStore &params, ModuleE module, int instance,
                                                    std::string_view text )
{
    std::vector<std::pair<int, float>> out;
    const int                          base = params.base( module, instance );
    if ( base < 0 ) return out;
    const std::string &first = params.key( base );
    const std::string  prefix = first.substr( 0, first.find( '.' ) + 1 );
    std::vector<float> values( static_cast<size_t>( ParamStore::moduleCount( module ) ) );
    for ( int k = 0; k < ParamStore::moduleCount( module ); ++k )
        values[static_cast<size_t>( k )] = params.defaultValue( base + k );
    auto trim = []( std::string_view s )
    {
        while ( !s.empty() && ( s.front() == ' ' || s.front() == '\t' ) ) s.remove_prefix( 1 );
        while ( !s.empty() && ( s.back() == ' ' || s.back() == '\t' || s.back() == '\r' ) ) s.remove_suffix( 1 );
        return s;
    };
    while ( !text.empty() )
    {
        const size_t           end = text.find( '\n' );
        const std::string_view line = text.substr( 0, end );
        text.remove_prefix( end == std::string_view::npos ? text.size() : end + 1 );
        const size_t eq = line.find( '=' );
        if ( eq == std::string_view::npos ) continue;
        const int id = params.find( prefix + std::string( trim( line.substr( 0, eq ) ) ) );
        const int k = id - base;
        if ( id < 0 || k < 0 || k >= ParamStore::moduleCount( module ) || presetLeaves( module, k ) ) continue;
        const std::string value( trim( line.substr( eq + 1 ) ) );
        char             *stop = nullptr;
        const float       v = std::strtof( value.c_str(), &stop );
        if ( stop != value.c_str() ) values[static_cast<size_t>( k )] = v;
    }
    for ( int k = 0; k < ParamStore::moduleCount( module ); ++k )
        if ( !presetLeaves( module, k ) ) out.push_back( { k, values[static_cast<size_t>( k )] } );
    return out;
}

int pickPreset( ModuleE module, int instance, const float *style, int role, Rng &rng, const Preferences *prefs )
{
    const std::vector<SoundPreset> &all = factoryPresets( module, instance );
    if ( all.empty() ) return -1;
    // The groups by their weight in the track's styles, squared (among those made for the lane's role): with the plain
    // weights an Uplifting lead was its anthem supersaw one time in eight (of sixteen groups most were half at home
    // in every style); squared, a style's own groups carry it and the others come now and then. Cubed until 23.12.2026:
    // of two tracks of a style 35 to 45 in a hundred had the lead, the bass or the pad from one group (Acid 84).
    const int          groups = all.back().m_groupIndex + 1;
    std::vector<float> w( static_cast<size_t>( groups ), 0.0f );
    for ( int g = 0; g < groups; ++g )
    {
        const SoundPreset &first = all[static_cast<size_t>( g * 64 )];
        if ( role >= 0 && first.m_roles != 0u && ( ( first.m_roles >> role ) & 1u ) == 0u ) continue;
        float s = 0.0f;
        for ( int k = 0; k < 5; ++k ) s += first.m_style[k] * style[k];
        s = std::max( 0.0f, s );
        w[static_cast<size_t>( g )] = s * s * ( prefs != nullptr ? prefs->group( first.m_group ) : 1.0f );
    }
    float total = 0.0f;
    for ( float x : w ) total += x;
    const float u = rng.uniform(), v = rng.uniform(),
                x = rng.uniform();   // (all drawn, whatever is found: the stream stays put)
    if ( total <= 0.0f ) return -1;
    float acc = 0.0f;
    int   g = groups - 1;
    for ( int k = 0; k < groups; ++k )
    {
        acc += w[static_cast<size_t>( k )] / total;
        if ( u < acc )
        {
            g = k;
            break;
        }
    }
    while ( w[static_cast<size_t>( g )] <= 0.0f && g > 0 ) --g;
    // The row (the adjective, dark to bright) around the styles' brightness, a bell of two rows (one and a half until
    // 23.12.2026); the column (the noun) free. Drawn evenly, half the sounds came darker than the style (a Progressive track at a centroid of 220 Hz,
    // its references 420 to 800).
    const float target = 7.0f * styleBrightness( style );
    float       rw[8], rs = 0.0f;
    for ( int r = 0; r < 8; ++r )
    {
        const float d = ( static_cast<float>( r ) - target ) / 2.0f;
        rw[r] = std::exp( -0.5f * d * d );
        rs += rw[r];
    }
    int   row = 7;
    float ra = 0.0f;
    for ( int r = 0; r < 8; ++r )
    {
        ra += rw[r] / rs;
        if ( x < ra )
        {
            row = r;
            break;
        }
    }
    return g * 64 + row * 8 + std::min( 7, static_cast<int>( v * 8.0f ) );
}

float styleBrightness( const float *style )
{
    static const float Bright[5] = { 0.65f, 0.55f, 0.45f, 0.6f,
                                     0.4f };   // Uplifting, Progressive, Dream House, Acid, Deep
    float              sw = 0.0f, b = 0.0f;
    for ( int k = 0; k < 5; ++k )
    {
        sw += std::max( 0.0f, style[k] );
        b += std::max( 0.0f, style[k] ) * Bright[k];
    }
    return sw > 0.0f ? b / sw : 0.5f;
}

int bankUnknownKeys( std::string *first )
{
    ParamStore p;
    int        bad = 0;
    for ( const bank::Bank &b : bank::banks() )
    {
        const std::string prefix = bank::prefixOf( b );
        auto              check = [&]( const std::string &key )
        {
            if ( p.find( prefix + key ) >= 0 ) return;
            if ( bad++ == 0 && first != nullptr ) *first = prefix + key;
        };
        for ( const bank::Group &g : b.m_groups )
        {
            for ( const bank::Knob &k : g.m_knobs ) check( k.m_key );
            for ( const bank::Mod &m : g.m_mods )
                for ( const bank::Knob &k : m.m_knobs )
                {
                    std::string key = k.m_key;
                    for ( char &c : key )
                        if ( c == '@' || c == '#' ) c = '1';
                    check( key );
                }
        }
    }
    return bad;
}

}   // namespace parh
