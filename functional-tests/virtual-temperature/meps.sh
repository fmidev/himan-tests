#!/bin/sh
set -x

if [ -z "$HIMAN" ]; then
	export HIMAN="../../himan-bin/himan"
fi

rm -f TVIRT-K.grib2

../../bin/download-if-not-exists.sh virtual-temperature_meps_source.grib2

$HIMAN -d 4 -f meps.json virtual-temperature_meps_source.grib2 --no-cuda

grib_compare -A 0.001 TVIRT-K.grib2 result_meps.grib2

if [ $? -ne 0 ]; then
	echo virtual-temperature/meps failed on CPU
	exit 1
fi

echo virtual-temperature/meps success on CPU
rm -f TVIRT-K.grib2
