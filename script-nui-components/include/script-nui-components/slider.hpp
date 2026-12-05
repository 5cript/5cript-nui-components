#pragma once

#include <nui/frontend/utility/merge_attributes.hpp>
#include <nui/frontend/api/mouse_event.hpp>
#include <nui/frontend/api/event.hpp>
#include <nui/frontend/element_renderer.hpp>
#include <nui/event_system/observed_value.hpp>
#include <nui/frontend/state_transformer.hpp>
#include <nui/frontend/attributes/impl/attribute_factory.hpp>
#include <nui/frontend/attributes/style.hpp>
#include <nui/event_system/observed_value_combinator.hpp>

#include <functional>
#include <optional>
#include <string>
#include <vector>

#if defined(NUI_INLINE) && !defined(SCRIPT_NUI_COMPONENTS_NO_INLINE)
// clang-format off
// @inline(css, script-nui-components-slider)
#    include "../../../styles/slider.css"
// @endinline
// clang-format on
#endif

namespace ScriptNuiComponents
{
    namespace SliderDetail
    {
        /**
         * @brief Binds the current numeric value to the underlying <input type="range">
         * through its `value` DOM property. Accepts plain values or Observed<int>.
         */
        struct ValueReify
        {
            using type = Nui::Attribute;

            static type reify(Nui::StateTransformerBase const&, auto& statefulObject)
            {
                using namespace Nui::Attributes::Literals;
                return "value"_prop = statefulObject;
            }
        };

        /**
         * @brief Hands the current value to the stylesheet as the number `--slider-value`, which the track
         * fill of a slider with ticks is computed from.
         */
        struct TrackValueReify
        {
            using type = Nui::Attribute;

            static type reify(Nui::StateTransformerBase const&, int value);

            static type reify(Nui::StateTransformerBase const&, auto& statefulObject)
            {
                return Nui::Attributes::style = observe(statefulObject).generate([](int value) {
                    return trackValueStyle(value);
                });
            }

            template <typename Generator, typename... ObservedValues>
            static type reify(
                Nui::StateTransformerBase const&,
                Nui::ObservedValueCombinatorWithGenerator<Generator, ObservedValues...>& statefulObject)
            {
                return Nui::Attributes::style = statefulObject.combinator().generate([statefulObject]() {
                    return trackValueStyle(statefulObject.value());
                });
            }

            static std::string trackValueStyle(int value);
        };
    }

    /**
     * @brief A labelled mark under the track of a slider.
     */
    struct SliderTick
    {
        /** @brief Slider value the mark sits at, between min and max. */
        int position = 0;

        /** @brief Text of the mark. */
        std::string label = {};
    };

    /**
     * @brief Caller-facing options for the slider component.
     *
     * The slider wraps a native <input type="range">, so the usual `min`/`max`/`step`
     * semantics apply. The current value is bound via a StateTransformer so either a
     * plain integer or an Observed<int> can be passed.
     */
    struct SliderOptions
    {
        /** @brief The slider's current value (plain or observed). */
        Nui::StateTransformer<SliderDetail::ValueReify, SliderDetail::TrackValueReify> value = 0;

        /** @brief Lower bound. */
        int min = 0;

        /** @brief Upper bound. */
        int max = 100;

        /** @brief Step size between discrete values. */
        int step = 1;

        /**
         * @brief Extra attributes merged onto the <input> element. A scale that is not linear names its
         * values here with `aria-valuetext`.
         */
        std::vector<Nui::Attribute> attributes = {};

        /**
         * @brief Marks under the track. With marks the slider is wrapped in `div.script-nui-slider-scale`
         * and its track is filled up to the thumb; without any it stays the bare <input>.
         */
        std::vector<SliderTick> ticks = {};

        /** @brief Fires on every input (drag). Receives the new integer value. */
        std::function<void(int)> onInput = {};

        /** @brief Fires when the user releases the slider. Receives the final value. */
        std::function<void(int)> onChange = {};

        /**
         * @brief When false (default) the component assigns the new value back to the
         * bound state on every input. Set to true if the caller wants to drive the
         * state externally (e.g. clamp, validate) via @p onInput.
         */
        bool dontUpdateValue = false;
    };

    /**
     * @brief Render a slider bound to the given options.
     *
     * The rendered element is a single native <input type="range"> carrying the
     * `script-nui-slider` CSS class, wrapped together with its marks when ticks are given.
     * Pair with a neighbouring element displaying the current value if needed.
     * The positions are linear; see slider_scale.hpp to map them onto a logarithmic range.
     */
    Nui::ElementRenderer slider(SliderOptions options);
}
