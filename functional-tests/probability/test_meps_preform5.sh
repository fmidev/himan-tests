#!/bin/sh

# Probability of precipitation form from PRECFORM5-N has to be a joint
# probability (it precipitates AND the form is X): ensemble members with
# missing value, ie. no precipitation, are counted in the ensemble size.
#
# Source data is the PRECFORM2-N ensemble with parameter number changed to
# PRECFORM5-N, so the results must be identical to those of PRECFORM2-N.

set -x

if [ -z "$HIMAN" ]; then
	export HIMAN="../../himan-bin/build/debug/himan"
fi

rm -f PROB*grib2 meps_preform5_source.grib

grib_set -s parameterNumber=198 meps_preform_source.grib meps_preform5_source.grib

$HIMAN -d 5 -f meps_preform5.json --no-cuda meps_preform5_source.grib

grib_compare ./PROB-RAIN_height_0_lcc_889_949_0_048_5.grib2 meps_rain_result.grib

if [ $? -ne 0 ]; then
	echo probability/meps_preform5 failed on CPU!
	exit 1
fi

echo probability/meps_preform5 success on CPU!

rm -f PROB*grib2 meps_preform5_source.grib
