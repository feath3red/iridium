#pragma once

#include "Widgets.hpp"
#include "../core/Modules.hpp"

#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/cocos.hpp>

namespace iri::ui {

    class IridiumMenu;

    // Builds rows inside a settings sheet (generic sub-options and custom panels).
    class PanelBuilder {
    public:
        PanelBuilder(IridiumMenu* menu, ScrollView* scroll, float width);

        float width() const { return m_width; }

        void section(std::string const& title);
        void text(std::string const& text, bool subtle = true);
        void option(SubOption const& opt);
        void buttons(std::vector<std::pair<std::string, std::function<void()>>> const& buttons, int accentIndex = -1);
        geode::TextInput* input(
            std::string const& label, std::string const& placeholder, std::string const& value,
            std::function<void(std::string const&)> onChange
        );
        void listItem(
            std::string const& title, std::string const& subtitle, bool selected,
            std::function<void()> onSelect,
            std::vector<std::pair<Icon, std::function<void()>>> const& actions
        );
        void spacer(float height);

        // Rebuild the whole sheet on the next frame (after data changes).
        void requestRebuild();

        void finish();

    private:
        void add(cocos2d::CCNode* row, float height);

        IridiumMenu* m_menu;
        ScrollView* m_scroll;
        float m_width;
        std::vector<std::pair<cocos2d::CCNode*, float>> m_rows;
    };

    class IridiumMenu : public cocos2d::CCLayer {
    public:
        static IridiumMenu* get();
        static bool isOpen();
        static void open();
        static void close();
        static void toggle();

        // Hide the menu while a vanilla popup (color picker, alerts) is shown.
        static void suspendFor(cocos2d::CCNode* popup);

        bool init() override;
        void registerWithTouchDispatcher() override;
        bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
        void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
        void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
        void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
        void keyBackClicked() override;
        void update(float dt) override;
        void onExit() override;
        ~IridiumMenu() override;

        bool handleScroll(float dy);
        bool isTyping() const;

        void selectCategory(Category cat, bool animate);
        void rebuildGrid();
        void openSettings(ModuleDef* module);
        void closeSettings();
        void rebuildSettings();
        void requestSettingsRebuild() { m_settingsRebuildPending = true; }
        void refreshStatus();
        void rebuildAll();

        void showTooltip(cocos2d::CCNode* anchor, std::string const& text);
        void hideTooltip();

        void registerTextInput(geode::TextInput* input);

        bool isColumnsMode() const { return m_columnsMode; }
        void requestColumnsRebuild() { m_columnsRebuildPending = true; }
        // Brings a floating panel (column / toolbar / sheet) to the front.
        void raisePanel(cocos2d::CCNode* panel);

    private:
        void buildWindow();
        void buildHeader();
        void buildSidebar();
        void buildContent();
        void animateOpen();
        void animateClose();
        Interactive* findInteractive(cocos2d::CCNode* node, cocos2d::CCPoint world);
        ScrollView* findScrollAncestor(cocos2d::CCNode* node);
        bool pointOverTextInput(cocos2d::CCPoint world);
        void updateHover(float dt);
        std::vector<ModuleDef*> visibleModules();

        // PC "MegaHack" column layout.
        void buildColumns();
        void buildToolbar();
        void rebuildColumns();
        bool pointInsidePanels(cocos2d::CCPoint world);
        float windowScale() const;
        std::vector<ModuleDef*> columnModules(Category cat);

        bool m_columnsMode = false;
        bool m_columnsRebuildPending = false;
        int m_panelZ = 10;
        std::vector<cocos2d::CCNodeRGBA*> m_columns;
        cocos2d::CCNodeRGBA* m_toolbar = nullptr;

        cocos2d::CCLayerColor* m_scrim = nullptr;
        cocos2d::CCNodeRGBA* m_window = nullptr;
        GlassRect* m_bg = nullptr;
        cocos2d::CCSize m_size;
        float m_sidebarW = 96.f;
        float m_headerH = 36.f;

        // Sidebar.
        cocos2d::CCNodeRGBA* m_sidebar = nullptr;
        GlassRect* m_selPill = nullptr;
        GlassRect* m_selBar = nullptr;
        std::vector<Interactive*> m_navItems;
        std::vector<geode::Label*> m_navLabels;
        std::vector<VecNode*> m_navIcons;
        float m_navItemH = 26.f;

        // Header.
        geode::TextInput* m_search = nullptr;
        GlassRect* m_statusPill = nullptr;
        VecNode* m_statusDot = nullptr;
        geode::Label* m_statusLabel = nullptr;

        // Content.
        cocos2d::CCNodeRGBA* m_content = nullptr;
        geode::Label* m_contentTitle = nullptr;
        geode::Label* m_contentCount = nullptr;
        ScrollView* m_grid = nullptr;
        Category m_category = Category::Global;
        std::string m_query;

        // Settings sheet.
        cocos2d::CCNodeRGBA* m_sheet = nullptr;
        ScrollView* m_sheetScroll = nullptr;
        ModuleDef* m_sheetModule = nullptr;
        bool m_settingsRebuildPending = false;
        float m_sheetScrollRestore = -1.f;

        // Tooltip.
        cocos2d::CCNodeRGBA* m_tooltip = nullptr;
        cocos2d::CCNode* m_tooltipAnchor = nullptr;
        Interactive* m_hoverTarget = nullptr;
        float m_hoverTime = 0.f;

        // Touch routing.
        Interactive* m_touchTarget = nullptr;
        ScrollView* m_touchScroll = nullptr;
        cocos2d::CCPoint m_touchStart;
        bool m_touchMovedToScroll = false;
        bool m_closing = false;

        std::vector<geode::Ref<geode::TextInput>> m_textInputs;
        geode::Ref<cocos2d::CCNode> m_suspendedFor;
    };
}
