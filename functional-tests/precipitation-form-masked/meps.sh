#!/bin/sh
set -x

if [ -z "$HIMAN" ]; then
	export HIMAN="../../himan-bin/himan"
fi

rm -f PRECFORM5-N_*.grib2

../../bin/download-if-not-exists.sh precipitation-form-masked_meps_source.grib2

$HIMAN -d 4 -f meps.json precipitation-form-masked_meps_source.grib2 --no-cuda

grib_compare PRECFORM5-N_cf0.grib2 result_cf0.grib2

if [ $? -ne 0 ]; then
	echo precipitation-form-masked/meps failed on CPU
	exit 1
fi

echo precipitation-form-masked/meps success on CPU
rm -f PRECFORM5-N_*.grib2
