#pragma once

#include "prx/libSceNKWebKit/src/WebCoreTypes.hpp"

#include <cstddef>

namespace NKWebKit::WebCoreAbi {

struct FloatPoint3D {
    float m_x{0.0f};
    float m_y{0.0f};
    float m_z{0.0f};
};

struct GraphicsLayerTransform {
    FloatPoint3D m_anchorPoint;
    WebCore::FloatPoint m_position;
    WebCore::FloatSize m_size;
    bool m_flattening;
    bool m_dirty;
    bool m_childrenDirty;
    WebCore::TransformationMatrix m_local;
    WebCore::TransformationMatrix m_children;
    WebCore::TransformationMatrix m_combined;
    WebCore::TransformationMatrix m_combinedForChildren;
};

static_assert(sizeof(FloatPoint3D) == 12);
static_assert(alignof(FloatPoint3D) == 4);
static_assert(sizeof(GraphicsLayerTransform) == 544);
static_assert(alignof(GraphicsLayerTransform) == 16);
static_assert(offsetof(GraphicsLayerTransform, m_anchorPoint) == 0);
static_assert(offsetof(GraphicsLayerTransform, m_position) == 12);
static_assert(offsetof(GraphicsLayerTransform, m_size) == 20);
static_assert(offsetof(GraphicsLayerTransform, m_flattening) == 28);
static_assert(offsetof(GraphicsLayerTransform, m_dirty) == 29);
static_assert(offsetof(GraphicsLayerTransform, m_childrenDirty) == 30);
static_assert(offsetof(GraphicsLayerTransform, m_local) == 32);
static_assert(offsetof(GraphicsLayerTransform, m_children) == 160);
static_assert(offsetof(GraphicsLayerTransform, m_combined) == 288);
static_assert(offsetof(GraphicsLayerTransform, m_combinedForChildren) == 416);

}  // namespace NKWebKit::WebCoreAbi
