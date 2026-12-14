#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/JsonValidation.hpp>
#include <matjson.hpp>
#include <filesystem>
#include <fstream>
#include <vector>
#include <map>
#include <set>
#include <cmath>
#include <cstdlib>

using namespace geode::prelude;
namespace fs = std::filesystem;

enum class DecoCategory {
    Block,
    Spike,
    Slope,
    OrbPad,
    Other
};

struct DecoOffsetItem {
    int objectID;
    float dx;
    float dy;
    float rotation;
    float scaleX;
    float scaleY;
    int zOrderOffset;
};

struct CategoryStyle {
    std::vector<DecoOffsetItem> items;
    bool hasSample = false;
};

static std::map<DecoCategory, CategoryStyle> g_savedStyles;
static std::set<GameObject*> g_sampleBaseObjects;

static std::string getActiveStyleName() {
    auto style = Mod::get()->getSettingValue<std::string>("active-style");
    if (style != "default" && style != "modern" && style != "blood") {
        return "default";
    }
    return style;
}

static fs::path getStyleFilePath(std::string const& styleName) {
    return Mod::get()->getSaveDir() / ("style_" + styleName + ".json");
}

static std::string categoryToKey(DecoCategory cat) {
    switch (cat) {
        case DecoCategory::Block:  return "block";
        case DecoCategory::Spike:  return "spike";
        case DecoCategory::Slope:  return "slope";
        case DecoCategory::OrbPad: return "orb_pad";
        default: return "other";
    }
}

static DecoCategory keyToCategory(std::string const& key) {
    if (key == "block") return DecoCategory::Block;
    if (key == "spike") return DecoCategory::Spike;
    if (key == "slope") return DecoCategory::Slope;
    if (key == "orb_pad") return DecoCategory::OrbPad;
    return DecoCategory::Other;
}

// Predinštalované základné šablóny pre Modern a Blood
static std::map<DecoCategory, CategoryStyle> createBuiltinPreset(std::string const& styleName) {
    std::map<DecoCategory, CategoryStyle> preset;

    if (styleName == "modern") {
        // Čisté geometrické akcenty a glow detaily okolo objektov
        CategoryStyle blockStyle;
        blockStyle.items = {
            { 1753,  0.0f,  15.0f,   0.0f, 0.85f, 0.25f, 2 },
            { 1753,  0.0f, -15.0f, 180.0f, 0.85f, 0.25f, 2 },
            { 1753, -15.0f,  0.0f,  90.0f, 0.85f, 0.25f, 2 },
            { 1753,  15.0f,  0.0f, -90.0f, 0.85f, 0.25f, 2 }
        };
        blockStyle.hasSample = true;
        preset[DecoCategory::Block] = blockStyle;

        CategoryStyle spikeStyle;
        spikeStyle.items = {
            { 1753, 0.0f, -8.0f, 0.0f, 0.65f, 0.35f, 2 }
        };
        spikeStyle.hasSample = true;
        preset[DecoCategory::Spike] = spikeStyle;

        CategoryStyle slopeStyle;
        slopeStyle.items = {
            { 1753, 0.0f, 12.0f, 0.0f, 0.75f, 0.25f, 2 }
        };
        slopeStyle.hasSample = true;
        preset[DecoCategory::Slope] = slopeStyle;

        CategoryStyle orbStyle;
        orbStyle.items = {
            { 1753, 0.0f, 0.0f, 0.0f, 0.7f, 0.7f, -1 }
        };
        orbStyle.hasSample = true;
        preset[DecoCategory::OrbPad] = orbStyle;
    } else if (styleName == "blood") {
        // Ostrejšie/výraznejšie akcenty pre Blood / Hell štýl
        CategoryStyle blockStyle;
        blockStyle.items = {
            { 8,    -10.0f,  16.0f,   0.0f, 0.45f, 0.45f, 2 },
            { 8,     10.0f,  16.0f,   0.0f, 0.45f, 0.45f, 2 },
            { 1753,   0.0f,   0.0f,  45.0f, 0.8f,  0.8f, -1 }
        };
        blockStyle.hasSample = true;
        preset[DecoCategory::Block] = blockStyle;

        CategoryStyle spikeStyle;
        spikeStyle.items = {
            { 39,  -8.0f, -6.0f,  15.0f, 0.5f, 0.5f, 2 },
            { 39,   8.0f, -6.0f, -15.0f, 0.5f, 0.5f, 2 }
        };
        spikeStyle.hasSample = true;
        preset[DecoCategory::Spike] = spikeStyle;

        CategoryStyle slopeStyle;
        slopeStyle.items = {
            { 39,  0.0f, 12.0f, 0.0f, 0.55f, 0.55f, 2 }
        };
        slopeStyle.hasSample = true;
        preset[DecoCategory::Slope] = slopeStyle;

        CategoryStyle orbStyle;
        orbStyle.items = {
            { 39,  0.0f,  12.0f,   0.0f, 0.4f, 0.4f, 2 },
            { 39,  0.0f, -12.0f, 180.0f, 0.4f, 0.4f, 2 }
        };
        orbStyle.hasSample = true;
        preset[DecoCategory::OrbPad] = orbStyle;
    }

    return preset;
}

static void saveStylesToFile(std::string const& styleName) {
    matjson::Value root = matjson::Value::object();

    for (auto const& [cat, style] : g_savedStyles) {
        if (!style.hasSample || style.items.empty()) continue;

        matjson::Value arr = matjson::Value::array();
        for (auto const& item : style.items) {
            matjson::Value obj = matjson::Value::object();
            obj.set("id", item.objectID);
            obj.set("dx", item.dx);
            obj.set("dy", item.dy);
            obj.set("rot", item.rotation);
            obj.set("sx", item.scaleX);
            obj.set("sy", item.scaleY);
            obj.set("z", item.zOrderOffset);
            arr.push(obj);
        }
        root.set(categoryToKey(cat), arr);
    }

    auto path = getStyleFilePath(styleName);
    fs::create_directories(path.parent_path());
    std::ofstream out(path);
    if (out.is_open()) {
        out << root.dump(4);
    }
}

static bool loadStylesForActive(bool allowBuiltinFallback = true) {
    std::string styleName = getActiveStyleName();
    auto path = getStyleFilePath(styleName);

    if (fs::exists(path)) {
        std::ifstream in(path);
        if (in.is_open()) {
            std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            auto parsed = matjson::parse(content);
            if (parsed) {
                g_savedStyles.clear();
                auto root = parsed.unwrap();
                if (root.isObject()) {
                    for (auto const& [k, v] : root) {
                        DecoCategory cat = keyToCategory(k);
                        if (cat == DecoCategory::Other || !v.isArray()) continue;

                        CategoryStyle style;
                        for (auto const& elem : v.asArray().unwrap()) {
                            if (!elem.isObject()) continue;
                            DecoOffsetItem item;
                            item.objectID = elem["id"].asInt().unwrapOr(0);
                            item.dx = static_cast<float>(elem["dx"].asDouble().unwrapOr(0.0));
                            item.dy = static_cast<float>(elem["dy"].asDouble().unwrapOr(0.0));
                            item.rotation = static_cast<float>(elem["rot"].asDouble().unwrapOr(0.0));
                            item.scaleX = static_cast<float>(elem["sx"].asDouble().unwrapOr(1.0));
                            item.scaleY = static_cast<float>(elem["sy"].asDouble().unwrapOr(1.0));
                            item.zOrderOffset = elem["z"].asInt().unwrapOr(1);
                            if (item.objectID != 0) {
                                style.items.push_back(item);
                            }
                        }
                        if (!style.items.empty()) {
                            style.hasSample = true;
                            g_savedStyles[cat] = style;
                        }
                    }
                    if (!g_savedStyles.empty()) return true;
                }
            }
        }
    }

    if (allowBuiltinFallback && (styleName == "modern" || styleName == "blood")) {
        g_savedStyles = createBuiltinPreset(styleName);
        return !g_savedStyles.empty();
    }

    return false;
}

std::string trText(std::string const& key) {
    auto lang = Mod::get()->getSettingValue<std::string>("language");
    bool sk = (lang == "Slovenčina");

    if (key == "btn_display") return sk ? "Ukážka vzoru" : "Display Sample";
    if (key == "btn_save") return sk ? "Uložiť štýl" : "Save Style";
    if (key == "btn_load") return sk ? "Načítať súbor" : "Load File";
    if (key == "btn_apply") return sk ? "Mini Auto-Deco" : "Mini Auto-Deco";
    if (key == "display_done") return sk
        ? "Ukážkové objekty pridané. Nadekoruj ich a klikni na Uložiť štýl."
        : "Sample base objects placed. Decorate them and click Save Style.";
    if (key == "no_sel_title") return sk ? "Chýba výber" : "No Selection";
    if (key == "no_sel_save") return sk
        ? "Označ svoj nadekorovaný vzor (základné objekty + pridanú dekoráciu)."
        : "Select your decorated sample (base objects + added decoration).";
    if (key == "no_sel_apply") return sk
        ? "Označ objekty v leveli, na ktoré chceš aplikovať štýl."
        : "Select target objects in the level to apply the style to.";
    if (key == "no_style") return sk
        ? "Nenašiel sa žiadny štýl. Zvoľ štýl modern/blood alebo ulož vlastný cez Uložiť štýl."
        : "No style found. Select modern/blood preset or save your own via Save Style.";
    if (key == "saved_msg") return sk ? "Štýl uložený do súboru! Kategórie: " : "Style saved to file! Categories: ";
    if (key == "loaded_msg") return sk ? "Štýl načítaný: " : "Style loaded: ";
    if (key == "applied_msg") return sk ? "Ozdobených objektov: " : "Decorated objects: ";
    return key;
}

DecoCategory classifyObject(GameObject* obj) {
    if (!obj) return DecoCategory::Other;
    int id = obj->getObjectID();

    if (obj->m_objectType == GameObjectType::Hazard || id == 8 || id == 9 || id == 39 || id == 103 || id == 1332) {
        return DecoCategory::Spike;
    }
    if (obj->m_objectType == GameObjectType::Slope || (id >= 69 && id <= 74) || (id >= 306 && id <= 311)) {
        return DecoCategory::Slope;
    }
    if (obj->m_objectType == GameObjectType::YellowJumpPad ||
        obj->m_objectType == GameObjectType::PinkJumpPad ||
        obj->m_objectType == GameObjectType::YellowJumpOrb ||
        obj->m_objectType == GameObjectType::PinkJumpOrb ||
        obj->m_objectType == GameObjectType::BlueJumpOrb ||
        obj->m_objectType == GameObjectType::GreenJumpOrb ||
        obj->m_objectType == GameObjectType::DashOrb ||
        id == 35 || id == 36 || id == 84 || id == 141 || id == 1022 || id == 1333) {
        return DecoCategory::OrbPad;
    }
    if (obj->m_objectType == GameObjectType::Solid || (id >= 1 && id <= 7) || (id >= 19 && id <= 25)) {
        return DecoCategory::Block;
    }
    return DecoCategory::Other;
}

bool isCategoryEnabled(DecoCategory cat) {
    switch (cat) {
        case DecoCategory::Block:  return Mod::get()->getSettingValue<bool>("apply-to-blocks");
        case DecoCategory::Spike:  return Mod::get()->getSettingValue<bool>("apply-to-spikes");
        case DecoCategory::Slope:  return Mod::get()->getSettingValue<bool>("apply-to-slopes");
        case DecoCategory::OrbPad: return Mod::get()->getSettingValue<bool>("apply-to-orbs");
        default: return false;
    }
}

class $modify(MiniAutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        g_sampleBaseObjects.clear();
        loadStylesForActive(true);

        auto menu = this->getChildByID("editor-buttons-menu");
        if (menu) {
            auto displaySpr = ButtonSprite::create(trText("btn_display").c_str(), "goldFont.fnt", "GJ_button_02.png", 0.6f);
            displaySpr->setScale(0.58f);
            auto displayBtn = CCMenuItemSpriteExtra::create(displaySpr, this, menu_selector(MiniAutoDecoEditorUI::onDisplaySample));
            displayBtn->setID("mini-auto-deco-display"_spr);
            menu->addChild(displayBtn);

            auto saveSpr = ButtonSprite::create(trText("btn_save").c_str(), "goldFont.fnt", "GJ_button_04.png", 0.6f);
            saveSpr->setScale(0.58f);
            auto saveBtn = CCMenuItemSpriteExtra::create(saveSpr, this, menu_selector(MiniAutoDecoEditorUI::onSaveStyleFile));
            saveBtn->setID("mini-auto-deco-save"_spr);
            menu->addChild(saveBtn);

            auto loadSpr = ButtonSprite::create(trText("btn_load").c_str(), "goldFont.fnt", "GJ_button_03.png", 0.6f);
            loadSpr->setScale(0.58f);
            auto loadBtn = CCMenuItemSpriteExtra::create(loadSpr, this, menu_selector(MiniAutoDecoEditorUI::onLoadStyleFile));
            loadBtn->setID("mini-auto-deco-load"_spr);
            menu->addChild(loadBtn);

            auto applySpr = ButtonSprite::create(trText("btn_apply").c_str(), "goldFont.fnt", "GJ_button_01.png", 0.6f);
            applySpr->setScale(0.58f);
            auto applyBtn = CCMenuItemSpriteExtra::create(applySpr, this, menu_selector(MiniAutoDecoEditorUI::onApplyStyle));
            applyBtn->setID("mini-auto-deco-apply"_spr);
            menu->addChild(applyBtn);

            menu->updateLayout();
        }

        return true;
    }

    void onDisplaySample(CCObject*) {
        CCPoint center = m_editorLayer->m_objectLayer->convertToNodeSpace(
            CCDirector::sharedDirector()->getWinSize() / 2.0f
        );

        struct SampleSpec { int id; float dx; float dy; };
        std::vector<SampleSpec> specs = {
            { 1,  -60.0f, 0.0f },
            { 8,  -60.0f, 30.0f },
            { 69,   0.0f, 0.0f },
            { 35,  60.0f, 15.0f }
        };

        CCArray* placed = CCArray::create();
        for (auto const& s : specs) {
            auto* obj = m_editorLayer->createObject(s.id, { center.x + s.dx, center.y + s.dy }, false);
            if (obj) {
                g_sampleBaseObjects.insert(obj);
                placed->addObject(obj);
            }
        }

        if (placed->count() > 0) {
            this->selectObjects(placed, true);
        }

        Notification::create(trText("display_done"), NotificationIcon::Info)->show();
    }

    void onSaveStyleFile(CCObject*) {
        auto sel = this->getSelectedObjects();
        if (!sel || sel->count() == 0) {
            FLAlertLayer::create(trText("no_sel_title").c_str(), trText("no_sel_save"), "OK")->show();
            return;
        }

        g_savedStyles.clear();

        std::vector<GameObject*> baseObjs;
        std::vector<GameObject*> candidateDecos;

        for (auto* obj : CCArrayExt<GameObject*>(sel)) {
            if (!obj) continue;
            DecoCategory cat = classifyObject(obj);
            if (cat != DecoCategory::Other) {
                baseObjs.push_back(obj);
            } else {
                candidateDecos.push_back(obj);
            }
        }

        if (baseObjs.empty()) {
            for (auto* obj : CCArrayExt<GameObject*>(sel)) {
                if (obj) baseObjs.push_back(obj);
            }
        }

        int categoriesFound = 0;
        bool hideBase = Mod::get()->getSettingValue<bool>("hide-sample-base");

        for (auto* base : baseObjs) {
            DecoCategory cat = classifyObject(base);
            if (cat == DecoCategory::Other) cat = DecoCategory::Block;

            CCPoint bPos = base->getPosition();
            auto& style = g_savedStyles[cat];

            for (auto* deco : candidateDecos) {
                CCPoint dPos = deco->getPosition();
                float dist = std::hypot(dPos.x - bPos.x, dPos.y - bPos.y);

                if (dist <= 45.0f) {
                    DecoOffsetItem item;
                    item.objectID = deco->getObjectID();
                    item.dx = dPos.x - bPos.x;
                    item.dy = dPos.y - bPos.y;
                    item.rotation = deco->getRotation();
                    item.scaleX = deco->getScaleX();
                    item.scaleY = deco->getScaleY();
                    item.zOrderOffset = deco->getZOrder() - base->getZOrder();
                    style.items.push_back(item);
                }
            }

            if (!style.items.empty() && !style.hasSample) {
                style.hasSample = true;
                categoriesFound++;
            }

            if (hideBase && g_sampleBaseObjects.count(base)) {
                base->setOpacity(0);
                base->m_isHide = true;
            }
        }

        std::string activeStyle = getActiveStyleName();
        saveStylesToFile(activeStyle);
        Notification::create(trText("saved_msg") + std::to_string(categoriesFound) + " (" + activeStyle + ")", NotificationIcon::Success)->show();
    }

    void onLoadStyleFile(CCObject*) {
        if (loadStylesForActive(true)) {
            Notification::create(trText("loaded_msg") + getActiveStyleName(), NotificationIcon::Success)->show();
        } else {
            FLAlertLayer::create(trText("no_sel_title").c_str(), trText("no_style"), "OK")->show();
        }
    }

    void onApplyStyle(CCObject*) {
        loadStylesForActive(true);

        bool anySaved = false;
        for (auto const& [cat, style] : g_savedStyles) {
            if (style.hasSample && !style.items.empty()) {
                anySaved = true;
                break;
            }
        }

        if (!anySaved) {
            FLAlertLayer::create(trText("no_sel_title").c_str(), trText("no_style"), "OK")->show();
            return;
        }

        auto sel = this->getSelectedObjects();
        if (!sel || sel->count() == 0) {
            FLAlertLayer::create(trText("no_sel_title").c_str(), trText("no_sel_apply"), "OK")->show();
            return;
        }

        bool randRot = Mod::get()->getSettingValue<bool>("random-rotation");
        int appliedCount = 0;
        CCArray* createdObjs = CCArray::create();

        for (auto* target : CCArrayExt<GameObject*>(sel)) {
            if (!target) continue;
            DecoCategory cat = classifyObject(target);
            if (cat == DecoCategory::Other || !isCategoryEnabled(cat)) continue;

            auto it = g_savedStyles.find(cat);
            if (it == g_savedStyles.end() || !it->second.hasSample || it->second.items.empty()) {
                continue;
            }

            CCPoint tPos = target->getPosition();

            for (auto const& item : it->second.items) {
                CCPoint newPos{ tPos.x + item.dx, tPos.y + item.dy };
                auto* obj = m_editorLayer->createObject(item.objectID, newPos, false);
                if (obj) {
                    float rot = item.rotation;
                    if (randRot) {
                        rot += static_cast<float>((std::rand() % 31) - 15);
                    }
                    obj->setRotation(rot);
                    obj->setScaleX(item.scaleX);
                    obj->setScaleY(item.scaleY);
                    obj->setZOrder(target->getZOrder() + item.zOrderOffset);
                    createdObjs->addObject(obj);
                }
            }

            appliedCount++;
        }

        if (createdObjs->count() > 0) {
            this->selectObjects(createdObjs, true);
        }

        Notification::create(trText("applied_msg") + std::to_string(appliedCount), NotificationIcon::Info)->show();
    }
};
