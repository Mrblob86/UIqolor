#include "UIqolor.hpp"

#include "UIqolorConfig.hpp"
#include "main.hpp" // from the QPM template: provides PaperLogger

#include <cmath>
#include <string>
#include <unordered_map>

#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"

#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML.hpp"

#include "HMUI/ImageView.hpp"
#include "HMUI/ViewController.hpp"
#include "TMPro/TMP_Text.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "UnityEngine/Color.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Resources.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/UI/Graphic.hpp"

namespace UIqolor {

namespace {

// Original colors are remembered per object so the tint never stacks and can be undone.
struct Entry {
    UnityEngine::Color orig;
    UnityEngine::Color applied;
};
std::unordered_map<void*, Entry> g_entries;

bool Near(float a, float b) {
    return std::fabs(a - b) < 0.002f;
}

bool Same(const UnityEngine::Color& a, const UnityEngine::Color& b) {
    return Near(a.r, b.r) && Near(a.g, b.g) && Near(a.b, b.b) && Near(a.a, b.a);
}

// Artwork, not UI chrome.
bool IsArtwork(const std::string& name) {
    return name.find("Cover") != std::string::npos || name.find("Avatar") != std::string::npos;
}

// Works out the color an object should have. Returns true if it must be changed.
// Recolors by keeping each element's brightness and swapping in the chosen hue.
bool Compute(void* key, const UnityEngine::Color& cur, bool tint, UnityEngine::Color& target) {
    UnityEngine::Color orig = cur;
    auto it = g_entries.find(key);
    if (it != g_entries.end() && Same(cur, it->second.applied)) {
        orig = it->second.orig; // still our color, so the stored original is the real one
    }
    // Otherwise the game (or object reuse) set a new color; that is the new original.

    target = orig;
    if (tint) {
        float tr, tg, tb;
        HsvToRgb(cfg().hue, cfg().saturation, cfg().brightness, tr, tg, tb);
        float v = std::max(orig.r, std::max(orig.g, orig.b));
        float s = cfg().strength;
        target.r = orig.r + (tr * v - orig.r) * s;
        target.g = orig.g + (tg * v - orig.g) * s;
        target.b = orig.b + (tb * v - orig.b) * s;
        // alpha untouched
    }

    if (Same(target, orig)) {
        g_entries.erase(key);
    } else {
        g_entries[key] = Entry{orig, target};
    }
    return !Same(cur, target);
}

void ApplyImage(HMUI::ImageView* img) {
    if (!img) return;
    bool tint = cfg().enabled && !IsArtwork(static_cast<std::string>(img->get_name()));
    UnityEngine::Color target;
    if (Compute(img, img->get_color(), tint, target)) {
        img->set_color(target);
    }
}

void ApplyText(TMPro::TMP_Text* text) {
    if (!text) return;
    bool tint = cfg().enabled && cfg().tintText;
    UnityEngine::Color target;
    if (Compute(text, text->get_color(), tint, target)) {
        text->set_color(target);
    }
}

void RefreshAll() {
    auto images = UnityEngine::Resources::FindObjectsOfTypeAll<HMUI::ImageView*>();
    if (images) {
        for (auto img : images) ApplyImage(img);
    }
    auto texts = UnityEngine::Resources::FindObjectsOfTypeAll<TMPro::TMP_Text*>();
    if (texts) {
        for (auto text : texts) ApplyText(text);
    }
}

// Every UI graphic (images and TextMeshPro text) goes through OnEnable when shown.
MAKE_HOOK_MATCH(Graphic_OnEnable, &UnityEngine::UI::Graphic::OnEnable, void, UnityEngine::UI::Graphic* self) {
    Graphic_OnEnable(self);
    if (!self) return;

    auto img = il2cpp_utils::try_cast<HMUI::ImageView>(self);
    if (img.has_value() && img.value()) {
        ApplyImage(img.value());
        return;
    }
    auto text = il2cpp_utils::try_cast<TMPro::TMP_Text>(self);
    if (text.has_value() && text.value()) {
        ApplyText(text.value());
    }
}

// TextMeshPro text has its own OnEnable, so the Graphic hook does not see it.
MAKE_HOOK_MATCH(Text_OnEnable, &TMPro::TextMeshProUGUI::OnEnable, void, TMPro::TextMeshProUGUI* self) {
    Text_OnEnable(self);
    ApplyText(self);
}

void DidActivate(HMUI::ViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    if (!firstActivation) return;

    auto container = BSML::Lite::CreateScrollableSettingsContainer(self->get_transform());
    auto parent = container->get_transform();

    BSML::Lite::CreateToggle(parent, "Enabled", cfg().enabled, [](bool value) {
        cfg().enabled = value;
        SaveConfig();
        RefreshAll();
    });

    BSML::Lite::CreateToggle(parent, "Tint Text", cfg().tintText, [](bool value) {
        cfg().tintText = value;
        SaveConfig();
        RefreshAll();
    });

    BSML::Lite::CreateSliderSetting(parent, "Hue", 5.0f, cfg().hue, 0.0f, 360.0f, [](float value) {
        cfg().hue = Clampf(value, 0.0f, 360.0f);
        SaveConfig();
        RefreshAll();
    });

    BSML::Lite::CreateSliderSetting(parent, "Saturation", 0.05f, cfg().saturation, 0.0f, 1.0f, [](float value) {
        cfg().saturation = Clampf(value, 0.0f, 1.0f);
        SaveConfig();
        RefreshAll();
    });

    BSML::Lite::CreateSliderSetting(parent, "Brightness", 0.05f, cfg().brightness, 0.0f, 1.0f, [](float value) {
        cfg().brightness = Clampf(value, 0.0f, 1.0f);
        SaveConfig();
        RefreshAll();
    });

    BSML::Lite::CreateSliderSetting(parent, "Strength", 0.05f, cfg().strength, 0.0f, 1.0f, [](float value) {
        cfg().strength = Clampf(value, 0.0f, 1.0f);
        SaveConfig();
        RefreshAll();
    });
}

} // namespace

void Init() {
    LoadConfig();
    BSML::Init();
    INSTALL_HOOK(PaperLogger, Graphic_OnEnable);
    INSTALL_HOOK(PaperLogger, Text_OnEnable);
    BSML::Register::RegisterSettingsMenu("UIqolor", DidActivate, false);
}

} // namespace UIqolor
