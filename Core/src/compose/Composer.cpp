/**
 * @file Composer.cpp
 * @brief The composer (Composer.h): plan, harmony, parts, effects, automation.
 * @author Rene Weller
 */
#include "parh/compose/Composer.h"
#include "parh/compose/Harmony.h"
#include "parh/compose/Melody.h"
#include "parh/Dsp.h"
#include "parh/Presets.h"
#include "parh/synth/Sfx.h"
#include <algorithm>
#include <bitset>
#include <cmath>
#include <functional>
#include <iterator>

namespace parh
{

/** @brief the units' names, in the order of their streams (a reroll names one) */
const char *const UnitNames[UnitCount] = { "form", "matrix", "energy", "harmony",   "motif", "lead", "bass",  "acid",
                                           "arp",  "pluck",  "piano",  "orchestra", "drums", "fx",   "sounds" };

std::string camelotLabel( int key, bool major )
{
    static const int Minor[12] = { 5, 12, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10 };
    static const int Major[12] = { 8, 3, 10, 5, 12, 7, 2, 9, 4, 11, 6, 1 };
    const int        k = ( ( key % 12 ) + 12 ) % 12;
    return std::to_string( major ? Major[k] : Minor[k] ) + ( major ? "B" : "A" );
}

namespace
{

// The kit's lanes (Params.cpp, DefaultKit).
constexpr PartE Ch = PartE::PERC1;       ///< the closed hat's lane
constexpr PartE Oh = PartE::PERC2;       ///< the open hat's lane
constexpr PartE Clap = PartE::PERC3;     ///< the clap's lane
constexpr PartE Snare = PartE::PERC4;    ///< the snare's lane
constexpr PartE Ride = PartE::PERC5;     ///< the ride's lane
constexpr PartE Crash = PartE::PERC6;    ///< the crash's lane
constexpr PartE Shaker = PartE::PERC7;   ///< the shaker's lane
constexpr PartE Tamb = PartE::PERC8;     ///< the tambourine's lane
constexpr PartE Conga = PartE::PERC9;    ///< the conga's lane
constexpr PartE Tom = PartE::PERC10;     ///< the tom's lane

/**
 * @brief Whether bar @p bar of @p p lies in a drop.
 * @param[in] p    the plan
 * @param[in] bar  the bar
 * @return true in a drop
 */
bool isDrop( const Plan &p, int bar )
{
    const int s = p.sectionAt( bar );
    return s >= 0 && p.m_sections[static_cast<size_t>( s )].m_kind == SectionKindE::DROP;
}
/**
 * @brief Whether @p v holds @p x.
 * @param[in] v  the values
 * @param[in] x  the value
 * @return true when it is among them
 */
bool contains( const std::vector<int> &v, int x )
{
    return std::find( v.begin(), v.end(), x ) != v.end();
}

/**
 * @brief The filter runs of the pluck, the lead and the arp, and the main drop's own colour (23.12.2026). Until then these
 *        filters were shut or open, a step every eight bars; 73 % of the tonal parts did not move for 32 bars and more.
 *
 * - Shut in the plan: a long opening over the whole stretch, three to four octaves (poly.cutoff is ten octaves wide),
 *   up to the preset's own cutoff where a drop follows, the resonance rising with it and back on the drop.
 * - In a build now and then a wobble instead, its rate climbing from halves to sixteenths.
 * - Open: a slow arc, each voice's of its own length, so no two move together; and in every second phrase of 16 bars one
 *   of the voices makes a run at its end: a dive over the last bar that snaps open on the one, or two bars of a stepped
 *   filter.
 * - The main drop: two or three of the sound's own knobs moved from where the first drop had them.
 *
 * A voice's cutoff has one gesture at a time (Deck.cpp: the last begun counts), so every run is written here.
 * @param[in,out] sc    the score
 * @param[in]     plan  the track's plan
 * @param[in]     p     the knobs
 * @param[in]     seed  the stream's seed
 */
void writeFilterRuns( Score &sc, const Plan &plan, const ParamStore &p, uint64_t seed )
{
    Rng r;
    r.seed( seed );
    auto ramp = [&]( int id, double beat, double len, float from, float to, GestureShapeE shape )
    { sc.m_gestures.push_back( Gesture{ id, beat, len, from, to, shape, 0 } ); };
    struct Voice
    {
        LayerE        m_layer;      ///< its layer in the plan
        PolyInstanceE m_instance;   ///< its synth
        float         m_low;        ///< the cutoff's offset where the plan shuts it
        int           m_arc;        ///< the length of its slow arc, bars
    };
    const Voice voices[3] = { { LayerE::PLUCK, PolyInstanceE::PLUCK, -0.32f, 8 + 8 * r.below( 2 ) },
                              { LayerE::LEAD, PolyInstanceE::LEAD, -0.36f, 16 },
                              { LayerE::ARP, PolyInstanceE::ARP, -0.32f, r.below( 2 ) == 0 ? 12 : 32 } };
    // Which voice makes the run at the end of a phrase of 16 bars (-1: none), and which run.
    std::vector<std::pair<int, int>> runs( static_cast<size_t>( plan.m_bars / 16 + 1 ), { -1, 0 } );
    for ( size_t k = 0; k < runs.size(); ++k )
    {
        const int   voice = r.below( 3 ), kind = r.uniform() < 0.6f ? 0 : 1;   // 0 the dive, 1 the stepped filter
        const float coin = r.uniform();
        if ( coin < 0.5f ) runs[k] = { voice, kind };
    }
    for ( int v = 0; v < 3; ++v )
    {
        const Voice &vo = voices[v];
        const int    cut = p.id( ModuleE::POLY, static_cast<int>( vo.m_instance ), poly::CUTOFF );
        const int    res = p.id( ModuleE::POLY, static_cast<int>( vo.m_instance ), poly::RESONANCE );
        Rng          vr;
        vr.seed( mixSeed( seed, static_cast<uint64_t>( v ) + 1 ) );
        int bar = 0;
        while ( bar < plan.m_bars )
        {
            const LayerStateE st = plan.at( bar, vo.m_layer );
            const int         sec = plan.sectionAt( bar );
            // The stretch: the bars from here in one state (a shut one across sections, an open one within its own).
            int end = bar + 1;
            while ( end < plan.m_bars && plan.at( end, vo.m_layer ) == st &&
                    ( st == LayerStateE::FILTERED || plan.sectionAt( end ) == sec ) )
                ++end;
            const double at = 4.0 * bar, beats = 4.0 * ( end - bar );
            const int    next = end < plan.m_bars ? plan.sectionAt( end ) : -1;
            const bool   intoDrop =
                next >= 0 && next != sec && plan.m_sections[static_cast<size_t>( next )].m_kind == SectionKindE::DROP;
            const bool build =
                sec >= 0 && plan.m_sections[static_cast<size_t>( sec )].m_kind == SectionKindE::BUILD && end - bar >= 7;
            if ( st == LayerStateE::OFF )
            {
                ramp( cut, at, 0.0, 0.0f, 0.0f, GestureShapeE::STEP );
            }
            else if ( build && intoDrop && vr.uniform() < 0.3f )
            {
                // The wobble that speeds up: triangles of a half, a quarter, an eighth and a sixteenth note around a
                // centre that climbs, two bars each, the last bar open.
                double b = at;
                while ( b < at + beats - 4.0 )
                {
                    const double left = at + beats - b;
                    const double period = left > 24.0 ? 2.0 : left > 16.0 ? 1.0 : left > 8.0 ? 0.5 : 0.25;
                    const float  centre = vo.m_low * static_cast<float>( 0.75 * left / beats );
                    ramp( cut, b, 0.5 * period, centre - 0.09f, centre + 0.09f, GestureShapeE::LINEAR );
                    ramp( cut, b + 0.5 * period, 0.5 * period, centre + 0.09f, centre - 0.09f, GestureShapeE::LINEAR );
                    b += period;
                }
                ramp( cut, b, 4.0, vo.m_low * 0.4f, 0.0f, GestureShapeE::EASE_IN );
            }
            else if ( st == LayerStateE::FILTERED || build )
            {
                // The long opening. To the preset's cutoff where a drop follows, else half way: the drop's is the last.
                const float to = intoDrop ? 0.0f : vo.m_low * 0.35f;
                ramp( cut, at, beats, vo.m_low, to, GestureShapeE::MINIMUM_JERK );
                if ( intoDrop && beats >= 16.0 )
                {
                    ramp( res, at, beats, 0.0f, 0.14f, GestureShapeE::EASE_IN );
                    ramp( res, at + beats, 0.5, 0.14f, 0.0f, GestureShapeE::LINEAR );
                }
            }
            else
            {
                // Open: the slow arc from phrase to phrase, a run at the end of some.
                float last = 0.0f;
                for ( int b = bar; b < end; )
                {
                    const int   phraseEnd = std::min( end, ( b / 16 + 1 ) * 16 );
                    const auto &run = runs[static_cast<size_t>( b / 16 )];
                    const bool  mine = run.first == v && phraseEnd % 16 == 0 && phraseEnd - b >= 8;
                    const int   runBars = !mine ? 0 : run.second == 0 ? 1 : 2;
                    for ( int a = b; a < phraseEnd - runBars; )
                    {
                        const int   n = std::min( vo.m_arc - a % vo.m_arc, phraseEnd - runBars - a );
                        const float to = ( last < -0.02f ? 0.02f : -0.13f ) + 0.08f * vr.uniform();
                        ramp( cut, 4.0 * a, 4.0 * n, last, to, GestureShapeE::MINIMUM_JERK );
                        last = to;
                        a += n;
                    }
                    const double from = 4.0 * ( phraseEnd - runBars );
                    if ( mine && run.second == 0 )
                    {
                        ramp( cut, from, 3.9, last, -0.27f, GestureShapeE::EASE_IN );
                        ramp( cut, from + 3.9, 0.1, -0.27f, 0.02f, GestureShapeE::LINEAR );
                        last = 0.02f;
                    }
                    else if ( mine )
                    {
                        for ( int s = 0; s < 4 * 4 * runBars; ++s )
                        {
                            const float to = -0.06f + 0.12f * vr.bipolar();
                            ramp( cut, from + 0.25 * s, 0.03, last, to, GestureShapeE::LINEAR );
                            last = to;
                        }
                    }
                    b = phraseEnd;
                }
            }
            bar = end;
        }
        // The main drop in another colour than the first: two or three of the voice's own knobs moved for its length.
        const int mainDrop = plan.m_mainDrop;
        if ( mainDrop < 0 ) continue;
        const Section &d = plan.m_sections[static_cast<size_t>( mainDrop )];
        const struct
        {
            int   m_knob;    ///< the knob
            float m_reach;   ///< how far it moves, normalised
        } colours[] = { { poly::ENV_AMOUNT, 0.10f },
                        { poly::FILTER_DECAY, 0.14f },
                        { poly::POSITION, 0.30f },
                        { poly::FM_INDEX, 0.14f },
                        { poly::AMP_RELEASE, 0.08f } };
        for ( const auto &k : colours )
        {
            const float to = k.m_reach * ( vr.uniform() < 0.65f ? 1.0f : -0.6f );
            if ( vr.uniform() >= 0.55f ) continue;
            const int id = p.id( ModuleE::POLY, static_cast<int>( vo.m_instance ), k.m_knob );
            ramp( id, d.m_beat, 0.0, 0.0f, to, GestureShapeE::STEP );
            ramp( id, d.m_beat + d.m_length, 0.0, 0.0f, 0.0f, GestureShapeE::STEP );
        }
    }
}

/**
 * @brief What a track's drums play in every bar (24.12.2026): the kick, the clap on two and four are the style's, everything
 *        else is the track's own. A mask holds a bar's sixteen steps, bit 0 its first; the second of each pair is the last bar
 *        of every four. Until now all tracks shared one conga, one tambourine and one ride and had one of two hats; of
 *        sixteen of fifty trance drum kits fifteen have a closed hat of their own and thirteen a percussion of their own.
 *
 *        The strokes weigh differently since 28.12.2026. In sixty trance loops (hats, tops, drums) the closed hat lies 6.7 dB
 *        under the off-beat on the beat, 12.4 on its second sixteenth and 6.8 on its last, the same in every beat; the
 *        percussion's beats differ by 4 to 6 dB, and of a hundred percussion figures 57 are two or four bars long.
 */
struct DrumKit
{
    uint16_t m_closed[2] = {};       ///< the closed hat
    uint16_t m_open[2] = {};         ///< the open hat
    uint16_t m_ride = 0;             ///< the ride
    uint16_t m_shaker[2] = {};       ///< the shaker, where it plays instead of the conga
    uint16_t m_conga[4] = {};        ///< the conga, four bars
    uint16_t m_tamb = 0;             ///< the tambourine
    uint16_t m_ghostClap = 0;        ///< soft claps in the last bar of eight, before the one
    int      m_congaTone[16] = {};   ///< the conga's tones, semitones about its own
    bool     m_tomFill = false;      ///< whether a tom leads back into a groove
    float    m_closedVel[4] = {};    ///< the closed hat's velocity on the beat's four sixteenths
    float    m_shakerVel[4] = {};    ///< the shaker's
    float    m_congaVel[2][16] = {};   ///< the conga's, two bars: full strokes and soft ones
    bool     m_handsToo = false;   ///< whether the conga joins the shaker (two loops at once, as a trance kit has them)
    int      m_ghostEvery = 8;     ///< in the last bar of how many the soft claps come
};

/**
 * @brief A drum's bar: a cell of four, eight or sixteen steps drawn step by step, repeated over the bar.
 * @param[in,out] r       the random stream
 * @param[in]     chance  the chance of each step of a beat
 * @param[in]     beat    how often the cell is one beat long
 * @param[in]     half    how often it is half a bar
 * @param[in]     least   the fewest strokes of a bar
 * @param[in]     most    the most
 * @return the mask
 */
uint16_t drawBar( Rng &r, const float ( &chance )[4], float beat, float half, int least, int most )
{
    const float u = r.uniform();
    const int   cell = u < beat ? 4 : ( u < beat + half ? 8 : 16 );
    unsigned    mask = 0;
    for ( int tries = 0; tries < 24; ++tries )
    {
        mask = 0;
        for ( int i = 0; i < cell; ++i )
            if ( r.uniform() < chance[i % 4] )
                for ( int k = i; k < 16; k += cell ) mask |= 1u << k;
        const int n = static_cast<int>( std::bitset<16>( mask ).count() );
        if ( n >= least && n <= most ) break;
    }
    return static_cast<uint16_t>( mask );
}

/**
 * @brief The velocity of a kit stroke @p db away from one at @p top.
 * @param[in] top  the loudest stroke's velocity
 * @param[in] db   how much louder it sounds, dB (negative: softer)
 * @return the velocity
 */
float stroke( float top, float db )
{
    return clampv( top * std::pow( 10.0f, db / KitDbPerDecade ), 0.05f, 1.0f );
}

/**
 * @brief The accents of a track's kit and the percussion's longer figures (28.12.2026), on a stream of their own: the masks
 *        drawn before stay what they were.
 * @param[in]     seed  the seed
 * @param[in,out] k     the kit: its conga's first bar and its last one are drawn
 */
void drawAccents( uint64_t seed, DrumKit &k )
{
    Rng r;
    r.seed( seed );
    const auto between = [&r]( float lo, float hi ) { return lo + ( hi - lo ) * r.uniform(); };
    // The closed hat, one beat long: the quartiles of the loops against the off-beat.
    const float hatBeat = between( -10.0f, -4.5f ), hatSecond = between( -15.0f, -8.0f );
    const float hatLast = std::max( hatSecond + 1.5f, between( -10.0f, -3.0f ) );
    const float hat[4] = { hatBeat, hatSecond, 0.0f, hatLast };
    // The shaker leans on the off-beat or, as in the transcriptions, on the beat.
    static const float Shapes[2][4] = { { -6.0f, -11.0f, 0.0f, -7.0f }, { 0.0f, -9.0f, -4.0f, -8.0f } };
    const float ( &shape )[4] = Shapes[r.uniform() < 0.6f ? 0 : 1];
    for ( int s = 0; s < 4; ++s )
    {
        k.m_closedVel[s] = stroke( 0.85f, hat[s] );
        k.m_shakerVel[s] = stroke( 0.72f, shape[s] == 0.0f ? 0.0f : shape[s] + between( -2.0f, 2.0f ) );
    }
    // The conga's figure is one, two or four bars long: the second bar keeps the first one's opening and answers it, the
    // fourth turns back.
    static const float Answer[4] = { 0.2f, 0.3f, 0.45f, 0.45f };
    const uint16_t     first = k.m_conga[0], last = k.m_conga[3];
    const uint16_t     answer =
        static_cast<uint16_t>( ( first & 0x00FFu ) | ( drawBar( r, Answer, 0.0f, 0.0f, 3, 8 ) & 0xFF00u ) );
    const uint16_t turn =
        static_cast<uint16_t>( ( answer & 0x0FFFu ) | ( 0x1000u << r.below( 4 ) ) | ( 0x1000u << r.below( 4 ) ) );
    const float length = r.uniform();
    k.m_conga[1] = length < 0.3f ? first : answer;
    k.m_conga[2] = first;
    k.m_conga[3] = length < 0.3f ? last : length < 0.65f ? answer : turn;
    // Its strokes: full ones, mostly on the beat and the off-beat, and soft ones between them.
    static const float Full[4] = { 0.65f, 0.25f, 0.65f, 0.45f };
    for ( int bar = 0; bar < 2; ++bar )
        for ( int s = 0; s < 16; ++s )
            k.m_congaVel[bar][s] =
                stroke( 0.75f, r.uniform() < Full[s % 4] ? between( -2.0f, 0.0f ) : between( -11.0f, -7.0f ) );
    k.m_handsToo = r.uniform() < 0.6f;
    // Soft claps: in every eighth bar until now; in the transcriptions a third of the claps and snares lies off the beat.
    if ( r.uniform() < 0.35f )
    {
        static const uint16_t Around[4] = { 0x0280, 0x0080, 0x8200,
                                            0x8080 };   // about the third beat, before the first
        k.m_ghostClap = Around[r.below( 4 )];
    }
    static const int Every[3] = { 8, 4, 2 };
    k.m_ghostEvery = Every[r.below( 3 )];
}

/**
 * @brief The drums of a track.
 * @param[in] seed    the seed
 * @param[in] hats16  whether the closed hat runs in sixteenths (else it is a sparse one)
 * @return the kit
 */
DrumKit drawDrumKit( uint64_t seed, bool hats16 )
{
    Rng     r;
    DrumKit k;
    r.seed( seed );
    // The closed hat: the running sixteenths in one track of four of those that have them, else a figure of its own that
    // leaves the kick alone mostly. The kits strike 16 % of the kicks and about half of every other sixteenth.
    static const float Dense[4] = { 0.35f, 0.75f, 0.6f, 0.8f }, Sparse[4] = { 0.15f, 0.45f, 0.5f, 0.5f };
    k.m_closed[0] = hats16 ? ( r.uniform() < 0.25f ? uint16_t{ 0xFFFF } : drawBar( r, Dense, 0.4f, 0.35f, 7, 15 ) )
                           : drawBar( r, Sparse, 0.35f, 0.35f, 3, 8 );
    // The open hat has the off-beat, that is the style; in one track of three one stroke moves or is added.
    k.m_open[0] = 0x4444;
    if ( r.uniform() < 0.35f )
    {
        static const uint16_t Others[5] = { 0xC444, 0x4C44, 0x8444, 0x4044, 0x4C4C };
        k.m_open[0] = Others[r.below( 5 )];
    }
    static const uint16_t Rides[4] = { 0x5555, 0x4444, 0x1111, 0xD5D5 };
    k.m_ride = Rides[r.uniform() < 0.45f ? 0 : 1 + r.below( 3 )];
    static const uint16_t Shakers[5] = { 0xFFFF, 0xEEEE, 0xDDDD, 0x7777, 0xDFDD };
    k.m_shaker[0] = Shakers[r.below( 5 )];
    static const uint16_t Tambs[5] = { 0x4444, 0x1010, 0xAAAA, 0x4848, 0xC444 };
    k.m_tamb = Tambs[r.uniform() < 0.35f ? 0 : 1 + r.below( 4 )];
    // The conga: two to six strokes, more of them after the second beat, in two or three tones.
    static const float Hand[4] = { 0.15f, 0.25f, 0.4f, 0.35f };
    k.m_conga[0] = drawBar( r, Hand, 0.0f, 0.45f, 2, 6 );
    static const int Tones[3] = { 0, -5, 3 };
    const int        tones = 2 + r.below( 2 );
    for ( int &t : k.m_congaTone ) t = Tones[r.below( tones )];
    // The last bar of four: a stroke or two more or fewer towards the next one, in every third to second track.
    const auto turned = [&r]( uint16_t mask, float chance )
    {
        if ( r.uniform() >= chance ) return mask;
        unsigned m = mask;
        for ( int n = 0; n < 2; ++n ) m ^= 1u << ( 9 + r.below( 7 ) );
        return static_cast<uint16_t>( m );
    };
    k.m_closed[1] = turned( k.m_closed[0], 0.3f );
    k.m_open[1] = r.uniform() < 0.25f ? static_cast<uint16_t>( k.m_open[0] ^ 0x8000 ) : k.m_open[0];
    k.m_shaker[1] = turned( k.m_shaker[0], 0.3f );
    k.m_conga[3] = turned( k.m_conga[0], 0.45f );
    if ( r.uniform() < 0.45f )
    {
        static const uint16_t Ghosts[4] = { 0x8000, 0x4000, 0xA000, 0x0800 };
        k.m_ghostClap = Ghosts[r.below( 4 )];
    }
    k.m_tomFill = r.uniform() < 0.5f;
    drawAccents( mixSeed( seed, 0x414343454E54ull ), k );   // "ACCENT"
    return k;
}

/** @brief A track's bass figure (24.12.2026): which sixteenths play, on which tone, and how every fourth bar ends. */
struct BassLine
{
    uint16_t m_mask = 0xEEEE;     ///< the bar's sixteenths, bit 0 the downbeat
    uint16_t m_second = 0xEEEE;   ///< ... in the second bar of every pair (the same, or one beat leaning another way)
    uint16_t m_ending = 0xEEEE;   ///< ... in every fourth bar
    int      m_tone[8] = {};      ///< per sixteenth of two beats: 0 the root, 1 its octave, 2 the chord's fifth
    bool     m_pickup = false;    ///< the fourth bar's last note is the next chord's root
};

/**
 * @brief Draws the track's bass figure.
 *
 * Until 24.12.2026 a track played its pattern on the root alone, the same in every bar: three rhythms among sixteen
 * tracks and no octave. 106 bass lines of trance packs have seven, 17 % of their moves are octaves, and one bar in ten
 * leaves the figure (work with Tools/melodycheck.py's material). The pattern stays what the planner drew; the figure
 * says how it is played.
 * @param[in] pattern  the planner's pattern
 * @param[in] seed     the seed
 * @return the figure
 */
BassLine drawBassLine( BassPatternE pattern, uint64_t seed )
{
    Rng r;
    r.seed( seed );
    BassLine l;
    if ( pattern == BassPatternE::ACID )
    {   // the 303 carries the figure; the bass its off-beat, in half of the tracks with a sixteenth more or an octave
        static const uint16_t Under[4] = { 0x4444, 0xC444, 0x44C4, 0x6444 };   // ..x.; ..xx at 4; at 2; .xx. at 4
        static const float    UnderWeights[4] = { 0.5f, 0.2f, 0.15f, 0.15f };
        l.m_mask = l.m_second = Under[drawWeighted( UnderWeights, 4, r.uniform() )];
        l.m_ending = r.uniform() < 0.5f ? static_cast<uint16_t>( ( l.m_mask & 0x0FFFu ) | 0xE000u ) : l.m_mask;
        if ( r.uniform() < 0.4f ) l.m_tone[7] = 1;
        return l;
    }
    // The rhythm: the plain pattern for most, else one beat of the bar that leans the other way.
    static const uint16_t Rolling[6] = {
        0xEEEE, 0xCEEE, 0xEECE, 0xEAEE, 0x4A4A, 0xA4A4
    };   // .xxx; ..xx at 4, at 2; .x.x; two syncopated ones
    static const uint16_t Gallop[4] = { 0xCCCC, 0xECCC, 0xCCEC, 0xACCC };   // ..xx; .xxx at 4, at 2; .x.x at 4
    static const uint16_t Offbeat[5] = { 0x4444, 0xC444, 0xA444, 0xC4C4,
                                         0x4848 };   // ..x.; ..xx at 4; .x.x at 4; at 2 and 4; ...x..x. twice
    static const float    Six[6] = { 0.52f, 0.13f, 0.1f, 0.07f, 0.12f, 0.06f }, Four[4] = { 0.5f, 0.2f, 0.15f, 0.15f },
                          Five[5] = { 0.46f, 0.18f, 0.13f, 0.13f, 0.1f };
    if ( pattern == BassPatternE::ROLLING )
        l.m_mask = Rolling[drawWeighted( Six, 6, r.uniform() )];
    else if ( pattern == BassPatternE::GALLOP )
        l.m_mask = Gallop[drawWeighted( Four, 4, r.uniform() )];
    else
        l.m_mask = Offbeat[drawWeighted( Five, 5, r.uniform() )];
    // The second bar of every pair (25.12.2026): in the bass lines of 152 whole trance pieces the main rhythm holds four
    // bars of five, in ours it held all but every fourth. In two tracks of five one beat of it leans another way.
    l.m_second = l.m_mask;
    if ( r.uniform() < 0.4f )
    {
        static const uint16_t Beats[4] = { 0xE, 0xC, 0xA, 0x4 };
        const int             q = 1 + 2 * r.below( 2 );   // the second or the fourth beat
        l.m_second =
            static_cast<uint16_t>( ( l.m_mask & ~( 0xFu << ( 4 * q ) ) ) | ( Beats[r.below( 4 )] << ( 4 * q ) ) );
    }
    // The ending: the last beat filled or thinned.
    static const uint16_t Last[4] = { 0xE000, 0xC000, 0xA000, 0x4000 };
    l.m_ending = r.uniform() < 0.6f ? static_cast<uint16_t>( ( l.m_mask & 0x0FFFu ) | Last[r.below( 4 )] ) : l.m_mask;
    l.m_pickup = ( l.m_ending & 0x8000u ) != 0 && r.uniform() < 0.4f;
    // The tones, the off-beat always the root: the sub plays it there.
    static const int Tones[7][8] = { { 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0, 0, 0, 1 }, { 0, 1, 0, 0, 0, 1, 0, 0 },
                                     { 0, 1, 0, 1, 0, 1, 0, 1 }, { 0, 0, 0, 0, 0, 0, 0, 1 }, { 0, 0, 0, 2, 0, 0, 0, 1 },
                                     { 0, 0, 0, 0, 0, 0, 0, 2 } };
    static const float ToneWeights[7] = { 0.34f, 0.16f, 0.08f, 0.08f, 0.18f, 0.08f, 0.08f };
    const int          t = drawWeighted( ToneWeights, 7, r.uniform() );
    std::copy( std::begin( Tones[t] ), std::end( Tones[t] ), l.m_tone );
    return l;
}

/** @brief A walking bass: a longer note in every beat of two bars, off the beat. */
struct WalkLine
{
    int m_step[2][4] = {};     ///< the sixteenth of the beat it starts on (1 .. 3)
    int m_length[2][4] = {};   ///< its length in sixteenths
    int m_tone[2][4] = {};     ///< 0 the root, 1 its octave, 2 the chord's fifth
};

/**
 * @brief Draws a walking bass: mostly on the "and", now and then a sixteenth early or late, the first note on the root;
 *        the second bar keeps the first one's opening and answers it.
 * @param[in] seed  the seed
 * @return the two bars
 */
WalkLine drawWalk( uint64_t seed )
{
    Rng r;
    r.seed( seed );
    static const float Steps[3] = { 0.12f, 0.62f, 0.26f };
    static const float Tones[3] = { 0.44f, 0.28f, 0.28f };
    WalkLine           w;
    for ( int bar = 0; bar < 2; ++bar )
        for ( int q = 0; q < 4; ++q )
        {
            const int  step = 1 + drawWeighted( Steps, 3, r.uniform() );
            const int  tone = q == 0 ? 0 : drawWeighted( Tones, 3, r.uniform() );
            const int  length = r.uniform() < 0.5f ? 2 : 1;
            const bool keep = bar == 1 && q < 2;
            w.m_step[bar][q] = keep ? w.m_step[0][q] : step;
            w.m_tone[bar][q] = keep ? w.m_tone[0][q] : tone;
            w.m_length[bar][q] = keep ? w.m_length[0][q] : length;
        }
    return w;
}

/**
 * @brief The spinning riff (ApproachE::SPIN; Iler 2011): over the last four bars before the drop the leading voice says its
 *        own figure in ever shorter pieces -- half a bar, a beat, half a beat -- as a snare roll does with its strokes.
 *        Every bar takes the piece from its own beginning, so the chord under it is its own.
 * @param[in] c  the context: the plan, and the score it writes to
 */
void spinRiffs( const MelodyContext &c )
{
    const Plan         &plan = *c.m_plan;
    Score              &sc = *c.m_score;
    static const PartE  Order[] = { PartE::LEAD, PartE::PIANO, PartE::PLUCK, PartE::ACID, PartE::ARP };
    static const double Unit[4] = { 2.0, 2.0, 1.0, 0.5 };
    for ( size_t si = 0; si + 1 < plan.m_sections.size(); ++si )
    {
        const Section &s = plan.m_sections[si];
        if ( plan.m_approaches[si] != ApproachE::SPIN || s.m_length < 16.0 ) continue;
        const double from = s.m_beat + s.m_length - 16.0, to = s.m_beat + s.m_length;
        // The first of the voices that plays there.
        PartE riff = PartE::COUNT;
        for ( PartE q : Order )
        {
            int count = 0;
            for ( const NoteEvent &n : sc.m_notes )
                count += n.m_part == q && n.m_voice == 0 && n.m_beat >= from - 1e-9 && n.m_beat < to - 1e-9;
            if ( count < 6 ) continue;
            riff = q;
            break;
        }
        if ( riff == PartE::COUNT ) continue;
        std::vector<NoteEvent> own;
        const auto             inside = [&]( const NoteEvent &n )
        { return n.m_part == riff && n.m_voice == 0 && n.m_beat >= from - 1e-9 && n.m_beat < to - 1e-9; };
        std::copy_if( sc.m_notes.begin(), sc.m_notes.end(), std::back_inserter( own ), inside );
        sc.m_notes.erase( std::remove_if( sc.m_notes.begin(), sc.m_notes.end(), inside ), sc.m_notes.end() );
        for ( int bar = 0; bar < 4; ++bar )
        {
            const double b0 = from + 4.0 * bar, unit = Unit[bar];
            // The piece begins with the bar's first note (a figure may enter on the and).
            double first = b0 + 4.0;
            for ( const NoteEvent &n : own )
                if ( n.m_beat >= b0 - 1e-9 && n.m_beat < b0 + 4.0 - 1e-9 ) first = std::min( first, n.m_beat );
            const double anchor = b0 + std::floor( ( first - b0 ) / unit + 1e-9 ) * unit;
            for ( const NoteEvent &n : own )
            {
                if ( n.m_beat < anchor - 1e-9 || n.m_beat >= anchor + unit - 1e-9 || first >= b0 + 4.0 ) continue;
                for ( double at = b0; at < b0 + 4.0 - 1e-9; at += unit )
                {
                    NoteEvent again = n;
                    again.m_beat = at + ( n.m_beat - anchor );
                    again.m_length = std::min( n.m_length, unit - ( n.m_beat - anchor ) );
                    if ( !c.silent( again.m_beat, riff ) ) sc.m_notes.push_back( again );
                }
            }
        }
    }
}

}   // namespace

Score composeTrack( const ParamStore &p, uint64_t seed, const TrackRequest &req, const Curation *cur,
                    const std::string &unit, TrackInfo *info )
{
    StyleProfile prof = req.m_profile != nullptr ? *req.m_profile : profileOf( p );
    if ( req.m_prefs != nullptr )   // the player's ratings on the forms (Preferences.h)
        for ( int i = 0; i < FormTemplates; ++i ) prof.m_forms[static_cast<size_t>( i )] *= req.m_prefs->m_form[i];
    const UnitStreamT stream = [&]( const std::string &name )
    { return unitSeed( seed, name, cur != nullptr ? cur->count( unit + name ) : 0 ); };
    // (The energy draws on its own stream: the pad's opening follows it, -0.4 + 0.07 per point.)
    auto       padOpen = []( float e ) { return -0.4f + 0.07f * e; };
    const bool autoKnobs = p.getBool( p.id( ModuleE::COMPOSE, 0, compose::AUTO ) );

    // Tempo, key, length.
    Rng hr;
    hr.seed( mixSeed( stream( "harmony" ), 0x4B455953ull ) );   // "KEYS" (the progression draws on the stream itself)
    float bpm = req.m_bpm > 0.0f ? req.m_bpm : p.get( p.id( ModuleE::COMPOSE, 0, compose::BPM ) );
    if ( req.m_bpm <= 0.0f && autoKnobs )
        bpm = std::round( ( prof.m_bpmLow + ( prof.m_bpmHigh - prof.m_bpmLow ) * hr.uniform() ) * 2.0f ) * 0.5f;
    int key = p.getInt( p.id( ModuleE::COMPOSE, 0, compose::KEY ) ),
        scale = p.getInt( p.id( ModuleE::COMPOSE, 0, compose::SCALE ) );
    if ( autoKnobs ) drawKey( prof, hr, key, scale );
    if ( req.m_key >= 0 ) key = req.m_key;
    if ( req.m_scale >= 0 ) scale = req.m_scale;
    float minutes = p.get( p.id( ModuleE::COMPOSE, 0, compose::MINUTES ) );
    Rng   fr;
    fr.seed( mixSeed( stream( "form" ), 0x4D494E53ull ) );   // "MINS" (the planner draws on the stream itself)
    if ( autoKnobs ) minutes = prof.m_minutesLow + ( prof.m_minutesHigh - prof.m_minutesLow ) * fr.uniform();
    const int askBars =
        req.m_bars > 0 ? req.m_bars : std::max( 64, static_cast<int>( std::lround( minutes * bpm / 4.0 ) ) );

    std::vector<Rewrite> rewrites = req.m_earlier;
    if ( req.m_rewriteBar >= 0 ) rewrites.push_back( { req.m_rewriteBar, req.m_rewriteKind } );
    const Plan    plan = planTrackRewritten( prof, askBars, stream, req.m_mixable, rewrites, req.m_opener );
    const Harmony harm = composeHarmony( plan, prof, key, scale, stream( "harmony" ) );

    Score sc;
    sc.clear( bpm );
    sc.m_seed = seed;
    sc.m_keyRoot = key;
    sc.m_scale = scale;
    sc.m_lengthBeats = 4.0 * plan.m_bars;
    sc.m_sections = plan.m_sections;
    sc.m_layers = plan.m_blocks;
    for ( const Section &s : plan.m_sections )
        sc.m_markers.push_back( Marker{ s.m_beat, SectionNames[static_cast<int>( s.m_kind )] } );

    MelodyContext mc;
    mc.m_plan = &plan;
    mc.m_harmony = &harm;
    mc.m_score = &sc;
    mc.m_humanize = p.get( p.id( ModuleE::COMPOSE, 0, compose::HUMANIZE ) ) * 0.01f;
    mc.m_velSeed = mixSeed( seed, 0x56454Cull );   // "VEL"
    mc.m_piano = prof.m_lead == LeadKindE::PIANO;
    mc.m_anthemShare = mc.m_piano ? 1.0f : 0.7f;
    mc.m_pluckTune = prof.m_lead == LeadKindE::PLUCK_ARP || prof.m_lead == LeadKindE::PAD;
    auto note = [&]( double beat, double len, PartE part, int pitch, float v, int shift = 0, bool accent = false,
                     bool slide = false ) { mc.note( beat, len, part, pitch, v, shift, accent, slide ); };

    // ------------------------------------------------------------------------------------------ drums
    Rng dr;
    dr.seed( stream( "drums" ) );
    const bool    hats16 = dr.uniform() < prof.m_hats16;
    const bool    shakerLoop = dr.uniform() < prof.m_shaker;
    const DrumKit kit = drawDrumKit( mixSeed( stream( "drums" ), 0x4B4954ull ), hats16 );   // "KIT"
    for ( int bar = 0; bar < plan.m_bars; ++bar )
    {
        const double      b0 = 4.0 * bar;
        const bool        kick = plan.at( bar, LayerE::KICK ) == LayerStateE::ON && !contains( plan.m_miniBreaks, bar );
        const LayerStateE ch = plan.at( bar, LayerE::CLOSED_HAT ), oh = plan.at( bar, LayerE::OPEN_HAT );
        const int         sec = plan.sectionAt( bar );
        const SectionKindE kind = sec >= 0 ? plan.m_sections[static_cast<size_t>( sec )].m_kind : SectionKindE::GROOVE;
        const int          turn = bar % 4 == 3 ? 1 : 0;   // the last bar of four
        const auto         strikes = []( uint16_t mask, int step ) { return ( ( mask >> step ) & 1u ) != 0; };
        for ( int q = 0; q < 4; ++q )
        {
            if ( !plan.m_beatless ) note( b0 + q, 0.25, PartE::GHOST, 36, 1.0f );
            if ( kick ) note( b0 + q, 0.25, PartE::KICK, 36, 1.0f );
            if ( plan.at( bar, LayerE::CLAP ) == LayerStateE::ON && ( q == 1 || q == 3 ) )
                note( b0 + q, 0.25, Clap, 39, 0.9f );
            for ( int s = 0; s < 4; ++s )
            {
                const int          step = q * 4 + s;
                const double       at = b0 + 0.25 * step;
                if ( plan.at( bar, LayerE::CLAP ) == LayerStateE::ON &&
                     bar % kit.m_ghostEvery == kit.m_ghostEvery - 1 && strikes( kit.m_ghostClap, step ) )
                    note( at, 0.1, Clap, 39, 0.4f );
                if ( plan.at( bar, LayerE::RIDE ) == LayerStateE::ON && strikes( kit.m_ride, step ) )
                    note( at, 0.25, Ride, 51, s == 2 ? 0.65f : s == 0 ? 0.55f : 0.45f );
                const bool open = oh != LayerStateE::OFF && strikes( kit.m_open[turn], step );
                if ( open ) note( at, 0.25, Oh, 46, s == 2 ? 0.85f : 0.6f );
                if ( ch != LayerStateE::OFF && !open && strikes( kit.m_closed[turn], step ) )
                    note( at, 0.1, Ch, 42,
                          kit.m_closedVel[s] );   // never both hats at once: the closed one chokes the open one
            }
            if ( plan.at( bar, LayerE::PERC ) == LayerStateE::ON && kind != SectionKindE::BUILD )
            {
                // (The conga over the shaker: in the drops, and in every other eight bars of the grooves.)
                static const float TambVel[4] = { 0.5f, 0.42f, 0.6f, 0.52f };
                const bool         hands =
                    !shakerLoop || ( kit.m_handsToo && ( kind == SectionKindE::DROP || bar / 8 % 2 == 1 ) );
                for ( int s = 0; s < 4; ++s )
                {
                    const int    step = q * 4 + s;
                    const double at = b0 + 0.25 * step;
                    if ( shakerLoop && strikes( kit.m_shaker[turn], step ) )
                        note( at, 0.1, Shaker, 70, kit.m_shakerVel[s] );
                    if ( hands && strikes( kit.m_conga[bar % 4], step ) )
                        note( at, 0.2, Conga, 63, kit.m_congaVel[bar % 2][step], kit.m_congaTone[step] );
                    if ( !shakerLoop && strikes( kit.m_tamb, step ) ) note( at, 0.2, Tamb, 54, TambVel[s] );
                }
            }
        }
        if ( plan.at( bar, LayerE::CRASH ) == LayerStateE::ON && bar % 8 == 0 ) note( b0, 1.0, Crash, 49, 0.9f );
    }
    // A crash on every drop's first beat; a tom fill in the last bar before a groove after a break (Dok. 3).
    for ( const Section &s : plan.m_sections )
        if ( s.m_kind == SectionKindE::DROP ) note( s.m_beat, 1.0, Crash, 49, 1.0f );
    // The ways into a drop (ApproachE, 25.12.2026). The snare roll: the build's last bars and a break's last four before a
    // drop, quarters to thirty-seconds; shorter where the riff spins or the arrival was a false one, with the kick over
    // the last two bars, or none at all.
    for ( size_t si = 0; si + 1 < plan.m_sections.size(); ++si )
    {
        const Section &s = plan.m_sections[si];
        const Section &next = plan.m_sections[si + 1];
        if ( next.m_kind != SectionKindE::DROP || plan.m_beatless ) continue;
        if ( s.m_kind != SectionKindE::BUILD && s.m_kind != SectionKindE::BREAK ) continue;
        const ApproachE way = plan.m_approaches[si];
        const int       endBar = static_cast<int>( ( s.m_beat + s.m_length ) / 4.0 );
        const int       sectionBars = static_cast<int>( s.m_length / 4.0 );
        if ( way == ApproachE::SWEEP )
        {
            note( 4.0 * ( endBar - std::min( 8, sectionBars ) ), 0.25, PartE::KICK, 36, 1.0f );
            continue;
        }
        if ( way == ApproachE::TRICK )
        {
            // One bar's roll into the build's first beat, one kick on it -- and no hat behind it.
            for ( int k = 0; k < 8; ++k )
                note( s.m_beat - 4.0 + ( k < 4 ? 0.5 * k : 2.0 + 0.25 * ( k - 4 ) ), 0.1, Snare, 38,
                      0.45f + 0.06f * static_cast<float>( k ), k );
            note( s.m_beat, 0.25, PartE::KICK, 36, 1.0f );
            note( s.m_beat, 1.0, Crash, 49, 0.9f );
        }
        const int longest = way == ApproachE::SPIN                                       ? 2
                            : way == ApproachE::TRICK || s.m_kind == SectionKindE::BREAK ? 4
                                                                                         : 8;
        const int bars = std::min( longest, sectionBars );
        const int start = endBar - bars;
        if ( way == ApproachE::KICK_ROLL )
            for ( int step = 0; step < 32; ++step )   // eighths, then sixteenths
            {
                const int  bar = endBar - 2 + step / 16;
                const bool strikes = step < 16 ? step % 2 == 0 : true;
                if ( bar < start || !strikes || ( step % 4 == 0 && plan.at( bar, LayerE::KICK ) == LayerStateE::ON ) )
                    continue;
                note( 4.0 * bar + 0.25 * ( step % 16 ), 0.2, PartE::KICK, 36,
                      0.62f + 0.01f * static_cast<float>( step ) );
            }
        for ( int bar = start; bar < endBar; ++bar )
        {
            const double pos0 = static_cast<double>( bar - start ) / bars;
            const double step = bars == 2 ? ( bar == start ? 0.25 : 0.125 )
                                          : ( pos0 < 0.25  ? 1.0
                                              : pos0 < 0.5 ? 0.5
                                              : pos0 < 0.8 ? 0.25
                                                           : 0.125 );
            for ( double t = 0.0; t < 4.0 - 1e-9; t += step )
            {
                const double pos = ( bar - start + t / 4.0 ) / bars;
                note( 4.0 * bar + t, 0.1, Snare, 38, static_cast<float>( 0.35 + 0.65 * pos ),
                      static_cast<int>( std::lround( 12.0 * pos ) ) );
            }
        }
    }
    // The toms (24.12.2026; until then the lane was there and nobody played it): down four tones into a groove after a
    // break, and in a long groove or drop on the last beat of every sixteen bars.
    if ( kit.m_tomFill && !plan.m_beatless )
        for ( size_t si = 0; si < plan.m_sections.size(); ++si )
        {
            const Section &s = plan.m_sections[si];
            const int      from = static_cast<int>( s.m_beat / 4.0 ),
                           end = static_cast<int>( ( s.m_beat + s.m_length ) / 4.0 );
            const bool     intoGroove = si + 1 < plan.m_sections.size() && s.m_kind == SectionKindE::BREAK &&
                                        plan.m_sections[si + 1].m_kind == SectionKindE::GROOVE;
            const auto     fill = [&]( int bar, int steps )
            {
                static const int Down[4] = { 7, 3, 0, -5 };
                for ( int k = 0; k < steps; ++k )
                    note( 4.0 * bar + 4.0 - 0.25 * ( steps - k ), 0.2, Tom, 45, 0.55f + 0.06f * static_cast<float>( k ),
                          Down[k * 4 / steps] );
            };
            if ( intoGroove ) fill( end - 1, 8 );
            if ( s.m_kind == SectionKindE::GROOVE || s.m_kind == SectionKindE::DROP )
                for ( int bar = from + 15; bar < end - 1; bar += 16 ) fill( bar, 4 );
        }

    // ------------------------------------------------------------------------------------------ bass
    const BassPatternE bassPat =
        static_cast<BassPatternE>( plan.m_bassPattern );   // the planner's (`bass`), which cast the 303
    writeAcid( mc, stream( "acid" ) );
    // Three forms of the figure (25.12.2026; the transcribed pieces have 1.8 main rhythms, ours had one): the opening's --
    // in half of the tracks with a rolling or a galloping bass the plain off-beat, so the drive is still to come --, the
    // track's, and from the third stretch of beat on (secondFormBar) the same rhythm on other tones or a new one in half of them.
    const uint64_t bassSeed = stream( "bass" );
    const BassLine line = drawBassLine( bassPat, mixSeed( bassSeed, 0x4C494E45ull ) );   // "LINE"
    BassLine       early = line, peak = line;
    {
        Rng br;
        br.seed( mixSeed( bassSeed, 0x464F524Dull ) );   // "FORM"
        const bool drive = bassPat == BassPatternE::ROLLING || bassPat == BassPatternE::GALLOP;
        if ( drive && br.uniform() < 0.5f )
            early = drawBassLine( BassPatternE::OFFBEAT, mixSeed( bassSeed, 0x4F50454Eull ) );   // "OPEN"
        // (Under the 303 the last form may roll: the drive the acid pieces keep for their second half.)
        const BassPatternE last =
            bassPat == BassPatternE::ACID && br.uniform() < 0.5f ? BassPatternE::ROLLING : bassPat;
        const BassLine other = drawBassLine( last, mixSeed( bassSeed, 0x5045414Bull ) );   // "PEAK"
        const float    u = br.uniform();
        if ( u < 0.25f || last != bassPat )
            peak = other;
        else if ( u < 0.55f )
            std::copy( std::begin( other.m_tone ), std::end( other.m_tone ), peak.m_tone );
    }
    const WalkLine walk = drawWalk( mixSeed( bassSeed, 0x57414C4Bull ) );       // "WALK"
    const WalkLine walkPeak = drawWalk( mixSeed( bassSeed, 0x57504541ull ) );   // "WPEA"
    const int      peakBar = secondFormBar( plan );
    int            bassOpens = plan.m_bars;
    for ( size_t i = 1; i < plan.m_sections.size(); ++i )
    {
        const Section     &s = plan.m_sections[i];
        const SectionKindE k = s.m_kind;
        if ( k == SectionKindE::BREAK || k == SectionKindE::BREAKDOWN || k == SectionKindE::DROP )
            bassOpens = std::min( bassOpens, static_cast<int>( s.m_beat / 4.0 ) );
    }
    for ( int bar = 0; bar < plan.m_bars; ++bar )
    {
        const double b0 = 4.0 * bar;
        const int    rootPc = harm.bassPc( bar );
        const int    sub = atOrAbove( rootPc, 28 ), mid = sub + 12;
        const bool   subOn = plan.at( bar, LayerE::SUB ) != LayerStateE::OFF;
        const bool   bassOn = plan.at( bar, LayerE::BASS ) != LayerStateE::OFF;
        // Beat q of the track's own bass figure (drawBassLine): its sixteenths, each on the root, the octave or the
        // chord's fifth; the fourth bar has its own ending, whose last note may already be the next chord's root.
        // The sub plays the figure's rhythm on the root alone (28.12.2026: it had the off-beat only, and in the tracks with a
        // rolling bass the low end fell 13 to 17 dB before every kick; in mixed trance loops it falls 7). The more
        // strokes a beat has, the softer they are: at full level the sub outweighed the records' (20 to 60 Hz).
        static const float SubVel[5] = { 1.0f, 1.0f, 0.85f, 0.75f, 0.7f };
        auto figure = [&]( int at, int q, int root, double length, PartE part = PartE::BASS, bool rootOnly = false )
        {
            const BassLine &form = at < bassOpens ? early : at >= peakBar ? peak : line;
            const bool      ending = at % 4 == 3;
            const uint16_t  mask = ending ? form.m_ending : at % 2 == 1 ? form.m_second : form.m_mask;
            // (Over a bass that stays the chord's fifth is no fifth of it: the octave.)
            const int fifth = harm.pedalAt( at ) ? 12 : ( ( harm.pc( at, 2 ) - harm.pc( at, 0 ) ) % 12 + 12 ) % 12;
            for ( int s = 0; s < 4; ++s )
            {
                if ( ( ( mask >> ( 4 * q + s ) ) & 1u ) == 0 ) continue;
                const int tone = rootOnly ? 0 : form.m_tone[4 * ( q % 2 ) + s];
                int       pitch = root + ( tone == 1 ? 12 : ( tone == 2 ? fifth : 0 ) );
                if ( ending && form.m_pickup && q == 3 && s == 3 && at + 1 < plan.m_bars )
                    pitch = atOrAbove( harm.bassPc( at + 1 ), 28 ) + ( rootOnly ? 0 : 12 );
                // Three in a row roll: the outer ones over the middle one (bass loops: 2.6 dB). Else the off-beat leads.
                const bool rolls = ( ( mask >> ( 4 * q + 1 ) ) & 7u ) == 7u;
                note( 4.0 * at + q + 0.25 * s, length, part, pitch,
                      rootOnly ? SubVel[std::bitset<4>( ( mask >> ( 4 * q ) ) & 15u ).count()]
                      : rolls  ? ( s == 2 ? 0.75f : 0.95f )
                               : ( s == 2 ? 0.95f : 0.8f ) );
            }
        };
        for ( int q = 0; q < 4; ++q )
        {
            const double beat = b0 + q;
            switch ( bassPat )
            {
            case BassPatternE::ACID:
                // (Under the 303 no bass plays but the sub: the figure is its own.)
                if ( subOn ) figure( bar, q, sub, 0.22, PartE::SUB );
                if ( bassOn ) figure( bar, q, mid, 0.22 );
                break;
            case BassPatternE::OFFBEAT:
                if ( subOn ) figure( bar, q, sub, 0.22, PartE::SUB, true );
                if ( bassOn ) figure( bar, q, mid, 0.22 );
                break;
            case BassPatternE::ROLLING:
            case BassPatternE::GALLOP:
                if ( subOn ) figure( bar, q, sub, 0.22, PartE::SUB, true );
                if ( bassOn ) figure( bar, q, mid, 0.18 );
                break;
            case BassPatternE::WALKING:
            {
                // Longer notes with syncopes on the "and" of 2 and 4 (Dok. 3), the fifth and the octave on the way.
                // The fifth is the chord's own (03.12.2026): a perfect fifth over a diminished chord (Dorian's vi,
                // Phrygian's v) was a tritone against the pad's fifth (D#3 under G# B D in B Dorian).
                // Each track walks its own two bars since 25.12.2026 (drawWalk); until then every bar of every
                // Progressive and Deep track with this bass was the same one.
                const WalkLine &w = bar >= peakBar ? walkPeak : walk;
                const int       tone = w.m_tone[bar % 2][q];
                const double    at = 0.25 * w.m_step[bar % 2][q], len = 0.25 * w.m_length[bar % 2][q];
                const int       fifth =
                    harm.pedalAt( bar ) ? 0 : ( ( harm.pc( bar, 2 ) - harm.pc( bar, 0 ) ) % 12 + 12 ) % 12;
                // (The sub starts with it and holds to the next kick.)
                if ( subOn ) note( beat + at, 0.95 - at, PartE::SUB, sub, 0.85f );
                if ( bassOn )
                    note( beat + at, len, PartE::BASS,
                          mid + ( tone == 1   ? 12
                                  : tone == 2 ? fifth
                                              : 0 ),
                          q == 1 || q == 3 ? 0.95f : 0.8f );
                break;
            }
            case BassPatternE::DRONE:
                if ( q == 0 && subOn ) note( b0, 3.9, PartE::SUB, sub, 0.9f );
                if ( bassOn && ( q == 0 || q == 2 ) ) note( beat + 0.5, 1.2, PartE::BASS, mid, 0.7f );
                break;
            default: break;
            }
        }
    }

    // ------------------------------------------------------------------------------------------ chords and melody
    // The pad's voices by bar (0: it rests).
    std::vector<std::array<int, 4>> padAt( static_cast<size_t>( plan.m_bars ) );
    {
        std::array<int, 4> prev{};
        bool               first = true;
        int                bar = 0;
        while ( bar < plan.m_bars )
        {
            if ( plan.at( bar, LayerE::PAD ) == LayerStateE::OFF )
            {
                first = true;
                ++bar;
                continue;
            }
            // Hold the chord while it stays and the pad plays (at most two bars a note, so the gate and the pump breathe).
            int len = 1;
            while ( bar + len < plan.m_bars && len < 4 && plan.at( bar + len, LayerE::PAD ) != LayerStateE::OFF &&
                    harm.pc( bar + len, 0 ) == harm.pc( bar, 0 ) && harm.pc( bar + len, 1 ) == harm.pc( bar, 1 ) &&
                    ( bar + len ) % 8 != 0 )
                ++len;
            // What sounds under it: the bass, or in a break its own low root (below).
            const int          sec = plan.sectionAt( bar );
            const SectionKindE kind =
                sec >= 0 ? plan.m_sections[static_cast<size_t>( sec )].m_kind : SectionKindE::GROOVE;
            const bool               lowRoot = ( kind == SectionKindE::BREAKDOWN || kind == SectionKindE::BREAK ) &&
                                               plan.at( bar, LayerE::SUB ) == LayerStateE::OFF;
            const int                under = lowRoot ? atOrAbove( harm.pc( bar, 0 ), 33 )
                                             : plan.at( bar, LayerE::BASS ) != LayerStateE::OFF
                                                 ? atOrAbove( harm.bassPc( bar ), 28 ) + 12
                                                 : 0;
            const std::array<int, 4> v = voicePad( harm, bar, prev, first, under );
            first = false;
            prev = v;
            for ( int k = 0; k < len; ++k ) padAt[static_cast<size_t>( bar + k )] = v;
            for ( int k = 0; k < 4; ++k )
                note( 4.0 * bar, 4.0 * len - 0.05, PartE::PAD, v[static_cast<size_t>( k )], 0.75f );
            // In a breakdown without the sub the pad takes the low end the kick and the bass leave: its root under the
            // chord, A1 .. G#2 (Phase 8: E2 .. D#3 before, whose roots over 120 Hz left the low band -- it swung 15 dB
            // with the chords, and the kick came back 31 to 44 dB over it in Progressive, the references 4 to 20).
            // (Tools/eval_report.py, 29.09.2026: under 150 Hz the breakdowns were empty, the drop's low band rose 36 to
            // 51 dB, the references' 3 to 40.)
            // (Where the open chord stands on that very note already, once is enough.)
            if ( lowRoot && std::find( v.begin(), v.end(), under ) == v.end() )
                note( 4.0 * bar, 4.0 * len - 0.05, PartE::PAD, under, 0.6f );
            bar += len;
        }
    }
    writePluck( mc, stream( "pluck" ) );
    writeStab( mc, mixSeed( stream( "pluck" ), 0x535441ull ) );   // "STA"
    // The electric piano (26.12.2026), on a stream of its own: the others play what they played without it.
    Rng er;
    er.seed( mixSeed( stream( "pluck" ), 0x455049ull ) );   // "EPI"
    const bool electric = !mc.m_piano && er.uniform() < prof.m_epiano;
    if ( electric ) writeElectricPiano( mc, mixSeed( stream( "pluck" ), 0x455043ull ) );   // "EPC"
    writeArp( mc, stream( "arp" ), prof.m_bpmHigh < 125.0f );
    writeLead( mc, stream( "motif" ), stream( "lead" ) );
    writeCounter( mc, mixSeed( stream( "lead" ), 0x434F55ull ) );   // "COU"
    if ( prof.m_barsPerChord < 16 )
        writeCue( mc, mixSeed( stream( "lead" ), 0x435545ull ) );   // "CUE" (Acid's 303 has none)
    // The piano's left hand (Phase 8, Dream House: the motif alone left 150 .. 400 Hz under the references' corridor on
    // every track): where the piano plays its motif (the lead's cell on), two tones of the chord held in the tenor, struck
    // again with every chord and every four bars, softer than the melody. The pad's own two middle voices since 29.12.2026:
    // root and fifth of its own from C3 on stood between the pad's, two notes more where three were. Written after the counter,
    // which answers the melody's held notes, and marked as the accompaniment (NoteEvent::voice) for what reads the
    // melody later (the violins at the breakdown's peak).
    if ( mc.m_piano )
    {
        int bar = 0;
        while ( bar < plan.m_bars )
        {
            if ( plan.at( bar, LayerE::LEAD ) != LayerStateE::ON )
            {
                ++bar;
                continue;
            }
            int len = 1;
            while ( bar + len < plan.m_bars && plan.at( bar + len, LayerE::LEAD ) == LayerStateE::ON &&
                    ( bar + len ) % 4 != 0 && harm.pc( bar + len, 0 ) == harm.pc( bar, 0 ) &&
                    harm.pc( bar + len, 2 ) == harm.pc( bar, 2 ) )
                ++len;
            std::array<int, 4> hand = padAt[static_cast<size_t>( bar )];
            if ( hand[0] == 0 ) hand = voicePad( harm, bar, hand, true );
            for ( const auto &[pitch, vel] :
                  { std::pair<int, float>{ hand[1], 0.5f }, std::pair<int, float>{ hand[2], 0.45f } } )
            {
                const size_t before = sc.m_notes.size();
                mc.note( 4.0 * bar, 4.0 * len - 0.1, PartE::PIANO, pitch, vel );
                if ( sc.m_notes.size() > before ) sc.m_notes.back().m_voice = 1;
            }
            bar += len;
        }
    }

    spinRiffs( mc );

    // ------------------------------------------------------------------------------------------ the orchestra
    // Cinematic (PLAN 5.9, 6.6): the strings and the choir carry the main breakdown's full phrase -- chords from the
    // tease on, the violins with the melody at the peak -- and the main drop; brass (a braam) and timpani mark every
    // drop, the timpani roll into it over the build's last two bars.
    Rng orr;
    orr.seed( stream( "orchestra" ) );
    const bool orchestra = orr.uniform() < prof.m_orchestra;
    if ( info != nullptr ) info->m_orchestra = orchestra;
    if ( orchestra )
    {
        const int             mbIndex = plan.m_mainBreakdown;
        const BreakdownParts *main = nullptr;
        if ( mbIndex >= 0 )
            for ( const BreakdownParts &b : plan.m_breakdowns )
                if ( static_cast<double>( b.m_start ) * 4.0 == plan.m_sections[static_cast<size_t>( mbIndex )].m_beat )
                    main = &b;
        const Section *mainDrop =
            plan.m_mainDrop >= 0 ? &plan.m_sections[static_cast<size_t>( plan.m_mainDrop )] : nullptr;
        // Held chords from bar a to bar b (a note each chord, at most four bars), voiced as the pad's, an octave over it.
        auto chords = [&]( PartE part, int a, int b, float vel, int shift, bool bassNote )
        {
            std::array<int, 4> prev{};
            bool               first = true;
            int                bar = a;
            while ( bar < b )
            {
                int len = 1;
                while ( bar + len < b && len < 4 && harm.pc( bar + len, 0 ) == harm.pc( bar, 0 ) &&
                        harm.pc( bar + len, 1 ) == harm.pc( bar, 1 ) )
                    ++len;
                const std::array<int, 4> v = voicePad( harm, bar, prev, first, 0, OrchestraCentre );
                first = false;
                prev = v;
                for ( int k = 0; k < 4; ++k )
                    note( 4.0 * bar, 4.0 * len - 0.1, part, v[static_cast<size_t>( k )] + shift, vel );
                if ( bassNote ) note( 4.0 * bar, 4.0 * len - 0.1, part, atOrAbove( harm.pc( bar, 0 ), 36 ), vel );
                bar += len;
            }
        };
        if ( main != nullptr )
        {
            chords( PartE::STRINGS, main->m_tease, main->m_end, 0.6f, 0, true );
            chords( PartE::CHOIR, main->m_peak, main->m_end, 0.7f, 0, false );
            // The violins with the melody at the peak (an octave up where it lies low).
            std::vector<NoteEvent> melody;
            for ( const NoteEvent &n : sc.m_notes )
                if ( ( n.m_part == PartE::LEAD || n.m_part == PartE::PIANO ) && n.m_voice == 0 &&
                     n.m_beat >= 4.0 * main->m_peak && n.m_beat < 4.0 * main->m_end )
                    melody.push_back( n );
            for ( const NoteEvent &n : melody )
                note( n.m_beat, std::max( n.m_length, 0.3 ), PartE::STRINGS,
                      n.m_pitch < 67 ? n.m_pitch + 12 : n.m_pitch, 0.7f );
            // A soft stroke on the timpani where the peak begins.
            note( 4.0 * main->m_peak, 1.0, PartE::TIMPANI, atOrAbove( harm.pc( main->m_peak, 0 ), 40 ), 0.5f );
        }
        if ( mainDrop != nullptr )
        {
            const int a = static_cast<int>( mainDrop->m_beat / 4.0 ),
                      b = static_cast<int>( ( mainDrop->m_beat + mainDrop->m_length ) / 4.0 );
            chords( PartE::STRINGS, a, b, 0.6f, 12, true );
            chords( PartE::CHOIR, a + ( b - a ) / 2, b, 0.75f, 0, false );
        }
        for ( size_t si = 1; si < plan.m_sections.size(); ++si )
        {
            const Section &s = plan.m_sections[si];
            if ( s.m_kind != SectionKindE::DROP ) continue;
            const int bar = static_cast<int>( s.m_beat / 4.0 );
            // The braam: the root low, its fifth and octave, loud and blaring; the timpani on the root.
            const int root = atOrAbove( harm.pc( bar, 0 ), 33 );
            for ( int iv : { 0, 7, 12 } ) note( s.m_beat, 1.6, PartE::BRASS, root + iv, 0.95f );
            note( s.m_beat, 1.0, PartE::TIMPANI, atOrAbove( harm.pc( bar, 0 ), 40 ), 1.0f );
            // The roll: the build's (or the break's) last two bars, sixteenths then thirty-seconds, growing.
            const Section &before = plan.m_sections[si - 1];
            if ( before.m_kind == SectionKindE::BUILD || before.m_kind == SectionKindE::BREAK )
            {
                // A timpanist's roll is no clock (03.12.2026): strokes exactly a sixteenth apart drive the ringing
                // membrane at the roll's rate, and the drum sounded the multiple of that rate nearest its note instead
                // of the note (G2's roll at 138 BPM on 101.3 Hz for 98, +56 cents; up to a quarter tone and more by
                // key and tempo). The hands' few milliseconds either way leave the drum its own note.
                Rng jr;
                jr.seed( mixSeed( stream( "orchestra" ), 0x524F4C4Cull + si ) );   // "ROLL"
                const double jitter = 0.006 * bpm / 60.0;                          // 6 ms in beats
                const int    rollPitch = atOrAbove( harm.pc( bar - 1, 0 ), 40 );
                for ( double t = s.m_beat - 8.0; t < s.m_beat - 1e-9; )
                {
                    const double pos = ( t - ( s.m_beat - 8.0 ) ) / 8.0;
                    const double step = pos < 0.5 ? 0.25 : 0.125;
                    note( t + jitter * jr.bipolar(), step * 0.9, PartE::TIMPANI, rollPitch,
                          static_cast<float>( 0.3 + 0.6 * pos ) );
                    t += step;
                }
            }
        }
    }
    // The sounds (set with the other knobs below): the choir on "aah" or "ooh", the brass's blare, the pad's gate.
    Rng snd;
    snd.seed( stream( "sounds" ) );
    const float      orchVowel = snd.uniform() < 0.6f ? 0.0f : 0.5f, orchBlare = 0.35f + 0.4f * snd.uniform();
    const bool       gate = snd.uniform() < prof.m_gate;
    static const int GatePatterns[4] = { 6, 7, 8, 0 };
    const int        gatePattern = GatePatterns[snd.below( 4 )];

    // ------------------------------------------------------------------------------------------ effects
    auto fx = [&]( SfxTypeE t, double beat, double len, float v )
    {
        sc.m_notes.push_back(
            NoteEvent{ beat, len, PartE::FX, SfxBaseNote + static_cast<int>( t ), v, 0, false, false } );
    };
    // Per section, three draws whatever it is (the stream never shifts): the riser's length, a reverse crash into a
    // breakdown, a sweep into the groove; and whether the lead's delay is thrown into the breakdown (the automation's).
    Rng xr;
    xr.seed( stream( "fx" ) );
    std::vector<char> throwAt( plan.m_sections.size(), 0 );
    for ( size_t si = 1; si < plan.m_sections.size(); ++si )
    {
        const Section &s = plan.m_sections[si];
        const Section &prevS = plan.m_sections[si - 1];
        const bool     longRise = xr.uniform() < 0.65f, crashIn = xr.uniform() < 0.75f, sweep = xr.uniform() < 0.75f;
        throwAt[si] = xr.uniform() < 0.8f;
        if ( s.m_kind == SectionKindE::DROP )
        {
            // The riser over the build (or the break's last eight bars) or its last four, the reverse crash into the
            // drop, the impact on it.
            const ApproachE way = plan.m_approaches[si - 1];
            const double    rise = std::min( prevS.m_length, longRise || way == ApproachE::SWEEP ? 32.0 : 16.0 );
            if ( way == ApproachE::SWEEP ) fx( SfxTypeE::SWEEP, s.m_beat - rise, rise, 0.8f );
            if ( way == ApproachE::TRICK )
            {
                fx( SfxTypeE::REVERSE_CRASH, prevS.m_beat - 4.0, 4.0, 0.75f );
                fx( SfxTypeE::IMPACT, prevS.m_beat, 4.0, 0.8f );
            }
            fx( SfxTypeE::RISER, s.m_beat - rise, rise, 0.9f );
            fx( SfxTypeE::REVERSE_CRASH, s.m_beat - 4.0, 4.0, 0.85f );
            fx( SfxTypeE::IMPACT, s.m_beat, 4.0, 1.0f );
        }
        if ( ( s.m_kind == SectionKindE::BREAKDOWN || s.m_kind == SectionKindE::BREAK ) &&
             prevS.m_kind == SectionKindE::DROP )
        {
            fx( SfxTypeE::DOWNLIFTER, s.m_beat, 8.0, 0.85f );
            fx( SfxTypeE::SUB_DROP, s.m_beat, 8.0, 0.9f );
            if ( crashIn ) fx( SfxTypeE::REVERSE_CRASH, s.m_beat - 4.0, 4.0, 0.7f );
        }
        if ( s.m_kind == SectionKindE::GROOVE && prevS.m_kind == SectionKindE::INTRO && sweep )
            fx( SfxTypeE::SWEEP, s.m_beat - 16.0, 16.0, 0.6f );
    }
    // The intro's atmosphere (30.09.2026): one Atmosphere under the whole intro (a beatless opening and the DJ intro after
    // it are one span) -- it swells in, holds and leaves over its last quarter as the groove comes (Sfx.cpp) -- and a
    // reverse swell into some of its 16-bar lines. On a stream of its own beside the effects' ("ATMO"), so the draws above
    // stay what they were.
    {
        Rng ar;
        ar.seed( mixSeed( stream( "fx" ), 0x41544D4Full ) );   // "ATMO"
        double from = -1.0, to = -1.0;
        for ( const Section &s : plan.m_sections )
        {
            if ( s.m_kind != SectionKindE::INTRO ) break;
            if ( from < 0.0 ) from = s.m_beat;
            to = s.m_beat + s.m_length;
        }
        const float level =
            0.35f + 0.15f * ar.uniform();   // (round 7: at 0.55 .. 0.75 the intros lay 3 to 5 dB over the references)
        if ( to > from && plan.at( static_cast<int>( from / 4.0 ), LayerE::FX ) != LayerStateE::OFF )
        {
            fx( SfxTypeE::ATMOSPHERE, from, to - from, level );
            for ( double b = from + 64.0; b < to - 1e-9; b += 64.0 )
                if ( ar.uniform() < 0.6f ) fx( SfxTypeE::REVERSE_SWELL, b - 8.0, 8.0, 0.45f );
        }
    }

    // ------------------------------------------------------------------------------------------ automation
    auto off = [&]( int id, float target ) { return p.toNormalised( id, target ) - p.toNormalised( id, p.get( id ) ); };
    auto step = [&]( int id, double beat, float to )
    { sc.m_gestures.push_back( Gesture{ id, beat, 0.0, 0.0f, to, GestureShapeE::STEP, 0 } ); };
    auto ramp =
        [&]( int id, double beat, double len, float from, float to, GestureShapeE shape = GestureShapeE::MINIMUM_JERK )
    { sc.m_gestures.push_back( Gesture{ id, beat, len, from, to, shape, 0 } ); };
    auto      knob = [&]( int id, float value ) { sc.m_knobs.push_back( KnobSet{ 0.0, id, value, 1 } ); };
    const int pad = static_cast<int>( PolyInstanceE::PAD );
    auto polyId = [&]( PolyInstanceE i, int param ) { return p.id( ModuleE::POLY, static_cast<int>( i ), param ); };

    // The sounds (Phase 5b, Presets.h; unit `sounds`): a factory preset for every synth, by the profile's styles -- a
    // lane of the kit by its role --, as a program change at the track's start (the SoundPick, the preset's knobs; its
    // loudness trim the deck adds, Deck::played); the style's own settings below come after and win where they meet.
    const bool pickSounds = p.getBool( p.id( ModuleE::COMPOSE, 0, compose::PICK_SOUNDS ) );
    {
        Rng ps;
        ps.seed( mixSeed( stream( "sounds" ), 0x50524553ull ) );   // "PRES"
        struct Pick
        {
            ModuleE m_m;
            int     m_instance;
        };
        std::vector<Pick> picks = {
            { ModuleE::KICK, 0 }, { ModuleE::SUB, 0 }, { ModuleE::BASS, 0 }, { ModuleE::ACID, 0 }
        };
        for ( int i = 0; i < PolyInstances; ++i ) picks.push_back( { ModuleE::POLY, i } );
        picks.push_back( { ModuleE::PIANO, 0 } );
        picks.push_back( { ModuleE::STRINGS, 0 } );
        picks.push_back( { ModuleE::CHOIR, 0 } );
        picks.push_back( { ModuleE::BRASS, 0 } );
        picks.push_back( { ModuleE::TIMPANI, 0 } );
        picks.push_back( { ModuleE::SFX, 0 } );
        picks.push_back( { ModuleE::CLOUD, 0 } );
        for ( int l = 0; l < PercLanes; ++l ) picks.push_back( { ModuleE::PERC, l } );
        for ( const Pick &k : picks )
        {
            const int role = k.m_m == ModuleE::PERC    ? p.getInt( p.id( ModuleE::PERC, k.m_instance, perc::ROLE ) )
                             : k.m_m == ModuleE::PIANO ? ( electric ? 1 : 0 )   // (bank_more.py: the electric groups)
                                                       : -1;
            const int index = pickPreset( k.m_m, k.m_instance, prof.m_mix.data(), role, ps,
                                          req.m_prefs );   // (drawn either way: the stream stays put)
            if ( !pickSounds || index < 0 ) continue;
            const SoundPreset &sp =
                factoryPresets( k.m_m, k.m_m == ModuleE::PERC ? 0 : k.m_instance )[static_cast<size_t>( index )];
            sc.m_sounds.push_back( SoundPick{ 0.0, static_cast<int>( k.m_m ), k.m_instance, index } );
            const int base = p.base( k.m_m, k.m_instance );
            for ( const auto &[knobIndex, value] : presetKnobs( k.m_m, k.m_instance, sp ) )
                sc.m_knobs.push_back( KnobSet{ 0.0, base + knobIndex, value, 0 } );
        }
    }

    // The track's own settings (knob sets at its start): the pump's depths, the gate, the hall.
    if ( electric && !pickSounds )
        knob( p.id( ModuleE::PIANO, 0, piano::INSTRUMENT ), static_cast<float>( piano::FirstElectric ) );
    if ( mc.m_piano )
    {
        // The piano (PLAN 5.8): Dok. 5's slightly dull piano most often, an upright or the grand otherwise; the pedal
        // down, lifted at every change of chord and pressed again an eighth later (legato pedalling: the old chord
        // does not ring into the new one, the new one rings on).
        Rng pr;
        pr.seed( stream( "piano" ) );
        const float u = pr.uniform();
        if ( !pickSounds )
            knob( p.id( ModuleE::PIANO, 0, piano::INSTRUMENT ), u < 0.6f ? 3.0f : u < 0.85f ? 2.0f : 0.0f );
        const int pedal = p.id( ModuleE::PIANO, 0, piano::PEDAL );
        knob( pedal, 1.0f );
        // Its listening points closer (Phase 8): at 0.7 the piano, up front with its left hand, made the mix wider above
        // 200 Hz than the references (side against mid -3 .. -5 dB, theirs -6 .. -10).
        knob( p.id( ModuleE::PIANO, 0, piano::WIDTH ), 0.4f );
        for ( int bar = 1; bar < plan.m_bars; ++bar )
            if ( harm.pc( bar, 0 ) != harm.pc( bar - 1, 0 ) || harm.pc( bar, 1 ) != harm.pc( bar - 1, 1 ) )
            {
                ramp( pedal, 4.0 * bar - 0.05, 0.04, 0.0f, -1.0f, GestureShapeE::LINEAR );
                ramp( pedal, 4.0 * bar + 0.5, 0.1, -1.0f, 0.0f, GestureShapeE::LINEAR );
            }
    }
    if ( orchestra && !pickSounds )
    {
        knob( p.id( ModuleE::CHOIR, 0, choir::VOWEL ), orchVowel );
        knob( p.id( ModuleE::BRASS, 0, brass::BRASSINESS ), orchBlare );
    }
    if ( prof.m_hatsDb != 0.0f )
    {
        const int hats = p.id( ModuleE::MIX, 0, mix::HATS_LEVEL );
        knob( hats, p.defaultValue( hats ) + prof.m_hatsDb );
    }
    if ( prof.m_tiltDb != 0.0f )
    {
        const int tilt = p.id( ModuleE::MASTER, 0, master::TILT );
        knob( tilt, p.defaultValue( tilt ) + prof.m_tiltDb );
    }
    // The track's key on the knobs (the deck tunes the kick, the kit and the effects by them; without this they stayed
    // in the knob's key, A, whatever the track's was: found by Tools/eval_report.py on a set, 29.09.2026).
    knob( p.id( ModuleE::COMPOSE, 0, compose::KEY ), static_cast<float>( key ) );
    knob( p.id( ModuleE::COMPOSE, 0, compose::SCALE ), static_cast<float>( scale ) );
    {
        // The key change reaches the kick, the kit and the effects as well (03.12.2026): the notes moved a minor third
        // up, the knob stayed, and the kick tuned to the first key rang on under the second (C minor's G1 under D#
        // minor, its major third). A step to the new key where it changes; every track starts from its own key, so a
        // set's next track on this deck does not inherit the step.
        const int keyId = p.id( ModuleE::COMPOSE, 0, compose::KEY );
        step( keyId, 0.0, 0.0f );
        if ( harm.m_changeBar >= 0 )
        {
            const int moved = ( key + harm.m_shift[static_cast<size_t>( harm.m_changeBar )] ) % 12;
            step( keyId, 4.0 * harm.m_changeBar,
                  p.toNormalised( keyId, static_cast<float>( moved ) ) -
                      p.toNormalised( keyId, static_cast<float>( key ) ) );
        }
    }
    knob( p.id( ModuleE::BASS, 0, synth::DUCK ), prof.m_bassDuckDb );
    knob( p.id( ModuleE::ACID, 0, synth::DUCK ), prof.m_bassDuckDb );
    knob( p.id( ModuleE::SUB, 0, sub::DUCK ), prof.m_bassDuckDb + 3.0f );
    knob( polyId( PolyInstanceE::PAD, poly::DUCK ), prof.m_padDuckDb );
    knob( polyId( PolyInstanceE::STAB, poly::DUCK ), prof.m_padDuckDb );
    knob( polyId( PolyInstanceE::PAD, poly::GATE_PATTERN ), static_cast<float>( gatePattern ) );
    if ( prof.m_kickSoft > 0.0f && !pickSounds )
    {   // a softer, rounder kick (Dream House, Deep; the presets' groups weigh it in)
        knob( p.id( ModuleE::KICK, 0, kick::CLICK_LEVEL ), 0.4f * ( 1.0f - prof.m_kickSoft ) );
        knob( p.id( ModuleE::KICK, 0, kick::TOP_LEVEL ), -10.0f - 20.0f * prof.m_kickSoft );
        knob( p.id( ModuleE::KICK, 0, kick::AMP_DECAY ), 320.0f - 120.0f * prof.m_kickSoft );
    }

    // Per block: the filtered cells, the pump, the hall, the fader.
    const int hallDecay = p.id( ModuleE::SENDS, 0, sends::HALL_DECAY );
    const int synthLevel = p.id( ModuleE::MIX, 0, mix::SYNTH_LEVEL );
    const int hatsCut = p.id( ModuleE::MIX, 0, mix::HATS_CUT );
    // The bass is filtered or open, a step a block. The pluck, the lead and the arp have their runs below, the 303 its
    // four curves (23.12.2026: it stood in this table as well, and as only the last gesture begun counts, a step of zero
    // every eight bars cut its cutoff's rise short -- a median of six bars of the 16 to 64 written were heard).
    const float hatsDull = off( hatsCut, 3000.0f );
    for ( size_t b = 0; b < plan.m_blocks.size(); ++b )
    {
        const LayerBlock &blk = plan.m_blocks[b];
        step( p.id( ModuleE::BASS, 0, synth::CUTOFF ), blk.m_beat,
              blk.at( LayerE::BASS ) == LayerStateE::FILTERED ? -0.2f : 0.0f );
        step( hatsCut, blk.m_beat, blk.at( LayerE::CLOSED_HAT ) == LayerStateE::FILTERED ? hatsDull : 0.0f );
    }
    const int   padCut = polyId( PolyInstanceE::PAD, poly::CUTOFF );
    const float hallBreak = off( hallDecay, prof.m_hallBreakS ), hallDrop = off( hallDecay, prof.m_hallDropS );
    const float hallMid = off( hallDecay, std::sqrt( prof.m_hallBreakS * prof.m_hallDropS ) );
    // The pump's depths where the kick rests: to nothing, back over the two bars before it returns.
    const int pumped[] = { polyId( PolyInstanceE::PAD, poly::DUCK ),    polyId( PolyInstanceE::LEAD, poly::DUCK ),
                           polyId( PolyInstanceE::PLUCK, poly::DUCK ),  polyId( PolyInstanceE::ARP, poly::DUCK ),
                           polyId( PolyInstanceE::STAB, poly::DUCK ),   polyId( PolyInstanceE::COUNTER, poly::DUCK ),
                           p.id( ModuleE::PUMP, 0, pump::RETURN_DUCK ), p.id( ModuleE::SFX, 0, sfx::DUCK ) };
    for ( size_t si = 0; si < plan.m_sections.size(); ++si )
    {
        const Section &s = plan.m_sections[si];
        const int      bar = static_cast<int>( s.m_beat / 4.0 );
        const bool     kickHere = plan.at( bar, LayerE::KICK ) == LayerStateE::ON;
        const bool     breakdown = s.m_kind == SectionKindE::BREAKDOWN || s.m_kind == SectionKindE::BREAK;
        // The hall (Dok. 7: 2 to 4 s and more in the breakdown, 0.8 to 1.5 s in the drop).
        step( hallDecay, s.m_beat, breakdown ? hallBreak : s.m_kind == SectionKindE::DROP ? hallDrop : hallMid );
        // The pad's high pass: down to 40 Hz where the kick and the sub rest (a breakdown, a break), so its body and its
        // root there (A1 .. G#2) are heard; its floor again where they return.
        {
            const int  padHp = polyId( PolyInstanceE::PAD, poly::HP_FLOOR );
            const bool open = ( s.m_kind == SectionKindE::BREAKDOWN || s.m_kind == SectionKindE::BREAK ) &&
                              plan.at( bar, LayerE::SUB ) == LayerStateE::OFF;
            step( padHp, s.m_beat, open ? off( padHp, 40.0f ) : 0.0f );
        }
        // The pad's filter: filtered in a groove (its cell says so), opening through a breakdown and its build -- and
        // through the intro (30.09.2026: the atmosphere; a beatless opening and the DJ intro after it one ramp, below).
        if ( s.m_kind == SectionKindE::INTRO )
        { /* (the intro's ramp after this loop) */
        }
        else if ( s.m_kind == SectionKindE::BREAKDOWN )
            ramp( padCut, s.m_beat, s.m_length, padOpen( s.m_energyFrom ), padOpen( s.m_energyTo ) );
        else if ( s.m_kind == SectionKindE::BUILD )
            ramp( padCut, s.m_beat, s.m_length, padOpen( s.m_energyFrom ), padOpen( s.m_energyTo ),
                  GestureShapeE::EASE_IN );
        else
            step( padCut, s.m_beat, plan.at( bar, LayerE::PAD ) == LayerStateE::FILTERED ? -0.25f : 0.0f );
        // The fader: a breakdown sits under the drop (Dok. 6, rule 3, as measured: PLAN 13.4); the Leveler refines it.
        const float down = off( synthLevel, p.get( synthLevel ) - 3.0f );
        if ( breakdown )
            step( synthLevel, s.m_beat, down );
        else if ( s.m_kind == SectionKindE::BUILD )
            ramp( synthLevel, s.m_beat, s.m_length, down, 0.0f, GestureShapeE::EASE_IN );
        else if ( s.m_kind == SectionKindE::INTRO && prof.m_introSynthDb < 0.0f )
        {
            // The intro under the drop's synths (Phase 8: the sustained sound of the intros -- the pad, the atmosphere --
            // lay up to 8 dB over the references' in Deep, 3 in Progressive; StyleProfile::introSynthDb), rising over the
            // last intro's last eight bars to the groove.
            const float low = off( synthLevel, p.get( synthLevel ) + prof.m_introSynthDb );
            const bool last = si + 1 >= plan.m_sections.size() || plan.m_sections[si + 1].m_kind != SectionKindE::INTRO;
            if ( last && s.m_length > 32.0 )
            {
                step( synthLevel, s.m_beat, low );
                ramp( synthLevel, s.m_beat + s.m_length - 32.0, 32.0, low, 0.0f, GestureShapeE::EASE_IN );
            }
            else if ( last )
            {
                ramp( synthLevel, s.m_beat, s.m_length, low, 0.0f, GestureShapeE::EASE_IN );
            }
            else
            {
                step( synthLevel, s.m_beat, low );
            }
        }
        else
            step( synthLevel, s.m_beat, 0.0f );
        // The pump.
        if ( !kickHere && !plan.m_beatless )
        {
            for ( int id : pumped )
                step( id, s.m_beat,
                      off( id, 0.0f ) + ( id == polyId( PolyInstanceE::PAD, poly::DUCK ) ? 0.0f : 0.0f ) );
            // Back over the last two bars before the next section with a kick.
            const double end = s.m_beat + s.m_length;
            const int    nextBar = static_cast<int>( end / 4.0 );
            if ( nextBar < plan.m_bars && plan.at( nextBar, LayerE::KICK ) == LayerStateE::ON )
                for ( int id : pumped ) ramp( id, end - 8.0, 8.0, off( id, 0.0f ), 0.0f, GestureShapeE::LINEAR );
        }
        else
        {
            for ( int id : pumped ) step( id, s.m_beat, 0.0f );
        }
        // The build: the group's high pass drawn up over its last four bars, released on the drop.
        if ( s.m_kind == SectionKindE::BUILD || ( s.m_kind == SectionKindE::BREAK && si + 1 < plan.m_sections.size() &&
                                                  plan.m_sections[si + 1].m_kind == SectionKindE::DROP ) )
        {
            const int    lowCut = p.id( ModuleE::MIX, 0, mix::LOW_CUT );
            const double end = s.m_beat + s.m_length;
            ramp( lowCut, end - 16.0, 16.0, 0.0f, off( lowCut, 220.0f ), GestureShapeE::EASE_IN );
            step( lowCut, end, 0.0f );
        }
        // The trance gate on the pad in the drops.
        if ( gate )
            step( polyId( PolyInstanceE::PAD, poly::GATE ), s.m_beat, s.m_kind == SectionKindE::DROP ? 1.0f : 0.0f );
        // A delay throw on the lead before a breakdown (Dok. 7: "Delay-Throws als Uebergangseffekt").
        if ( s.m_kind == SectionKindE::BREAKDOWN && si > 0 && plan.m_sections[si - 1].m_kind == SectionKindE::DROP &&
             throwAt[si] )
        {
            const int fb = polyId( PolyInstanceE::LEAD, poly::DELAY_FEEDBACK ),
                      send = polyId( PolyInstanceE::LEAD, poly::DELAY_SEND );
            ramp( fb, s.m_beat - 4.0, 2.0, 0.0f, off( fb, 0.8f ), GestureShapeE::EASE_IN );
            ramp( send, s.m_beat - 4.0, 2.0, 0.0f, off( send, 0.7f ), GestureShapeE::EASE_IN );
            ramp( fb, s.m_beat + 8.0, 8.0, off( fb, 0.8f ), 0.0f );
            ramp( send, s.m_beat + 8.0, 8.0, off( send, 0.7f ), 0.0f );
        }
    }
    (void)pad;
    // The intro's pad: from dark to the groove's filtered colour over the whole intro span, easing in.
    {
        double from = -1.0, to = -1.0;
        for ( const Section &s : plan.m_sections )
        {
            if ( s.m_kind != SectionKindE::INTRO ) break;
            if ( from < 0.0 ) from = s.m_beat;
            to = s.m_beat + s.m_length;
        }
        if ( to > from ) ramp( padCut, from, to - from, -0.55f, -0.3f, GestureShapeE::EASE_IN );
    }
    writeFilterRuns( sc, plan, p, mixSeed( stream( "sounds" ), 0x52554E53ull ) );   // "RUNS"
    // The 303's four curves (PLAN 5.3, Dok. 5): cutoff, resonance, envelope amount and decay rise over a phrase of 16,
    // 32 or 64 bars and jump back at its end; how far they rise follows the planner's energy, so the filter's peaks are
    // the track's (Dok. 6: "die Hoehepunkte eines Acid-Tracks sind die Filterpeaks"). A phrase never crosses a drop:
    // the drop starts one.
    {
        const int cut = p.id( ModuleE::ACID, 0, synth::CUTOFF ), res = p.id( ModuleE::ACID, 0, synth::RESONANCE );
        const int env = p.id( ModuleE::ACID, 0, synth::ENV_AMOUNT ), dec = p.id( ModuleE::ACID, 0, synth::DECAY );
        Rng       ar;
        ar.seed( mixSeed( stream( "acid" ), 0x43555256ull ) );   // "CURV"
        static const int Phrase[3] = { 16, 32, 64 };
        const int phrase = Phrase[drawWeighted( std::array<float, 3>{ 0.4f, 0.4f, 0.2f }.data(), 3, ar.uniform() )];
        std::vector<int> starts;
        for ( const Section &s : plan.m_sections ) starts.push_back( static_cast<int>( s.m_beat / 4.0 ) );
        int bar = 0;
        while ( bar < plan.m_bars )
        {
            // (Where the 303 rests nothing moves; its phrase starts where it comes in again, 29.12.2026.)
            if ( plan.at( bar, LayerE::ACID ) == LayerStateE::OFF )
            {
                ++bar;
                continue;
            }
            int len = phrase;
            for ( int s : starts )
                if ( s > bar && s < bar + len ) len = s - bar;   // up to the next section
            for ( int k = 1; k < len; ++k )
                if ( plan.at( bar + k, LayerE::ACID ) == LayerStateE::OFF ) len = k;
            {
                const float  e = plan.energyAt( std::min( bar + len - 1, plan.m_bars - 1 ) ) / 10.0f;
                const double beats = 4.0 * len;
                ramp( cut, 4.0 * bar, beats, -0.22f, 0.05f + 0.3f * e, GestureShapeE::EASE_IN );
                ramp( res, 4.0 * bar, beats, -0.05f, 0.05f + 0.17f * e, GestureShapeE::LINEAR );
                ramp( env, 4.0 * bar, beats, -0.1f, 0.1f + 0.2f * e, GestureShapeE::EASE_IN );
                ramp( dec, 4.0 * bar, beats, -0.1f, 0.15f * e, GestureShapeE::LINEAR );
            }
            bar += len;
        }
    }
    // Deep (PLAN 5.7): the pad is the instrument -- its filter and its place drift in slow waves of 8 or 16 bars, the
    // granular cloud grains its past (and the keys') into the plate.
    if ( prof.m_lead == LeadKindE::PAD )
    {
        const int cut = polyId( PolyInstanceE::PAD, poly::CUTOFF ), pan = polyId( PolyInstanceE::PAD, poly::PAN );
        Rng       dr2;
        dr2.seed( mixSeed( stream( "sounds" ), 0x44524946ull ) );   // "DRIF"
        const int wave = dr2.uniform() < 0.5f ? 8 : 16;
        float     lastCut = 0.0f, lastPan = 0.0f;
        // From the intro's end: the intro's pad is the atmosphere's, opening under the ramp above (30.09.2026: the drift
        // from bar 1 opened it at once, and Deep's intros lay 9 dB over the references' sustained sound).
        int introEnd = 0;
        for ( const Section &s : plan.m_sections )
        {
            if ( s.m_kind != SectionKindE::INTRO ) break;
            introEnd = static_cast<int>( ( s.m_beat + s.m_length ) / 4.0 );
        }
        for ( int bar = introEnd; bar < plan.m_bars; bar += wave )
        {
            const float c = 0.12f * dr2.bipolar(), q = 0.25f * dr2.bipolar();
            // Not in a breakdown or its build: there the pad opens (above), and a drift begun later would cut that off
            // (23.12.2026: in Deep the breakdown's opening was never heard).
            bool opening = false;
            for ( int at = bar; at < std::min( bar + wave, plan.m_bars ); ++at )
            {
                const int sec = plan.sectionAt( at );
                if ( sec < 0 ) continue;
                const SectionKindE k = plan.m_sections[static_cast<size_t>( sec )].m_kind;
                opening = opening || k == SectionKindE::BREAKDOWN || k == SectionKindE::BUILD;
            }
            if ( !opening ) ramp( cut, 4.0 * bar, 4.0 * wave, lastCut, c );
            ramp( pan, 4.0 * bar, 4.0 * wave, lastPan, q );
            lastCut = c;
            lastPan = q;
        }
        knob( p.id( ModuleE::CLOUD, 0, cloud::LEVEL ),
              -15.0f );   // (at -8 dB the correlation fell to 0.4, Tools/calibrate.py)
        const float size = 220.0f + 200.0f * dr2.uniform(), density = 8.0f + 10.0f * dr2.uniform();
        if ( !pickSounds )
        {
            knob( p.id( ModuleE::CLOUD, 0, cloud::SIZE ), size );
            knob( p.id( ModuleE::CLOUD, 0, cloud::DENSITY ), density );
        }
    }
    else if ( mc.m_piano )
    {
        knob( p.id( ModuleE::CLOUD, 0, cloud::LEVEL ),
              -16.0f );   // a breath of it under the piano (Dream House)
    }

    // The loudness mark: the main drop.
    LevelMark lm;
    lm.m_beat = 0.0;
    lm.m_peakBeat = plan.m_mainDrop >= 0 ? plan.m_sections[static_cast<size_t>( plan.m_mainDrop )].m_beat : 0.0;
    lm.m_targetLufs = prof.m_targetLufs;
    lm.m_gapLu = prof.m_gapLu;
    lm.m_windowDb = 6.0f * prof.m_kickSoft;
    lm.m_styleMix = prof.m_mix;   // the tone's ranges (Leveler, 20.10.2026)
    sc.m_levels.push_back( lm );
    sc.sort();

    if ( info != nullptr )
    {
        info->m_style = prof.m_name;
        info->m_form = plan.m_form;
        info->m_bpm = bpm;
        info->m_key = key;
        info->m_scale = scale;
        info->m_bars = plan.m_bars;
        info->m_mainDropBar =
            plan.m_mainDrop >= 0
                ? static_cast<int>( plan.m_sections[static_cast<size_t>( plan.m_mainDrop )].m_beat / 4.0 )
                : -1;
        info->m_breakdownBar =
            plan.m_mainBreakdown >= 0
                ? static_cast<int>( plan.m_sections[static_cast<size_t>( plan.m_mainBreakdown )].m_beat / 4.0 )
                : -1;
        info->m_firstLeadBar = plan.m_firstLeadBar;
        info->m_keyChangeBar = harm.m_changeBar;
        info->m_progression = ProgressionNames[harm.m_progression];
        info->m_loopShape = LoopShapeNames[harm.m_shape];
        info->m_openBar = harm.m_openBar;
        info->m_bass = BassPatternNames[static_cast<int>( bassPat )];
        info->m_approaches = plan.m_approaches;
        info->m_camelot = camelotLabel( key, scale == static_cast<int>( ScaleE::IONIAN ) );
        info->m_beatless = plan.m_beatless;
        // Where a DJ needs to know: the intro's end, the bass's entry, the outro, every breakdown and break.
        info->m_introBars = 0;
        for ( const Section &s : plan.m_sections )
        {
            if ( s.m_kind != SectionKindE::INTRO ) break;
            info->m_introBars += static_cast<int>( s.m_length / 4.0 );
        }
        info->m_bassBar = 0;
        while ( info->m_bassBar < plan.m_bars && plan.at( info->m_bassBar, LayerE::SUB ) == LayerStateE::OFF )
            ++info->m_bassBar;
        info->m_outroBar = plan.m_bars;
        for ( const Section &s : plan.m_sections )
            if ( s.m_kind == SectionKindE::OUTRO )
            {
                info->m_outroBar = static_cast<int>( s.m_beat / 4.0 );
                break;
            }
        info->m_drops.clear();
        for ( const Section &s : plan.m_sections )
            if ( s.m_kind == SectionKindE::DROP ) info->m_drops.push_back( static_cast<int>( s.m_beat / 4.0 ) );
        info->m_breakdowns.clear();
        for ( const Section &s : plan.m_sections )
            if ( s.m_kind == SectionKindE::BREAKDOWN || s.m_kind == SectionKindE::BREAK )
                info->m_breakdowns.push_back(
                    { static_cast<int>( s.m_beat / 4.0 ), static_cast<int>( ( s.m_beat + s.m_length ) / 4.0 ) } );
    }
    (void)&isDrop;
    return sc;
}

}   // namespace parh
