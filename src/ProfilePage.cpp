#include "Includes.hpp"
#include <Geode/modify/ProfilePage.hpp>

// adds jetpack and death effect to profile and makes icons into buttons
class $modify(MyProfilePage, ProfilePage)
{
    void loadPageFromUserInfo(GJUserScore* p0)
    {
        ProfilePage::loadPageFromUserInfo(p0);

        if (m_mainLayer == nullptr || m_score == nullptr) return;

        auto playerMenu = m_mainLayer->getChildByID("player-menu");
        if (playerMenu == nullptr) return;

        // check if broken glow
        fixGlow(playerMenu);

        // replaces icons with buttons
        std::vector<std::string> ids;

        for (auto node : CCArrayExt<CCNode*>(playerMenu->getChildren()))
            ids.push_back(node->getID());

        for (auto id : ids)
            replacePlayerIconNodeWithButton(id, playerMenu);

        // adds jetpack and death
        if (Mod::get()->getSettingValue<bool>("jetpackToggle"))
            addJetpack(playerMenu);

        if (Mod::get()->getSettingValue<bool>("deathEffectToggle"))
            addDeathEffect(playerMenu);

        // update layout
        playerMenu->updateLayout();

        // warning for fps drops
        auto scene = CCScene::get();

        if (scene != nullptr)
        {
            int profileCount = 0;

            for (auto node : CCArrayExt<CCNode*>(scene->getChildren()))
            {
                if (typeinfo_cast<ProfilePage*>(node) != nullptr)
                    profileCount++;
            }

            if (profileCount == 3)
            {
                if (!Mod::get()->setSavedValue("shown-profile-fps-popup", true))
                {
                    auto popup = FLAlertLayer::create(
                        "Note",
                        "If you continue doing this your fps will drop a lot so be careful",
                        "OK"
                    );

                    if (popup != nullptr)
                    {
                        popup->m_scene = this;
                        popup->show();
                    }
                }
            }
        }

        // if no jetpack
        if (!Mod::get()->getSettingValue<bool>("jetpackToggle") &&
            !Mod::get()->getSavedValue<bool>("shown-no-jetpack"))
        {
            auto popup = geode::createQuickPopup(
                "No Jetpack",
                "Without the Jetpack enabled you won't be able to see the Jetpack at all, not even by clicking the ship icon",
                "OK",
                "Don't show agian",
                [](auto, bool btn2)
                {
                    if (btn2)
                        Mod::get()->setSavedValue<bool>("shown-no-jetpack", true);
                },
                false
            );

            if (popup != nullptr)
            {
                popup->m_scene = this;
                popup->show();
            }
        }
    }

    void fixGlow(CCNode* playerMenu)
    {
        if (playerMenu == nullptr || m_score == nullptr) return;

        auto playerIcon = playerMenu->getChildByID("player-icon");
        if (playerIcon == nullptr) return;

        auto iconNode = playerIcon->getChildByID("player-icon");
        if (iconNode == nullptr) return;

        auto simpleIcon = typeinfo_cast<SimplePlayer*>(iconNode);
        if (simpleIcon == nullptr) return;

        if (!simpleIcon->m_hasCustomGlowColor)
            m_score->m_color3 = m_score->m_color2;
    }

    void replacePlayerIconNodeWithButton(std::string nodeId, CCNode* playerMenu)
    {
        if (playerMenu == nullptr) return;

        auto originalNode = playerMenu->getChildByID(nodeId);
        if (originalNode == nullptr) return;

        auto iconPlayer = originalNode->getChildByType<SimplePlayer>(0);
        if (iconPlayer == nullptr) return;

        auto iconButton = CCMenuItemSpriteExtra::create(
            iconPlayer,
            this,
            menu_selector(MyProfilePage::onIconClick)
        );

        if (iconButton == nullptr) return;

        playerMenu->addChild(iconButton);
        swapChildIndices(originalNode, iconButton);
        playerMenu->removeChild(originalNode, false);

        // conflict animated profiles
        iconButton->removeAllChildren();
        iconButton->addChild(iconPlayer);

        iconButton->setContentSize(CCSize(42.6f, 42.6f));

        if (nodeId == "player-wave")
            iconButton->setContentSize(CCSize(36.6f, 42.6f));

        iconPlayer->setPosition(CCPoint(21.3f, 21.3f));

        iconButton->setID(nodeId);
    }

    void addJetpack(CCNode* playerMenu)
    {
        SimplePlayer* jetpackPlayer = SimplePlayer::create(0);
        if (jetpackPlayer == nullptr) return;

        jetpackPlayer->updatePlayerFrame(m_score->m_playerJetpack, IconType::Jetpack);
        jetpackPlayer->setID("player-jetpack");
        jetpackPlayer->setScale(0.95f);

        auto GM = GameManager::get();
        if (GM == nullptr) return;

        jetpackPlayer->setColor(GM->colorForIdx(m_score->m_color1));
        jetpackPlayer->setSecondColor(GM->colorForIdx(m_score->m_color2));

        if (m_score->m_glowEnabled)
            jetpackPlayer->setGlowOutline(GM->colorForIdx(m_score->m_color3));

        auto jetpackButton = CCMenuItemSpriteExtra::create(
            jetpackPlayer,
            this,
            menu_selector(MyProfilePage::onIconClick)
        );

        if (jetpackButton == nullptr) return;

        jetpackButton->setID("player-jetpack");
        jetpackButton->setAnchorPoint(CCPoint(0.5f, 0.5f));
        jetpackButton->setContentSize(CCSize(42.6f, 42.6f));

        if (auto jetpackIcon = jetpackButton->getChildByID("player-jetpack"))
            jetpackIcon->setPosition(CCPoint(17.3f, 21.3f));

        playerMenu->addChild(jetpackButton);
    }

    void addDeathEffect(CCNode* playerMenu)
    {
        if (m_score == nullptr) return;

        if (m_score->m_playerExplosion <= 0 ||
            m_score->m_playerExplosion > 20)
            return;

        SimplePlayer* deathEffectPlayer = SimplePlayer::create(0);
        if (deathEffectPlayer == nullptr) return;

        deathEffectPlayer->removeAllChildren();

        auto deathEffectIcon = GJItemIcon::createBrowserItem(
            UnlockType::Death,
            m_score->m_playerExplosion
        );

        if (deathEffectIcon == nullptr) return;

        auto deathEffectSprite = deathEffectIcon->getChildByType<CCSprite>(0);
        if (deathEffectSprite == nullptr) return;

        deathEffectSprite->setPosition(CCPoint(0, 0));
        deathEffectSprite->setScale(1.1);

        deathEffectPlayer->addChild(deathEffectSprite);
        deathEffectPlayer->setID("player-deathEffect");
        deathEffectPlayer->setScale(0.95f);

        auto deathEffectButton = CCMenuItemSpriteExtra::create(
            deathEffectPlayer,
            this,
            menu_selector(MyProfilePage::onIconClick)
        );

        if (deathEffectButton == nullptr) return;

        deathEffectButton->setID("player-deathEffect");
        deathEffectButton->setAnchorPoint(CCPoint(0.5f, 0.5f));
        deathEffectButton->setContentSize(CCSize(42.6f, 42.6f));

        if (auto deathEffectIconNode = deathEffectButton->getChildByID("player-deathEffect"))
            deathEffectIconNode->setPosition(CCPoint(18.3f, 21.3f));

        playerMenu->addChild(deathEffectButton);
    }

    void onIconClick(CCObject* sender)
    {
        if (sender == nullptr || m_score == nullptr) return;

        auto button = typeinfo_cast<CCMenuItemSpriteExtra*>(sender);
        if (button == nullptr) return;

        std::unordered_map<std::string, std::pair<int, UnlockType>> buttonToIconObject =
        {
            {"player-icon", {m_score->m_playerCube, UnlockType::Cube}},
            {"player-ship", {m_score->m_playerShip, UnlockType::Ship}},
            {"player-ball", {m_score->m_playerBall, UnlockType::Ball}},
            {"player-ufo", {m_score->m_playerUfo, UnlockType::Bird}},
            {"player-wave", {m_score->m_playerWave, UnlockType::Dart}},
            {"player-robot", {m_score->m_playerRobot, UnlockType::Robot}},
            {"player-spider", {m_score->m_playerSpider, UnlockType::Spider}},
            {"player-swing", {m_score->m_playerSwing, UnlockType::Swing}},
            {"player-jetpack", {m_score->m_playerJetpack, UnlockType::Jetpack}},
            {"player-deathEffect", {m_score->m_playerExplosion, UnlockType::Death}}
        };

        auto it = buttonToIconObject.find(button->getID());

        if (it == buttonToIconObject.end())
            return;

        auto icon = it->second;

        auto popup = ItemInfoPopup::create(icon.first, icon.second);

        if (popup != nullptr)
            popup->show();
    }
};
