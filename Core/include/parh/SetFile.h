/**
 * @file SetFile.h
 * @brief Curation and the `.parhset` file (PLAN 7.8, 9): a track or a set as seed, settings and rerolls.
 *
 * The composer writes every part of a track on its own stream (Composer.h, PLAN 6.9); the set composer its order, tempo
 * and blends (Set.h). **Rerolling** one of them draws it again and leaves every other bit for bit as it was -- the user
 * curates instead of programming. A reroll is a counter per unit that moves the unit's stream (`form`, `matrix`,
 * `energy`, `harmony`, `motif`, `lead`, `bass`, `acid`, `arp`, `pluck`, `piano`, `orchestra`, `drums`, `fx`, `sounds`,
 * `section<n>`); in a set the same prefixed with the track (`track3.motif`), `track<n>` for the whole track, and `set`
 * for the order, the styles and the keys. What is not rerolled is locked.
 *
 * The `.parhset` is text in the style of Ephemeris' `.ephset`:
 * @code
 *   # Parhelion set 2
 *   seed=11
 *   minutes=7
 *   set=120
 *   reroll track3.motif=1
 *   param compose.style=Uplifting
 * @endcode
 * Only the parameters that differ from their defaults are written. The 2 says that the level knobs hold no loudness trims
 * (25.12.2026); a set without it is healed as it is read (dropSavedTrims).
 *
 * @note Copied from Ephemeris `Core/include/eph/SetFile.h` (namespace eph, prefix EPH_) at d047d79 (27.09.2026).
 * @note Copied from Totality `Core/include/tot/SetFile.h` at 4d3c0d2 (29.09.2026); namespace parh, prefix PARH_.
 * @author Rene Weller
 */
#pragma once
#include <cstdint>
#include <map>
#include <string>

namespace parh
{

class ParamStore;

/** @brief The rerolls of a track or set: unit name -> how often it was drawn again. */
struct Curation
{
    std::map<std::string, int> m_rerolls;   ///< unit name -> reroll count
    /**
     * @brief The counter of @p unit (0 if never rerolled).
     * @param[in] unit  the unit's name
     * @return how often it was rerolled
     */
    int count( const std::string &unit ) const
    {
        const auto it = m_rerolls.find( unit );
        return it == m_rerolls.end() ? 0 : it->second;
    }
    /**
     * @brief Draws @p unit once more.
     * @param[in] unit  the unit's name
     */
    void reroll( const std::string &unit ) { ++m_rerolls[unit]; }
};

/** @brief Everything a set file holds. */
struct SetFile
{
    uint64_t    m_seed = 1;        ///< the seed of the track or set
    double      m_minutes = 0.0;   ///< track length (0: compose.minutes)
    double      m_set = 0.0;       ///< set length in minutes (0: one track)
    Curation    m_curation;        ///< the rerolls
    std::string m_params;          ///< the parameters that differ from their defaults, as ParamStore text
};

/**
 * @brief Writes a set; @p params' changed values are taken as they are now.
 * @param[in] path    the file
 * @param[in] set     the set's seed, lengths and rerolls
 * @param[in] params  the knobs
 * @return false when the file cannot be written
 */
bool saveSet( const char *path, const SetFile &set, const ParamStore &params );
/**
 * @brief Reads a set and applies its parameters to @p params; @p error says why it failed.
 * @param[in]  path    the file
 * @param[out] set     receives the set's seed, lengths and rerolls
 * @param[out] params  receives the knobs
 * @param[out] error   receives why it failed, or null
 * @return false when the file cannot be read
 */
bool loadSet( const char *path, SetFile &set, ParamStore &params, std::string *error = nullptr );
/**
 * @brief Reads a set from its text (a `.parhset`'s, a factory set's) and applies its parameters to @p params.
 * @param[in]  text    the set's text
 * @param[out] set     receives the set's seed, lengths and rerolls
 * @param[out] params  receives the knobs
 * @param[out] error   receives why it failed, or null
 * @return false when the text is no set
 */
bool loadSetText( const std::string &text, SetFile &set, ParamStore &params, std::string *error = nullptr );

}   // namespace parh
