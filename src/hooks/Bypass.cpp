// Bypass category: unlockers, copy/verify hacks, text limits, music unlock.

#include "../core/Settings.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCTextInputNode.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelPage.hpp>

using namespace geode::prelude;
using namespace iri;

namespace {
    // Practice Music Sync shop item.
    constexpr int PRACTICE_MUSIC_ITEM = 17;

    bool isIconUnlockType(UnlockType type) {
        switch (type) {
            case UnlockType::Cube:
            case UnlockType::Col1:
            case UnlockType::Col2:
            case UnlockType::Ship:
            case UnlockType::Ball:
            case UnlockType::Bird:
            case UnlockType::Dart:
            case UnlockType::Robot:
            case UnlockType::Spider:
            case UnlockType::Streak:
            case UnlockType::Death:
            case UnlockType::Swing:
            case UnlockType::Jetpack:
            case UnlockType::ShipFire:
                return true;
            default:
                return false;
        }
    }

    std::string const& allPrintable() {
        static std::string const chars = [] {
            std::string s;
            for (char c = 32; c < 127; c++) s.push_back(c);
            return s;
        }();
        return chars;
    }
}

class $modify(IriGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (opt::iconUnlocker.get()) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (opt::iconUnlocker.get()) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(IriGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        if (opt::iconUnlocker.get() && isIconUnlockType(type)) return true;
        if ((opt::practiceMusic.get() || opt::musicUnlocker.get()) && type == UnlockType::GJItem && id == PRACTICE_MUSIC_ITEM) {
            return true;
        }
        return GameStatsManager::isItemUnlocked(type, id);
    }

    bool hasCompletedMainLevel(int levelID) {
        // The Tower doors (5001-5004) open when the previous floor is completed.
        if (opt::levelUnlocker.get() && levelID >= 5001 && levelID <= 5004) return true;
        return GameStatsManager::hasCompletedMainLevel(levelID);
    }
};

class $modify(IriLevelPage, LevelPage) {
    void updateDynamicPage(GJGameLevel* level) {
        if (opt::levelUnlocker.get() && level) level->m_requiredCoins = 0;
        LevelPage::updateDynamicPage(level);
    }

    void onPlay(CCObject* sender) {
        if (opt::levelUnlocker.get() && m_level) m_level->m_requiredCoins = 0;
        LevelPage::onPlay(sender);
    }
};

class $modify(IriLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (opt::copyHack.get() && level) {
            // Password 1 = free copy; also removes any copy password prompt.
            level->m_password = 1;
        }
        return LevelInfoLayer::init(level, challenge);
    }

    void tryCloneLevel(CCObject* sender) {
        if (opt::copyHack.get() && m_level) m_level->m_password = 1;
        LevelInfoLayer::tryCloneLevel(sender);
    }
};

class $modify(IriEditLevelLayer, EditLevelLayer) {
    void onShare(CCObject* sender) {
        if (opt::verifyHack.get() && m_level) {
            m_level->m_isVerified = true;
            m_level->m_isVerifiedRaw = true;
        }
        EditLevelLayer::onShare(sender);
    }
};

class $modify(IriTextInputNode, CCTextInputNode) {
    void unlock() {
        if (!opt::charLimitBypass.get()) return;
        m_maxLabelLength = 99999;
        m_allowedChars = allPrintable();
    }

    void onClickTrackNode(bool selected) {
        this->unlock();
        CCTextInputNode::onClickTrackNode(selected);
    }

    void updateLabel(std::string text) {
        this->unlock();
        CCTextInputNode::updateLabel(std::move(text));
    }
};
