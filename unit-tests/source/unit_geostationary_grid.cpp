#define BOOST_TEST_DYN_LINK

#include "geostationary_grid.h"
#include "himan_unit.h"
#include <cmath>
#include <ogr_spatialref.h>

#define BOOST_TEST_MODULE geostationary_grid

using namespace std;
using namespace himan;

// Grid definitions from MTG FCI full disk grib2 (EUMETSAT, gridType 90):
// fci_FDHSI_202611161030.grib2, messages 1 (1 km) and 9 (2 km).
// Earth shape as in the original EUMETSAT file the reference points were taken from:
// shapeOfTheEarth=7, a=6378137.00, b=6356752.31 (converted data now uses shapeOfTheEarth=5, WGS84;
// the 4 mm difference in b is far below the reference tolerance)

const earth_shape<double> fciEarth(6378137.0, 6356752.31);

const geostationary_grid fci1km(kTopLeft, 11136, 11136, 6610792, 10868, 10832, 5567500, 5567500, 0, 0, fciEarth);
const geostationary_grid fci2km(kTopLeft, 5568, 5568, 6610792, 5434, 5416, 2783500, 2783500, 0, 0, fciEarth);

// Reference coordinates from ecCodes 2.48.0:
//   grib_get_data -m nan -L "%.6f %.6f" -w count=N fci_FDHSI_202611161030.grib2
// ecCodes returns 0,0 for points that are not on the earth disk.

struct reference
{
	size_t index;
	double lat;
	double lon;  // ecCodes longitude, 0 .. 360
	bool onDisk;
};

const vector<reference> fci1kmRef = {
    {1698239, 80.365670, 359.969281, true},     // north limb, column 5567
    {12401049, 48.747685, 16.356284, true},     // far north
    {24808224, 33.997821, 33.798243, true},     // ne
    {31005964, 27.088726, 336.077234, true},    // nw
    {61994246, 0.005256, 279.473849, true},     // west limb, row 5567
    {61999679, 0.004522, 359.995508, true},     // center (i=j=5567)
    {62005113, 0.005256, 80.526151, true},      // east limb, row 5567
    {99208953, -35.643612, 55.794757, true},    // se
    {122312255, -80.365670, 359.969281, true},  // south limb, column 5567
    {2199802, 74.886760, 17.503932, true},      // sampled
    {108990190, -50.192577, 286.822001, true},  // sampled
    {0, 0, 0, false},                           // first point (corner)
    {6192172, 0, 0, false},                     // near corner
    {124010495, 0, 0, false},                   // last point (corner)
};

const vector<reference> fci2kmRef = {
    {425951, 80.094797, 359.940270, true},     // north limb, column 2783
    {3099148, 48.756020, 16.351763, true},     // far north
    {6201360, 34.004597, 33.809128, true},     // ne
    {7752326, 27.082977, 336.084637, true},    // nw
    {15495811, 0.010502, 279.793735, true},    // west limb, row 2783
    {15498527, 0.009044, 359.991017, true},    // center (i=j=2783)
    {15501244, 0.010502, 80.206265, true},     // east limb, row 2783
    {24804604, -35.649556, 55.789761, true},   // se
    {30576671, -80.094797, 359.940270, true},  // south limb, column 2783
    {999910, 66.986277, 23.901931, true},      // sampled
    {1099901, 64.799322, 10.340979, true},     // sampled
    {1199892, 63.413590, 359.494321, true},    // sampled
    {0, 0, 0, false},                          // first point (corner)
    {1548182, 0, 0, false},                    // near corner
};

// ecCodes prints six decimals
const double kRefEpsilon = 2e-6;

void CheckAgainstReference(const geostationary_grid& g, const vector<reference>& refs)
{
	for (const auto& r : refs)
	{
		const point ll = g.LatLon(r.index);

		BOOST_TEST_CONTEXT("index " << r.index)
		{
			if (!r.onDisk)
			{
				BOOST_CHECK(IsMissing(ll.X()));
				BOOST_CHECK(IsMissing(ll.Y()));
				continue;
			}

			BOOST_REQUIRE(!IsMissing(ll.X()));

			double lon = ll.X();
			if (lon < 0)
			{
				lon += 360.;
			}

			// longitude 359.99999x may wrap to 0
			double dlon = fabs(lon - r.lon);
			dlon = fmin(dlon, 360. - dlon);

			BOOST_CHECK_SMALL(ll.Y() - r.lat, kRefEpsilon);
			BOOST_CHECK_SMALL(dlon, kRefEpsilon);
		}
	}
}

BOOST_AUTO_TEST_CASE(CONSTRUCTOR)
{
	BOOST_REQUIRE(fci1km.Ni() == 11136);
	BOOST_REQUIRE(fci1km.Nj() == 11136);
	BOOST_REQUIRE(fci1km.Class() == kRegularGrid);
	BOOST_REQUIRE(fci1km.Type() == kGeostationary);
	BOOST_REQUIRE(fci1km.ScanningMode() == kTopLeft);
	BOOST_REQUIRE(fci1km.SweepAxis() == 'y');

	// Satellite height above equator
	BOOST_CHECK_SMALL(fci1km.Height() - 35786400.05, 0.01);

	// Grid length in projection space is ~1 km and ~2 km
	BOOST_CHECK_SMALL(fci1km.Di() - 1000.0350, 1e-3);
	BOOST_CHECK_SMALL(fci1km.Dj() - 999.9946, 1e-3);
	BOOST_CHECK_SMALL(fci2km.Di() - 2000.0700, 1e-3);
	BOOST_CHECK_SMALL(fci2km.Dj() - 1999.9891, 1e-3);

	// Corners are in space
	BOOST_CHECK(IsMissing(fci1km.FirstPoint().X()));
	BOOST_CHECK(IsMissing(fci1km.LastPoint().X()));
	BOOST_CHECK(IsMissing(fci1km.TopRight().X()));
	BOOST_CHECK(IsMissing(fci1km.BottomLeft().X()));

	const point pfp = fci1km.ProjectedFirstPoint();
	BOOST_CHECK_SMALL(pfp.X() - (-5567.5 * fci1km.Di()), 1e-6);
	BOOST_CHECK_SMALL(pfp.Y() - (5567.5 * fci1km.Dj()), 1e-6);
}

BOOST_AUTO_TEST_CASE(LATLON_VS_ECCODES_1KM)
{
	CheckAgainstReference(fci1km, fci1kmRef);
}

BOOST_AUTO_TEST_CASE(LATLON_VS_ECCODES_2KM)
{
	CheckAgainstReference(fci2km, fci2kmRef);
}

BOOST_AUTO_TEST_CASE(LATLON_VS_OGR)
{
	// Closed-form implementation should agree with PROJ/OGR
	for (const auto& r : fci2kmRef)
	{
		if (!r.onDisk)
		{
			continue;
		}

		const size_t i = r.index % fci2km.Ni();
		const size_t j = r.index / fci2km.Ni();
		const point proj(static_cast<double>(i) * fci2km.Di(), -static_cast<double>(j) * fci2km.Dj());

		const point closed = fci2km.LatLon(proj);
		const point ogr = fci2km.regular_grid::LatLon(proj);

		BOOST_TEST_CONTEXT("index " << r.index)
		{
			BOOST_CHECK_SMALL(closed.X() - ogr.X(), 1e-7);
			BOOST_CHECK_SMALL(closed.Y() - ogr.Y(), 1e-7);
		}
	}
}

BOOST_AUTO_TEST_CASE(ROUNDTRIP)
{
	// latlon -> grid xy -> latlon
	for (const auto& r : fci1kmRef)
	{
		if (!r.onDisk)
		{
			continue;
		}

		const point xy = fci1km.XY(point(r.lon, r.lat));

		BOOST_TEST_CONTEXT("index " << r.index)
		{
			BOOST_CHECK_SMALL(xy.X() - static_cast<double>(r.index % fci1km.Ni()), 1e-2);
			BOOST_CHECK_SMALL(xy.Y() - static_cast<double>(r.index / fci1km.Ni()), 1e-2);
		}
	}

	// Points not visible from satellite
	BOOST_CHECK(IsMissing(fci1km.XY(point(180., 0.)).X()));
	BOOST_CHECK(IsMissing(fci1km.XY(point(0., 89.)).X()));
	BOOST_CHECK(IsMissing(fci1km.Projected(point(100., 0.)).X()));
}

BOOST_AUTO_TEST_CASE(XY_2KM_TO_1KM)
{
	// Use small sub-sampled grids with the same geometry as FCI to keep the test fast:
	// full disk 1/32 of 1 km grid (348x348) and 1/64 (174x174)

	const geostationary_grid fine(kTopLeft, 348, 348, 6610792, 10868 / 32, 10832 / 32, 173500, 173500, 0, 0, fciEarth);
	const geostationary_grid coarse(kTopLeft, 174, 174, 6610792, 10868 / 64, 10832 / 64, 86500, 86500, 0, 0, fciEarth);

	// coarse -> fine: point i in fine grid is at (i - 173.5) * di_fine = (i' - 86.5) * di_coarse

	const auto xy = coarse.XY(fine);
	BOOST_REQUIRE(xy.size() == fine.Size());

	const double ratioX = fine.Di() / coarse.Di();
	const double ratioY = fine.Dj() / coarse.Dj();

	BOOST_CHECK_SMALL(ratioX - 0.5, 1e-2);

	for (size_t j : {0ul, 1ul, 100ul, 173ul, 174ul, 300ul, 347ul})
	{
		for (size_t i : {0ul, 1ul, 50ul, 173ul, 174ul, 346ul, 347ul})
		{
			const double ex = (static_cast<double>(i) - 173.5) * ratioX + 86.5;
			const double ey = (static_cast<double>(j) - 173.5) * ratioY + 86.5;
			const point& p = xy[j * fine.Ni() + i];

			BOOST_TEST_CONTEXT("i=" << i << " j=" << j)
			{
				if (ex < 0 || ex > 173 || ey < 0 || ey > 173)
				{
					BOOST_CHECK(IsMissing(p.X()));
				}
				else
				{
					BOOST_CHECK_SMALL(p.X() - ex, 1e-9);
					BOOST_CHECK_SMALL(p.Y() - ey, 1e-9);
				}
			}
		}
	}

	// Same projection via XY(latlon) must agree for on-disk points
	const size_t idx = 100 * fine.Ni() + 200;
	const point viaLatLon = coarse.XY(fine.LatLon(idx));
	BOOST_CHECK_SMALL(viaLatLon.X() - xy[idx].X(), 1e-6);
	BOOST_CHECK_SMALL(viaLatLon.Y() - xy[idx].Y(), 1e-6);
}

BOOST_AUTO_TEST_CASE(EQUALITY)
{
	geostationary_grid copy(fci2km);
	BOOST_CHECK(copy == fci2km);
	BOOST_CHECK(copy.Hash() == fci2km.Hash());
	BOOST_CHECK(fci1km != fci2km);

	const geostationary_grid other(kTopLeft, 5568, 5568, 6610792, 5434, 5416, 2783500, 2783500, 0, 0, fciEarth, 'x');
	BOOST_CHECK(other != fci2km);
	BOOST_CHECK(other.Hash() != fci2km.Hash());

	const geostationary_grid cloned = *dynamic_cast<geostationary_grid*>(fci2km.Clone().get());
	BOOST_CHECK(cloned == fci2km);
}

#ifdef SERIALIZATION
BOOST_AUTO_TEST_CASE(SERIALIZE)
{
	std::stringstream ss;
	std::shared_ptr<geostationary_grid> in = std::make_shared<geostationary_grid>(fci2km);

	{
		cereal::JSONOutputArchive archive(ss);
		archive(in);
	}

	std::shared_ptr<geostationary_grid> out = nullptr;

	{
		cereal::JSONInputArchive archive(ss);
		archive(out);
	}

	BOOST_REQUIRE(fci2km == *out);
}
#endif
