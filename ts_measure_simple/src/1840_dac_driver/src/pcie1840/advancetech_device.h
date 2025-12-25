#ifndef __ADVANCETECH_DEVICE_H__
#define __ADVANCETECH_DEVICE_H__

#include <cstdint>
#include "compatibility.h"
#include "bdaqctrl.h"

using namespace Automation::BDaq;

uint32_t getMarkFromValueRange(int valuerange);
float getScalar(int valuerange);

#endif //__ADVANCETECH_DEVICE_H__