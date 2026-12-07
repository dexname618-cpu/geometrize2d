#include "./jsonToGDO.h"

#include <Geode/utils/async.hpp>
#include <Geode/utils/StringBuffer.hpp>
#include <algorithm>
#include <cmath>

namespace {

bool isForbiddenType(int type) {
    return type == 6 || type == 7 || type == 64 || type == 128;
}

const matjson::Value& extractShapesArray(const matjson::Value& json) {
    if (json.isObject() && json.contains("shapes") && json["shapes"].isArray()) {
        return json["shapes"];
    }
    return json;
}

}

core::json2gdo::ParseResult core::json2gdo::parse(const matjson::Value &json, ParseOptions options) {
    geode::utils::StringBuffer<> objsBuf;
    int objsCount = 0;

    const matjson::Value& shapesList = extractShapesArray(json);

    for (auto obj : shapesList) {
        auto objScore = obj["score"].asDouble();
        if (!objScore || objScore.unwrap() <= 0.0) {
            continue;
        }

        int type = 0;
        if (auto objType = obj["type"].asInt()) {
            type = objType.unwrap();
            if (isForbiddenType(type) || !m_validObjTypes.contains(type)) {
                continue;
            }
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
                double minX = std::min(x1Res.unwrap(), x2Res.unwrap());
                double minY = std::min(y1Res.unwrap(), y2Res.unwrap());
                double maxX = std::max(x1Res.unwrap(), x2Res.unwrap());
                double maxY = std::max(y1Res.unwrap(), y2Res.unwrap());

                double w = (maxX - minX) + 1.0;
                double h = (maxY - minY) + 1.0;

                double cx = minX + w * 0.5;
                double cy = -(minY + h * 0.5);

                posX += static_cast<float>(cx * options.drawScale);
                posY += static_cast<float>(cy * options.drawScale);

                scaleX = static_cast<float>(w * options.drawScale / 4.0 * 0.16);
                scaleY = static_cast<float>(h * options.drawScale / 4.0 * 0.16);

                if (type == 1) {
                    if (auto rotRes = obj["data"][4].asDouble()) {
                        rotation = static_cast<float>(-rotRes.unwrap());
                    }
                }
            }
        } else if (type == 4 || type == 16) {
            auto cxRes = obj["data"][0].asDouble();
            auto cyRes = obj["data"][1].asDouble();
            auto rxRes = obj["data"][2].asDouble();
            auto ryRes = obj["data"][3].asDouble();

            if (cxRes && cyRes) {
                posX += static_cast<float>(cxRes.unwrap() * options.drawScale);
                posY -= static_cast<float>(cyRes.unwrap() * options.drawScale);
            }

            if (rxRes) {
                double diameterX = rxRes.unwrap() * 2.0;
                scaleX = static_cast<float>(diameterX * options.drawScale / 4.0 * 0.16);
                if (ryRes) {
                    double diameterY = ryRes.unwrap() * 2.0;
                    scaleY = static_cast<float>(diameterY * options.drawScale / 4.0 * 0.16);
                } else {
                    scaleY = scaleX;
                }
            }

            if (auto rotRes = obj["data"][4].asDouble()) {
                rotation = static_cast<float>(-rotRes.unwrap());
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
        objsCount++;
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
