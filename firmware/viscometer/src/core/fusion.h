#pragma once
#include "types.h"
#include "config.h"

FusedTorque fuse(const TorqueEstimate& a, const TorqueEstimate& b, float chiMax = CHI_MAX);
