/**
 * @file Harmony.cpp
 * @brief The harmony of a track (Harmony.h).
 * @author Rene Weller
 */
#include "parh/compose/Harmony.h"
#include "parh/Dsp.h"
#include <algorithm>
#include <cmath>

namespace parh
{

namespace
{

/**
 * @brief The scale whose triads the chords are built from (Harmony.h).
 * @param[in] scale  the mode
 * @return the chords' scale
 */
int chordScale( int scale )
{
    switch ( static_cast<ScaleE>( scale ) )
    {
    case ScaleE::DORIAN: return static_cast<int>( ScaleE::DORIAN );
    case ScaleE::PHRYGIAN: return static_cast<int>( ScaleE::PHRYGIAN );
    case ScaleE::IONIAN: return static_cast<int>( ScaleE::IONIAN );
    default: return static_cast<int>( ScaleE::AEOLIAN );
    }
}

/** @brief The degrees of a progression in a major key: the same functions from the tonic (vi-IV-I-V and relatives). */
const int MajorDegrees[Progressions][4] = {
    { 5, 3, 0, 4 },   // vi-IV-I-V: the Anthem's pitches from the relative major
    { 0, 4, 5, 3 },   // I-V-vi-IV
    { 3, 4, 0, 0 },   // IV-V-I
    { 0, 5, 3, 4 },   // I-vi-IV-V
    { 5, 3, 4, 2 },   // vi-IV-V-iii
    { 5, 5, 3, 3 },   // vi-IV, two steps each
    { 5, 5, 3, 4 },   // vi-vi-IV-V
    { 5, 2, 3, 1 },   // vi-iii-IV-ii
    { 5, 0, 4, 3 },   // vi-I-V-IV
    { 3, 4, 5, 0 },   // IV-V-vi-I
    { 5, 4, 1, 3 },   // vi-V-ii-IV
    { 1, 3, 5, 4 },   // ii-IV-vi-V
};

/** @brief A loop's other pass: which of its four chords changes, and into which degree (minor, major). */
struct Turn
{
    int m_step;    ///< the chord of the loop, 0-based
    int m_minor;   ///< its degree in a minor key
    int m_major;   ///< its degree in a major key
};
/**
 * @brief The turns (23.12.2026): one chord gives way to one that shares its function -- the subdominant for the relative
 *        major or for the sixth, the relative major for the subdominant --, the loop's start and its way back stay.
 */
const Turn Turns[Progressions] = {
    { 2, 3, 1 },   // i-VI-iv-VII; vi-IV-ii-V
    { 2, 3, 2 },   // i-VII-iv-VII; I-V-iii-IV
    { 0, 3, 1 },   // iv-VII-i; ii-V-I
    { 1, 2, 2 },   // i-III-VI-VII; I-iii-IV-V
    { 1, 3, 1 },   // i-iv-VII-v; vi-ii-V-iii
    { 3, 6, 4 },   // i-i-VI-VII; vi-vi-IV-V
    { 1, 2, 0 },   // i-III-VI-VII; vi-I-IV-V
    { 3, 6, 4 },   // i-v-VI-VII; vi-iii-IV-V
    { 3, 3, 1 },   // i-III-VII-iv; vi-I-V-ii
    { 3, 4, 2 },   // VI-VII-i-v; IV-V-vi-iii
    { 2, 2, 0 },   // i-VII-III-VI; vi-V-I-IV
    { 3, 4, 2 },   // iv-VI-i-v; ii-IV-vi-iii
};

/** @brief A loop's shape: which of its four chords stands in each of eight units, and after how many it comes round. */
struct Shape
{
    int m_step[8];   ///< the chord of the loop, 0-based, in each unit
    int m_units;     ///< the units of one pass (4 or 8)
    int m_absent;    ///< the chord this shape holds back (-1: none); the turn brings it
};
/** @brief The shapes, in the order of LoopShapeE. */
const Shape Shapes[LoopShapes] = {
    { { 0, 1, 2, 3, 0, 1, 2, 3 }, 4, -1 },   // even
    { { 0, 0, 2, 3, 0, 0, 2, 3 }, 4, 1 },    // held
    { { 0, 1, 1, 3, 0, 1, 1, 3 }, 4, 2 },    // middle
    { { 0, 1, 3, 3, 0, 1, 3, 3 }, 4, 2 },    // late
    { { 0, 0, 1, 1, 2, 2, 3, 3 }, 8, -1 },   // broad
    { { 0, 0, 0, 1, 2, 2, 2, 3 }, 8, -1 },   // pedal
    { { 0, 1, 1, 1, 2, 3, 3, 3 }, 8, -1 },   // short
};

/**
 * @brief The first bar of the first break or breakdown of @p plan, where the loop opens, bar 80 at the latest (a bar, not a
 *        share of the length: a performer's "now" changes the length and must not touch what has been played).
 * @param[in] plan  the plan
 * @return the bar
 */
int openingEnd( const Plan &plan )
{
    const int most = std::min( 80, plan.m_bars );
    for ( size_t i = 1; i < plan.m_sections.size(); ++i )
        if ( plan.m_sections[i].m_kind == SectionKindE::BREAK || plan.m_sections[i].m_kind == SectionKindE::BREAKDOWN )
            return std::min( most, static_cast<int>( plan.m_sections[i].m_beat / 4.0 ) );
    return most;
}

}   // namespace

int Harmony::bassPc( int bar ) const
{
    if ( !pedalAt( bar ) ) return pc( bar, 0 );
    const size_t b = static_cast<size_t>( std::clamp( bar, 0, static_cast<int>( m_shift.size() ) - 1 ) );
    return ( ( m_key + m_shift[b] ) % 12 + 12 ) % 12;
}

int Harmony::pc( int bar, int i ) const
{
    const size_t b = static_cast<size_t>( std::clamp( bar, 0, static_cast<int>( m_bars.size() ) - 1 ) );
    return ( ( m_key + m_shift[b] + m_bars[b].m_tones[i] ) % 12 + 12 ) % 12;
}

void drawKey( const StyleProfile &prof, Rng &r, int &key, int &scale )
{
    // Tonics weighted towards D .. A (Dok. 4), A and F the workhorses -- only a little (26.12.2026, 0.6 .. 1.4 before): over
    // 1500 annotated dance tracks lie nearly even on the twelve (Faraldo, Gomez, Jorda and Herrera 2016).
    static const float Tonic[12] = { 0.85f, 0.85f, 1.0f, 0.95f, 1.0f, 1.2f, 1.0f, 1.0f, 0.95f, 1.2f, 0.9f, 0.85f };
    key = drawWeighted( Tonic, 12, r.uniform() );
    if ( r.uniform() >= prof.m_minor )
    {
        scale = static_cast<int>( ScaleE::IONIAN );
        return;
    }
    std::array<float, static_cast<int>( ScaleE::COUNT )> w = prof.m_scales;
    w[static_cast<size_t>( ScaleE::IONIAN )] = 0.0f;
    scale = drawWeighted( w.data(), static_cast<int>( w.size() ), r.uniform() );
}

Chord chordOn( int scale, int degree, bool majorFive )
{
    const ScaleDef &sc = scaleDef( chordScale( scale ) );
    Chord           c;
    c.m_degree = ( ( degree % 7 ) + 7 ) % 7;
    for ( int k = 0; k < 3; ++k )
    {
        const int idx = c.m_degree + 2 * k;
        c.m_tones[k] = sc.m_steps[idx % 7] + 12 * ( idx / 7 );
    }
    // No diminished triad (03.12.2026): the progressions' VI in Dorian and v in Phrygian were the mode's own vi and
    // v, diminished -- a pad held two bars on B D F in D Dorian, its tritone at the bottom (harmony_check: 11 s a
    // minute of tritones over the lowest note, Progressive seed 3). The triad a third below shares two of its tones and is
    // major, the mode's own as well: Dorian's IV (G B D for B D F), Phrygian's III.
    if ( c.m_tones[2] - c.m_tones[0] == 6 ) return chordOn( scale, c.m_degree - 2, majorFive );
    // Harmonic minor's major V (its raised seventh as the third of v).
    if ( majorFive && c.m_degree == 4 && chordScale( scale ) == static_cast<int>( ScaleE::AEOLIAN ) ) c.m_tones[1] += 1;
    return c;
}

Harmony composeHarmony( const Plan &plan, const StyleProfile &prof, int key, int scale, uint64_t seed )
{
    Rng r;
    r.seed( seed );
    Harmony h;
    h.m_key = key;
    h.m_scale = scale;
    h.m_progression = drawWeighted( prof.m_progressions.data(), Progressions, r.uniform() );
    if ( h.m_progression == static_cast<int>( ProgressionE::LIFT ) )
        h.m_progression = static_cast<int>( ProgressionE::ANTHEM );
    // The breakdown's progression: the same, or the melancholic one (the piano's), now and then.
    int        breakProg = r.uniform() < 0.3f ? static_cast<int>( ProgressionE::MELANCHOLY ) : h.m_progression;
    const bool major = scale == static_cast<int>( ScaleE::IONIAN );
    const bool acid = prof.m_barsPerChord >= 16;
    auto       degreeOf = [&]( int prog, int step )
    { return major ? MajorDegrees[prog][step % 4] : ProgressionDegrees[prog][step % 4]; };
    // The loop's shape, and the breakdown's own loop in one track of six more (25.12.2026).
    Rng g;
    g.seed( mixSeed( seed, 0x53484150ull ) );   // "SHAP"
    h.m_shape = acid ? 0 : drawWeighted( prof.m_shapes.data(), LoopShapes, g.uniform() );
    const Shape &shape = Shapes[h.m_shape];
    // A chord lasts twice as long in some of the tracks: of the real pieces' four-bar groups 17 in 100 hold two chords for
    // two bars each, 7 have four chords, and at 136 to 150 BPM the root changes in one bar of three.
    h.m_unit = std::max( 1, prof.m_barsPerChord ) * ( g.uniform() < prof.m_slow ? 2 : 1 );
    h.m_pass = shape.m_units * h.m_unit;
    if ( breakProg == h.m_progression && g.uniform() < 0.25f )
    {
        breakProg = drawWeighted( prof.m_progressions.data(), Progressions, g.uniform() );
        if ( breakProg == static_cast<int>( ProgressionE::LIFT ) ) breakProg = h.m_progression;
    }
    h.m_bars.assign( static_cast<size_t>( plan.m_bars ), Chord{} );
    h.m_shift.assign( static_cast<size_t>( plan.m_bars ), 0 );
    // Acid's static harmony: i, then a fourth or a fifth away, every 16 bars (Dok. 4).
    static const int AcidMoves[2][4] = { { 0, 0, 3, 0 }, { 0, 4, 0, 3 } };
    const int        acidMoves = r.below( 2 );
    for ( size_t si = 0; si < plan.m_sections.size(); ++si )
    {
        const Section &s = plan.m_sections[si];
        const int      start = static_cast<int>( s.m_beat / 4.0 ), n = static_cast<int>( s.m_length / 4.0 );
        const bool     breakdown = s.m_kind == SectionKindE::BREAKDOWN || s.m_kind == SectionKindE::BREAK;
        bool           theme = false;
        for ( int b = 0; b < n; ++b )
        {
            // The slower chords and the melancholic loop are the pads' alone (23.12.2026): where the theme plays it
            // stands on the drop's own loop, so the tune the breakdown sings is the one the drop brings back.
            // (From its first bar on to the section's end: where it rests for eight bars, its chords go on.)
            theme = theme || ( breakdown && plan.at( start + b, LayerE::LEAD ) == LayerStateE::ON );
            const int  per = breakdown && !theme ? std::max( h.m_unit, prof.m_barsPerChordBreak ) : h.m_unit;
            const int  prog = s.m_kind == SectionKindE::BREAKDOWN && !theme ? breakProg : h.m_progression;
            Chord      c;
            if ( acid )
                c = chordOn( scale, AcidMoves[acidMoves][( ( start + b ) / 16 ) % 4] );
            else
                c = chordOn( scale, degreeOf( prog, breakdown && !theme ? b / per : shape.m_step[( b / per ) % 8] ),
                             breakdown && prog == static_cast<int>( ProgressionE::TENSION ) &&
                                 scale == static_cast<int>( ScaleE::HARMONIC_MINOR ) );
            h.m_bars[static_cast<size_t>( start + b )] = c;
        }
    }
    // The opening (25.12.2026). In 152 whole trance pieces the bass changes its root in one bar of ten in the first eighth
    // and in four of ten from the third on: the pieces open on the tonic, and the loop comes with the theme. Ours played
    // the loop from the first bar to the last, so nothing was left to open. Now the tonic holds up to the first break -- the
    // chords with it, the loop's last chord at the end of every sixteen bars in half of them, or the bass alone, where
    // no chord of the loop grinds on it.
    if ( !acid && g.uniform() < prof.m_home )
    {
        bool clean = true;
        for ( int k = 0; k < 4; ++k )
            for ( int tone : chordOn( scale, degreeOf( h.m_progression, k ) ).m_tones )
                clean = clean && tone % 12 != 1 && tone % 12 != 11;
        h.m_openBar = openingEnd( plan );
        h.m_pedal = clean && g.uniform() < 0.4f;
        const bool  door = g.uniform() < 0.5f;
        const Chord home = chordOn( scale, major ? ( degreeOf( h.m_progression, 0 ) == 5 ? 5 : 0 ) : 0 );
        const Chord last = chordOn( scale, major ? 4 : 6 );
        if ( h.m_pedal && major && home.m_degree == 5 ) h.m_pedal = false;
        for ( int b = 0; b < h.m_openBar && !h.m_pedal; ++b )
            h.m_bars[static_cast<size_t>( b )] = door && b % 16 >= 14 ? last : home;
    }
    // The turn (23.12.2026): the loop is learnt up to the main drop; from there on every second pass changes one chord, and
    // the theme's tones that lose theirs move with it. One loop from the first bar to the last was what made the long
    // tracks stand still. A fifth of the tracks keep it. Where a chord of the pass would come twice in a row (Dorian's
    // sixth is its fourth, chordOn), the pass stays.
    Rng t;
    t.seed( mixSeed( seed, 0x7475726Eull ) );
    if ( !acid && plan.m_mainDrop >= 0 && t.uniform() < 0.8f )
    {
        const size_t md = static_cast<size_t>( plan.m_mainDrop );
        bool         earlier = false;
        for ( size_t si = 0; si < md; ++si ) earlier = earlier || plan.m_sections[si].m_kind == SectionKindE::DROP;
        const Section &main = plan.m_sections[md];
        const int      from = static_cast<int>( ( main.m_beat + ( earlier ? 0.0 : 0.5 * main.m_length ) ) / 4.0 );
        const int      per = h.m_unit;
        // A shape that holds a chord back brings it as its turn: the pass with all four chords (25.12.2026).
        const Turn &turn = Turns[h.m_progression];
        const int   step = shape.m_absent >= 0 ? shape.m_absent : turn.m_step;
        const Chord other = shape.m_absent >= 0 ? chordOn( scale, degreeOf( h.m_progression, shape.m_absent ) )
                                                : chordOn( scale, major ? turn.m_major : turn.m_minor );
        auto        loop = [&]( int at ) { return chordOn( scale, degreeOf( h.m_progression, at ) ).m_degree; };
        const bool  twice = other.m_degree == loop( step + 1 ) || other.m_degree == loop( step + 3 );
        // The answer instead of the turn (AnswerE): at least three of its four chords differ from the loop's in their
        // place, it neither opens nor closes on the chord the loop closes or opens on, and no chord follows itself.
        Rng a;
        a.seed( mixSeed( seed, 0x414E5357ull ) );   // "ANSW"
        std::array<Chord, 4> answer{};
        if ( a.uniform() < prof.m_answer )
        {
            const float way = a.uniform();
            for ( int k = 0; k < 16 && h.m_answer == 0; ++k )
            {
                const AnswerE kind =
                    k == 0 && way < 0.35f ? AnswerE::ROTATE : ( way < 0.65f ? AnswerE::RETURN : AnswerE::OTHER );
                const int q = drawWeighted( prof.m_progressions.data(), Progressions, a.uniform() );
                for ( int i = 0; i < 4; ++i )
                    answer[static_cast<size_t>( i )] =
                        kind == AnswerE::ROTATE ? chordOn( scale, degreeOf( h.m_progression, i < 3 ? i + 1 : 1 ) )
                        : kind == AnswerE::RETURN && i >= 2
                            ? chordOn( scale, degreeOf( h.m_progression, i - 2 ) )
                            : chordOn( scale, degreeOf( q, kind == AnswerE::RETURN ? i + 1 : i ) );
                int  same = 0;
                bool fits = answer[0].m_degree != loop( 3 ) && answer[3].m_degree != loop( 0 );
                for ( int i = 0; i < 4; ++i )
                {
                    same += answer[static_cast<size_t>( i )].m_degree == loop( i );
                    fits = fits && ( i == 0 || answer[static_cast<size_t>( i )].m_degree !=
                                                   answer[static_cast<size_t>( i - 1 )].m_degree );
                }
                if ( fits && same <= 1 ) h.m_answer = static_cast<int>( kind );
            }
        }
        for ( size_t si = md; si < plan.m_sections.size() && ( !twice || h.m_answer != 0 ); ++si )
        {
            const Section &s = plan.m_sections[si];
            if ( s.m_kind == SectionKindE::BREAKDOWN || s.m_kind == SectionKindE::BREAK ) continue;
            const int start = static_cast<int>( s.m_beat / 4.0 ), n = static_cast<int>( s.m_length / 4.0 );
            for ( int b = 0; b < n; ++b )
            {
                const int unit = b / per;
                if ( start + b < from || ( unit / shape.m_units ) % 2 == 0 ) continue;
                if ( h.m_answer != 0 )
                {
                    h.m_bars[static_cast<size_t>( start + b )] = answer[static_cast<size_t>( shape.m_step[unit % 8] )];
                    if ( h.m_turnBar < 0 ) h.m_turnBar = start + b;
                    continue;
                }
                if ( ( shape.m_units == 4 ? unit % 4 : shape.m_step[unit % 8] ) != step ) continue;
                h.m_bars[static_cast<size_t>( start + b )] = other;
                if ( h.m_turnBar < 0 ) h.m_turnBar = start + b;
            }
        }
    }
    // The lift: the last two bars before every drop hold VII (in major: V), the drop resolves to i.
    for ( size_t si = 0; si < plan.m_sections.size(); ++si )
    {
        if ( plan.m_sections[si].m_kind != SectionKindE::DROP || si == 0 || acid ) continue;
        const int drop = static_cast<int>( plan.m_sections[si].m_beat / 4.0 );
        for ( int b = std::max( 0, drop - 2 ); b < drop; ++b )
            h.m_bars[static_cast<size_t>( b )] = chordOn( scale, major ? 4 : 6 );
        h.m_bars[static_cast<size_t>( drop )] = chordOn( scale, degreeOf( h.m_progression, 0 ) );
    }
    // The Cinematic key change: a minor third up from the section after the second breakdown or break.
    if ( !acid && r.uniform() < prof.m_keyChange )
    {
        int breaks = 0;
        for ( size_t si = 0; si < plan.m_sections.size(); ++si )
        {
            const SectionKindE k = plan.m_sections[si].m_kind;
            if ( k == SectionKindE::BREAK || k == SectionKindE::BREAKDOWN ) ++breaks;
            if ( breaks >= 2 && k == SectionKindE::DROP )
            {
                h.m_changeBar = static_cast<int>( plan.m_sections[si].m_beat / 4.0 );
                break;
            }
        }
        if ( h.m_changeBar >= 0 )
            for ( int b = h.m_changeBar; b < plan.m_bars; ++b ) h.m_shift[static_cast<size_t>( b )] = 3;
    }
    return h;
}

int atOrAbove( int pc, int floor )
{
    int p = floor - ( ( floor - pc ) % 12 + 12 ) % 12;
    if ( p < floor ) p += 12;
    return p;
}

std::array<int, 4> voicePad( const Harmony &h, int bar, const std::array<int, 4> &prev, bool first, int under,
                             int centre )
{
    // Every open position of the chord around the centre; there are about a hundred.
    std::vector<int> tones;
    for ( int p = std::max( centre - 12, PadLowest ); p <= centre + 20; ++p )
        for ( int i = 0; i < 3; ++i )
            if ( ( p % 12 + 12 ) % 12 == h.pc( bar, i ) )
            {
                tones.push_back( p );
                break;
            }
    const int          third = h.pc( bar, 1 ), n = static_cast<int>( tones.size() );
    std::array<int, 4> best{ tones[0], tones[1], tones[2], tones[3] };
    double             bestCost = 1e30;
    // What two tones cost that stand close where close tones beat: a third with its lower tone under F3, a second under G#3
    // (under a bass that stays); a little a fourth or a fifth under C3, which the bass has already.
    auto rough = []( int lower, int upper )
    {
        const int d = upper - lower;
        if ( ( d == 3 || d == 4 ) && lower < 53 ) return 40.0;
        if ( ( d == 1 || d == 2 ) && lower < 56 ) return 20.0;
        return ( d == 5 || d == 7 ) && lower < 48 ? 1.0 : 0.0;
    };
    for ( int a = 0; a < n; ++a )
        for ( int b = a + 1; b < n; ++b )
            for ( int c = b + 1; c < n; ++c )
                for ( int d = c + 1; d < n; ++d )
                {
                    const std::array<int, 4> v{ tones[static_cast<size_t>( a )], tones[static_cast<size_t>( b )],
                                                tones[static_cast<size_t>( c )], tones[static_cast<size_t>( d )] };
                    const int                width = v[3] - v[0];
                    if ( v[0] % 12 == third || v[0] >= centre || width < 15 || width > 24 ) continue;
                    int    has = 0, thirds = 0, inTenor = 0, sum = 0;
                    double cost = 0.0;
                    for ( size_t k = 0; k < 4; ++k )
                    {
                        for ( int i = 0; i < 3; ++i )
                            if ( v[k] % 12 == h.pc( bar, i ) ) has |= 1 << i;
                        thirds += v[k] % 12 == third;
                        inTenor += v[k] >= 48 && v[k] < 60;
                        sum += v[k];
                        if ( !first ) cost += std::abs( v[k] - prev[k] );
                        if ( under > 0 )
                            cost += v[k] == under ? 4.0 : rough( std::min( under, v[k] ), std::max( under, v[k] ) );
                        for ( size_t q = 0; q < k; ++q ) cost += rough( v[q], v[k] );
                    }
                    if ( has != 7 ) continue;
                    // (C3 to B3 is where the bass's octaves, the arp's and the lead's lowest tones are as well: one voice there.)
                    cost += 5.0 * std::fabs( 0.25 * sum - centre ) + 4.0 * std::max( 0, inTenor - 1 ) +
                            3.0 * std::max( 0, thirds - 1 );
                    if ( cost < bestCost )
                    {
                        bestCost = cost;
                        best = v;
                    }
                }
    return best;
}

}   // namespace parh
