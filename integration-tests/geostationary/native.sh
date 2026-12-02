#!/bin/sh
#
# Read geostationary (grib2 template 3.90 "space view") data, process it in its native grid
# and write it back. Grid definition (section 3) must be retained exactly.

set -ux

if [ -z "$HIMAN" ]; then
	export HIMAN="../../himan"
fi

OUT=FCI-CH2_top_0_geos_174_174_0_000.grib2

rm -f FCI-CH*_top_0_geos_*.grib2

$HIMAN -d 4 -f native.json --no-database --param-file param-file.txt fci-small-source.grib2

KEYS=gridDefinitionTemplateNumber,shapeOfTheEarth,scaleFactorOfEarthMajorAxis,scaledValueOfEarthMajorAxis
KEYS=$KEYS,scaleFactorOfEarthMinorAxis,scaledValueOfEarthMinorAxis,Nx,Ny,latitudeOfSubSatellitePoint
KEYS=$KEYS,longitudeOfSubSatellitePoint,resolutionAndComponentFlags,dx,dy,Xp,Yp,scanningMode
KEYS=$KEYS,orientationOfTheGrid,Nr,Xo,Yo,numberOfMissing

if [ "$(grib_get -p $KEYS fci-small-source.grib2)" != "$(grib_get -p $KEYS $OUT)" ]; then
	echo geostationary/native failed: grid definition differs
	grib_get -p $KEYS fci-small-source.grib2 $OUT
	exit 1
fi

grib_compare -A 0.0001 result-$OUT $OUT

if [ $? -eq 0 ];then
	echo geostationary/native success!
else
	echo geostationary/native failed
	exit 1
fi

rm -f $OUT
