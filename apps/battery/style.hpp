// SPDX-License-Identifier: GPL-3.0-only
// image models for the installed style
#ifndef APPS_BATTERY_STYLE_HPP
#define APPS_BATTERY_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/battery/gauges/gauges.hpp"
#elif defined STYLE_BARS
#include "apps/battery/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/battery/classic/classic.hpp"
#else
#include "apps/battery/basic/basic.hpp"
#endif
#endif
