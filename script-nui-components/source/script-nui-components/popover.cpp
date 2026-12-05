#include <script-nui-components/popover.hpp>

#include <nui/frontend/attributes/class.hpp>
#include <nui/frontend/attributes/id.hpp>
#include <nui/frontend/attributes/style.hpp>
#include <nui/frontend/elements/div.hpp>
#include <nui/frontend/utility/merge_attributes.hpp>
#include <nui/frontend/val.hpp>

#include <fmt/format.h>

#include <optional>
#include <utility>

namespace ScriptNuiComponents
{
    struct Popover::Implementation
    {
        Options options;
        Nui::ElementRenderer body;
        std::string anchorName;

        /**
         * @brief The popover element, if it is in the document.
         */
        std::optional<Nui::val> element() const
        {
            auto found = Nui::val::global("document").call<Nui::val>("getElementById", options.id);
            if (found.isNull() || found.isUndefined())
                return std::nullopt;
            return found;
        }

        void onToggled(Nui::val const& event) const
        {
            if (options.onToggle)
                options.onToggle(event["newState"].as<std::string>() == "open");
        }
    };

    Popover::Popover(Options options, Nui::ElementRenderer body)
        : impl_{std::make_unique<Implementation>(Implementation{
              .options = std::move(options),
              .body = std::move(body),
              .anchorName = {},
          })}
    {
        impl_->anchorName = fmt::format("--script-nui-popover-{}", impl_->options.id);
    }

    Popover::~Popover() = default;
    Popover::Popover(Popover&&) = default;
    Popover& Popover::operator=(Popover&&) = default;

    std::string const& Popover::id() const
    {
        return impl_->options.id;
    }

    Nui::Attribute Popover::target() const
    {
        using namespace Nui::Attributes::Literals;
        return "popovertarget"_attr = impl_->options.id;
    }

    std::string const& Popover::anchorName() const
    {
        return impl_->anchorName;
    }

    Nui::Attribute Popover::anchor() const
    {
        return Nui::Attributes::style = fmt::format("anchor-name: {};", impl_->anchorName);
    }

    void Popover::open()
    {
        const auto element = impl_->element();
        if (element && !isOpen())
            element->call<void>("showPopover");
    }

    void Popover::close()
    {
        const auto element = impl_->element();
        if (element && isOpen())
            element->call<void>("hidePopover");
    }

    bool Popover::isOpen() const
    {
        const auto element = impl_->element();
        return element && element->call<bool>("matches", std::string{":popover-open"});
    }

    Nui::ElementRenderer Popover::operator()()
    {
        using Nui::Elements::div;
        using namespace Nui::Attributes;
        using namespace Nui::Attributes::Literals;

        // The implementation outlives moves of the Popover, the renderer may too.
        auto* impl = impl_.get();

        // clang-format off
        return div{Nui::mergeAttributes(
            {
                "popover"_attr = "auto",
                class_ = "script-nui-popover",
                Nui::Attributes::id = impl->options.id,
                style = fmt::format("position-anchor: {};", impl->anchorName),
                "toggle"_event = [impl](Nui::val event) {
                    impl->onToggled(event);
                },
            },
            std::vector<Nui::Attribute>{impl->options.attributes}
        )}(
            impl->body
        );
        // clang-format on
    }
}
