#pragma once

#include "SceTypes.hpp"
#include "prx/libSceNKWebKit/src/KeyframeValueListAbi.hpp"

extern "C" {

void APS5_VABI _ZN7WebCore17KeyframeValueList6insertESt10unique_ptrIKNS_14AnimationValueESt14default_deleteIS3_EE(
    NKWebKit::WebCoreAbi::KeyframeValueList* self, const NKWebKit::WebCoreAbi::AnimationValue** value);

}
