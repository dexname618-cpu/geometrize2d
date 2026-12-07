#ifndef COREPARSE_H
#define COREPARSE_H

#include <Geode/binding/GameObject.hpp>
#include <arc/future/Future.hpp>
#include <matjson.hpp>
#include <unordered_set>

namespace core::json2gdo {

    namespace ShapeID {
        constexpr int Square = 211;        // lightsquare_01_05_color_001.png (30x30)
        constexpr int RectShape = 693;     // lighttriangle_01_02_color_001.png (30x30)
        constexpr int Triangle = 3803;     // particle_03_001.png (16x16)
        constexpr int Circle = 3802;       // particle_02_001.png (16x16)
        constexpr int Ellipse = 3802;      // particle_02_001.png (16x16)
        constexpr int Line = 211;          // lightsquare_01_05_color_001.png (30x30)
    }

    enum JsonShapeType : int {
        TypeRectangle        = 1,
        TypeRotatedRectangle = 2,
        TypeTriangle         = 4,
        TypeEllipse          = 8,
        TypeRotatedEllipse   = 16,
        TypeCircle           = 32,
        TypeLine             = 64,
        TypeQuadraticBezier  = 128
    };

    inline const std::unordered_set<int> m_validObjTypes = {
        TypeRectangle,
        TypeRotatedRectangle,
        TypeTriangle,
        TypeEllipse,
        TypeRotatedEllipse,
        TypeCircle,
        TypeLine
    };

    struct ParseOptions {
        cocos2d::CCPoint positionOffset;
        float drawScale;
        int zOrderOffset;
    };

    struct ParseResult {
        std::string objects;
        int objectsCount;
    };

    ParseResult parse(const matjson::Value& json, ParseOptions options);
    arc::Future<ParseResult> asyncParse(const matjson::Value& json, ParseOptions options);
    void rgbToHsv(float fR, float fG, float fB, float& fH, float& fS, float& fV);
}

#endif
