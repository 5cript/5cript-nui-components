#include <frontend/main_page.hpp>

#include <script-nui-components/select.hpp>
#include <script-nui-components/slider.hpp>
#include <script-nui-components/slider_scale.hpp>
#include <script-nui-components/split_button.hpp>
#include <script-nui-components/switch.hpp>

#include <nui/frontend/api/console.hpp>
#include <nui/frontend/elements.hpp>
#include <nui/frontend/attributes.hpp>

#include <ui5-sap-icons/icons/performance.hpp>

#include <fmt/format.h>

#include <string>
#include <vector>

using namespace ScriptNuiComponents;

namespace
{
    /** @brief Positions 0..100 are 10 KB/s to 2 GB/s, the one position past them is "no limit". */
    constexpr LogarithmicSliderScale rateScale{.minimum = 10.0, .maximum = 2.0 * 1024.0 * 1024.0, .steps = 100};
    constexpr int noLimitPosition = rateScale.steps + 1;

    std::string rateText(int position)
    {
        if (position > rateScale.steps)
            return "No limit";
        const double kilobytes = rateScale.valueAt(position);
        if (kilobytes >= 1024.0 * 1024.0)
            return fmt::format("{:.3g} GB/s", kilobytes / (1024.0 * 1024.0));
        if (kilobytes >= 1024.0)
            return fmt::format("{:.3g} MB/s", kilobytes / 1024.0);
        return fmt::format("{:.3g} KB/s", kilobytes);
    }

    std::vector<SliderTick> rateTicks()
    {
        return {
            {.position = rateScale.positionOf(10.0), .label = "10K"},
            {.position = rateScale.positionOf(100.0), .label = "100K"},
            {.position = rateScale.positionOf(1024.0), .label = "1M"},
            {.position = rateScale.positionOf(10.0 * 1024.0), .label = "10M"},
            {.position = rateScale.positionOf(100.0 * 1024.0), .label = "100M"},
            {.position = rateScale.positionOf(1024.0 * 1024.0), .label = "1G"},
            {.position = noLimitPosition, .label = "\xE2\x88\x9E"},
        };
    }
} // namespace

Nui::ElementRenderer MainPage::splitButtonSection()
{
    using namespace Nui::Elements;
    using namespace Nui::Attributes;
    using Nui::Elements::div;

    // clang-format off
    return div{style = "display: flex; gap: 8px; align-items: center; flex-wrap: wrap;"}(
        splitButton({
            .text = "Two actions",
            .onClick = [](auto const&) { Nui::WebApi::Console::log("Split button: main part"); },
            .onDropdownClick = [](auto const&) { Nui::WebApi::Console::log("Split button: arrow part"); },
            .dropdownTitle = "More options",
        }),
        splitButton({
            .text = "Click to tint",
            .icon = Ui5Icons::performance(),
            .onClick = [this](auto const&) { splitButtonActive_ = !splitButtonActive_.value(); },
            .onDropdownClick = [](auto const&) { Nui::WebApi::Console::log("Split button: arrow part"); },
            .active = splitButtonActive_,
        }),
        splitButton({
            .text = "Arrow comes and goes",
            .onClick = [this](auto const&) { splitButtonDropdown_ = !splitButtonDropdown_.value(); },
            .dropdown = splitButtonDropdown_,
        }),
        splitButton({
            .text = "Danger",
            .onClick = [](auto const&) {},
            .onDropdownClick = [](auto const&) {},
            .styleVariant = StyleVariant::Danger,
        })
    );
    // clang-format on
}

Nui::ElementRenderer MainPage::sliderSection()
{
    using namespace Nui::Elements;
    using namespace Nui::Attributes;
    using namespace Nui::Attributes::Literals;
    using Nui::Elements::div;
    using Nui::Elements::span;

    // clang-format off
    return div{style = "display: flex; flex-direction: column; gap: 14px; max-width: 420px;"}(
        div{style = "display: flex; align-items: center; gap: 10px;"}(
            span{style = "min-width: 90px; opacity: 0.7;"}("Bare"),
            slider({.value = plainSlider_, .min = 0, .max = 10})
        ),
        div{style = "display: flex; align-items: flex-start; gap: 10px;"}(
            span{style = "min-width: 90px; opacity: 0.7;"}("Ticks"),
            slider({
                .value = plainSlider_,
                .min = 0,
                .max = 10,
                .ticks = {{0, "0"}, {5, "5"}, {10, "10"}},
            })
        ),
        div{style = "display: flex; align-items: flex-start; gap: 10px;"}(
            span{style = "min-width: 90px; opacity: 0.7;"}(
                observe(rateSlider_).generate([this]() { return rateText(rateSlider_.value()); })
            ),
            slider({
                .value = rateSlider_,
                .min = 0,
                .max = noLimitPosition,
                .attributes = {
                    "aria-label"_attr = "Rate",
                    "aria-valuetext"_attr = observe(rateSlider_).generate([this]() {
                        return rateText(rateSlider_.value());
                    }),
                },
                .ticks = rateTicks(),
            })
        )
    );
    // clang-format on
}

Nui::ElementRenderer MainPage::popoverSection()
{
    using namespace Nui::Elements;
    using namespace Nui::Attributes;
    using Nui::Elements::div;

    // clang-format off
    return div{}(
        splitButton({
            .text = observe(rateSlider_).generate([this]() { return rateText(rateSlider_.value()); }),
            .icon = Ui5Icons::performance(),
            .attributes = {popover_.anchor()},
            .mainAttributes = {popover_.target()},
            .dropdownAttributes = {popover_.target()},
            .dropdownTitle = "Change the rate",
            .active = isChecked_,
        }),
        popover_()
    );
    // clang-format on
}

Nui::ElementRenderer MainPage::popoverBody()
{
    using namespace Nui::Elements;
    using namespace Nui::Attributes;
    using Nui::Elements::div;
    using Nui::Elements::span;

    // clang-format off
    return div{style = "display: flex; flex-direction: column; gap: 10px; width: 340px;"}(
        div{style = "display: flex; align-items: center; justify-content: space-between;"}(
            span{style = "font-weight: 600;"}("Rate"),
            ScriptNuiComponents::switch_({.isChecked = isChecked_})
        ),
        div{style = "display: flex; align-items: center; gap: 8px;"}(
            span{style = "flex: 1;"}(
                observe(rateSlider_).generate([this]() { return rateText(rateSlider_.value()); })
            ),
            ScriptNuiComponents::select(
                SelectOptions<decltype(selectValue_), decltype(selectOptions_)>{
                    .activeOption = selectValue_,
                    .options = selectOptions_,
                    .attributes = {style = "min-width: 120px"},
                }
            )
        ),
        slider({
            .value = rateSlider_,
            .min = 0,
            .max = noLimitPosition,
            .ticks = rateTicks(),
        })
    );
    // clang-format on
}
