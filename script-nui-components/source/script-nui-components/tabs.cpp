#include <script-nui-components/tabs.hpp>

#include <nui/frontend/elements.hpp>
#include <nui/frontend/attributes.hpp>
#include <nui/frontend/api/event.hpp>
#include <nui/frontend/api/drag_event.hpp>
#include <nui/frontend/api/mouse_event.hpp>

#include <fmt/format.h>
#include <fmt/ranges.h>

#include <algorithm>
#include <unordered_map>

using namespace Nui;
using namespace Nui::Elements;
using namespace Nui::Attributes;

namespace ScriptNuiComponents
{
    namespace
    {
        /**
         * @brief What a tab shows that can change while the tab stays.
         */
        struct TabState
        {
            std::shared_ptr<Observed<std::string>> title;
            std::shared_ptr<Observed<bool>> closable;
        };
    }

    struct Tabs::Implementation
    {
        ClassNames classNames{};
        Observed<std::vector<Tab>> tabs{};

        /**
         * @brief By tab id. A change touches its own tab alone: rendering the range anew would replace all tabs, and a
         * click whose button is down on one of them would be lost.
         */
        std::unordered_map<int, TabState> states{};

        Observed<int> selectedId{-1};
        int idCounter{0};

        OnSelect onSelect{};
        OnClose onClose{};
        OnReorder onReorder{};

        /**
         * @brief The id of the dragged tab.
         */
        std::optional<int> dragSource;

        // Visual slot index where the drop-marker is shown.
        // 0 = before first tab, N = after Nth tab (0-based). -1 = hidden.
        Observed<int> dropInsertIndex{-1};

        /**
         * @brief The current position of a tab. Tabs stay rendered while others come and go, so a position from the
         * time of rendering can be outdated.
         */
        std::optional<int> indexOf(int id) const
        {
            auto const& all = tabs.value();
            const auto found = std::ranges::find(all, id, &Tab::id);
            if (found == all.end())
                return std::nullopt;
            return static_cast<int>(found - all.begin());
        }
    };

    Tabs::Tabs()
        : Tabs{ClassNames{}}
    {}

    Tabs::Tabs(ClassNames classNames)
        : impl_{std::make_unique<Implementation>()}
    {
        impl_->classNames = std::move(classNames);
        onClose(
            [this](int id)
            {
                remove(id);
                return true;
            }
        );
    }

    Tabs::~Tabs() = default;
    Tabs::Tabs(Tabs&&) = default;
    Tabs& Tabs::operator=(Tabs&&) = default;

    void Tabs::select(int id)
    {
        impl_->selectedId = id;
    }

    int Tabs::makeId() const
    {
        return ++impl_->idCounter;
    }

    int Tabs::firstTabId() const
    {
        if (impl_->tabs.value().empty())
            return -1;
        return impl_->tabs.value().front().id;
    }

    int Tabs::add(std::string title, bool closable, std::optional<std::any> metadata)
    {
        const int newTabId = makeId();
        impl_->states[newTabId] = TabState{
            .title = std::make_shared<Observed<std::string>>(title),
            .closable = std::make_shared<Observed<bool>>(closable),
        };
        impl_->tabs.push_back(
            Tab{
                .id = newTabId,
                .title = std::move(title),
                .closable = closable,
                .metadata = std::move(metadata),
            }
        );
        Nui::WebApi::Console::log("Added tab with id: ", newTabId);
        impl_->tabs.eventContext().sync();
        return newTabId;
    }

    void Tabs::remove(int id)
    {
        const auto index = impl_->indexOf(id);
        if (!index)
            return;
        impl_->tabs.erase(impl_->tabs.begin() + *index);
        impl_->states.erase(id);
        // The slots behind the tab move up, a drag that goes on picks its slot anew.
        impl_->dropInsertIndex = -1;
        Nui::WebApi::Console::log("Removed tab with id", id);
    }

    void Tabs::onSelect(OnSelect cb)
    {
        impl_->onSelect = std::move(cb);
    }
    void Tabs::onClose(OnClose cb)
    {
        impl_->onClose = std::move(cb);
    }
    void Tabs::onReorder(OnReorder cb)
    {
        impl_->onReorder = std::move(cb);
    }
    Tabs::Tab* Tabs::getById(int id)
    {
        auto& v = impl_->tabs.value();
        auto it = std::find_if(
            v.begin(),
            v.end(),
            [&](auto const& t)
            {
                return t.id == id;
            }
        );
        if (it != v.end())
            return &(*it);
        return nullptr;
    }
    Tabs::Tab* Tabs::getSelected()
    {
        return getById(impl_->selectedId.value());
    }
    int Tabs::selectedId() const
    {
        return impl_->selectedId.value();
    }

    // Helper: move the tab with this id. `insertAt` is the slot index in the
    // *original* array (before any removal). Called from multiple drop sites.
    void Tabs::doReorder(int id, int insertAt)
    {
        const auto source = impl_->indexOf(id);
        if (!source)
            return;
        const int from = *source;
        auto& v = impl_->tabs.value();
        // After erasing `from`, all indices above it shift down by 1.
        int adjustedTo = (insertAt > from) ? insertAt - 1 : insertAt;
        if (from == adjustedTo)
            return;
        auto tab = v[from];
        v.erase(v.begin() + from);
        v.insert(v.begin() + adjustedTo, tab);
        impl_->tabs.modify();
        if (impl_->onReorder)
            impl_->onReorder(from, adjustedTo);
    }

    void Tabs::modifyTabById(int id, std::function<void(Tab*)> modifyFn)
    {
        auto* tab = getById(id);
        modifyFn(tab);
        if (!tab)
            return;
        auto const& state = impl_->states.at(id);
        *state.title = tab->title;
        *state.closable = tab->closable;
    }

    Nui::ElementRenderer
    Tabs::operator()(std::vector<Nui::Attribute> extraAttributes, std::vector<std::string> const& extraClasses)
    {
        using Nui::Elements::div;
        using Nui::Elements::button;
        using Nui::Elements::span;

        // Render a zero-width marker that expands to a green hairline when active.
        // It stands for the slot before the tab with this id.
        auto makeMarker = [this](int tabId) -> Nui::ElementRenderer
        {
            return div{
                class_ = observe(impl_->dropInsertIndex)
                    .generate(
                        [this, tabId](int at) -> std::string
                        {
                            return impl_->indexOf(tabId) == at
                                ? "script-nui-tab-drop-marker script-nui-tab-drop-marker--active"
                                : "script-nui-tab-drop-marker";
                        }
                    )
            }();
        };

        auto const& classNames = impl_->classNames;
        extraAttributes.push_back(class_ = fmt::format("{} {}", classNames.bar, fmt::join(extraClasses, " ")));

        extraAttributes.push_back(
            "dragleave"_event =
                [this](WebApi::DragEvent e)
            {
                auto related = e.val()["relatedTarget"];
                if (related.isNull() || related.isUndefined())
                {
                    impl_->dropInsertIndex = -1;
                    Nui::globalEventContext.executeActiveEventsImmediately();
                }
            }
        );

        extraAttributes.push_back(
            "dragover"_event =
                [](WebApi::DragEvent e)
            {
                e.preventDefault();
            }
        );

        // Bar-level drop fallback (cursor in padding/gap area).
        extraAttributes.push_back(
            "drop"_event =
                [this](WebApi::DragEvent)
            {
                if (!impl_->dragSource)
                    return;

                int insertAt = impl_->dropInsertIndex.value();
                if (insertAt >= 0)
                    doReorder(*impl_->dragSource, insertAt);
                else
                {
                    // Last position:
                    doReorder(*impl_->dragSource, static_cast<int>(impl_->tabs.value().size()));
                }

                impl_->dropInsertIndex = -1;
                impl_->dragSource.reset();
            }
        );

        return div{std::move(extraAttributes)}(
            // Each range item is a display:contents wrapper so both the
            // leading marker and the tab div are direct flex children of the bar.
            Nui::range(impl_->tabs)
                .after(
                    // Sentinel marker for the slot AFTER the last tab.
                    // Its slotIndex will be set dynamically by the last tab's dragover.
                    // We use a large sentinel value; the dragover handler clamps correctly.
                    // Actually we use observe so it reacts: we pass the tab count as slot.
                    // Simpler: just render one more marker whose slotIndex we observe.
                    div{class_ = observe(impl_->dropInsertIndex)
                            .generate(
                                [this](int at) -> std::string
                                {
                                    int lastSlot = static_cast<int>(impl_->tabs.value().size());
                                    return at == lastSlot
                                        ? "script-nui-tab-drop-marker script-nui-tab-drop-marker--active"
                                        : "script-nui-tab-drop-marker";
                                }
                            )}()
                ),
            [this, makeMarker](long long, Tab const& tab) -> ElementRenderer
            {
                auto const& classNames = impl_->classNames;
                auto const& state = impl_->states.at(tab.id);
                return div{
                    class_ = classNames.item,
                }(
                    // ── marker BEFORE this tab ────────────────────────────
                    makeMarker(tab.id),

                    // ── the tab ───────────────────────────────────────────
                    div{
                        class_ = observe(impl_->selectedId).generate(
                            [tabId = tab.id, tabClass = classNames.tab, selectedTabClass = classNames.selectedTab](int sel)
                            {
                                return sel == tabId
                                    ? fmt::format("{} {}", tabClass, selectedTabClass)
                                    : tabClass;
                            }
                        ),
                        draggable = "true",

                        onClick = [this, tabId = tab.id](Nui::WebApi::MouseEvent event)
                        {
                            event.stopPropagation();
                            if (tabId == impl_->selectedId.value())
                                return;
                            if (impl_->onSelect)
                            {
                                if (impl_->onSelect(tabId))
                                    impl_->selectedId = tabId;
                            }
                            else
                                impl_->selectedId = tabId;
                        },

                        "dragstart"_event = [this, tabId = tab.id](WebApi::DragEvent e)
                        {
                            impl_->dragSource = tabId;
                            e.val()["dataTransfer"].call<void>(
                                "setData", Nui::val("text/plain"), Nui::val(""));
                        },

                        "dragend"_event = [this](WebApi::DragEvent)
                        {
                            impl_->dropInsertIndex = -1;
                            impl_->dragSource.reset();
                            Nui::globalEventContext.executeActiveEventsImmediately();
                        },

                        // Read cursor position within this tab to decide which
                        // neighbouring slot boundary is closer.
                        "dragover"_event = [this, tabId = tab.id](WebApi::DragEvent e)
                        {
                            e.preventDefault();
                            const auto index = impl_->indexOf(tabId);
                            if (!index)
                                return;
                            auto rect   = e.val()["currentTarget"]
                                            .call<Nui::val>("getBoundingClientRect");
                            double left  = rect["left"].as<double>();
                            double width = rect["width"].as<double>();
                            double cx    = e.val()["clientX"].as<double>();

                            int newInsert = (cx - left < width / 2.0)
                                ? *index
                                : *index + 1;

                            if (impl_->dropInsertIndex.value() != newInsert)
                            {
                                impl_->dropInsertIndex = newInsert;
                                Nui::globalEventContext.executeActiveEventsImmediately();
                            }
                        },

                        "drop"_event = [this](WebApi::DragEvent)
                        {
                            if (!impl_->dragSource)
                                return;
                            int insertAt = impl_->dropInsertIndex.value();
                            if (insertAt >= 0)
                                doReorder(*impl_->dragSource, insertAt);
                            impl_->dropInsertIndex = -1;
                            impl_->dragSource.reset();
                        }
                    }(
                        span{class_ = classNames.label}(
                            observe(state.title),
                            [](std::string const& current)
                            {
                                return current;
                            }
                        ),
                        button{
                            class_ = classNames.closeButton,
                            style = observe(state.closable).generate(
                                [](bool closable) -> std::string
                                {
                                    return closable ? "" : "display: none";
                                }
                            ),
                            onClick = [this, tabId = tab.id](Nui::WebApi::MouseEvent e)
                            {
                                e.stopPropagation();
                                if (impl_->onClose && impl_->onClose(tabId))
                                    remove(tabId);
                            }
                        }("x")
                    )
                );
            }
        );
    }
}
