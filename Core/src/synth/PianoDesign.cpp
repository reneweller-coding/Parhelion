/**
 * @file PianoDesign.cpp
 * @brief The physical piano's design (PianoDesign.h): the data sheet, the soundboard by Rayleigh-Ritz, the bridge
 *        admittance, the coupled strings, the hammers.
 * @author Rene Weller
 */
#include "parh/synth/PianoDesign.h"
#include "parh/Dsp.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <mutex>
#include <tuple>

namespace parh
{

/** @brief The keys the voicing table has (PianoSpec::m_voice), MIDI numbers. */
const int PianoVoiceKey[PianoVoiceKeys] = { 24, 36, 43, 48, 55, 60, 64, 67, 72, 79, 84, 96 };
/** @brief The partials the voicing table has. */
const int PianoVoicePartial[PianoVoicePartials] = { 1, 2, 3, 4, 5, 6, 8, 10, 13, 17, 24, 40 };
/** @brief The instruments' names (PianoInstrumentE). */
const char *const PianoInstrumentNames[PianoInstruments] = { "Grand", "Baby Grand", "Upright", "Soft" };

void PianoModes::resize( int n )
{
    m_count = n;
    m_padded = ( n + 7 ) & ~7;
    for ( std::vector<float> *v : { &m_pr, &m_pi, &m_gr, &m_gi } ) v->assign( static_cast<size_t>( m_padded ), 0.0f );
}

namespace
{

constexpr double PiD = 3.14159265358979323846;   ///< pi
constexpr double UsualWidth = 0.7;               ///< the page's width where nobody touched it (piano.width)
using cd = std::complex<double>;                 ///< A complex number.
using PtT = std::array<double, 2>;               ///< A point of the plate, m (x across the grain, y along it).

// ------------------------------------------------------------------------------------------------ linear algebra

/**
 * @brief Cholesky in place: the lower triangle of @p a (n x n, row-major) becomes L with A = L L^T.
 * @param[in,out] a  the matrix, replaced by L
 * @param[in]     n  its size
 * @return false when it is not positive definite
 */
bool cholesky( std::vector<double> &a, int n )
{
    for ( int j = 0; j < n; ++j )
    {
        double s = a[static_cast<size_t>( j * n + j )];
        for ( int k = 0; k < j; ++k ) s -= a[static_cast<size_t>( j * n + k )] * a[static_cast<size_t>( j * n + k )];
        if ( s <= 0.0 ) return false;
        const double d = std::sqrt( s );
        a[static_cast<size_t>( j * n + j )] = d;
        for ( int i = j + 1; i < n; ++i )
        {
            double t = a[static_cast<size_t>( i * n + j )];
            for ( int k = 0; k < j; ++k )
                t -= a[static_cast<size_t>( i * n + k )] * a[static_cast<size_t>( j * n + k )];
            a[static_cast<size_t>( i * n + j )] = t / d;
        }
        for ( int i = 0; i < j; ++i ) a[static_cast<size_t>( i * n + j )] = 0.0;
    }
    return true;
}

/**
 * @brief Solves L X = B for every column of @p b (n x n, row-major) in place, L lower triangular.
 * @param[in]     l  the lower triangular matrix
 * @param[in,out] b  the right-hand sides, replaced by the solution
 * @param[in]     n  the size
 */
void forwardSolve( const std::vector<double> &l, std::vector<double> &b, int n )
{
    for ( int c = 0; c < n; ++c )
        for ( int i = 0; i < n; ++i )
        {
            double t = b[static_cast<size_t>( i * n + c )];
            for ( int k = 0; k < i; ++k )
                t -= l[static_cast<size_t>( i * n + k )] * b[static_cast<size_t>( k * n + c )];
            b[static_cast<size_t>( i * n + c )] = t / l[static_cast<size_t>( i * n + i )];
        }
}

/**
 * @brief Eigenvalues and eigenvectors of a symmetric matrix: Householder tridiagonalisation and the implicit QL
 *        method (the EISPACK routines tred2 and tql2 as JAMA gives them). @p v holds the matrix on entry (row-major)
 *        and the eigenvectors in its columns on exit; @p d the eigenvalues, ascending.
 * @param[in,out] v  the matrix, replaced by the eigenvectors
 * @param[in]     n  its size
 * @param[out]    d  the eigenvalues
 */
void symmetricEigen( std::vector<double> &v, int n, std::vector<double> &d )
{
    auto V = [&]( int i, int j ) -> double & { return v[static_cast<size_t>( i * n + j )]; };
    d.assign( static_cast<size_t>( n ), 0.0 );
    std::vector<double> e( static_cast<size_t>( n ), 0.0 );
    for ( int j = 0; j < n; ++j ) d[static_cast<size_t>( j )] = V( n - 1, j );
    for ( int i = n - 1; i > 0; --i )
    {
        double scale = 0.0, h = 0.0;
        for ( int k = 0; k < i; ++k ) scale += std::fabs( d[static_cast<size_t>( k )] );
        if ( scale == 0.0 )
        {
            e[static_cast<size_t>( i )] = d[static_cast<size_t>( i - 1 )];
            for ( int j = 0; j < i; ++j )
            {
                d[static_cast<size_t>( j )] = V( i - 1, j );
                V( i, j ) = 0.0;
                V( j, i ) = 0.0;
            }
        }
        else
        {
            for ( int k = 0; k < i; ++k )
            {
                d[static_cast<size_t>( k )] /= scale;
                h += d[static_cast<size_t>( k )] * d[static_cast<size_t>( k )];
            }
            double f = d[static_cast<size_t>( i - 1 )];
            double g = std::sqrt( h );
            if ( f > 0 ) g = -g;
            e[static_cast<size_t>( i )] = scale * g;
            h -= f * g;
            d[static_cast<size_t>( i - 1 )] = f - g;
            for ( int j = 0; j < i; ++j ) e[static_cast<size_t>( j )] = 0.0;
            for ( int j = 0; j < i; ++j )
            {
                f = d[static_cast<size_t>( j )];
                V( j, i ) = f;
                g = e[static_cast<size_t>( j )] + V( j, j ) * f;
                for ( int k = j + 1; k <= i - 1; ++k )
                {
                    g += V( k, j ) * d[static_cast<size_t>( k )];
                    e[static_cast<size_t>( k )] += V( k, j ) * f;
                }
                e[static_cast<size_t>( j )] = g;
            }
            f = 0.0;
            for ( int j = 0; j < i; ++j )
            {
                e[static_cast<size_t>( j )] /= h;
                f += e[static_cast<size_t>( j )] * d[static_cast<size_t>( j )];
            }
            const double hh = f / ( h + h );
            for ( int j = 0; j < i; ++j ) e[static_cast<size_t>( j )] -= hh * d[static_cast<size_t>( j )];
            for ( int j = 0; j < i; ++j )
            {
                f = d[static_cast<size_t>( j )];
                g = e[static_cast<size_t>( j )];
                for ( int k = j; k <= i - 1; ++k )
                    V( k, j ) -= ( f * e[static_cast<size_t>( k )] + g * d[static_cast<size_t>( k )] );
                d[static_cast<size_t>( j )] = V( i - 1, j );
                V( i, j ) = 0.0;
            }
        }
        d[static_cast<size_t>( i )] = h;
    }
    for ( int i = 0; i < n - 1; ++i )
    {
        V( n - 1, i ) = V( i, i );
        V( i, i ) = 1.0;
        const double h = d[static_cast<size_t>( i + 1 )];
        if ( h != 0.0 )
        {
            for ( int k = 0; k <= i; ++k ) d[static_cast<size_t>( k )] = V( k, i + 1 ) / h;
            for ( int j = 0; j <= i; ++j )
            {
                double g = 0.0;
                for ( int k = 0; k <= i; ++k ) g += V( k, i + 1 ) * V( k, j );
                for ( int k = 0; k <= i; ++k ) V( k, j ) -= g * d[static_cast<size_t>( k )];
            }
        }
        for ( int k = 0; k <= i; ++k ) V( k, i + 1 ) = 0.0;
    }
    for ( int j = 0; j < n; ++j )
    {
        d[static_cast<size_t>( j )] = V( n - 1, j );
        V( n - 1, j ) = 0.0;
    }
    V( n - 1, n - 1 ) = 1.0;
    e[0] = 0.0;
    // tql2
    for ( int i = 1; i < n; ++i ) e[static_cast<size_t>( i - 1 )] = e[static_cast<size_t>( i )];
    e[static_cast<size_t>( n - 1 )] = 0.0;
    double       f = 0.0, tst1 = 0.0;
    const double eps = std::pow( 2.0, -52.0 );
    for ( int l = 0; l < n; ++l )
    {
        tst1 = std::max( tst1, std::fabs( d[static_cast<size_t>( l )] ) + std::fabs( e[static_cast<size_t>( l )] ) );
        int m = l;
        while ( m < n )
        {
            if ( std::fabs( e[static_cast<size_t>( m )] ) <= eps * tst1 ) break;
            ++m;
        }
        if ( m > l )
        {
            int iter = 0;
            do
            {
                ++iter;
                double g = d[static_cast<size_t>( l )];
                double p = ( d[static_cast<size_t>( l + 1 )] - g ) / ( 2.0 * e[static_cast<size_t>( l )] );
                double r = std::hypot( p, 1.0 );
                if ( p < 0 ) r = -r;
                d[static_cast<size_t>( l )] = e[static_cast<size_t>( l )] / ( p + r );
                d[static_cast<size_t>( l + 1 )] = e[static_cast<size_t>( l )] * ( p + r );
                const double dl1 = d[static_cast<size_t>( l + 1 )];
                double       h = g - d[static_cast<size_t>( l )];
                for ( int i = l + 2; i < n; ++i ) d[static_cast<size_t>( i )] -= h;
                f += h;
                p = d[static_cast<size_t>( m )];
                double       c = 1.0, c2 = c, c3 = c;
                const double el1 = e[static_cast<size_t>( l + 1 )];
                double       s = 0.0, s2 = 0.0;
                for ( int i = m - 1; i >= l; --i )
                {
                    c3 = c2;
                    c2 = c;
                    s2 = s;
                    g = c * e[static_cast<size_t>( i )];
                    h = c * p;
                    r = std::hypot( p, e[static_cast<size_t>( i )] );
                    e[static_cast<size_t>( i + 1 )] = s * r;
                    s = e[static_cast<size_t>( i )] / r;
                    c = p / r;
                    p = c * d[static_cast<size_t>( i )] - s * g;
                    d[static_cast<size_t>( i + 1 )] = h + s * ( c * g + s * d[static_cast<size_t>( i )] );
                    for ( int k = 0; k < n; ++k )
                    {
                        h = V( k, i + 1 );
                        V( k, i + 1 ) = s * V( k, i ) + c * h;
                        V( k, i ) = c * V( k, i ) - s * h;
                    }
                }
                p = -s * s2 * c3 * el1 * e[static_cast<size_t>( l )] / dl1;
                e[static_cast<size_t>( l )] = s * p;
                d[static_cast<size_t>( l )] = c * p;
            } while ( std::fabs( e[static_cast<size_t>( l )] ) > eps * tst1 && iter < 60 );
        }
        d[static_cast<size_t>( l )] += f;
        e[static_cast<size_t>( l )] = 0.0;
    }
    for ( int i = 0; i < n - 1; ++i )
    {
        int    k = i;
        double p = d[static_cast<size_t>( i )];
        for ( int j = i + 1; j < n; ++j )
            if ( d[static_cast<size_t>( j )] < p )
            {
                k = j;
                p = d[static_cast<size_t>( j )];
            }
        if ( k != i )
        {
            d[static_cast<size_t>( k )] = d[static_cast<size_t>( i )];
            d[static_cast<size_t>( i )] = p;
            for ( int j = 0; j < n; ++j ) std::swap( V( j, i ), V( j, k ) );
        }
    }
}

// ------------------------------------------------------------------------------------------------ the plate

/** @brief A curved beam on the plate (a bridge): its polyline, bending stiffness EI and mass per length. */
struct Beam
{
    std::vector<PtT> m_pts;          ///< its polyline
    double           m_ei = 0.0;     ///< its bending stiffness EI, N m^2
    double           m_mass = 0.0;   ///< its mass per length, kg/m
};

/** @brief What the Rayleigh-Ritz solver needs. */
struct PlateSpec
{
    double            m_a = 1.0;        ///< the bounding rectangle across the grain, m
    double            m_b = 1.0;        ///< ... along the grain, m
    double            m_dx = 1.0;       ///< the bending stiffness across the grain, N m
    double            m_dy = 1.0;       ///< ... along the grain
    double            m_d12 = 0.0;      ///< ... the coupling term
    double            m_d66 = 0.0;      ///< ... the torsion term
    double            m_m = 1.0;        ///< mass per area, kg/m^2
    std::vector<PtT>  m_outline;        ///< the polygon (m); empty: the whole rectangle
    std::vector<Beam> m_beams;          ///< the bridges and ribs on it
    double            m_rim = 0.0;      ///< support stiffness per length along the outline, N/m^2
    int               m_nx = 18;        ///< basis functions across the grain
    int               m_ny = 18;        ///< basis functions along the grain
    double            m_grid = 0.015;   ///< integration step, m
};

/** @brief The solved plate: frequencies (Hz, ascending) and the basis coefficients of each mass-normalised mode. */
struct PlateModes
{
    int                              m_basis = 0;   ///< how many basis functions (nx ny)
    std::vector<double>              m_freq;        ///< the frequencies, Hz, ascending
    std::vector<std::vector<double>> m_coef;        ///< each mode's basis coefficients
    double                           m_a = 1.0;     ///< the rectangle across the grain, m
    double                           m_b = 1.0;     ///< the rectangle along the grain, m
    int                              m_nx = 0;      ///< basis functions across the grain
    int                              m_ny = 0;      ///< basis functions along the grain
    /**
     * @brief Mode @p m's displacement at (x, y).
     * @param[in] m  the mode
     * @param[in] x  the x coordinate
     * @param[in] y  the y coordinate
     * @return the displacement
     */
    double shape( int m, double x, double y ) const
    {
        double s = 0.0;
        for ( int i = 0; i < m_nx; ++i )
        {
            const double si = std::sin( ( i + 1 ) * PiD * x / m_a );
            for ( int j = 0; j < m_ny; ++j )
                s += m_coef[static_cast<size_t>( m )][static_cast<size_t>( i * m_ny + j )] * si *
                     std::sin( ( j + 1 ) * PiD * y / m_b );
        }
        return s;
    }
};

/**
 * @brief Whether the point (@p x, @p y) lies inside @p poly.
 * @param[in] poly  the polygon
 * @param[in] x     the point's x
 * @param[in] y     the point's y
 * @return true when inside
 */
bool insidePolygon( const std::vector<PtT> &poly, double x, double y )
{
    bool in = false;
    for ( size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++ )
    {
        const double xi = poly[i][0], yi = poly[i][1], xj = poly[j][0], yj = poly[j][1];
        if ( ( ( yi > y ) != ( yj > y ) ) && ( x < ( xj - xi ) * ( y - yi ) / ( yj - yi ) + xi ) ) in = !in;
    }
    return in;
}

/**
 * @brief Points every @p ds along a polyline, with the unit tangent there.
 * @param[in] pts     the polyline
 * @param[in] ds      the spacing
 * @param[in] closed  true for a closed polyline
 * @return (x, y, tangent x, tangent y) per point
 */
std::vector<std::array<double, 4>> samplePolyline( const std::vector<PtT> &pts, double ds, bool closed )
{
    std::vector<std::array<double, 4>> out;
    const size_t                       segs = closed ? pts.size() : pts.size() - 1;
    for ( size_t s = 0; s < segs; ++s )
    {
        const PtT    p0 = pts[s], p1 = pts[( s + 1 ) % pts.size()];
        const double dx = p1[0] - p0[0], dy = p1[1] - p0[1], len = std::hypot( dx, dy );
        if ( len <= 0.0 ) continue;
        const int n = std::max( 1, static_cast<int>( std::ceil( len / ds ) ) );
        for ( int k = 0; k < n; ++k )
        {
            const double t = ( k + 0.5 ) / n;
            out.push_back( { p0[0] + t * dx, p0[1] + t * dy, dx / len, dy / len } );
        }
    }
    return out;
}

/**
 * @brief The plate's first @p keep modes by Rayleigh-Ritz (sine basis, the beams' and the rim's energies added).
 * @param[in] ps    the plate
 * @param[in] keep  the modes kept
 * @return the modes
 */
PlateModes solvePlate( const PlateSpec &ps, int keep )
{
    const int           nx = ps.m_nx, ny = ps.m_ny, N = nx * ny;
    std::vector<double> K( static_cast<size_t>( N * N ), 0.0 ), M( static_cast<size_t>( N * N ), 0.0 );
    // The area: a midpoint grid on the rectangle, the points inside the outline.
    const int           px = std::max( 8, static_cast<int>( std::ceil( ps.m_a / ps.m_grid ) ) ),
                        py = std::max( 8, static_cast<int>( std::ceil( ps.m_b / ps.m_grid ) ) );
    const double        hx = ps.m_a / px, hy = ps.m_b / py, w = hx * hy;
    std::vector<double> S( static_cast<size_t>( nx * px ) ), S1( S.size() ), S2( S.size() );
    for ( int i = 0; i < nx; ++i )
    {
        const double k = ( i + 1 ) * PiD / ps.m_a;
        for ( int p = 0; p < px; ++p )
        {
            const double x = ( p + 0.5 ) * hx;
            S[static_cast<size_t>( i * px + p )] = std::sin( k * x );
            S1[static_cast<size_t>( i * px + p )] = k * std::cos( k * x );
            S2[static_cast<size_t>( i * px + p )] = -k * k * std::sin( k * x );
        }
    }
    std::vector<double> X0( static_cast<size_t>( nx * nx ) ), X2( X0.size() ), X20( X0.size() ), X1( X0.size() );
    std::vector<double> T( static_cast<size_t>( ny ) ), T1( T.size() ), T2( T.size() );
    std::vector<int>    cols;
    for ( int q = 0; q < py; ++q )
    {
        const double y = ( q + 0.5 ) * hy;
        cols.clear();
        for ( int p = 0; p < px; ++p )
            if ( ps.m_outline.empty() || insidePolygon( ps.m_outline, ( p + 0.5 ) * hx, y ) ) cols.push_back( p );
        if ( cols.empty() ) continue;
        for ( int i = 0; i < nx; ++i )
            for ( int k = 0; k < nx; ++k )
            {
                double a0 = 0.0, a2 = 0.0, a20 = 0.0, a1 = 0.0;
                for ( int p : cols )
                {
                    const size_t ip = static_cast<size_t>( i * px + p ), kp = static_cast<size_t>( k * px + p );
                    a0 += S[ip] * S[kp];
                    a2 += S2[ip] * S2[kp];
                    a20 += S2[ip] * S[kp];
                    a1 += S1[ip] * S1[kp];
                }
                X0[static_cast<size_t>( i * nx + k )] = a0;
                X2[static_cast<size_t>( i * nx + k )] = a2;
                X20[static_cast<size_t>( i * nx + k )] = a20;
                X1[static_cast<size_t>( i * nx + k )] = a1;
            }
        for ( int j = 0; j < ny; ++j )
        {
            const double k = ( j + 1 ) * PiD / ps.m_b;
            T[static_cast<size_t>( j )] = std::sin( k * y );
            T1[static_cast<size_t>( j )] = k * std::cos( k * y );
            T2[static_cast<size_t>( j )] = -k * k * std::sin( k * y );
        }
        for ( int i = 0; i < nx; ++i )
            for ( int k = 0; k < nx; ++k )
            {
                const size_t ik = static_cast<size_t>( i * nx + k ), ki = static_cast<size_t>( k * nx + i );
                const double x0 = X0[ik] * w, x2 = X2[ik] * w, x20 = X20[ik] * w, x02 = X20[ki] * w, x1 = X1[ik] * w;
                for ( int j = 0; j < ny; ++j )
                    for ( int l = 0; l < ny; ++l )
                    {
                        const size_t r = static_cast<size_t>( ( i * ny + j ) * N + ( k * ny + l ) );
                        const double tt = T[static_cast<size_t>( j )] * T[static_cast<size_t>( l )];
                        K[r] += ps.m_dx * x2 * tt +
                                ps.m_dy * x0 * T2[static_cast<size_t>( j )] * T2[static_cast<size_t>( l )] +
                                ps.m_d12 * ( x20 * T[static_cast<size_t>( j )] * T2[static_cast<size_t>( l )] +
                                             x02 * T2[static_cast<size_t>( j )] * T[static_cast<size_t>( l )] ) +
                                4.0 * ps.m_d66 * x1 * T1[static_cast<size_t>( j )] * T1[static_cast<size_t>( l )];
                        M[r] += ps.m_m * x0 * tt;
                    }
            }
    }
    // Lines: the bridges (mass and bending along their tangent) and the rim (a stiff support).
    std::vector<double> u( static_cast<size_t>( N ) ), c( static_cast<size_t>( N ) );
    auto                basisAt = [&]( double x, double y, double tx, double ty )
    {
        for ( int i = 0; i < nx; ++i )
        {
            const double kx = ( i + 1 ) * PiD / ps.m_a, si = std::sin( kx * x ), ci = std::cos( kx * x );
            for ( int j = 0; j < ny; ++j )
            {
                const double ky = ( j + 1 ) * PiD / ps.m_b, sj = std::sin( ky * y ), cj = std::cos( ky * y );
                u[static_cast<size_t>( i * ny + j )] = si * sj;
                const double pxx = -kx * kx * si * sj, pyy = -ky * ky * si * sj, pxy = kx * ky * ci * cj;
                c[static_cast<size_t>( i * ny + j )] = tx * tx * pxx + 2.0 * tx * ty * pxy + ty * ty * pyy;
            }
        }
    };
    auto rank1 = [&]( std::vector<double> &A, const std::vector<double> &x, double s )
    {
        for ( int r = 0; r < N; ++r )
        {
            const double xr = x[static_cast<size_t>( r )] * s;
            if ( xr == 0.0 ) continue;
            double *row = &A[static_cast<size_t>( r * N )];
            for ( int q = 0; q < N; ++q ) row[q] += xr * x[static_cast<size_t>( q )];
        }
    };
    const double ds = 0.01;
    for ( const Beam &bm : ps.m_beams )
        for ( const auto &p : samplePolyline( bm.m_pts, ds, false ) )
        {
            basisAt( p[0], p[1], p[2], p[3] );
            rank1( M, u, bm.m_mass * ds );
            rank1( K, c, bm.m_ei * ds );
        }
    if ( !ps.m_outline.empty() && ps.m_rim > 0.0 )
        for ( const auto &p : samplePolyline( ps.m_outline, ds, true ) )
        {
            if ( p[0] < 1e-6 || p[1] < 1e-6 || p[0] > ps.m_a - 1e-6 || p[1] > ps.m_b - 1e-6 )
                continue;   // the basis is 0 there
            basisAt( p[0], p[1], p[2], p[3] );
            rank1( K, u, ps.m_rim * ds );
        }
    // K v = w^2 M v:  M = L L^T,  C = L^-1 K L^-T,  C y = w^2 y,  v = L^-T y.
    PlateModes out;
    out.m_basis = N;
    out.m_a = ps.m_a;
    out.m_b = ps.m_b;
    out.m_nx = nx;
    out.m_ny = ny;
    if ( !cholesky( M, N ) ) return out;
    forwardSolve( M, K, N );   // X = L^-1 K
    std::vector<double> Xt( static_cast<size_t>( N * N ) );
    for ( int i = 0; i < N; ++i )
        for ( int j = 0; j < N; ++j ) Xt[static_cast<size_t>( j * N + i )] = K[static_cast<size_t>( i * N + j )];
    forwardSolve( M, Xt, N );   // L^-1 X^T = (X L^-T)^T = C
    for ( int i = 0; i < N; ++i )
        for ( int j = i + 1; j < N; ++j )
        {
            const double s = 0.5 * ( Xt[static_cast<size_t>( i * N + j )] + Xt[static_cast<size_t>( j * N + i )] );
            Xt[static_cast<size_t>( i * N + j )] = Xt[static_cast<size_t>( j * N + i )] = s;
        }
    std::vector<double> ev;
    symmetricEigen( Xt, N, ev );
    const int count = std::min( keep, N );
    for ( int m = 0; m < count; ++m )
    {
        out.m_freq.push_back( std::sqrt( std::max( 0.0, ev[static_cast<size_t>( m )] ) ) / ( 2.0 * PiD ) );
        // v = L^-T y: back substitution with L^T.
        std::vector<double> v( static_cast<size_t>( N ) );
        for ( int i = N - 1; i >= 0; --i )
        {
            double t = Xt[static_cast<size_t>( i * N + m )];
            for ( int k = i + 1; k < N; ++k ) t -= M[static_cast<size_t>( k * N + i )] * v[static_cast<size_t>( k )];
            v[static_cast<size_t>( i )] = t / M[static_cast<size_t>( i * N + i )];
        }
        out.m_coef.push_back( std::move( v ) );
    }
    return out;
}

// ------------------------------------------------------------------------------------------------ the instruments

/** @brief One instrument: its case, its board, its strings' longest length, its felt. */
struct Instrument
{
    double           m_width;         ///< the board's bounding rectangle: its width, m
    double           m_depth;         ///< ... its depth, m
    std::vector<PtT> m_outline;       ///< normalised to the rectangle
    std::vector<PtT> m_mainBridge;    ///< the long bridge, a normalised polyline, treble end first
    std::vector<PtT> m_bassBridge;    ///< the bass bridge, likewise
    PtT              m_micL;          ///< the bass-side listening point
    PtT              m_micC;          ///< the middle listening point
    PtT              m_micR;          ///< the treble-side listening point
    double           m_lmax;          ///< the longest string, m
    double           m_m;             ///< the board's mass per area, kg/m^2
    double           m_dx;            ///< its bending stiffness across the grain, N m
    double           m_dy;            ///< ... along the grain
    double           m_d12;           ///< ... the coupling term
    double           m_d66;           ///< ... the torsion term
    double           m_loss0;         ///< the loss factor at 0 Hz
    double           m_loss1;         ///< its rise per kHz
    double           m_hardness;      ///< factor on the felt's stiffness
    double           m_strikeShift;   ///< shift of the strike point (deeper into the string: duller)
    double           m_stringLoss;    ///< factor on the strings' high-frequency losses
};

/**
 * @brief Instrument @p which (PianoInstrument), clamped.
 * @param[in] which  the instrument
 * @return the instrument
 */
const Instrument &instrument( int which )
{
    static const std::vector<PtT> GrandOutline = { { 0, 0 },      { 1, 0 },       { 1, 0.12 },    { 0.93, 0.35 },
                                                   { 0.8, 0.55 }, { 0.62, 0.72 }, { 0.42, 0.86 }, { 0.22, 0.96 },
                                                   { 0.1, 1.0 },  { 0, 1.0 } };
    static const std::vector<PtT> Rect = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
    static const Instrument       Instr[PianoInstruments] = {
        { 1.45,
          1.80,
          GrandOutline,
          { { 0.88, 0.10 }, { 0.66, 0.33 }, { 0.46, 0.52 }, { 0.30, 0.66 }, { 0.19, 0.76 } },
          { { 0.10, 0.80 }, { 0.20, 0.92 } },
          { 0.28, 0.62 },
          { 0.5, 0.45 },
          { 0.72, 0.28 },
          1.95,
          5.2,
          6600.0,
          2100.0,
          1050.0,
          120.0,
          0.02,
          0.01,
          1.0,
          0.0,
          1.0 },
        { 1.40,
          1.40,
          GrandOutline,
          { { 0.88, 0.10 }, { 0.66, 0.33 }, { 0.46, 0.52 }, { 0.30, 0.66 }, { 0.19, 0.76 } },
          { { 0.10, 0.80 }, { 0.20, 0.92 } },
          { 0.28, 0.62 },
          { 0.5, 0.45 },
          { 0.72, 0.28 },
          1.50,
          5.0,
          6300.0,
          2040.0,
          1020.0,
          120.0,
          0.021,
          0.01,
          1.0,
          0.0,
          1.0 },
        { 1.42,
          1.10,
          Rect,
          { { 0.86, 0.15 }, { 0.62, 0.40 }, { 0.40, 0.58 }, { 0.26, 0.70 } },
          { { 0.12, 0.72 }, { 0.20, 0.88 } },
          { 0.28, 0.62 },
          { 0.5, 0.45 },
          { 0.72, 0.28 },
          1.22,
          4.6,
          5700.0,
          1860.0,
          960.0,
          108.0,
          0.022,
          0.011,
          1.0,
          0.0,
          1.0 },
        // The "leicht dumpf" piano of Dok. 5 (a K2000's): an upright, soft felt struck deeper, a board that lets go early.
        { 1.42,
          1.10,
          Rect,
          { { 0.86, 0.15 }, { 0.62, 0.40 }, { 0.40, 0.58 }, { 0.26, 0.70 } },
          { { 0.12, 0.72 }, { 0.20, 0.88 } },
          { 0.28, 0.62 },
          { 0.5, 0.45 },
          { 0.72, 0.28 },
          1.22,
          4.6,
          5700.0,
          1860.0,
          960.0,
          108.0,
          0.035,
          0.02,
          0.4,
          0.3,
          1.4 },
    };
    return Instr[std::clamp( which, 0, PianoInstruments - 1 )];
}

/**
 * @brief Polyline @p p scaled from the unit square to @p w by @p d metres.
 * @param[in] p  the polyline
 * @param[in] w  the width in metres
 * @param[in] d  the depth in metres
 * @return the polyline scaled
 */
std::vector<PtT> scaled( const std::vector<PtT> &p, double w, double d )
{
    std::vector<PtT> o;
    for ( const PtT &q : p ) o.push_back( { q[0] * w, q[1] * d } );
    return o;
}

/**
 * @brief The point at arc parameter @p t (0 .. 1) of a polyline.
 * @param[in] p  the polyline
 * @param[in] t  the arc parameter, 0..1
 * @return the point
 */
PtT alongPolyline( const std::vector<PtT> &p, double t )
{
    double total = 0.0;
    for ( size_t i = 0; i + 1 < p.size(); ++i ) total += std::hypot( p[i + 1][0] - p[i][0], p[i + 1][1] - p[i][1] );
    double want = std::clamp( t, 0.0, 1.0 ) * total;
    for ( size_t i = 0; i + 1 < p.size(); ++i )
    {
        const double len = std::hypot( p[i + 1][0] - p[i][0], p[i + 1][1] - p[i][1] );
        if ( want <= len || i + 2 == p.size() )
        {
            const double u = len > 0.0 ? std::min( 1.0, want / len ) : 0.0;
            return { p[i][0] + u * ( p[i + 1][0] - p[i][0] ), p[i][1] + u * ( p[i + 1][1] - p[i][1] ) };
        }
        want -= len;
    }
    return p.back();
}

/**
 * @brief The length of polyline @p p.
 * @param[in] p  the polyline
 * @return its length
 */
double polylineLength( const std::vector<PtT> &p )
{
    double total = 0.0;
    for ( size_t i = 0; i + 1 < p.size(); ++i ) total += std::hypot( p[i + 1][0] - p[i][0], p[i + 1][1] - p[i][1] );
    return total;
}

/**
 * @brief The board of an instrument: the plate's modes, cached (it does not depend on the knobs).
 * @param[in] which  the instrument
 * @return the plate's modes
 */
const PlateModes &boardModes( int which )
{
    static std::mutex                mtx;
    static std::map<int, PlateModes> cache;
    std::lock_guard<std::mutex>      lock( mtx );
    auto                             it = cache.find( which );
    if ( it != cache.end() ) return it->second;
    const Instrument &ins = instrument( which );
    PlateSpec         ps;
    ps.m_a = ins.m_width;
    ps.m_b = ins.m_depth;
    ps.m_dx = ins.m_dx;
    ps.m_dy = ins.m_dy;
    ps.m_d12 = ins.m_d12;
    ps.m_d66 = ins.m_d66;
    ps.m_m = ins.m_m;
    ps.m_outline = scaled( ins.m_outline, ins.m_width, ins.m_depth );
    ps.m_beams.push_back( Beam{ scaled( ins.m_mainBridge, ins.m_width, ins.m_depth ), 470.0, 0.53 } );
    ps.m_beams.push_back( Beam{ scaled( ins.m_bassBridge, ins.m_width, ins.m_depth ), 300.0, 0.45 } );
    ps.m_rim = 2e7;
    ps.m_nx = 18;
    ps.m_ny = 18;
    ps.m_grid = 0.015;
    return cache.emplace( which, solvePlate( ps, 200 ) ).first->second;
}

// ------------------------------------------------------------------------------------------------ the scale

/**
 * @brief Piecewise-linear interpolation over key indices (0 .. 87).
 * @param[in] key  the key index, 0..87
 * @param[in] pts  the (key, value) points
 * @return the value at the key
 */
double overKeys( double key, std::initializer_list<std::pair<double, double>> pts )
{
    const auto *b = pts.begin();
    const auto *e = pts.end();
    if ( key <= b->first )
    {
        const auto &p0 = b[0];
        const auto &p1 = b[1];
        return p0.second + ( key - p0.first ) * ( p1.second - p0.second ) / ( p1.first - p0.first );
    }
    for ( const auto *p = b; p + 1 != e; ++p )
        if ( key <= p[1].first )
            return p[0].second + ( key - p[0].first ) * ( p[1].second - p[0].second ) / ( p[1].first - p[0].first );
    const auto &p0 = e[-2];
    const auto &p1 = e[-1];
    return p0.second + ( key - p0.first ) * ( p1.second - p0.second ) / ( p1.first - p0.first );
}

constexpr double SteelE = 2.0e11;     ///< steel's Young's modulus, Pa
constexpr double SteelRho = 7850.0;   ///< steel's density, kg/m^3

/**
 * @brief The strings' data of every key (length, wire, tension, B) before the tuning.
 * @param[in,out] d    the design
 * @param[in]     ins  the instrument
 */
void scaleStrings( PianoDesign &d, const Instrument &ins )
{
    for ( int k = 0; k < PianoKeys; ++k )
    {
        PianoKey &key = d.m_keys[static_cast<size_t>( k )];
        key.m_midi = PianoLowKey + k;
        const double f = midiToHz( key.m_midi );
        // Length: the plain-wire law L ~ f^-0.9 from C8's 5.2 cm, saturating at the case's longest string.
        const double lpw = 0.052 * std::pow( 4186.0 / f, 0.9 );
        key.m_length = std::pow( std::pow( lpw, -3.0 ) + std::pow( ins.m_lmax, -3.0 ), -1.0 / 3.0 );
        key.m_wound = key.m_midi < PianoBassBreak;
        key.m_strings = key.m_midi < 29 ? 1 : key.m_wound ? 2 : 3;
        double core;
        if ( !key.m_wound )
        {
            // Plain wire: 0.775 mm at C8 to 1.2 mm at the break; the tension follows (about 700 to 800 N).
            const double x = std::pow( ( 108.0 - key.m_midi ) / ( 108.0 - PianoBassBreak ), 1.3 );
            core = ( 0.775 + 0.425 * x ) * 1e-3;
            key.m_mu = SteelRho * PiD * core * core / 4.0;
            key.m_tension = key.m_mu * std::pow( 2.0 * key.m_length * f, 2.0 );
        }
        else
        {
            // Wound: the tension rises from 1100 N at the break to 1700 N at A0, the core from 1.25 to 1.6 mm; the
            // winding brings the mass the pitch needs.
            const double x = ( PianoBassBreak - 1.0 - key.m_midi ) / ( PianoBassBreak - 1.0 - PianoLowKey );
            key.m_tension = 1100.0 + 600.0 * x;
            core = ( 1.25 + 0.35 * x ) * 1e-3;
            key.m_mu = key.m_tension / std::pow( 2.0 * key.m_length * f, 2.0 );
        }
        key.m_coreArea = PiD * core * core / 4.0;
        key.m_B = std::pow( PiD, 3.0 ) * SteelE * std::pow( core, 4.0 ) /
                  ( 64.0 * key.m_tension * key.m_length * key.m_length ) * d.m_spec.m_inharm;
        key.m_z0 = std::sqrt( key.m_tension * key.m_mu );
        key.m_damper = key.m_midi <= 88;
        // The strike point: an eighth of the length, towards a sixteenth in the top octave and a half.
        key.m_strikeRatio =
            ( key.m_midi < 88 ? 0.122 : 0.122 - ( key.m_midi - 88 ) * ( 0.122 - 0.065 ) / 20.0 ) *
            ( 1.0 + 0.2 * std::clamp( static_cast<double>( d.m_spec.m_strike ) + ins.m_strikeShift, -1.5, 1.5 ) );
        // The hammer (Chaigne and Askenfelt 1994): the effective mass their stiffnesses were fitted with (C2 4.9 g, C4
        // 2.97 g, C7 2.2 g; the head's own mass is larger, the shank's flexibility takes part of it), stiffness and
        // exponent over the keyboard.
        const double kk = k;
        key.m_hammerMass = std::exp(
            overKeys( kk, { { 15, std::log( 0.0049 ) }, { 39, std::log( 0.00297 ) }, { 75, std::log( 0.0022 ) } } ) );
        const double strip = std::clamp( static_cast<double>( d.m_spec.m_strip ), 0.0, 1.0 );
        key.m_hammerP = overKeys( kk, { { 0, 2.3 }, { 39, 2.5 }, { 87, 3.2 } } ) - 0.5 * strip;
        const double logK = overKeys( kk, { { 15, 8.6 }, { 39, 9.65 }, { 75, 11.0 } } );
        key.m_hammerEps = 0.85;
        const double felt =
            std::exp( std::log( std::max( 1e-3, static_cast<double>( d.m_spec.m_felt ) ) ) *
                      overKeys( kk, { { 39, 1.0 }, { 75, static_cast<double>( d.m_spec.m_feltTreble ) } } ) );
        key.m_q0 = std::pow( 10.0, logK ) * d.m_spec.m_hardness * felt * ins.m_hardness / ( 1.0 - key.m_hammerEps );
        key.m_hammerTau =
            std::exp( overKeys( kk, { { 0, std::log( 15e-6 ) }, { 87, std::log( 4e-6 ) } } ) ) * ( 1.0 + strip );
        if ( d.m_spec.m_hammerModel == 1 )
        {
            // Stulov's measured set (PianoSpec::m_hammerModel): N the hammer's number from the lowest key.
            const double N = kk + 1.0, x = ( N - 1.0 ) / 87.0;
            key.m_hammerMass = 1e-3 * ( 11.074 - 0.074 * N + 0.0001 * N * N );
            key.m_hammerP = 3.0 + 1.0 * x - 0.5 * strip;
            key.m_hammerEps = 1.0 - 0.01 * ( 1.0 - 0.7 * x );
            key.m_hammerTau = 2.4e-6 * ( 1.0 - 0.4 * x ) * ( 1.0 + strip );
            // F0 in N/mm^p, the compression in metres: times 1000^p.
            key.m_q0 = 15500.0 * std::exp( 0.059 * N ) * std::pow( 1000.0, key.m_hammerP ) * d.m_spec.m_hardness *
                       felt * ins.m_hardness;
            key.m_hammerExact = true;
        }
        key.m_oversample = key.m_midi >= 84 ? 8 : 4;
    }
}

/**
 * @brief The stretched tuning from the inharmonicity (PianoDesign.h): the fundamentals f0 of the ideal strings. A3 to A4
 *        equal-tempered; above, a note's first partial on the second of the note an octave under it; below, a note's
 *        fourth partial on the second of the note an octave above it (the sixth on the third in the lowest octave).
 * @param[in,out] d  the design
 */
void tune( PianoDesign &d )
{
    auto partial = [&]( const PianoKey &k, int n, double f0 ) { return n * f0 * std::sqrt( 1.0 + k.m_B * n * n ); };
    std::vector<double> f1( PianoKeys );
    for ( int m = 57; m <= 69; ++m ) f1[static_cast<size_t>( m - PianoLowKey )] = midiToHz( m );
    for ( int m = 70; m <= 108; ++m )
    {
        const PianoKey &lo = d.m_keys[static_cast<size_t>( m - 12 - PianoLowKey )];
        const PianoKey &hi = d.m_keys[static_cast<size_t>( m - PianoLowKey )];
        const double    loF0 = f1[static_cast<size_t>( m - 12 - PianoLowKey )] / std::sqrt( 1.0 + lo.m_B );
        const double    target = partial( lo, 2, loF0 );   // the lower note's second partial
        const double    et = 2.0 * f1[static_cast<size_t>( m - 12 - PianoLowKey )];
        f1[static_cast<size_t>( m - PianoLowKey )] =
            et * std::pow( target / et, static_cast<double>( d.m_spec.m_stretch ) );
        (void)hi;
    }
    for ( int m = 56; m >= PianoLowKey; --m )
    {
        const PianoKey &lo = d.m_keys[static_cast<size_t>( m - PianoLowKey )];
        const PianoKey &hi = d.m_keys[static_cast<size_t>( m + 12 - PianoLowKey )];
        const int       a = m < 33 ? 6 : 4, b = a / 2;
        const double    hiF0 = f1[static_cast<size_t>( m + 12 - PianoLowKey )] / std::sqrt( 1.0 + hi.m_B );
        // a f0 sqrt(1 + B a^2) = the upper note's partial b
        const double loF0 = partial( hi, b, hiF0 ) / ( a * std::sqrt( 1.0 + lo.m_B * a * a ) );
        const double exact = loF0 * std::sqrt( 1.0 + lo.m_B );
        const double et = 0.5 * f1[static_cast<size_t>( m + 12 - PianoLowKey )];
        f1[static_cast<size_t>( m - PianoLowKey )] =
            et * std::pow( exact / et, static_cast<double>( d.m_spec.m_stretch ) );
    }
    for ( int k = 0; k < PianoKeys; ++k )
    {
        PianoKey &key = d.m_keys[static_cast<size_t>( k )];
        key.m_f0 = f1[static_cast<size_t>( k )] / std::sqrt( 1.0 + key.m_B );
        // The tension that tunes it (the length and the wire stay).
        key.m_tension = key.m_mu * std::pow( 2.0 * key.m_length * key.m_f0, 2.0 );
        key.m_z0 = std::sqrt( key.m_tension * key.m_mu );
    }
}

// ------------------------------------------------------------------------------------------------ the board

/**
 * @brief The admittance at a point given its mode shapes (the modal sum plus the ribbed plate above the modes).
 * @param[in] b      the board
 * @param[in] shape  the point's mode shapes
 * @param[in] hz     the frequency
 * @return the admittance in s/kg
 */
cd admittanceAt( const PianoBoard &b, const float *shape, double hz )
{
    const double w = 2.0 * PiD * hz;
    cd           y = 0.0;
    for ( size_t n = 0; n < b.m_freq.size(); ++n )
    {
        const double wn = 2.0 * PiD * b.m_freq[n];
        const double phi = shape[n];
        y += cd( 0.0, w ) * phi * phi / cd( wn * wn - w * w, b.m_loss[n] * wn * w );
    }
    const double fc = 0.85 * b.m_modeTop;
    y += b.m_yInf / ( 1.0 + std::pow( fc / std::max( hz, 1.0 ), 4.0 ) );
    return y;
}

/**
 * @brief The board of @p d: its modes from @p pm, their shapes at the regions, the listening points and the keys' bridge
 *        points, the high bank (@p seed: its spread).
 * @param[in,out] d     the design
 * @param[in]     ins   the instrument
 * @param[in]     pm    the plate's modes
 * @param[in]     seed  the high bank's spread
 */
void designBoard( PianoDesign &d, const Instrument &ins, const PlateModes &pm, uint64_t seed )
{
    PianoBoard  &b = d.m_board;
    const double T = 1.0 / d.m_sampleRate;
    int          count = 0;
    while ( count < static_cast<int>( pm.m_freq.size() ) && pm.m_freq[static_cast<size_t>( count )] < 1200.0 ) ++count;
    count = std::max( count, 1 );
    b.m_modeTop = pm.m_freq[static_cast<size_t>( count - 1 )];
    b.m_modes.resize( count );
    const int P = b.m_modes.m_padded;
    b.m_freq.assign( static_cast<size_t>( count ), 0.0 );
    b.m_loss.assign( static_cast<size_t>( count ), 0.0 );
    b.m_shape.assign( static_cast<size_t>( PianoRegions * P ), 0.0f );
    b.m_micL.assign( static_cast<size_t>( P ), 0.0f );
    b.m_micC.assign( static_cast<size_t>( P ), 0.0f );
    b.m_micR.assign( static_cast<size_t>( P ), 0.0f );
    b.m_accR.assign( static_cast<size_t>( P ), 0.0f );
    b.m_accI.assign( static_cast<size_t>( P ), 0.0f );
    b.m_keyShape.assign( static_cast<size_t>( PianoKeys * count ), 0.0f );
    const std::vector<PtT> mainB = scaled( ins.m_mainBridge, ins.m_width, ins.m_depth ),
                           bassB = scaled( ins.m_bassBridge, ins.m_width, ins.m_depth );
    // The region points: twelve along the long bridge, four along the bass bridge.
    PtT region[PianoRegions];
    for ( int r = 0; r < PianoMainRegions; ++r ) region[r] = alongPolyline( mainB, r / ( PianoMainRegions - 1.0 ) );
    for ( int r = PianoMainRegions; r < PianoRegions; ++r )
        region[r] = alongPolyline( bassB, ( r - PianoMainRegions ) / ( PianoRegions - PianoMainRegions - 1.0 ) );
    const PtT mics[3] = { { ins.m_micL[0] * ins.m_width, ins.m_micL[1] * ins.m_depth },
                          { ins.m_micC[0] * ins.m_width, ins.m_micC[1] * ins.m_depth },
                          { ins.m_micR[0] * ins.m_width, ins.m_micR[1] * ins.m_depth } };
    for ( int n = 0; n < count; ++n )
    {
        const double f = pm.m_freq[static_cast<size_t>( n )], w = 2.0 * PiD * f;
        const double eta = ( ins.m_loss0 + ins.m_loss1 * f / 1000.0 ) * d.m_spec.m_boardLoss;
        b.m_freq[static_cast<size_t>( n )] = f;
        b.m_loss[static_cast<size_t>( n )] = eta;
        const double sigma = 0.5 * eta * w;
        const cd     lam( -sigma, std::sqrt( std::max( 0.0, w * w - sigma * sigma ) ) );
        const cd     p = std::exp( lam * T ), g = ( p - 1.0 ) / lam;
        b.m_modes.m_pr[static_cast<size_t>( n )] = static_cast<float>( p.real() );
        b.m_modes.m_pi[static_cast<size_t>( n )] = static_cast<float>( p.imag() );
        b.m_modes.m_gr[static_cast<size_t>( n )] = static_cast<float>( g.real() );
        b.m_modes.m_gi[static_cast<size_t>( n )] = static_cast<float>( g.imag() );
        for ( int r = 0; r < PianoRegions; ++r )
            b.m_shape[static_cast<size_t>( r * P + n )] =
                static_cast<float>( pm.shape( n, region[r][0], region[r][1] ) );
        // Radiation: the far field of a baffled plate is its acceleration, heard here at three listening points
        // (referred to 500 Hz), the lowest modes (little net volume) held back.
        const double corner = static_cast<double>( d.m_spec.m_bodyCorner );
        const double rad = f * f / ( f * f + corner * corner ) / ( 2.0 * PiD * 500.0 );
        b.m_micL[static_cast<size_t>( n )] = static_cast<float>( pm.shape( n, mics[0][0], mics[0][1] ) * rad );
        b.m_micC[static_cast<size_t>( n )] = static_cast<float>( pm.shape( n, mics[1][0], mics[1][1] ) * rad );
        b.m_micR[static_cast<size_t>( n )] = static_cast<float>( pm.shape( n, mics[2][0], mics[2][1] ) * rad );
        if ( d.m_spec.m_narrow > 0.0f )
        {
            const double open = std::clamp( std::log2( f / 200.0 ) / std::log2( 1200.0 / 200.0 ), 0.0, 1.0 );
            const float  one = static_cast<float>( d.m_spec.m_narrow * ( 1.0 - open ) );
            float       &l = b.m_micL[static_cast<size_t>( n )], &rr = b.m_micR[static_cast<size_t>( n )];
            // Every point hears the mode with the same sign and its whole power: with the middle alone, the modes that
            // stand against each other left and right were lost, and C sharp 3 had no fundamental. The middle's own
            // point as well: the page's width mixes it in (Piano::setSpec), and its sign put other notes out.
            const float both = std::copysign( std::sqrt( 0.5f * ( l * l + rr * rr ) ), l + rr );
            l += one * ( both - l );
            rr += one * ( both - rr );
            b.m_micC[static_cast<size_t>( n )] += one * ( both - b.m_micC[static_cast<size_t>( n )] );
        }
        b.m_accR[static_cast<size_t>( n )] = static_cast<float>( -2.0 * sigma );
        b.m_accI[static_cast<size_t>( n )] = static_cast<float>( ( w * w - sigma * sigma ) / w );
    }
    // Every key's own bridge point (for its admittance).
    for ( int k = 0; k < PianoKeys; ++k )
    {
        const int midi = PianoLowKey + k;
        const PtT at =
            midi >= PianoBassBreak
                ? alongPolyline( mainB, ( 108.0 - midi ) / ( 108.0 - PianoBassBreak ) )
                : alongPolyline( bassB, ( PianoBassBreak - 1.0 - midi ) / ( PianoBassBreak - 1.0 - PianoLowKey ) );
        for ( int n = 0; n < count; ++n )
            b.m_keyShape[static_cast<size_t>( k * count + n )] = static_cast<float>( pm.shape( n, at[0], at[1] ) );
    }
    // The ribbed plate's characteristic mobility, and the high bank above the modes: log-spaced resonators whose shapes
    // along the bridges are waves of the plate's bending wavenumber (the rib waveguides of Ege et al. 2013).
    const double dEq = std::sqrt( ins.m_dx * ins.m_dy );
    b.m_yInf = 1.0 / ( 8.0 * std::sqrt( dEq * ins.m_m ) );
    const double fLo = 0.85 * b.m_modeTop, fHi = std::min( 0.45 * d.m_sampleRate, 18000.0 );
    const int    H = std::max( 1, static_cast<int>( std::ceil( std::log2( fHi / fLo ) * 8.5 ) ) );
    b.m_high.resize( H );
    const int HP = b.m_high.m_padded;
    b.m_highShape.assign( static_cast<size_t>( PianoRegions * HP ), 0.0f );
    b.m_highL.assign( static_cast<size_t>( HP ), 0.0f );
    b.m_highR.assign( static_cast<size_t>( HP ), 0.0f );
    b.m_highAcc.assign( static_cast<size_t>( PianoRegions * HP ), 0.0f );
    Rng r;
    r.seed( mixSeed( seed, 0x48494748ull ) );   // "HIGH"
    const double mainLen = polylineLength( mainB );
    double       pos[PianoRegions];
    for ( int q = 0; q < PianoMainRegions; ++q ) pos[q] = mainLen * q / ( PianoMainRegions - 1.0 );
    for ( int q = PianoMainRegions; q < PianoRegions; ++q )
        pos[q] = mainLen + 0.3 +
                 polylineLength( bassB ) * ( q - PianoMainRegions ) / ( PianoRegions - PianoMainRegions - 1.0 );
    const double Q = 1.0 / ( std::pow( 2.0, 1.0 / 8.5 ) - 1.0 );
    b.m_highHz.clear();
    b.m_highZeta = 1.0 / ( 2.0 * Q );
    for ( int j = 0; j < H; ++j )
    {
        const double f = fLo * std::pow( fHi / fLo, ( j + 0.5 ) / H ), w = 2.0 * PiD * f;
        b.m_highHz.push_back( f );
        const double sigma = w / ( 2.0 * Q );
        const cd     lam( -sigma, w );
        const cd     p = std::exp( lam * T ), g = ( p - 1.0 ) / lam;
        b.m_high.m_pr[static_cast<size_t>( j )] = static_cast<float>( p.real() );
        b.m_high.m_pi[static_cast<size_t>( j )] = static_cast<float>( p.imag() );
        b.m_high.m_gr[static_cast<size_t>( j )] = static_cast<float>( g.real() );
        b.m_high.m_gi[static_cast<size_t>( j )] = static_cast<float>( g.imag() );
        const double kb = std::pow( w * w * ins.m_m / dEq, 0.25 ) / ( 2.0 * PiD );
        const double psi = r.uniform();
        for ( int q = 0; q < PianoRegions; ++q )
            b.m_highShape[static_cast<size_t>( q * HP + j )] =
                static_cast<float>( std::cos( 2.0 * PiD * ( kb * pos[q] + psi ) ) );
        // A resonator's peak on a unit force is 1 / (2 sigma) of its state: 2 sigma Y_inf makes the bank's mean the
        // plate's mobility; the listening points see it with their own signs.
        const double c = 2.0 * sigma * b.m_yInf * f / 500.0 *
                         std::pow( 10.0, d.m_spec.m_highBank / 20.0 );   // and the acceleration, as the modes
        // The bridge's own acceleration, what drives the free strings: the plate's mobility times w, everywhere as much (the
        // field is diffuse up here; on the waves' crests and nodes one key rang along 14 dB louder than the next).
        for ( int q = 0; q < PianoRegions; ++q )
            b.m_highAcc[static_cast<size_t>( q * HP + j )] =
                std::copysign( static_cast<float>( 2.0 * std::sqrt( 2.0 ) * sigma * b.m_yInf * w ),
                               b.m_highShape[static_cast<size_t>( q * HP + j )] );
        // The sign first, then how much: two draws in one expression have no order in C++, and icx took them the other way round
        // than MSVC, by whose board the keys are voiced -- the shipped pianos' keys lay up to 3.8 dB apart (28.12.2026).
        const auto heard = [&]
        {
            const double sign = r.uniform() < 0.5f ? -1.0 : 1.0;
            return static_cast<float>( c * ( 0.5 + 0.5 * r.uniform() ) * sign );
        };
        b.m_highL[static_cast<size_t>( j )] = heard();
        b.m_highR[static_cast<size_t>( j )] = heard();
    }
}

// ------------------------------------------------------------------------------------------------ the strings

/**
 * @brief The roots of prod(z - s_j) + kappa sum_j prod_(l != j)(z - s_l) (Durand-Kerner), n <= 3.
 * @param[in]  s      the strings' poles
 * @param[in]  n      their count, at most 3
 * @param[in]  kappa  the coupling
 * @param[out] roots  the roots
 */
void courseEigen( const cd *s, int n, cd kappa, cd *roots )
{
    auto poly = [&]( cd z )
    {
        cd prod = 1.0, sum = 0.0;
        for ( int j = 0; j < n; ++j )
        {
            prod *= ( z - s[j] );
            cd p = 1.0;
            for ( int l = 0; l < n; ++l )
                if ( l != j ) p *= ( z - s[l] );
            sum += p;
        }
        return prod + kappa * sum;
    };
    for ( int m = 0; m < n; ++m ) roots[m] = s[m] - kappa + cd( 0.0, 1e-3 * ( m + 1 ) );
    for ( int it = 0; it < 200; ++it )
    {
        double moved = 0.0, scale = 1e-300;
        for ( int m = 0; m < n; ++m )
        {
            cd den = 1.0;
            for ( int l = 0; l < n; ++l )
                if ( l != m ) den *= ( roots[m] - roots[l] );
            if ( std::abs( den ) < 1e-300 ) den = 1e-300;
            const cd step = poly( roots[m] ) / den;
            roots[m] -= step;
            moved = std::max( moved, std::abs( step ) );
            scale = std::max( scale, std::abs( roots[m] ) );
        }
        if ( moved < 1e-13 * scale ) break;
    }
}

/**
 * @brief sin(x) / x, 1 at 0.
 * @param[in] x  the argument
 * @return sin(x) / x
 */
double sinc( double x )
{
    return std::fabs( x ) < 1e-9 ? 1.0 : std::sin( x ) / x;
}

/** @brief Where a key meets the board: the first of two region points of its bridge and their shares. */
struct PianoKeyPlace
{
    int    m_region = 0;   ///< the first region point
    double m_w0 = 1.0;     ///< its share of the force
    double m_w1 = 0.0;     ///< the next one's
};

/**
 * @brief Where the key @p midi meets the board.
 * @param[in] midi  its MIDI note
 * @return the place on its bridge
 */
PianoKeyPlace keyPlace( int midi )
{
    PianoKeyPlace p;
    if ( midi >= PianoBassBreak )
    {
        const double t = ( 108.0 - midi ) / ( 108.0 - PianoBassBreak ) * ( PianoMainRegions - 1 );
        p.m_region = std::min( static_cast<int>( t ), PianoMainRegions - 2 );
        p.m_w1 = t - p.m_region;
    }
    else
    {
        const double t = ( PianoBassBreak - 1.0 - midi ) / ( PianoBassBreak - 1.0 - PianoLowKey ) *
                         ( PianoRegions - PianoMainRegions - 1 );
        p.m_region = PianoMainRegions + std::min( static_cast<int>( t ), PianoRegions - PianoMainRegions - 2 );
        p.m_w1 = t - ( p.m_region - PianoMainRegions );
    }
    p.m_w0 = 1.0 - p.m_w1;
    return p;
}

/**
 * @brief The power the board passes from key @p k's bridge point to the two listening points at @p hz (at the page's usual
 *        width), their mean, with the high bank.
 * @param[in] b   the board
 * @param[in] k   the key
 * @param[in] hz  the frequency
 * @return the power, on the scale of the board's own output
 */
double boardPower( const PianoBoard &b, int k, double hz )
{
    const double w = 2.0 * PiD * hz;
    const size_t count = b.m_freq.size();
    const cd     s( 0.0, w );
    cd           left = 0.0, right = 0.0;
    // Where the force really enters: between two of the bridge's regions, as the voice plays it, not at the key's own point.
    const PianoKeyPlace at = keyPlace( PianoLowKey + k );
    const size_t        P = static_cast<size_t>( b.m_modes.m_padded );
    for ( size_t n = 0; n < count; ++n )
    {
        const double wn = 2.0 * PiD * b.m_freq[n], sigma = 0.5 * b.m_loss[n] * wn;
        const cd     lam( -sigma, std::sqrt( std::max( 0.0, wn * wn - sigma * sigma ) ) );
        const cd     a( b.m_accR[n], b.m_accI[n] );
        const cd     h = 0.5 * ( a / ( s - lam ) + std::conj( a ) / ( s - std::conj( lam ) ) ) *
                         ( at.m_w0 * b.m_shape[static_cast<size_t>( at.m_region ) * P + n] +
                           at.m_w1 * b.m_shape[static_cast<size_t>( at.m_region + 1 ) * P + n] );
        left += h * ( ( 1.0 - UsualWidth ) * b.m_micC[n] + UsualWidth * b.m_micL[n] );
        right += h * ( ( 1.0 - UsualWidth ) * b.m_micC[n] + UsualWidth * b.m_micR[n] );
    }
    const size_t H = static_cast<size_t>( b.m_high.m_padded );
    for ( size_t j = 0; j < b.m_highHz.size(); ++j )
    {
        const double wn = 2.0 * PiD * b.m_highHz[j];
        const cd     lam( -wn * b.m_highZeta, wn );
        const double shape = at.m_w0 * b.m_highShape[static_cast<size_t>( at.m_region ) * H + j] +
                             at.m_w1 * b.m_highShape[static_cast<size_t>( at.m_region + 1 ) * H + j];
        const cd     h = 0.5 * ( 1.0 / ( s - lam ) + 1.0 / ( s - std::conj( lam ) ) ) * shape;
        left += h * static_cast<double>( b.m_highL[j] );
        right += h * static_cast<double>( b.m_highR[j] );
    }
    return 0.5 * ( std::norm( left ) + std::norm( right ) );
}

/**
 * @brief The power of the acceleration at the bridge's regions, their mean, for key @p k's unit force at @p hz: what the
 *        free strings hear of a note, where boardPower is what the room hears of it.
 * @param[in] b     the board
 * @param[in] k     the key
 * @param[in] hz    the frequency
 * @param[in] high  the high bank's share (PianoSpec::m_symHigh)
 * @return the power
 */
double drivePower( const PianoBoard &b, int k, double hz, double high )
{
    const double        w = 2.0 * PiD * hz;
    const cd            s( 0.0, w );
    const PianoKeyPlace at = keyPlace( PianoLowKey + k );
    const size_t        P = static_cast<size_t>( b.m_modes.m_padded ), H = static_cast<size_t>( b.m_high.m_padded );
    cd                  there[PianoRegions] = {};
    for ( size_t n = 0; n < b.m_freq.size(); ++n )
    {
        const double wn = 2.0 * PiD * b.m_freq[n], sigma = 0.5 * b.m_loss[n] * wn;
        const cd     lam( -sigma, std::sqrt( std::max( 0.0, wn * wn - sigma * sigma ) ) );
        const cd     a( b.m_accR[n], b.m_accI[n] );
        const cd     h = 0.5 * ( a / ( s - lam ) + std::conj( a ) / ( s - std::conj( lam ) ) ) *
                         ( at.m_w0 * b.m_shape[static_cast<size_t>( at.m_region ) * P + n] +
                           at.m_w1 * b.m_shape[static_cast<size_t>( at.m_region + 1 ) * P + n] );
        for ( size_t r = 0; r < PianoRegions; ++r ) there[r] += h * static_cast<double>( b.m_shape[r * P + n] );
    }
    for ( size_t j = 0; j < b.m_highHz.size(); ++j )
    {
        const double wn = 2.0 * PiD * b.m_highHz[j];
        const cd     lam( -wn * b.m_highZeta, wn );
        const cd     h = 0.5 * high * ( 1.0 / ( s - lam ) + 1.0 / ( s - std::conj( lam ) ) ) *
                         ( at.m_w0 * b.m_highShape[static_cast<size_t>( at.m_region ) * H + j] +
                           at.m_w1 * b.m_highShape[static_cast<size_t>( at.m_region + 1 ) * H + j] );
        for ( size_t r = 0; r < PianoRegions; ++r ) there[r] += h * static_cast<double>( b.m_highAcc[r * H + j] );
    }
    double sum = 0.0;
    for ( const cd &x : there ) sum += std::norm( x );
    return sum / PianoRegions;
}

/**
 * @brief How much of the drive a free partial at each key's pitch hears (PianoBoard::m_symEven). A key whose place radiates
 *        badly is voiced louder, and the free strings heard that: with the pedal down E6 rang along 10 dB louder than its
 *        neighbours. They hear what the note radiates instead, on the line through the keys around it.
 * @param[in,out] d  the design, its board done and its keys tuned
 */
void evenDrive( PianoDesign &d )
{
    PianoBoard &b = d.m_board;
    double      db[PianoKeys];
    for ( int k = 0; k < PianoKeys; ++k )
    {
        const double hz = d.m_keys[static_cast<size_t>( k )].m_f0;
        db[k] = 10.0 * std::log10( std::max( boardPower( b, k, hz ), 1e-30 ) /
                                   std::max( drivePower( b, k, hz, d.m_spec.m_symHigh ), 1e-30 ) );
    }
    b.m_symEven.assign( PianoKeys, 1.0f );
    for ( int k = 0; k < PianoKeys; ++k )
    {
        double    sum = 0.0;
        const int lo = std::max( 0, k - 6 ), hi = std::min( PianoKeys - 1, k + 6 );
        for ( int i = lo; i <= hi; ++i ) sum += db[i];
        b.m_symEven[static_cast<size_t>( k )] =
            static_cast<float>( std::pow( 10.0, std::clamp( db[k] - sum / ( hi - lo + 1 ), -15.0, 15.0 ) / 20.0 ) );
    }
}

/**
 * @brief The mean of @p of over an octave around @p hz: what a peak or a hole is measured against.
 * @param[in] hz  the frequency
 * @param[in] of  the function of the frequency
 * @return its mean at thirteen places
 */
template <typename Fn>
double octaveMean( double hz, Fn of )
{
    double sum = 0.0;
    for ( int i = -6; i <= 6; ++i ) sum += of( hz * std::pow( 2.0, i / 12.0 ) );
    return sum / 13.0;
}

/**
 * @brief The voicing table (PianoSpec::m_voice) for partial @p n of the key @p midi, with the key's own level (m_key)
 *        and its own brightness (m_keyOver).
 * @param[in] spec  the specification
 * @param[in] midi  the key's MIDI note
 * @param[in] n     the partial
 * @return the gain, a factor
 */
double voicedPartial( const PianoSpec &spec, int midi, int n )
{
    auto between = []( const int *at, int count, double x, int &i, double &u, bool logs )
    {
        auto of = [&]( int q )
        { return logs ? std::log2( static_cast<double>( at[q] ) ) : static_cast<double>( at[q] ); };
        i = 0;
        while ( i < count - 2 && x > of( i + 1 ) ) ++i;
        u = std::clamp( ( x - of( i ) ) / ( of( i + 1 ) - of( i ) ), 0.0, 1.0 );
    };
    int    k = 0, p = 0;
    double u = 0.0, v = 0.0;
    between( PianoVoiceKey, PianoVoiceKeys, midi, k, u, false );
    between( PianoVoicePartial, PianoVoicePartials, std::log2( static_cast<double>( n ) ), p, v, true );
    auto at = [&]( int kk, int pp )
    { return static_cast<double>( spec.m_voice[static_cast<size_t>( kk * PianoVoicePartials + pp )] ); };
    const double db = ( 1.0 - u ) * ( ( 1.0 - v ) * at( k, p ) + v * at( k, p + 1 ) ) +
                      u * ( ( 1.0 - v ) * at( k + 1, p ) + v * at( k + 1, p + 1 ) );
    const size_t key = static_cast<size_t>( std::clamp( midi - PianoLowKey, 0, PianoKeys - 1 ) );
    const double own = spec.m_key[key] + ( n > 1 ? spec.m_keyOver[key] : 0.0f );
    return std::pow( 10.0, ( db + own ) / 20.0 );
}

/**
 * @brief The coupling kappa = 2 f0 Z0 Y, bounded where a partial meets a board resonance: the perturbation that gives it
 *        holds for weak coupling; where the board's mobility peaks, string and board share the energy instead, and the
 *        partial cannot lose it faster than the board's own mode does. The course's share of the bridge's losses
 *        (N Re kappa) is held under half the board's modal decay rate at that frequency, the phase kept.
 * @param[in] kappa       the coupling
 * @param[in] strings     the strings of the course
 * @param[in] hz          the frequency
 * @param[in] ins         the instrument
 * @param[in] lossFactor  the board's loss factor
 * @return the coupling bounded
 */
cd boundedCoupling( cd kappa, int strings, double hz, const Instrument &ins, double lossFactor )
{
    const double boardSigma = 0.5 * ( ins.m_loss0 + ins.m_loss1 * hz / 1000.0 ) * lossFactor * 2.0 * PiD * hz;
    const double cap = 0.5 * boardSigma / strings;
    // The same bound on the frequency's shift: near a board mode the string's partial is pulled, but by no more than
    // the coupling can carry.
    return cd( std::min( kappa.real(), cap ), std::clamp( kappa.imag(), -0.5 * cap, 0.5 * cap ) );
}

/**
 * @brief Key @p k of @p d: its strings' coupled modes, its hammer, its dampers, its longitudinal and sympathetic modes (@p r:
 *        the condition's mistuning).
 * @param[in,out] d    the design
 * @param[in]     ins  the instrument
 * @param[in]     k    the key
 * @param[in,out] r    the random stream
 */
void designKey( PianoDesign &d, const Instrument &ins, int k, Rng &r )
{
    PianoKey    &key = d.m_keys[static_cast<size_t>( k )];
    const double fs = d.m_sampleRate, T = 1.0 / fs;
    const int    N = key.m_strings;
    // The course: the strings' mistuning (the unison width plus the condition), never quite zero.
    double       cents[3] = { 0.0, 0.0, 0.0 };
    const double u = d.m_spec.m_unison * d.m_spec.m_course;
    if ( N == 2 )
    {
        cents[0] = -0.5 * u;
        cents[1] = 0.5 * u;
    }
    if ( N == 3 )
    {
        cents[0] = -0.5 * u;
        cents[1] = 0.0;
        cents[2] = 0.5 * u;
    }
    for ( int j = 0; j < N; ++j ) cents[j] += d.m_spec.m_condition * r.gaussian() * 0.5 + 0.03 * j;
    double irregular[3];
    for ( int j = 0; j < N; ++j ) irregular[j] = 1.0 + 0.03 * r.bipolar();
    // Una corda (PianoSpec::m_unaCorda): the hammer on the first Ns strings, its force shared among them.
    const int Ns = d.m_spec.m_unaCorda && N >= 2 ? N - 1 : N;
    // The partials up to 12 kHz (or 0.45 fs), at most 140.
    const double fTop = std::min( 0.45 * fs, 12000.0 );
    int          K = 0;
    while ( K < 140 && ( K + 1 ) * key.m_f0 * std::sqrt( 1.0 + key.m_B * ( K + 1 ) * ( K + 1 ) ) < fTop ) ++K;
    key.m_partials = std::max( K, 1 );
    const int KH = std::min( key.m_partials, 20 );   // the horizontal course: the partials that carry its aftersound
    const int total = N * key.m_partials + N * KH;
    key.m_modes.resize( total );
    const int P = key.m_modes.m_padded;
    for ( std::vector<float> *v : { &key.m_spr, &key.m_spi, &key.m_sgr, &key.m_sgi, &key.m_br, &key.m_bi, &key.m_hr,
                                    &key.m_hi, &key.m_dr, &key.m_di, &key.m_omegaT, &key.m_damperSigma } )
        v->assign( static_cast<size_t>( P ), 0.0f );
    const float *shape = &d.m_board.m_keyShape[static_cast<size_t>( k * static_cast<int>( d.m_board.m_freq.size() ) )];
    const double b1 = key.m_wound ? 0.4 : 0.2, b3 = ( key.m_wound ? 1e-8 : 5e-9 ) * ins.m_stringLoss;
    const double hammerWidth = key.m_midi >= 84 ? 0.008 : 0.012;
    // The spectrum profile (PianoSpec::m_tiltBass ..): the partials' drive on the bridge, n^-tilt.
    const double tilt = overKeys( static_cast<double>( k ), { { 3, static_cast<double>( d.m_spec.m_tiltBass ) },
                                                              { 39, static_cast<double>( d.m_spec.m_tiltMid ) },
                                                              { 75, static_cast<double>( d.m_spec.m_tiltTreble ) } } );
    const double Ts = T / key.m_oversample;
    int          mode = 0;
    for ( int pol = 0; pol < 2; ++pol )
    {
        const int parts = pol == 0 ? key.m_partials : KH;
        for ( int kk = 1; kk <= parts; ++kk )
        {
            const double fk = kk * key.m_f0 * std::sqrt( 1.0 + key.m_B * kk * kk ), wk = 2.0 * PiD * fk;
            const cd     Y = admittanceAt( d.m_board, shape, fk ) * static_cast<double>( d.m_spec.m_impedance ) *
                             static_cast<double>( d.m_spec.m_coupling ) * ( pol == 0 ? 1.0 : 0.25 );
            cd           kappa = boundedCoupling( 2.0 * key.m_f0 * key.m_z0 * Y, N, fk, ins, d.m_spec.m_boardLoss );
            double sigmaInt = ( d.m_spec.m_lossModel == 1 ? ( key.m_wound ? 5e-5 : 7.5e-5 ) * wk * ins.m_stringLoss
                                                          : b1 + b3 * wk * wk ) +
                              static_cast<double>( d.m_spec.m_partialLoss ) * b1 * ( std::sqrt( kk ) - 1.0 );
            double across = pol == 0 ? 1.0 : 0.05 * 0.3;   // what the horizontal course passes on, against the vertical
            if ( d.m_spec.m_lossModel == 2 )
            {
                // The measured law (PianoSpec::m_law).
                const std::array<float, 11> &l = d.m_spec.m_law;
                const double                 oct = ( key.m_midi - 60 ) / 12.0, khz = fk / 1000.0;
                sigmaInt = std::exp( l[0] + l[1] * oct ) + std::exp( l[2] ) * std::pow( khz, l[3] );
                Rng own;   // this partial's own draw, the same at every sample rate
                own.seed( mixSeed(
                    0x53434154ull,
                    static_cast<uint64_t>( ( d.m_spec.m_instrument * 128 + key.m_midi ) * 256 + kk ) ) );   // "SCAT"
                const double scatter = d.m_spec.m_scatter * std::min( 1.0, std::sqrt( 3.0 / kk ) );
                const double after = std::exp( std::clamp( scatter * own.gaussian(), -0.9, 0.9 ) ),
                             early = std::exp( std::clamp( 0.3 * scatter * own.gaussian(), -0.3, 0.3 ) );
                const double prompt =
                    ( std::exp( l[4] + l[5] * oct ) + std::exp( l[6] ) * std::pow( khz, l[7] ) ) * early;
                sigmaInt *= after;
                const cd     here = admittanceAt( d.m_board, shape, fk );
                const double mean =
                    octaveMean( fk, [&]( double hz ) { return admittanceAt( d.m_board, shape, hz ).real(); } );
                const double re = prompt * d.m_spec.m_impedance / N *
                                  std::clamp( std::pow( here.real() / std::max( mean, 1e-12 ),
                                                        static_cast<double>( d.m_spec.m_follow ) ),
                                              0.4, 2.5 );
                kappa =
                    re * cd( pol == 0 ? 1.0 : 0.02,
                             pol == 0 ? std::clamp( here.imag() / std::max( here.real(), 1e-12 ), -0.4, 0.4 ) : 0.0 );
                if ( pol == 1 ) across = std::exp( 0.5 * ( l[8] + l[9] * oct + l[10] * std::log2( khz ) ) );
            }
            cd s[3], lam[3];
            for ( int j = 0; j < N; ++j ) s[j] = cd( -sigmaInt, wk * std::pow( 2.0, cents[j] / 1200.0 ) );
            courseEigen( s, N, kappa, lam );
            // The hammer's force on a string, per unit force on the course, in the partial's modal equation.
            const double spatial =
                std::sin( kk * PiD * key.m_strikeRatio ) * sinc( kk * PiD * hammerWidth / ( 2.0 * key.m_length ) );
            const double common = 2.0 / ( key.m_mu * key.m_length ) * spatial / N * ( pol == 0 ? 1.0 : 0.05 );
            const double evened = d.m_spec.m_even <= 0.0f
                                      ? 1.0
                                      : std::pow( std::clamp( octaveMean( fk, [&]( double hz )
                                                                          { return boardPower( d.m_board, k, hz ); } ) /
                                                                  std::max( boardPower( d.m_board, k, fk ), 1e-30 ),
                                                              0.02, 50.0 ),
                                                  0.5 * d.m_spec.m_even );
            const double wOut = ( ( kk & 1 ) ? -1.0 : 1.0 ) * kk * PiD * key.m_tension / key.m_length *
                                ( pol == 0 ? 1.0 : across / 0.05 ) * ( tilt != 0.0 ? std::pow( kk, -tilt ) : 1.0 ) *
                                evened * voicedPartial( d.m_spec, key.m_midi, kk );
            const cd     c( 0.0, -1.0 / wk );
            for ( int m = 0; m < N; ++m )
            {
                cd v[3], sum = 0.0, vv = 0.0, vb = 0.0, hit = 0.0;
                for ( int j = 0; j < N; ++j )
                {
                    v[j] = 1.0 / ( s[j] - lam[m] );
                    sum += v[j];
                    vv += v[j] * v[j];
                    vb += j < Ns ? v[j] * ( common * irregular[j] * N / Ns ) : cd( 0.0 );
                    if ( j < Ns ) hit += v[j];
                }
                const cd     gamma = vb / vv;
                const cd     bridge = wOut * c * sum * gamma;
                const cd     hammer = pol == 0 ? spatial * c * ( hit / static_cast<double>( Ns ) ) * gamma : cd( 0.0 );
                const cd     disp = static_cast<double>( kk ) * c * ( sum / static_cast<double>( N ) ) * gamma;
                const cd     p = std::exp( lam[m] * T ), g = ( p - 1.0 ) / lam[m];
                const cd     ps = std::exp( lam[m] * Ts ), gs = ( ps - 1.0 ) / lam[m];
                const size_t q = static_cast<size_t>( mode++ );
                key.m_modes.m_pr[q] = static_cast<float>( p.real() );
                key.m_modes.m_pi[q] = static_cast<float>( p.imag() );
                key.m_modes.m_gr[q] = static_cast<float>( g.real() );
                key.m_modes.m_gi[q] = static_cast<float>( g.imag() );
                key.m_spr[q] = static_cast<float>( ps.real() );
                key.m_spi[q] = static_cast<float>( ps.imag() );
                key.m_sgr[q] = static_cast<float>( gs.real() );
                key.m_sgi[q] = static_cast<float>( gs.imag() );
                key.m_br[q] = static_cast<float>( bridge.real() );
                key.m_bi[q] = static_cast<float>( bridge.imag() );
                key.m_hr[q] = static_cast<float>( hammer.real() );
                key.m_hi[q] = static_cast<float>( hammer.imag() );
                key.m_dr[q] = static_cast<float>( disp.real() );
                key.m_di[q] = static_cast<float>( disp.imag() );
                key.m_omegaT[q] = static_cast<float>( lam[m].imag() * T );
                // The damper (Lehtonen et al. 2007): tens of dB per second, less on the high partials and the long strings.
                key.m_damperSigma[q] =
                    key.m_damper ? static_cast<float>(
                                       d.m_spec.m_damperRate *
                                       std::pow( 0.6 / key.m_length, static_cast<double>( d.m_spec.m_damperLength ) ) /
                                       ( 1.0 + fk / 2500.0 ) )
                                 : 0.0f;
            }
        }
    }
    // The tension (Kirchhoff-Carrier, Bank 2010 eq. 26): sum over the partials of k^2 q_k^2, time-averaged.
    key.m_tensionGain = SteelE * key.m_coreArea * PiD * PiD / ( 16.0 * key.m_length * key.m_length * key.m_tension );
    // The longitudinal modes: c_L from the core's stiffness over the whole mass.
    const double cL = std::sqrt( SteelE * key.m_coreArea / key.m_mu );
    key.m_longCount = 0;
    for ( int n = 1; n <= PianoLongModes; ++n )
    {
        const double f = n * cL / ( 2.0 * key.m_length );
        if ( f > std::min( 0.4 * fs, 9000.0 ) ) break;
        const double w = 2.0 * PiD * f, sigma = w / ( 2.0 * 80.0 );
        const cd     lam( -sigma, w ), p = std::exp( lam * T ), g = ( p - 1.0 ) / lam;
        const int    i = key.m_longCount++;
        key.m_lpr[i] = static_cast<float>( p.real() );
        key.m_lpi[i] = static_cast<float>( p.imag() );
        key.m_lgr[i] = static_cast<float>( g.real() );
        key.m_lgi[i] = static_cast<float>( g.imag() );
        key.m_lcr[i] = static_cast<float>( 2.0 * sigma );   // peak gain 1 (the positive frequency's half resonates)
        key.m_lci[i] = 0.0f;
    }
    key.m_longDrive = SteelE * key.m_coreArea / ( 2.0 * key.m_tension * key.m_tension );
    // The sympathetic string: the course's symmetric mode of its first partials, driven by the bridge's acceleration;
    // its bridge force is Re(-i 2 N T / (L w_k) z) (the end's motion projected on the partial, PianoDesign.h).
    const int S = std::min( PianoSymPartials, key.m_partials );
    key.m_sym.resize( S );
    key.m_symOutR.assign( static_cast<size_t>( key.m_sym.m_padded ), 0.0f );
    key.m_symOutI.assign( static_cast<size_t>( key.m_sym.m_padded ), 0.0f );
    key.m_symDamper.assign( static_cast<size_t>( key.m_sym.m_padded ), 0.0f );
    for ( int kk = 1; kk <= S; ++kk )
    {
        const double fk = kk * key.m_f0 * std::sqrt( 1.0 + key.m_B * kk * kk ), wk = 2.0 * PiD * fk;
        const cd     Y = admittanceAt( d.m_board, shape, fk ) * static_cast<double>( d.m_spec.m_impedance ) *
                         static_cast<double>( d.m_spec.m_coupling );
        const cd     lam = cd( -( b1 + b3 * wk * wk ), wk ) -
                           static_cast<double>( N ) *
                               boundedCoupling( 2.0 * key.m_f0 * key.m_z0 * Y, N, fk, ins, d.m_spec.m_boardLoss );
        // (The key whose pitch this partial has: it hears the board as that note sounds, evenDrive.)
        const int    alike = static_cast<int>( std::lround( 69.0 + 12.0 * std::log2( fk / 440.0 ) ) ) - PianoLowKey;
        const double hears = alike < PianoKeys ? d.m_board.m_symEven[static_cast<size_t>( std::max( alike, 0 ) )] : 1.0;
        const cd     p = std::exp( lam * T ), g = hears * ( p - 1.0 ) / lam;
        const size_t q = static_cast<size_t>( kk - 1 );
        key.m_sym.m_pr[q] = static_cast<float>( p.real() );
        key.m_sym.m_pi[q] = static_cast<float>( p.imag() );
        key.m_sym.m_gr[q] = static_cast<float>( g.real() );
        key.m_sym.m_gi[q] = static_cast<float>( g.imag() );
        key.m_symOutI[q] = static_cast<float>( -2.0 * N * key.m_tension / ( key.m_length * wk ) );
        key.m_symDamper[q] =
            key.m_damper
                ? static_cast<float>( d.m_spec.m_damperRate *
                                      std::pow( 0.6 / key.m_length, static_cast<double>( d.m_spec.m_damperLength ) ) /
                                      ( 1.0 + fk / 2500.0 ) )
                : 0.0f;
    }
    // Where the key meets the board: between two region points of its bridge.
    const PianoKeyPlace place = keyPlace( key.m_midi );
    key.m_region = place.m_region;
    key.m_regionW1 = static_cast<float>( place.m_w1 );
    key.m_regionW0 = 1.0f - key.m_regionW1;
    key.m_pan = static_cast<float>( ( key.m_midi - 64.5 ) / 43.5 );
}

/**
 * @brief The whole design for @p spec at @p sampleRate (designPiano caches it).
 * @param[in] spec        the piano's specification
 * @param[in] sampleRate  the sample rate
 * @return the design
 */
std::shared_ptr<PianoDesign> build( const PianoSpec &spec, double sampleRate )
{
    auto d = std::make_shared<PianoDesign>();
    d->m_spec = spec;
    d->m_sampleRate = sampleRate;
    d->m_keys.resize( PianoKeys );
    const Instrument &ins = instrument( spec.m_instrument );
    scaleStrings( *d, ins );
    tune( *d );
    const uint64_t seed = 0x5041524850494E4Full + static_cast<uint64_t>( spec.m_instrument );   // "PARHPINO"
    designBoard( *d, ins, boardModes( spec.m_instrument ), seed );
    Rng r;
    r.seed( mixSeed( seed, 0x4B455953ull ) );   // "KEYS"
    evenDrive( *d );
    for ( int k = 0; k < PianoKeys; ++k ) designKey( *d, ins, k, r );
    // The voicing (PianoSpec::voiceBass, voiceTreble): the force a key's strings put into the bridge, in dB linear over
    // the keys from C4 to either end -- what a technician does with the felt and the regulation, here on the output.
    for ( int k = 0; k < PianoKeys; ++k )
    {
        PianoKey    &key = d->m_keys[static_cast<size_t>( k )];
        const double db = key.m_midi < 60 ? d->m_spec.m_voiceBass * ( 60.0 - key.m_midi ) / ( 60.0 - PianoLowKey )
                                          : d->m_spec.m_voiceTreble * ( key.m_midi - 60.0 ) / ( 108.0 - 60.0 );
        if ( db == 0.0 ) continue;
        const float g = static_cast<float>( std::pow( 10.0, db / 20.0 ) );
        for ( float &x : key.m_br ) x *= g;
        for ( float &x : key.m_bi ) x *= g;
    }
    d->m_outGain =
        50.0f * std::pow( 10.0f, 0.05f * spec.m_gainDb );   // a mezzo-forte C4 at about -13 dBFS, level -6 dB
    return d;
}

}   // namespace

namespace
{

// The voicing tables (PianoSpec::m_voice), dB, a row a key of PianoVoiceKey, a column a partial of PianoVoicePartial: written
// by Tools/pianoref/voice.py from the partials of seven of Pianoteq's grands, three uprights and five felted pianos.
// clang-format off
/// The grand's table, m_voice (24.12.2026): dB, a row a key of PianoVoiceKey, a column a partial of PianoVoicePartial.
constexpr std::array<float, PianoVoiceKeys * PianoVoicePartials> GrandVoice = {
     -2.3f,   6.0f,   3.3f,  -0.5f,  -5.5f,  -1.2f,  -8.4f, -13.6f,  -7.1f, -12.0f,   4.7f,   2.3f,
      4.2f,   3.1f,  -1.9f,  -7.8f,  -3.8f,  -0.2f,   0.2f,  -4.2f,  -3.2f,  -9.2f,  12.7f,   6.3f,
      9.3f,   3.0f,  -1.1f,   5.5f,   7.8f,   3.8f,   0.8f,  -0.3f,   4.5f,  -5.5f,  24.0f,  12.4f,
      5.9f,   2.8f,   6.7f,   8.9f,   7.9f,  11.9f,   6.7f,   5.3f,  14.7f,   4.6f,  24.0f,  23.4f,
      8.0f,   4.7f,   9.1f,   7.8f,   8.8f,  15.0f,  10.6f,   3.6f,   5.5f,  -2.6f,  24.0f,  24.0f,
      7.1f,   8.4f,  12.4f,   9.8f,  11.4f,  17.4f,  15.8f,  -3.1f,   1.1f, -12.9f,  24.0f,  22.6f,
      4.8f,   8.2f,  11.4f,   7.2f,  11.0f,   9.8f,   9.2f,  -9.6f,  -4.3f, -20.0f,  24.0f,  21.6f,
      7.6f,   5.6f,   4.7f,   8.0f,   5.4f,   3.4f,   2.1f, -11.4f, -12.8f, -21.8f,  24.0f,  12.1f,
      8.3f,   7.2f,   8.2f,   8.2f,   3.2f,   0.5f,   0.1f, -20.2f, -16.9f, -10.5f,   1.8f,   0.9f,
      5.2f,  12.4f,   5.9f,   2.2f,   0.8f,  -3.2f,  -5.1f, -21.4f, -20.1f,   7.4f,   3.7f,   1.8f,
      0.1f,   9.5f,  -3.3f, -12.5f, -15.3f, -13.5f, -15.0f, -25.8f, -13.4f,  -6.7f,  -3.4f,  -1.6f,
     -0.6f,  -8.3f, -30.0f, -27.3f, -27.5f, -18.5f, -21.1f, -10.6f,  -5.3f,  -2.6f,  -1.4f,  -0.7f,
};
/// The upright's table, m_voice.
constexpr std::array<float, PianoVoiceKeys * PianoVoicePartials> UprightVoice = {
      2.2f,   6.8f,  -0.5f,  -5.0f,  -7.5f,  -7.0f,  -2.3f,   0.1f, -10.9f,  -8.0f,   7.1f,   3.6f,
     -9.5f,  -2.7f,  -6.9f,  -6.1f,  -4.7f,  -6.3f,   2.8f,  -2.0f,  -4.8f,  -9.2f,  11.6f,   5.8f,
     -3.7f,   0.1f,   1.6f,   1.8f,   9.1f,   0.9f,   4.6f,  -4.7f,  -0.1f,  -6.3f,  24.0f,  13.2f,
     -4.7f,   5.2f,   6.0f,   5.5f,   8.3f,   6.4f,   6.3f,  -2.6f,   3.6f,   0.8f,  24.0f,  24.0f,
      7.4f,   3.6f,   5.4f,   5.9f,   6.6f,   2.0f,  12.4f,  -4.4f,   3.5f,  -6.9f,  24.0f,  24.0f,
     12.6f,   5.3f,  10.4f,   6.3f,   4.9f,   6.9f,  12.5f,  -4.5f,   6.4f,  -8.7f,  24.0f,  20.9f,
      4.1f,   6.6f,   7.0f,   1.9f,   8.0f,  10.5f,   4.6f, -11.2f,  -6.7f, -18.9f,  24.0f,  13.2f,
     12.6f,   1.7f,  -0.2f,   6.0f,   1.1f,   2.6f,   6.9f, -15.2f, -13.8f, -20.1f,   0.6f,   0.3f,
      6.4f,   5.4f,   1.5f,   3.6f,  -2.2f,  -2.4f,   2.5f, -24.3f, -17.1f, -15.4f, -10.6f,  -5.3f,
      2.5f,   6.4f,   4.5f,   1.4f,   4.5f,  -4.0f,  -7.6f, -30.0f, -23.1f, -11.7f,  -5.8f,  -2.9f,
      3.3f,   9.6f,  -0.2f,  -6.1f,  -7.8f,  -9.7f, -17.7f, -30.0f, -26.5f, -13.3f,  -6.6f,  -3.3f,
      9.2f,   2.2f, -22.9f, -24.8f, -20.2f, -13.1f, -21.3f, -12.1f,  -6.1f,  -3.0f,  -1.5f,  -0.8f,
};
/// The felt piano's table, m_voice.
constexpr std::array<float, PianoVoiceKeys * PianoVoicePartials> SoftVoice = {
     -4.8f,   7.8f,   4.3f,  -2.3f,  -8.4f,   1.7f,   2.4f,  -6.2f,  -4.7f, -18.4f,  -0.6f,  -0.2f,
      5.7f,   1.9f,  -2.5f,  -0.1f,  -5.5f,  -4.6f,  -6.0f, -12.2f, -13.4f, -25.8f,  -2.3f,  -1.2f,
      7.7f,   1.4f,   4.8f,   3.8f,  -0.6f,  -5.5f,  -9.2f, -19.5f, -15.9f, -27.3f,  -2.1f,  -1.0f,
      0.2f,   6.4f,   4.9f,   3.5f,   1.7f,   0.8f,  -4.5f, -11.6f, -10.4f, -16.7f,  -7.6f,  -3.8f,
      8.3f,   5.0f,   1.7f,  -5.2f,  -2.2f,  -2.3f,  -3.2f, -14.1f, -16.4f,  -9.5f,  -4.7f,  -2.4f,
     15.0f,   7.6f,   2.4f,   0.6f,  -3.1f,  -0.9f,  -5.7f, -22.3f, -13.9f,  -6.9f,  -3.5f,  -1.7f,
     13.2f,   7.8f,   0.2f,  -2.7f,  -5.1f,  -0.0f, -10.2f, -30.0f, -17.0f,  -8.5f,  -4.3f,  -2.2f,
     20.6f,   0.8f,  -0.5f,  -3.1f, -10.0f, -11.6f, -18.0f, -24.3f, -12.2f,  -6.1f,  -3.0f,  -1.5f,
     11.4f,   7.8f,   0.1f,  -6.3f,  -8.7f,  -9.9f, -11.1f,  -5.5f,  -2.8f,  -1.4f,  -0.7f,  -0.4f,
      7.2f,  12.7f,  -2.0f, -10.7f, -13.6f, -11.3f,  -1.8f,  -0.9f,  -0.5f,  -0.2f,  -0.1f,   0.0f,
     10.7f,  15.5f, -10.2f, -16.4f, -21.9f, -10.9f,  -5.5f,  -2.8f,  -1.4f,  -0.7f,  -0.3f,  -0.2f,
     17.8f, -10.9f, -16.0f, -20.1f, -10.0f,  -5.1f,  -2.5f,  -1.3f,  -0.6f,  -0.3f,  -0.1f,  -0.1f,
};
/// Every key's own level (PianoSpec::m_key), dB, a row an octave from A0; written by Tools/pianoref/evenkeys.py. The grand's.
constexpr std::array<float, PianoKeys> GrandKeys = {
      -2.3f,   -1.0f,    1.1f,    2.8f,    2.4f,    0.6f,   -0.4f,   -1.7f,   -4.4f,   -3.7f,   -3.1f,   -2.8f,
      -2.3f,   -1.4f,   -1.1f,   -0.2f,   -0.3f,   -1.0f,   -0.8f,   -0.6f,    0.0f,    0.2f,    0.4f,   -0.3f,
      -3.1f,   -1.5f,    0.0f,    1.0f,   -0.4f,   -2.2f,   -4.0f,   -1.5f,    0.5f,    0.8f,   -0.3f,   -3.0f,
      -3.1f,   -2.3f,   -0.5f,    0.3f,   -0.2f,    0.0f,   -0.4f,   -0.6f,    0.6f,   -0.8f,   -0.9f,   -1.9f,
      -0.6f,   -0.8f,    0.3f,   -0.9f,   -1.0f,    0.6f,    1.8f,    5.2f,    4.3f,    2.0f,   -1.0f,   -1.1f,
       2.9f,    1.2f,    3.8f,    2.4f,    2.1f,    7.0f,   10.6f,    8.7f,    4.9f,    1.8f,    1.4f,    3.4f,
       9.3f,    8.3f,    5.3f,    0.2f,   -0.2f,   -0.2f,    3.8f,    4.5f,    0.4f,   -2.4f,   -2.2f,   -1.1f,
      -0.9f,   -3.6f,   -4.1f,   -5.6f,
};
/// ... and its own brightness (PianoSpec::m_keyOver), dB on the partials over the fundamental, from C4 on.
constexpr std::array<float, PianoKeys> GrandOver = {
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,   -0.2f,   -0.4f,   -2.1f,   -2.6f,    1.1f,   -0.5f,    0.9f,    0.6f,   -1.4f,
      -1.5f,    1.2f,    3.8f,    1.1f,   -1.0f,   -3.3f,   -2.5f,   -4.9f,    2.9f,    0.5f,   -0.9f,   -1.4f,
       1.0f,    3.8f,    3.2f,   -0.1f,    2.7f,   -2.0f,   -2.0f,   -5.2f,    2.7f,    2.4f,   -3.6f,    0.2f,
      -8.2f,   -3.1f,   -3.7f,   -3.7f,   -0.8f,   -1.1f,   -6.3f,  -12.0f,   -5.3f,   -8.3f,   -4.0f,   -6.3f,
      -4.2f,   -7.7f,   -2.0f,    0.1f,
};
/// The baby grand's.
constexpr std::array<float, PianoKeys> BabyKeys = {
      -1.4f,   -2.0f,   -2.1f,   -2.0f,   -2.2f,   -1.7f,   -2.1f,   -2.0f,   -3.0f,   -1.8f,   -0.5f,   -0.4f,
      -0.2f,   -0.3f,   -1.0f,   -1.4f,   -2.3f,   -1.9f,   -2.4f,   -2.5f,   -2.2f,   -2.6f,   -2.7f,   -3.7f,
      -4.3f,   -6.2f,   -5.0f,   -3.6f,   -4.2f,   -4.3f,   -4.4f,   -1.4f,   -0.5f,   -0.5f,   -0.8f,   -2.1f,
      -2.2f,   -1.2f,   -1.4f,   -1.7f,   -2.9f,   -0.2f,   -1.4f,   -0.1f,    1.7f,    1.1f,    0.2f,   -1.6f,
       0.2f,    0.1f,    0.9f,    0.9f,    1.3f,    1.0f,    2.4f,    6.1f,    4.5f,    3.7f,   -1.5f,   -3.0f,
       4.3f,    1.6f,    6.0f,    3.0f,    2.0f,    4.8f,    2.8f,    4.0f,    3.6f,   -0.1f,   -0.9f,    0.4f,
       6.4f,    5.7f,    2.7f,    0.0f,   -4.2f,   -1.1f,    2.5f,    3.5f,   -0.9f,   -5.8f,   -3.8f,   -1.4f,
      -0.5f,   -2.7f,   -4.1f,   -5.6f,
};
/// ... and its own brightness (PianoSpec::m_keyOver), dB on the partials over the fundamental, from C4 on.
constexpr std::array<float, PianoKeys> BabyOver = {
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.6f,    0.7f,   -4.4f,   -3.7f,    0.6f,   -1.6f,    1.0f,   -0.3f,   -2.5f,
      -0.8f,   -1.1f,    1.9f,    0.2f,   -3.9f,   -3.8f,   -3.6f,   -5.2f,   -2.2f,   -6.5f,   -2.1f,   -3.1f,
      -3.9f,    2.8f,   -3.3f,   -1.8f,   -7.8f,   -4.5f,    6.2f,    6.3f,    0.1f,   -1.3f,   -3.3f,    0.4f,
      -2.9f,   -3.3f,   -5.4f,   -0.1f,    3.9f,   -0.7f,    0.8f,   -3.9f,   -1.8f,    6.0f,    1.8f,   -3.9f,
      -8.1f,   -4.1f,   -3.5f,   -4.1f,
};
/// The upright's.
constexpr std::array<float, PianoKeys> UprightKeys = {
      -0.5f,    0.0f,    0.3f,    1.1f,    1.3f,    1.1f,    1.9f,    1.8f,    0.1f,    0.7f,    1.4f,    2.0f,
       1.7f,    2.6f,    1.8f,    1.1f,    1.6f,    1.8f,    1.5f,    1.1f,    1.8f,    1.1f,    1.3f,   -0.4f,
       0.2f,    1.1f,    0.3f,    0.7f,    0.4f,   -0.5f,   -1.5f,   -0.8f,    0.6f,   -0.1f,    0.1f,   -1.5f,
      -0.8f,   -0.7f,   -1.0f,   -0.7f,   -1.1f,   -2.5f,   -2.0f,   -0.5f,    2.6f,    2.0f,    1.5f,    0.8f,
       0.3f,   -1.0f,    0.5f,   -0.2f,    1.0f,    0.7f,    1.4f,    3.0f,    2.0f,    0.0f,   -0.4f,   -2.5f,
      -0.2f,    0.2f,    0.3f,    0.0f,   -0.5f,    2.5f,    1.1f,    1.8f,    0.5f,   -1.5f,   -3.6f,   -3.3f,
      -0.6f,   -2.6f,   -3.2f,   -5.8f,   -5.5f,   -3.9f,   -0.3f,    0.2f,   -4.8f,   -8.5f,   -5.6f,   -2.2f,
       1.2f,   -4.2f,   -6.9f,   -9.8f,
};
/// ... and its own brightness (PianoSpec::m_keyOver), dB on the partials over the fundamental, from C4 on.
constexpr std::array<float, PianoKeys> UprightOver = {
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.2f,    1.2f,    2.7f,    1.2f,    2.5f,   -0.7f,    0.4f,   -0.8f,   -3.1f,
       0.2f,    1.4f,    0.8f,    0.5f,    0.8f,    0.2f,   -2.1f,   -1.9f,    2.0f,    3.4f,   -5.0f,   -4.9f,
       0.3f,    0.0f,    6.0f,   -1.4f,   -0.6f,   -0.7f,    3.8f,   -0.7f,    0.6f,   -7.5f,   -6.3f,   -1.2f,
      -5.5f,   -0.1f,   -4.7f,   -3.7f,   -8.4f,   -6.7f,   -1.4f,   -9.3f,   -8.8f,   -7.6f,  -11.6f,  -12.0f,
     -12.0f,  -11.2f,  -10.9f,   -5.9f,
};
/// The felt piano's.
constexpr std::array<float, PianoKeys> SoftKeys = {
       2.3f,    2.8f,    2.8f,    3.0f,    3.1f,    2.9f,    2.2f,    1.0f,    0.5f,    0.9f,    1.3f,    1.4f,
       1.9f,    3.1f,    1.7f,    1.9f,    1.8f,    2.3f,    2.4f,    1.7f,    2.5f,    2.5f,    2.8f,    2.8f,
      -0.6f,    0.3f,   -0.2f,    0.9f,   -0.7f,   -1.3f,   -1.9f,   -2.2f,    0.4f,   -0.6f,    0.3f,    0.1f,
       1.4f,    2.8f,    1.8f,    0.7f,   -0.8f,   -1.3f,   -1.7f,   -0.3f,   -0.4f,   -0.9f,   -2.1f,   -3.5f,
      -3.3f,   -1.8f,   -0.3f,    0.1f,    1.5f,    0.7f,    0.9f,    3.2f,    4.2f,    1.7f,    0.5f,   -2.1f,
       2.8f,   -0.3f,    1.2f,    0.5f,    0.7f,    0.9f,   -1.6f,   -0.7f,   -2.5f,   -4.6f,   -6.4f,   -5.5f,
      -4.8f,   -6.8f,   -7.4f,  -11.8f,  -11.9f,  -10.3f,   -7.2f,   -8.5f,  -11.4f,  -12.0f,  -12.0f,  -12.0f,
     -12.0f,  -12.0f,  -12.0f,  -12.0f,
};
/// ... and its own brightness (PianoSpec::m_keyOver), dB on the partials over the fundamental, from C4 on.
constexpr std::array<float, PianoKeys> SoftOver = {
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.5f,    1.3f,   -0.5f,   -0.3f,    0.6f,    0.3f,    2.6f,    0.5f,   -0.7f,
       4.5f,   -1.2f,    4.2f,    0.2f,   -0.4f,    2.3f,   -2.1f,   -4.1f,   -4.3f,   -5.5f,   -2.5f,    0.5f,
      -0.4f,    0.4f,    4.3f,    6.6f,   -1.6f,   -3.7f,    1.3f,   -0.7f,   -2.6f,   -1.3f,   -4.2f,   -1.7f,
      -3.0f,    1.5f,   -3.3f,   -0.1f,    2.5f,   -2.6f,    0.7f,   -4.3f,   -2.2f,   -3.2f,   -5.8f,  -12.0f,
     -12.0f,  -12.0f,  -12.0f,  -10.1f,
};
/// The felt piano's voicing on the grand's strings and board (feltedGrandSpec), as SoftVoice.
constexpr std::array<float, PianoVoiceKeys * PianoVoicePartials> FeltedVoice = {
     -1.8f,  11.5f,  13.6f,  10.2f,   0.7f,   6.2f,   1.6f,  -4.6f,  -6.9f, -19.1f,  -9.5f,  -4.7f,
      9.6f,  11.9f,   3.2f,  -0.3f,  -3.3f,  -4.5f,   0.8f, -14.6f, -15.2f, -26.2f,  -6.2f,  -3.2f,
     13.5f,   5.4f,   0.6f,   3.5f,   3.4f,  -9.4f,  -7.0f, -18.5f, -11.1f, -29.0f,  -3.9f,  -2.0f,
      9.7f,   3.0f,   4.0f,   4.3f,  -0.8f,  -3.8f,  -4.4f, -12.9f,  -4.5f, -14.5f, -16.0f,  -8.0f,
      8.7f,   2.1f,  -4.6f,  -8.4f,  -6.8f,  -3.8f,  -4.0f, -19.4f, -18.6f, -10.1f,  -5.0f,  -2.5f,
     10.7f,   4.4f,  -0.5f,  -2.7f,  -3.1f,   0.8f,  -1.4f, -28.5f, -22.4f, -11.2f,  -5.6f,  -2.8f,
      7.7f,   2.6f,  -2.0f,  -7.3f,  -5.8f,  -6.4f, -10.2f, -30.0f, -24.6f, -12.3f,  -6.2f,  -3.1f,
     12.7f,  -2.3f,  -5.0f,  -4.3f, -11.3f, -13.0f, -18.3f, -28.1f, -14.1f,  -7.0f,  -3.5f,  -1.8f,
      8.8f,   6.1f,   3.0f,  -3.6f,  -9.4f, -12.3f, -10.4f,  -5.2f,  -2.6f,  -1.3f,  -0.7f,  -0.3f,
      8.0f,  14.1f,  -1.0f,  -7.9f,  -8.5f, -16.4f,  -2.2f,  -1.2f,  -0.6f,  -0.2f,  -0.1f,  -0.0f,
      5.5f,  11.1f,  -7.0f, -18.9f, -25.1f, -12.5f,  -6.3f,  -3.2f,  -1.6f,  -0.8f,  -0.4f,  -0.2f,
      3.6f, -18.0f,  -8.7f, -26.6f, -13.3f,  -6.7f,  -3.4f,  -1.7f,  -0.8f,  -0.4f,  -0.2f,  -0.1f,
};
/// ... and its keys' own levels.
constexpr std::array<float, PianoKeys> FeltedKeys = {
      -0.8f,    0.8f,    2.2f,    3.2f,    2.7f,    0.9f,    0.3f,   -0.6f,   -2.2f,   -1.6f,   -2.0f,   -2.0f,
      -1.7f,   -1.0f,   -0.7f,   -0.2f,    0.3f,   -1.4f,   -0.7f,   -0.3f,    0.8f,    1.5f,    1.2f,    1.3f,
      -2.4f,   -1.0f,    0.1f,    0.8f,    1.0f,   -1.2f,   -1.2f,   -0.3f,    1.0f,    1.1f,    0.6f,   -1.4f,
      -2.7f,   -1.8f,   -1.6f,   -0.4f,   -0.3f,    1.3f,    0.0f,   -0.3f,    0.7f,   -2.2f,   -2.4f,   -2.9f,
      -2.7f,   -1.9f,   -0.2f,   -0.8f,   -1.0f,    0.1f,    2.0f,    4.2f,    3.6f,    1.6f,   -1.0f,   -0.8f,
       2.7f,    0.0f,    3.5f,    2.8f,    1.9f,    6.0f,    8.7f,    4.5f,    3.8f,    0.8f,    0.3f,    0.3f,
       2.9f,    4.4f,    2.6f,   -2.4f,   -2.9f,   -2.6f,    0.1f,    0.2f,   -3.1f,   -6.2f,   -6.3f,   -5.4f,
      -5.4f,   -8.4f,   -9.0f,  -10.5f,
};
/// ... and its own brightness (PianoSpec::m_keyOver), dB on the partials over the fundamental, from C4 on.
constexpr std::array<float, PianoKeys> FeltedOver = {
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,    0.0f,
       0.0f,    0.0f,    0.0f,    0.7f,   -0.9f,   -2.8f,   -1.7f,    1.1f,   -0.7f,    2.2f,    2.4f,    0.3f,
       1.8f,    1.0f,    4.0f,    0.1f,   -1.8f,   -2.5f,   -2.5f,   -7.4f,    2.0f,   -0.1f,   -0.4f,   -2.5f,
       0.4f,    5.3f,    3.7f,    0.5f,    4.0f,   -1.7f,   -1.5f,   -7.3f,    0.8f,   -2.4f,   -7.7f,   -7.8f,
     -12.0f,   -9.8f,  -12.0f,   -9.1f,  -10.1f,  -10.7f,  -11.3f,  -12.0f,  -12.0f,  -12.0f,  -12.0f,  -12.0f,
     -12.0f,  -12.0f,  -12.0f,  -12.0f,
};
// clang-format on

}   // namespace

PianoSpec voicedSpec( int instrument )
{
    PianoSpec s;
    s.m_instrument = std::clamp( instrument, 0, PianoInstruments - 1 );
    // What the four share (24.12.2026, PLAN "Das Piano, Teilton fuer Teilton"): the measured decay, the table for the
    // spectrum, a room, the hammer's and the key's noise, a bass that is not all side.
    s.m_lossModel = 2;
    s.m_follow = 0.25f;
    s.m_even = 0.85f;
    s.m_tiltBass = s.m_tiltMid = s.m_tiltTreble = 0.0f;
    s.m_boardLoss = 1.0f;
    s.m_course = 0.4f;
    s.m_narrow = 0.6f;
    s.m_keyUp = 3.0f;
    s.m_air = 0.17f;
    s.m_airTime = 1.0f;
    s.m_scatter = 0.35f;
    s.m_symDrive = 0.014f;
    s.m_symHigh = 8.0f;
    if ( s.m_instrument == static_cast<int>( PianoInstrumentE::UPRIGHT ) )
    {
        // Against Pianoteq's K2, U4 tall and U4 small.
        s.m_felt = 0.45f;
        s.m_hardVelocity = 2.0f;
        s.m_coupling = 0.357f;
        s.m_radiation = 537.4f;
        s.m_radiationEnd = 4505.0f;
        s.m_voiceBass = 5.428f;
        s.m_voiceTreble = 1.209f;
        s.m_damperRate = 14.0f;
        s.m_knock = 60.0f;
        s.m_highBank = 2.659f;
        s.m_burst = 2.0f;
        s.m_law = { -1.598f, 0.642f, -2.469f, 1.894f, 0.888f, 0.146f, 1.213f, 2.051f, -2.294f, -0.84f, 1.024f };
        s.m_gainDb = -2.9f;
        s.m_voice = UprightVoice;
        s.m_key = UprightKeys;
        s.m_keyOver = UprightOver;
        s.m_colour = { 0.0f, -2.0f, 0.0f, 4.0f, 4.0f, 8.0f, 10.0f, 6.0f, 0.0f, 22.0f, 23.0f, 28.0f };
    }
    else if ( s.m_instrument == static_cast<int>( PianoInstrumentE::SOFT ) )
    {
        // Against Felt I and II of the NY Steinway D and Felt I of the Bechstein, the Bluethner and the U4.
        s.m_felt = 0.6f;
        s.m_hardVelocity = 0.9f;
        s.m_coupling = 1.902f;
        s.m_radiation = 51.41f;
        s.m_radiationEnd = 4505.0f;
        s.m_voiceBass = 3.064f;
        s.m_voiceTreble = 5.22f;
        s.m_damperRate = 12.0f;
        s.m_knock = 50.0f;
        s.m_highBank = 0.9641f;
        s.m_feltTreble = 1.459f;
        s.m_burst = 2.0f;
        s.m_law = { -2.571f, 0.552f, -2.77f, 2.38f, 1.158f, 0.376f, 0.798f, 1.933f, -2.94f, -1.249f, 1.272f };
        s.m_gainDb = 7.3f;
        s.m_voice = SoftVoice;
        s.m_key = SoftKeys;
        s.m_keyOver = SoftOver;
        s.m_colour = { 4.0f, 6.0f, 8.0f, 10.0f, 10.0f, 14.0f, 12.0f, 10.0f, 0.0f, 16.0f, 20.0f, 26.0f };
    }
    else
    {
        // Against seven grands: the Steinways D and B, Bechstein, Bluethner, Steingraeber, Petrof and Grotrian.
        s.m_hardVelocity = 1.5f;
        s.m_damperRate = 17.0f;
        s.m_knock = 45.0f;
        s.m_feltTreble = 0.8f;
        s.m_burst = 3.0f;
        s.m_law = { -1.977f, 0.61f, -1.845f, 1.591f, 0.778f, 0.158f, 0.454f, 2.591f, -2.0f, -1.155f, 1.349f };
        s.m_gainDb = -1.6f;
        s.m_voice = GrandVoice;
        s.m_key = GrandKeys;
        s.m_keyOver = GrandOver;
        s.m_colour = { 6.0f, 2.0f, -2.0f, 0.0f, -2.0f, 0.0f, 2.0f, 4.0f, 4.0f, 24.0f, 26.0f, 32.0f };
        if ( s.m_instrument == static_cast<int>( PianoInstrumentE::BABY_GRAND ) )
        {
            s.m_gainDb = 0.0f;
            s.m_key = BabyKeys;
            s.m_keyOver = BabyOver;
        }
    }
    return s;
}

PianoSpec feltedGrandSpec()
{
    PianoSpec s = voicedSpec( static_cast<int>( PianoInstrumentE::SOFT ) );
    s.m_instrument = static_cast<int>( PianoInstrumentE::GRAND );
    s.m_voice = FeltedVoice;
    s.m_key = FeltedKeys;
    s.m_keyOver = FeltedOver;
    return s;
}

std::shared_ptr<const PianoDesign> designPiano( const PianoSpec &spec, double sampleRate )
{
    static std::mutex                                      mtx;
    static std::vector<std::shared_ptr<const PianoDesign>> cache;
    {
        std::lock_guard<std::mutex> lock( mtx );
        for ( const auto &c : cache )
            if ( c->m_spec == spec && c->m_sampleRate == sampleRate ) return c;
    }
    std::shared_ptr<const PianoDesign> d = build( spec, sampleRate );
    std::lock_guard<std::mutex>        lock( mtx );
    cache.push_back( d );
    if ( cache.size() > 6 ) cache.erase( cache.begin() );
    return d;
}

std::complex<double> pianoAdmittance( const PianoDesign &d, int key, double hz )
{
    const int count = static_cast<int>( d.m_board.m_freq.size() );
    return admittanceAt( d.m_board,
                         &d.m_board.m_keyShape[static_cast<size_t>( std::clamp( key, 0, PianoKeys - 1 ) * count )],
                         hz ) *
           static_cast<double>( d.m_spec.m_impedance ) * static_cast<double>( d.m_spec.m_coupling );
}

std::vector<double> pianoPlateTest( double a, double b, double dx, double dy, double d12, double d66,
                                    double massPerArea, int count )
{
    PlateSpec ps;
    ps.m_a = a;
    ps.m_b = b;
    ps.m_dx = dx;
    ps.m_dy = dy;
    ps.m_d12 = d12;
    ps.m_d66 = d66;
    ps.m_m = massPerArea;
    ps.m_nx = 10;
    ps.m_ny = 10;
    ps.m_grid = std::min( a, b ) / 60.0;
    return solvePlate( ps, count ).m_freq;
}

}   // namespace parh
