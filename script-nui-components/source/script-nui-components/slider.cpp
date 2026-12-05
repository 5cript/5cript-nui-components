#include <script-nui-components/slider.hpp>

#include <nui/frontend/elements/div.hpp>
#include <nui/frontend/elements/input.hpp>
#include <nui/frontend/elements/span.hpp>
#include <nui/event_system/range.hpp>

#include <nui/frontend/attributes/class.hpp>
#include <nui/frontend/attributes/type.hpp>
#include <nui/frontend/attributes/min.hpp>
#include <nui/frontend/attributes/max.hpp>
#include <nui/frontend/attributes/step.hpp>
#include <nui/frontend/attributes/on_input.hpp>
#include <nui/frontend/attributes/on_change.hpp>

#include <fmt/format.h>

#include <charconv>
#include <string>

namespace ScriptNuiComponents
{
    namespace
    {
        /**
         * @brief Read the current value of a range input from a DOM event. The DOM
         * exposes `value` as a string; parse it into an int with std::from_chars.
         */
        int readRangeValue(Nui::WebApi::Event const& event, int fallback) noexcept
        {
            const auto target = event.val()["target"];
            if (target.isUndefined() || target.isNull())
                return fallback;
            const auto raw = target["value"].as<std::string>();
            int parsed = fallback;
            std::from_chars(raw.data(), raw.data() + raw.size(), parsed);
            return parsed;
        }

        /**
         * @brief Moves the track fill of a slider with ticks to the value its input shows. The bound state
         * does not always follow the input: a plain value renders once, a caller may leave an observed one.
         */
        void showValueOnTrack(Nui::WebApi::Event const& event, int value)
        {
            const auto target = event.val()["target"];
            if (target.isUndefined() || target.isNull())
                return;
            const auto track = target["parentElement"];
            if (track.isUndefined() || track.isNull())
                return;
            track["style"].call<void>("setProperty", std::string{"--slider-value"}, std::to_string(value));
        }

        /**
         * @brief The marks of a slider, each carrying its position for the stylesheet to place it.
         */
        Nui::ElementRenderer tickMarks(std::vector<SliderTick> ticks)
        {
            using namespace Nui::Attributes;
            using namespace Nui::Attributes::Literals;
            using Nui::Elements::div;
            using Nui::Elements::span;

            // clang-format off
            return div{
                class_ = "script-nui-slider-ticks",
                "aria-hidden"_attr = "true",
            }(
                Nui::range(std::move(ticks)),
                [](long long, SliderTick const& tick) -> Nui::ElementRenderer {
                    return span{
                        style = fmt::format("--slider-tick: {};", tick.position),
                    }(tick.label);
                }
            );
            // clang-format on
        }
    }

    namespace SliderDetail
    {
        std::string TrackValueReify::trackValueStyle(int value)
        {
            return fmt::format("--slider-value: {};", value);
        }

        Nui::Attribute TrackValueReify::reify(Nui::StateTransformerBase const&, int value)
        {
            return Nui::Attributes::style = trackValueStyle(value);
        }
    }

    Nui::ElementRenderer slider(SliderOptions options)
    {
        using namespace Nui::Elements;
        using namespace Nui::Attributes;
        using Nui::Elements::div;

        const auto [valueAttribute, trackValueAttribute] = options.value.reify();
        const bool dontUpdateValue = options.dontUpdateValue;
        const bool hasTicks = !options.ticks.empty();
        auto boundValue = options.value;
        auto onInputCallback = std::move(options.onInput);
        auto onChangeCallback = std::move(options.onChange);

        auto rangeInput = Nui::Elements::input{Nui::mergeAttributes(
            {
                class_ = "script-nui-slider",
                type = std::string{"range"},
                min = std::to_string(options.min),
                max = std::to_string(options.max),
                step = std::to_string(options.step),
                valueAttribute,
                onInput =
                    [boundValue,
                     dontUpdateValue,
                     hasTicks,
                     onInputCallback = std::move(onInputCallback)](Nui::WebApi::Event event) mutable
                {
                    const int current = readRangeValue(event, boundValue.template value<int>());
                    if (hasTicks)
                        showValueOnTrack(event, current);
                    if (!dontUpdateValue)
                        boundValue.assign(current, Nui::ChangePolicy::Tracked);
                    if (onInputCallback)
                        onInputCallback(current);
                },
                onChange =
                    [boundValue,
                     onChangeCallback = std::move(onChangeCallback)](Nui::WebApi::Event event) mutable
                {
                    if (!onChangeCallback)
                        return;
                    const int current = readRangeValue(event, boundValue.template value<int>());
                    onChangeCallback(current);
                },
            },
            std::move(options.attributes)
        )}();

        if (!hasTicks)
            return rangeInput;

        // clang-format off
        return div{
            class_ = "script-nui-slider-scale",
            style = fmt::format("--slider-min: {}; --slider-max: {};", options.min, options.max),
        }(
            div{
                class_ = "script-nui-slider-track",
                trackValueAttribute,
            }(
                std::move(rangeInput)
            ),
            tickMarks(std::move(options.ticks))
        );
        // clang-format on
    }
}
