#pragma once

#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/src/DisplayListPutImageDataAbi.hpp"

extern "C" {

void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataC1ENS_22AlphaPremultiplicationEON3WTF3RefINS_9ImageDataENS3_13DumbPtrTraitsIS5_EEEERKNS_7IntRectERKNS_8IntPointES2_(NKWebKit::DisplayListPutImageDataAbi::PutImageData* self, NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication inputFormat, NKWebKit::DisplayListPutImageDataAbi::ImageData** imageData, const WebCore::IntRect* srcRect, const WebCore::IntPoint* destPoint, NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication destFormat);
void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataC2ENS_22AlphaPremultiplicationEON3WTF3RefINS_9ImageDataENS3_13DumbPtrTraitsIS5_EEEERKNS_7IntRectERKNS_8IntPointES2_(NKWebKit::DisplayListPutImageDataAbi::PutImageData* self, NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication inputFormat, NKWebKit::DisplayListPutImageDataAbi::ImageData** imageData, const WebCore::IntRect* srcRect, const WebCore::IntPoint* destPoint, NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication destFormat);
void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataC1ENS_22AlphaPremultiplicationERKNS_9ImageDataERKNS_7IntRectERKNS_8IntPointES2_(NKWebKit::DisplayListPutImageDataAbi::PutImageData* self, NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication inputFormat, const NKWebKit::DisplayListPutImageDataAbi::ImageData* imageData, const WebCore::IntRect* srcRect, const WebCore::IntPoint* destPoint, NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication destFormat);
void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataC2ENS_22AlphaPremultiplicationERKNS_9ImageDataERKNS_7IntRectERKNS_8IntPointES2_(NKWebKit::DisplayListPutImageDataAbi::PutImageData* self, NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication inputFormat, const NKWebKit::DisplayListPutImageDataAbi::ImageData* imageData, const WebCore::IntRect* srcRect, const WebCore::IntPoint* destPoint, NKWebKit::DisplayListPutImageDataAbi::AlphaPremultiplication destFormat);
void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataD0Ev(NKWebKit::DisplayListPutImageDataAbi::PutImageData* self);
void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataD1Ev(NKWebKit::DisplayListPutImageDataAbi::PutImageData* self);
void APS5_VABI _ZN7WebCore11DisplayList12PutImageDataD2Ev(NKWebKit::DisplayListPutImageDataAbi::PutImageData* self);

}
