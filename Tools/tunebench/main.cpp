/**
 * @file main.cpp
 * @brief parh_tunebench: every factory preset of one synth playing one note, short and long, as raw audio.
 *
 * The composer keeps every line in its scale; this bench is the check that the sounds keep the notes (after Phosphene's
 * phos_tunebench of 10.11.2026; Tools/tuning_audit.py reads what this writes).
 *
 *     parh_tunebench <synth 1..8> <out.f32> <out.tsv> [first] [count] [step]
 *
 * synth: 1 bass, 2 acid, 3 lead, 4 counter, 5 pluck, 6 arp, 7 pad, 8 stab. Per preset (stereo float32, 48 kHz): 0.75 s
 * with a note of the part's usual length, then 3 s with a note held for 2.9 s, the sends and the pump off. The table
 * names the presets in the order of the audio, with every knob they set.
 * @author Rene Weller
 */
#include "parh/Engine.h"
#include "parh/Presets.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

using namespace parh;

/**
 * @brief Renders the presets.
 * @param[in] argc  the number of arguments
 * @param[in] argv  synth, audio file, table, optionally the first preset, how many, and the step between them
 * @return 0, 2 on a missing argument, 3 when a file cannot be written
 */
int main( int argc, char **argv )
{
    if ( argc < 4 ) return 2;
    const int synth = std::atoi( argv[1] );
    if ( synth < 1 || synth > 8 ) return 2;
    const int                first = argc > 4 ? std::atoi( argv[4] ) : 0;
    const int                count = argc > 5 ? std::atoi( argv[5] ) : 1 << 20;
    const int                step = argc > 6 ? std::max( 1, std::atoi( argv[6] ) ) : 1;
    static const char *const Names[9] = { "", "bass", "acid", "lead", "counter", "pluck", "arp", "pad", "stab" };
    static const PartE       Parts[9] = { PartE::KICK,  PartE::BASS, PartE::ACID, PartE::LEAD, PartE::COUNTER,
                                          PartE::PLUCK, PartE::ARP,  PartE::PAD,  PartE::STAB };
    static const int         Pitch[9] = { 0, 45, 57, 69, 81, 72, 72, 62, 64 };
    static const float       Beats[9] = { 0.0f, 0.4f, 0.24f, 0.48f, 0.45f, 0.22f, 0.12f, 1.5f, 0.3f };
    const ModuleE            module = synth == 1 ? ModuleE::BASS : synth == 2 ? ModuleE::ACID : ModuleE::POLY;
    const int                instance = synth >= 3 ? synth - 3 : 0;
    const int                shortN = 36000, longN = 144000;   // 0.75 s and 3 s
    const double             bpm = 136.0;

    const std::vector<SoundPreset> &bank = factoryPresets( module, instance );
    std::FILE                      *fa = std::fopen( argv[2], "wb" );
    std::FILE                      *ft = std::fopen( argv[3], "w" );
    if ( !fa || !ft ) return 3;
    auto               engine = std::make_unique<Engine>();
    std::vector<float> L( 512 ), R( 512 ), out;
    for ( int i = first; i < static_cast<int>( bank.size() ) && i < first + count; i += step )
    {
        const SoundPreset &sp = bank[static_cast<size_t>( i )];
        ParamStore        &p = engine->params();
        applyPreset( p, module, instance, sp );
        std::string text;
        for ( const auto &[k, v] : presetKnobs( module, instance, sp ) )
        {
            const std::string name = p.desc( p.id( module, instance, k ) ).m_key;
            text += name + "=" + std::to_string( v ) + ";";
        }
        for ( const char *k : { "plate_send", "room_send", "hall_send", "delay_send", "duck" } )
            p.parseText( std::string( Names[synth] ) + "." + k + "=0" );
        std::fprintf( ft, "%s\t%d\t%s\t%s\t%s\n", Names[synth], i, sp.m_group.c_str(), sp.m_name.c_str(),
                      text.c_str() );
        for ( int pass = 0; pass < 2; ++pass )
        {
            const int n = pass == 0 ? shortN : longN;
            Score     sc;
            sc.clear( bpm );
            sc.m_lengthBeats = 16.0;
            sc.m_notes.push_back( NoteEvent{ 0.0, pass == 0 ? static_cast<double>( Beats[synth] ) : 2.9 * bpm / 60.0,
                                             Parts[synth], Pitch[synth], 0.8f, 0, false, false } );
            sc.sort();
            engine->prepare( 48000.0, 512 );
            engine->load( sc );
            out.assign( static_cast<size_t>( 2 * n ), 0.0f );
            for ( int done = 0; done < n; done += 512 )
            {
                const int m = std::min( 512, n - done );
                engine->process( L.data(), R.data(), m );
                for ( int k = 0; k < m; ++k )
                {
                    out[static_cast<size_t>( 2 * ( done + k ) )] = L[static_cast<size_t>( k )];
                    out[static_cast<size_t>( 2 * ( done + k ) + 1 )] = R[static_cast<size_t>( k )];
                }
            }
            std::fwrite( out.data(), sizeof( float ), out.size(), fa );
        }
    }
    std::fclose( fa );
    std::fclose( ft );
    return 0;
}
