#include "./jsonToGDO.h"

#include <Geode/utils/async.hpp>
#include <Geode/utils/StringBuffer.hpp>
#include <cmath>

core::json2gdo::ParseResult core::json2gdo::parse(const matjson::Value &json, ParseOptions options) {
    geode::utils::StringBuffer<> objsBuf;
    int objsCount = 0;

    for (auto obj : json) {
        auto objScore = obj["score"].asDouble();
        if (!objScore || objScore.unwrap() <= 0) {
            continue;
        }

        int type = 0;
        if (auto objType = obj["type"].asInt()) {
            type = objType.unwrap();
            if (!m_validObjTypes.contains(type)) {
                continue;
            }
            objsCount++;
        } else {
            continue;
        }

        float posX = options.positionOffset.x;
        float posY = options.positionOffset.y;
        float scaleX = 1.f, scaleY = 1.f, rotation = 0.f;

        auto redResult = obj["color"][0].asDouble();
        auto greenResult = obj["color"][1].asDouble();
        auto blueResult = obj["color"][2].asDouble();

        if (type == 0 || type == 1) {
            auto x1Res = obj["data"][0].asDouble();
            auto y1Res = obj["data"][1].asDouble();
            auto x2Res = obj["data"][2].asDouble();
            auto y2Res = obj["data"][3].asDouble();

            if (x1Res && y1Res && x2Res && y2Res) {
                double x1 = x1Res.unwrap();
                double y1 = y1Res.unwrap();
                double x2 = x2Res.unwrap();
                double y2 = y2Res.unwrap();

                double cx = (x1 + x2) * 0.5;
                double cy = -((y1 + y2) * 0.5);
                double w = std::abs(x2 - x1);
                double h = std::abs(y2 - y1);

                posX += static_cast<float>(cx * options.drawScale);
                posY += static_cast<float>(cy * options.drawScale);

                scaleX = static_cast<float>(w * options.drawScale / 4.0 * 0.16);
                scaleY = static_cast<float>(h * options.drawScale / 4.0 * 0.16);

                if (type == 1) {
                    if (auto rotRes = obj["data"][4].asDouble()) {
                        rotation = static_cast<float>(rotRes.unwrap());
                    }
                }
            }
        } else {
            if (auto posXResult = obj["data"][0].asDouble()) {
                posX += static_cast<float>(posXResult.unwrap() * options.drawScale);
            }
            if (auto posYResult = obj["data"][1].asDouble()) {
                posY -= static_cast<float>(posYResult.unwrap() * options.drawScale);
            }
            if (auto scaleXResult = obj["data"][2].asDouble()) {
                scaleX = static_cast<float>(scaleXResult.unwrap() * options.drawScale / 4.0 * 0.16);
            }
            if (auto scaleYResult = obj["data"][3].asDouble()) {
                scaleY = static_cast<float>(scaleYResult.unwrap() * options.drawScale / 4.0 * 0.16);
            } else {
                scaleY = scaleX;
            }
            if (auto rotationResult = obj["data"][4].asDouble()) {
                rotation = static_cast<float>(-rotationResult.unwrap());
            }
        }

        float h = 0.f, s = 0.f, v = 0.f;
        if (redResult && greenResult && blueResult) {
            rgbToHsv(
                static_cast<float>(redResult.unwrap() / 255.0),
                static_cast<float>(greenResult.unwrap() / 255.0),
                static_cast<float>(blueResult.unwrap() / 255.0),
                h, s, v
            );
        }

        int objID = (type == 0 || type == 1) ? m_rectID : m_circleID;

        objsBuf.append(
            "1,{},2,{},3,{},128,{},129,{},6,{},41,1,42,1,21,1010,22,1010,43,{}a{}a{}a1a1,44,{}a{}a{}a1a1,25,{},372,1;",
            objID, posX, posY, scaleX, scaleY, rotation,
            h, s, v, h, s, v, options.zOrderOffset
        );
        options.zOrderOffset++;
    }

    return ParseResult {.objects = objsBuf.str(), .objectsCount = objsCount};
}

arc::Future<core::json2gdo::ParseResult> core::json2gdo::asyncParse(const matjson::Value &json, ParseOptions options) {
    auto handle = geode::async::runtime().spawnBlocking<ParseResult>(
        [json, options]() {
            return parse(json, options);
        }
    );

    auto result = co_await handle;
    co_return result;
}

void core::json2gdo::rgbToHsv(float fR, float fG, float fB, float &fH, float &fS, float &fV) {
    float fCMax = std::max(std::max(fR, fG), fB);
    float fCMin = std::min(std::min(fR, fG), fB);
    float fDelta = fCMax - fCMin;

    if (fDelta > 0) {
        if (fCMax == fR) {
            fH = 60 * (fmod(((fG - fB) / fDelta), 6));
        } else if (fCMax == fG) {
            fH = 60 * (((fB - fR) / fDelta) + 2);
        } else if (fCMax == fB) {
            fH = 60 * (((fR - fG) / fDelta) + 4);
        }

        if (fCMax > 0) {
            fS = fDelta / fCMax;
        } else {
            fS = 0;
        }

        fV = fCMax;
    } else {
        fH = 0;
        fS = 0;
        fV = fCMax;
    }

    if (fH < 0) {
        fH = 360 + fH;
    }
}
