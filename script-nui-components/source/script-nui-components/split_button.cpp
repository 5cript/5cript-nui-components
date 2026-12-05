#include <script-nui-components/split_button.hpp>

#include <ui5-sap-icons/icons/slim-arrow-down.hpp>

#include <nui/frontend/utility/merge_attributes.hpp>

#include <nui/frontend/elements/button.hpp>
#include <nui/frontend/elements/div.hpp>
#include <nui/frontend/elements/span.hpp>

#include <nui/frontend/attributes/class.hpp>
#include <nui/frontend/attributes/on_click.hpp>
#include <nui/frontend/attributes/title.hpp>
#include <nui/frontend/attributes/type.hpp>

namespace ScriptNuiComponents
{
    namespace
    {
        using ClickHandler = std::function<void(Nui::WebApi::MouseEvent const&)>;

        /**
         * @brief The attributes every part starts with: its classes, the variant, a button type and the click
         * handler if any.
         */
        std::vector<Nui::Attribute>
        partAttributes(std::string const& classNames, Nui::Attribute variant, ClickHandler handler)
        {
            using namespace Nui::Attributes;

            std::vector<Nui::Attribute> attributes;
            attributes.reserve(4);
            attributes.push_back(class_ = classNames);
            attributes.push_back(std::move(variant));
            attributes.push_back(type = std::string{"button"});
            if (handler)
            {
                attributes.push_back(onClick = [handler = std::move(handler)](Nui::WebApi::MouseEvent event) {
                    handler(event);
                });
            }
            return attributes;
        }
    }

    Nui::ElementRenderer splitButton(SplitButtonOptions options)
    {
        using namespace Nui::Elements;
        using namespace Nui::Attributes;
        using namespace Nui::Attributes::Literals;
        using Nui::Elements::div;
        using Nui::Elements::span;

        const auto [dropdownAttribute] = options.dropdown.reify();
        const auto [activeAttribute] = options.active.reify();
        const auto [variantAttribute] = options.styleVariant.reify();
        auto [text] = options.text.reify();

        auto dropdownAttributes = partAttributes(
            "script-nui-button script-nui-split-button-dropdown",
            variantAttribute,
            std::move(options.onDropdownClick)
        );
        if (!options.dropdownTitle.empty())
        {
            dropdownAttributes.push_back(Nui::Attributes::title = options.dropdownTitle);
            dropdownAttributes.push_back("aria-label"_attr = options.dropdownTitle);
        }

        auto label = span{class_ = "script-nui-split-button-label"}(std::move(text));
        auto mainButton = Nui::Elements::button{Nui::mergeAttributes(
            partAttributes("script-nui-button script-nui-split-button-main", variantAttribute, std::move(options.onClick)),
            std::move(options.mainAttributes)
        )};

        // clang-format off
        return div{Nui::mergeAttributes(
            {
                class_ = "script-nui-split-button",
                dropdownAttribute,
                activeAttribute,
            },
            std::move(options.attributes)
        )}(
            options.icon ? std::move(mainButton)(*options.icon, std::move(label)) : std::move(mainButton)(std::move(label)),
            Nui::Elements::button{Nui::mergeAttributes(
                std::move(dropdownAttributes),
                std::move(options.dropdownAttributes)
            )}(
                Ui5Icons::slim_arrow_down()
            )
        );
        // clang-format on
    }
}
