#include "../layers/ImportPopup.h"

#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include <Geode/binding/GameManager.hpp>

using namespace geode::prelude;

class $modify(MyEditorUI, EditorUI) {

	void onImgToGD(CCObject*) {
		auto selectedObjs = CCArrayExt<GameObject*>(this->getSelectedObjects());

		if (selectedObjs.size() != 1) {
			return FLAlertLayer::create(
				"Info",
				"You have to choose <cg>exactly one</c> object to be the down-left corner of the image!",
				"OK"
			)->show();
		}

		auto* targetObj = selectedObjs[0];
		if (!targetObj) {
			log::warn("[geometrize2gd] Selected object is null");
			return;
		}

		auto importPopup = ImportPopup::create(targetObj->getPosition());
		if (!importPopup) {
			log::warn("[geometrize2gd] ImportPopup::create returned null");
			return;
		}

		if (auto* scene = CCScene::get()) {
			scene->addChild(importPopup);
		}
	}

	CCMenu* findEditButtonsMenu() {
		if (auto* scrollLayer = this->getChildByIDRecursive("alphalaneous.editortab_api/edit-button-scroll-layer")) {
			if (auto* editButtons = typeinfo_cast<CCMenu*>(scrollLayer->getChildByIDRecursive("edit-buttons"))) {
				return editButtons;
			}
		}
		if (auto* editButtons = typeinfo_cast<CCMenu*>(this->getChildByIDRecursive("edit-buttons"))) {
			return editButtons;
		}
		return nullptr;
	}

	void addJsonButton() {
		auto* btn = this->getSpriteButton(
			"geometrize2gd.png"_spr,
			menu_selector(MyEditorUI::onImgToGD),
			nullptr,
			0.9f
		);
		if (!btn) {
			log::warn("[geometrize2gd] Failed to create button for geometrize2gd.png");
			return;
		}

		btn->setID("json-import-btn"_spr);

		if (auto* editButtons = this->findEditButtonsMenu()) {
			if (!editButtons->getChildByID("json-import-btn"_spr)) {
				editButtons->addChild(btn);
				editButtons->updateLayout();
			}
			return;
		}

		if (m_editButtonBar && m_editButtonBar->m_buttonArray) {
			for (auto* node : CCArrayExt<CCNode*>(m_editButtonBar->m_buttonArray)) {
				if (node && node->getID() == "json-import-btn"_spr) {
					return;
				}
			}

			m_editButtonBar->m_buttonArray->addObject(btn);

			auto* gm = GameManager::sharedState();
			int rows = gm ? gm->getIntGameVariable("0049") : 2;
			int columns = gm ? gm->getIntGameVariable("0050") : 6;
			if (rows <= 0) rows = 2;
			if (columns <= 0) columns = 6;

			m_editButtonBar->reloadItems(rows, columns);
		}
	}

	bool init(LevelEditorLayer* editorLayer) {
		if (!EditorUI::init(editorLayer)) return false;
		this->addJsonButton();
		return true;
	}

	void createMoveMenu() {
		EditorUI::createMoveMenu();
		this->addJsonButton();
	}
};
