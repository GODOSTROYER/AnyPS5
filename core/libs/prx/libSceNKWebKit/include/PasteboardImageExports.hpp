#pragma once

#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/src/PasteboardImageAbi.hpp"

extern "C" {

void APS5_VABI _ZN7WebCore15PasteboardImageC1Ev(NKWebKit::WebCoreAbi::LegacyPasteboardImage* self);
void APS5_VABI _ZN7WebCore15PasteboardImageC2Ev(NKWebKit::WebCoreAbi::LegacyPasteboardImage* self);
void APS5_VABI _ZN7WebCore15PasteboardImageD1Ev(NKWebKit::WebCoreAbi::LegacyPasteboardImage* self);
void APS5_VABI _ZN7WebCore15PasteboardImageD2Ev(NKWebKit::WebCoreAbi::LegacyPasteboardImage* self);

}
