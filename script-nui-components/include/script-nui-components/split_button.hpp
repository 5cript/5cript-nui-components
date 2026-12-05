#pragma once

#include <script-nui-components/button.hpp>
#include <script-nui-components/state_transformers/text_node.hpp>
#include <script-nui-components/state_transformers/style_variant.hpp>
#include <script-nui-components/style_variant.hpp>

#include <nui/frontend/api/mouse_event.hpp>
#include <nui/frontend/state_transformer.hpp>
#include <nui/frontend/element_renderer.hpp>
#include <nui/frontend/attributes/impl/attribute_factory.hpp>
#include <nui/event_system/observed_value.hpp>

#include <functional>
#include <optional>
#include <string>
#include <vector>

#if defined(NUI_INLINE) && !defined(SCRIPT_NUI_COMPONENTS_NO_INLINE)
// clang-format off
// @inline(css, script-nui-components-split-button)
#    include "../../../styles/split_button.css"
// @endinline
// clang-format on
#endif

namespace ScriptNuiComponents
{
    namespace SplitButtonDetail
    {
        /**
         * @brief Binds a bool to the `data-active` attribute of the root, present while true.
         */
        struct ActiveReify
        {
            using type = Nui::Attribute;

            static type reify(Nui::StateTransformerBase const&, auto& statefulObject)
            {
                using namespace Nui::Attributes::Literals;
                return "data-active"_attr = statefulObject;
            }
        };

        /**
         * @brief Binds a bool to the `data-dropdown` attribute of the root, present while true.
         */
        struct DropdownReify
        {
            using type = Nui::Attribute;

            static type reify(Nui::StateTransformerBase const&, auto& statefulObject)
            {
                using namespace Nui::Attributes::Literals;
                return "data-dropdown"_attr = statefulObject;
            }
        };
    }

    /**
     * @brief Options of the split button: a main button and an arrow button in one bordered group.
     *
     * Both parts are buttons of the library (`.script-nui-button`), so each takes its own click handler and
     * attributes. Give both the same handler (or the same `popovertarget`) when the arrow shall do what the
     * main part does.
     */
    struct SplitButtonOptions
    {
        /** @brief Label of the main part (plain or observed). It sits in `.script-nui-split-button-label`. */
        Nui::StateTransformer<StateTransformers::TextNode> text = "";

        /** @brief Icon before the label. */
        std::optional<Nui::ElementRenderer> icon = std::nullopt;

        /** @brief Extra attributes of the root element. */
        std::vector<Nui::Attribute> attributes = {};

        /** @brief Extra attributes of the main button. */
        std::vector<Nui::Attribute> mainAttributes = {};

        /** @brief Extra attributes of the arrow button, its `id` anchors a menu. */
        std::vector<Nui::Attribute> dropdownAttributes = {};

        /** @brief Click on the main part. */
        std::function<void(Nui::WebApi::MouseEvent const&)> onClick = {};

        /** @brief Click on the arrow part. */
        std::function<void(Nui::WebApi::MouseEvent const&)> onDropdownClick = {};

        /** @brief Title and accessible name of the arrow part. */
        std::string dropdownTitle = {};

        /** @brief Whether the arrow part shows (plain or observed). Without it the main part is a lone button. */
        Nui::StateTransformer<SplitButtonDetail::DropdownReify> dropdown = true;

        /** @brief Tints the button while true (plain or observed), for a mode that is switched on. */
        Nui::StateTransformer<SplitButtonDetail::ActiveReify> active = false;

        /** @brief Colours of both parts. */
        Nui::StateTransformer<StateTransformers::StyleVariantTransformer> styleVariant = StyleVariant::Regular;
    };

    /**
     * @brief Render a split button.
     *
     * The root is a `div.script-nui-split-button` holding `button.script-nui-button.script-nui-split-button-main`
     * and `button.script-nui-button.script-nui-split-button-dropdown`, each with the `data-variant`.
     */
    Nui::ElementRenderer splitButton(SplitButtonOptions options);
}
