#ifndef USE_DEGREES_H
#define USE_DEGREES_H

#define _USE_MATH_DEFINES
#include <math.h>

FLOAT radians(FLOAT degrees) {return degrees * FLOAT(M_PI) / 180.0f; }

#define sin(hr) sin(radians(hr))
#define cos(hr) cos(radians(hr))
#define tan(hr) tan(radians(hr))

#endif