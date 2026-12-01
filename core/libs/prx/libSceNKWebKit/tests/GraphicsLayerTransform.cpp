#include "prx/libc/include/general/VabiMacros.hpp"
#include "prx/libSceNKWebKit/include/GraphicsLayerTransformExports.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

using NKWebKit::WebCoreAbi::GraphicsLayerTransform;

static void Check(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "graphics layer transform check failed at line %d\n", line);
        std::fflush(stderr);
        std::_Exit(1);
    }
}
#define Require(value) Check((value), __LINE__)

static const auto constructors = {&_ZN7WebCore22GraphicsLayerTransformC1Ev, &_ZN7WebCore22GraphicsLayerTransformC2Ev};

static bool IsIdentity(const unsigned char* bytes) {
    double matrix[4][4];
    std::memcpy(matrix, bytes, sizeof(matrix));
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
            if (matrix[row][column] != (row == column ? 1.0 : 0.0)) return false;
        }
    }
    return true;
}

int main() {
    for (const auto construct : constructors) {
        alignas(16) unsigned char bytes[544];
        std::memset(bytes, 0xA5, sizeof(bytes));
        construct(reinterpret_cast<GraphicsLayerTransform*>(bytes));
        float floats[7];
        std::memcpy(floats, bytes, sizeof(floats));
        Require(floats[0] == 0.5f && floats[1] == 0.5f && floats[2] == 0.0f);
        for (int i = 3; i < 7; ++i) Require(floats[i] == 0.0f);
        Require(bytes[28] == 1 && bytes[29] == 0 && bytes[30] == 0);
        Require(bytes[31] == 0xA5);
        Require(IsIdentity(bytes + 32));
        Require(IsIdentity(bytes + 160));
        Require(IsIdentity(bytes + 288));
        Require(IsIdentity(bytes + 416));
        bool thrown = false;
        try {
            construct(nullptr);
        } catch (const std::invalid_argument&) {
            thrown = true;
        }
        Require(thrown);
    }
    return 0;
}
