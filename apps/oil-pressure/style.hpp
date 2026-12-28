// SPDX-License-Identifier: GPL-3.0-only
// image models for the installed style
#ifndef APPS_OIL_PRESSURE_STYLE_HPP
#define APPS_OIL_PRESSURE_STYLE_HPP
#if defined STYLE_BARS
#include "apps/oil-pressure/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/oil-pressure/classic/classic.hpp"
#else
#include "apps/oil-pressure/gauges/gauges.hpp"
#endif
#endif
