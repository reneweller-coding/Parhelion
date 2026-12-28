/**
 * @file Melody.cpp
 * @brief The melodic voices (Melody.h).
 * @author Rene Weller
 */
#include "parh/compose/Melody.h"
#include "parh/compose/Corpus.h"
#include "parh/compose/Memo.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>

namespace parh
{

bool MelodyContext::silent( double beat, PartE part ) const
{
    for ( const Vacuum &v : m_plan->m_vacuums )
    {
        if ( beat < 4.0 * v.m_bar + v.m_from - 1e-9 || beat >= 4.0 * ( v.m_bar + 1 ) ) continue;
        const bool kick = part == PartE::KICK || part == PartE::GHOST;
        return !( v.m_kickOn4 && kick && std::fabs( beat - ( 4.0 * v.m_bar + 3.0 ) ) < 1e-9 );
    }
    return false;
}

void MelodyContext::note( double beat, double len, PartE part, int pitch, float velocity, int shift, bool accent,
                          bool slide ) const
{
    if ( silent( beat, part ) ) return;
    // A note that would ring into a vacuum ends where it starts.
    for ( const Vacuum &vac : m_plan->m_vacuums )
    {
        const double v0 = 4.0 * vac.m_bar + vac.m_from;
        if ( beat < v0 && beat + len > v0 ) len = std::max( 0.05, v0 - beat );
    }
    const uint64_t h = mixSeed( mixSeed( m_velSeed, static_cast<uint64_t>( std::llround( beat * 960.0 ) ) ),
                                static_cast<uint64_t>( static_cast<int>( part ) * 128 + std::clamp( pitch, 0, 127 ) ) );
    const float    u = static_cast<float>( ( h >> 40 ) * ( 1.0 / 16777216.0 ) ) * 2.0f - 1.0f;
    const float    v = m_humanize > 0.0f ? clampv( velocity * ( 1.0f + m_humanize * u ), 0.05f, 1.0f ) : velocity;
    m_score->m_notes.push_back( NoteEvent{ beat, len, part, std::clamp( pitch, 0, 127 ), v, shift, accent, slide } );
}

namespace
{

/**
 * @brief The seven degrees the corpus lines are drawn on: the mode for Aeolian, Dorian and Phrygian; Aeolian for harmonic
 *        minor (its raised seventh comes with the major V, see scaleAt) and the pentatonic (five of its seven); in a major
 *        key Aeolian from the relative minor's tonic, where the corpus counts its major lines.
 */
struct StepFrame
{
    int      m_tonicPc = 9;    ///< the (relative) minor tonic's pitch class
    ScaleDef m_scale{};        ///< its degrees
    bool     m_pent = false;   ///< the minor pentatonic: the second and the sixth degree left out
};

/**
 * @brief The scale the melody's steps run in for harmony @p h: its own minor or Aeolian, the tonic, the pentatonic.
 * @param[in] h  the harmony
 * @return the steps' frame
 */
StepFrame frameOf( const Harmony &h )
{
    StepFrame  f;
    const bool major = h.m_scale == static_cast<int>( ScaleE::IONIAN );
    const bool own = h.m_scale == static_cast<int>( ScaleE::AEOLIAN ) ||
                     h.m_scale == static_cast<int>( ScaleE::DORIAN ) ||
                     h.m_scale == static_cast<int>( ScaleE::PHRYGIAN );
    f.m_tonicPc = major ? ( h.m_key + 9 ) % 12 : h.m_key;
    f.m_scale = scaleDef( own ? h.m_scale : static_cast<int>( ScaleE::AEOLIAN ) );
    f.m_pent = h.m_scale == static_cast<int>( ScaleE::MINOR_PENTATONIC );
    return f;
}

/**
 * @brief @p bar kept inside the harmony.
 * @param[in] h    the harmony
 * @param[in] bar  the bar
 * @return the bar inside the harmony
 */
int clampBar( const Harmony &h, int bar )
{
    return std::clamp( bar, 0, static_cast<int>( h.m_bars.size() ) - 1 );
}

/**
 * @brief The frame's degrees at @p bar: a chord tone the mode lacks (harmonic minor's major V) replaces the degree a
 *         semitone from it.
 * @param[in] f    the frame
 * @param[in] h    the harmony
 * @param[in] bar  the bar
 * @return the degrees
 */
ScaleDef scaleAt( const StepFrame &f, const Harmony &h, int bar )
{
    ScaleDef  s = f.m_scale;
    const int shift = h.m_shift[static_cast<size_t>( clampBar( h, bar ) )];
    for ( int i = 0; i < 3; ++i )
    {
        const int rel = ( ( h.pc( bar, i ) - f.m_tonicPc - shift ) % 12 + 12 ) % 12;
        if ( std::find( s.m_steps, s.m_steps + 7, rel ) != s.m_steps + 7 ) continue;
        for ( int d = 0; d < 7; ++d )
            if ( std::abs( s.m_steps[d] - rel ) == 1 )
            {
                s.m_steps[d] = rel;
                break;
            }
    }
    return s;
}

/**
 * @brief The pitch of step index @p idx (index 7 is the tonic at @p base) in the degrees @p s.
 * @param[in] idx   the step index
 * @param[in] base  the tonic's note
 * @param[in] s     the degrees
 * @return the MIDI note
 */
int stepPitch( int idx, int base, const ScaleDef &s )
{
    const int st = idx + CorpusStepMin;
    const int o = st >= 0 ? st / 7 : -( ( -st + 6 ) / 7 );
    return base + 12 * o + s.m_steps[st - 7 * o];
}

/**
 * @brief The degree (0 .. 6) of step index @p idx.
 * @param[in] idx  the step index
 * @return the degree, 0..6
 */
int degreeOf( int idx )
{
    return ( ( idx + CorpusStepMin ) % 7 + 7 ) % 7;
}

/**
 * @brief Whether @p pitch is a tone of the chord at @p bar.
 * @param[in] h      the harmony
 * @param[in] bar    the bar
 * @param[in] pitch  the MIDI note
 * @return true for a chord tone
 */
bool chordHas( const Harmony &h, int bar, int pitch )
{
    const int pc = ( pitch % 12 + 12 ) % 12;
    return pc == h.pc( bar, 0 ) || pc == h.pc( bar, 1 ) || pc == h.pc( bar, 2 );
}

/**
 * @brief The scale's tone next above @p pitch at @p bar: the frame's degrees there (the major V's leading tone and the
 *        key change included), the pentatonic's five only.
 * @param[in] h      the harmony
 * @param[in] bar    the bar
 * @param[in] pitch  the MIDI note
 * @return the MIDI note of the next scale tone above
 * @author Rene Weller
 */
int scaleAbove( const Harmony &h, int bar, int pitch )
{
    const StepFrame f = frameOf( h );
    const ScaleDef  s = scaleAt( f, h, bar );
    const int       tonic = f.m_tonicPc + h.m_shift[static_cast<size_t>( clampBar( h, bar ) )];
    for ( int p = pitch + 1; p <= pitch + 4; ++p )
    {
        const int rel = ( ( p - tonic ) % 12 + 12 ) % 12;
        for ( int d = 0; d < 7; ++d )
            if ( s.m_steps[d] == rel && !( f.m_pent && ( d == 1 || d == 5 ) ) ) return p;
    }
    return pitch + 2;
}

/** @brief One motif: onsets in sixteenths over two bars, lengths in sixteenths, step indices. */
struct Motif
{
    std::vector<int> m_on;      ///< onsets in sixteenths over two bars
    std::vector<int> m_len;     ///< lengths in sixteenths
    std::vector<int> m_steps;   ///< step indices
};

/**
 * @brief How good a motif is by the rules of Dok. 4 (higher is better).
 * @param[in] m       the motif
 * @param[in] anthem  true for an anthem
 * @return the score
 */
double motifScore( const Motif &m, bool anthem )
{
    if ( m.m_steps.size() < 3 ) return -1e9;
    int  lo = 99, hi = -99, distinct = 0, stepwise = 0, leaps = 0, droning = 0, run = 0;
    bool seen[CorpusAlpha] = {};
    for ( size_t k = 0; k < m.m_steps.size(); ++k )
    {
        lo = std::min( lo, m.m_steps[k] );
        hi = std::max( hi, m.m_steps[k] );
        if ( !seen[m.m_steps[k]] )
        {
            seen[m.m_steps[k]] = true;
            ++distinct;
        }
        if ( k > 0 )
        {
            const int d = std::abs( m.m_steps[k] - m.m_steps[k - 1] );
            stepwise += d == 1;
            leaps += d >= 3;
            run = d == 0 ? run + 1 : 0;
            if ( run >= 2 ) ++droning;
        }
    }
    // Ten semitones is the median of 471 transcribed trance melodies, half of them between eight and thirteen (24.12.2026).
    double s = -std::fabs( ( hi - lo ) - 6.0 ) * 0.6 - std::max( 0, hi - lo - 7 ) * 1.0;
    s += std::min( distinct, 5 ) * 0.8;      // enough different tones to be a melody
    s -= droning * ( anthem ? 4.0 : 1.5 );   // no droning on one tone
    // Of the intervals of those melodies a third are steps and a fifth leaps of a fourth or more (a third counted as a step
    // here until then, and two in five were leaps).
    const double moves = static_cast<double>( m.m_steps.size() - 1 );
    s += 6.0 * std::min( stepwise / moves, 0.45 ) - 8.0 * std::max( 0.0, leaps / moves - 0.12 );
    if ( anthem && m.m_steps[1] - m.m_steps[0] >= 3 ) s += 1.0;                     // the leap at the start
    if ( anthem && m.m_steps.back() < m.m_steps[m.m_steps.size() / 2] ) s += 1.0;   // the walk down to the end
    return s;
}

/** @brief Half a bar of an anthem's rhythm: its onsets in sixteenths and how often it is drawn. */
struct AnthemHalf
{
    std::vector<int> m_on;   ///< the onsets, 0..7
    float            m_w;    ///< its weight
};

/** @brief The halves a bar of an anthem is made of; the last three set in off the beat and never open a bar. */
const std::vector<AnthemHalf> AnthemHalves = {
    { { 0, 4 }, 3.0f },    { { 0, 6 }, 3.0f },    { { 0, 4, 6 }, 3.0f }, { { 0, 3, 6 }, 3.0f },
    { { 0, 2, 4 }, 2.0f }, { { 0, 2, 6 }, 2.0f }, { { 0, 3 }, 1.0f },    { { 0, 2, 4, 6 }, 1.5f },
    { { 0 }, 1.0f },       { { 2, 6 }, 1.5f },    { { 2, 4, 6 }, 1.5f }, { { 4, 6 }, 1.0f },
};
constexpr size_t AnthemOffBeat = 3;   ///< how many of them set in off the beat

/** @brief The halves an anthem's two bars end with: a long note, or two. */
const std::vector<AnthemHalf> AnthemEnds = { { { 0 }, 4.0f }, { { 0, 4 }, 3.0f }, { { 0, 6 }, 1.0f }, { { 2 }, 1.0f } };

/**
 * @brief The rhythm of an anthem's motif, two bars (24.12.2026): a bar of two halves, then its first half again and an end
 *        to rest on, or the whole bar again. Six written ones were drawn from until then, and of sixteen tracks a dozen
 *        shared a rhythm with another; sixteen transcribed trance melodies have fourteen or fifteen different ones.
 * @param[in,out] r  the stream
 * @return the onsets in sixteenths, the first on 0
 */
std::vector<int> anthemRhythm( Rng &r )
{
    auto draw = [&]( const std::vector<AnthemHalf> &from, size_t count )
    {
        float all = 0.0f;
        for ( size_t k = 0; k < count; ++k ) all += from[k].m_w;
        float  u = r.uniform() * all;
        size_t k = 0;
        while ( k + 1 < count && u >= from[k].m_w ) u -= from[k++].m_w;
        return from[k].m_on;
    };
    for ( ;; )
    {
        const std::vector<int> head = draw( AnthemHalves, AnthemHalves.size() - AnthemOffBeat );
        const std::vector<int> tail = draw( AnthemHalves, AnthemHalves.size() );
        const std::vector<int> again =
            r.uniform() < 0.8f ? head : draw( AnthemHalves, AnthemHalves.size() - AnthemOffBeat );
        const std::vector<int> end = r.uniform() < 0.75f ? draw( AnthemEnds, AnthemEnds.size() ) : tail;
        const size_t           bar = head.size() + tail.size(), all = bar + again.size() + end.size();
        if ( bar < 3 || bar > 7 || all < 7 || all > 12 ) continue;
        std::vector<int> on;
        int              at = 0;
        for ( const std::vector<int> *half : { &head, &tail, &again, &end } )
        {
            for ( const int s : *half ) on.push_back( at + s );
            at += 8;
        }
        return on;
    }
}

/**
 * @brief The lead once, from its two streams (writeLead draws again on a memorisation hit).
 * @param[in] c          the melody's context
 * @param[in] motifSeed  the stream motif
 * @param[in] leadSeed   the stream lead
 */
void writeLeadOnce( const MelodyContext &c, uint64_t motifSeed, uint64_t leadSeed )
{
    const Plan    &plan = *c.m_plan;
    const Harmony &h = *c.m_harmony;
    Rng            r, rl;   // the motif's, the versions'
    r.seed( motifSeed );
    rl.seed( leadSeed );
    const StepModel &model = corpusModel( c.m_piano ? CorpusRoleIdE::PIANO : CorpusRoleIdE::LEAD );
    const StepFrame  f = frameOf( h );
    // The kind: the anthem motif (long notes) or the sixteenth riff of the EMP melodies; the piano plays its corpus's
    // eighths, legato.
    const bool anthem = !c.m_piano && r.uniform() < c.m_anthemShare;
    const bool pent =
        f.m_pent || ( !c.m_piano && h.m_scale != static_cast<int>( ScaleE::IONIAN ) && r.uniform() < 0.4f );
    // The register: the tonic from E3 (the piano's from C4) is index 7; the line from a third under it to a tenth over.
    // (27.12.2026: from E4 until then, C#5 to D#5 on average; the lead tracks of 1491 trance transcriptions lie at D#4.)
    const int base = atOrAbove( f.m_tonicPc, c.m_piano ? 60 : LeadLowest );
    const int ceilingAll = c.m_piano ? 96 : 84;             // no note of a version over it
    int       lo = 5, hi = anthem || c.m_piano ? 17 : 15;   // (narrowed around A once it is chosen)
    // The phrase (24.12.2026): the same four bars said twice, the second time closed -- A A' A A'' -- or with an answer in
    // its third quarter, A A' B A''. And how it closes: on the tonic, on the fifth, or open, on the last chord.
    // (A new phrase in the third quarter: four tracks of ten until 25.12.2026, when a quarter of the four-bar phrases of 155
    // transcribed pieces turned out new and a tenth of ours.)
    const bool  answered = r.uniform() < 0.55f;
    const float close = r.uniform();
    const int   closing = close < 0.45f ? 0 : ( close < 0.7f ? 4 : -1 );

    auto drawRhythm = [&]( Motif &m )
    {
        m.m_on.clear();
        if ( anthem )
        {
            m.m_on = anthemRhythm( r );
        }
        else if ( c.m_piano )
        {
            // The piano corpus's chances per sixteenth over both bars.
            bool      prev = true;
            const int bars = r.uniform() < 0.7f ? 1 : 2;   // the second bar in the first one's rhythm, mostly
            for ( int s = 0; s < 16 * bars; ++s )
            {
                const bool on = s == 0 || r.uniform() < model.onset( s, prev );
                if ( on ) m.m_on.push_back( s );
                prev = on;
            }
            const size_t first = m.m_on.size();
            for ( size_t k = 0; bars == 1 && k < first; ++k ) m.m_on.push_back( m.m_on[k] + 16 );
        }
        else
        {
            // The riff: a cell of half a bar from the lead corpus's chances (four onsets at least), four times.
            std::vector<int> cell;
            while ( cell.size() < 4 )
            {
                cell.clear();
                bool prev = true;
                for ( int s = 0; s < 8; ++s )
                {
                    const bool on = s == 0 || r.uniform() < model.onset( s, prev ) * 0.9;
                    if ( on ) cell.push_back( s );
                    prev = on;
                }
            }
            // The four halves of its two bars (25.12.2026): the transcribed melodies have four different ones in a piece,
            // ours had the one cell four times over. In two riffs of three another one takes its last or its even halves:
            // the cell with a note more, a note less or its last note early.
            std::vector<int> other = cell;
            const float      way = r.uniform();
            const int        at = 1 + r.below( static_cast<int>( cell.size() ) - 1 );
            if ( way < 0.4f )
                other.erase( other.begin() + at );
            else if ( way < 0.7f )
            {
                std::vector<int> free;
                for ( int s = 1; s < 8; ++s )
                    if ( std::find( cell.begin(), cell.end(), s ) == cell.end() ) free.push_back( s );
                if ( !free.empty() ) other.push_back( free[static_cast<size_t>( at ) % free.size()] );
                std::sort( other.begin(), other.end() );
            }
            else if ( other.back() - 1 > other[other.size() - 2] )
                other.back() -= 1;
            const float form = r.uniform();
            const int   from = form < 0.34f ? 4 : 1;   // the cell alone; else in the fourth half, or in every other one
            for ( int q = 0; q < 4; ++q )
                for ( int s : q >= from && ( q == 3 || ( form > 0.72f && q == 1 ) ) ? other : cell )
                    m.m_on.push_back( 8 * q + s );
        }
        m.m_len.clear();
        for ( size_t k = 0; k < m.m_on.size(); ++k )
            m.m_len.push_back( ( k + 1 < m.m_on.size() ? m.m_on[k + 1] : 32 ) - m.m_on[k] );
    };
    // Whether note @p k of @p m may be @p step at @p bar (23.12.2026). A chord tone on beats 1 and 3, where it is held
    // for a beat, and at the end; on the other beats and for an eighth or more any tone of the scale that stands no
    // semitone from the chord (the fourth, the seventh: a melody, not a broken chord); in passing the whole scale. Until
    // then only the beats were asked, with chord tones alone: the tune was an arpeggio there, and a held note off the
    // beat ground on the pad (Dream House: 1000 beats in twelve tracks). A note held over the bar line fits both chords.
    auto fitsAt = [&]( const Motif &m, size_t k, int bar, int step )
    {
        const int  on = m.m_on[k], len = m.m_len[k];
        const bool held = len >= ( c.m_piano ? 1 : 2 ), last = k + 1 == m.m_on.size();
        // (The piano's sixteenth rings for an eighth.)
        for ( int at = on / 16; at <= ( held ? on + len - 1 : on ) / 16; ++at )
        {
            const int b = clampBar( h, bar + at );
            const int p = stepPitch( step, base, scaleAt( f, h, b ) ) + h.m_shift[static_cast<size_t>( b )];
            if ( chordHas( h, b, p ) ) continue;
            if ( on % 8 == 0 || last || ( held && len >= 4 ) ) return false;
            if ( ( on % 4 == 0 || held ) && ( chordHas( h, b, p - 1 ) || chordHas( h, b, p + 1 ) ) ) return false;
        }
        return true;
    };
    // Whether note @p k, passing, stands a semitone from the chord (allowed above, once in a while): one such sixteenth in
    // every cell of a riff rang against the pad for a fifth of the bar (Uplifting, seed 5: 7.7 % of the track).
    auto rubs = [&]( const Motif &m, size_t k, int bar, int step )
    {
        const int b = clampBar( h, bar + m.m_on[k] / 16 );
        const int p = stepPitch( step, base, scaleAt( f, h, b ) ) + h.m_shift[static_cast<size_t>( b )];
        return !chordHas( h, b, p ) && ( chordHas( h, b, p - 1 ) || chordHas( h, b, p + 1 ) );
    };
    // More than two of them in two bars: they are all drawn again.
    auto thin = [&]( const Motif &m, int bar, std::vector<int> &fixed )
    {
        std::vector<size_t> rubbing;
        for ( size_t k = 0; k < fixed.size(); ++k )
            if ( fixed[k] >= 0 && rubs( m, k, bar, fixed[k] ) ) rubbing.push_back( k );
        if ( rubbing.size() > 2 )
            for ( const size_t k : rubbing ) fixed[k] = -1;
    };
    // Whether note @p k of @p m may stay on @p step at @p bar when the motif is said again over other chords (24.12.2026):
    // wherever it does not grind on them. The tone is known by then, and a fourth or a ninth over the new chord is what a
    // repeated hook sounds like. Until then beats 1 and 3 asked for a chord tone, so every chord broke the hook: of the
    // half bars of a phrase one in five had been heard before in it, in the transcriptions one in two.
    auto staysAt = [&]( const Motif &m, size_t k, int bar, int step )
    {
        const int  on = m.m_on[k], len = m.m_len[k];
        const bool held = len >= ( c.m_piano ? 1 : 2 );
        if ( on % 4 != 0 && !held ) return true;
        for ( int at = on / 16; at <= ( held ? on + len - 1 : on ) / 16; ++at )
        {
            const int b = clampBar( h, bar + at );
            const int p = stepPitch( step, base, scaleAt( f, h, b ) ) + h.m_shift[static_cast<size_t>( b )];
            if ( !chordHas( h, b, p ) && ( chordHas( h, b, p - 1 ) || chordHas( h, b, p + 1 ) ) ) return false;
        }
        return true;
    };
    // Whether the phrase may close on @p step: the tonic or the fifth, as this track closes, where it does not grind.
    auto closes = [&]( const Motif &m, size_t k, int bar, int step )
    { return closing >= 0 && degreeOf( step ) == closing && staysAt( m, k, bar, step ); };
    auto closable = [&]( const Motif &m, size_t k, int bar )
    {
        for ( int step = lo; step <= hi; ++step )
            if ( closes( m, k, bar, step ) ) return true;
        return false;
    };
    // The steps under the constraints; @p fixed: a step per note that stays (-1: drawn), @p lift: the range moved up,
    // @p cadence: the last note closes the phrase.
    auto drawSteps =
        [&]( Rng &g, Motif &m, int bar, const std::vector<int> &fixed, int lift, bool cadence, int ceiling = 127 )
    {
        const int                                  n = static_cast<int>( m.m_on.size() );
        std::vector<std::array<bool, CorpusAlpha>> allowed( static_cast<size_t>( n ) );
        for ( int k = 0; k < n; ++k )
        {
            const int      b = clampBar( h, bar + m.m_on[static_cast<size_t>( k )] / 16 );
            const ScaleDef sc = scaleAt( f, h, b );
            const int      shift = h.m_shift[static_cast<size_t>( b )];
            for ( int s = 0; s < CorpusAlpha; ++s )
            {
                bool ok = s >= lo + lift && s <= hi + lift && stepPitch( s, base, sc ) + shift <= ceiling;
                if ( ok && pent ) ok = degreeOf( s ) != 1 && degreeOf( s ) != 5;
                if ( ok ) ok = fitsAt( m, static_cast<size_t>( k ), bar, s );
                if ( cadence && k == n - 1 && closes( m, static_cast<size_t>( k ), bar, s ) )
                    ok = s >= lo + lift && s <= hi + lift;
                else if ( cadence && k == n - 1 && closable( m, static_cast<size_t>( k ), bar ) )
                    ok = false;
                if ( k < static_cast<int>( fixed.size() ) && fixed[static_cast<size_t>( k )] >= 0 )
                    ok = s == fixed[static_cast<size_t>( k )];
                allowed[static_cast<size_t>( k )][static_cast<size_t>( s )] = ok;
            }
        }
        // The contour (Dok. 4): a leap up after the first note (a fourth to an octave), then down, stepwise; the riff
        // keeps the corpus's figures, only its widest leaps damped.
        auto shape = [&]( int i, int before, int prevStep, int s )
        {
            if ( prevStep < 0 ) return 1.0;
            const int d = s - prevStep;
            if ( c.m_piano ) return std::abs( d ) > 4 ? 0.1 : ( std::abs( d ) > 2 ? 0.35 : 1.3 );
            if ( !anthem ) return std::abs( d ) > 7 ? 0.3 : 1.0;
            if ( i == 1 ) return d >= 3 && d <= 5 ? 3.0 : d > 0 ? 1.0 : 0.3;
            if ( d == 0 && before == prevStep ) return 0.1;   // a third time the same tone: a drone, not a melody
            // A tone struck again is what one sings along to: .29 of the corpus's sparse leads' steps, .04 of ours.
            if ( std::abs( d ) <= 1 ) return d < 0 ? 2.4 : d == 0 ? 1.2 : 1.7;
            return std::abs( d ) == 2 ? 0.8 : ( std::abs( d ) <= 4 ? 0.25 : 0.05 );
        };
        auto weigh = [&]( int i, int before, int prevStep, int s )
        { return shape( i, before, prevStep, s ) * ( rubs( m, static_cast<size_t>( i ), bar, s ) ? 0.2 : 1.0 ); };
        return sampleConstrained( model, n, allowed, weigh, g, m.m_steps );
    };
    // A motif said again at @p bar (24.12.2026). Every bar of it moves as a whole, by as few steps as leave the fewest
    // notes grinding on the chords there -- none, where they all stay --, and a note that still grinds goes to the nearest
    // step that does not (-1: there is none, it is drawn again).
    auto fitting = [&]( const Motif &m, int bar )
    {
        std::vector<int> fixed( m.m_steps.size(), -1 );
        for ( int q = 0; q < 2; ++q )
        {
            int    move = 0;
            double least = 1e9;
            for ( const int t : { 0, -1, 1, -2, 2, -3, 3 } )
            {
                double cost = 0.45 * std::abs( t );
                for ( size_t k = 0; k < m.m_steps.size(); ++k )
                    if ( m.m_on[k] / 16 == q )
                    {
                        const int  step = m.m_steps[k] + t;
                        const bool off = step < 1 || step >= CorpusAlpha - 1 || step < lo - 1 || step > hi + 2;
                        cost += off ? 2.0 : ( staysAt( m, k, bar, step ) ? 0.0 : 1.0 );
                    }
                if ( cost < least - 1e-9 )
                {
                    least = cost;
                    move = t;
                }
            }
            for ( size_t k = 0; k < m.m_steps.size(); ++k )
            {
                if ( m.m_on[k] / 16 != q ) continue;
                for ( const int d : { 0, -1, 1, -2, 2 } )
                {
                    const int step = m.m_steps[k] + move + d;
                    if ( step < 0 || step >= CorpusAlpha || !staysAt( m, k, bar, step ) ) continue;
                    fixed[k] = step;
                    break;
                }
            }
        }
        thin( m, bar, fixed );
        return fixed;
    };
    // The motif's second bar begins as its first: the notes of its first half say the first bar's again.
    auto echoed = [&]( const Motif &m, int bar )
    {
        Motif e = m;
        for ( size_t k = 0; k < m.m_on.size(); ++k )
            if ( m.m_on[k] >= 16 && m.m_on[k] < 24 )
            {
                const auto it = std::find( m.m_on.begin(), m.m_on.end(), m.m_on[k] - 16 );
                if ( it != m.m_on.end() ) e.m_steps[k] = m.m_steps[static_cast<size_t>( it - m.m_on.begin() )];
            }
        const std::vector<int> moved = fitting( e, bar );
        std::vector<int>       fixed( m.m_steps );
        for ( size_t k = 0; k < m.m_on.size(); ++k )
            if ( m.m_on[k] >= 16 ) fixed[k] = m.m_on[k] < 24 ? moved[k] : -1;
        return fixed;
    };
    // The riff's repetition: every cell sounds the first one's steps, the last two notes of the second and the fourth
    // drawn again (and a tone on a beat whose chord has moved).
    const bool riff = !anthem && !c.m_piano;
    auto       repeatCells = [&]( const Motif &m, int bar )
    {
        std::vector<int> fixed( m.m_steps.size(), -1 );
        std::vector<int> first( 8, -1 );
        for ( size_t k = 0; k < m.m_on.size(); ++k )
            if ( m.m_on[k] < 8 ) first[static_cast<size_t>( m.m_on[k] )] = m.m_steps[k];
        for ( size_t k = 0; k < m.m_on.size(); ++k )
        {
            const int  q = m.m_on[k] / 8;
            const bool ending = k + 2 >= m.m_on.size() || m.m_on[k + 2] / 8 != q;   // the last two notes of the half
            if ( ( q == 1 || q == 3 ) && ending ) continue;
            const int st = first[static_cast<size_t>( m.m_on[k] % 8 )];
            if ( st >= 0 && fitsAt( m, k, bar, st ) ) fixed[k] = st;
        }
        thin( m, bar, fixed );
        return fixed;
    };
    // @p rhythm: whose rhythm the motif takes (null: its own).
    auto best = [&]( int bar, int lift, int tries, const Motif *rhythm )
    {
        Motif  out;
        double bestScore = -1e18;
        for ( int k = 0; k < tries; ++k )
        {
            Motif m;
            drawRhythm( m );
            if ( rhythm )
            {
                m.m_on = rhythm->m_on;
                m.m_len = rhythm->m_len;
            }
            if ( !drawSteps( r, m, bar, {}, lift, false ) ) continue;
            if ( riff && !drawSteps( r, m, bar, repeatCells( m, bar ), lift, false ) ) continue;
            if ( !riff && !drawSteps( r, m, bar, echoed( m, bar ), lift, false ) ) continue;
            const double s = motifScore( m, anthem );
            if ( s > bestScore )
            {
                bestScore = s;
                out = m;
            }
        }
        return out;
    };
    auto phrasePos = [&]( int bar )
    {
        const int sec = plan.sectionAt( bar );
        const int secStart =
            sec >= 0 ? static_cast<int>( plan.m_sections[static_cast<size_t>( sec )].m_beat / 4.0 ) : 0;
        return ( ( bar - secStart ) / 2 ) % 4;
    };
    // A over the chords where it is first heard, B where the first whole phrase reaches it.
    int barA = -1, barB = -1;
    for ( int bar = 0; bar < plan.m_bars; bar += 2 )
    {
        const LayerStateE st = plan.at( bar, LayerE::LEAD );
        if ( st == LayerStateE::OFF ) continue;
        if ( barA < 0 && ( phrasePos( bar ) == 0 || st == LayerStateE::FILTERED ) ) barA = bar;
        if ( barB < 0 && st == LayerStateE::ON && phrasePos( bar ) == 2 ) barB = bar;
    }
    if ( barA < 0 ) return;
    const Motif a = best( barA, 0, 16, nullptr );
    if ( a.m_steps.empty() ) return;
    // Everything that follows stays near A: a step under it, two over it, seven steps at least.
    const auto [low, high] = std::minmax_element( a.m_steps.begin(), a.m_steps.end() );
    lo = std::max( lo, *low - 1 );
    hi = std::min( hi, std::max( *high + 1, lo + 7 ) );
    // B answers in A's rhythm most of the time: one rhythm is what carries a phrase (23.12.2026; the corpus has one or
    // two different bars of rhythm in eight, we had five).
    const bool sameRhythm = r.uniform() < 0.8f;
    Motif      b = barB >= 0 ? best( barB, 1, 8, sameRhythm ? &a : nullptr ) : a;
    if ( b.m_steps.empty() ) b = a;
    // The last drop brings an answer nobody has heard yet, in two tracks of three (25.12.2026): in songs new material
    // comes at a fifth of the way and once more near the end (Dai, Yu and Dannenberg 2022), and the transcribed trance
    // pieces add a phrase in every fifth of their length; ours had said everything by the middle.
    // (The first drop after the main one, not the last: a performer's second "now" adds a drop after it.)
    int lastDrop = -1;
    for ( size_t i = 0; i < plan.m_sections.size() && plan.m_mainDrop >= 0 && lastDrop < 0; ++i )
        if ( plan.m_sections[i].m_kind == SectionKindE::DROP && static_cast<int>( i ) > plan.m_mainDrop )
            lastDrop = static_cast<int>( i );
    int barC = -1;
    for ( int bar = 0; bar < plan.m_bars && lastDrop >= 0; bar += 2 )
        if ( barC < 0 && plan.sectionAt( bar ) == lastDrop && plan.at( bar, LayerE::LEAD ) == LayerStateE::ON &&
             phrasePos( bar ) == 2 )
            barC = bar;
    Rng rc;
    rc.seed( mixSeed( motifSeed, 0x4C415354ull ) );   // "LAST"
    if ( rc.uniform() >= 0.67f ) barC = -1;
    Motif cNew = barC >= 0 ? best( barC, 2, 8, rc.uniform() < 0.5f ? &a : nullptr ) : a;
    if ( cNew.m_steps.empty() ) barC = -1;

    // The riff breathes (25.12.2026): in half of them the phrase closes on one held note, its last half bar. A line of
    // sixteenths that never stops has no phrases; the transcribed ones end on a longer note.
    Motif      ended = a;
    const bool breath = riff && rc.uniform() < 0.5f;
    if ( breath )
    {
        while ( ended.m_on.size() > 1 && ended.m_on.back() >= 24 )
        {
            ended.m_on.pop_back();
            ended.m_len.pop_back();
            ended.m_steps.pop_back();
        }
        ended.m_len.back() = 24 - ended.m_on.back();
        ended.m_on.push_back( 24 );
        ended.m_len.push_back( 6 );
        ended.m_steps.push_back( a.m_steps[0] );
    }
    // The main drop's octave up only where the motifs stay under A5 up there (decided once, for the whole drop).
    int top = 0;
    for ( int s : a.m_steps ) top = std::max( top, stepPitch( s, base, f.m_scale ) );
    for ( int s : b.m_steps ) top = std::max( top, stepPitch( s, base, f.m_scale ) );
    const bool mainUp = top + *std::max_element( h.m_shift.begin(), h.m_shift.end() ) + 12 <= ceilingAll - 3;

    // What a version was fitted to -- which motif, the two bars' chords and degrees over the key they stand in -- and
    // the version (23.12.2026). The hook returns as it was wherever its chords return: until then every occurrence drew
    // its lost tones and its cadence anew, and of 542 pairs of eight-bar phrases in 40 tracks none was the same.
    std::map<std::vector<int>, Motif> versions;
    auto                              chordsOf = [&]( int kind, int bar )
    {
        std::vector<int> key = { kind };
        for ( int at = 0; at < 2; ++at )
        {
            const int      b = clampBar( h, bar + at );
            const int      shift = h.m_shift[static_cast<size_t>( b )];
            const ScaleDef sc = scaleAt( f, h, b );
            for ( int i = 0; i < 3; ++i ) key.push_back( ( ( h.pc( b, i ) - shift ) % 12 + 12 ) % 12 );
            key.insert( key.end(), sc.m_steps, sc.m_steps + 7 );
        }
        return key;
    };
    // The version of @p from for @p bar: the stored one where it fits under the ceiling, else drawn (and stored).
    auto versionAt = [&]( const Motif &from, int kind, int bar, const std::vector<int> &fixed, int lift, int ceiling )
    {
        const std::vector<int> key = chordsOf( kind, bar );
        const auto             found = versions.find( key );
        if ( found != versions.end() )
        {
            int highest = 0;
            for ( size_t k = 0; k < found->second.m_steps.size(); ++k )
            {
                const int nb = clampBar( h, bar + found->second.m_on[k] / 16 );
                highest = std::max( highest, stepPitch( found->second.m_steps[k], base, scaleAt( f, h, nb ) ) +
                                                 h.m_shift[static_cast<size_t>( nb )] );
            }
            if ( highest <= ceiling ) return found->second;
        }
        Motif v = from;
        if ( ( kind == 2 || std::find( fixed.begin(), fixed.end(), -1 ) != fixed.end() ) &&
             !drawSteps( rl, v, bar, fixed, lift, kind == 2, ceiling ) )
            return from;
        // (The motif as it moved, where every note of it found its place.)
        if ( kind != 2 && std::find( fixed.begin(), fixed.end(), -1 ) == fixed.end() ) v.m_steps = fixed;
        if ( found == versions.end() ) versions[key] = v;
        return v;
    };

    for ( int bar = 0; bar < plan.m_bars; bar += 2 )
    {
        const LayerStateE st = plan.at( bar, LayerE::LEAD );
        if ( st == LayerStateE::OFF ) continue;
        const int pos = phrasePos( bar );
        // Filtered: the motif alone, every four bars (the tease, the fragment in a break or a build).
        if ( st == LayerStateE::FILTERED && pos % 2 == 1 ) continue;
        const bool isC = barC >= 0 && st == LayerStateE::ON && pos == 2 && plan.sectionAt( bar ) == lastDrop;
        const bool isB = !isC && answered && st == LayerStateE::ON && pos == 2;
        Motif      m = isC ? cNew : isB ? b : a;
        // The main drop's second half an octave up (Dok. 6: "Variation nach 16 Takten"); not the piano (PLAN 6.6). A
        // variant drawn there stays under C6.
        int       oct = 0;
        const int sec = plan.sectionAt( bar );
        if ( mainUp && !c.m_piano && sec >= 0 && sec == plan.m_mainDrop )
        {
            const Section &s = plan.m_sections[static_cast<size_t>( sec )];
            if ( bar * 4.0 >= s.m_beat + s.m_length / 2.0 && s.m_length >= 128.0 ) oct = 12;
        }
        const int ceiling = ceilingAll - oct;
        if ( st == LayerStateE::ON && pos == 3 )
        {
            // A'': A's head (its tones that fit here), the rest walking to the cadence.
            std::vector<int> fixed = fitting( ended, bar );
            for ( size_t k = ended.m_steps.size() / 2; k < fixed.size(); ++k ) fixed[k] = -1;
            m = versionAt( ended, 2, bar, fixed, 0, ceiling );
        }
        else
        {
            // A, A' and B: the tones that fit this bar's chords stay, the others are drawn again.
            m = versionAt( m, isC ? 3 : isB ? 1 : 0, bar, fitting( m, bar ), isC || isB ? 1 : 0, ceiling );
        }
        auto pitchOf = [&]( size_t k )
        {
            const int nb = std::min( bar + m.m_on[k] / 16, plan.m_bars - 1 );
            return stepPitch( m.m_steps[k], base, scaleAt( f, h, nb ) ) + h.m_shift[static_cast<size_t>( nb )];
        };
        for ( size_t k = 0; k < m.m_on.size() && k < m.m_steps.size(); ++k )
        {
            const int nb = bar + m.m_on[k] / 16;
            if ( nb >= plan.m_bars || plan.at( nb, LayerE::LEAD ) == LayerStateE::OFF ) continue;
            const int pitch = pitchOf( k ) + oct;
            // The piano's notes run into the next one, by a sixteenth, but not where that stands a semitone away (24.12.2026).
            const int    next = c.m_piano && k + 1 < m.m_steps.size() ? std::abs( pitchOf( k + 1 ) + oct - pitch ) : 0;
            const double tail = next == 1 || next == 11 || next == 13 ? 0.0 : 0.25;
            const bool   held = breath && st == LayerStateE::ON && pos == 3 && m.m_on[k] == 24;
            const double len = c.m_piano ? 0.25 * m.m_len[k] + tail : anthem || held ? 0.25 * m.m_len[k] - 0.02 : 0.22;
            // The piano plays mezzo-forte (its velocity is its hammer's speed, and it has the whole range of a piano).
            const float vs = c.m_piano ? 0.72f : 1.0f;
            c.note( 4.0 * bar + 0.25 * m.m_on[k], len, c.m_piano ? PartE::PIANO : PartE::LEAD, pitch,
                    vs * ( k == 0 ? 0.95f : ( m.m_on[k] % 4 == 0 ? 0.85f : 0.72f ) ) );
        }
    }
}

/**
 * @brief The top voice of @p part from note @p from on: a pitch per sixteenth (-1: no onset).
 * @param[in] sc    the score
 * @param[in] from  the first note
 * @param[in] part  the part
 * @param[in] bars  the bars
 * @return a pitch per sixteenth, -1 for no onset
 */
std::vector<int> topVoice( const Score &sc, size_t from, PartE part, int bars )
{
    std::vector<int> top( static_cast<size_t>( bars ) * 16, -1 );
    for ( size_t i = from; i < sc.m_notes.size(); ++i )
    {
        const NoteEvent &n = sc.m_notes[i];
        if ( n.m_part != part ) continue;
        const long long k = std::llround( n.m_beat * 4.0 );
        if ( k >= 0 && k < static_cast<long long>( top.size() ) )
            top[static_cast<size_t>( k )] = std::max( top[static_cast<size_t>( k )], n.m_pitch );
    }
    return top;
}

/**
 * @brief How well a figure of the pluck's sings (higher is better; the targets from the corpus's sparse leads: .29 of
 *        the steps repeat the tone, .56 are seconds and thirds, one leap gives it a face).
 * @param[in] fig  the figure's step indices
 * @return the score
 */
double figureScore( const std::vector<int> &fig )
{
    const int n = static_cast<int>( fig.size() );
    if ( n < 3 ) return -1e9;
    int           repeats = 0, near = 0, leaps = 0, turns = 0, last = 0;
    std::set<int> tones( fig.begin(), fig.end() );
    for ( int k = 1; k < n; ++k )
    {
        const int d = fig[static_cast<size_t>( k )] - fig[static_cast<size_t>( k - 1 )];
        repeats += d == 0;
        near += d != 0 && std::abs( d ) <= 2;
        leaps += std::abs( d ) >= 3;
        if ( d != 0 && last != 0 && ( d > 0 ) != ( last > 0 ) ) ++turns;
        if ( d != 0 ) last = d;
    }
    const double steps = n - 1;
    const int    range = *tones.rbegin() - *tones.begin();
    double       s = -2.0 * std::fabs( repeats / steps - 0.28 ) - 1.5 * std::fabs( near / steps - 0.5 );
    s -= 0.5 * std::abs( leaps - 1 ) + 0.25 * std::max( 0, range - 6 ) + 0.4 * std::max( 0, 3 - range );
    s -= 0.4 * std::abs( static_cast<int>( tones.size() ) - 4 ) + 0.3 * std::max( 0, turns - 3 );
    return s;
}

/** @brief A bar's rhythm and how often it is drawn. */
struct Rhythm
{
    uint16_t m_mask;     ///< the sixteenths, bit 0 the downbeat
    float    m_weight;   ///< its weight
};
/**
 * @brief The commonest bars of 2500 trance files by the voice's job (25.12.2026; how many files have them is the weight,
 *        no notes are kept). The pluck had five rhythms, the stab three, the arp one.
 */
const Rhythm PluckRhythms[] = {
    { 0x4949, 39 },   // x..x..x.x..x..x.
    { 0x5249, 25 },   // x..x..x..x..x.x.
    { 0x4D4D, 10 },   // x.xx..x.x.xx..x.  the rolling pluck
    { 0x6D6D, 21 },   // x.xx.xx.x.xx.xx.
    { 0x9249, 15 },   // x..x..x..x..x..x
    { 0x4A4A, 12 },   // .x.x..x..x.x..x.
    { 0xCCCC, 11 },   // ..xx..xx..xx..xx
    { 0x9494, 10 },   // ..x.x..x..x.x..x
    { 0xB4B4, 8 },    // ..x.xx.x..x.xx.x
    { 0x4924, 8 },    // ..x..x..x..x..x.
    { 0x5449, 8 },    // x..x..x...x.x.x.
    { 0x5145, 8 },    // x.x...x.x...x.x.
    { 0x5555, 14 },   // x.x.x.x.x.x.x.x.
    { 0x5D5D, 6 },    // x.xxx.x.x.xxx.x.
    { 0x56D6, 7 },    // .xx.x.xx.xx.x.x.
    { 0x4929, 6 },    // x..x.x..x..x..x.
};
/** @brief The arp's: half of them the plain sixteenths, the rest with holes in them. */
const Rhythm ArpRhythms[] = {
    { 0xFFFF, 110 }, { 0x7777, 16 }, { 0xB6DB, 14 }, { 0xDBDB, 14 }, { 0x6D6D, 14 }, { 0xDDDD, 12 },
    { 0xEEEE, 12 },  { 0xDADA, 8 },  { 0x6B6B, 8 },  { 0xEBAD, 7 },  { 0xB7B7, 7 },
};
/** @brief The stab's. */
const Rhythm StabRhythms[] = {
    { 0x4949, 26 }, { 0x1041, 17 }, { 0x5249, 10 }, { 0x4444, 12 }, { 0x4A4A, 10 }, { 0xB5AC, 6 },
    { 0x5D5D, 6 },  { 0x1249, 7 },  { 0x4888, 8 },  { 0x0448, 8 },  { 0x4924, 7 },  { 0x8421, 4 },
};
/**
 * @brief A rhythm by the weights.
 * @tparam N         their count
 * @param[in] table  the rhythms
 * @param[in] r      the random stream
 * @return its sixteenths
 */
template <int N>
uint16_t drawRhythmOf( const Rhythm ( &table )[N], Rng &r )
{
    float w[N];
    for ( int i = 0; i < N; ++i ) w[i] = table[i].m_weight;
    return table[drawWeighted( w, N, r.uniform() )].m_mask;
}
/**
 * @brief The onsets of @p mask.
 * @param[in] mask  the sixteenths, bit 0 the downbeat
 * @return them in order
 */
std::vector<int> onsetsOf( uint16_t mask )
{
    std::vector<int> on;
    for ( int s = 0; s < 16; ++s )
        if ( ( ( mask >> s ) & 1u ) != 0 ) on.push_back( s );
    return on;
}
/**
 * @brief @p mask with its last beats leaning another way: a sixteenth moved, added or left out after the third beat.
 * @param[in] mask  the rhythm
 * @param[in] r     the random stream
 * @return the other bar
 */
uint16_t otherBar( uint16_t mask, Rng &r )
{
    static const uint16_t Tails[6] = { 0x5000, 0x4000, 0xA000, 0x9000, 0xD000, 0x2000 };
    for ( int k = 0; k < 8; ++k )
    {
        const uint16_t o = static_cast<uint16_t>( ( mask & 0x0FFFu ) | Tails[r.below( 6 )] );
        if ( o != mask ) return o;
    }
    return mask;
}
/**
 * @brief The pluck as the tune (23.12.2026): a one-bar figure, said, said again, and answered -- its head kept, its
 *        end home -- over the chord loop. Progressive and Deep have no lead; their pluck was a broken chord, the same
 *        root, fifth and third in every track. Each bar's tones move to the nearest that fit its chord, by the chord
 *        alone, so the figure comes back as it was wherever the chord does.
 * @param[in] c       the melody's context
 * @param[in] rhythm  the figure's onsets in sixteenths
 * @param[in] seed    the stream's seed
 */
void writePluckTune( const MelodyContext &c, const std::vector<int> &rhythm, uint64_t seed )
{
    const Plan     &plan = *c.m_plan;
    const Harmony  &h = *c.m_harmony;
    const StepFrame f = frameOf( h );
    const int       base = atOrAbove( f.m_tonicPc, 60 ), n = static_cast<int>( rhythm.size() );
    Rng             r;
    r.seed( mixSeed( seed, 0x54554E45ull ) );   // "TUNE"
    // A tone's place at a bar: a chord tone on beats 1 and 3, elsewhere nothing a semitone from the chord -- the five
    // tones that leaves are the ones a figure over a held pad is hummed on.
    auto fitted = [&]( int step, int on, int bar )
    {
        const int      b = clampBar( h, bar );
        const ScaleDef sc = scaleAt( f, h, b );
        for ( int d = 0; d <= 4; ++d )
            for ( int s : { step - d, step + d } )
            {
                if ( s < 0 || s >= CorpusAlpha || ( f.m_pent && ( degreeOf( s ) == 1 || degreeOf( s ) == 5 ) ) )
                    continue;
                const int  p = stepPitch( s, base, sc ) + h.m_shift[static_cast<size_t>( b )];
                const bool chord = chordHas( h, b, p );
                if ( chord || ( on % 8 != 0 && !chordHas( h, b, p + 1 ) && !chordHas( h, b, p - 1 ) ) ) return p;
            }
        return stepPitch( step, base, sc ) + h.m_shift[static_cast<size_t>( b )];
    };
    auto drawFigure = [&]( int high )
    {
        std::vector<int> best;
        double           bestScore = -1e18;
        for ( int k = 0; k < 64; ++k )
        {
            // From the third, the fifth or the tonic, by small steps, tones struck again and a leap.
            static const int Starts[3] = { 9, 11, 7 };   // step 7 is the tonic
            std::vector<int> fig = { Starts[r.below( 3 )] + high };
            while ( static_cast<int>( fig.size() ) < n )
            {
                const float u = r.uniform();
                const int   sign = r.uniform() < 0.5f ? -1 : 1;
                const int   d = u < 0.28f ? 0 : u < 0.62f ? 1 : u < 0.82f ? 2 : 3 + r.below( 2 );
                fig.push_back( std::clamp( fig.back() + sign * d, 5, 14 + high ) );
            }
            const double s = figureScore( fig ) + 0.3 * r.uniform();
            if ( s > bestScore )
            {
                bestScore = s;
                best = fig;
            }
        }
        return best;
    };
    // The answer: the figure's head, then down by steps to the tonic (or up to its octave, whichever is nearer).
    auto answerOf = [n]( const std::vector<int> &best )
    {
        std::vector<int> answer = best;
        const int        home = best[static_cast<size_t>( n / 2 )] >= 11 ? 14 : 7;
        for ( int k = n / 2; k < n; ++k )
        {
            const int from = best[static_cast<size_t>( n / 2 - 1 )];
            answer[static_cast<size_t>( k )] =
                from + static_cast<int>( std::lround( ( home - from ) * ( k - n / 2 + 1.0 ) / ( n - n / 2 ) ) );
        }
        return answer;
    };
    const std::vector<int> best = drawFigure( 0 ), answer = answerOf( best );
    // A second figure over the same rhythm, a little higher (25.12.2026): from the first drop on it takes the third group of
    // four bars in every sixteen, from its second form on also the second group, in half of the tracks.
    const std::vector<int> second = drawFigure( 2 ), secondAnswer = answerOf( second );
    int                    firstDrop = plan.m_bars;
    for ( const Section &sec : plan.m_sections )
        if ( sec.m_kind == SectionKindE::DROP )
        {
            firstDrop = static_cast<int>( sec.m_beat / 4.0 );
            break;
        }
    const int  main = secondFormBar( plan );
    const bool often = r.uniform() < 0.5f;
    for ( int bar = 0; bar < plan.m_bars; ++bar )
    {
        if ( plan.at( bar, LayerE::PLUCK ) == LayerStateE::OFF ) continue;
        const int               group = bar / 4 % 4;
        const bool              two = bar >= firstDrop && ( group == 2 || ( often && bar >= main && group == 1 ) );
        const std::vector<int> &fig = bar % 4 == 3 ? ( two ? secondAnswer : answer ) : two ? second : best;
        for ( int k = 0; k < n; ++k )
        {
            const int on = rhythm[static_cast<size_t>( k )];
            c.note( 4.0 * bar + 0.25 * on, 0.22, PartE::PLUCK, fitted( fig[static_cast<size_t>( k )], on, bar ),
                    k == 0 ? 0.92f : ( on % 4 == 0 ? 0.82f : 0.7f ) );
        }
    }
}

}   // namespace

void writeLead( const MelodyContext &c, uint64_t motif, uint64_t lead )
{
    const size_t n0 = c.m_score->m_notes.size();
    for ( int attempt = 0; attempt < 16; ++attempt )
    {
        writeLeadOnce( c, attempt == 0 ? motif : mixSeed( motif, static_cast<uint64_t>( attempt ) ),
                       attempt == 0 ? lead : mixSeed( lead, static_cast<uint64_t>( attempt ) ) );
        if ( !memoHitsAnyBar( topVoice( *c.m_score, n0, c.m_piano ? PartE::PIANO : PartE::LEAD, c.m_plan->m_bars ) ) )
            return;
        c.m_score->m_notes.resize( n0 );   // two bars of a known track: drawn again
    }
}

void writeCounter( const MelodyContext &c, uint64_t seed )
{
    const Plan    &plan = *c.m_plan;
    const Harmony &h = *c.m_harmony;
    Rng            r;
    r.seed( seed );
    std::vector<NoteEvent> held;
    for ( const NoteEvent &n : c.m_score->m_notes )
        if ( ( n.m_part == PartE::LEAD || n.m_part == PartE::PIANO ) && n.m_length >= 0.95 ) held.push_back( n );
    // Where its held answers start: G4 over the lead, G5 over the piano's tune (an octave over the line either way).
    const int answerLow = c.m_piano ? 79 : LeadLowest + 15;
    // The chord tone at or under @p pitch at @p bar.
    auto toneUnder = [&]( int bar, int pitch )
    {
        for ( int p = pitch; p > pitch - 12; --p )
            if ( chordHas( h, bar, p ) ) return p;
        return pitch;
    };
    for ( int bar = 0; bar < plan.m_bars; bar += 2 )
    {
        if ( plan.at( bar, LayerE::COUNTER ) == LayerStateE::OFF ) continue;
        int answers = 0;
        for ( const NoteEvent &n : held )
        {
            if ( n.m_beat < 4.0 * bar || n.m_beat >= 4.0 * bar + 8.0 || answers >= 2 ) continue;
            // In the lead's held tone, an octave over it: chord tones walking down in eighths, the last held.
            const int nb = std::min( static_cast<int>( n.m_beat / 4.0 ), plan.m_bars - 1 );
            int       top = n.m_pitch + 12;
            while ( top > answerLow + 9 ) top -= 12;
            const double room = n.m_length - 0.5;
            if ( room < 0.9 ) continue;
            const int count = room >= 1.4 ? 3 : 2;
            int       p = toneUnder( nb, top );
            for ( int k = 0; k < count; ++k )
            {
                const double at = n.m_beat + 0.5 + 0.5 * k;
                const double len = k + 1 == count ? std::max( 0.3, n.m_beat + n.m_length - at - 0.05 ) : 0.45;
                c.note( at, len, PartE::COUNTER, p, k == 0 ? 0.75f : 0.65f );
                p = toneUnder( nb, p - 1 );
            }
            ++answers;
        }
        if ( answers == 0 )
        {
            // A held answer on beat 3 over the riff: the third or the fifth, high.
            // It is held into the next bar where that bar's chord has the tone too, else the other one, else it ends
            // at the bar line (23.12.2026: it rang on over whatever chord came, a semitone off in a quarter of them).
            const int tone = r.uniform() < 0.6f ? 1 : 2;
            const int next = clampBar( h, bar + 1 );
            int       pitch = atOrAbove( h.pc( bar, tone ), answerLow );
            if ( !chordHas( h, next, pitch ) && chordHas( h, next, h.pc( bar, 3 - tone ) ) )
                pitch = atOrAbove( h.pc( bar, 3 - tone ), answerLow );
            c.note( 4.0 * bar + 2.0, chordHas( h, next, pitch ) ? 5.5 : 1.95, PartE::COUNTER, pitch, 0.7f );
        }
    }
}

void writeArp( const MelodyContext &c, uint64_t seed, bool slow )
{
    const Plan    &plan = *c.m_plan;
    const Harmony &h = *c.m_harmony;
    Rng            r;
    r.seed( seed );
    // The order of the tones (Dok. 4: up, up and down, random) and the rhythm; in its second form (secondFormBar) another order in half
    // of the tracks (25.12.2026: three orders in plain sixteenths were all there was).
    struct Form
    {
        int      m_mode;   ///< the order
        uint16_t m_mask;   ///< the rhythm
    };
    const Form   first = { r.below( 8 ), slow ? uint16_t{ 0x5555 } : drawRhythmOf( ArpRhythms, r ) };
    const int    turn = r.below( 7 );
    const Form   other = { r.uniform() < 0.5f ? ( first.m_mode + 1 + turn ) % 8 : first.m_mode,
                           slow || r.uniform() < 0.7f ? first.m_mask : drawRhythmOf( ArpRhythms, r ) };
    const int    main = secondFormBar( plan );
    const double step = slow ? 0.5 : 0.25;
    // Where it leans (28.12.2026): on every beat until then, under the kick and its duck. In 562 running lines of trance the
    // high notes lie off the beat in half, in threes in a third and on the beat in a sixth.
    static const uint16_t Leans[5] = { 0x4444, 0xAAAA, 0x5249, 0x4949, 0x1111 };   // and; e, a; 333322; 332 twice; beat
    static const float    LeanWeights[5] = { 0.27f, 0.2f, 0.19f, 0.18f, 0.16f };
    const uint16_t        lean = slow ? uint16_t{ 0x5555 } : Leans[drawWeighted( LeanWeights, 5, r.uniform() )];
    for ( int bar = 0; bar < plan.m_bars; ++bar )
    {
        if ( plan.at( bar, LayerE::ARP ) == LayerStateE::OFF ) continue;
        const Form      &form = bar >= main ? other : first;
        const int        root = atOrAbove( h.pc( bar, 0 ), ArpLowest );
        const int        third = atOrAbove( h.pc( bar, 1 ), root );
        const int        fifth = atOrAbove( h.pc( bar, 2 ), third );
        const int        low = fifth - 12 >= ArpLowest - 4 ? fifth - 12 : fifth;
        std::vector<int> seq = { root, third, fifth, root + 12 };
        switch ( form.m_mode )
        {
        case 1: seq = { root, third, fifth, root + 12, fifth, third }; break;   // up and down
        case 2:   // an order of its own a bar, four bars long
        {
            Rng br;
            br.seed( mixSeed( seed, static_cast<uint64_t>( bar % 4 ) ) );
            for ( size_t i = seq.size(); i > 1; --i )
                std::swap( seq[i - 1], seq[static_cast<size_t>( br.below( static_cast<int>( i ) ) )] );
            break;
        }
        case 3: seq = { root + 12, fifth, third, root }; break;                            // down
        case 4: seq = { root, third, root, fifth, root, root + 12, root, fifth }; break;   // over the thumb
        case 5: seq = { root, third, fifth }; break;                                       // three against four
        case 6: seq = { root, root + 12, third, fifth, low, fifth }; break;                // wide, six long
        case 7: seq = { fifth, root + 12, third, fifth, root, third, low, root }; break;   // falling pairs
        default: break;
        }
        const int n = static_cast<int>( 4.0 / step );
        int       k = 0;
        for ( int s = 0; s < n; ++s )
        {
            if ( !slow && ( ( form.m_mask >> s ) & 1u ) == 0 ) continue;
            const bool accent = ( ( lean >> s ) & 1u ) != 0;
            c.note( 4.0 * bar + step * s, step * 0.5, PartE::ARP, seq[static_cast<size_t>( slow ? s : k ) % seq.size()],
                    accent ? 0.9f : 0.55f, 0, accent && !slow );
            ++k;
        }
    }
}

void writePluck( const MelodyContext &c, uint64_t seed )
{
    const Plan    &plan = *c.m_plan;
    const Harmony &h = *c.m_harmony;
    Rng            r;
    r.seed( seed );
    const uint16_t         mask = drawRhythmOf( PluckRhythms, r );
    const std::vector<int> rh = onsetsOf( mask );
    const int              surpriseAt = static_cast<int>( rh.size() ) - 1 - r.below( 2 );
    // The broken chord's order, one of six; in four tracks of ten every other bar has a rhythm of its own (as 40 % of the
    // melodies do), and in its second form the order is another one in half of them (25.12.2026).
    const std::vector<int> rhOther = r.uniform() < 0.4f ? onsetsOf( otherBar( mask, r ) ) : rh;
    const int              order = r.below( 6 );
    const int              orderMain = r.uniform() < 0.5f ? ( order + 1 + r.below( 5 ) ) % 6 : order;
    const int              main = secondFormBar( plan );
    if ( c.m_pluckTune )
    {
        const size_t n0 = c.m_score->m_notes.size();
        for ( uint64_t attempt = 0; attempt < 16; ++attempt )
        {
            writePluckTune( c, rh, mixSeed( seed, attempt ) );
            if ( !memoHitsAnyBar( topVoice( *c.m_score, n0, PartE::PLUCK, plan.m_bars ) ) ) return;
            c.m_score->m_notes.resize( n0 );   // two bars of a known track: drawn again
        }
    }
    for ( int bar = 0; bar < plan.m_bars; ++bar )
    {
        if ( plan.at( bar, LayerE::PLUCK ) == LayerStateE::OFF ) continue;
        const int root = atOrAbove( h.pc( bar, 0 ), 60 );
        const int fifth = atOrAbove( h.pc( bar, 2 ), root );
        const int third = atOrAbove( h.pc( bar, 1 ), root + 12 );
        const int close = atOrAbove( h.pc( bar, 1 ), root );
        const int seqs[6][6] = {
            { root, fifth, third, fifth, root + 12, third }, { third, root + 12, fifth, root + 12, third, fifth },
            { root, close, fifth, root + 12, fifth, close }, { fifth, fifth, root + 12, fifth, third, third },
            { root + 12, third, fifth, root, fifth, close }, { root, root + 12, fifth, root + 12, close, root + 12 }
        };
        const int              *seq = seqs[bar >= main ? orderMain : order];
        const std::vector<int> &rhythm = bar % 2 == 1 ? rhOther : rh;
        for ( size_t k = 0; k < rhythm.size(); ++k )
        {
            int p = seq[k % 6];
            // One surprise in four bars: the scale's neighbour above (Dok. 4: "ein bis zwei Ueberraschungsnoten").
            // Until 03.12.2026 it was a whole tone up whatever the scale: the root of the minor v went to its major
            // ninth (F#5 over E minor in A Aeolian), out of the key (harmony_check: pluck 3.5 % chromatic).
            if ( bar % 4 == 3 && static_cast<int>( k ) == surpriseAt ) p = scaleAbove( h, bar, p );
            // (The first stroke and every one after a gap lead.)
            const bool leads = k == 0 || rhythm[k] - rhythm[k - 1] >= 3;
            c.note( 4.0 * bar + 0.25 * rhythm[k], 0.22, PartE::PLUCK, p, leads ? 0.9f : 0.68f );
        }
    }
}

void writeStab( const MelodyContext &c, uint64_t seed )
{
    const Plan    &plan = *c.m_plan;
    const Harmony &h = *c.m_harmony;
    Rng            r;
    r.seed( seed );
    const uint16_t         mask = drawRhythmOf( StabRhythms, r );
    const std::vector<int> rh = onsetsOf( mask ), rhLast = r.uniform() < 0.5f ? onsetsOf( otherBar( mask, r ) ) : rh;
    const int              turn = r.below( 3 );   // which tone of the chord lies lowest
    for ( int bar = 0; bar < plan.m_bars; ++bar )
    {
        if ( plan.at( bar, LayerE::STAB ) == LayerStateE::OFF ) continue;
        const int lo = atOrAbove( h.pc( bar, turn ), 60 );
        const int t = atOrAbove( h.pc( bar, ( turn + 1 ) % 3 ), lo ), f = atOrAbove( h.pc( bar, ( turn + 2 ) % 3 ), t );
        for ( int s : bar % 4 == 3 ? rhLast : rh )
            for ( int p : { lo, t, f } ) c.note( 4.0 * bar + 0.25 * s, 0.2, PartE::STAB, p, 0.8f );
    }
}

void writeCue( const MelodyContext &c, uint64_t seed )
{
    const Harmony  &h = *c.m_harmony;
    const StepFrame f = frameOf( h );
    Rng             r;
    r.seed( seed );
    std::vector<NoteEvent> cues;
    for ( const Vacuum &v : c.m_plan->m_vacuums )
    {
        const float u = r.uniform(), run = r.uniform();
        if ( v.m_kickOn4 || v.m_from > 2.0 || u >= 0.5f ) continue;
        // The tune's first note in the drop, on its first beat (the highest where a chord stands there).
        const double     drop = 4.0 * ( v.m_bar + 1 );
        const NoteEvent *first = nullptr;
        for ( const NoteEvent &n : c.m_score->m_notes )
            if ( ( n.m_part == PartE::LEAD || n.m_part == PartE::PIANO ) && n.m_voice == 0 && n.m_beat >= drop - 1e-6 &&
                 n.m_beat < drop + 1.0 &&
                 ( first == nullptr || n.m_beat < first->m_beat - 1e-6 ||
                   ( n.m_beat < first->m_beat + 1e-6 && n.m_pitch > first->m_pitch ) ) )
                first = &n;
        if ( first == nullptr ) continue;
        const int      b = clampBar( h, v.m_bar + 1 ), shift = h.m_shift[static_cast<size_t>( b )];
        const ScaleDef sc = scaleAt( f, h, b );
        int            at = -1, base = atOrAbove( f.m_tonicPc, 36 );
        for ( ; base < 108 && at < 0; base += 12 )
            for ( int s = 3; s < CorpusAlpha && at < 0; ++s )
                if ( stepPitch( s, base, sc ) + shift == first->m_pitch ) at = s;
        base -= 12;
        if ( at < 0 ) continue;
        // Three sixteenths, two eighths, or the fifth below and the step.
        const int    steps = run < 0.45f ? 3 : 2;
        const double grid = run < 0.45f ? 0.25 : 0.5;
        for ( int i = 0; i < steps; ++i )
        {
            const int below = run >= 0.75f && i == 0 ? 4 : steps - i;
            const int step = std::max( 0, at - below );
            cues.push_back( NoteEvent{ drop - grid * ( steps - i ), 0.9 * grid, first->m_part,
                                       std::clamp( stepPitch( step, base, sc ) + shift, 0, 127 ), 0.7f + 0.1f * i, 0,
                                       false, false, 2 } );
        }
    }
    c.m_score->m_notes.insert( c.m_score->m_notes.end(), cues.begin(), cues.end() );
}

void writeElectricPiano( const MelodyContext &c, uint64_t seed )
{
    // A chord's strokes in a bar: the sixteenth it falls on, its length in beats, how firm it is.
    struct Stroke
    {
        int    m_step;
        double m_length;
        float  m_velocity;
    };
    // Two bars each. In the breaks: held; struck again in the middle; leaning on the "and" of two.
    static const std::vector<Stroke> Held[3][2] = { { { { 0, 3.7, 0.5f } }, { { 0, 3.7, 0.45f } } },
                                                    { { { 0, 1.9, 0.5f }, { 8, 1.7, 0.36f } }, { { 0, 3.7, 0.45f } } },
                                                    { { { 0, 1.3, 0.5f }, { 6, 2.3, 0.42f } },
                                                      { { 0, 3.7, 0.45f } } } };
    // In the grooves, off the beat, as the dub chords stand: with air around them.
    static const std::vector<Stroke> Comp[4][2] = { { { { 3, 0.5, 0.55f }, { 6, 1.2, 0.45f } }, { { 3, 0.5, 0.52f } } },
                                                    { { { 6, 1.6, 0.55f } }, { { 6, 0.4, 0.5f }, { 11, 1.0, 0.42f } } },
                                                    { { { 2, 0.4, 0.5f }, { 10, 1.2, 0.5f } }, { { 10, 1.2, 0.48f } } },
                                                    { { { 0, 0.5, 0.5f }, { 7, 1.6, 0.5f } },
                                                      { { 7, 1.6, 0.46f }, { 14, 0.4, 0.36f } } } };
    const Plan                      &plan = *c.m_plan;
    const Harmony                   &h = *c.m_harmony;
    Rng                              r;
    r.seed( seed );
    const auto &held = Held[r.below( 3 )];
    const auto &comp = Comp[r.below( 4 )];
    const bool  broken = r.uniform() < 0.4f;   // the break's chords note by note
    const bool  figure = r.uniform() < 0.6f;   // three single notes up at the end of eight bars of a break
    const int   turn = r.below( 2 );           // which sixteen bars of a groove it plays
    int         centre = 67 + r.below( 4 );    // where its hand is
    for ( int bar = 0; bar < plan.m_bars; ++bar )
    {
        const int sec = plan.sectionAt( bar );
        if ( sec < 0 ) continue;
        const Section     &s = plan.m_sections[static_cast<size_t>( sec )];
        const int          in = bar - static_cast<int>( std::lround( s.m_beat / 4.0 ) );
        const SectionKindE kind = s.m_kind;
        const bool         rest = kind == SectionKindE::BREAK || kind == SectionKindE::BREAKDOWN;
        const bool         plays = kind == SectionKindE::GROOVE || kind == SectionKindE::DROP;
        // A drop is let in first; a breakdown opens with the pad alone.
        if ( !rest && !plays ) continue;
        if ( rest && in < static_cast<int>( s.m_length / 16.0 ) ) continue;
        if ( plays && ( ( in / 16 ) % 2 != turn || plan.at( bar, LayerE::STAB ) != LayerStateE::OFF ) ) continue;
        // Three tones around the hand, each as near to it as it lies.
        std::array<int, 3> tone{};
        for ( int i = 0; i < 3; ++i ) tone[static_cast<size_t>( i )] = atOrAbove( h.pc( bar, i ), centre - 5 );
        std::sort( tone.begin(), tone.end() );
        const int middle = ( tone[0] + tone[1] + tone[2] ) / 3;
        centre = std::clamp( middle > centre + 1 ? centre + 1 : ( middle < centre - 1 ? centre - 1 : centre ), 64, 72 );
        auto play = [&]( double beat, double len, int pitch, float velocity )
        {
            const size_t before = c.m_score->m_notes.size();
            c.note( beat, len, PartE::PIANO, pitch, velocity );
            if ( c.m_score->m_notes.size() > before ) c.m_score->m_notes.back().m_voice = 1;
        };
        const double b0 = 4.0 * bar;
        if ( rest && figure && in % 8 == 7 )
        {
            for ( int i = 0; i < 3; ++i )
            {
                play( b0, 1.8, tone[static_cast<size_t>( i )], 0.42f );
                play( b0 + 2.0 + 0.5 * i, i == 2 ? 0.95 : 0.6, tone[static_cast<size_t>( i )] + 12, 0.4f + 0.05f * i );
            }
            continue;
        }
        if ( rest && broken )
        {
            static const int Step[4] = { 0, 3, 6, 10 };
            for ( int i = 0; i < 4; ++i )
                play( b0 + 0.25 * Step[i], 3.7 - 0.25 * Step[i], i < 3 ? tone[static_cast<size_t>( i )] : tone[0] + 12,
                      0.5f - 0.03f * i );
            continue;
        }
        for ( const Stroke &k : ( rest ? held : comp )[static_cast<size_t>( bar % 2 )] )
            for ( int i = 0; i < 3; ++i )   // (a hand's chord is no single moment: the tones a few milliseconds apart)
                play( b0 + 0.25 * k.m_step + 0.012 * i, k.m_length - 0.012 * i, tone[static_cast<size_t>( i )],
                      k.m_velocity );
    }
}

void writeAcid( const MelodyContext &c, uint64_t seed )
{
    const Plan    &plan = *c.m_plan;
    const Harmony &h = *c.m_harmony;
    Rng            r;
    r.seed( seed );
    const StepModel &model = corpusModel( CorpusRoleIdE::ACID );
    const StepFrame  f = frameOf( h );
    // The bar: onsets from the corpus (the first step always), accents and slides by the rules (Dok. 5; the EMP acid
    // loops carry no velocity accents and few slides, so their counts only shape where the slides fall).
    struct Step
    {
        bool m_on;
        int  m_idx;
        bool m_accent;
        bool m_slide;
    };
    Step   seq[16];
    double slideMean = 0.0;
    for ( int s = 0; s < 16; ++s ) slideMean += model.slide( s ) / 16.0;
    bool             prev = true;
    std::vector<int> ons;
    for ( int s = 0; s < 16; ++s )
    {
        seq[s].m_on = s == 0 || r.uniform() < model.onset( s, prev );
        seq[s].m_accent = r.uniform() < 0.3f;
        seq[s].m_slide = r.uniform() < 0.22 * model.slide( s ) / std::max( 1e-6, slideMean );
        seq[s].m_idx = 7;
        prev = seq[s].m_on;
        if ( seq[s].m_on ) ons.push_back( s );
    }
    // The pitches: an octave either side of the root, the first note on it.
    auto drawPitches = [&]( const std::vector<int> &fixed )
    {
        const int                                  n = static_cast<int>( ons.size() );
        std::vector<std::array<bool, CorpusAlpha>> allowed( static_cast<size_t>( n ) );
        for ( int k = 0; k < n; ++k )
            for ( int s = 0; s < CorpusAlpha; ++s )
            {
                bool ok = s <= 14 && ( !f.m_pent || ( degreeOf( s ) != 1 && degreeOf( s ) != 5 ) );
                if ( k == 0 ) ok = s == 7;
                if ( k < static_cast<int>( fixed.size() ) && fixed[static_cast<size_t>( k )] >= 0 )
                    ok = s == fixed[static_cast<size_t>( k )];
                allowed[static_cast<size_t>( k )][static_cast<size_t>( s )] = ok;
            }
        std::vector<int> out;
        if ( !sampleConstrained( model, n, allowed, nullptr, r, out ) ) return;
        for ( int k = 0; k < n; ++k ) seq[ons[static_cast<size_t>( k )]].m_idx = out[static_cast<size_t>( k )];
    };
    drawPitches( {} );
    // The bar drawn anew: its onsets, accents and slides (see above), then its pitches.
    auto drawBar = [&]()
    {
        ons.clear();
        bool before = true;
        for ( int s = 0; s < 16; ++s )
        {
            seq[s].m_on = s == 0 || r.uniform() < model.onset( s, before );
            seq[s].m_accent = r.uniform() < 0.3f;
            seq[s].m_slide = r.uniform() < 0.22 * model.slide( s ) / std::max( 1e-6, slideMean );
            seq[s].m_idx = 7;
            before = seq[s].m_on;
            if ( before ) ons.push_back( s );
        }
        drawPitches( {} );
    };
    // One riff for the track (23.12.2026). Until then two notes were drawn again every four bars and stayed so: after
    // 32 bars nothing of the line was left, and nobody could hum it. Now the riff stands; the third group of four bars
    // in every sixteen plays a variant of it -- two notes and an accent, drawn from the riff each time --, and from the
    // main drop on it is the riff's second form, two notes on from the first.
    using Riff = std::array<Step, 16>;
    auto vary = [&]( const Riff &from )
    {
        std::copy( from.begin(), from.end(), seq );
        ons.clear();
        for ( int s = 0; s < 16; ++s )
            if ( seq[s].m_on ) ons.push_back( s );
        if ( ons.size() > 2 )
        {
            std::vector<int> fixed;
            for ( int s : ons ) fixed.push_back( seq[s].m_idx );
            for ( int k = 0; k < 2; ++k )
                fixed[static_cast<size_t>( 1 + r.below( static_cast<int>( ons.size() ) - 1 ) )] = -1;
            drawPitches( fixed );
            Step &s = seq[1 + r.below( 15 )];
            s.m_accent = !s.m_accent;
        }
        Riff to;
        std::copy( seq, seq + 16, to.begin() );
        return to;
    };
    // The forms (25.12.2026). With one riff and its two-note variants a phrase of the 303 was new in 2 of 100 cases, the
    // runs of the transcribed trance pieces in 25, and an acid track lives on the change of its pattern as much as on its
    // filter. In half of the tracks the riff is a pair of bars, the second an answer to the first. Two tracks of three have
    // a second riff with a rhythm of its own: it takes the groove after the first break, the drop brings the first one
    // back, and in the drops the two change every sixteen bars. In half of them the last beat of every eighth bar jumps
    // up an octave.
    Riff riffs[3], answers[3];
    std::copy( seq, seq + 16, riffs[0].begin() );
    riffs[1] = vary( riffs[0] );
    drawBar();
    std::copy( seq, seq + 16, riffs[2].begin() );
    for ( int k = 0; k < 3; ++k ) answers[k] = vary( vary( riffs[k] ) );
    const bool pair = r.uniform() < 0.5f, anew = r.uniform() < 0.67f, lift = r.uniform() < 0.5f;
    Riff       variant = vary( riffs[0] );
    // Which form each bar plays: nothing in it looks ahead, so a performer's "now" leaves what has been played.
    std::vector<int> forms( static_cast<size_t>( plan.m_bars ), 0 );
    bool             broken = false, dropped = false;
    for ( const Section &sec : plan.m_sections )
    {
        const int start = static_cast<int>( sec.m_beat / 4.0 ), count = static_cast<int>( sec.m_length / 4.0 );
        broken = broken || sec.m_kind == SectionKindE::BREAK || sec.m_kind == SectionKindE::BREAKDOWN;
        dropped = dropped || sec.m_kind == SectionKindE::DROP;
        for ( int b = 0; b < count && start + b < plan.m_bars; ++b )
        {
            int form = dropped ? 1 : 0;
            if ( anew && sec.m_kind == SectionKindE::GROOVE && broken ) form = 2;
            if ( anew && sec.m_kind == SectionKindE::DROP && ( b / 16 ) % 2 == 1 ) form = 2;
            forms[static_cast<size_t>( start + b )] = form;
        }
    }
    for ( int bar = 0; bar < plan.m_bars; ++bar )
    {
        const int form = forms[static_cast<size_t>( bar )];
        if ( bar % 16 == 8 ) variant = vary( riffs[form] );
        if ( plan.at( bar, LayerE::ACID ) == LayerStateE::OFF ) continue;
        const Riff &now = pair && bar % 2 == 1 ? answers[form] : bar % 16 >= 8 && bar % 16 < 12 ? variant : riffs[form];
        // The line moves with the chord's root (Dok. 5: a fourth or a fifth every sixteen bars in Acid).
        const int      root = atOrAbove( h.bassPc( bar ), 28 ) + 24;
        const ScaleDef sc = scaleAt( f, h, bar );
        for ( int s = 0; s < 16; ++s )
        {
            const Step &st = now[static_cast<size_t>( s )];
            if ( !st.m_on ) continue;
            // Moved to another root the riff stays in the key: a degree the key does not have goes to its neighbour.
            const int tonic = f.m_tonicPc + h.m_shift[static_cast<size_t>( clampBar( h, bar ) )];
            auto      inKey = [&]( int p )
            {
                const int rel = ( ( p - tonic ) % 12 + 12 ) % 12;
                return chordHas( h, clampBar( h, bar ), p ) ||
                       std::find( sc.m_steps, sc.m_steps + 7, rel ) != sc.m_steps + 7;
            };
            int pitch = root + stepPitch( st.m_idx, 0, sc );
            if ( !inKey( pitch ) ) pitch += inKey( pitch - 1 ) ? -1 : 1;
            if ( lift && bar % 8 == 7 && s >= 12 && st.m_idx <= 7 ) pitch += 12;
            c.note( 4.0 * bar + 0.25 * s, st.m_slide ? 0.3 : 0.18, PartE::ACID, pitch, st.m_accent ? 1.0f : 0.75f, 0,
                    st.m_accent, st.m_slide );
        }
    }
}

}   // namespace parh
