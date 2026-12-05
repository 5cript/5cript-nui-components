#pragma once

#include <nui/frontend/element_renderer.hpp>
#include <nui/frontend/attributes/impl/attribute_factory.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

#if defined(NUI_INLINE) && !defined(SCRIPT_NUI_COMPONENTS_NO_INLINE)
// clang-format off
// @inline(css, script-nui-components-popover)
#    include "../../../styles/popover.css"
// @endinline
// clang-format on
#endif

namespace ScriptNuiComponents
{
    /**
     * @brief A floating panel with any content, placed next to an anchor element.
     *
     * It is a native `popover="auto"` element: a click outside or Escape closes it, and a select inside it
     * keeps it open. Buttons that shall toggle it carry the attribute returned by target(), the browser then
     * opens and closes it, so a click on such a button while it is open closes it instead of opening it again.
     *
     * The placement is CSS anchor positioning, no script: the element that carries anchor() (or the anchor
     * name in its own style) is the anchor. The popover goes below it with left edges aligned and flips to
     * the other side where it would leave the viewport.
     */
    class Popover
    {
      public:
        struct Options
        {
            /** @brief Id of the popover element. The anchor name is made from it, so keep it to letters, digits, - and _. */
            std::string id;

            /** @brief Extra attributes of the popover element. A `style` among them replaces the anchor reference. */
            std::vector<Nui::Attribute> attributes = {};

            /** @brief Called after it opened (true) or closed (false). */
            std::function<void(bool)> onToggle = {};
        };

        Popover(Options options, Nui::ElementRenderer body);

        ~Popover();
        Popover(Popover const&) = delete;
        Popover(Popover&&);
        Popover& operator=(Popover const&) = delete;
        Popover& operator=(Popover&&);

        /** @brief Id of the popover element. */
        std::string const& id() const;

        /** @brief The `popovertarget` attribute for a button that toggles this popover. */
        Nui::Attribute target() const;

        /** @brief The CSS anchor name the popover is placed by, for an anchor that has a `style` of its own. */
        std::string const& anchorName() const;

        /** @brief A `style` attribute that makes its element the anchor of this popover. */
        Nui::Attribute anchor() const;

        /** @brief Opens it. Does nothing while it is open or not rendered. */
        void open();

        /** @brief Closes it. Does nothing while it is closed or not rendered. */
        void close();

        /** @brief Whether it is open right now. */
        bool isOpen() const;

        Nui::ElementRenderer operator()();

      private:
        struct Implementation;
        std::unique_ptr<Implementation> impl_;
    };
}
