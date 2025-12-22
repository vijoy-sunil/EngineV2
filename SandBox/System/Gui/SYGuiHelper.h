#pragma once
#include "../../../Backend/Common.h"
#include "../../../Backend/Scene/SNType.h"

namespace SandBox {
    struct LabelInfo {
        const char* label;
        const char* icon;
        ImVec4 color;
    };
    /* Note that, we are using ordererd map since this is how it will be displayed in gui */
    auto g_componentTypeToLabelInfoMap = std::map <Scene::ComponentType, LabelInfo> {
        { 0, {"Meta",              ICON_FA_THUMBTACK,         ImVec4()}},
        { 1, {"Mesh",              ICON_FA_CUBE,              ImVec4()}},
        { 2, {"Light",             ICON_FA_LIGHTBULB,         ImVec4()}},
        { 3, {"Camera",            ICON_FA_CAMERA,            ImVec4()}},
        { 4, {"Transform",         ICON_FA_ANCHOR,            ImVec4()}},
        { 5, {"TextureIdxOffsets", ICON_FA_RIGHT_LEFT,        ImVec4()}},
        { 6, {"Color",             ICON_FA_PAINT_ROLLER,      ImVec4()}},
        { 7, {"Modifiers",         ICON_FA_PERSON_RUNNING,    ImVec4()}},
        { 8, {"Render",            ICON_FA_FIRE_FLAME_CURVED, ImVec4()}},
        { 9, {"StdNoAlphaTag",     ICON_FA_TAGS,              ImVec4()}},
        {10, {"WireTag",           ICON_FA_TAGS,              ImVec4()}},
        {11, {"SkyBoxTag",         ICON_FA_TAGS,              ImVec4()}},
        {12, {"StdAlphaTag",       ICON_FA_TAGS,              ImVec4()}}
    };
    auto g_actionIdxToLabelInfoMap = std::map <uint32_t, LabelInfo> {
        { 0, {"Add",               ICON_FA_SQUARE_PLUS,       ImVec4 (0.0f, 1.0f, 0.0f, 1.0f)}},
        { 1, {"Remove",            ICON_FA_SQUARE_MINUS,      ImVec4 (1.0f, 0.0f, 0.0f, 1.0f)}},
        { 2, {"Duplicate",         ICON_FA_CLONE,             ImVec4 (1.0f, 0.6f, 0.0f, 1.0f)}}
    };

    void createHelpMarker (const char* text) {
        /* ------------------------ Style ------------------------ */
        ImVec4 iconColor = ImVec4 (1.0f, 1.0f, 0.0f, 1.0f);
        /* ------------------------------------------------------- */
        ImGui::PushStyleColor (ImGuiCol_Text, iconColor);
        ImGui::Text           (ICON_FA_TRIANGLE_EXCLAMATION);
        ImGui::PopStyleColor();
        ImGui::SetItemTooltip ("%s", text);
    }

    void createThumbnail (const ImTextureID textureId, const char* text = "") {
        /* ------------------------ Style ------------------------ */
        ImVec2 imageSize            = ImVec2 (200.0f, 200.0f);
        float textWidth             = ImGui::CalcTextSize (text).x;
        /* ------------------------------------------------------- */
        float availableContentWidth = ImGui::GetContentRegionAvail().x;
        /* Center align image and text */
        ImGui::SetCursorPosX     ((availableContentWidth - imageSize.x) * 0.5f);
        ImGui::Image             (textureId, imageSize);
        if (textWidth) {
            ImGui::SetCursorPosX ((availableContentWidth - textWidth)   * 0.5f);
            ImGui::Text          ("%s", text);
        }
    }

    bool createTextField (std::string& text, const char* label) {
        /* ------------------------ Style ------------------------ */
        float fieldWidth     = ImGui::GetContentRegionAvail().x * 0.65f;
        /* ------------------------------------------------------- */
        std::string textCopy = text;
        bool fieldUpdated    = false;

        ImGui::SetNextItemWidth (fieldWidth);
        ImGui::InputText        (label, &textCopy, ImGuiInputTextFlags_ElideLeft);
        /* Update text */
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            text         = textCopy;
            fieldUpdated = true;
        }
        return fieldUpdated;
    }

    bool createIntField (int& value, const char* label) {
        /* ------------------------ Style ------------------------ */
        float fieldWidth  = ImGui::GetContentRegionAvail().x * 0.65f;
        /* ------------------------------------------------------- */
        int valueCopy     = value;
        bool fieldUpdated = false;

        ImGui::SetNextItemWidth (fieldWidth);
        ImGui::InputInt         (label, &valueCopy, 0, 0, ImGuiInputTextFlags_None);
        /* Update value */
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            value        = valueCopy;
            fieldUpdated = true;
        }
        return fieldUpdated;
    }

    bool createFloatField (float& value,
                           const char* fieldLabel,
                           const char* buttonLabel = "") {
        /* ------------------------ Style ------------------------ */
        float fieldWidth    = ImGui::GetContentRegionAvail().x * 0.65f;
        float fieldHeight   = ImGui::GetTextLineHeight() + (2.0f * ImGui::GetStyle().FramePadding.y);
        ImVec2 buttonSize   = ImVec2 (fieldHeight, fieldHeight);
        /* ------------------------------------------------------- */
        float valueCopy     = value;
        bool fieldUpdated   = false;
        bool buttonDisabled = ImGui::CalcTextSize (buttonLabel).x == 0.0f;
        fieldWidth          = buttonDisabled ? fieldWidth: fieldWidth - buttonSize.x;

        ImGui::SetNextItemWidth (fieldWidth);
        ImGui::InputFloat       (fieldLabel, &valueCopy, 0.0f, 0.0f, "%0.4f", ImGuiInputTextFlags_None);
        /* Update value */
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            value        = valueCopy;
            fieldUpdated = true;
        }

        /* Reset value */
        if (!buttonDisabled) {
            ImGui::SameLine();
            if (ImGui::Button (buttonLabel, buttonSize)) {
                value        = 0.0f;
                fieldUpdated = true;
            }
        }
        return fieldUpdated;
    }

    bool createFloat3Fields (const int id, glm::vec3& value) {
        bool fieldXUpdated = false;
        bool fieldYUpdated = false;
        bool fieldZUpdated = false;

        ImGui::PushID (id);
        /* Note that, button label has to be 1 char long */
        fieldXUpdated = createFloatField (value.x, "##X", "X");
        fieldYUpdated = createFloatField (value.y, "##Y", "Y");
        fieldZUpdated = createFloatField (value.z, "##Z", "Z");
        ImGui::PopID();
        return fieldXUpdated || fieldYUpdated || fieldZUpdated;
    }

    bool createTabButton (const int id,
                          const LabelInfo labelInfo,
                          const bool buttonSelected) {
        /* ------------------------ Style ------------------------ */
        ImVec2 buttonSize          = ImVec2 (48.0f, 40.0f);
        ImVec4 inactiveButtonColor = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
        ImVec4 activeButtonColor   = ImGui::GetStyle().Colors[ImGuiCol_ChildBg];
        ImVec4 iconColor           = ImGui::GetStyle().Colors[ImGuiCol_Text];
        /* ------------------------------------------------------- */
        bool buttonClicked         = false;
        if (labelInfo.color.w     != 0.0f)
            iconColor              = labelInfo.color;

        ImGui::PushID                 (id);
        if (buttonSelected)
            ImGui::PushStyleColor     (ImGuiCol_Button,        activeButtonColor);
        else
            ImGui::PushStyleColor     (ImGuiCol_Button,        inactiveButtonColor);
        ImGui::PushStyleColor         (ImGuiCol_ButtonHovered, activeButtonColor);
        ImGui::PushStyleColor         (ImGuiCol_ButtonActive,  activeButtonColor);
        ImGui::PushStyleColor         (ImGuiCol_Text,          iconColor);

        buttonClicked = ImGui::Button (labelInfo.icon,         buttonSize);
        ImGui::PopStyleColor          (4);
        ImGui::PopID();
        ImGui::SetItemTooltip         ("%s",                   labelInfo.label);
        return buttonClicked;
    }

    bool createCombo (uint32_t& selectedLabelIdx,
                      const std::vector <const char*> labels,
                      const char* comboLabel) {
        /* ------------------------ Style ------------------------ */
        float fieldWidth    = ImGui::GetContentRegionAvail().x * 0.65f;
        ImVec2 labelSpacing = ImGui::GetStyle().FramePadding * 2.0f;
        /* ------------------------------------------------------- */
        bool fieldUpdated   = false;
        ImGui::SetNextItemWidth (fieldWidth);
        if (ImGui::BeginCombo   (comboLabel, labels[selectedLabelIdx], ImGuiComboFlags_None)) {
            ImGui::PushStyleVar (ImGuiStyleVar_ItemSpacing, labelSpacing);

            for (size_t i = 0; i < labels.size(); i++) {
                bool labelSelected   = selectedLabelIdx == i;
                /* Update idx */
                if (ImGui::Selectable (labels[i], labelSelected, ImGuiSelectableFlags_None)) {
                    selectedLabelIdx = static_cast <uint32_t> (i);
                    fieldUpdated     = true;
                }
                if (labelSelected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::PopStyleVar();
            ImGui::EndCombo();
        }
        return fieldUpdated;
    }

    void createTabView (const char* title,
                        const std::function <void (void)> leftChildBinding,
                        const std::function <void (void)> rightChildBinding) {
        /* ------------------------ Style ------------------------ */
        ImVec2 leftChildWindowSize  = ImVec2 (48.0f, 0.0f);
        ImVec2 rightChildWindowSize = ImVec2 ( 0.0f, 0.0f);
        ImVec2 childWindowSpacing   = ImVec2 ( 0.0f, ImGui::GetStyle().ItemSpacing.y);
        /* ------------------------------------------------------- */
        ImGui::PushStyleVar       (ImGuiStyleVar_ItemSpacing, childWindowSpacing);
        if (ImGui::Begin          (title, nullptr, ImGuiWindowFlags_None)) {
            if (ImGui::BeginChild ("##LeftChild",
                                   leftChildWindowSize,
                                   ImGuiChildFlags_None,
                                   ImGuiWindowFlags_NoBackground)) {

                if (ImGui::BeginTable ("##Table", 1, ImGuiTableFlags_None)) {
                    /* Tab buttons */
                    if (leftChildBinding != nullptr)
                        leftChildBinding();
                    ImGui::EndTable();
                }
            }
            ImGui::EndChild();
            ImGui::SameLine();
            if (ImGui::BeginChild ("##RightChild",
                                   rightChildWindowSize,
                                   ImGuiChildFlags_AlwaysUseWindowPadding,
                                   ImGuiWindowFlags_None)) {

                if (rightChildBinding != nullptr)
                    rightChildBinding();
            }
            ImGui::EndChild();
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }
}   // namespace SandBox