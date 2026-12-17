#pragma once

#include "imgui.h"
#include <algorithm>
#include <cfloat>

namespace FoodChain{

// La borne supérieure s’ajuste à value ; pas de saisie manuelle.
inline bool rateSlider(const char* label, double& value, double maximum, bool logarithmic = true){
    const double minimum = 0.0;
    const double upper = std::max(maximum, value);
    ImGuiSliderFlags flags = ImGuiSliderFlags_AlwaysClamp |
                             ImGuiSliderFlags_NoInput;
    if(logarithmic)
        flags |= ImGuiSliderFlags_Logarithmic;

    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool changed = ImGui::SliderScalar("##valeur", ImGuiDataType_Double, &value, &minimum, &upper, logarithmic ? "%.3f" : "%.4f", flags);
    ImGui::PopID();
    return changed;
}

} // namespace FoodChain
