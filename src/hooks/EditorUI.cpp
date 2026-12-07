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

	void addButtonToBar(EditButtonBar* bar) {
		if (!bar || !bar->m_buttonArray) {
			return;
		}

		for (auto* node : CCArrayExt<CCNode*>(bar->m_buttonArray)) {
			if (node && node->getID() == "json-import-btn"_spr) {
				return;
			}
		}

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
		bar->m_buttonArray->addObject(btn);

		auto* gm = GameManager::sharedState();
		int rows = gm ? gm->getIntGameVariable("0049") : 2;
		int columns = gm ? gm->getIntGameVariable("0050") : 6;
		if (rows <= 0) rows = 2;
		if (columns <= 0) columns = 6;

		bar->reloadItems(rows, columns);
	}

	void addJsonButtonToAllBars() {
		if (m_editButtonBar) {
			this->addButtonToBar(m_editButtonBar);
		}

		for (auto* child : CCArrayExt<CCNode*>(this->getChildren())) {
			if (auto* bar = typeinfo_cast<EditButtonBar*>(child)) {
				this->addButtonToBar(bar);
			}
		}
	}

	bool init(LevelEditorLayer* editorLayer) {
		if (!EditorUI::init(editorLayer)) return false;
		this->addJsonButtonToAllBars();
		return true;
	}

	void createMoveMenu() {
		EditorUI::createMoveMenu();
		this->addJsonButtonToAllBars();
	}

	void onToggleEditMode(CCObject* sender) {
		EditorUI::onToggleEditMode(sender);
		this->addJsonButtonToAllBars();
	}
};
