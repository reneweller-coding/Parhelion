/**
 * @file SetFile.cpp
 * @brief The `.parhset` text form.
 * @note Copied from Ephemeris `Core/src/SetFile.cpp` (namespace eph) at d047d79 (27.09.2026).
 * @note Copied from Totality `Core/src/SetFile.cpp` at 4d3c0d2 (29.09.2026); namespace parh, prefix PARH_.
 * @author Rene Weller
 */
#include "parh/SetFile.h"
#include "parh/Params.h"
#include "parh/Presets.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace parh
{

bool saveSet( const char *path, const SetFile &set, const ParamStore &params )
{
    std::ofstream f( path, std::ios::binary );
    if ( !f ) return false;
    f << "# Parhelion set 2\n";   // 2: no loudness trims on the level knobs (dropSavedTrims)
    f << "seed=" << set.m_seed << "\n";
    char buf[64];
    std::snprintf( buf, sizeof( buf ), "%.9g", set.m_minutes );
    f << "minutes=" << buf << "\n";
    std::snprintf( buf, sizeof( buf ), "%.9g", set.m_set );
    f << "set=" << buf << "\n";
    for ( const auto &r : set.m_curation.m_rerolls )
        if ( r.second != 0 ) f << "reroll " << r.first << "=" << r.second << "\n";
    std::istringstream lines( params.toText( true ) );
    std::string        line;
    while ( std::getline( lines, line ) )
        if ( !line.empty() ) f << "param " << line << "\n";
    return static_cast<bool>( f );
}

bool loadSet( const char *path, SetFile &set, ParamStore &params, std::string *error )
{
    std::ifstream f( path, std::ios::binary );
    if ( !f )
    {
        if ( error ) *error = std::string( "cannot read " ) + path;
        return false;
    }
    std::ostringstream text;
    text << f.rdbuf();
    return loadSetText( text.str(), set, params, error );
}

bool loadSetText( const std::string &text, SetFile &set, ParamStore &params, std::string *error )
{
    std::istringstream f( text );
    set = SetFile{};
    std::string line, paramText;
    int         n = 0;
    bool        clean = false;   // the level knobs are the mix's and the hand's alone (format 2)
    while ( std::getline( f, line ) )
    {
        ++n;
        if ( !line.empty() && line.back() == '\r' ) line.pop_back();
        if ( line.rfind( "# Parhelion set 2", 0 ) == 0 ) clean = true;
        if ( line.empty() || line[0] == '#' ) continue;
        auto value = [&]( size_t from ) { return line.substr( from ); };
        if ( line.rfind( "seed=", 0 ) == 0 )
            set.m_seed = std::strtoull( value( 5 ).c_str(), nullptr, 10 );
        else if ( line.rfind( "minutes=", 0 ) == 0 )
            set.m_minutes = std::atof( value( 8 ).c_str() );
        else if ( line.rfind( "set=", 0 ) == 0 )
            set.m_set = std::atof( value( 4 ).c_str() );
        else if ( line.rfind( "reroll ", 0 ) == 0 )
        {
            const size_t eq = line.find( '=' );
            if ( eq == std::string::npos )
            {
                if ( error ) *error = "line " + std::to_string( n ) + ": reroll without '='";
                return false;
            }
            set.m_curation.m_rerolls[line.substr( 7, eq - 7 )] = std::atoi( value( eq + 1 ).c_str() );
        }
        else if ( line.rfind( "param ", 0 ) == 0 )
            paramText += value( 6 ) + "\n";
        else
        {
            if ( error ) *error = "line " + std::to_string( n ) + ": not understood";
            return false;
        }
    }
    params.resetDefaults();
    set.m_params = paramText;
    const bool ok = params.parseText( paramText, error );
    if ( !clean ) dropSavedTrims( params );
    return ok;
}

}   // namespace parh
