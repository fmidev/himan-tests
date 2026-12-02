#!/bin/sh
#
# Interpolate geostationary (space view) data to a geostationary grid with twice the resolution
# (same projection, like FCI 2 km -> 1 km)

set -ux

if [ -z "$HIMAN" ]; then
	export HIMAN="../../himan"
fi

OUT=FCI-CH1_top_0_geos_348_348_0_000.grib2

rm -f FCI-CH*_top_0_geos_*.grib2

$HIMAN -d 4 -f interp.json --no-database --param-file param-file.txt fci-small-source.grib2

if [ "$(grib_get -p Nx,Ny,dx,dy,Xp,Yp $OUT)" != "348 348 340 338 173500 173500" ]; then
	echo geostationary/interp failed: grid definition differs
	exit 1
fi

grib_compare -A 0.0001 result-$OUT $OUT

if [ $? -eq 0 ];then
	echo geostationary/interp success!
else
	echo geostationary/interp failed
	exit 1
fi

rm -f $OUT
