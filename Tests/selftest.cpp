/**
 * @file selftest.cpp
 * @brief parh_selftest: every building block measured against an independently derived value.
 *
 * Sections are registered in the table at the bottom; `parh_selftest --list` prints their names (ctest registers one
 * test per name) and `--only a,b` runs the named ones. Only checks that protect something real belong here (the
 * user's rule for Ephemeris, 24.09.2026).
 * @note The frame, the tempo-map, kick and block-size tests and their helpers are copied from Totality `Tests/selftest.cpp`
 *       at 4d3c0d2 (29.09.2026); the rest is Parhelion's.
 * @author Rene Weller
 */
#include "PresetPool.h"
#include "parh/Clock.h"
#include "parh/Engine.h"
#include "parh/Fft.h"
#include "parh/Handover.h"
#include "parh/Loudness.h"
#include "parh/Midi.h"
#include "parh/NoteTap.h"
#include "parh/Params.h"
#include "parh/Score.h"
#include "parh/Leveler.h"
#include "parh/compose/Composer.h"
#include "parh/compose/Corpus.h"
#include "parh/compose/Harmony.h"
#include "parh/compose/Melody.h"
#include "parh/compose/Memo.h"
#include "parh/compose/Planner.h"
#include "parh/compose/Set.h"
#include "parh/compose/Study.h"
#include "parh/compose/Style.h"
#include "parh/mix/TranceGate.h"
#include "parh/synth/Kick.h"
#include "parh/synth/Brass.h"
#include "parh/synth/Choir.h"
#include "parh/synth/Piano.h"
#include "parh/synth/Strings.h"
#include "parh/synth/Synth.h"
#include "parh/synth/Filters.h"
#include "parh/synth/Modulation.h"
#include "parh/FactorySets.h"
#include "parh/Presets.h"
#include <atomic>
#include <thread>
#include "parh/synth/Sfx.h"
#include <cstdlib>
#include <limits>
#include "parh/synth/Timpani.h"
#include "parh/synth/PianoDesign.h"
#include "TestSupport.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

using namespace parh;
using namespace parhtest;

namespace
{

constexpr double PiD = 3.141592653589793;   ///< pi

/** The tempo map converts beats to seconds in closed form; checked against a numerical integral over a ramp. */
void testTempoMap()
{
    section( "tempo map against a numerical integral" );
    TempoMap m;
    m.setConstant( 136.0 );
    m.add( 64.0, 136.0, true );
    m.add( 1024.0, 140.0, false );
    double       t = 0.0, worst = 0.0;
    const double db = 1.0 / 64.0;
    for ( double b = 0.0; b < 1100.0; b += db )
    {
        t += 60.0 / m.bpmAt( b + 0.5 * db ) * db;
        worst = std::max( worst, std::fabs( t - m.secondsAt( b + db ) ) );
    }
    check( worst < 1.0e-6, "secondsAt equals the integral", fmt( "%.2e s", worst ) );
    double inv = 0.0;
    for ( double b = 0.0; b < 1100.0; b += 7.3 ) inv = std::max( inv, std::fabs( m.beatAt( m.secondsAt( b ) ) - b ) );
    check( inv < 1.0e-9, "beatAt inverts secondsAt", fmt( "%.2e beats", inv ) );
}

/** The parameter store: the named instances, the defaults of the voices and the kit, text round trip, choices by name. */
void testParams()
{
    section( "parameters" );
    auto                  p = std::make_unique<ParamStore>();
    std::set<std::string> keys;
    for ( int i = 0; i < p->count(); ++i ) keys.insert( p->key( i ) );
    check( static_cast<int>( keys.size() ) == p->count(), "every key is unique", fmt( "%d parameters", p->count() ) );
    bool named = true;
    for ( int i = 0; i < PolyInstances; ++i )
        named = named && p->find( std::string( PolyInstanceNames[i] ) + ".detune" ) >= 0;
    check( named, "the polyphonic voices have their names (lead.detune .. stab.detune)" );
    check( p->getInt( p->find( "lead.osc" ) ) == static_cast<int>( PolyOscE::SUPERSAW ) &&
               p->getInt( p->find( "lead.osc2" ) ) == static_cast<int>( PolyOsc2E::SUPERSAW ) &&
               p->getInt( p->find( "lead.osc2_interval" ) ) == static_cast<int>( PolyOsc2IntervalE::OCTAVE_DOWN ),
           "the lead: a supersaw with a second one an octave down (Dok. 5)" );
    check( p->getInt( p->find( "pluck.osc" ) ) == static_cast<int>( PolyOscE::VA ) &&
               p->get( p->find( "pluck.amp_sustain" ) ) == 0.0f,
           "the pluck: VA, no sustain" );
    check( p->getInt( p->find( "perc2.role" ) ) == static_cast<int>( PercRoleE::OPEN_HAT ) &&
               p->getInt( p->find( "perc3.role" ) ) == static_cast<int>( PercRoleE::CLAP ) &&
               p->getInt( p->find( "perc6.role" ) ) == static_cast<int>( PercRoleE::CRASH ),
           "the kit's roles" );
    p->parseText( "compose.key=F; compose.style=Dream House; lead.gate_pattern=Trance 1" );
    check( p->getInt( p->find( "compose.key" ) ) == 5 &&
               p->getInt( p->find( "compose.style" ) ) == static_cast<int>( StyleE::DREAM_HOUSE ) &&
               p->getInt( p->find( "lead.gate_pattern" ) ) == 6,
           "choices by name" );
    const std::string text = p->toText( true );
    auto              q = std::make_unique<ParamStore>();
    q->parseText( text );
    bool same = true;
    for ( int i = 0; i < p->count(); ++i ) same = same && p->get( i ) == q->get( i );
    check( same, "text form round-trips every value", fmt( "%d parameters", p->count() ) );
}

/**
 * Renders a kick triggered at @p late with the store's kick settings; returns the output.
 * @param[in]     p        the parameters
 * @param[in]     keyRoot  the key's root
 * @param[in]     late     samples after the ideal start
 * @param[in]     n        the samples rendered
 * @param[in,out] k        the kick
 * @return the output
 */
std::vector<float> renderKick( const ParamStore &p, int keyRoot, double late, int n, Kick &k )
{
    float v[64];
    p.readModule( ModuleE::KICK, 0, v );
    Kick::constrain( v, 0.0, keyRoot );
    k.prepare( 48000.0 );
    k.update( v, keyRoot );
    k.trigger( 1.0f, late );
    std::vector<float> out( static_cast<size_t>( n ) ), b( static_cast<size_t>( n ) );
    k.process( out.data(), b.data(), n );
    return out;
}

/**
 * Phase of @p x at @p hz over [from, from + len) samples, relative to the sample grid's t = 0, in cycles.
 * @param[in] x          the signal
 * @param[in] hz         the frequency in Hz
 * @param[in] from       the first sample
 * @param[in] len        how many samples
 * @param[in] sr         the sample rate in Hz
 * @param[in] t0Samples  the time the phase is relative to, in samples
 * @return the phase in cycles
 */
double phaseAt( const std::vector<float> &x, double hz, int from, int len, double sr, double t0Samples )
{
    double re = 0.0, im = 0.0;
    for ( int i = from; i < from + len; ++i )
    {
        const double t = ( i + t0Samples ) / sr;
        re += x[static_cast<size_t>( i )] * std::cos( 2.0 * PiD * hz * t );
        im += x[static_cast<size_t>( i )] * std::sin( 2.0 * PiD * hz * t );
    }
    return std::atan2( re, im ) / ( 2.0 * PiD );
}

/**
 * @brief Phase @p c in cycles, wrapped into -0.5 .. 0.5.
 * @param[in] c  the phase in cycles
 * @return the phase wrapped into -0.5 .. 0.5
 */
double wrapCycles( double c )
{
    return c - std::round( c );
}

/** The kick's asymptotic phase (Kick.h), which the sub's lock rests on, for the three engines and a sub-sample onset. */
void testKickPhase()
{
    section( "the kick's asymptotic phase" );
    auto p = std::make_unique<ParamStore>();
    p->parseText( "kick.top_level=-60; kick.amp_decay=900; kick.amp_hold=0" );
    for ( int engine = 0; engine < 3; ++engine )
    {
        p->set( p->find( "kick.engine" ), static_cast<float>( engine ) );
        for ( double late : { 0.0, 0.37 } )
        {
            Kick                     k;
            const std::vector<float> y = renderKick( *p, 9, late, 48000, k );
            const double             f = k.tunedEndHz();
            const double             measured = phaseAt( y, f, 9600, 9600, 48000.0, late );
            const double             err = std::fabs( wrapCycles( measured - k.asymptoticPhase() ) ) * 360.0;
            check( err < 3.0, fmt( "engine %d, late %.2f: tail in phase with f0 t + c", engine, late ).c_str(),
                   fmt( "%.2f degrees", err ) );
        }
    }
}

/**
 * The kick on the key (Dok. 5: "Kick-Grundton und Bass-Grundton duerfen nicht einen Halbton auseinanderliegen"): tuned to
 * every key, its fundamental lies in 40 .. 66 Hz on the tonic or the fifth -- the tonic where it has an octave there.
 */
void testKickTuning()
{
    section( "kick tuning" );
    bool        keyOk = true, fifthOk = true;
    std::string detail;
    for ( int root = 0; root < 12; ++root )
    {
        const float  f = Kick::tuneToKey( root, static_cast<int>( KickTuneE::KEY ), 52.0f );
        const double note = 69.0 + 12.0 * std::log2( f / 440.0 );
        const int    pc = ( ( static_cast<int>( std::lround( note ) ) % 12 ) + 12 ) % 12;
        const bool   tonicFits = root >= 4;
        const int    want = tonicFits ? root : ( root + 7 ) % 12;
        if ( pc != want || f < 40.0f || f > 66.0f )
        {
            keyOk = false;
            detail += fmt( "%s->%.1f ", KeyNames[root], f );
        }
        const float g = Kick::tuneToKey( root, static_cast<int>( KickTuneE::FIFTH ), 52.0f );
        const int   pg = ( ( static_cast<int>( std::lround( 69.0 + 12.0 * std::log2( g / 440.0 ) ) ) % 12 ) + 12 ) % 12;
        fifthOk = fifthOk && pg == ( root + 7 ) % 12;
    }
    check( keyOk, "Key: the tonic in 41 .. 62 Hz, else the fifth", detail );
    check( fifthOk, "Fifth: the fifth" );
}

/** The trance gate's masks (TranceGate.h, Dok. 5): open in the middle of exactly the steps the mask names. */
void testGate()
{
    section( "trance gate masks" );
    const char *const Masks[3] = { "x.xx.x.xx.x.x.x.", "xx.x.xx.xx.x.xx.", "x..x..x..x..x.x." };
    for ( int m = 0; m < 3; ++m )
    {
        std::string got;
        for ( int s = 0; s < 16; ++s )
            got += TranceGate::open( 0.25 * s + 0.0625, 6 + m, 0.5f, 0.001, 0.001 ) > 0.5f ? 'x' : '.';
        check( got == Masks[m], fmt( "pattern %d is %s", 6 + m, Masks[m] ).c_str(), got );
    }
}

/**
 * The study's form (Study.h) against the rules of Dok. 6 the planner will have to keep: sections on 8-bar lines, a layer
 * block per 8 bars, every block changing something against the one before, the lead introduced in the breakdown and never
 * in the intro or the outro, the last beat before the drop empty, the ghost kick on every quarter apart from it.
 */
void testStudyForm()
{
    section( "the study's form (Dok. 6)" );
    auto        p = std::make_unique<ParamStore>();
    const Score sc = composeStudy( *p, 7 );
    bool        lines = true;
    for ( const Section &s : sc.m_sections )
        lines = lines && std::fmod( s.m_beat, 32.0 ) == 0.0 && std::fmod( s.m_length, 32.0 ) == 0.0;
    check( lines && !sc.m_sections.empty(), "every section starts and ends on an 8-bar line",
           fmt( "%zu sections", sc.m_sections.size() ) );
    bool blocks = sc.m_layers.size() * 32 == static_cast<size_t>( sc.m_lengthBeats );
    int  unchanged = 0;
    for ( size_t b = 0; b < sc.m_layers.size(); ++b )
    {
        blocks = blocks && sc.m_layers[b].m_beat == 32.0 * static_cast<double>( b );
        if ( b > 0 && sc.m_layers[b].m_state == sc.m_layers[b - 1].m_state ) ++unchanged;
    }
    check( blocks, "one layer block per 8 bars", fmt( "%zu blocks", sc.m_layers.size() ) );
    check( unchanged <= 2, "almost every block adds, filters or takes away an element",
           fmt( "%d blocks without a change", unchanged ) );
    double firstBreakdown = -1.0, firstLead = -1.0;
    for ( const Section &s : sc.m_sections )
        if ( s.m_kind == SectionKindE::BREAKDOWN && firstBreakdown < 0.0 ) firstBreakdown = s.m_beat;
    bool leadInEdges = false;
    for ( const NoteEvent &n : sc.m_notes )
    {
        if ( n.m_part != PartE::LEAD ) continue;
        if ( firstLead < 0.0 ) firstLead = n.m_beat;
        for ( const Section &s : sc.m_sections )
            if ( ( s.m_kind == SectionKindE::INTRO || s.m_kind == SectionKindE::OUTRO ) && n.m_beat >= s.m_beat &&
                 n.m_beat < s.m_beat + s.m_length )
                leadInEdges = true;
    }
    check( firstLead >= firstBreakdown && firstBreakdown >= 0.0, "the lead is introduced in the breakdown, not before",
           fmt( "first lead at bar %.0f, breakdown at bar %.0f", firstLead / 4.0, firstBreakdown / 4.0 ) );
    check( !leadInEdges, "no lead in the intro or the outro" );
    double drop = -1.0;
    for ( const Section &s : sc.m_sections )
        if ( s.m_kind == SectionKindE::DROP )
        {
            drop = s.m_beat;
            break;
        }
    int inVacuum = 0;
    for ( const NoteEvent &n : sc.m_notes )
        if ( n.m_beat >= drop - 1.0 && n.m_beat < drop && n.m_voice != 2 ) ++inVacuum;   // (the cue may: writeCue)
    check( drop > 0.0 && inVacuum == 0, "the last beat before the drop is empty (Dok. 6, rule 5)",
           fmt( "%d notes start in it", inVacuum ) );
    std::set<double> ghosts;
    for ( const NoteEvent &n : sc.m_notes )
        if ( n.m_part == PartE::GHOST ) ghosts.insert( n.m_beat );
    check( static_cast<double>( ghosts.size() ) == sc.m_lengthBeats - 1.0,
           "the ghost kick on every quarter but that one", fmt( "%zu of %.0f", ghosts.size(), sc.m_lengthBeats ) );
}

/** @brief What render() gives. */
struct Run
{
    std::vector<std::vector<float>> m_stems;   ///< the stems, left channel
    std::vector<float>              m_out;     ///< the output
};
/**
 * Renders @p score from beat @p from for @p seconds with stems; returns the stems (left channel) and the output.
 * @param[in] score    the score
 * @param[in] knobs    key=value lines set before, or null
 * @param[in] from     the first beat
 * @param[in] seconds  the seconds rendered
 * @param[in] block    the block size
 * @return the stems and the output
 */
Run render( const Score &score, const char *knobs, double from, double seconds, int block = 256 )
{
    auto e = std::make_unique<Engine>();
    if ( knobs != nullptr ) e->params().parseText( knobs );
    e->prepare( 48000.0, block );
    e->load( score );
    e->seek( from );
    std::vector<std::vector<float>> sl( Engine::STEMS, std::vector<float>( static_cast<size_t>( block ) ) ), sr = sl;
    std::vector<float *>            pl, pr;
    for ( int k = 0; k < Engine::STEMS; ++k )
    {
        pl.push_back( sl[static_cast<size_t>( k )].data() );
        pr.push_back( sr[static_cast<size_t>( k )].data() );
    }
    e->setStems( pl.data(), pr.data() );
    Run run;
    run.m_stems.assign( Engine::STEMS, {} );
    std::vector<float> L( static_cast<size_t>( block ) ), R( static_cast<size_t>( block ) );
    const int          n = static_cast<int>( seconds * 48000.0 );
    for ( int done = 0; done < n; done += block )
    {
        const int m = std::min( block, n - done );
        e->process( L.data(), R.data(), m );
        for ( int i = 0; i < m; ++i )
        {
            run.m_out.push_back( L[static_cast<size_t>( i )] );
            run.m_out.push_back( R[static_cast<size_t>( i )] );
            for ( int s = 0; s < Engine::STEMS; ++s )
                run.m_stems[static_cast<size_t>( s )].push_back(
                    sl[static_cast<size_t>( s )][static_cast<size_t>( i )] );
        }
    }
    return run;
}

/**
 * @brief The RMS of @p x from index @p from up to @p to.
 * @param[in] x     the samples
 * @param[in] from  the first index
 * @param[in] to    the end index
 * @return the RMS
 */
double rmsOf( const std::vector<float> &x, size_t from, size_t to )
{
    double s = 0.0;
    for ( size_t i = from; i < to && i < x.size(); ++i ) s += static_cast<double>( x[i] ) * x[i];
    return std::sqrt( s / static_cast<double>( std::max<size_t>( 1, to - from ) ) );
}

/**
 * The pump (PLAN 7.3): a held pad note (one VA saw, so nothing beats) and the ghost kick on the quarters, no kick. Against
 * the same render with the duck at 0 dB, the pad inside the hold of every duck lies poly.duck dB lower, and before the
 * next ghost kick -- the release long done -- where it was.
 */
void testPump()
{
    section( "the pump: ghost kick, duck depth, no kick needed" );
    Score sc;
    sc.clear( 120.0 );   // a beat of 0.5 s: 24000 samples
    sc.m_lengthBeats = 16.0;
    sc.m_notes.push_back( NoteEvent{ 0.0, 15.0, PartE::PAD, 57, 0.8f, 0, false, false } );
    for ( int q = 4; q < 16; ++q )
        sc.m_notes.push_back( NoteEvent{ static_cast<double>( q ), 0.25, PartE::GHOST, 36, 1.0f, 0, false, false } );
    sc.sort();
    auto pad = [&]( float depth )
    {
        const std::string knobs =
            fmt( "pad.duck=%.1f; pad.osc=VA; pad.detune=0; pad.amp_attack=5; pad.amp_sustain=1; pad.gate=0;"
                 "pad.lfo_cutoff=0; pad.drift=0; pump.attack=0.5; pump.hold=40; pump.release=120",
                 depth );
        return render( sc, knobs.c_str(), 0.0, 7.0 ).m_stems[Engine::STEM_PAD];
    };
    const std::vector<float> ref = pad( 0.0f );
    for ( float depth : { 4.0f, 9.0f } )
    {
        const std::vector<float> x = pad( depth );
        double                   worstIn = 0.0, worstBefore = 0.0;
        for ( int q = 6; q < 12; ++q )
        {
            const size_t at = static_cast<size_t>( q ) * 24000;
            const double in = 20.0 * std::log10( rmsOf( x, at + 480, at + 1680 ) /
                                                 std::max( rmsOf( ref, at + 480, at + 1680 ), 1e-12 ) );
            const double before = 20.0 * std::log10( rmsOf( x, at - 4800, at - 1200 ) /
                                                     std::max( rmsOf( ref, at - 4800, at - 1200 ), 1e-12 ) );
            worstIn = std::max( worstIn, std::fabs( in + depth ) );
            worstBefore = std::max( worstBefore, std::fabs( before ) );
        }
        check( worstIn < 0.1,
               fmt( "pad.duck %.0f dB: the pad falls by it in the hold of every ghost kick", depth ).c_str(),
               fmt( "worst %.3f dB off", worstIn ) );
        check( worstBefore < 0.05, fmt( "pad.duck %.0f dB: and is back before the next", depth ).c_str(),
               fmt( "worst %.3f dB off", worstBefore ) );
    }
}

/**
 * The low end (PLAN 5, Dok. 7): in the study's drop, every polyphonic voice and the rooms keep out of the band under
 * 150 Hz -- their energy there at least 25 dB under their own -- and the kick, the sub and the bass hold it.
 */
void testLowEnd()
{
    section( "the low end: nothing under 150 Hz but kick, sub and bass" );
    auto        p = std::make_unique<ParamStore>();
    const Score sc = composeStudy( *p, 3 );
    const Run   r = render( sc, nullptr, 4.0 * 64, 12.0, 512 );
    auto        lowShare = []( const std::vector<float> &x )
    {
        Svf a, b;
        a.setK( 150.0f, 1.8477590f, 48000.0f );
        b.setK( 150.0f, 0.7653669f, 48000.0f );
        double lo = 0.0, all = 0.0;
        for ( float v : x )
        {
            const float y = b.lp( a.lp( v ) );
            lo += static_cast<double>( y ) * y;
            all += static_cast<double>( v ) * v;
        }
        return all > 0.0 ? 10.0 * std::log10( std::max( lo, 1e-30 ) / all ) : -300.0;
    };
    std::string worst;
    double      worstDb = -300.0;
    for ( int s : { Engine::STEM_LEAD, Engine::STEM_PLUCK, Engine::STEM_PAD, Engine::STEM_ARP, Engine::STEM_ROOM,
                    Engine::STEM_PLATE, Engine::STEM_HALL } )
    {
        const double db = lowShare( r.m_stems[static_cast<size_t>( s )] );
        if ( db > worstDb )
        {
            worstDb = db;
            worst = Engine::stemName( s );
        }
    }
    check( worstDb < -25.0, "voices and rooms under 150 Hz at least 25 dB under themselves",
           fmt( "worst: %s at %.1f dB", worst.c_str(), worstDb ) );
    const double kickLow = lowShare( r.m_stems[Engine::STEM_KICK] ), subLow = lowShare( r.m_stems[Engine::STEM_SUB] );
    check( kickLow > -6.0 && subLow > -3.0, "the kick and the sub live there",
           fmt( "kick %.1f dB, sub %.1f dB", kickLow, subLow ) );
}

/**
 * Renders the study from its start with block size @p block for @p seconds (interleaved).
 * @param[in] block    the block size
 * @param[in] seconds  the seconds rendered
 * @param[in] seed     the seed
 * @param[in] from     the first beat
 * @return the output, interleaved
 */
std::vector<float> renderStudy( int block, double seconds, uint64_t seed, double from = 0.0 )
{
    auto        p = std::make_unique<ParamStore>();
    const Score sc = composeStudy( *p, seed );
    auto        e = std::make_unique<Engine>();
    e->prepare( 48000.0, block );
    e->load( sc );
    if ( from > 0.0 ) e->seek( from );
    std::vector<float> out, L( static_cast<size_t>( block ) ), R( static_cast<size_t>( block ) );
    const int          n = static_cast<int>( seconds * 48000.0 );
    for ( int done = 0; done < n; done += block )
    {
        const int m = std::min( block, n - done );
        e->process( L.data(), R.data(), m );
        for ( int i = 0; i < m; ++i )
        {
            out.push_back( L[static_cast<size_t>( i )] );
            out.push_back( R[static_cast<size_t>( i )] );
        }
    }
    return out;
}

/** Determinism across block sizes (the rule of all the siblings): 1, 37 and 512 bit for bit, in the groove and the drop. */
void testBlockSizes()
{
    section( "block sizes" );
    for ( double from : { 0.0, 4.0 * 52 } )
    {
        const std::vector<float> a = renderStudy( 512, 12.0, 3, from ), b = renderStudy( 37, 12.0, 3, from ),
                                 c = renderStudy( 1, 12.0, 3, from );
        size_t                   firstB = a.size(), firstC = a.size();
        for ( size_t i = 0; i < a.size(); ++i )
        {
            if ( firstB == a.size() && std::memcmp( &a[i], &b[i], sizeof( float ) ) != 0 ) firstB = i;
            if ( firstC == a.size() && std::memcmp( &a[i], &c[i], sizeof( float ) ) != 0 ) firstC = i;
        }
        check( firstB == a.size(), fmt( "from bar %.0f: 37 equals 512, bit for bit", from / 4.0 ).c_str(),
               firstB == a.size() ? std::string() : fmt( "first difference at %.4f s", firstB / 96000.0 ) );
        check( firstC == a.size(), fmt( "from bar %.0f: 1 equals 512, bit for bit", from / 4.0 ).c_str(),
               firstC == a.size() ? std::string() : fmt( "first difference at %.4f s", firstC / 96000.0 ) );
        double peak = 0.0;
        for ( float x : a ) peak = std::max( peak, static_cast<double>( std::fabs( x ) ) );
        check( peak > 0.05 && std::isfinite( peak ), "it sounds", fmt( "peak %.3f", peak ) );
    }
}

/** The stems sum to the mix as it enters the master, and switching them on leaves the mix as it was. */
void testStems()
{
    section( "stems" );
    auto        p = std::make_unique<ParamStore>();
    const Score sc = composeStudy( *p, 5 );
    auto        run = [&]( bool stems, std::vector<float> &out, std::vector<float> &sum, std::vector<float> &pre )
    {
        auto e = std::make_unique<Engine>();
        e->prepare( 48000.0, 37 );
        e->load( sc );
        e->seek( 4.0 * 50 );
        std::vector<std::vector<float>> sl( Engine::STEMS, std::vector<float>( 37 ) ), sr = sl;
        std::vector<float *>            pl, pr;
        for ( int k = 0; k < Engine::STEMS; ++k )
        {
            pl.push_back( sl[static_cast<size_t>( k )].data() );
            pr.push_back( sr[static_cast<size_t>( k )].data() );
        }
        std::vector<float> L( 37 ), R( 37 ), preL( 37 ), preR( 37 );
        if ( stems )
        {
            e->setStems( pl.data(), pr.data() );
            e->setPremasterTap( preL.data(), preR.data() );
        }
        for ( int done = 0; done < 48000 * 10; done += 37 )
        {
            e->process( L.data(), R.data(), 37 );
            for ( int i = 0; i < 37; ++i )
            {
                out.push_back( L[static_cast<size_t>( i )] );
                if ( !stems ) continue;
                float s = 0.0f;
                for ( int k = 0; k < Engine::STEMS; ++k ) s += sl[static_cast<size_t>( k )][static_cast<size_t>( i )];
                sum.push_back( s );
                pre.push_back( preL[static_cast<size_t>( i )] );
            }
        }
    };
    std::vector<float> outA, sumA, preA, outB, sumB, preB;
    run( true, outA, sumA, preA );
    run( false, outB, sumB, preB );
    double peak = 0.0, err = 0.0;
    for ( size_t i = 0; i < preA.size(); ++i )
    {
        peak = std::max( peak, std::fabs( static_cast<double>( preA[i] ) ) );
        err = std::max( err, std::fabs( static_cast<double>( sumA[i] ) - preA[i] ) );
    }
    const double db = 20.0 * std::log10( std::max( err, 1e-12 ) / std::max( peak, 1e-12 ) );
    check( peak > 0.01 && db < -100.0, "the stems sum to the mix before the master (the build into the drop)",
           fmt( "peak %.3f, largest difference %.1f dB under it", peak, db ) );
    check( outA.size() == outB.size() && std::memcmp( outA.data(), outB.data(), outA.size() * sizeof( float ) ) == 0,
           "the mix with stems is the mix without, bit for bit" );
}

/**
 * The energy script heard (PLAN 2.7, rule 3; 13.5): the study rendered and measured per section -- the drop's loudest
 * three seconds over the breakdown's by at least 3 LU (Dok. 6: 4 to 8; calibrated in Phase 2 with the Leveler), the
 * master's true peak at its ceiling, nothing that is not a number.
 */
void testEnergy()
{
    section( "the energy script, measured" );
    auto        p = std::make_unique<ParamStore>();
    const Score sc = composeStudy( *p, 11 );
    auto        e = std::make_unique<Engine>();
    e->prepare( 48000.0, 512 );
    e->load( sc );
    LoudnessMeter whole, breakdown, drop;
    for ( LoudnessMeter *m : { &whole, &breakdown, &drop } ) m->prepare( 48000.0 );
    const auto startOf = [&]( SectionKindE k )
    {
        for ( const Section &s : sc.m_sections )
            if ( s.m_kind == k ) return s;
        return Section{};
    };
    const Section      b = startOf( SectionKindE::BREAKDOWN ), d = startOf( SectionKindE::DROP );
    const int64_t      b0 = static_cast<int64_t>( sc.m_tempo.secondsAt( b.m_beat ) * 48000.0 ),
                       b1 = static_cast<int64_t>( sc.m_tempo.secondsAt( b.m_beat + b.m_length ) * 48000.0 );
    const int64_t      d0 = static_cast<int64_t>( sc.m_tempo.secondsAt( d.m_beat ) * 48000.0 ),
                       d1 = static_cast<int64_t>( sc.m_tempo.secondsAt( d.m_beat + d.m_length ) * 48000.0 );
    std::vector<float> L( 512 ), R( 512 );
    bool               finite = true;
    for ( int64_t done = 0; done < d1; done += 512 )
    {
        e->process( L.data(), R.data(), 512 );
        for ( int i = 0; i < 512; ++i )
            finite =
                finite && std::isfinite( L[static_cast<size_t>( i )] ) && std::isfinite( R[static_cast<size_t>( i )] );
        whole.process( L.data(), R.data(), 512 );
        if ( done >= b0 && done + 512 <= b1 ) breakdown.process( L.data(), R.data(), 512 );
        if ( done >= d0 && done + 512 <= d1 ) drop.process( L.data(), R.data(), 512 );
    }
    const LoudnessReport rw = whole.report(), rb = breakdown.report(), rd = drop.report();
    check( finite, "every sample a number" );
    check( rw.m_truePeak <= -0.9, "the true peak at the master's ceiling", fmt( "%.2f dBTP", rw.m_truePeak ) );
    const double gap = rd.m_shortTermMax - rb.m_shortTermMax;
    check( gap >= 3.0, "the drop louder than the breakdown",
           fmt( "breakdown %.1f, drop %.1f LUFS short-term max: %.1f LU", rb.m_shortTermMax, rd.m_shortTermMax, gap ) );
}

/** The MIDI export: every part on its channel, the ghost kick on 16 (for a host's sidechain). */
void testMidi()
{
    section( "MIDI" );
    auto                       p = std::make_unique<ParamStore>();
    const Score                sc = composeStudy( *p, 2 );
    const std::vector<uint8_t> bytes = encodeMidi( sc, "test", p.get() );
    check( bytes.size() > 1000 && bytes[0] == 'M' && bytes[1] == 'T', "an SMF file", fmt( "%zu bytes", bytes.size() ) );
    check( midiChannelOf( PartE::GHOST ) == 15 && midiChannelOf( PartE::LEAD ) == 3 &&
               midiChannelOf( PartE::KICK ) == 9,
           "the channels" );
}

/**
 * The planner (Planner.h) against the rules of Dok. 6 for every style and eight seeds: sections on 8-bar lines, the length
 * a multiple of 32, every block changing an element, the lead never on before the first break or breakdown and never on
 * in the intro or the outro, an empty last beat before every drop, the length near the one asked for, the breakdown share
 * inside the profile's window (as the references were measured).
 */
void testPlanner()
{
    section( "the planner (Dok. 6) for every style" );
    int         bad[8] = {};
    std::string where;
    for ( int st = 0; st < static_cast<int>( StyleE::COUNT ); ++st )
    {
        const StyleProfile &prof = styleProfile( static_cast<StyleE>( st ) );
        for ( uint64_t seed = 1; seed <= 8; ++seed )
        {
            const int  ask = static_cast<int>( 0.5f * ( prof.m_minutesLow + prof.m_minutesHigh ) * 0.5f *
                                               ( prof.m_bpmLow + prof.m_bpmHigh ) / 4.0f );
            const Plan plan = planTrack( prof, ask, seed );
            bool       lines = plan.m_bars % 32 == 0;
            for ( const Section &sec : plan.m_sections )
                lines = lines && std::fmod( sec.m_beat, 32.0 ) == 0.0 && std::fmod( sec.m_length, 32.0 ) == 0.0;
            if ( !lines )
            {
                ++bad[0];
                where += fmt( "%s/%llu lines; ", prof.m_name, static_cast<unsigned long long>( seed ) );
            }
            for ( size_t b = 1; b < plan.m_blocks.size(); ++b )
                if ( plan.m_blocks[b].m_state == plan.m_blocks[b - 1].m_state )
                {
                    ++bad[1];
                    break;
                }
            double firstBreak = 1e30;
            for ( const Section &sec : plan.m_sections )
                if ( sec.m_kind == SectionKindE::BREAK || sec.m_kind == SectionKindE::BREAKDOWN ||
                     sec.m_kind == SectionKindE::INTRO )
                {
                    firstBreak = std::min( firstBreak, sec.m_beat );
                    if ( sec.m_kind != SectionKindE::INTRO ) break;
                }
            for ( const LayerBlock &blk : plan.m_blocks )
            {
                if ( blk.at( LayerE::LEAD ) != LayerStateE::ON ) continue;
                const int          si = plan.sectionAt( static_cast<int>( blk.m_beat / 4.0 ) );
                const SectionKindE k = plan.m_sections[static_cast<size_t>( si )].m_kind;
                if ( k == SectionKindE::INTRO || k == SectionKindE::OUTRO )
                {
                    ++bad[2];
                    break;
                }
            }
            if ( plan.m_firstLeadBar >= 0 )
            {
                const int          si = plan.sectionAt( plan.m_firstLeadBar );
                const SectionKindE k = plan.m_sections[static_cast<size_t>( si )].m_kind;
                const bool         ok = k == SectionKindE::BREAK || k == SectionKindE::BREAKDOWN ||
                                        ( k == SectionKindE::INTRO &&
                                          plan.at( plan.m_firstLeadBar, LayerE::LEAD ) == LayerStateE::FILTERED );
                if ( !ok )
                {
                    ++bad[3];
                    where += fmt( "%s/%llu lead first in %s; ", prof.m_name, static_cast<unsigned long long>( seed ),
                                  SectionNames[static_cast<int>( k )] );
                }
            }
            for ( size_t i = 1; i < plan.m_sections.size(); ++i )
                if ( plan.m_sections[i].m_kind == SectionKindE::DROP &&
                     std::none_of( plan.m_vacuums.begin(), plan.m_vacuums.end(), [&]( const Vacuum &v )
                                   { return v.m_bar == static_cast<int>( plan.m_sections[i].m_beat / 4.0 ) - 1; } ) )
                    ++bad[4];
            if ( std::abs( plan.m_bars - ask ) > ask / 4 )
            {
                ++bad[5];
                where += fmt( "%s/%llu %d bars for %d; ", prof.m_name, static_cast<unsigned long long>( seed ),
                              plan.m_bars, ask );
            }
            const float share = breakdownShare( plan );
            if ( share < prof.m_breakdownLow - 0.1f || share > prof.m_breakdownHigh + 0.1f )
            {
                ++bad[6];
                where += fmt( "%s/%llu share %.2f; ", prof.m_name, static_cast<unsigned long long>( seed ), share );
            }
        }
    }
    check( bad[0] == 0, "sections on 8-bar lines, the track a multiple of 32 bars", where );
    check( bad[1] == 0, "every block adds, filters or takes away an element (rule 1)",
           fmt( "%d plans with a repeated block", bad[1] ) );
    check( bad[2] == 0, "no lead on in an intro or an outro (rule 7)", fmt( "%d plans", bad[2] ) );
    check( bad[3] == 0, "the lead is first heard in a break or a breakdown (rule 6)", where );
    check( bad[4] == 0, "an empty last beat before every drop (rule 5)", fmt( "%d drops without", bad[4] ) );
    check( bad[5] == 0, "the length within a quarter of the one asked for", where );
    check( bad[6] == 0, "the breakdown share inside the profile's window (as measured, PLAN 13.4)", where );
}

/**
 * The harmony (Harmony.h): the two bars before every drop on VII (in major V), the drop's first bar on the tonic chord,
 * every chord tone in the chord's scale, the pad's chords open (29.12.2026: until then close ones, the third or the fifth
 * at the bottom).
 */
void testHarmony()
{
    section( "harmony (Dok. 4)" );
    int liftBad = 0, resolveBad = 0, scaleBad = 0, voiceBad = 0, keyChanges = 0;
    for ( int st = 0; st < static_cast<int>( StyleE::COUNT ); ++st )
    {
        const StyleProfile &prof = styleProfile( static_cast<StyleE>( st ) );
        if ( prof.m_barsPerChord >= 16 ) continue;   // Acid's static harmony has no lift
        for ( uint64_t seed = 1; seed <= 6; ++seed )
        {
            Rng r;
            r.seed( seed );
            int key, scale;
            drawKey( prof, r, key, scale );
            const Plan    plan = planTrack( prof, 256, seed );
            const Harmony h = composeHarmony( plan, prof, key, scale, seed * 7 );
            const bool    major = scale == static_cast<int>( ScaleE::IONIAN );
            if ( h.m_changeBar >= 0 ) ++keyChanges;
            for ( size_t i = 1; i < plan.m_sections.size(); ++i )
            {
                if ( plan.m_sections[i].m_kind != SectionKindE::DROP ) continue;
                const int d = static_cast<int>( plan.m_sections[i].m_beat / 4.0 );
                if ( h.m_bars[static_cast<size_t>( d - 1 )].m_degree != ( major ? 4 : 6 ) ||
                     h.m_bars[static_cast<size_t>( d - 2 )].m_degree != ( major ? 4 : 6 ) )
                    ++liftBad;
                if ( h.m_bars[static_cast<size_t>( d )].m_degree != ( major ? 5 : 0 ) &&
                     h.m_bars[static_cast<size_t>( d )].m_degree != 0 )
                    ++resolveBad;
            }
            std::array<int, 4> prev{ 48, 52, 55, 60 };
            for ( int bar = 0; bar < plan.m_bars; ++bar )
            {
                for ( int t = 0; t < 3; ++t )
                {
                    const int iv = ( ( h.m_bars[static_cast<size_t>( bar )].m_tones[t] ) % 12 + 12 ) % 12;
                    const int cs = scale == static_cast<int>( ScaleE::DORIAN ) ||
                                           scale == static_cast<int>( ScaleE::PHRYGIAN ) || major
                                       ? scale
                                       : 0;
                    if ( !inScale( cs, iv ) && !( t == 1 && h.m_bars[static_cast<size_t>( bar )].m_degree == 4 ) )
                        ++scaleBad;
                }
                const std::array<int, 4> v = voicePad( h, bar, prev, bar == 0 );
                prev = v;
                bool open = v[0] >= 40 && v[3] - v[0] >= 15 && v[3] - v[0] <= 24 && v[0] % 12 != h.pc( bar, 1 );
                for ( size_t k = 0; k < 4; ++k )
                    for ( size_t q = 0; q < k; ++q )
                        if ( v[q] < 53 && ( v[k] - v[q] == 3 || v[k] - v[q] == 4 ) ) open = false;
                voiceBad += !open;
            }
        }
    }
    // The turn (23.12.2026): from the main drop on every second pass of the loop changes one chord, before it none.
    int tracks = 0, turned = 0, early = 0, wide = 0, answered = 0;
    for ( int st = 0; st < static_cast<int>( StyleE::COUNT ); ++st )
    {
        const StyleProfile &prof = styleProfile( static_cast<StyleE>( st ) );
        if ( prof.m_barsPerChord >= 16 ) continue;
        for ( uint64_t seed = 1; seed <= 12; ++seed )
        {
            Rng r;
            r.seed( seed );
            int key, scale;
            drawKey( prof, r, key, scale );
            const Plan    plan = planTrack( prof, 256, seed );
            const Harmony h = composeHarmony( plan, prof, key, scale, seed * 7 );
            if ( plan.m_mainDrop < 0 ) continue;
            ++tracks;
            const Section &s = plan.m_sections[static_cast<size_t>( plan.m_mainDrop )];
            const int      start = static_cast<int>( s.m_beat / 4.0 ), n = static_cast<int>( s.m_length / 4.0 );
            const int      pass = h.m_pass;
            turned += h.m_turnBar >= 0;
            early += h.m_turnBar >= 0 && h.m_turnBar < start;
            answered += h.m_answer != 0;
            if ( h.m_answer != 0 ) continue;   // (its second half has chords of its own: testComposer)
            // Two passes side by side: no more than one chord apart.
            for ( int b = start; b + 2 * pass <= start + n; b += 2 * pass )
            {
                int apart = 0;
                for ( int k = 0; k < pass; k += h.m_unit )
                    apart += h.m_bars[static_cast<size_t>( b + k )].m_degree !=
                             h.m_bars[static_cast<size_t>( b + pass + k )].m_degree;
                wide += apart > 1;
            }
        }
    }
    check( turned >= tracks / 2 && turned < tracks && early == 0 && wide == 0,
           "from the main drop on every second pass of the loop turns one chord, or answers with its own",
           fmt( "%d of %d tracks (%d answers), %d before the main drop, %d turns with more than one", turned, tracks,
                answered, early, wide ) );
    check( liftBad == 0, "the two bars before a drop on VII (major: V)", fmt( "%d drops", liftBad ) );
    check( resolveBad == 0, "the drop resolves on the tonic chord", fmt( "%d drops", resolveBad ) );
    check( scaleBad == 0, "every chord tone in the chord's scale (the major V of harmonic minor aside)",
           fmt( "%d tones", scaleBad ) );
    check( voiceBad == 0,
           "the pad's chords open: root or fifth from E2 up below, 15 to 24 semitones, no third under F3",
           fmt( "%d voicings", voiceBad ) );
    std::printf( "         (%d of the plans change key)\n", keyChanges );
    // 03.12.2026: Dorian's vi and Phrygian's v were diminished pads, their tritone at the bottom.
    int dim = 0;
    for ( int scale = 0; scale < static_cast<int>( ScaleE::COUNT ); ++scale )
        for ( int degree = 0; degree < 7; ++degree )
        {
            const Chord c = chordOn( scale, degree );
            dim += c.m_tones[2] - c.m_tones[0] != 7;
        }
    check( dim == 0, "no diminished chord on any degree of any mode (a perfect fifth over every root)",
           fmt( "%d chords", dim ) );
}

/**
 * The composer: the same seed gives the same score to the bit; rerolling one unit (the melody) leaves the drums and the
 * bass exactly as they were and changes the lead.
 */
void testComposer()
{
    section( "the composer: determinism and rerolls" );
    auto        p = std::make_unique<ParamStore>();
    const Score a = composeTrack( *p, 21 ), b = composeTrack( *p, 21 );
    bool        same = a.m_notes.size() == b.m_notes.size();
    for ( size_t i = 0; same && i < a.m_notes.size(); ++i )
        same = a.m_notes[i].m_beat == b.m_notes[i].m_beat && a.m_notes[i].m_pitch == b.m_notes[i].m_pitch &&
               a.m_notes[i].m_part == b.m_notes[i].m_part && a.m_notes[i].m_velocity == b.m_notes[i].m_velocity;
    check( same && !a.m_notes.empty(), "the same seed, the same score", fmt( "%zu notes", a.m_notes.size() ) );
    // The track's key reaches the knobs the deck tunes the kick, the kit and the effects by.
    {
        int right = 0;
        for ( uint64_t seed = 1; seed <= 6; ++seed )
        {
            const Score s = composeTrack( *p, seed );
            right += s.knobAt( p->id( ModuleE::COMPOSE, 0, compose::KEY ), 0.0 ) == static_cast<float>( s.m_keyRoot ) &&
                     s.knobAt( p->id( ModuleE::COMPOSE, 0, compose::SCALE ), 0.0 ) == static_cast<float>( s.m_scale );
        }
        check( right == 6, "the track's key and scale on the knobs (the kick's, the kit's, the effects' tuning)",
               fmt( "%d of 6", right ) );
    }
    // 03.12.2026: the key change moves the knob with it (the kick, the kit and the effects stayed in the first key).
    {
        const int keyId = p->id( ModuleE::COMPOSE, 0, compose::KEY );
        int       changes = 0, followed = 0;
        for ( uint64_t seed = 1; seed <= 12; ++seed )
        {
            TrackInfo   info;
            const Score s = composeTrack( *p, seed, TrackRequest{}, nullptr, std::string(), &info );
            if ( info.m_keyChangeBar < 0 ) continue;
            ++changes;
            const float to = static_cast<float>( ( s.m_keyRoot + 3 ) % 12 );
            for ( const Gesture &g : s.m_gestures )
                followed += g.m_param == keyId && g.m_beat == 4.0 * info.m_keyChangeBar &&
                            p->fromNormalised( keyId, p->toNormalised( keyId, static_cast<float>( s.m_keyRoot ) ) +
                                                          g.m_to ) == to;
        }
        check( changes > 0 && followed == changes, "a key change moves the key knob a minor third up with it",
               fmt( "%d of %d", followed, changes ) );
    }
    // PLAN 6.9: a unit rerolled draws its voices again and leaves every other note as it was, to the velocity.
    using KeyT = std::tuple<double, double, int, int, float>;
    auto notesOf = []( const Score &s, std::initializer_list<PartE> parts, bool inside )
    {
        std::vector<KeyT> out;
        for ( const NoteEvent &n : s.m_notes )
        {
            const bool in = std::find( parts.begin(), parts.end(), n.m_part ) != parts.end();
            if ( in == inside )
                out.push_back( { n.m_beat, n.m_length, static_cast<int>( n.m_part ), n.m_pitch, n.m_velocity } );
        }
        return out;
    };
    auto sameForm = []( const Score &x, const Score &y )
    {
        bool s = x.m_sections.size() == y.m_sections.size();
        for ( size_t i = 0; s && i < x.m_sections.size(); ++i )
            s = x.m_sections[i].m_beat == y.m_sections[i].m_beat && x.m_sections[i].m_kind == y.m_sections[i].m_kind;
        return s;
    };
    struct Case
    {
        const char                  *m_style;
        const char                  *m_unit;
        std::initializer_list<PartE> m_parts;
    };
    const Case cases[] = {
        { "Uplifting", "motif", { PartE::LEAD, PartE::COUNTER, PartE::STRINGS } },
        { "Uplifting", "lead", { PartE::LEAD, PartE::COUNTER, PartE::STRINGS } },
        { "Uplifting", "arp", { PartE::ARP } },
        { "Uplifting", "pluck", { PartE::PLUCK, PartE::STAB } },
        { "Uplifting",
          "drums",
          { PartE::PERC1, PartE::PERC2, PartE::PERC3, PartE::PERC4, PartE::PERC5, PartE::PERC6, PartE::PERC7,
            PartE::PERC8, PartE::PERC9, PartE::PERC10 } },
        { "Uplifting", "fx", { PartE::FX } },
        { "Uplifting", "sounds", {} },
        { "Acid", "acid", { PartE::ACID } },
        { "Dream House", "motif", { PartE::PIANO, PartE::COUNTER, PartE::STRINGS } },
    };
    int         isolated = 0, changed = 0, total = 0;
    std::string bad;
    for ( const Case &k : cases )
    {
        auto q = std::make_unique<ParamStore>();
        q->parseText( std::string( "compose.style=" ) + k.m_style );
        for ( uint64_t seed : { 21ull, 22ull } )
        {
            const Score base = composeTrack( *q, seed );
            Curation    cur;
            cur.reroll( k.m_unit );
            const Score re = composeTrack( *q, seed, TrackRequest{}, &cur );
            ++total;
            const bool iso =
                notesOf( base, k.m_parts, false ) == notesOf( re, k.m_parts, false ) && sameForm( base, re );
            // (Its own: its notes, or its automation and knob sets -- the effects' throws, the sounds.)
            bool automation =
                base.m_gestures.size() != re.m_gestures.size() || base.m_knobs.size() != re.m_knobs.size();
            for ( size_t i = 0; !automation && i < base.m_gestures.size(); ++i )
                automation = base.m_gestures[i].m_param != re.m_gestures[i].m_param ||
                             base.m_gestures[i].m_beat != re.m_gestures[i].m_beat ||
                             base.m_gestures[i].m_to != re.m_gestures[i].m_to;
            for ( size_t i = 0; !automation && i < base.m_knobs.size(); ++i )
                automation = base.m_knobs[i].m_value != re.m_knobs[i].m_value;
            const bool moved = automation || notesOf( base, k.m_parts, true ) != notesOf( re, k.m_parts, true ) ||
                               notesOf( base, k.m_parts, true ).empty();
            isolated += iso;
            changed += moved;
            if ( !iso || !moved ) bad += std::string( " " ) + k.m_style + "/" + k.m_unit;
        }
    }
    check( isolated == total, "a rerolled unit leaves every other voice as it was, to the velocity",
           fmt( "%d of %d%s", isolated, total, bad.c_str() ) );
    check( changed == total, "and draws its own voices again", fmt( "%d of %d", changed, total ) );
    // The matrix and a section: the form stays, the matrix moves.
    int formKept = 0, matrixMoved = 0;
    for ( uint64_t seed = 1; seed <= 6; ++seed )
    {
        const Score base = composeTrack( *p, seed );
        for ( const char *u : { "matrix", "section5" } )
        {
            Curation cur;
            cur.reroll( u );
            const Score re = composeTrack( *p, seed, TrackRequest{}, &cur );
            formKept += sameForm( base, re );
            bool kept = base.m_layers.size() == re.m_layers.size();
            for ( size_t i = 0; kept && i < base.m_layers.size(); ++i )
                kept = base.m_layers[i].m_state == re.m_layers[i].m_state;
            matrixMoved += !kept;
        }
    }
    check( formKept == 12, "a rerolled matrix or section keeps the form", fmt( "%d of 12", formKept ) );
    check( matrixMoved >= 6, "and moves the layer matrix (mostly)", fmt( "%d of 12", matrixMoved ) );
    // The vacuum before a drop (rule 5, Phosphene's four): all four drawn over some tracks, and nothing sounds in one but
    // the kick on the last beat where the variant keeps it.
    int kinds[4] = {}, loud = 0, cues = 0;
    for ( uint64_t seed = 1; seed <= 12; ++seed )
    {
        const StyleProfile &prof = styleProfile( StyleE::UPLIFTING );
        const Plan          plan = planTrack( prof, 256, seed );
        for ( const Vacuum &v : plan.m_vacuums )
            ++kinds[v.m_kickOn4 ? 3 : v.m_from == 3.0 ? 0 : v.m_from == 2.0 ? 1 : 2];
        TrackRequest req;
        req.m_profile = &prof;
        req.m_bars = 256;   // (the plan above)
        const Score sc = composeTrack( *p, seed, req );
        for ( const NoteEvent &n : sc.m_notes )
        {
            if ( n.m_part == PartE::FX ) continue;   // (the riser and the reverse crash run into the drop)
            if ( n.m_voice == 2 )
            {
                ++cues;   // (the cue: the lead's own upbeat on the last beat)
                continue;
            }
            for ( const Vacuum &v : plan.m_vacuums )
                if ( n.m_beat >= 4.0 * v.m_bar + v.m_from - 1e-9 && n.m_beat < 4.0 * ( v.m_bar + 1 ) &&
                     !( v.m_kickOn4 && ( n.m_part == PartE::KICK || n.m_part == PartE::GHOST ) &&
                        n.m_beat == 4.0 * v.m_bar + 3.0 ) )
                    ++loud;
        }
    }
    check(
        kinds[0] > 0 && kinds[1] > 0 && kinds[2] > 0 && kinds[3] > 0, "the four vacuums before a drop",
        fmt( "a beat %d, two beats %d, the bar %d, the kick alone on 4 %d", kinds[0], kinds[1], kinds[2], kinds[3] ) );
    check( loud == 0 && cues > 0, "nothing sounds in a vacuum but the kick it keeps and the cue into the drop",
           fmt( "%d notes, %d of cues", loud, cues ) );
    // The loop's answer (26.12.2026, Harmony.h AnswerE): about its share of the tracks, all three kinds, at least three
    // chords of four other than the loop's in their place, and no chord twice in a row at the seams.
    {
        const StyleProfile &prof = styleProfile( StyleE::UPLIFTING );
        int                 answers[4] = {}, bad = 0;
        for ( uint64_t seed = 1; seed <= 200; ++seed )
        {
            const Plan    plan = planTrack( prof, 256, seed );
            const Harmony h = composeHarmony( plan, prof, 9, static_cast<int>( ScaleE::AEOLIAN ), mixSeed( seed, 77 ) );
            ++answers[h.m_answer];
            if ( h.m_answer == 0 || h.m_turnBar < h.m_pass || h.m_turnBar + h.m_pass > plan.m_bars ) continue;
            int other = 0;
            for ( int b = 0; b < h.m_pass; ++b )
                other += h.m_bars[static_cast<size_t>( h.m_turnBar + b )].m_degree !=
                         h.m_bars[static_cast<size_t>( h.m_turnBar + b - h.m_pass )].m_degree;
            bad += 2 * other < h.m_pass;
        }
        const int n = answers[1] + answers[2] + answers[3];
        check(
            n >= 40 && n <= 100 && answers[1] > 5 && answers[2] > 5 && answers[3] > 5 && bad == 0,
            "the loop gets an answer in a third of the tracks, of all three kinds",
            fmt( "of 200: BCDB %d, EFAB %d, EFGH %d; %d too like the loop", answers[1], answers[2], answers[3], bad ) );
    }
    // The filter runs (23.12.2026). The 303's rise plays to its end: until then a step every eight bars cut it short. No
    // voice of the lead, the pluck and the arp stands still while it plays, and Deep's pad opens in its breakdown. And
    // the acid line is a riff: over one root most of its bars are one bar.
    {
        int   steps = 0, still = 0, voices = 0, shut = 0, breakdowns = 0;
        long  acidBars = 0, riffBars = 0;
        float widest = 0.0f;
        for ( int st = 0; st < 5; ++st )
            for ( uint64_t seed = 1; seed <= 6; ++seed )
            {
                const StyleProfile &prof = styleProfile( static_cast<StyleE>( st ) );
                TrackRequest        req;
                req.m_profile = &prof;
                TrackInfo   info;
                const Score s = composeTrack( *p, seed, req, nullptr, std::string(), &info );
                const int   acid = p->id( ModuleE::ACID, 0, synth::CUTOFF );
                for ( const Gesture &g : s.m_gestures )
                    steps += g.m_param == acid && g.m_beat > 0.0 && g.m_length <= 0.0;
                const std::pair<PartE, PolyInstanceE> lines[3] = { { PartE::LEAD, PolyInstanceE::LEAD },
                                                                   { PartE::PLUCK, PolyInstanceE::PLUCK },
                                                                   { PartE::ARP, PolyInstanceE::ARP } };
                for ( const auto &[part, inst] : lines )
                {
                    std::set<int> bars;
                    for ( const NoteEvent &n : s.m_notes )
                        if ( n.m_part == part ) bars.insert( static_cast<int>( n.m_beat / 4.0 ) );
                    if ( bars.size() < 32 ) continue;
                    ++voices;
                    const int cut = p->id( ModuleE::POLY, static_cast<int>( inst ), poly::CUTOFF );
                    float     lo = 1.0f, hi = -1.0f, last = 9.0f;
                    int       alike = 0, longest = 0;
                    for ( int bar : bars )
                    {
                        const float v = s.gestureOffset( cut, 4.0 * bar + 2.0 );
                        alike = std::fabs( v - last ) < 0.002f ? alike + 1 : 0;
                        longest = std::max( longest, alike );
                        last = v;
                        lo = std::min( lo, v );
                        hi = std::max( hi, v );
                    }
                    still += longest > 8 || hi - lo < 0.1f;
                    widest = std::max( widest, hi - lo );
                }
                if ( static_cast<StyleE>( st ) == StyleE::DEEP && info.m_breakdownBar >= 0 )
                    for ( const auto &[from, to] : info.m_breakdowns )
                    {
                        if ( from != info.m_breakdownBar || to - from < 8 ) continue;
                        const int cut = p->id( ModuleE::POLY, static_cast<int>( PolyInstanceE::PAD ), poly::CUTOFF );
                        ++breakdowns;
                        shut +=
                            s.gestureOffset( cut, 4.0 * to - 0.5 ) - s.gestureOffset( cut, 4.0 * from + 0.5 ) < 0.08f;
                    }
                std::map<int, std::vector<std::pair<int, int>>> bars;
                for ( const NoteEvent &n : s.m_notes )
                    if ( n.m_part == PartE::ACID )
                        bars[static_cast<int>( n.m_beat / 4.0 )].push_back(
                            { static_cast<int>( std::lround( n.m_beat * 4.0 ) ) % 16, n.m_pitch } );
                std::map<std::vector<std::pair<int, int>>, int> forms;
                for ( auto &[bar, line] : bars )
                {
                    const int root = line.front().second;
                    for ( auto &n : line ) n.second -= root;
                    ++forms[line];
                }
                std::vector<int> counts;
                for ( const auto &k : forms ) counts.push_back( k.second );
                std::sort( counts.rbegin(), counts.rend() );
                acidBars += static_cast<long>( bars.size() );
                for ( size_t k = 0; k < std::min<size_t>( 2, counts.size() ); ++k ) riffBars += counts[k];
            }
        check( steps == 0, "nothing cuts the 303's cutoff curve short", fmt( "%d steps", steps ) );
        check( voices > 20 && still == 0, "the lead's, the pluck's and the arp's filters move while they play",
               fmt( "%d of %d stand, the widest run %.2f of the knob", still, voices, widest ) );
        check( breakdowns > 0 && shut == 0, "Deep's pad opens in the breakdown",
               fmt( "%d of %d stay shut", shut, breakdowns ) );
        check( acidBars > 100 && riffBars * 10 >= acidBars * 6, "the acid line is a riff, not a wander",
               fmt( "%ld of %ld bars are the riff's two forms", riffBars, acidBars ) );
    }
}

/**
 * The groove (28.12.2026): the kit's accents are heard and differ from track to track, the conga's figure is one, two or four
 * bars long, the sub plays where a rolling bass strikes, and all of it stays on the grid (docs/PLAN.md 2.3: no swing).
 */
void testGroove()
{
    auto          p = std::make_unique<ParamStore>();
    int           tracks = 0, flat = 0, offGrid = 0, rolling = 0, sparse = 0, returns[5] = {};
    std::set<int> hats;
    for ( int st = 0; st < 5; ++st )
        for ( uint64_t seed = 1; seed <= 12; ++seed )
        {
            const StyleProfile &prof = styleProfile( static_cast<StyleE>( st ) );
            TrackRequest        req;
            req.m_profile = &prof;
            const Score s = composeTrack( *p, seed, req, nullptr, std::string(), nullptr );
            // Per bar: the conga's strokes, the bass's and the sub's as masks; the closed hat's loudest and softest place.
            std::map<int, unsigned> conga, bass, sub;
            float                   place[4] = {};
            for ( const NoteEvent &n : s.m_notes )
            {
                const double   at = n.m_beat * 4.0;
                const long     step = std::lround( at );
                const int      bar = static_cast<int>( step / 16 );
                const unsigned bit = 1u << ( step % 16 );
                const int      lane = laneOf( n.m_part );
                if ( ( lane >= 0 && n.m_pitch != 38 ) || n.m_part == PartE::BASS || n.m_part == PartE::SUB )
                    offGrid += std::fabs( at - static_cast<double>( step ) ) > 1e-6;
                if ( lane >= 0 && n.m_pitch == 63 ) conga[bar] |= bit;
                if ( lane >= 0 && n.m_pitch == 42 ) place[step % 4] = std::max( place[step % 4], n.m_velocity );
                if ( n.m_part == PartE::BASS ) bass[bar] |= bit;
                if ( n.m_part == PartE::SUB ) sub[bar] |= bit;
            }
            float lo = 1.0f, hi = 0.0f;
            for ( float v : place )
                if ( v > 0.0f )
                {
                    lo = std::min( lo, v );
                    hi = std::max( hi, v );
                }
            ++tracks;
            const float span = KitDbPerDecade * std::log10( hi / lo );
            flat += span < 3.0f;
            hats.insert( static_cast<int>( std::lround( span ) ) );
            // The bars after which the conga's figure comes back.
            for ( int lag : { 1, 2, 4 } )
            {
                int same = 0, pairs = 0;
                for ( const auto &[bar, mask] : conga )
                    if ( const auto other = conga.find( bar + lag ); other != conga.end() )
                    {
                        ++pairs;
                        same += other->second == mask;
                    }
                if ( pairs < 8 || same * 10 < pairs * 9 ) continue;
                ++returns[lag];
                break;
            }
            // Three strokes in a beat: the sub has them all.
            for ( const auto &[bar, mask] : bass )
                if ( const auto under = sub.find( bar ); under != sub.end() && ( mask & 0xEEEEu ) == 0xEEEEu )
                {
                    ++rolling;
                    sparse += ( under->second & 0xEEEEu ) != 0xEEEEu;
                }
        }
    check( flat * 10 <= tracks && hats.size() >= 6, "the closed hat has accents, in every track its own",
           fmt( "%d of %d under 3 dB, %zu different spans", flat, tracks, hats.size() ) );
    check( returns[1] > 2 && returns[2] > 2 && returns[4] > 2, "the conga's figure is one, two or four bars long",
           fmt( "%d, %d, %d tracks", returns[1], returns[2], returns[4] ) );
    check( rolling > 100 && sparse == 0, "the sub rolls with the bass",
           fmt( "%d of %d bars without", sparse, rolling ) );
    check( offGrid == 0, "the kit, the bass and the sub stay on the grid", fmt( "%d notes off it", offGrid ) );
}

/**
 * The Leveler (Leveler.h) on a composed Uplifting track: the drop at the style's target within half a dB, the breakdown
 * under it by the style's gap within 0.6 LU, the lead within its window against the kick.
 */
void testLeveler()
{
    section( "the Leveler: loudness, the breakdown, the balance" );
    auto p = std::make_unique<ParamStore>();
    p->parseText( "compose.style=Uplifting" );
    Score                           sc = composeTrack( *p, 5 );
    const std::vector<LevelReading> r = levelScore( sc, *p );
    check( r.size() == 1, "one reading" );
    if ( r.empty() ) return;
    check( std::fabs( r[0].m_after + r[0].m_trim - r[0].m_measured - r[0].m_trim ) >= 0.0f &&
               std::fabs( r[0].m_after - r[0].m_target ) < 0.8f,
           "the drop at the style's target",
           fmt( "%.1f LUFS after the correction, target %.1f", r[0].m_after, r[0].m_target ) );
    check( !std::isnan( r[0].m_gapAfter ) && std::fabs( r[0].m_gapAfter - sc.m_levels[0].m_gapLu ) < 0.6f,
           "the breakdown under the drop by the style's gap",
           fmt( "%.1f LU (as composed %.1f), target %.1f, correction %+.1f dB", r[0].m_gapAfter, r[0].m_gapBefore,
                sc.m_levels[0].m_gapLu, r[0].m_breakDb ) );
    float lo, hi;
    balanceWindow( static_cast<int>( BalPartE::LEAD ), -1, lo, hi );
    const float lead =
        r[0].m_found[static_cast<size_t>( BalPartE::LEAD )] + r[0].m_bal[static_cast<size_t>( BalPartE::LEAD )];
    check( std::isnan( r[0].m_found[static_cast<size_t>( BalPartE::LEAD )] ) ||
               ( lead >= lo - 0.01f && lead <= hi + 0.01f ),
           "the lead inside its window against the kick", fmt( "%.1f dB (window %.0f .. %.0f)", lead, lo, hi ) );
}

/**
 * The corpus model (Corpus.h): every conditional distribution sums to one, the constrained sampler never leaves the
 * allowed steps, reports an impossible constraint, and draws exactly in proportion to the model (Pachet and Roy): for
 * three positions of two allowed steps each, the eight lines' frequencies against their enumerated probabilities.
 */
void testCorpus()
{
    section( "the corpus model and the constrained sampler" );
    double worst = 0.0;
    for ( int role = 0; role < CorpusRoleCount; ++role )
    {
        const StepModel &m = corpusModel( static_cast<CorpusRoleIdE>( role ) );
        for ( int a = -1; a < CorpusAlpha; a += 3 )
            for ( int b = -1; b < CorpusAlpha; b += 4 )
            {
                if ( a >= 0 && b < 0 ) continue;
                double s = 0.0;
                for ( int c = 0; c < CorpusAlpha; ++c ) s += m.p( a, b, c );
                worst = std::max( worst, std::fabs( s - 1.0 ) );
            }
    }
    check( worst < 1e-4, "every distribution of every role sums to one", fmt( "worst deviation %.1e", worst ) );

    const StepModel &lead = corpusModel( CorpusRoleIdE::LEAD );
    Rng              r;
    r.seed( 99 );
    int outside = 0, failed = 0;
    for ( int t = 0; t < 200; ++t )
    {
        std::vector<std::array<bool, CorpusAlpha>> allowed( 12 );
        for ( auto &row : allowed )
        {
            row.fill( false );
            for ( int k = 0; k < 3; ++k ) row[static_cast<size_t>( r.below( CorpusAlpha ) )] = true;
        }
        std::vector<int> out;
        if ( !sampleConstrained( lead, 12, allowed, nullptr, r, out ) )
        {
            ++failed;
            continue;
        }
        for ( size_t i = 0; i < out.size(); ++i )
            if ( !allowed[i][static_cast<size_t>( out[i] )] ) ++outside;
    }
    check( outside == 0 && failed == 0, "200 lines under random constraints, every step allowed",
           fmt( "%d outside, %d failed", outside, failed ) );
    {
        std::vector<std::array<bool, CorpusAlpha>> allowed( 4 );
        for ( auto &row : allowed ) row.fill( true );
        allowed[2].fill( false );
        std::vector<int> out;
        check( !sampleConstrained( lead, 4, allowed, nullptr, r, out ),
               "an impossible constraint is reported, nothing drawn" );
    }
    // Exactness: the tonic or the fifth at each of three positions.
    const int                                  s0 = 7, s1 = 11;
    std::vector<std::array<bool, CorpusAlpha>> allowed( 3 );
    for ( auto &row : allowed )
    {
        row.fill( false );
        row[s0] = row[s1] = true;
    }
    double pExact[8], total = 0.0;
    for ( int k = 0; k < 8; ++k )
    {
        const int x0 = k & 1 ? s1 : s0, x1 = k & 2 ? s1 : s0, x2 = k & 4 ? s1 : s0;
        pExact[k] = lead.p( -1, -1, x0 ) * lead.p( -1, x0, x1 ) * lead.p( x0, x1, x2 );
        total += pExact[k];
    }
    int       counts[8] = {};
    const int draws = 40000;
    for ( int t = 0; t < draws; ++t )
    {
        std::vector<int> out;
        sampleConstrained( lead, 3, allowed, nullptr, r, out );
        counts[( out[0] == s1 ? 1 : 0 ) + ( out[1] == s1 ? 2 : 0 ) + ( out[2] == s1 ? 4 : 0 )]++;
    }
    double dev = 0.0;
    for ( int k = 0; k < 8; ++k )
        dev = std::max( dev, std::fabs( counts[k] / static_cast<double>( draws ) - pExact[k] / total ) );
    check( dev < 0.01, "the sampler draws in proportion to the model",
           fmt( "largest deviation %.4f over the eight lines", dev ) );
}

/**
 * The memorisation gate (Memo.h): the engine's hash is the tool's (the probe window, also transposed), thin windows do
 * not count, and the Bloom filter answers "maybe" for few windows it does not hold.
 */
void testMemo()
{
    section( "the memorisation gate" );
    std::vector<int> top( 64, -1 );
    const int        probe[5][2] = { { 0, 60 }, { 4, 62 }, { 8, 63 }, { 12, 60 }, { 16, 65 } };
    for ( const auto &n : probe ) top[static_cast<size_t>( n[0] )] = n[1];
    uint64_t   h = 0, h5 = 0;
    const bool ok = memoWindowHash( top, 0, h );
    for ( int &p : top )
        if ( p >= 0 ) p += 5;
    memoWindowHash( top, 0, h5 );
    check( ok && h == MemoProbeHash, "the engine hashes a window as Tools/corpus/memorisation.py does",
           fmt( "%016llx", static_cast<unsigned long long>( h ) ) );
    check( h5 == h, "in any key" );
    top[16] = -1;
    uint64_t h4 = 0;
    check( !memoWindowHash( top, 0, h4 ), "four notes are too few to count" );
    Rng r;
    r.seed( 7 );
    int maybe = 0;
    for ( int t = 0; t < 20000; ++t )
    {
        const uint64_t x = r.next();
        maybe += memoContains( x );
    }
    check( maybe < 100, "few false \"maybe\"s", fmt( "%d of 20000 random windows (%.2f %%)", maybe, maybe / 200.0 ) );
}

/**
 * The lead (Melody.h) over six seeds of Uplifting and Dream House: every note on a beat a tone of its bar's chord,
 * every note a tone of the scale or the chord, the register between E3 and C7, no bar starting two bars of a known
 * track, and the motif back in every phrase of the main drop.
 */
void testMelody()
{
    section( "the lead: rules, register, memorisation" );
    int notes = 0, offChord = 0, strong = 0, offScale = 0, register_ = 0, hits = 0, empty = 0, pluckOff = 0;
    int rubs = 0, phrases = 0, returned = 0;   // 23.12.2026: held notes a semitone off the chord; the hook coming back
    for ( StyleE st : { StyleE::UPLIFTING, StyleE::DREAM_HOUSE } )
    {
        const StyleProfile &prof = styleProfile( st );
        for ( uint64_t seed = 1; seed <= 6; ++seed )
        {
            Rng kr;
            kr.seed( seed );
            int key, scale;
            drawKey( prof, kr, key, scale );
            const Plan    plan = planTrack( prof, 256, seed );
            const Harmony h = composeHarmony( plan, prof, key, scale, seed * 7 );
            Score         sc;
            sc.clear( 138.0 );
            MelodyContext mc;
            mc.m_plan = &plan;
            mc.m_harmony = &h;
            mc.m_score = &sc;
            mc.m_piano = prof.m_lead == LeadKindE::PIANO;
            mc.m_anthemShare = mc.m_piano ? 1.0f : 0.7f;
            writeLead( mc, seed * 131, seed * 137 );
            writePluck( mc, seed * 139 );
            std::vector<int> top( static_cast<size_t>( plan.m_bars ) * 16, -1 );
            int              n = 0;
            for ( const NoteEvent &e : sc.m_notes )
            {
                if ( e.m_part == PartE::PLUCK )
                {
                    // 03.12.2026: the pluck's surprise note went a whole tone up, out of the key over the minor v.
                    const int  bar = std::min( static_cast<int>( e.m_beat / 4.0 ), plan.m_bars - 1 );
                    const int  shift = h.m_shift[static_cast<size_t>( bar )];
                    const int  rel = ( ( e.m_pitch % 12 - key - shift ) % 12 + 12 ) % 12;
                    const bool aeolian = scale == static_cast<int>( ScaleE::HARMONIC_MINOR ) ||
                                         scale == static_cast<int>( ScaleE::MINOR_PENTATONIC );
                    const int  pc = e.m_pitch % 12;
                    pluckOff += !inScale( aeolian ? static_cast<int>( ScaleE::AEOLIAN ) : scale, rel ) &&
                                pc != h.pc( bar, 0 ) && pc != h.pc( bar, 1 ) && pc != h.pc( bar, 2 );
                    continue;
                }
                if ( e.m_part != PartE::LEAD && e.m_part != PartE::PIANO ) continue;
                ++n;
                const int  bar = std::min( static_cast<int>( e.m_beat / 4.0 ), plan.m_bars - 1 );
                const int  pc = e.m_pitch % 12;
                const bool chord = pc == h.pc( bar, 0 ) || pc == h.pc( bar, 1 ) || pc == h.pc( bar, 2 );
                const bool onBeat = std::fabs( e.m_beat - std::round( e.m_beat ) ) < 1e-9;
                if ( onBeat && std::llround( e.m_beat ) % 2 == 0 )
                {
                    ++strong;
                    offChord += !chord;
                }
                auto inChord = [&]( int p )
                { return p % 12 == h.pc( bar, 0 ) || p % 12 == h.pc( bar, 1 ) || p % 12 == h.pc( bar, 2 ); };
                if ( ( onBeat || e.m_length >= 0.45 ) && !chord &&
                     ( inChord( e.m_pitch + 1 ) || inChord( e.m_pitch + 11 ) ) )
                    ++rubs;
                const int rel = ( ( pc - key - h.m_shift[static_cast<size_t>( bar )] ) % 12 + 12 ) % 12;
                bool      ok = chord || inScale( scale, rel );
                if ( scale == static_cast<int>( ScaleE::HARMONIC_MINOR ) ||
                     scale == static_cast<int>( ScaleE::MINOR_PENTATONIC ) )
                    ok = ok || inScale( static_cast<int>( ScaleE::AEOLIAN ), rel );
                if ( !ok ) ++offScale;
                if ( e.m_pitch < ( e.m_part == PartE::PIANO ? 52 : 47 ) ||
                     e.m_pitch > ( e.m_part == PartE::PIANO ? 96 : 84 ) )
                    ++register_;
                top[static_cast<size_t>( std::llround( e.m_beat * 4.0 ) )] =
                    std::max( top[static_cast<size_t>( std::llround( e.m_beat * 4.0 ) )], e.m_pitch );
            }
            notes += n;
            if ( n == 0 ) ++empty;
            if ( memoHitsAnyBar( top ) ) ++hits;
            // The hook returns: eight bars of a drop and the eight before them, over the same chords, note for note
            // (an octave aside: the main drop's second half is up). What sounds in their last beat and a half is the next
            // phrase's upbeat (29.12.2026), there or not as the tune goes on or rests: not this one's.
            for ( const Section &s : plan.m_sections )
            {
                if ( s.m_kind != SectionKindE::DROP ) continue;
                const int first = static_cast<int>( s.m_beat / 4.0 ), bars = static_cast<int>( s.m_length / 4.0 );
                for ( int bar = first + 8; bar + 8 <= first + bars; bar += 8 )
                {
                    bool                             same = true;
                    std::vector<std::pair<int, int>> line[2];
                    for ( int k = 0; k < 8; ++k )
                    {
                        for ( int i = 0; i < 3; ++i ) same = same && h.pc( bar + k, i ) == h.pc( bar - 8 + k, i );
                        for ( int at : { bar + k, bar - 8 + k } )
                            same = same && plan.at( at, LayerE::LEAD ) == LayerStateE::ON;
                    }
                    if ( !same ) continue;
                    for ( const NoteEvent &e : sc.m_notes )
                        if ( e.m_part == PartE::LEAD || e.m_part == PartE::PIANO )
                            for ( int w = 0; w < 2; ++w )
                            {
                                const double at = e.m_beat - 4.0 * ( bar - 8 * w );
                                if ( at >= 0.0 && at < 30.5 )
                                    line[w].push_back(
                                        { static_cast<int>( std::lround( at * 4.0 ) ), e.m_pitch % 12 } );
                            }
                    ++phrases;
                    returned += line[0] == line[1];
                }
            }
        }
    }
    check( empty == 0, "every track has its lead", fmt( "%d notes in 12 tracks", notes ) );
    // Nearly every one until 24.12.2026, and no hook survived a change of chord by it: a motif that keeps its shape over the
    // next chord has a fourth or a ninth there now and then. None may stand a semitone from the chord (next check).
    check( offChord * 4 <= strong, "three in four notes on beats 1 and 3 are tones of their chord",
           fmt( "%d of %d not", offChord, strong ) );
    check( rubs == 0, "no note on a beat or held for an eighth stands a semitone from its chord",
           fmt( "%d do", rubs ) );
    check( phrases >= 10 && returned * 4 >= phrases * 3, "the hook returns as it was over the same chords",
           fmt( "%d of %d phrases", returned, phrases ) );
    check( offScale == 0, "every note is a tone of the scale or the chord", fmt( "%d not", offScale ) );
    check( pluckOff == 0, "and every note of the pluck, its surprises too", fmt( "%d not", pluckOff ) );
    check( register_ == 0, "the register between E3 and C7", fmt( "%d outside", register_ ) );
    check( hits == 0, "no two bars of a known track", fmt( "%d tracks with a hit", hits ) );
}

/**
 * @brief One piano note (held @p hold s) over @p secs s, the channels' mean, with the knobs' defaults and @p pedal.
 * @param[in,out] p            the piano
 * @param[in]     midi         the MIDI note
 * @param[in]     vel          the velocity, 0..1
 * @param[in]     hold         the seconds held
 * @param[in]     secs         the seconds rendered
 * @param[in]     pedal        the pedal, 0..1
 * @param[in]     sympathetic  the sympathetic strings' level
 * @param[in]     phantom      the phantom partials' level
 * @return the channels' mean
 * @param[out]    side         the difference of the channels, halved (null: not wanted)
 */
std::vector<float> pianoNote( Piano &p, int midi, float vel, double hold, double secs, float pedal = 0.0f,
                              float sympathetic = 1.0f, float phantom = 1.0f, std::vector<float> *side = nullptr )
{
    ParamStore         ps;
    std::vector<float> v( static_cast<size_t>( piano::COUNT ) );
    ps.readModule( ModuleE::PIANO, 0, v.data() );
    v[piano::PEDAL] = pedal;
    v[piano::SYMPATHETIC] = sympathetic;
    v[piano::PHANTOM] = phantom;
    p.update( v.data() );
    p.reset();
    const int          total = static_cast<int>( secs * 48000.0 ), off = static_cast<int>( hold * 48000.0 );
    std::vector<float> out( static_cast<size_t>( total ) );
    float              L[Piano::MaxBlock], R[Piano::MaxBlock];
    p.noteOn( midi, vel, 0.0 );
    for ( int i = 0; i < total; i += Piano::MaxBlock )
    {
        if ( i <= off && off < i + Piano::MaxBlock ) p.noteOff( midi );
        const int n = std::min( Piano::MaxBlock, total - i );
        p.process( L, R, n );
        for ( int k = 0; k < n; ++k ) out[static_cast<size_t>( i + k )] = 0.5f * ( L[k] + R[k] );
        if ( side != nullptr )
            for ( int k = 0; k < n; ++k ) side->push_back( 0.5f * ( L[k] - R[k] ) );
    }
    return out;
}

/**
 * @brief The level (dB) of @p x between @p a and @p b seconds.
 * @param[in] x  the samples
 * @param[in] a  the first second
 * @param[in] b  the last second
 * @return the level in dB
 */
double levelDb( const std::vector<float> &x, double a, double b )
{
    const size_t i = static_cast<size_t>( a * 48000.0 ), j = std::min( x.size(), static_cast<size_t>( b * 48000.0 ) );
    double       s = 0.0;
    for ( size_t k = i; k < j; ++k ) s += static_cast<double>( x[k] ) * x[k];
    return 10.0 * std::log10( s / std::max<size_t>( 1, j - i ) + 1e-30 );
}

/**
 * @brief The frequency of the strongest peak of @p x (from @p start, 2^15 samples, Hann) within @p f +- 2 %.
 * @param[in] x      the samples
 * @param[in] start  the first second
 * @param[in] f      the frequency expected
 * @return the peak's frequency in Hz
 */
double peakHz( const std::vector<float> &x, double start, double f )
{
    const size_t                      n = 32768, s0 = static_cast<size_t>( start * 48000.0 );
    std::vector<std::complex<double>> a( n );
    for ( size_t i = 0; i < n; ++i )
        a[i] = ( s0 + i < x.size() ? x[s0 + i] : 0.0f ) *
               ( 0.5 - 0.5 * std::cos( 2.0 * 3.14159265358979 * i / ( n - 1 ) ) );
    for ( size_t i = 1, j = 0; i < n; ++i )
    {
        size_t bit = n >> 1;
        for ( ; j & bit; bit >>= 1 ) j ^= bit;
        j ^= bit;
        if ( i < j ) std::swap( a[i], a[j] );
    }
    for ( size_t len = 2; len <= n; len <<= 1 )
    {
        const std::complex<double> wl = std::polar( 1.0, -2.0 * 3.14159265358979 / static_cast<double>( len ) );
        for ( size_t i = 0; i < n; i += len )
        {
            std::complex<double> w( 1.0 );
            for ( size_t j = 0; j < len / 2; ++j )
            {
                const auto u = a[i + j], v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wl;
            }
        }
    }
    const double bin = 48000.0 / n;
    size_t       lo = static_cast<size_t>( f * 0.98 / bin ), hi = static_cast<size_t>( f * 1.02 / bin ), at = lo;
    for ( size_t i = lo; i <= hi; ++i )
        if ( std::abs( a[i] ) > std::abs( a[at] ) ) at = i;
    const double l = std::log( std::abs( a[at - 1] ) + 1e-30 ), c = std::log( std::abs( a[at] ) + 1e-30 ),
                 r = std::log( std::abs( a[at + 1] ) + 1e-30 );
    return ( static_cast<double>( at ) + 0.5 * ( l - r ) / ( l - 2.0 * c + r ) ) * bin;
}

/**
 * The physical piano (Piano.h, PianoDesign.h, PLAN 5.8). The soundboard's Rayleigh-Ritz solver against the closed form
 * of a simply supported orthotropic plate; the design's numbers (the board's first mode, the inharmonicity, the courses);
 * then single notes: the partials where the stiff string puts them, the two-stage decay, the brightness rising with the
 * velocity, the pitch falling after a fortissimo (the tension), the damper, the pedal, the strings ringing along.
 */
void testPiano()
{
    section( "the physical piano" );
    const DenormalGuard guard;
    {
        const double              a = 1.2, b = 0.9, dx = 900.0, dy = 300.0, d12 = 100.0, d66 = 50.0, m = 4.0;
        const std::vector<double> rr = pianoPlateTest( a, b, dx, dy, d12, d66, m, 8 );
        std::vector<double>       exact;
        for ( int i = 1; i <= 6; ++i )
            for ( int j = 1; j <= 6; ++j )
            {
                const double kx = i * 3.14159265358979 / a, ky = j * 3.14159265358979 / b;
                exact.push_back( std::sqrt( ( dx * std::pow( kx, 4 ) + 2.0 * ( d12 + 2.0 * d66 ) * kx * kx * ky * ky +
                                              dy * std::pow( ky, 4 ) ) /
                                            m ) /
                                 ( 2.0 * 3.14159265358979 ) );
            }
        std::sort( exact.begin(), exact.end() );
        double worst = 0.0;
        for ( size_t k = 0; k < rr.size(); ++k ) worst = std::max( worst, std::fabs( rr[k] / exact[k] - 1.0 ) );
        check( rr.size() == 8 && worst < 0.005, "the plate solver finds a plate's modes",
               fmt( "worst of eight %.3f %%, first %.1f Hz", 100.0 * worst, rr.empty() ? 0.0 : rr[0] ) );
    }
    auto piano = std::make_unique<Piano>();
    piano->prepare( 48000.0 );
    piano->setSpec( voicedSpec( 0 ) );   // the grand as it plays (24.12.2026; before, the design without its voicing)
    const PianoDesign &d = *piano->design();
    const PianoKey    &c4 = d.m_keys[static_cast<size_t>( 60 - PianoLowKey )];
    check( d.m_board.m_freq[0] > 35.0 && d.m_board.m_freq[0] < 65.0 && d.m_board.m_freq.size() > 20,
           "the board: a first mode near 45 Hz, tens of modes to 1.2 kHz",
           fmt( "%.1f Hz, %zu modes", d.m_board.m_freq[0], d.m_board.m_freq.size() ) );
    check( c4.m_B > 2e-4 && c4.m_B < 8e-4 && c4.m_strings == 3 && d.m_keys[0].m_strings == 1 &&
               d.m_keys[static_cast<size_t>( 36 - PianoLowKey )].m_strings == 2,
           "C4's inharmonicity, a course of three; one string in the lowest bass, two in the wound",
           fmt( "B %.2e", c4.m_B ) );
    // The partials of C2: the stiff string's, not the harmonics.
    {
        const std::vector<float> x = pianoNote( *piano, 36, 0.7f, 3.0, 1.5 );
        const PianoKey          &k = d.m_keys[static_cast<size_t>( 36 - PianoLowKey )];
        double                   worst = 0.0;
        for ( int p = 4; p <= 12; ++p )
        {
            const double model = p * k.m_f0 * std::sqrt( 1.0 + k.m_B * p * p );
            worst = std::max( worst, std::fabs( 1200.0 * std::log2( peakHz( x, 0.2, model ) / model ) ) );
        }
        const double f12 = peakHz( x, 0.2, 12.0 * k.m_f0 * std::sqrt( 1.0 + k.m_B * 144.0 ) ),
                     f1 = peakHz( x, 0.2, k.m_f0 * std::sqrt( 1.0 + k.m_B ) );
        const double stretch = 1200.0 * std::log2( f12 / ( 12.0 * f1 ) );
        check( worst < 5.0 && stretch > 5.0,
               "C2's partials 4 .. 12 where the stiff string puts them, the twelfth sharp of the harmonic",
               fmt( "within %.1f cents; the twelfth %+.1f cents", worst, stretch ) );
    }
    // The two-stage decay of C4 (the symmetric mode takes the bridge's losses, the others ring on).
    {
        const std::vector<float> x = pianoNote( *piano, 60, 0.7f, 12.0, 9.0 );
        const double             early = ( levelDb( x, 1.15, 1.25 ) - levelDb( x, 0.15, 0.25 ) ) / 1.0,
                                 late = ( levelDb( x, 7.95, 8.05 ) - levelDb( x, 3.95, 4.05 ) ) / 4.0;
        check( early < 2.0 * late && late < -1.0, "C4 decays in two stages",
               fmt( "%.1f dB/s early, %.1f dB/s late", early, late ) );
    }
    // The fundamentals of the middle, key by key (24.12.2026): they fall alike, and none swells after its onset. With the
    // board's coupling alone a key that met no mode fell by 3 dB a second and its neighbour on one by 50.
    {
        double least = 1e9, most = -1e9, swell = -1e9;
        for ( int key = 48; key <= 72; key += 3 )
        {
            const std::vector<float> x = pianoNote( *piano, key, 0.75f, 2.0, 1.4 );
            const double             f = d.m_keys[static_cast<size_t>( key - PianoLowKey )].m_f0;
            // The fundamental alone: the magnitude of its projection over 50 ms.
            auto level = [&]( double t )
            {
                double       re = 0.0, im = 0.0;
                const size_t from = static_cast<size_t>( t * 48000.0 ), n = 2400;
                for ( size_t i = 0; i < n; ++i )
                {
                    const double w = 0.5 - 0.5 * std::cos( 2.0 * 3.14159265358979 * i / n ),
                                 ph = 2.0 * 3.14159265358979 * f * i / 48000.0;
                    re += w * x[from + i] * std::cos( ph );
                    im += w * x[from + i] * std::sin( ph );
                }
                return 10.0 * std::log10( re * re + im * im + 1e-30 );
            };
            const double start = level( 0.06 ), rate = ( start - level( 1.06 ) ) / 1.0;
            least = std::min( least, rate );
            most = std::max( most, rate );
            for ( double t = 0.11; t < 0.6; t += 0.05 ) swell = std::max( swell, level( t ) - start );
        }
        check( least > 3.0 && most < 30.0 && swell < 1.5, "the middle's fundamentals fall alike and none swells",
               fmt( "%.1f to %.1f dB in the first second, %+.1f dB over the onset at most", least, most, swell ) );
    }
    // Every key beside its neighbour (24.12.2026, PianoSpec::m_key): a Steinway's stand 1 dB from the line through them
    // and 3.6 dB apart at the most; ours stood 3.4 and 6.8.
    for ( int ins = 0; ins < PianoInstruments; ++ins )
    {
        auto one = std::make_unique<Piano>();
        one->prepare( 48000.0 );
        one->setSpec( voicedSpec( ins ) );
        std::vector<double>
            at;   // the power of both channels: their sum has holes of its own, a Steinway's up to 14 dB
        for ( int key = 33; key <= 96; ++key )
        {
            std::vector<float>       side;
            const std::vector<float> mid = pianoNote( *one, key, 0.75f, 0.7, 0.6, 0.0f, 1.0f, 1.0f, &side );
            at.push_back( 10.0 * std::log10( std::pow( 10.0, 0.1 * levelDb( mid, 0.0, 0.5 ) ) +
                                             std::pow( 10.0, 0.1 * levelDb( side, 0.0, 0.5 ) ) ) );
        }
        double step = 0.0, sum = 0.0;
        size_t where = 1;
        for ( size_t i = 1; i < at.size(); ++i )
            if ( std::fabs( at[i] - at[i - 1] ) > step ) step = std::fabs( at[i] - at[i - 1] ), where = i;
        for ( size_t i = 2; i + 2 < at.size(); ++i )
        {
            const double off = at[i] - ( at[i - 2] + at[i - 1] + at[i] + at[i + 1] + at[i + 2] ) / 5.0;
            sum += off * off;
        }
        const double rms = std::sqrt( sum / static_cast<double>( at.size() - 4 ) );
        check( step < 4.0 && rms < 1.3,
               fmt( "%s: every key as loud as its neighbours", PianoInstrumentNames[ins] ).c_str(),
               fmt( "%.1f dB from the line, %.1f dB between two keys at the most (%d: %.1f, %d: %.1f)", rms, step,
                    static_cast<int>( where ) + 32, at[where - 1], static_cast<int>( where ) + 33, at[where] ) );
    }
    // ... and yet no two keys ring out alike (24.12.2026, PianoSpec::m_scatter): from C4 on three Pianoteq grands' stand 1
    // to 4 dB from their neighbours' fall over a second and a half, ours stood 0.7.
    {
        std::vector<double> fall;
        for ( int key = 60; key <= 86; ++key )
        {
            std::vector<float>       side;
            const std::vector<float> mid = pianoNote( *piano, key, 0.75f, 2.0, 1.75, 0.0f, 1.0f, 1.0f, &side );
            const auto               power = [&]( double a, double b )
            {
                return 10.0 * std::log10( std::pow( 10.0, 0.1 * levelDb( mid, a, b ) ) +
                                          std::pow( 10.0, 0.1 * levelDb( side, a, b ) ) );
            };
            fall.push_back( power( 0.05, 0.25 ) - power( 1.5, 1.7 ) );
        }
        double sum = 0.0;
        for ( size_t i = 2; i + 2 < fall.size(); ++i )
        {
            const double off = fall[i] - ( fall[i - 2] + fall[i - 1] + fall[i] + fall[i + 1] + fall[i + 2] ) / 5.0;
            sum += off * off;
        }
        const double rms = std::sqrt( sum / static_cast<double>( fall.size() - 4 ) );
        check( rms > 1.2 && rms < 5.0, "every key rings out in its own time",
               fmt( "%.1f dB from its neighbours' after a second and a half", rms ) );
    }
    // The top speaks to a soft touch (24.12.2026, Piano::strike): the felt softened with the blow until the hammer lay on the
    // short strings for periods, and C8 at a third of the velocity stood 49 dB under a firm blow. Pianoteq's grands: 14.
    {
        double least = 1e9, most = -1e9;
        for ( const int key : { 80, 86, 91, 96, 100, 104, 108 } )
        {
            double at[2] = {};
            for ( int i = 0; i < 2; ++i )
            {
                std::vector<float>       side;
                const std::vector<float> mid =
                    pianoNote( *piano, key, i == 0 ? 0.27f : 0.75f, 0.5, 0.4, 0.0f, 1.0f, 1.0f, &side );
                at[i] = 10.0 * std::log10( std::pow( 10.0, 0.1 * levelDb( mid, 0.02, 0.35 ) ) +
                                           std::pow( 10.0, 0.1 * levelDb( side, 0.02, 0.35 ) ) );
            }
            least = std::min( least, at[1] - at[0] );
            most = std::max( most, at[1] - at[0] );
        }
        check( least > 9.0 && most < 19.0, "the treble speaks to a soft blow up to the last key",
               fmt( "piano %.1f to %.1f dB under a firm blow", least, most ) );
    }
    // The pedal in the treble (24.12.2026, PianoSpec::m_symHigh): the free strings heard the board's modes alone, nothing
    // over 1.2 kHz; what they add stood 40 to 50 dB under the note, with four of Pianoteq's grands 23 to 28.
    {
        double sum = 0.0, most = -1e9;
        for ( const int key : { 84, 86, 88, 90, 92 } )
        {
            std::vector<float>       sideWith, sideWithout;
            const std::vector<float> with = pianoNote( *piano, key, 0.75f, 1.2, 1.1, 1.0f, 1.0f, 1.0f, &sideWith ),
                                     without =
                                         pianoNote( *piano, key, 0.75f, 1.2, 1.1, 1.0f, 0.0f, 1.0f, &sideWithout );
            double                   part = 0.0, note = 0.0;
            for ( size_t i = 0; i < with.size(); ++i )
            {
                const double a = static_cast<double>( with[i] ) - without[i],
                             b = static_cast<double>( sideWith[i] ) - sideWithout[i];
                if ( i >= 24000 && i < 48000 ) part += a * a + b * b;
                if ( i < 24000 )
                    note += static_cast<double>( without[i] ) * without[i] +
                            static_cast<double>( sideWithout[i] ) * sideWithout[i];
            }
            const double db = 10.0 * std::log10( part / note + 1e-30 );
            sum += db / 5.0;
            most = std::max( most, db );
        }
        check( sum > -32.0 && sum < -18.0 && most < -14.0, "the pedal lets the treble bloom too",
               fmt( "the free strings add %.1f dB to the note, %.1f at the most", sum, most ) );
    }
    // The treble's colour follows the blow (24.12.2026, PianoSpec::m_colour): the second partial against the first, both
    // channels' power, over four keys (one key's partial may cancel itself in one place).
    {
        double under[2] = {};
        for ( const int key : { 79, 84, 88, 91 } )
            for ( int i = 0; i < 2; ++i )
            {
                std::vector<float>       side;
                const std::vector<float> mid =
                    pianoNote( *piano, key, i == 0 ? 0.25f : 0.95f, 0.5, 0.4, 0.0f, 1.0f, 1.0f, &side );
                double at[2] = {};
                for ( int n = 1; n <= 2; ++n )
                    for ( const std::vector<float> *x : { &mid, static_cast<const std::vector<float> *>( &side ) } )
                    {
                        const double f =
                            peakHz( *x, 0.02, n * d.m_keys[static_cast<size_t>( key - PianoLowKey )].m_f0 );
                        double re = 0.0, im = 0.0;
                        for ( size_t q = 0; q < 14400; ++q )
                        {
                            const double w = 0.5 - 0.5 * std::cos( 2.0 * 3.14159265358979 * q / 14400.0 ),
                                         ph = 2.0 * 3.14159265358979 * f * q / 48000.0;
                            re += w * ( *x )[960 + q] * std::cos( ph );
                            im += w * ( *x )[960 + q] * std::sin( ph );
                        }
                        at[n - 1] += re * re + im * im;
                    }
                under[i] += 2.5 * std::log10( ( at[0] + 1e-30 ) / ( at[1] + 1e-30 ) );
            }
        check( under[0] - under[1] > 6.0, "the treble is brighter for a hard blow than for a soft one",
               fmt( "the second partial %.1f dB under the first, hard %.1f", under[0], under[1] ) );
    }
    // Brightness and level over the velocity.
    {
        double lastCentroid = 0.0, lo = 0.0, hi = 0.0;
        bool   rising = true;
        for ( float vel : { 0.2f, 0.5f, 0.8f, 1.0f } )
        {
            const std::vector<float> x = pianoNote( *piano, 60, vel, 2.0, 0.5 );
            // Brightness by its simplest measure: the zero crossings per second of the first half second.
            int zc = 0;
            for ( size_t i = 1; i < x.size(); ++i ) zc += ( x[i - 1] < 0.0f ) != ( x[i] < 0.0f );
            const double centroid = zc / 2.0 / 0.5;
            if ( centroid <= lastCentroid ) rising = false;
            lastCentroid = centroid;
            const double l = levelDb( x, 0.0, 0.5 );
            if ( vel == 0.2f ) lo = l;
            if ( vel == 1.0f ) hi = l;
        }
        check( rising && hi - lo > 15.0, "harder is brighter and louder",
               fmt( "%.1f dB from velocity 0.2 to 1", hi - lo ) );
    }
    // The tension: a fortissimo A1 starts sharp and settles.
    {
        const PianoKey &k = d.m_keys[static_cast<size_t>( 33 - PianoLowKey )];
        const double    f2 = 2.0 * k.m_f0 * std::sqrt( 1.0 + 4.0 * k.m_B );
        // Against a soft blow's: what the course's own coupling moves is the same for both.
        double glide = 0.0;
        for ( float vel : { 1.0f, 0.2f } )
        {
            const std::vector<float> x = pianoNote( *piano, 33, vel, 6.0, 4.0 );
            glide += ( vel == 1.0f ? 1.0 : -1.0 ) * 1200.0 * std::log2( peakHz( x, 0.0, f2 ) / peakHz( x, 3.0, f2 ) );
        }
        check( glide > 0.2 && glide < 10.0, "a fortissimo's pitch falls as it decays (Kirchhoff-Carrier)",
               fmt( "%.2f cents", glide ) );
    }
    // The phantom partials: the longitudinal modes on the square of the bridge force, so they grow with the square.
    {
        double share[2];
        int    idx = 0;
        for ( float vel : { 0.35f, 1.0f } )
        {
            const std::vector<float> on = pianoNote( *piano, 36, vel, 2.0, 0.8, 0.0f, 1.0f, 1.0f ),
                                     off = pianoNote( *piano, 36, vel, 2.0, 0.8, 0.0f, 1.0f, 0.0f );
            double                   diff = 0.0, all = 0.0;
            for ( size_t i = 0; i < on.size(); ++i )
            {
                diff += ( static_cast<double>( on[i] ) - off[i] ) * ( static_cast<double>( on[i] ) - off[i] );
                all += static_cast<double>( off[i] ) * off[i];
            }
            share[idx++] = 10.0 * std::log10( diff / all + 1e-30 );
        }
        check( share[1] > -45.0 && share[1] < -10.0 && share[1] - share[0] > 6.0,
               "C2's phantom partials, stronger the harder the key",
               fmt( "%.1f dB of the note at velocity 0.35, %.1f dB at 1", share[0], share[1] ) );
    }
    // The damper, the pedal.
    {
        const std::vector<float> damped = pianoNote( *piano, 60, 0.7f, 1.0, 2.0 ),
                                 pedal = pianoNote( *piano, 60, 0.7f, 1.0, 2.0, 1.0f );
        const double             dropDamped = levelDb( damped, 0.95, 1.0 ) - levelDb( damped, 1.45, 1.5 ),
                                 dropPedal = levelDb( pedal, 0.95, 1.0 ) - levelDb( pedal, 1.45, 1.5 );
        check( dropDamped > 30.0 && dropPedal < 12.0, "a released key is damped, with the pedal down it rings on",
               fmt( "%.0f dB down in half a second, with the pedal %.0f dB", dropDamped, dropPedal ) );
    }
    // The strings ring along with the pedal down, and nothing swings up.
    {
        const std::vector<float> with = pianoNote( *piano, 43, 0.8f, 0.3, 3.0, 1.0f, 1.0f ),
                                 without = pianoNote( *piano, 43, 0.8f, 0.3, 3.0, 1.0f, 0.0f );
        double                   diff = 0.0, all = 0.0, peakWith = 0.0, peakWithout = 0.0;
        for ( size_t i = static_cast<size_t>( 1.0 * 48000.0 ); i < with.size(); ++i )
        {
            diff += ( static_cast<double>( with[i] ) - without[i] ) * ( static_cast<double>( with[i] ) - without[i] );
            all += static_cast<double>( without[i] ) * without[i];
        }
        for ( size_t i = 0; i < with.size(); ++i )
        {
            peakWith = std::max( peakWith, static_cast<double>( std::fabs( with[i] ) ) );
            peakWithout = std::max( peakWithout, static_cast<double>( std::fabs( without[i] ) ) );
        }
        // (Two of Pianoteq's grands: 5 and 6 dB under the note at one to three seconds, 24.12.2026.)
        const double db = 10.0 * std::log10( diff / all + 1e-30 );
        check( db > -24.0 && db < -3.0 && peakWith < peakWithout * 1.06 && std::isfinite( peakWith ),
               "with the pedal down the other strings ring along, under the note",
               fmt( "%.1f dB of the note, peak %+.2f dB", db, 20.0 * std::log10( peakWith / peakWithout ) ) );
    }
}

/**
 * The electric piano (26.12.2026): Deep plays one in about half its tracks, Uplifting, Acid and Dream House never; its notes
 * are the chord's, it is accompaniment, its sound comes from the electric groups and the piano's stays acoustic; it sounds,
 * ends, and is the same at any block size.
 */
void testElectricPiano()
{
    section( "the electric piano" );
    auto  p = std::make_unique<ParamStore>();
    int   with[5] = {}, notes = 0, foreign = 0, melody = 0, wrongSound = 0, over = 0;
    Score one;
    for ( int style = 0; style < 5; ++style )
    {
        p->set( p->id( ModuleE::COMPOSE, 0, compose::STYLE ), static_cast<float>( style ) );
        for ( uint64_t seed = 1; seed <= 24; ++seed )
        {
            const Score sc = composeTrack( *p, seed );
            int         mine = 0;
            bool        electric = false;
            for ( const SoundPick &k : sc.m_sounds )
                if ( k.m_module == static_cast<int>( ModuleE::PIANO ) )
                    electric = factoryPresets( ModuleE::PIANO )[static_cast<size_t>( k.m_preset )].m_roles == 2u;
            for ( const NoteEvent &n : sc.m_notes )
            {
                if ( n.m_part != PartE::PIANO ) continue;
                if ( style == 2 )
                {
                    wrongSound += electric;
                    break;
                }
                ++mine;
                melody += n.m_voice == 0;
                // The pad holds the chord it plays over (where the pad plays).
                bool pad = false, fits = false;
                for ( const NoteEvent &q : sc.m_notes )
                {
                    if ( q.m_beat > n.m_beat + 1e-6 ) break;
                    if ( q.m_part != PartE::PAD || q.m_beat + q.m_length < n.m_beat + 0.1 ) continue;
                    pad = true;
                    fits = fits || ( n.m_pitch - q.m_pitch ) % 12 == 0;
                }
                over += pad;
                foreign += pad && !fits;
            }
            if ( style == 2 || mine == 0 ) continue;
            wrongSound += !electric;
            notes += mine;
            ++with[style];
            if ( style == 4 && one.m_notes.empty() ) one = sc;
        }
    }
    check( with[4] >= 6 && with[4] <= 18 && with[1] >= 1 && with[1] <= 10 && with[0] + with[2] + with[3] == 0,
           "Deep plays it in about half its tracks, Progressive now and then",
           fmt( "of 24 each: Deep %d, Progressive %d, the others %d", with[4], with[1], with[0] + with[2] + with[3] ) );
    check( over > 300 && foreign == 0 && melody == 0, "only the chords' own tones, marked as accompaniment",
           fmt( "%d notes, %d over the pad's chord, %d foreign, %d as a melody", notes, over, foreign, melody ) );
    check( wrongSound == 0, "a Rhodes or a Wurlitzer where it accompanies, a piano where it has the melody",
           fmt( "%d wrong", wrongSound ) );
    if ( one.m_notes.empty() ) return;
    // Alone: everything but the piano's notes taken out.
    std::vector<NoteEvent> keys;
    for ( const NoteEvent &n : one.m_notes )
        if ( n.m_part == PartE::PIANO ) keys.push_back( n );
    const double from = std::floor( keys.front().m_beat / 4.0 ) * 4.0;
    one.m_notes.clear();
    for ( const NoteEvent &n : keys )
        if ( n.m_beat < from + 8.0 ) one.m_notes.push_back( n );
    auto render = [&]( int block, double seconds )
    {
        auto e = std::make_unique<Engine>();
        e->params().copyValuesFrom( *p );
        e->prepare( 48000.0, block );
        e->load( one );
        e->seek( from );
        std::vector<float> out, L( static_cast<size_t>( block ) ), R( static_cast<size_t>( block ) );
        const int          n = static_cast<int>( seconds * 48000.0 );
        for ( int done = 0; done < n; done += block )
        {
            const int m = std::min( block, n - done );
            e->process( L.data(), R.data(), m );
            out.insert( out.end(), L.begin(), L.begin() + m );
        }
        return out;
    };
    const std::vector<float> a = render( 512, 6.0 ), b = render( 37, 6.0 );
    size_t                   diff = 0;
    float                    peak = 0.0f;
    for ( size_t i = 0; i < a.size(); ++i )
    {
        diff += std::memcmp( &a[i], &b[i], sizeof( float ) ) != 0;
        peak = std::max( peak, std::fabs( a[i] ) );
    }
    check( peak > 0.005f && diff == 0, "it sounds, the same at any block size",
           fmt( "peak %.3f, %zu samples differ", peak, diff ) );
}

/** The piano in the engine: a Dream House track at block sizes 1, 37 and 512, bit for bit, where the piano plays. */
void testPianoBlocks()
{
    section( "the piano at any block size" );
    auto p = std::make_unique<ParamStore>();
    p->parseText( "compose.style=Dream House" );
    const Score sc = composeTrack( *p, 11 );
    double      from = 0.0;
    int         notes = 0;
    for ( const NoteEvent &n : sc.m_notes )
        if ( n.m_part == PartE::PIANO )
        {
            if ( notes == 0 ) from = std::floor( n.m_beat / 4.0 ) * 4.0;
            ++notes;
        }
    check( notes > 50, "Dream House writes its motif for the piano", fmt( "%d notes", notes ) );
    auto render = [&]( int block )
    {
        auto e = std::make_unique<Engine>();
        e->params().copyValuesFrom( *p );
        e->prepare( 48000.0, block );
        e->load( sc );
        e->seek( from );
        std::vector<float> out, L( static_cast<size_t>( block ) ), R( static_cast<size_t>( block ) );
        const int          n = static_cast<int>( 6.0 * 48000.0 );
        for ( int done = 0; done < n; done += block )
        {
            const int m = std::min( block, n - done );
            e->process( L.data(), R.data(), m );
            for ( int i = 0; i < m; ++i ) out.push_back( L[static_cast<size_t>( i )] );
        }
        return out;
    };
    const std::vector<float> a = render( 512 ), b = render( 37 ), c = render( 1 );
    size_t                   diffB = 0, diffC = 0;
    double                   peak = 0.0;
    for ( size_t i = 0; i < a.size(); ++i )
    {
        diffB += std::memcmp( &a[i], &b[i], sizeof( float ) ) != 0;
        diffC += std::memcmp( &a[i], &c[i], sizeof( float ) ) != 0;
        peak = std::max( peak, static_cast<double>( std::fabs( a[i] ) ) );
    }
    size_t firstB = a.size();
    for ( size_t i = 0; i < a.size(); ++i )
        if ( std::memcmp( &a[i], &b[i], sizeof( float ) ) != 0 )
        {
            firstB = i;
            break;
        }
    check( diffB == 0 && diffC == 0 && peak > 0.01, "37 and 1 equal 512, bit for bit",
           fmt( "%zu and %zu samples differ, the first at %zu (%.4f s after bar %.0f)", diffB, diffC, firstB,
                firstB / 48000.0, from / 4.0 ) );
}

/**
 * @brief One note of an orchestral instrument (held @p hold s) over @p secs s, the channels' mean.
 * @param[in,out] ins    the instrument
 * @param[in]     pitch  the MIDI note
 * @param[in]     vel    the velocity, 0..1
 * @param[in]     hold   the seconds held
 * @param[in]     secs   the seconds rendered
 * @return the channels' mean
 */
template <class InstrT>
std::vector<float> orchNote( InstrT &ins, int pitch, float vel, double hold, double secs )
{
    const int          total = static_cast<int>( secs * 48000.0 ), off = static_cast<int>( hold * 48000.0 );
    std::vector<float> out( static_cast<size_t>( total ) );
    float              L[32], R[32];
    ins.noteOn( pitch, vel, false, 0.0 );
    for ( int i = 0; i < total; i += 32 )
    {
        if ( i <= off && off < i + 32 ) ins.noteOff( pitch );
        const int n = std::min( 32, total - i );
        ins.process( L, R, n );
        for ( int k = 0; k < n; ++k ) out[static_cast<size_t>( i + k )] = 0.5f * ( L[k] + R[k] );
    }
    return out;
}

/**
 * @brief The spectral centroid (Hz) of @p x over 2^14 samples from @p a seconds (Hann).
 * @param[in] x  the samples
 * @param[in] a  the first second
 * @return the centroid in Hz
 */
double centroidHz( const std::vector<float> &x, double a )
{
    const size_t                      n = 16384, s0 = static_cast<size_t>( a * 48000.0 );
    std::vector<std::complex<double>> f( n );
    for ( size_t i = 0; i < n; ++i )
        f[i] = ( s0 + i < x.size() ? x[s0 + i] : 0.0f ) *
               ( 0.5 - 0.5 * std::cos( 2.0 * 3.14159265358979 * i / ( n - 1 ) ) );
    for ( size_t i = 1, j = 0; i < n; ++i )
    {
        size_t bit = n >> 1;
        for ( ; j & bit; bit >>= 1 ) j ^= bit;
        j ^= bit;
        if ( i < j ) std::swap( f[i], f[j] );
    }
    for ( size_t len = 2; len <= n; len <<= 1 )
    {
        const std::complex<double> wl = std::polar( 1.0, -2.0 * 3.14159265358979 / static_cast<double>( len ) );
        for ( size_t i = 0; i < n; i += len )
        {
            std::complex<double> w( 1.0 );
            for ( size_t j = 0; j < len / 2; ++j )
            {
                const auto u = f[i + j], v = f[i + j + len / 2] * w;
                f[i + j] = u + v;
                f[i + j + len / 2] = u - v;
                w *= wl;
            }
        }
    }
    double num = 0.0, den = 0.0;
    for ( size_t k = 1; k < n / 2; ++k )
    {
        const double pw = std::norm( f[k] );
        num += pw * k * 48000.0 / n;
        den += pw;
    }
    return num / ( den + 1e-30 );
}

/**
 * The orchestra (PLAN 5.9): every instrument sounds its note -- the bowed strings of every family, the choir, the brass
 * (the lips and the bore agreeing on it), the timpani's principal mode with its air-loaded neighbours -- the LF source
 * closes its flow over the period, the brass is brighter the harder it is blown.
 */
void testOrchestra()
{
    section( "the orchestra" );
    const DenormalGuard guard;
    ParamStore          ps;
    std::vector<float>  v( 64 );
    {
        // The Quest's share (Deck::setQuest) is a limit on the knobs: the knob's players come through update() and
        // stop at it. (Until 29.09.2026 the knob overwrote the Quest's three at the next cell.)
        auto s = std::make_unique<StringSection>();
        auto c = std::make_unique<Choir>();
        auto b = std::make_unique<Brass>();
        s->prepare( 48000.0, 7 );
        c->prepare( 48000.0, 7 );
        b->prepare( 48000.0, 7 );
        s->setPlayerLimit( 3 );
        c->setSingerLimit( 3 );
        b->setPlayerLimit( 2 );
        ps.readModule( ModuleE::STRINGS, 0, v.data() );
        v[strings::PLAYERS] = 6.0f;
        s->update( v.data() );
        ps.readModule( ModuleE::CHOIR, 0, v.data() );
        v[choir::SINGERS] = 6.0f;
        c->update( v.data() );
        ps.readModule( ModuleE::BRASS, 0, v.data() );
        v[brass::PLAYERS] = 4.0f;
        b->update( v.data() );
        s->noteOn( 60, 0.7f, false, 0.0 );
        c->noteOn( 60, 0.7f, false, 0.0 );
        b->noteOn( 60, 0.7f, false, 0.0 );
        check( s->activeLanes() == 3 && c->activeSingers() == 3 && b->activePlayers() == 2,
               "the Quest's limit holds against the knobs (players, singers)",
               fmt( "strings %d, choir %d, brass %d", s->activeLanes(), c->activeSingers(), b->activePlayers() ) );
    }
    {
        auto s = std::make_unique<StringSection>();
        s->prepare( 48000.0, 7 );
        ps.readModule( ModuleE::STRINGS, 0, v.data() );
        v[strings::PLAYERS] = 1.0f;
        v[strings::VIBRATO] = 0.0f;
        s->update( v.data() );
        double worst = 0.0;
        bool   sounds = true;
        for ( int pitch : { 36, 50, 57, 69, 81 } )
        {
            s->reset();
            const std::vector<float> x = orchNote( *s, pitch, 0.7f, 2.0, 1.6 );
            const double             f = midiToHz( pitch );
            worst = std::max( worst, std::fabs( 1200.0 * std::log2( peakHz( x, 0.8, f ) / f ) ) );
            sounds = sounds && levelDb( x, 0.8, 1.5 ) > -60.0 && std::isfinite( levelDb( x, 0.8, 1.5 ) );
        }
        // The player's own intonation (2.5 cents standard deviation) and the bow's pull come on top of the note.
        check( worst < 16.0 && sounds, "a bowed string of every family plays its note",
               fmt( "within %.1f cents", worst ) );
    }
    {
        auto c = std::make_unique<Choir>();
        c->prepare( 48000.0, 3 );
        ps.readModule( ModuleE::CHOIR, 0, v.data() );
        v[choir::VIBRATO] = 0.0f;
        c->update( v.data() );
        double area = 0.0;
        for ( double rd : { 0.4, 1.0, 1.7, 2.6 } )
        {
            std::vector<float> per( 2000 );
            c->lfPeriod( rd, 2000, per.data() );
            double sum = 0.0;
            for ( float y : per ) sum += y;
            area = std::max( area, std::fabs( sum / 2000.0 ) );
        }
        check( area < 1e-4, "the LF source's flow returns to zero over a period at every Rd",
               fmt( "worst mean %.1e", area ) );
        double worst = 0.0;
        for ( int pitch : { 45, 57, 64, 72 } )
        {
            c->reset();
            const std::vector<float> x = orchNote( *c, pitch, 0.7f, 2.0, 1.6 );
            const double             f = midiToHz( pitch );
            worst = std::max( worst, std::fabs( 1200.0 * std::log2( peakHz( x, 0.8, f ) / f ) ) );
        }
        check( worst < 12.0, "the choir sings its notes (bass to soprano)", fmt( "within %.1f cents", worst ) );
    }
    {
        auto b = std::make_unique<Brass>();
        b->prepare( 48000.0, 5 );
        ps.readModule( ModuleE::BRASS, 0, v.data() );
        v[brass::PLAYERS] = 1.0f;
        v[brass::VIBRATO] = 0.0f;
        b->update( v.data() );
        double worst = 0.0;
        bool   brighter = true;
        for ( int pitch : { 41, 48, 55, 62, 69 } )
        {
            double zc[2];
            int    k = 0;
            for ( float vel : { 0.3f, 0.95f } )
            {
                b->reset();
                const std::vector<float> x = orchNote( *b, pitch, vel, 2.0, 1.4 );
                const double             f = midiToHz( pitch );
                if ( vel > 0.5f ) worst = std::max( worst, std::fabs( 1200.0 * std::log2( peakHz( x, 0.7, f ) / f ) ) );
                zc[k++] = centroidHz( x, 0.7 );
            }
            brighter = brighter && zc[1] >= zc[0];
        }
        check( worst < 15.0, "the lips and the bore agree on the note (the player's ear)",
               fmt( "within %.1f cents", worst ) );
        check( brighter, "blown harder, the brass is brighter" );
    }
    {
        auto t = std::make_unique<Timpani>();
        t->prepare( 48000.0, 9 );
        ps.readModule( ModuleE::TIMPANI, 0, v.data() );
        t->update( v.data() );
        const std::vector<float> x = orchNote( *t, 45, 0.8f, 0.1, 2.5 );
        const double             f = midiToHz( 45 ), p11 = peakHz( x, 0.3, f ), p21 = peakHz( x, 0.3, 1.5 * f );
        check( std::fabs( 1200.0 * std::log2( p11 / f ) ) < 3.0 && std::fabs( p21 / p11 - 1.5 ) < 0.02 &&
                   std::fabs( Timpani::ratio( 2 ) - 1.98 ) < 1e-9,
               "the timpani: the principal mode on the note, the next a fifth above",
               fmt( "(1,1) %.2f Hz, (2,1)/(1,1) %.3f", p11, p21 / p11 ) );
    }
}

/** The orchestra in the engine: an Uplifting track with it at block sizes 1, 37 and 512, bit for bit, at the peak. */
void testOrchestraBlocks()
{
    section( "the orchestra at any block size" );
    auto p = std::make_unique<ParamStore>();
    p->parseText( "compose.style=Uplifting" );
    Score  sc;
    double from = -1.0;
    for ( uint64_t seed = 1; seed < 12 && from < 0.0; ++seed )
    {
        sc = composeTrack( *p, seed );
        for ( const NoteEvent &n : sc.m_notes )
            if ( n.m_part == PartE::CHOIR )
            {
                from = std::floor( n.m_beat / 4.0 ) * 4.0;
                break;
            }
    }
    check( from >= 0.0, "a seed with the orchestra" );
    if ( from < 0.0 ) return;
    auto render = [&]( int block )
    {
        auto e = std::make_unique<Engine>();
        e->params().copyValuesFrom( *p );
        e->prepare( 48000.0, block );
        e->load( sc );
        e->seek( from );
        std::vector<float> out, L( static_cast<size_t>( block ) ), R( static_cast<size_t>( block ) );
        const int          n = static_cast<int>( 5.0 * 48000.0 );
        for ( int done = 0; done < n; done += block )
        {
            const int m = std::min( block, n - done );
            e->process( L.data(), R.data(), m );
            for ( int i = 0; i < m; ++i ) out.push_back( L[static_cast<size_t>( i )] );
        }
        return out;
    };
    const std::vector<float> a = render( 512 ), b = render( 37 ), c = render( 1 );
    size_t                   diffB = 0, diffC = 0;
    for ( size_t i = 0; i < a.size(); ++i )
    {
        diffB += std::memcmp( &a[i], &b[i], sizeof( float ) ) != 0;
        diffC += std::memcmp( &a[i], &c[i], sizeof( float ) ) != 0;
    }
    check( diffB == 0 && diffC == 0, "37 and 1 equal 512, bit for bit",
           fmt( "%zu and %zu samples differ", diffB, diffC ) );
}

/**
 * The polyphonic voice keeps the note it is given (23.12.2026, after Phosphene's harmony audit): two oscillators in
 * unison, a few cents apart, are centred on it at any mix, and an FM pair's partials are the note's own harmonics
 * whatever fm_ratio says -- at a half they lay a major third and a ninth over every tone, in a minor key.
 */
void testVoiceTuning()
{
    section( "the voice in tune" );
    const DenormalGuard guard;
    auto                p = std::make_unique<ParamStore>();
    constexpr size_t    N = 1u << 15;
    constexpr double    Sr = 48000.0;
    const int           pitch = 81;
    auto                spectrum = [&]( const std::vector<std::pair<int, float>> &set )
    {
        std::vector<float> v( static_cast<size_t>( poly::COUNT ) );
        for ( int k = 0; k < poly::COUNT; ++k ) v[static_cast<size_t>( k )] = p->get( p->id( ModuleE::POLY, 0, k ) );
        for ( const auto &[k, x] : std::vector<std::pair<int, float>>{ { poly::CUTOFF, 18000.0f },
                                                                       { poly::ENV_AMOUNT, 0.0f },
                                                                       { poly::RESONANCE, 0.0f },
                                                                       { poly::DRIFT, 0.0f },
                                                                       { poly::GLIDE, 0.0f },
                                                                       { poly::LFO_PITCH, 0.0f },
                                                                       { poly::LFO_CUTOFF, 0.0f },
                                                                       { poly::LFO_AMP, 0.0f },
                                                                       { poly::GATE, 0.0f },
                                                                       { poly::AMP_SUSTAIN, 1.0f },
                                                                       { poly::FM_DECAY, 8000.0f },
                                                                       { poly::OSC2, 0.0f } } )
            v[static_cast<size_t>( k )] = x;
        for ( const auto &[k, x] : set ) v[static_cast<size_t>( k )] = x;
        auto e = std::make_unique<Poly>();
        e->prepare( Sr );
        e->update( v.data(), 136.0 );
        // Many notes: the unison's oscillators start at random phases, and one note's shares of the power are luck.
        constexpr size_t    Skip = 4800;
        std::vector<double> sum( N / 2 + 1, 0.0 );
        for ( int n = 0; n < 48; ++n )
        {
            e->noteOn( pitch, 0.8f, 2.0, static_cast<int>( N + Skip ), 0.0 );
            std::vector<float> L( N + 4 * Skip ), Rr( N + 4 * Skip );
            for ( size_t at = 0; at < L.size(); at += 64 )
                e->process( L.data() + at, Rr.data() + at, static_cast<int>( std::min<size_t>( 64, L.size() - at ) ) );
            // (The channels' powers, not their sum: a mono sum plays the slots at the sides 3 dB softer.)
            for ( const std::vector<float> *ch : { &L, &Rr } )
            {
                const std::vector<double> pw = powerSpectrum( ch->data() + Skip, N );
                for ( size_t k = 0; k < pw.size(); ++k ) sum[k] += pw[k];
            }
        }
        return sum;
    };
    const double f0 = midiToHz( pitch );
    auto         centre = [&]( float mix, float cents )
    {
        const std::vector<double> pw = spectrum( { { poly::OSC, 1.0f },
                                                   { poly::DETUNE, 0.25f },
                                                   { poly::OSC2, 2.0f },
                                                   { poly::OSC2_INTERVAL, 3.0f },
                                                   { poly::OSC2_MIX, mix },
                                                   { poly::OSC2_DETUNE, cents } } );
        double                    sum = 0.0, moment = 0.0;
        for ( size_t k = 1; k < pw.size(); ++k )
        {
            const double c = 1200.0 * std::log2( static_cast<double>( k ) * Sr / static_cast<double>( N ) / f0 );
            if ( std::fabs( c ) > 60.0 ) continue;
            sum += pw[k];
            moment += pw[k] * c;
        }
        return sum > 0.0 ? moment / sum : 1e9;
    };
    const double half = centre( 0.5f, 20.0f ), quarter = centre( 0.25f, 20.0f ), down = centre( 0.4f, -30.0f );
    check(
        std::fabs( half ) < 2.5 && std::fabs( quarter ) < 2.5 && std::fabs( down ) < 2.5,
        "two oscillators in unison are centred on the note at any mix",
        fmt( "%+.2f and %+.2f cents at a mix of 0.5 and 0.25 with +20, %+.2f at 0.4 with -30", half, quarter, down ) );
    double worst = 0.0;
    for ( float ratio : { 0.8f, 1.5f, 2.5f, 3.5f, 4.4f } )
    {
        const std::vector<double> pw = spectrum(
            { { poly::OSC, 2.0f }, { poly::FM_RATIO, ratio }, { poly::FM_INDEX, 3.0f }, { poly::DETUNE, 0.0f } } );
        double own = 0.0, all = 0.0;
        for ( size_t k = 1; k < pw.size(); ++k )
        {
            const double h = static_cast<double>( k ) * Sr / static_cast<double>( N ) / f0;
            if ( h > 12.5 ) break;
            all += pw[k];
            if ( std::fabs( h - std::round( h ) ) < 0.06 && h > 0.5 ) own += pw[k];
        }
        worst = std::max( worst, all > 0.0 ? 1.0 - own / all : 1.0 );
    }
    check( worst < 0.01, "an FM voice sounds the note's own harmonics whatever its ratio knob says",
           fmt( "%.2f %% of the power beside them at most", 100.0 * worst ) );
}

/**
 * Wide open none of the filter models runs away (23.12.2026): a square wave of 0.8 through each at the synths' highest
 * cutoff (0.42 of twice the rate), over the resonance and with the cutoff swept down from there and back.
 */
void testFilterTop()
{
    section( "the filter models wide open" );
    constexpr double Sr2 = 96000.0;
    float            loudest = 0.0f;
    std::string      peaks;
    for ( int m = 0; m < static_cast<int>( FilterModelE::COMB ); ++m )
    {
        const auto model = static_cast<FilterModelE>( m );
        float      peak = 0.0f;
        for ( const float res : { 0.35f, 0.6f, 0.9f } )
            for ( const double semis : { 0.0, 12.0, 24.0 } )
            {
                FilterLane  lane;
                const float k = FilterVoicing::feedback( model, res );
                for ( int i = 0; i < 48000; ++i )
                {
                    const double t = i / Sr2;
                    const double fc = 0.42 * Sr2 * std::pow( 2.0, -1.5 * std::fabs( std::sin( 25.0 * t ) ) );
                    const float  x = std::fmod( 220.0 * std::pow( 2.0, semis / 12.0 ) * t, 1.0 ) < 0.5 ? 0.8f : -0.8f;
                    const float  y = lane.tick( model, x, static_cast<float>( std::tan( PiD * fc / Sr2 ) ), k, 0.0f );
                    peak = std::max( peak, std::isfinite( y ) ? std::fabs( y ) : 1e9f );
                }
            }
        loudest = std::max( loudest, peak );
        peaks += fmt( " %d:%.1f", m, static_cast<double>( peak ) );
    }
    check( loudest < 4.0f, "no filter model runs away at the highest cutoff", "peak" + peaks );
}

/**
 * The modulation of every voice (Phase 5b, Modulation.h). First each engine alone: for every target of its list two
 * slots -- a free LFO at 2 Hz and the velocity -- move the sound (the second of a held note differs from the knobs' own,
 * and stays finite); the velocity reaches the targets read only at the strike (the hammer, the mallet). Then two
 * composed tracks with every voice's matrix busy -- synced and free LFOs, the envelope, the random value, the wheel,
 * the pressure, the energy --, the orchestra's Uplifting and the piano's Dream House, rendered at block sizes 1, 37 and
 * 512: bit for bit the same.
 */
void testModulation()
{
    section( "the modulation of every voice" );
    const DenormalGuard guard;
    auto                p = std::make_unique<ParamStore>();
    constexpr int       Sr = 48000, Len = 48000, Blk = 64;
    auto                values = [&]( ModuleE m, int count )
    {
        std::vector<float> v( static_cast<size_t>( count ) );
        for ( int k = 0; k < count; ++k ) v[static_cast<size_t>( k )] = p->get( p->id( m, 0, k ) );
        return v;
    };
    // Slots 1 and 2 on target @p dst: LFO 1 (free, 2 Hz, sine) and the velocity.
    auto slots = []( std::vector<float> &v, int first, int dst )
    {
        v[static_cast<size_t>( first + 4 )] = 2.0f;                         // lfo1_rate
        v[static_cast<size_t>( first + 24 )] = 1.0f;                        // mx1_src LFO 1
        v[static_cast<size_t>( first + 25 )] = static_cast<float>( dst );   // mx1_dst
        v[static_cast<size_t>( first + 26 )] = 0.6f;                        // mx1_amount
        v[static_cast<size_t>( first + 27 )] = 7.0f;                        // mx2_src velocity
        v[static_cast<size_t>( first + 28 )] = static_cast<float>( dst );
        v[static_cast<size_t>( first + 29 )] = 0.6f;
    };
    int         reached = 0, total = 0;
    std::string missed;
    auto        compare =
        [&]( const char *engine, const char *target, const std::vector<float> &a, const std::vector<float> &b )
    {
        double ea = 0.0, ed = 0.0;
        bool   finite = true;
        for ( size_t i = 0; i < a.size(); ++i )
        {
            ea += static_cast<double>( a[i] ) * a[i];
            ed += static_cast<double>( a[i] - b[i] ) * ( a[i] - b[i] );
            finite = finite && std::isfinite( b[i] );
        }
        ++total;
        if ( finite && ea > 0.0 && ed > 1e-6 * ea )
            ++reached;
        else
            missed += fmt( " %s/%s", engine, target );
    };
    // Renders one engine for a second from a note at its start; @p E: prepare/update/noteOn/process as the engine has them.
    auto run = [&]( auto &engine, auto &&start )
    {
        std::vector<float> out, L( Blk ), R( Blk );
        start( engine );
        for ( int done = 0; done < Len; done += Blk )
        {
            engine.process( L.data(), R.data(), Blk );
            for ( int i = 0; i < Blk; ++i )
                out.push_back( L[static_cast<size_t>( i )] + 0.5f * R[static_cast<size_t>( i )] );
        }
        return out;
    };
    {   // The mono synth (bass).
        const std::vector<float> base = values( ModuleE::BASS, synth::COUNT );
        auto                     render = [&]( const std::vector<float> &v )
        {
            auto s = std::make_unique<MonoSynth>();
            s->prepare( Sr, 3 );
            return run( *s,
                        [&]( MonoSynth &e )
                        {
                            e.update( v.data(), 0.0f );
                            e.noteOn( 45, 0.8f, 0.0, false, false );
                        } );
        };
        const std::vector<float> ref = render( base );
        for ( int d = 1; d < static_cast<int>( std::size( SynthModDests ) ); ++d )
        {
            std::vector<float> v = base;
            slots( v, synth::MOD_FIRST, d );
            // (The pulse width needs the pulse: on the saw it has nothing to move.)
            if ( SynthModDests[d] == static_cast<int>( ModDestE::PULSE_WIDTH ) )
            {
                std::vector<float> w = base;
                w[synth::WAVE] = v[synth::WAVE] = 1.0f;
                compare( "bass", SynthModDestNames[d], render( w ), render( v ) );
                continue;
            }
            compare( "bass", SynthModDestNames[d], ref, render( v ) );
        }
    }
    {   // The strings.
        const std::vector<float> base = values( ModuleE::STRINGS, strings::COUNT );
        auto                     render = [&]( const std::vector<float> &v )
        {
            auto s = std::make_unique<StringSection>();
            s->prepare( Sr, 5 );
            return run( *s,
                        [&]( StringSection &e )
                        {
                            e.update( v.data() );
                            e.noteOn( 60, 0.7f, false, 0.0 );
                        } );
        };
        const std::vector<float> ref = render( base );
        for ( int d = 1; d < static_cast<int>( std::size( StringsModDests ) ); ++d )
        {
            std::vector<float> v = base;
            slots( v, strings::MOD_FIRST, d );
            compare( "strings", StringsModDestNames[d], ref, render( v ) );
        }
    }
    {   // The choir.
        const std::vector<float> base = values( ModuleE::CHOIR, choir::COUNT );
        auto                     render = [&]( const std::vector<float> &v )
        {
            auto s = std::make_unique<Choir>();
            s->prepare( Sr, 5 );
            return run( *s,
                        [&]( Choir &e )
                        {
                            e.update( v.data() );
                            e.noteOn( 60, 0.7f, false, 0.0 );
                        } );
        };
        const std::vector<float> ref = render( base );
        for ( int d = 1; d < static_cast<int>( std::size( ChoirModDests ) ); ++d )
        {
            std::vector<float> v = base;
            slots( v, choir::MOD_FIRST, d );
            compare( "choir", ChoirModDestNames[d], ref, render( v ) );
        }
    }
    {   // The brass.
        const std::vector<float> base = values( ModuleE::BRASS, brass::COUNT );
        auto                     render = [&]( const std::vector<float> &v )
        {
            auto s = std::make_unique<Brass>();
            s->prepare( Sr, 5 );
            return run( *s,
                        [&]( Brass &e )
                        {
                            e.update( v.data() );
                            e.noteOn( 48, 0.8f, false, 0.0 );
                        } );
        };
        const std::vector<float> ref = render( base );
        for ( int d = 1; d < static_cast<int>( std::size( BrassModDests ) ); ++d )
        {
            std::vector<float> v = base;
            slots( v, brass::MOD_FIRST, d );
            compare( "brass", BrassModDestNames[d], ref, render( v ) );
        }
    }
    {   // The timpani.
        const std::vector<float> base = values( ModuleE::TIMPANI, timpani::COUNT );
        auto                     render = [&]( const std::vector<float> &v )
        {
            auto s = std::make_unique<Timpani>();
            s->prepare( Sr, 5 );
            return run( *s,
                        [&]( Timpani &e )
                        {
                            e.update( v.data() );
                            e.noteOn( 45, 0.8f, false, 0.0 );
                        } );
        };
        const std::vector<float> ref = render( base );
        for ( int d = 1; d < static_cast<int>( std::size( TimpaniModDests ) ); ++d )
        {
            std::vector<float> v = base;
            slots( v, timpani::MOD_FIRST, d );
            compare( "timpani", TimpaniModDestNames[d], ref, render( v ) );
        }
    }
    {   // The piano.
        const std::vector<float> base = values( ModuleE::PIANO, piano::COUNT );
        auto                     render = [&]( const std::vector<float> &v )
        {
            auto s = std::make_unique<Piano>();
            s->prepare( Sr );
            s->setSpec( PianoSpec{} );
            return run( *s,
                        [&]( Piano &e )
                        {
                            e.update( v.data() );
                            e.noteOn( 60, 0.7f, 0.0 );
                        } );
        };
        const std::vector<float> ref = render( base );
        for ( int d = 1; d < static_cast<int>( std::size( PianoModDests ) ); ++d )
        {
            std::vector<float> v = base;
            slots( v, piano::MOD_FIRST, d );
            compare( "piano", PianoModDestNames[d], ref, render( v ) );
        }
    }
    check( reached == total && total == 40, "every target of every voice moves its sound",
           fmt( "%d of %d targets%s", reached, total, missed.c_str() ) );

    // Every matrix busy, two tracks, three block sizes.
    const char *busy = "perform.wheel=0.7; perform.pressure=0.4;"
                       "bass.lfo1_sync=5; bass.mx1_src=1; bass.mx1_dst=3; bass.mx1_amount=0.4; bass.mx2_src=12; "
                       "bass.mx2_dst=6; bass.mx2_amount=0.5;"
                       "bass.menv_decay=150; bass.mx3_src=5; bass.mx3_dst=1; bass.mx3_amount=0.2;"
                       "lead.lfo1_rate=3; lead.mx1_src=1; lead.mx1_dst=11; lead.mx1_amount=0.6; lead.mx2_src=10; "
                       "lead.mx2_dst=6; lead.mx2_amount=0.4;"
                       "strings.lfo1_rate=0.7; strings.mx1_src=1; strings.mx1_dst=2; strings.mx1_amount=0.6; "
                       "strings.lfo2_sync=4; strings.mx2_src=2;"
                       "strings.mx2_dst=4; strings.mx2_amount=0.4; strings.mx3_src=5; strings.mx3_dst=1; "
                       "strings.mx3_amount=0.2; strings.mx4_src=12;"
                       "strings.mx4_dst=7; strings.mx4_amount=0.3;"
                       "choir.lfo1_rate=0.5; choir.mx1_src=1; choir.mx1_dst=2; choir.mx1_amount=0.5; choir.mx2_src=9; "
                       "choir.mx2_dst=6; choir.mx2_amount=0.5;"
                       "choir.mx3_src=11; choir.mx3_dst=3; choir.mx3_amount=0.5;"
                       "brass.lfo1_rate=4; brass.mx1_src=1; brass.mx1_dst=2; brass.mx1_amount=0.3; brass.mx2_src=5; "
                       "brass.mx2_dst=1; brass.mx2_amount=0.15;"
                       "timpani.lfo1_rate=1; timpani.mx1_src=1; timpani.mx1_dst=1; timpani.mx1_amount=0.4; "
                       "timpani.mx2_src=7; timpani.mx2_dst=2; timpani.mx2_amount=0.5;"
                       "piano.lfo1_rate=0.3; piano.mx1_src=1; piano.mx1_dst=1; piano.mx1_amount=0.15; piano.mx2_src=7; "
                       "piano.mx2_dst=2; piano.mx2_amount=0.5;"
                       "piano.lfo2_sync=3; piano.mx3_src=2; piano.mx3_dst=4; piano.mx3_amount=0.5;";
    for ( const char *style : { "Uplifting", "Dream House" } )
    {
        auto q = std::make_unique<ParamStore>();
        q->parseText( std::string( "compose.style=" ) + style );
        q->parseText( busy );
        const PartE want = std::string( style ) == "Uplifting" ? PartE::CHOIR : PartE::PIANO;
        Score       sc;
        double      from = -1.0;
        for ( uint64_t seed = 1; seed < 16 && from < 0.0; ++seed )
        {
            sc = composeTrack( *q, seed );
            for ( const NoteEvent &n : sc.m_notes )
                if ( n.m_part == want )
                {
                    from = std::floor( n.m_beat / 4.0 ) * 4.0;
                    break;
                }
        }
        if ( from < 0.0 )
        {
            check( false, fmt( "a %s track with its voice", style ).c_str() );
            continue;
        }
        auto render = [&]( int block )
        {
            auto e = std::make_unique<Engine>();
            e->params().copyValuesFrom( *q );
            e->prepare( 48000.0, block );
            e->load( sc );
            e->seek( from );
            std::vector<float> out, L( static_cast<size_t>( block ) ), R( static_cast<size_t>( block ) );
            const int          n = static_cast<int>( 4.0 * 48000.0 );
            for ( int done = 0; done < n; done += block )
            {
                const int m = std::min( block, n - done );
                e->process( L.data(), R.data(), m );
                for ( int i = 0; i < m; ++i )
                    out.push_back( L[static_cast<size_t>( i )] - R[static_cast<size_t>( i )] * 0.25f );
            }
            return out;
        };
        const std::vector<float> a = render( 512 ), b = render( 37 ), c = render( 1 );
        size_t                   diffB = 0, diffC = 0;
        for ( size_t i = 0; i < a.size(); ++i )
        {
            diffB += std::memcmp( &a[i], &b[i], sizeof( float ) ) != 0;
            diffC += std::memcmp( &a[i], &c[i], sizeof( float ) ) != 0;
        }
        check( diffB == 0 && diffC == 0, fmt( "%s, every matrix busy: 37 and 1 equal 512, bit for bit", style ).c_str(),
               fmt( "%zu and %zu samples differ", diffB, diffC ) );
    }
}

/**
 * The factory banks (Phase 5b, Presets.h): eighteen banks of 1024 and more, every key a bank names a knob of its module, every
 * name unique within its bank, a kit lane given only presets of its role; and a sample of every bank (every 64th preset,
 * a different one per bank) played through the engine against the module's default sound -- finite, audible, within
 * 24 dB of it. With PARH_BANK_TRIMS=\<file\> every preset is played and the trims (PresetTrims.inl: the default's loudness
 * less the preset's, in tenths of a dB) are written to \<file\>; with PARH_BANK_ONLY=\<n\> as well only bank n (Presets.h's
 * order) is played, the others keep the trims they have (20.10.2026: the piano's new hammers).
 */
struct BankId
{
    ModuleE m_module;     ///< the module
    int     m_instance;   ///< its instance
};
/** @brief Every bank, in the order of Presets.h. */
const BankId Banks[PresetBanks] = { { ModuleE::KICK, 0 },    { ModuleE::SUB, 0 },   { ModuleE::PERC, 0 },
                                    { ModuleE::BASS, 0 },    { ModuleE::ACID, 0 },  { ModuleE::POLY, 0 },
                                    { ModuleE::POLY, 1 },    { ModuleE::POLY, 2 },  { ModuleE::POLY, 3 },
                                    { ModuleE::POLY, 4 },    { ModuleE::POLY, 5 },  { ModuleE::PIANO, 0 },
                                    { ModuleE::STRINGS, 0 }, { ModuleE::CHOIR, 0 }, { ModuleE::BRASS, 0 },
                                    { ModuleE::TIMPANI, 0 }, { ModuleE::SFX, 0 },   { ModuleE::CLOUD, 0 } };

/**
 * @brief The lane of the kit a percussion preset is made for: the first whose default role is one of the preset's. A preset
 *        keeps its lane's defaults where it says nothing -- a tom on the hats' lane loses its body to their low cut --,
 *        so it is measured where it plays (25.12.2026).
 * @param[in] sp  the preset, or null: the first lane
 * @return the lane
 */
int laneOf( const SoundPreset *sp )
{
    static const std::vector<int> Roles = []
    {
        const ParamStore p;
        std::vector<int> out;
        for ( int l = 0; l < PercLanes; ++l ) out.push_back( p.getInt( p.id( ModuleE::PERC, l, perc::ROLE ) ) );
        return out;
    }();
    for ( int role = 0; sp != nullptr && role < NumPercRoles; ++role )
        for ( int l = 0; ( ( sp->m_roles >> role ) & 1u ) != 0u && l < PercLanes; ++l )
            if ( Roles[static_cast<size_t>( l )] == role ) return l;
    return 0;
}

/**
 * @brief The loudest 3 s of a short phrase on @p b's voice, the preset @p sp applied (null: the default sound), LUFS.
 * @param[in]  b      the bank
 * @param[in]  sp     the preset, or null
 * @param[in]  quest  true for the Quest's limits
 * @param[out] sound  receives what was played, mono (null: not kept)
 * @param[in]  lane   the lane of the kit a percussion bank is heard on
 * @return the loudness in LUFS
 */
double bankLoudness( const BankId &b, const SoundPreset *sp, bool quest = false, std::vector<float> *sound = nullptr,
                     int lane = 0 )
{
    auto p = std::make_unique<ParamStore>();
    if ( sp != nullptr ) applyPreset( *p, b.m_module, b.m_module == ModuleE::PERC ? lane : b.m_instance, *sp );
    Score sc;
    sc.clear( 136.0 );
    sc.m_lengthBeats = 16.0;
    auto note = [&]( double beat, double len, PartE part, int pitch, float v )
    { sc.m_notes.push_back( NoteEvent{ beat, len, part, pitch, v, 0, false, false } ); };
    switch ( b.m_module )
    {
    case ModuleE::KICK:
        for ( int q = 0; q < 12; ++q ) note( q, 0.25, PartE::KICK, 36, 1.0f );
        break;
    case ModuleE::SUB:
        for ( int q = 0; q < 12; ++q ) note( q + 0.5, 0.25, PartE::SUB, 33, 1.0f );
        break;
    case ModuleE::PERC:
    {
        // As often as its role plays: the hats and the shaker in sixteenths, a crash or a noise once a bar.
        const PercRoleE role = static_cast<PercRoleE>( p->getInt( p->id( ModuleE::PERC, lane, perc::ROLE ) ) );
        const bool      fast = role == PercRoleE::CLOSED_HAT || role == PercRoleE::ROLLING_HAT ||
                               role == PercRoleE::CLAP_GHOST || role == PercRoleE::SHAKER;
        const bool      rare = role == PercRoleE::CRASH || role == PercRoleE::NOISE;
        const bool      beat = role == PercRoleE::CLAP || role == PercRoleE::SNARE || role == PercRoleE::OPEN_HAT;
        const double    every = fast ? 0.25 : ( rare ? 4.0 : ( beat ? 1.0 : 0.5 ) );
        const PartE     part = static_cast<PartE>( static_cast<int>( PartE::PERC1 ) + lane );
        for ( int s = 0; s * every < 12.0; ++s ) note( every * s, 0.1, part, 42, s % 4 == 0 ? 0.9f : 0.6f );
        break;
    }
    case ModuleE::BASS:
    case ModuleE::ACID:
        for ( int s = 0; s < 24; ++s )
            note( 0.5 * s, 0.4, b.m_module == ModuleE::BASS ? PartE::BASS : PartE::ACID, s % 3 == 0 ? 45 : 57, 0.8f );
        break;
    case ModuleE::POLY:
    {
        const PartE part = static_cast<PartE>( static_cast<int>( PartE::LEAD ) + b.m_instance );
        if ( b.m_instance == 4 || b.m_instance == 5 )
            for ( int k : { 57, 60, 64, 69 } ) note( 0.0, 11.5, part, k, 0.8f );   // the pad, the stab: a chord
        else
            for ( int s = 0; s < 24; ++s ) note( 0.5 * s, 0.45, part, 64 + ( s % 4 ) * 3, 0.8f );
        break;
    }
    case ModuleE::PIANO:
        for ( int s = 0; s < 6; ++s )
            for ( int k : { 48, 60, 64, 67 } ) note( 2.0 * s, 1.8, PartE::PIANO, k + ( s % 2 ) * 2, 0.7f );
        break;
    case ModuleE::STRINGS:
        for ( int k : { 43, 55, 59, 62 } ) note( 0.0, 11.5, PartE::STRINGS, k, 0.7f );
        break;
    case ModuleE::CHOIR:
        for ( int k : { 57, 60, 64 } ) note( 0.0, 11.5, PartE::CHOIR, k, 0.7f );
        break;
    case ModuleE::BRASS:
        for ( int s = 0; s < 3; ++s )
            for ( int k : { 48, 55, 60 } ) note( 4.0 * s, 3.5, PartE::BRASS, k, 0.8f );
        break;
    case ModuleE::TIMPANI:
        for ( int s = 0; s < 6; ++s ) note( 2.0 * s, 1.0, PartE::TIMPANI, 43 + ( s % 2 ) * 7, 0.9f );
        break;
    case ModuleE::SFX:
        note( 0.0, 8.0, PartE::FX, SfxBaseNote + static_cast<int>( SfxTypeE::RISER ), 0.9f );
        note( 8.0, 4.0, PartE::FX, SfxBaseNote + static_cast<int>( SfxTypeE::IMPACT ), 1.0f );
        break;
    case ModuleE::CLOUD:
        p->set( p->id( ModuleE::CLOUD, 0, cloud::LEVEL ),
                0.0f );   // (the cloud grains the pad: the pad plays, the cloud is heard)
        for ( int k : { 57, 60, 64 } ) note( 0.0, 11.5, PartE::PAD, k, 0.8f );
        break;
    default: break;
    }
    sc.sort();
    auto e = std::make_unique<Engine>();
    e->params().copyValuesFrom( *p );
    if ( quest ) e->setQuality( Engine::QualityE::QUEST );
    e->prepare( 48000.0, 512 );
    e->load( sc );
    LoudnessMeter meter;
    meter.prepare( 48000.0 );
    std::vector<float> L( 512 ), R( 512 );
    bool               finite = true;
    for ( int done = 0; done < static_cast<int>( 5.0 * 48000.0 ); done += 512 )
    {
        e->process( L.data(), R.data(), 512 );
        for ( int i = 0; i < 512; ++i )
            finite =
                finite && std::isfinite( L[static_cast<size_t>( i )] ) && std::isfinite( R[static_cast<size_t>( i )] );
        meter.process( L.data(), R.data(), 512 );
        for ( int i = 0; sound != nullptr && i < 512; ++i )
            sound->push_back( 0.5f * ( L[static_cast<size_t>( i )] + R[static_cast<size_t>( i )] ) );
    }
    return finite ? meter.report().m_shortTermMax : std::numeric_limits<double>::quiet_NaN();
}

/**
 * @brief What a sound is like, as numbers (Tools/presets/variety.py compares the groups by them): the level of 84 bands of
 *        a semitone from 65 Hz against the loudest -- the phrase's notes stay the same, so its partials show --, and how
 *        far each of 24 bands of a third of an octave moves in time, both in dB.
 * @param[in] sound  the sound, mono at 48 kHz
 * @return 84 levels, then 24 deviations
 */
std::vector<double> soundFeatures( const std::vector<float> &sound )
{
    std::vector<double> out;
    auto                analyse = [&sound]( int size, int hop, int bands, double perOctave, std::vector<double> &power,
                                            std::vector<double> &moves )
    {
        const Fft                         fft( size );
        std::vector<std::complex<double>> buf( static_cast<size_t>( size ) );
        std::vector<double>               mean( static_cast<size_t>( bands ), 0.0 ), square = mean, band = mean;
        power = mean;
        moves = mean;
        int frames = 0;
        for ( size_t at = 0; at + static_cast<size_t>( size ) <= sound.size();
              at += static_cast<size_t>( hop ), ++frames )
        {
            for ( int i = 0; i < size; ++i )
                buf[static_cast<size_t>( i )] =
                    sound[at + static_cast<size_t>( i )] * ( 0.5 - 0.5 * std::cos( 6.283185307 * i / size ) );
            fft.transform( buf, false );
            std::fill( band.begin(), band.end(), 0.0 );
            for ( int k = 1; k < size / 2; ++k )
            {
                const int b = static_cast<int>( std::floor( perOctave * std::log2( k * 48000.0 / size / 65.0 ) ) );
                if ( b >= 0 && b < bands ) band[static_cast<size_t>( b )] += std::norm( buf[static_cast<size_t>( k )] );
            }
            for ( size_t b = 0; b < band.size(); ++b )
            {
                const double db = 10.0 * std::log10( band[b] + 1e-6 );
                mean[b] += db;
                square[b] += db * db;
                power[b] += band[b];
            }
        }
        const double n = std::max( 1, frames ), top = *std::max_element( power.begin(), power.end() ) + 1e-9;
        for ( size_t b = 0; b < band.size(); ++b )
        {
            power[b] = std::max( -60.0, 10.0 * std::log10( power[b] / top + 1e-9 ) );
            moves[b] = std::sqrt( std::max( 0.0, square[b] / n - mean[b] * mean[b] / ( n * n ) ) );
        }
    };
    std::vector<double> levels, moves, unused;
    analyse( 8192, 4096, 84, 12.0, levels, unused );
    analyse( 2048, 1024, 24, 3.0, unused, moves );
    out.insert( out.end(), levels.begin(), levels.end() );
    out.insert( out.end(), moves.begin(), moves.end() );
    return out;
}

/** @brief How a bank is played for a pool (POOL_SYNTH: its place in Banks). */
struct PooledBank
{
    const char *m_name;   ///< its table in PresetPicks.inl
    PartE       m_part;   ///< the part that plays it
    pool::PlayE m_play;   ///< the phrase
    int         m_base;   ///< its lowest note
};
/** @brief The banks whose drafts are played and measured. */
const PooledBank PooledBanks[PresetBanks] = {
    { "Kick", PartE::KICK, pool::PlayE::SEQUENCE, 36 },    { "Sub", PartE::SUB, pool::PlayE::BASS, 33 },
    { "Perc", PartE::PERC1, pool::PlayE::SEQUENCE, 42 },   { "Bass", PartE::BASS, pool::PlayE::BASS, 40 },
    { "Acid", PartE::ACID, pool::PlayE::ACID, 48 },        { "Lead", PartE::LEAD, pool::PlayE::LINE, 60 },
    { "Counter", PartE::COUNTER, pool::PlayE::LINE, 60 },  { "Pluck", PartE::PLUCK, pool::PlayE::SEQUENCE, 57 },
    { "Arp", PartE::ARP, pool::PlayE::SEQUENCE, 57 },      { "Pad", PartE::PAD, pool::PlayE::CHORD, 48 },
    { "Stab", PartE::STAB, pool::PlayE::SEQUENCE, 57 },    { "Piano", PartE::PIANO, pool::PlayE::SEQUENCE, 55 },
    { "Strings", PartE::STRINGS, pool::PlayE::CHORD, 48 }, { "Choir", PartE::CHOIR, pool::PlayE::CHORD, 52 },
    { "Brass", PartE::BRASS, pool::PlayE::CHORD, 48 },     { "Timpani", PartE::TIMPANI, pool::PlayE::SEQUENCE, 41 },
    { "Sfx", PartE::FX, pool::PlayE::LINE, 40 },           { "Cloud", PartE::PAD, pool::PlayE::CHORD, 48 }
};

/**
 * @brief POOL_FILE=\<file\>: the sounds of bank POOL_SYNTH for Tools/preset_select.py (PresetPool.h).
 * @param[in] path  where to
 */
void writePresetPool( const char *path )
{
    setWaveTableBudgetBytes( 0 );   // every table the draws name, whichever comes first
    const int                       which = std::clamp( pool::number( "POOL_SYNTH", 9 ), 0, PresetBanks - 1 );
    const PooledBank               &y = PooledBanks[which];
    const BankId                   &b = Banks[which];
    const std::vector<SoundPreset> &bank = factoryPresets( b.m_module, b.m_instance );
    pool::Pool p = pool::plan( y.m_name, y.m_play, y.m_base, static_cast<int>( bank.size() / 64 ) );
    const bool drum = b.m_module == ModuleE::KICK || b.m_module == ModuleE::PERC || b.m_module == ModuleE::SFX;
    if ( drum ) p.m_highest = 127;                        // (a hat is no whistle)
    if ( b.m_module == ModuleE::SFX ) p.m_held = false;   // (nothing is held: they may end)
    if ( y.m_part == PartE::COUNTER ) p.m_held = false;   // (a counter melody is often plucked)
    auto play = [&]( const SoundPreset &s, std::vector<float> &l, std::vector<float> &r )
    {
        const int lane = b.m_module == ModuleE::PERC ? laneOf( &s ) : 0;
        auto      e = std::make_unique<Engine>();
        applyPreset( e->params(), b.m_module, b.m_module == ModuleE::PERC ? lane : b.m_instance, s );
        Score sc;
        sc.clear( 120.0 );
        sc.m_lengthBeats = 2.0 * pool::Samples / 48000.0 + 4.0;
        if ( b.m_module == ModuleE::CLOUD )   // (it grains the pad: the pad plays, the cloud is heard)
            e->params().set( e->params().id( ModuleE::CLOUD, 0, cloud::LEVEL ), 0.0f );
        if ( b.m_module == ModuleE::SFX )   // a riser into an impact, a voice, a swell
        {
            // (An impact alone at the start, then the riser and the others over what the pool listens to, 4 to 10 s.)
            const std::pair<SfxTypeE, double> parts[] = { { SfxTypeE::IMPACT, 0.0 },
                                                          { SfxTypeE::RISER, 8.0 },
                                                          { SfxTypeE::IMPACT, 12.0 },
                                                          { SfxTypeE::FORMANT_SHOT, 14.0 },
                                                          { SfxTypeE::REVERSE_SWELL, 16.0 } };
            for ( const auto &[type, at] : parts )
                sc.m_notes.push_back( NoteEvent{ at, 4.0, PartE::FX, SfxBaseNote + static_cast<int>( type ), 0.9f } );
        }
        else
            for ( const pool::Note &n : pool::phrase( y.m_play, y.m_base ) )
                sc.m_notes.push_back( NoteEvent{ 2.0 * n.m_at, 2.0 * n.m_length,
                                                 static_cast<PartE>( static_cast<int>( y.m_part ) + lane ), n.m_pitch,
                                                 0.8f, 0, n.m_accent, n.m_slide } );
        sc.sort();
        e->setDry( true,
                   b.m_module == ModuleE::CLOUD ? 1u << 9 | 1u << 17 : 1u << which );   // (only the synth that plays)
        e->prepare( 48000.0, 512 );
        e->load( sc );
        for ( size_t done = 0; done < l.size(); done += 512 )
            e->process( l.data() + done, r.data() + done,
                        static_cast<int>( std::min<size_t>( 512, l.size() - done ) ) );
    };
    if ( pool::number( "POOL_KNOBS", 0 ) != 0 )
    {
        std::vector<pool::Knob> list;
        const ParamStore        probe;
        for ( int k = 0; k < ParamStore::moduleCount( b.m_module ); ++k )
        {
            const ParamDesc &d = probe.desc( probe.base( b.m_module ) + k );
            if ( !presetLeaves( b.m_module, k ) ) list.push_back( { d.m_key, d.m_minValue, d.m_maxValue, k } );
        }
        return pool::knobs(
            y.m_name, list,
            [&]( int base, const pool::Knob *knob, float v, std::vector<float> &l, std::vector<float> &r )
            {
                SoundPreset s = presetCandidate( b.m_module, b.m_instance,
                                                 ( base * p.m_groups / 6 + base / 6 ) % p.m_groups, 5 + base / 6 );
                if ( knob != nullptr ) s.m_values.emplace_back( knob->m_index, v );
                play( s, l, r );
            } );
    }
    pool::write( path, p,
                 [&]( const pool::Job &j, std::vector<float> &l, std::vector<float> &r )
                 {
                     const SoundPreset s =
                         p.m_draws > 0   ? presetCandidate( b.m_module, b.m_instance, j.m_group, j.m_draw )
                         : p.m_draws < 0 ? presetCandidate( b.m_module, b.m_instance, j.m_group, -1 - j.m_draw )
                                         : bank[static_cast<size_t>( 64 * j.m_group + j.m_draw )];
                     play( s, l, r );
                 } );
}

/**
 * @brief How loud every body of a pad's second layer is beside the pad itself (PadLayer.h), and whether its further sources and
 *        a motion are heard: four sounds at a time.
 * @param[in] what   what is measured, for the line
 * @param[in] play   renders five seconds of a held chord with these parameters
 * @param[in] tone   the text that takes body %d alone
 * @param[in] extra  the texts of the further sources
 */
void bodyLevels( const char *what, const std::function<std::vector<float>( const std::string & )> &play,
                 const char *tone, const std::vector<std::string> &extra )
{
    std::vector<std::string> texts = { "" };
    texts.insert( texts.end(), extra.begin(), extra.end() );
    const size_t first = texts.size();
    for ( int t = 1; t < PadToneCount; ++t ) texts.push_back( fmt( tone, t ) );
    std::vector<std::vector<float>> played( texts.size() );
    pool::each( texts.size(), [&]( size_t i ) { played[i] = play( texts[i] ); } );
    auto level = []( const std::vector<float> &x )
    {
        double e = 1e-20;
        for ( size_t i = 96000; i < 230000; ++i ) e += static_cast<double>( x[i] ) * static_cast<double>( x[i] );
        return 10.0 * std::log10( e / 134000.0 );
    };
    const double pad = level( played[0] );
    double       lo = 99.0, hi = -99.0, quietest = 99.0;
    std::string  each, sources;
    for ( size_t i = first; i < played.size(); ++i )
    {
        const double d = level( played[i] ) - pad;
        lo = std::min( lo, d );
        hi = std::max( hi, d );
        each += fmt( " %+.0f", d );
    }
    for ( size_t i = 1; i < first; ++i )
    {
        for ( size_t q = 0; q < played[i].size(); ++q ) played[i][q] -= played[0][q];
        const double d = level( played[i] ) - pad;
        quietest = std::min( quietest, d );
        sources += fmt( " %+.1f", d );
    }
    check( lo > -7.0 && hi < 7.0, fmt( "%s: every body stands within 7 dB of it", what ).c_str(),
           fmt( "%.1f .. %+.1f dB:%s", lo, hi, each.c_str() ) );
    check( quietest > -20.0, fmt( "%s: the further sources and a motion are heard", what ).c_str(),
           "dB of difference:" + sources );
}

/** @brief The second body of the polyphonic voices (27.12.2026): its level, the sub, oscillator 2's own table, a motion. */
void testSecondBody()
{
    section( "the voices' second body" );
    bodyLevels(
        "the pad",
        []( const std::string &text )
        {
            auto e = std::make_unique<Engine>();
            e->params().parseText(
                ( "pad.osc=0\npad.cutoff=3000\npad.env_amount=0\npad.amp_attack=50\npad.hp_floor=40\n"
                  "pad.hp_track=0\n" +
                  text )
                    .c_str() );
            Score sc;
            sc.clear( 120.0 );
            sc.m_lengthBeats = 14.0;
            for ( int p : { 48, 55, 60, 64 } )
                sc.m_notes.push_back( NoteEvent{ 1.0, 9.0, PartE::PAD, p, 0.8f, 0, false, false } );
            sc.sort();
            e->setDry( true );
            e->prepare( 48000.0, 512 );
            e->load( sc );
            std::vector<float> l( 5 * 48000 ), r( l.size() );
            for ( size_t done = 0; done < l.size(); done += 512 )
                e->process( l.data() + done, r.data() + done,
                            static_cast<int>( std::min<size_t>( 512, l.size() - done ) ) );
            for ( size_t q = 0; q < l.size(); ++q ) l[q] = 0.5f * ( l[q] + r[q] );
            return l;
        },
        "pad.tone=%d\npad.tone_mix=1\n",
        { "pad.sub=0.8\n", "pad.osc2=4\npad.osc2_mix=0.6\npad.osc2_table=4\n", "pad.motion=5\npad.motion_depth=1\n" } );
    // The piano, struck again on every beat; what stands behind it (KeysFinish.h).
    bodyLevels( "the piano",
                []( const std::string &text )
                {
                    auto e = std::make_unique<Engine>();
                    e->params().parseText( ( "piano.duck=0\n" + text ).c_str() );
                    Score sc;
                    sc.clear( 120.0 );
                    sc.m_lengthBeats = 14.0;
                    for ( int b = 1; b < 11; ++b )
                        for ( int p : { 60, 64, 67, 72 } )
                            sc.m_notes.push_back(
                                NoteEvent{ static_cast<double>( b ), 0.9, PartE::PIANO, p, 0.8f, 0, false, false } );
                    sc.sort();
                    e->setDry( true );
                    e->prepare( 48000.0, 512 );
                    e->load( sc );
                    std::vector<float> l( 5 * 48000 ), r( l.size() );
                    for ( size_t done = 0; done < l.size(); done += 512 )
                        e->process( l.data() + done, r.data() + done,
                                    static_cast<int>( std::min<size_t>( 512, l.size() - done ) ) );
                    for ( size_t q = 0; q < l.size(); ++q ) l[q] = 0.5f * ( l[q] + r[q] );
                    return l;
                },
                "piano.body_tone=%d\npiano.body_tone_mix=1\n",
                { "piano.tone=0.1\n", "piano.tone=0.9\n", "piano.drive=0.7\n", "piano.tremolo=0.8\n", "piano.cut=800\n",
                  "piano.body_motion=5\npiano.body_motion_depth=1\n" } );
}

/** @brief Every bank's presets through the engine against the default sound (see BankId). */
void testPresetBank()
{
    if ( const char *path = std::getenv( "POOL_FILE" ) ) return writePresetPool( path );
    section( "the factory banks" );
    const DenormalGuard guard;
    int                 full = 0, unique = 0;
    for ( const BankId &b : Banks )
    {
        const std::vector<SoundPreset> &ps = factoryPresets( b.m_module, b.m_instance );
        full += ps.size() >= 1024 && ps.size() % PresetsPerGroup == 0;
        std::set<std::string> names;
        for ( const SoundPreset &s : ps ) names.insert( s.m_name );
        unique += names.size() == ps.size();
    }
    check( full == PresetBanks, "eighteen banks of 1024 presets at least, in whole groups",
           fmt( "%d of %d full", full, PresetBanks ) );
    check( unique == PresetBanks, "every name unique within its bank", fmt( "%d of %d", unique, PresetBanks ) );
    std::string first;
    const int   unknown = bankUnknownKeys( &first );
    check( unknown == 0, "every key a bank names is a knob of its module",
           fmt( "%d unknown%s", unknown, unknown > 0 ? ( ": " + first ).c_str() : "" ) );
    // A lane gets presets of its role only; every role has a group.
    int roleOk = 0;
    for ( int role = 0; role < NumPercRoles; ++role )
    {
        Rng r;
        r.seed( static_cast<uint64_t>( role ) + 11 );
        const float style[5] = { 0.2f, 0.2f, 0.2f, 0.2f, 0.2f };
        bool        ok = true;
        for ( int k = 0; k < 20 && ok; ++k )
        {
            const int i = pickPreset( ModuleE::PERC, 0, style, role, r );
            ok = i >= 0 &&
                 ( ( factoryPresets( ModuleE::PERC, 0 )[static_cast<size_t>( i )].m_roles >> role ) & 1u ) != 0u;
        }
        roleOk += ok;
    }
    check( roleOk == NumPercRoles, "a kit lane is given presets of its role (every role has a group)",
           fmt( "%d of %d roles", roleOk, NumPercRoles ) );

    // The sample (or, with PARH_BANK_TRIMS, every preset): through the engine against the default sound.
    const char *trimsPath = std::getenv( "PARH_BANK_TRIMS" );
    const bool  all = trimsPath != nullptr && trimsPath[0] != 0;
    const char *onlyText = std::getenv( "PARH_BANK_ONLY" );
    const int   only = all && onlyText != nullptr && onlyText[0] != 0 ? std::atoi( onlyText ) : -1;
    // The jobs: every bank's default sound (-1) and its presets (all, or every 128th, a different one per bank), on
    // every core (each render its own engine).
    // With PARH_BANK_FROM only the presets from that index on are played (a bank's new groups), with PARH_BANK_STEP
    // every so many-th, and with PARH_BANK_FEATURES=<file> what each one sounds like is written beside the trims
    // (Tools/presets/variety.py).
    const char *fromText = std::getenv( "PARH_BANK_FROM" ), *featuresPath = std::getenv( "PARH_BANK_FEATURES" );
    const char *stepText = std::getenv( "PARH_BANK_STEP" );
    const int   from = all && fromText != nullptr ? std::atoi( fromText ) : 0;
    const int   step = all && stepText != nullptr ? std::max( 1, std::atoi( stepText ) ) : 1;
    // With PARH_BANK_LIMITED=1 only those at the end of the trims' range: the places exchanged, marked there.
    const bool limitedOnly = all && std::getenv( "PARH_BANK_LIMITED" ) != nullptr;
    struct Job
    {
        int                 m_bank, m_preset, m_lane;
        double              m_loud;
        std::vector<double> m_features;
    };
    auto sizeOf = [&]( int bi )
    { return static_cast<int>( factoryPresets( Banks[bi].m_module, Banks[bi].m_instance ).size() ); };
    std::vector<Job> jobs;
    for ( int bi = 0; bi < PresetBanks; ++bi )
    {
        const int size = sizeOf( bi );   // (which builds them all once, before the threads)
        if ( only >= 0 && bi != only ) continue;
        // (Every lane of the kit has a default sound of its own.)
        const bool kit = Banks[bi].m_module == ModuleE::PERC;
        for ( int l = 0; l < ( kit ? PercLanes : 1 ); ++l ) jobs.push_back( { bi, -1, l, 0.0, {} } );
        for ( int i = all ? from : ( bi * 7 ) % 128; i < size; i += all ? step : 128 )
            if ( !limitedOnly ||
                 std::fabs(
                     factoryPresets( Banks[bi].m_module, Banks[bi].m_instance )[static_cast<size_t>( i )].m_trimDb ) >
                     23.9f )
                jobs.push_back( { bi,
                                  i,
                                  kit ? laneOf( &factoryPresets( ModuleE::PERC, 0 )[static_cast<size_t>( i )] ) : 0,
                                  0.0,
                                  {} } );
    }
    std::atomic<size_t> next{ 0 };
    auto                work = [&]()
    {
        const DenormalGuard g;
        for ( size_t k = next++; k < jobs.size(); k = next++ )
        {
            Job               &j = jobs[k];
            const BankId      &b = Banks[j.m_bank];
            const bool         keep = all && featuresPath != nullptr && j.m_preset >= 0;
            std::vector<float> sound;
            j.m_loud = bankLoudness(
                b,
                j.m_preset < 0 ? nullptr
                               : &factoryPresets( b.m_module, b.m_instance )[static_cast<size_t>( j.m_preset )],
                false, keep ? &sound : nullptr, j.m_lane );
            if ( keep ) j.m_features = soundFeatures( sound );
        }
    };
    std::vector<std::thread> pool;
    const unsigned           n = std::max( 1u, std::min( 16u, std::thread::hardware_concurrency() ) );
    for ( unsigned k = 0; k < n; ++k ) pool.emplace_back( work );
    for ( std::thread &th : pool ) th.join();
    int                             played = 0, bad = 0;
    double                          worst = 0.0;
    std::string                     worstName;
    std::vector<std::vector<short>> trims( PresetBanks );
    for ( int bi = 0; bi < PresetBanks; ++bi )   // the ones not played keep theirs
        for ( const SoundPreset &sp : factoryPresets( Banks[bi].m_module, Banks[bi].m_instance ) )
            trims[static_cast<size_t>( bi )].push_back( static_cast<short>( std::lround( 10.0f * sp.m_trimDb ) ) );
    std::vector<std::vector<double>> refs( PresetBanks, std::vector<double>( PercLanes, 0.0 ) );
    for ( const Job &j : jobs )
        if ( j.m_preset < 0 ) refs[static_cast<size_t>( j.m_bank )][static_cast<size_t>( j.m_lane )] = j.m_loud;
    for ( const Job &j : jobs )
    {
        if ( j.m_preset < 0 ) continue;
        const BankId      &b = Banks[j.m_bank];
        const SoundPreset &sp = factoryPresets( b.m_module, b.m_instance )[static_cast<size_t>( j.m_preset )];
        const double       ref = refs[static_cast<size_t>( j.m_bank )][static_cast<size_t>( j.m_lane )];
        const double       l = j.m_loud, d = l - ref;
        ++played;
        if ( !std::isfinite( l ) || l < -70.0 || std::fabs( d ) > 24.0 )
        {
            if ( bad++ == 0 )
                worstName = fmt( "%s/%s: %.1f LUFS against %.1f", sp.m_group.c_str(), sp.m_name.c_str(), l, ref );
        }
        if ( std::isfinite( d ) && std::fabs( d ) > worst ) worst = std::fabs( d );
        trims[static_cast<size_t>( j.m_bank )][static_cast<size_t>( j.m_preset )] =
            static_cast<short>( std::lround( std::clamp( std::isfinite( d ) ? -d : 0.0, -24.0, 24.0 ) * 10.0 ) );
    }
    check( bad == 0, "every preset played is finite, audible and within 24 dB of its module's default sound",
           fmt( "%d played, %d out, largest distance %.1f dB%s", played, bad, worst,
                bad > 0 ? ( "; first: " + worstName ).c_str() : "" ) );
    if ( all )
    {
        std::FILE *f = std::fopen( trimsPath, "wb" );
        if ( f != nullptr )
        {
            std::fprintf(
                f, "// Generated by parh_selftest testPresetBank with PARH_BANK_TRIMS=<this file> "
                   "(Tests/selftest.cpp).\n"
                   "// Each preset's level correction in tenths of a dB, a table a bank (Presets.h's order).\n" );
            for ( int bi = 0; bi < PresetBanks; ++bi )
            {
                const std::vector<short> &t = trims[static_cast<size_t>( bi )];
                std::fprintf( f, "static const short PresetTrims%d[] = {\n", bi );
                for ( size_t i = 0; i < t.size(); ++i )
                    std::fprintf( f, "%d%s%s", t[i], i + 1 < t.size() ? "," : "",
                                  i % 32 == 31 || i + 1 == t.size() ? "\n" : "" );
                std::fprintf( f, "};   ///< bank %d\n", bi );
            }
            std::fprintf( f, "/// The tables of every bank.\nstatic const Trims PresetTrims[] = { " );
            for ( int bi = 0; bi < PresetBanks; ++bi )
                std::fprintf( f, "{ PresetTrims%d, %zu }%s", bi, trims[static_cast<size_t>( bi )].size(),
                              bi + 1 < PresetBanks ? ", " : " };\n" );
            std::fclose( f );
        }
        check( f != nullptr, "the trims written", trimsPath );
        std::FILE *g = featuresPath != nullptr ? std::fopen( featuresPath, "wb" ) : nullptr;
        for ( const Job &j : jobs )
        {
            if ( g == nullptr || j.m_preset < 0 ) continue;
            const BankId &b = Banks[j.m_bank];
            std::fprintf(
                g, "%d,%d,%s", j.m_bank, j.m_preset,
                factoryPresets( b.m_module, b.m_instance )[static_cast<size_t>( j.m_preset )].m_group.c_str() );
            for ( double v : j.m_features ) std::fprintf( g, ",%.1f", v );
            std::fprintf( g, "\n" );
        }
        if ( g != nullptr ) std::fclose( g );
    }
}

/**
 * User presets (Phase 6, userPresetText/userPresetKnobs): a sound saved from one kit lane loads into another exactly --
 * every knob a preset sets as it was, a knob the text does not name back at its default, the lane's own knobs (its
 * level, its pattern: presetLeaves) untouched -- and a voice's text into another voice of the same module.
 */
void testUserPreset()
{
    section( "user presets" );
    auto        a = std::make_unique<ParamStore>();
    auto        b = std::make_unique<ParamStore>();
    int         exact = 0, total = 0, leftAlone = 0, leaves = 0;
    std::string bad;
    const struct
    {
        ModuleE m_m;
        int     m_from, m_to, m_preset;
    } cases[] = { { ModuleE::PERC, 2, 7, 300 }, { ModuleE::POLY, 0, 3, 77 }, { ModuleE::BASS, 0, 0, 512 } };
    for ( const auto &c : cases )
    {
        applyPreset( *a, c.m_m, c.m_from, factoryPresets( c.m_m, c.m_from )[static_cast<size_t>( c.m_preset )] );
        const std::string text = userPresetText( *a, c.m_m, c.m_from );
        // The target full of other values first: a knob the text leaves out must go back to its default.
        applyPreset( *b, c.m_m, c.m_to,
                     factoryPresets( c.m_m, c.m_to )[static_cast<size_t>( ( c.m_preset + 101 ) % 1024 )] );
        std::vector<float> before( static_cast<size_t>( ParamStore::moduleCount( c.m_m ) ) );
        for ( int k = 0; k < ParamStore::moduleCount( c.m_m ); ++k )
        {
            // (A preset leaves these alone; set one to a value of its own, to see it kept.)
            if ( presetLeaves( c.m_m, k ) )
                b->set( b->id( c.m_m, c.m_to, k ), b->desc( b->id( c.m_m, c.m_to, k ) ).m_maxValue );
            before[static_cast<size_t>( k )] = b->get( b->id( c.m_m, c.m_to, k ) );
        }
        for ( const auto &[k, v] : userPresetKnobs( *b, c.m_m, c.m_to, text ) ) b->set( b->id( c.m_m, c.m_to, k ), v );
        for ( int k = 0; k < ParamStore::moduleCount( c.m_m ); ++k )
        {
            const float got = b->get( b->id( c.m_m, c.m_to, k ) );
            if ( presetLeaves( c.m_m, k ) )
            {
                ++leaves;
                leftAlone += got == before[static_cast<size_t>( k )];
                continue;
            }
            ++total;
            const float want = a->get( a->id( c.m_m, c.m_from, k ) );
            if ( got == want )
                ++exact;
            else if ( bad.empty() )
                bad = fmt( "; first: %s %g, not %g", b->key( b->id( c.m_m, c.m_to, k ) ).c_str(), got, want );
        }
    }
    check( exact == total, "a user preset saved from one lane or voice loads into another, knob for knob",
           fmt( "%d of %d%s", exact, total, bad.c_str() ) );
    check( leftAlone == leaves, "and leaves the knobs a preset leaves alone", fmt( "%d of %d", leftAlone, leaves ) );
}

/**
 * The knobs from track to track (25.12.2026): in the plugin the engine writes a track's settings on the knobs and the next
 * track is composed from them. Composed so or from fresh knobs, a track sets the same -- the presets' loudness trims stood
 * on the level knobs until then and added up from one track to the next, the bass 54 dB off after eleven. The deck adds
 * them now (Deck::played): the voice plays with its preset's trim, the level knob stays where the mix has it, and a preset
 * put on by hand brings its own until the next track. And a percussion preset sets only what its group names: the lane's
 * own low cut and noise stay (the toms carried the closed hat's).
 */
void testComposeAgain()
{
    section( "the knobs from track to track" );
    auto                 fresh = std::make_unique<ParamStore>(), shown = std::make_unique<ParamStore>();
    int                  differ = 0, settings = 0, levels = 0;
    std::string          first;
    std::map<int, float> last;
    for ( uint64_t seed = 1; seed <= 10; ++seed )
    {
        auto start = []( const Score &s )
        {
            std::map<int, float> m;
            for ( const KnobSet &k : s.m_knobs )
                if ( k.m_beat <= 1e-9 ) m[k.m_param] = k.m_value;
            return m;
        };
        const Score a = composeTrack( *fresh, seed, TrackRequest{} ), b = composeTrack( *shown, seed, TrackRequest{} );
        const std::map<int, float> ka = start( a ), kb = start( b );
        bool                       same = ka.size() == kb.size() && a.m_notes.size() == b.m_notes.size() &&
                                          a.m_gestures.size() == b.m_gestures.size();
        for ( const auto &[id, v] : ka )
        {
            ++settings;
            const auto it = kb.find( id );
            if ( it != kb.end() && std::fabs( it->second - v ) <= 1e-4f * ( 1.0f + std::fabs( v ) ) ) continue;
            same = false;
            if ( first.empty() )
                first = fmt( "; first: seed %d, %s", static_cast<int>( seed ), fresh->key( id ).c_str() );
        }
        for ( const SoundPick &s : a.m_sounds )
        {
            const ModuleE m = static_cast<ModuleE>( s.m_module );
            levels += m != ModuleE::CLOUD && ka.count( fresh->id( m, s.m_instance, presetLevel( m ) ) ) != 0;
        }
        differ += same ? 0 : 1;
        for ( const auto &[id, v] : kb ) shown->set( id, v );
    }
    check( differ == 0, "a track composed after others sets the same as one composed from fresh knobs",
           fmt( "%d of 10 tracks differ, %d settings compared%s", differ, settings, first.c_str() ) );
    check( levels == 0, "no preset's loudness on a level knob", fmt( "%d of them", levels ) );

    const Score s = composeTrack( *fresh, 4, TrackRequest{} );
    auto        e = std::make_unique<Engine>();
    e->prepare( 48000.0, 256 );
    e->load( s );
    std::vector<float> L( 256 ), R( 256 );
    e->process( L.data(), R.data(), 256 );
    int         right = 0, kept = 0, picks = 0;
    std::string off;
    for ( const SoundPick &k : s.m_sounds )
    {
        const ModuleE m = static_cast<ModuleE>( k.m_module );
        const int     id = e->params().id( m, k.m_instance, presetLevel( m ) );
        const float   trim =
            factoryPresets( m, m == ModuleE::PERC ? 0 : k.m_instance )[static_cast<size_t>( k.m_preset )].m_trimDb;
        e->setPresetTrim( id, 0.0f );
        const float without = e->played( id );
        e->setPresetTrim( id, std::numeric_limits<float>::quiet_NaN() );
        const float with = e->played( id );
        const bool  shut = without <= e->params().desc( id ).m_minValue;
        ++picks;
        right += std::fabs( with - without - ( shut ? 0.0f : trim ) ) < 0.01f;
        kept += m == ModuleE::CLOUD || e->params().get( id ) == e->params().defaultValue( id );
        if ( off.empty() && std::fabs( with - without - ( shut ? 0.0f : trim ) ) >= 0.01f )
            off = fmt( "; first: %s %+.1f, not %+.1f dB", e->params().key( id ).c_str(), with - without, trim );
    }
    check( picks > 20 && right == picks && kept == picks,
           "every voice plays with its preset's trim, its level knob where it was",
           fmt( "%d voices, %d right, %d knobs untouched%s", picks, right, kept, off.c_str() ) );
    // A preset put on by hand: its own trim, until the next track.
    const int   lead = e->params().id( ModuleE::POLY, 0, poly::LEVEL );
    const float own = e->played( lead );
    e->setPresetTrim( lead, 3.0f );
    const float byHand = e->played( lead );
    e->load( composeTrack( *fresh, 5, TrackRequest{} ) );
    e->process( L.data(), R.data(), 256 );
    check( std::fabs( byHand - e->params().get( lead ) - 3.0f ) < 0.01f && std::isnan( e->presetTrim( lead ) ),
           "a preset put on by hand brings its own, until the next track",
           fmt( "the lead at %.1f dB with its own, %.1f with +3", own, byHand ) );
    // A set an older version saved: the levels the trims had piled up on go back, one set without a sound stays.
    const std::string body = "seed=4\nparam bass.cutoff=300\nparam bass.level=-40\nparam lead.level=-20\n";
    SetFile           sf;
    ParamStore        old, now;
    const int         bassLevel = old.id( ModuleE::BASS, 0, synth::LEVEL );
    const bool        read =
        loadSetText( "# Parhelion set\n" + body, sf, old ) && loadSetText( "# Parhelion set 2\n" + body, sf, now );
    check( read && old.get( bassLevel ) == old.defaultValue( bassLevel ) && old.get( lead ) == -20.0f &&
               now.get( bassLevel ) == -40.0f && now.get( lead ) == -20.0f,
           "an older version's set is healed as it is read, a new one taken as it is",
           fmt( "the bass at %.0f and %.0f dB", static_cast<double>( old.get( bassLevel ) ),
                static_cast<double>( now.get( bassLevel ) ) ) );
    // The kit: a preset leaves what it does not name to the lane. (A free draw names the whole voice but its tuning, a place
    // of the old grid what its group names.)
    int         named = 0, astray = 0;
    std::string where;
    const auto &kit = factoryPresets( ModuleE::PERC, 0 );
    for ( size_t i = 0; i < kit.size(); i += 64 )
    {
        const int  lane = laneOf( &kit[i] );
        ParamStore def;
        for ( const auto &[k, v] : presetKnobs( ModuleE::PERC, lane, kit[i] ) )
        {
            const bool own2 = std::find_if( kit[i].m_values.begin(), kit[i].m_values.end(),
                                            [k]( const auto &x ) { return x.first == k; } ) != kit[i].m_values.end();
            named += own2;
            if ( own2 || v == def.defaultValue( def.id( ModuleE::PERC, lane, k ) ) ) continue;
            if ( astray++ == 0 ) where = "; first: " + kit[i].m_group;
        }
    }
    check( astray == 0 && named < static_cast<int>( kit.size() / 64 ) * ParamStore::moduleCount( ModuleE::PERC ),
           "a percussion preset leaves what it does not name to its lane",
           fmt( "%d knobs named by %zu groups, %d astray%s", named, kit.size() / 64, astray, where.c_str() ) );
}

/**
 * The Quest's quality on the synths' presets (Phase 7): fewer unison oscillators and voices, and the filter models with
 * fewer Newton steps (Deck::setQuest). Every 32nd preset of the six polyphonic voices, the mid-bass and the 303 played at
 * both qualities: finite, and as loud at the Quest's as at the desktop's.
 */
void testQuestSounds()
{
    section( "the synths' presets at the Quest's quality" );
    const DenormalGuard guard;
    struct Job
    {
        int    m_bank, m_preset;
        double m_desk, m_quest;
    };
    std::vector<Job> jobs;
    for ( int bi = 0; bi < PresetBanks; ++bi )
    {
        const ModuleE m = Banks[bi].m_module;
        if ( m != ModuleE::POLY && m != ModuleE::BASS && m != ModuleE::ACID ) continue;
        const int size = static_cast<int>( factoryPresets( m, Banks[bi].m_instance ).size() );
        for ( int i = bi % 32; i < size; i += 32 ) jobs.push_back( { bi, i, 0.0, 0.0 } );
    }
    for ( const BankId &b : Banks ) (void)factoryPresets( b.m_module, b.m_instance );
    std::atomic<size_t> next{ 0 };
    auto                work = [&]()
    {
        const DenormalGuard g;
        for ( size_t k = next++; k < jobs.size(); k = next++ )
        {
            Job               &j = jobs[k];
            const BankId      &b = Banks[j.m_bank];
            const SoundPreset *sp = &factoryPresets( b.m_module, b.m_instance )[static_cast<size_t>( j.m_preset )];
            const int          lane = b.m_module == ModuleE::PERC ? laneOf( sp ) : 0;
            j.m_desk = bankLoudness( b, sp, false, nullptr, lane );
            j.m_quest = bankLoudness( b, sp, true, nullptr, lane );
        }
    };
    std::vector<std::thread> pool;
    const unsigned           n = std::max( 1u, std::min( 16u, std::thread::hardware_concurrency() ) );
    for ( unsigned k = 0; k < n; ++k ) pool.emplace_back( work );
    for ( std::thread &th : pool ) th.join();
    int         finite = 0, off = 0;
    double      worst = 0.0, sum = 0.0;
    std::string worstName;
    for ( const Job &j : jobs )
    {
        if ( !std::isfinite( j.m_quest ) || j.m_quest < -70.0 ) continue;
        ++finite;
        const double d = j.m_quest - j.m_desk;
        sum += std::fabs( d );
        off += std::fabs( d ) > 3.0;
        if ( std::fabs( d ) > std::fabs( worst ) )
        {
            worst = d;
            const SoundPreset &sp = factoryPresets( Banks[j.m_bank].m_module,
                                                    Banks[j.m_bank].m_instance )[static_cast<size_t>( j.m_preset )];
            worstName = fmt( "%s/%s", sp.m_group.c_str(), sp.m_name.c_str() );
        }
    }
    check( finite == static_cast<int>( jobs.size() ), "every one finite and audible at the Quest's quality",
           fmt( "%d of %zu", finite, jobs.size() ) );
    // (Until 27.12.2026 no sound might differ by more than 3 dB. A short pluck of three oscillators in place of seven is as
    // loud as their phases happen to add up; with 12 288 sounds of their own instead of the grid's a few lie outside.)
    check( sum <= 0.5 * finite && off * 50 <= finite && std::fabs( worst ) <= 6.0, "as loud as at the desktop's",
           fmt( "mean |difference| %.2f dB, %d of %d over 3 dB, largest %+.2f dB (%s)", sum / std::max( 1, finite ),
                off, finite, worst, worstName.c_str() ) );
}

/**
 * The opening (01.10.2026; the user: his mix "begann ... wieder mit einer Solo-Kick"): the kick never alone -- where it
 * enters, the closed hat plays with it (the references: where the kick plays in the first eight bars, the hats play with
 * it; the kick alone in 1 of 30) --, in tracks of every style and in mixes; a mix's first track may open without the
 * kick (on its atmosphere, nothing is mixed into it), every later one opens with it (its DJ intro).
 */
void testOpening()
{
    section( "the opening: never the kick alone" );
    auto p = std::make_unique<ParamStore>();
    // The first block of a deck's score (from @p from) with the kick on: does the closed hat play there too?
    auto kickWithHats = []( const Score &s, double from, double to )
    {
        for ( const LayerBlock &b : s.m_layers )
        {
            if ( b.m_beat < from - 1e-6 || b.m_beat >= to ) continue;
            if ( b.at( LayerE::KICK ) == LayerStateE::ON ) return b.at( LayerE::CLOSED_HAT ) != LayerStateE::OFF;
        }
        return true;
    };
    int tracks = 0, withHats = 0;
    for ( const char *style : { "Uplifting", "Progressive", "Dream House", "Acid", "Deep" } )
    {
        p->parseText( std::string( "compose.style=" ) + style );
        for ( uint64_t seed = 1; seed <= 6; ++seed )
        {
            const Score s = composeTrack( *p, seed );
            ++tracks;
            withHats += kickWithHats( s, 0.0, s.m_lengthBeats );
        }
    }
    check( withHats == tracks, "a track's kick enters with the closed hat",
           fmt( "%d of %d tracks", withHats, tracks ) );
    p->resetDefaults();
    int mixes = 0, mixHats = 0, openers = 0, kickless = 0, later = 0, laterKick = 0;
    for ( uint64_t seed = 101; seed <= 112; ++seed )
    {
        SetInfo        si;
        const SetScore set = composeSet( *p, seed, 12.0, nullptr, &si );
        ++mixes;
        bool ok = true;
        for ( size_t i = 0; i < si.m_tracks.size(); ++i )
        {
            const SetTrack &tr = si.m_tracks[i];
            const Score    &deck = set.m_decks[static_cast<size_t>( tr.m_deck )];
            ok = ok && kickWithHats( deck, tr.m_start, tr.m_end );
            // Its first block: the kick there or not.
            bool kickFirst = false;
            for ( const LayerBlock &b : deck.m_layers )
                if ( std::fabs( b.m_beat - tr.m_start ) < 1e-6 ) kickFirst = b.at( LayerE::KICK ) == LayerStateE::ON;
            if ( i == 0 )
            {
                ++openers;
                kickless += !kickFirst;
            }
            else
            {
                ++later;
                laterKick += kickFirst;
            }
        }
        mixHats += ok;
    }
    check( mixHats == mixes, "a mix's tracks: the kick enters with the closed hat",
           fmt( "%d of %d mixes", mixHats, mixes ) );
    check( kickless >= 1 && laterKick == later,
           "a mix's first track may open on its atmosphere, every later one opens with its kick",
           fmt( "first tracks without the kick %d of %d, later tracks with it %d of %d", kickless, openers, laterKick,
                later ) );
}

/**
 * The form (25.12.2026, measured on 155 transcribed trance pieces): the opening stands on the tonic up to the first break in
 * most tracks and the loop comes after it, the loop's chords lie over their bars in different shapes and at two speeds, and
 * no voice carries one bar from the first to the last: the 303 has a second riff, the bass a second form.
 */
void testForm()
{
    section( "the form: what opens, what comes back, what is new" );
    int           tracks = 0, homes = 0, homeBad = 0, slow = 0, uplifting = 0, moves = 0;
    std::set<int> shapes;
    for ( int st = 0; st < static_cast<int>( StyleE::COUNT ); ++st )
    {
        const StyleProfile &prof = styleProfile( static_cast<StyleE>( st ) );
        if ( prof.m_barsPerChord >= 16 ) continue;
        for ( uint64_t seed = 1; seed <= 16; ++seed )
        {
            Rng r;
            r.seed( seed );
            int key, scale;
            drawKey( prof, r, key, scale );
            const Plan    plan = planTrack( prof, 256, seed );
            const Harmony h = composeHarmony( plan, prof, key, scale, seed * 11 );
            ++tracks;
            shapes.insert( h.m_shape );
            if ( st == static_cast<int>( StyleE::UPLIFTING ) )
            {
                ++uplifting;
                slow += h.m_unit > prof.m_barsPerChord;
            }
            if ( h.m_openBar <= 0 ) continue;
            ++homes;
            // The bass in the opening: one tone, but for the loop's last chord at the end of every sixteen bars.
            for ( int bar = 0; bar < h.m_openBar; ++bar ) homeBad += bar % 16 < 14 && h.bassPc( bar ) != h.bassPc( 0 );
            bool moved = false;
            for ( int bar = h.m_openBar; bar < plan.m_bars; ++bar ) moved = moved || h.bassPc( bar ) != h.bassPc( 0 );
            moves += moved;
        }
    }
    check( homes >= tracks / 3 && homes < tracks && homeBad == 0 && moves == homes,
           "the opening stands on the tonic in many tracks, and the loop comes after it",
           fmt( "%d of %d tracks, %d bars elsewhere, %d move on", homes, tracks, homeBad, moves ) );
    check( shapes.size() >= 5, "the loop's chords lie over its bars in different shapes",
           fmt( "%zu of %d", shapes.size(), LoopShapes ) );
    check( slow >= uplifting / 4 && slow < uplifting, "an Uplifting loop holds its chords for a bar or for two",
           fmt( "%d of %d for two", slow, uplifting ) );
    // The rhythms of a part's bars that are played four times at least.
    auto rhythms = []( const Score &s, PartE part )
    {
        std::map<int, int> bars;
        for ( const NoteEvent &n : s.m_notes )
            if ( n.m_part == part )
                bars[static_cast<int>( n.m_beat / 4.0 )] |=
                    1 << ( static_cast<int>( std::lround( std::fmod( n.m_beat, 4.0 ) * 4.0 ) ) & 15 );
        std::map<int, int> counts;
        for ( const auto &[bar, mask] : bars ) ++counts[mask];
        int often = 0;
        for ( const auto &[mask, n] : counts ) often += n >= 4;
        return often;
    };
    auto p = std::make_unique<ParamStore>();
    int  riffs = 0, basses = 0;
    for ( uint64_t seed = 1; seed <= 8; ++seed )
    {
        p->parseText( "compose.style=Acid" );
        riffs += rhythms( composeTrack( *p, seed ), PartE::ACID ) >= 2;
        p->parseText( "compose.style=Uplifting" );
        basses += rhythms( composeTrack( *p, seed ), PartE::BASS ) >= 2;
    }
    check( riffs >= 3, "the 303 has a second riff in many acid tracks", fmt( "%d of 8", riffs ) );
    check( basses >= 5, "the bass has more than one bar in most tracks", fmt( "%d of 8", basses ) );
    // The ways into a drop (ApproachE, 25.12.2026): every one occurs, and each sounds like what it is called.
    int         kinds[Approaches] = {}, wrong[Approaches] = {};
    std::string first;
    for ( const char *style : { "Uplifting", "Progressive", "Dream House", "Acid", "Deep" } )
        for ( uint64_t seed = 1; seed <= 24; ++seed )
        {
            p->parseText( std::string( "compose.style=" ) + style );
            TrackInfo   info;
            const Score s = composeTrack( *p, seed, {}, nullptr, "", &info );
            if ( info.m_beatless ) continue;
            for ( size_t i = 0; i + 1 < s.m_sections.size(); ++i )
            {
                if ( s.m_sections[i + 1].m_kind != SectionKindE::DROP ) continue;
                if ( s.m_sections[i].m_kind != SectionKindE::BUILD && s.m_sections[i].m_kind != SectionKindE::BREAK )
                    continue;
                const int    way = static_cast<int>( info.m_approaches[i] );
                const double end = s.m_sections[i + 1].m_beat;
                auto         count = [&]( PartE part, double from, double to, int pitch = -1 )
                {
                    int n = 0;
                    for ( const NoteEvent &e : s.m_notes )
                        n += e.m_part == part && e.m_beat >= from - 1e-9 && e.m_beat < to - 1e-9 &&
                             ( pitch < 0 || e.m_pitch == pitch );
                    return n;
                };
                int snares = 0;
                for ( const NoteEvent &e : s.m_notes )
                    snares += e.m_pitch == 38 && e.m_part >= PartE::PERC1 && e.m_part <= PartE::PERC12 &&
                              e.m_beat >= end - 8.0 && e.m_beat < end - 1e-9;
                const bool build = s.m_sections[i].m_kind == SectionKindE::BUILD;
                const int  kicks = count( PartE::KICK, end - 8.0, end );
                ++kinds[way];
                bool ok = true;
                switch ( static_cast<ApproachE>( way ) )
                {
                case ApproachE::ROLL: ok = snares >= 8 && kicks <= 8; break;
                case ApproachE::KICK_ROLL: ok = snares >= 8 && kicks >= 10; break;
                case ApproachE::SWEEP:
                    ok = snares == 0 && ( !build || count( PartE::KICK, end - 32.0, end ) == 1 );
                    break;
                case ApproachE::SPIN: ok = snares >= 8; break;
                case ApproachE::TRICK: ok = build && count( PartE::KICK, end - 32.0, end ) <= 2 && snares >= 8; break;
                default: ok = false; break;
                }
                wrong[way] += !ok;
                if ( !ok && first.empty() )
                    first = fmt( "; first %s, seed %d, bar %.0f: %s, %d snares, %d kicks", style,
                                 static_cast<int>( seed ), end / 4.0 + 1.0, ApproachNames[way], snares, kicks );
            }
        }
    bool        every = true;
    int         off = 0;
    std::string text;
    for ( int a = 0; a < Approaches; ++a )
    {
        every = every && kinds[a] >= 3;
        off += wrong[a];
        text += fmt( "%s%s %d", a ? ", " : "", ApproachNames[a], kinds[a] );
    }
    check( every, "a drop is reached in five ways", text );
    check( off == 0, "and each of them plays what it is called",
           fmt( "%d roll, %d kick roll, %d sweep, %d riff, %d false arrival wrong", wrong[0], wrong[1], wrong[2],
                wrong[3], wrong[4] ) +
               first );
}

/**
 * The performer's "Breakdown now" and "Drop now" (Phase 6, planTrackRewritten): from an 8-bar line the plan turns to a
 * breakdown (its build, a drop) or to a drop at once -- the vacuum in the bar before it --, the whole a multiple of 32
 * bars; and every note before the line is what it was (the drums, the bass, the pad, the pluck, the arp: the voices
 * whose notes do not reach ahead -- the lead's second motif and the riser do), before a drop at once up to its eight
 * bars of approach (the harmony's turnaround VI-VII-i before every drop, PLAN 6.5: the drop arrives prepared).
 */
void testRewrite()
{
    section( "breakdown now, drop now" );
    auto p = std::make_unique<ParamStore>();
    p->parseText( "compose.style=Uplifting" );
    int         shaped = 0, kept = 0, total = 0;
    std::string bad;
    for ( uint64_t seed : { 3ull, 8ull } )
    {
        const Score base = composeTrack( *p, seed );
        for ( SectionKindE kind : { SectionKindE::BREAKDOWN, SectionKindE::DROP } )
        {
            const int    bar = 64;
            TrackRequest req;
            req.m_rewriteBar = bar;
            req.m_rewriteKind = kind;
            const Score re = composeTrack( *p, seed, req );
            ++total;
            // The form from the line on.
            int at = -1;
            for ( size_t i = 0; i < re.m_sections.size(); ++i )
                if ( re.m_sections[i].m_beat == 4.0 * bar ) at = static_cast<int>( i );
            bool ok = at >= 0 && re.m_sections[static_cast<size_t>( at )].m_kind == kind &&
                      static_cast<int>( re.m_lengthBeats / 4.0 ) % 32 == 0;
            if ( ok && kind == SectionKindE::BREAKDOWN )
                ok = static_cast<size_t>( at ) + 2 < re.m_sections.size() &&
                     re.m_sections[static_cast<size_t>( at ) + 1].m_kind == SectionKindE::BUILD &&
                     re.m_sections[static_cast<size_t>( at ) + 2].m_kind == SectionKindE::DROP;
            if ( ok && kind == SectionKindE::DROP )
            {
                bool quiet = true;   // the vacuum: no kick on the bar's last beat before the drop
                for ( const NoteEvent &n : re.m_notes )
                    if ( n.m_part == PartE::KICK && n.m_beat >= 4.0 * bar - 1.0 && n.m_beat < 4.0 * bar ) quiet = false;
                ok = quiet;
            }
            shaped += ok;
            // The notes before the line (and its last beat, the vacuum's).
            const double upTo = kind == SectionKindE::DROP ? 4.0 * ( bar - 8 ) : 4.0 * bar - 4.0;
            auto         before = [&]( const Score &s )
            {
                std::vector<std::tuple<double, int, int, float>> out;
                for ( const NoteEvent &n : s.m_notes )
                {
                    if ( n.m_beat >= upTo ) continue;
                    if ( n.m_part == PartE::LEAD || n.m_part == PartE::COUNTER || n.m_part == PartE::PIANO ||
                         n.m_part == PartE::STRINGS || n.m_part == PartE::CHOIR || n.m_part == PartE::BRASS ||
                         n.m_part == PartE::TIMPANI || n.m_part == PartE::FX )
                        continue;
                    out.push_back( { n.m_beat, static_cast<int>( n.m_part ), n.m_pitch, n.m_velocity } );
                }
                return out;
            };
            const bool same = before( base ) == before( re );
            kept += same;
            if ( !ok || !same )
                bad +=
                    fmt( " seed %llu %s:%s%s", static_cast<unsigned long long>( seed ),
                         kind == SectionKindE::DROP ? "drop" : "breakdown", ok ? "" : " form", same ? "" : " notes" );
        }
    }
    check( shaped == total,
           "from the line: the breakdown with its build and drop, or the drop at once after its vacuum",
           fmt( "%d of %d%s", shaped, total, bad.c_str() ) );
    check( kept == total, "every note before the line as it was (before a drop at once: before its approach)",
           fmt( "%d of %d", kept, total ) );
    // A second "now" keeps the first (Phase 7, TrackRequest::earlier): a breakdown from bar 48, then from bar 96, in the
    // drop it led to, another -- the first breakdown stays, and every note before the second line is the first
    // rewrite's.
    int         chained = 0, chainKept = 0;
    std::string chainBad;
    for ( uint64_t seed : { 3ull, 8ull } )
    {
        TrackRequest one;
        one.m_rewriteBar = 48;
        one.m_rewriteKind = SectionKindE::BREAKDOWN;
        const Score  first = composeTrack( *p, seed, one );
        TrackRequest two;
        two.m_rewriteBar = 96;
        two.m_rewriteKind = SectionKindE::BREAKDOWN;
        two.m_earlier = { { 48, SectionKindE::BREAKDOWN } };
        const Score second = composeTrack( *p, seed, two );
        auto        kindAt = []( const Score &s, int bar )
        {
            for ( const Section &x : s.m_sections )
                if ( x.m_beat == 4.0 * bar ) return static_cast<int>( x.m_kind );
            return -1;
        };
        const int  k48 = kindAt( second, 48 ), k96 = kindAt( second, 96 );
        const bool shape =
            k48 == static_cast<int>( SectionKindE::BREAKDOWN ) &&
            ( k96 == static_cast<int>( SectionKindE::BREAKDOWN ) || k96 == static_cast<int>( SectionKindE::BREAK ) ) &&
            kindAt( first, 88 ) == static_cast<int>( SectionKindE::DROP );
        chained += shape;
        auto upTo = []( const Score &s )
        {
            std::vector<std::tuple<double, int, int, float>> out;
            for ( const NoteEvent &n : s.m_notes )
            {
                if ( n.m_beat >= 4.0 * 96 - 4.0 ) continue;
                if ( n.m_part == PartE::LEAD || n.m_part == PartE::COUNTER || n.m_part == PartE::PIANO ||
                     n.m_part == PartE::STRINGS || n.m_part == PartE::CHOIR || n.m_part == PartE::BRASS ||
                     n.m_part == PartE::TIMPANI || n.m_part == PartE::FX )
                    continue;
                out.push_back( { n.m_beat, static_cast<int>( n.m_part ), n.m_pitch, n.m_velocity } );
            }
            return out;
        };
        const bool same = upTo( first ) == upTo( second );
        chainKept += same;
        if ( !shape || !same )
            chainBad += fmt( " seed %llu:%s%s", static_cast<unsigned long long>( seed ), shape ? "" : " form",
                             same ? "" : " notes" );
    }
    check( chained == 2 && chainKept == 2,
           "a second now keeps the first: its breakdown, and every note before the second line",
           fmt( "%d and %d of 2%s", chained, chainKept, chainBad.c_str() ) );
}

/**
 * The handover (Phase 7, Handover.h): the performer's "now" on the Quest without a gap -- the rewritten track in a second
 * engine, sought four bars back and rendered up to where the first one plays, then faded over. A worker thread does the
 * pre-roll while this thread plays the audio thread's part at about five times real time. After the fade the output is
 * the second engine's, bit for bit as if it had played from its seek alone (the handover does not touch its timeline);
 * before it the first engine's, untouched; the fade begins on a beat and before the first note the two scores play
 * differently, nothing clicks, the level does not dip (the two engines' free-running phases are not the same, Handover.h),
 * and after it the music is as loud as the first engine's would have been.
 */
void testHandover()
{
    section( "the handover to a rewritten track" );
    auto p = std::make_unique<ParamStore>();
    p->parseText( "compose.style=Uplifting" );
    const uint64_t seed = 3;
    const int      bar = 72;
    const Score    base = composeTrack( *p, seed );
    TrackRequest   req;
    req.m_rewriteBar = bar;
    req.m_rewriteKind = SectionKindE::BREAKDOWN;
    const Score  re = composeTrack( *p, seed, req );
    const double fs = 48000.0;
    const int    block = 256;
    auto         make = [&]( const Score &s )
    {
        auto e = std::make_unique<Engine>();
        e->params().copyValuesFrom( *p );
        e->setLive( true );
        e->prepare( fs, block );
        e->load( s );
        return e;
    };
    auto     a = make( base ), b = make( re ), alone = make( base ), ref = make( re );
    Handover h;
    h.prepare( block );
    std::vector<float> L( block ), R( block );
    // The first engine plays to bar 60; the second is sought four bars back from there.
    const int64_t bar60 = static_cast<int64_t>( std::llround( base.m_tempo.secondsAt( 4.0 * 60 ) * fs ) );
    while ( a->samplePosition() < bar60 )
    {
        h.process( *a, *b, L.data(), R.data(), block );
        alone->process( L.data(), R.data(), block );
    }
    const int64_t start = a->samplePosition();
    const double  seekBeat = 4.0 * 56;
    b->seek( seekBeat );
    ref->seek( seekBeat );
    const double  diff = firstDifference( base, re, seekBeat );
    const int64_t deadline =
        static_cast<int64_t>( std::llround( base.m_tempo.secondsAt( std::min( diff, 4.0 * bar ) ) * fs ) ) -
        Handover::Fade;
    std::atomic<bool> done{ false }, ok{ false };
    const auto        nextBeat = [&]( int64_t s )
    {
        const double beat = std::ceil( base.m_tempo.beatAt( static_cast<double>( s ) / fs ) - 1e-9 );
        return static_cast<int64_t>( std::llround( base.m_tempo.secondsAt( beat ) * fs ) );
    };
    std::thread worker(
        [&]
        {
            ok = h.handOver( *b, deadline, {}, nextBeat );
            done = true;
        } );
    // The audio thread's part, paced: its blocks and those of the first engine alone, which it should match until the fade.
    std::vector<float> out, lone;
    bool               switched = false;
    Engine            *front = a.get();
    Engine            *back = b.get();
    const int64_t      end = start + static_cast<int64_t>( 30.0 * fs );
    while ( front->samplePosition() < end )
    {
        if ( h.process( *front, *back, L.data(), R.data(), block ) )
        {
            std::swap( front, back );
            switched = true;
        }
        out.insert( out.end(), L.begin(), L.end() );
        alone->process( L.data(), R.data(), block );
        lone.insert( lone.end(), L.begin(), L.end() );
        if ( !done ) std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
    }
    worker.join();
    const int64_t switchedAt = switched ? h.lastTaken() : -1;
    check( ok && switchedAt >= 0 && switchedAt <= deadline &&
               std::fabs( base.m_tempo.beatAt( switchedAt / fs ) -
                          std::round( base.m_tempo.beatAt( switchedAt / fs ) ) ) < 1e-4,
           "the second engine took over on a beat, before the scores differ",
           fmt( "at %.3f s of the track (beat %.3f), the first difference at bar %.2f, deadline %.2f s",
                switchedAt / fs, base.m_tempo.beatAt( switchedAt / fs ), diff / 4.0, deadline / fs ) );
    if ( switchedAt < 0 ) return;
    // After the fade: the second engine's own render from its seek, bit for bit.
    std::vector<float> want;
    while ( ref->samplePosition() < start )
        ref->process( L.data(), R.data(), std::min<int>( block, static_cast<int>( start - ref->samplePosition() ) ) );
    const size_t fadeEnd = static_cast<size_t>( switchedAt - start ) + Handover::Fade;
    int64_t      pos = start;
    while ( pos < end )
    {
        ref->process( L.data(), R.data(), block );
        want.insert( want.end(), L.begin(), L.end() );
        pos += block;
    }
    size_t same = 0, compared = 0;
    for ( size_t i = fadeEnd; i < out.size() && i < want.size(); ++i, ++compared ) same += out[i] == want[i];
    check( compared > 0 && same == compared, "after the fade: the second engine as it plays alone, bit for bit",
           fmt( "%zu of %zu samples", same, compared ) );
    // During the fade and before it: the first engine's music. The largest step from one sample to the next round the
    // fade against the largest the first engine alone makes there, and the difference to it.
    const size_t f0 = static_cast<size_t>( switchedAt - start );
    const size_t w0 = f0 > 4800 ? f0 - 4800 : 0, w1 = std::min( out.size(), f0 + 4800 + Handover::Fade );
    float        stepOut = 0.0f, stepLone = 0.0f;
    for ( size_t i = w0 + 1; i < w1; ++i )
    {
        stepOut = std::max( stepOut, std::fabs( out[i] - out[i - 1] ) );
        stepLone = std::max( stepLone, std::fabs( lone[i] - lone[i - 1] ) );
    }
    check( stepOut <= 1.25f * stepLone + 1e-3f, "no click: the largest step round the fade as the first engine's own",
           fmt( "%.4f against %.4f", stepOut, stepLone ) );
    // The level through the fade, 2.7 ms windows, against the quieter of the two engines alone there.
    const auto rms = []( const std::vector<float> &x, size_t from, size_t n )
    {
        double s = 0.0;
        for ( size_t i = from; i < from + n && i < x.size(); ++i ) s += static_cast<double>( x[i] ) * x[i];
        return std::sqrt( s / static_cast<double>( n ) ) + 1e-12;
    };
    double dip = 0.0;
    for ( size_t i = f0; i + 128 <= f0 + Handover::Fade && i + 128 <= out.size(); i += 128 )
        dip = std::min(
            dip, 20.0 * std::log10( rms( out, i, 128 ) / std::min( rms( lone, i, 128 ), rms( want, i, 128 ) ) ) );
    check( dip > -3.0, "no hole: through the fade the level stays with the two engines'",
           fmt( "at most %.2f dB under the quieter", dip ) );
    // After it, until the rewrite: the same music, as loud (what the second lacks: notes held from before its seek).
    const size_t after = f0 + Handover::Fade;
    const size_t span = std::min<size_t>( static_cast<size_t>( 2.0 * fs ), out.size() - after );
    const double lvl = 20.0 * std::log10( rms( out, after, span ) / rms( lone, after, span ) );
    check( std::fabs( lvl ) < 0.5, "after it as loud as the first engine would have been",
           fmt( "%+.2f dB over 2 s", lvl ) );
    // Before the handover began: the first engine, untouched.
    size_t before = 0;
    for ( size_t i = 0; i < f0; ++i ) before += out[i] == lone[i];
    check( before == f0, "until it the first engine as it plays alone", fmt( "%zu of %zu samples", before, f0 ) );
}

/**
 * The sub-genres (PLAN 6.7, Phase 4c): each profile brings its own voice -- Acid the 303 with its four curves rising
 * to the filter's peaks, Deep the pad drifting and the granular cloud, Dream House the piano, Uplifting the orchestra
 * in some tracks -- and a morph between two profiles lands between them.
 */
void testSubGenres()
{
    section( "the sub-genres" );
    auto p = std::make_unique<ParamStore>();
    auto gesturesOn = [&]( const Score &sc, ModuleE m, int param )
    {
        const int id = p->id( m, 0, param );
        int       n = 0;
        for ( const Gesture &g : sc.m_gestures ) n += g.m_param == id;
        return n;
    };
    auto knobOf = [&]( const Score &sc, ModuleE m, int param, float &value )
    {
        const int id = p->id( m, 0, param );
        for ( const KnobSet &k : sc.m_knobs )
            if ( k.m_param == id )
            {
                value = k.m_value;
                return true;
            }
        return false;
    };
    {
        p->parseText( "compose.style=Acid" );
        const Score sc = composeTrack( *p, 3 );
        int         acid = 0;
        for ( const NoteEvent &n : sc.m_notes ) acid += n.m_part == PartE::ACID;
        const int curves = std::min(
            { gesturesOn( sc, ModuleE::ACID, synth::CUTOFF ), gesturesOn( sc, ModuleE::ACID, synth::RESONANCE ),
              gesturesOn( sc, ModuleE::ACID, synth::ENV_AMOUNT ), gesturesOn( sc, ModuleE::ACID, synth::DECAY ) } );
        check( acid > 500 && curves >= 4, "Acid: the 303 plays, its cutoff, resonance, envelope and decay in curves",
               fmt( "%d notes, %d curves each at least", acid, curves ) );
    }
    {
        p->parseText( "compose.style=Deep" );
        const Score sc = composeTrack( *p, 3 );
        float       cloud = -60.0f;
        const bool  has = knobOf( sc, ModuleE::CLOUD, cloud::LEVEL, cloud );
        int         drift = 0;
        for ( const Gesture &g : sc.m_gestures )
            drift += g.m_param == p->id( ModuleE::POLY, static_cast<int>( PolyInstanceE::PAD ), poly::PAN );
        check( has && cloud > -30.0f && drift > 4, "Deep: the granular cloud and the pad drifting",
               fmt( "cloud %.0f dB, %d pan waves", cloud, drift ) );
    }
    {
        p->parseText( "compose.style=Dream House" );
        const Score sc = composeTrack( *p, 3 );
        int         piano = 0, lead = 0;
        for ( const NoteEvent &n : sc.m_notes )
        {
            piano += n.m_part == PartE::PIANO;
            lead += n.m_part == PartE::LEAD;
        }
        check( piano > 50 && lead == 0, "Dream House: the motif on the piano", fmt( "%d piano notes", piano ) );
    }
    {
        p->parseText( "compose.style=Uplifting" );
        int with = 0;
        for ( uint64_t seed = 1; seed <= 8; ++seed )
        {
            const Score sc = composeTrack( *p, seed );
            bool        o = false;
            for ( const NoteEvent &n : sc.m_notes ) o = o || n.m_part == PartE::STRINGS;
            with += o;
        }
        check( with >= 2 && with <= 7, "Uplifting: the orchestra in some tracks (Cinematic), not in all",
               fmt( "%d of 8", with ) );
    }
    {
        const StyleProfile  m = morphProfile( styleProfile( StyleE::UPLIFTING ), styleProfile( StyleE::DEEP ), 0.5f );
        const StyleProfile &a = styleProfile( StyleE::UPLIFTING );
        const StyleProfile &b = styleProfile( StyleE::DEEP );
        const bool          between = ( m.m_bpmLow - a.m_bpmLow ) * ( m.m_bpmLow - b.m_bpmLow ) <= 0.0f &&
                                      ( m.m_gapLu - a.m_gapLu ) * ( m.m_gapLu - b.m_gapLu ) <= 0.0f &&
                                      ( m.m_orchestra - a.m_orchestra ) * ( m.m_orchestra - b.m_orchestra ) <= 0.0f;
        check( between, "a morph lands between its two profiles",
               fmt( "tempo from %.0f, gap %.1f LU", m.m_bpmLow, m.m_gapLu ) );
    }
    p->parseText( "compose.style=Uplifting" );
}

/**
 * The set (PLAN 6.8, Phase 5): tracks alternate between the decks; the tempo moves at most 2 BPM a track; the keys move
 * round the Camelot wheel (the same, a fifth, the relative -- the energy boost and a free choice rare); every incoming
 * track's intro lies over the outgoing end, its bass swap before its groove and no breakdown of it before the swap; the
 * outgoing track gives the low end up where the incoming one takes it; and a blend renders bit for bit at any block size.
 */
void testSet()
{
    section( "the set" );
    auto p = std::make_unique<ParamStore>();
    p->parseText( "set.dramaturgy=Peak; set.journey=Wander" );
    SetInfo        si;
    const SetScore set = composeSet( *p, 5, 70.0, nullptr, &si );
    const size_t   n = si.m_tracks.size();
    check( n >= 8, "a set of seventy minutes has its tracks", fmt( "%zu tracks", n ) );
    int                   alternate = 0, tempoOk = 0, wheel = 0, swapOk = 0, clean = 0, styles = 0;
    std::set<std::string> seen;
    for ( size_t i = 0; i < n; ++i )
    {
        const SetTrack &t = si.m_tracks[i];
        seen.insert( t.m_info.m_style );
        if ( i == 0 ) continue;
        const SetTrack &a = si.m_tracks[i - 1];
        alternate += t.m_deck != a.m_deck;
        tempoOk += std::fabs( t.m_info.m_bpm - a.m_info.m_bpm ) <= 2.0f;
        const int  d = ( ( t.m_info.m_key - a.m_info.m_key ) % 12 + 12 ) % 12;
        const bool am = a.m_info.m_scale != static_cast<int>( ScaleE::IONIAN ),
                   tm = t.m_info.m_scale != static_cast<int>( ScaleE::IONIAN );
        const bool camelot =
            ( am == tm && ( d == 0 || d == 5 || d == 7 ) ) || ( am && !tm && d == 3 ) || ( !am && tm && d == 9 );
        wheel += camelot;
        swapOk += std::fabs( a.m_swapOut - t.m_swapIn ) < 1e-9 && t.m_swapIn > t.m_start && t.m_swapIn < a.m_end &&
                  t.m_start + t.m_info.m_introBars * 4.0 <= a.m_end + 1e-9;
        bool breakdownBefore = false;
        for ( const auto &b : t.m_info.m_breakdowns )
            breakdownBefore = breakdownBefore || t.m_start + b.first * 4.0 < t.m_swapIn;
        clean += !breakdownBefore;
    }
    styles = static_cast<int>( seen.size() );
    const int k = static_cast<int>( n ) - 1;
    check( alternate == k && tempoOk == k, "decks alternate, the tempo moves at most 2 BPM a track" );
    check( wheel >= k * 7 / 10, "the keys move round the Camelot wheel", fmt( "%d of %d transitions", wheel, k ) );
    check( swapOk == k && clean == k,
           "the incoming intro over the outgoing end, one bass swap, no incoming breakdown before it",
           fmt( "%d and %d of %d", swapOk, clean, k ) );
    check( styles >= 2, "with Wander the styles follow the arc", fmt( "%d styles", styles ) );
    // A blend at any block size.
    const double at = set.m_decks[0].m_tempo.secondsAt( si.m_tracks[1].m_swapIn ) - 3.0;
    auto         render = [&]( int block )
    {
        auto e = std::make_unique<Engine>();
        e->params().copyValuesFrom( *p );
        e->prepare( 48000.0, block );
        e->loadSet( set );
        e->seek( set.m_decks[0].m_tempo.beatAt( at ) );
        std::vector<float> out, L( static_cast<size_t>( block ) ), R( static_cast<size_t>( block ) );
        const int          total = static_cast<int>( 6.0 * 48000.0 );
        for ( int done = 0; done < total; done += block )
        {
            const int m = std::min( block, total - done );
            e->process( L.data(), R.data(), m );
            for ( int i = 0; i < m; ++i ) out.push_back( L[static_cast<size_t>( i )] );
        }
        return out;
    };
    const std::vector<float> x = render( 512 ), y = render( 37 );
    size_t                   diff = 0;
    double                   peak = 0.0;
    for ( size_t i = 0; i < x.size(); ++i )
    {
        diff += std::memcmp( &x[i], &y[i], sizeof( float ) ) != 0;
        peak = std::max( peak, static_cast<double>( std::fabs( x[i] ) ) );
    }
    check( diff == 0 && peak > 0.01, "the first bass swap at block sizes 37 and 512, bit for bit",
           fmt( "%zu samples differ, peak %.2f", diff, peak ) );
}

/** @brief A section of the tests, as main() can run it alone. */
struct TestSection
{
    const char           *m_name;   ///< its name, as the command line names it
    std::function<void()> m_fn;     ///< the section
};

/** The keyboard (01.10.2026, Engine::queueLive): with the composer off nothing generated sounds; a played key sounds on
 *  the voice the keyboard plays, from its sample; without live play the keys do nothing. */
void testKeyboard()
{
    section( "keyboard (live)" );
    auto        p = std::make_unique<ParamStore>();
    const Score score = composeTrack( *p, 21 );
    auto        run = [&]( bool live, const char *knobs, bool key )
    {
        auto e = std::make_unique<Engine>();
        e->params().parseText( knobs );
        e->setLive( live );
        e->prepare( 48000.0, 256 );
        e->load( score );
        e->seek( 128.0 );
        std::vector<float> L( 256 ), R( 256 );
        double             sum = 0.0;
        for ( int b = 0; b < 48000 * 4 / 256; ++b )
        {
            if ( key && b == 100 )
                e->queueLive( 17, 60, 110, 0, true );   // middle C on the lead, 17 samples into the block
            if ( key && b == 300 ) e->queueLive( 3, 60, 0, 0, false );
            e->process( L.data(), R.data(), 256 );
            if ( b >= 100 )
                for ( int i = 0; i < 256; ++i )
                    sum += static_cast<double>( L[static_cast<size_t>( i )] ) * L[static_cast<size_t>( i )] +
                           static_cast<double>( R[static_cast<size_t>( i )] ) * R[static_cast<size_t>( i )];
        }
        return sum;
    };
    const double composed = run( true, "", false );
    const double silent = run( true, "perform.composer=0", false );
    const double played = run( true, "perform.composer=0; perform.keyboard_part=4", true );
    const double offline = run( false, "perform.composer=0; perform.keyboard_part=4", true );
    const double plainOffline = run( false, "", false );
    check( silent < 1e-4 * composed, "the composer off: nothing generated sounds",
           fmt( "%.3g of %.3g", silent, composed ) );
    check( played > 1e3 * std::max( silent, 1e-9 ), "a played key sounds on the lead",
           fmt( "energy %.3g, silence %.3g", played, silent ) );
    check( offline == plainOffline,
           "without live play the keyboard and the composer switch do nothing (renders, exports)",
           fmt( "%.6g against %.6g", offline, plainOffline ) );
}

/** MIDI out (02.10.2026, NoteTap.h): in live play every deck writes the composer notes it plays into the tap, each on its
 *  sample inside the block, a poly voice with the sample its gate ends; a muted group's notes are not written, and with
 *  the composer off nothing is. */
void testNoteTap()
{
    section( "MIDI out (note tap)" );
    auto        p = std::make_unique<ParamStore>();
    const Score score = composeTrack( *p, 21 );
    struct Count
    {
        int  m_ons = 0, m_kicks = 0, m_polyOffs = 0, m_polyOns = 0;
        bool m_inBlock = true, m_offsAfter = true;
    };
    auto run = [&]( const char *knobs )
    {
        auto e = std::make_unique<Engine>();
        e->params().parseText( knobs );
        e->setLive( true );
        e->prepare( 48000.0, 256 );
        e->load( score );
        e->seek( 128.0 );
        auto tap = std::make_unique<NoteTap>();
        e->setNoteTap( tap.get() );
        std::vector<float> L( 256 ), R( 256 );
        Count              c;
        for ( int b = 0; b < 48000 * 8 / 256; ++b )
        {
            tap->clear();
            const int64_t s0 = e->samplePosition();
            e->process( L.data(), R.data(), 256 );
            for ( int i = 0; i < tap->m_count; ++i )
            {
                const NoteTap::Note &nt = tap->m_notes[i];
                if ( nt.m_sample < s0 || nt.m_sample >= s0 + 256 ) c.m_inBlock = false;
                if ( nt.m_velocity == 0 ) continue;
                ++c.m_ons;
                if ( nt.m_part == static_cast<uint8_t>( PartE::KICK ) ) ++c.m_kicks;
                if ( polyOf( static_cast<PartE>( nt.m_part ) ) >= 0 )
                {
                    ++c.m_polyOns;
                    if ( nt.m_offSample > nt.m_sample ) ++c.m_polyOffs;
                }
                if ( nt.m_offSample >= 0 && nt.m_offSample <= nt.m_sample ) c.m_offsAfter = false;
            }
        }
        return c;
    };
    const Count all = run( "" );
    const Count noKick = run( "perform.mute_kick=1" );
    const Count off = run( "perform.composer=0" );
    check( all.m_kicks >= 8 && all.m_ons > all.m_kicks, "the composer's notes are tapped, the kick among them",
           fmt( "%d notes, %d kicks, %d of the poly voices", all.m_ons, all.m_kicks, all.m_polyOns ) );
    check( all.m_inBlock && noKick.m_inBlock, "every tapped note lies in the block it was played in" );
    check( all.m_offsAfter && all.m_polyOffs == all.m_polyOns,
           "a note without an off of its own carries one after it (a poly voice: its gate)",
           fmt( "%d of %d", all.m_polyOffs, all.m_polyOns ) );
    check( noKick.m_kicks == 0 && noKick.m_ons > 0, "a muted group's notes are not tapped",
           fmt( "%d kicks of %d", noKick.m_kicks, noKick.m_ons ) );
    check( off.m_ons == 0, "the composer off: nothing tapped", fmt( "%d notes", off.m_ons ) );
}

/** The family jam (02.10.2026, the plugin's Jam.h): a follower's engine plays its pitched parts the jam's transposition
 *  away, note for note, and the kit as written; in the leader's break the rhythm's foundation is out. */
void testJam()
{
    section( "family jam (a follower's engine)" );
    auto        p = std::make_unique<ParamStore>();
    const Score score = composeTrack( *p, 21 );
    struct Got
    {
        std::vector<std::pair<int, int>> m_pitched;   ///< (part, pitch) of every pitched note-on, in order
        std::vector<int>                 m_kit;       ///< the kit's note-on pitches, in order
        int                              m_out = 0;   ///< note-ons of the parts a break takes out
    };
    auto isPitched = []( PartE part )
    {
        return part == PartE::SUB || part == PartE::BASS || part == PartE::ACID || part == PartE::LEAD ||
               part == PartE::COUNTER || part == PartE::PLUCK || part == PartE::ARP || part == PartE::PAD ||
               part == PartE::STAB || part == PartE::PIANO || part == PartE::STRINGS || part == PartE::CHOIR ||
               part == PartE::BRASS || part == PartE::TIMPANI;
    };
    auto isOut = []( PartE part )
    { return part == PartE::KICK || part == PartE::SUB || part == PartE::BASS || part == PartE::ACID; };
    auto run = [&]( int transpose, bool rhythmOut )
    {
        auto e = std::make_unique<Engine>();
        e->setLive( true );
        e->prepare( 48000.0, 256 );
        e->load( score );
        e->seek( 128.0 );
        e->setJam( transpose, 1.0f, rhythmOut );
        auto tap = std::make_unique<NoteTap>();
        e->setNoteTap( tap.get() );
        std::vector<float> L( 256 ), R( 256 );
        Got                g;
        for ( int b = 0; b < 48000 * 8 / 256; ++b )
        {
            tap->clear();
            e->process( L.data(), R.data(), 256 );
            for ( int i = 0; i < tap->m_count; ++i )
            {
                const NoteTap::Note &nt = tap->m_notes[i];
                if ( nt.m_velocity == 0 ) continue;
                const PartE part = static_cast<PartE>( nt.m_part );
                if ( isOut( part ) ) ++g.m_out;
                if ( isPitched( part ) )
                    g.m_pitched.emplace_back( nt.m_part, nt.m_pitch );
                else
                    g.m_kit.push_back( nt.m_pitch );
            }
        }
        return g;
    };
    const Got plain = run( 0, false ), up = run( 3, false ), down = run( -5, false ), brk = run( 0, true );
    bool      shifted = !plain.m_pitched.empty() && up.m_pitched.size() == plain.m_pitched.size() &&
                        down.m_pitched.size() == plain.m_pitched.size();
    for ( size_t i = 0; shifted && i < plain.m_pitched.size(); ++i )
        shifted = up.m_pitched[i].first == plain.m_pitched[i].first &&
                  up.m_pitched[i].second == std::min( 127, plain.m_pitched[i].second + 3 ) &&
                  down.m_pitched[i].second == std::max( 0, plain.m_pitched[i].second - 5 );
    check( shifted, "the pitched parts play the jam's transposition, note for note (+3 and -5)",
           fmt( "%d pitched notes", static_cast<int>( plain.m_pitched.size() ) ) );
    check( up.m_kit == plain.m_kit && !plain.m_kit.empty(), "the kit plays as written",
           fmt( "%d hits", static_cast<int>( plain.m_kit.size() ) ) );
    check( plain.m_out > 0 && brk.m_out == 0, "in the leader's break the rhythm's foundation is out",
           fmt( "%d notes as written, %d in the break", plain.m_out, brk.m_out ) );
}

/** The keyboard's split (02.10.2026): a key that names its target plays that voice, whatever Keyboard Plays says --
 *  with Keyboard Plays off a plain key is silent, a key naming Lead sounds; its release finds it. */
void testKeySplit()
{
    section( "keyboard split (a key names its voice)" );
    auto        p = std::make_unique<ParamStore>();
    const Score score = composeTrack( *p, 21 );
    auto        run = [&]( int target )
    {
        auto e = std::make_unique<Engine>();
        e->params().parseText( "perform.composer=0" );
        e->setLive( true );
        e->prepare( 48000.0, 256 );
        e->load( score );
        e->seek( 128.0 );
        std::vector<float> L( 256 ), R( 256 );
        double             held = 0.0, after = 0.0;
        for ( int b = 0; b < 48000 * 4 / 256; ++b )
        {
            if ( b == 50 ) e->queueLive( 5, 72, 110, 0, true, target );
            if ( b == 200 ) e->queueLive( 5, 72, 0, 0, false, target );
            e->process( L.data(), R.data(), 256 );
            double sum = 0.0;
            for ( int i = 0; i < 256; ++i )
                sum += static_cast<double>( L[static_cast<size_t>( i )] ) * L[static_cast<size_t>( i )];
            if ( b >= 60 && b < 200 ) held += sum;
            if ( b >= 650 ) after += sum;
        }
        return std::pair<double, double>( held, after );
    };
    const auto plain = run( -1 );
    const auto named = run( perform::keys::LEAD );
    check( plain.first < 1e-9, "Keyboard Plays off: a plain key is silent", fmt( "%.3g", plain.first ) );
    check( named.first > 1e-3, "a key naming its voice plays it", fmt( "%.3g", named.first ) );
    check( named.second < 0.05 * named.first, "and its release ends it",
           fmt( "%.3g after, %.3g held", named.second, named.first ) );
}

/** The factory's DJ sets (FactorySets.h, 17.10.2026): 256, every name unique, every one a set that reads, with an arc
 *  of the composer's, in the style it keeps or across the styles (and then wandering); every eighth composed -- about
 *  as long as it says, and most of those across the styles move through two or more. */
void testFactorySets()
{
    section( "the factory's DJ sets" );
    std::set<std::string> names;
    int                   unread = 0, unknown = 0;
    std::string           firstError;
    for ( int i = 0; i < numFactorySets(); ++i )
    {
        const FactorySet &f = factorySet( i );
        names.insert( f.m_name );
        auto        p = std::make_unique<ParamStore>();
        SetFile     sf;
        std::string error;
        if ( !loadSetText( f.m_text, sf, *p, &error ) || sf.m_set <= 0.0 )
        {
            if ( unread++ == 0 ) firstError = std::string( f.m_name ) + ": " + error;
            continue;
        }
        const bool across = std::string( f.m_section ) == "Across the styles";
        const bool wander = p->getInt( p->id( ModuleE::SET, 0, set::JOURNEY ) ) == 1;
        bool       style = across, arc = false;
        for ( int k = 0; k < static_cast<int>( StyleE::COUNT ); ++k )
            style = style || ( std::string( StyleNames[k] ) == f.m_section &&
                               p->getInt( p->id( ModuleE::COMPOSE, 0, compose::STYLE ) ) == k );
        for ( int k = 0; k < 5; ++k )
            arc = arc || ( std::string( DramaturgyNames[k] ) == f.m_group &&
                           p->getInt( p->id( ModuleE::SET, 0, set::DRAMATURGY ) ) == k );
        if ( !style || !arc || across != wander ) ++unknown;
    }
    check( numFactorySets() == 256 && static_cast<int>( names.size() ) == numFactorySets() && unread == 0 &&
               unknown == 0,
           "256 factory sets, every name its own, every one a set of a style and an arc",
           fmt( "%d sets, %zu names, %d unread, %d with a style or arc not their own %s", numFactorySets(),
                names.size(), unread, unknown, firstError.c_str() ) );
    int         composed = 0, offLength = 0, wandering = 0, moved = 0;
    std::string worst;
    double      worstRatio = 1.0;
    for ( int i = 0; i < numFactorySets(); i += 8 )
    {
        const FactorySet &f = factorySet( i );
        auto              p = std::make_unique<ParamStore>();
        SetFile           sf;
        if ( !loadSetText( f.m_text, sf, *p ) ) continue;
        SetInfo        info;
        const SetScore score = composeSet( *p, sf.m_seed, sf.m_set, &sf.m_curation, &info );
        if ( info.m_tracks.empty() ) continue;
        ++composed;
        double                bpm = 0.0;
        std::set<std::string> styles;
        for ( const SetTrack &t : info.m_tracks )
        {
            bpm += t.m_info.m_bpm;
            styles.insert( t.m_info.m_style );
        }
        bpm /= static_cast<double>( info.m_tracks.size() );
        const double minutes = score.m_lengthBeats / bpm;
        const double ratio = minutes / sf.m_set;
        if ( ratio < 0.85 || ratio > 1.3 ) ++offLength;
        if ( std::fabs( ratio - 1.0 ) > std::fabs( worstRatio - 1.0 ) )
        {
            worstRatio = ratio;
            worst = fmt( "%s: %.0f of %.0f min", f.m_name, minutes, sf.m_set );
        }
        if ( p->getInt( p->id( ModuleE::SET, 0, set::JOURNEY ) ) == 1 )
        {
            ++wandering;
            moved += styles.size() >= 2 ? 1 : 0;
        }
    }
    check( composed == 32 && offLength == 0 && moved * 3 >= wandering * 2,
           "every eighth factory set composed: as long as it says, those across the styles moving through them",
           fmt( "%d composed, %d off their length (the farthest %s), %d of %d across the styles moved", composed,
                offLength, worst.c_str(), moved, wandering ) );
}

/** @brief Every section, in the order they run. */
const TestSection Sections[] = {
    { "testTempoMap", testTempoMap },
    { "testParams", testParams },
    { "testKickPhase", testKickPhase },
    { "testKickTuning", testKickTuning },
    { "testGate", testGate },
    { "testStudyForm", testStudyForm },
    { "testPump", testPump },
    { "testLowEnd", testLowEnd },
    { "testBlockSizes", testBlockSizes },
    { "testStems", testStems },
    { "testEnergy", testEnergy },
    { "testMidi", testMidi },
    { "testPlanner", testPlanner },
    { "testHarmony", testHarmony },
    { "testComposer", testComposer },
    { "testGroove", testGroove },
    { "testLeveler", testLeveler },
    { "testCorpus", testCorpus },
    { "testMemo", testMemo },
    { "testMelody", testMelody },
    { "testPiano", testPiano },
    { "testPianoBlocks", testPianoBlocks },
    { "testElectricPiano", testElectricPiano },
    { "testOrchestra", testOrchestra },
    { "testOrchestraBlocks", testOrchestraBlocks },
    { "testVoiceTuning", testVoiceTuning },
    { "testFilterTop", testFilterTop },
    { "testModulation", testModulation },
    { "testSecondBody", testSecondBody },
    { "testPresetBank", testPresetBank },
    { "testQuestSounds", testQuestSounds },
    { "testUserPreset", testUserPreset },
    { "testComposeAgain", testComposeAgain },
    { "testRewrite", testRewrite },
    { "testHandover", testHandover },
    { "testSubGenres", testSubGenres },
    { "testSet", testSet },
    { "testOpening", testOpening },
    { "testForm", testForm },
    { "testKeyboard", testKeyboard },
    { "testNoteTap", testNoteTap },
    { "testKeySplit", testKeySplit },
    { "testJam", testJam },
    { "testFactorySets", testFactorySets },
};

}   // namespace

/**
 * @brief Runs every section, or those the command line names; the exit code is the number of failures.
 * @param[in]     argc  the number of arguments
 * @param[in,out] argv  the arguments: sections to run
 * @return the number of failures
 */
int main( int argc, char **argv )
{
    std::string only;
    for ( int i = 1; i < argc; ++i )
    {
        if ( std::strcmp( argv[i], "--list" ) == 0 )
        {
            for ( const TestSection &s : Sections ) std::printf( "%s\n", s.m_name );
            return 0;
        }
        if ( std::strcmp( argv[i], "--only" ) == 0 && i + 1 < argc ) only = std::string( "," ) + argv[++i] + ",";
    }
    for ( const TestSection &s : Sections )
        if ( only.empty() || only.find( std::string( "," ) + s.m_name + "," ) != std::string::npos ) s.m_fn();
    return finish();
}
