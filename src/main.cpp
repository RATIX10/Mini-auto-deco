bool randRot = Mod::get()->getSettingValue<bool>("random-rotation");
        bool applyHidden = Mod::get()->getSettingValue<bool>("apply-as-hidden");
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

                    if (applyHidden) {
                        obj->setOpacity(0);
                        obj->m_isHide = true;
                    }

                    createdObjs->addObject(obj);
                }
            }

            appliedCount++;
        }
