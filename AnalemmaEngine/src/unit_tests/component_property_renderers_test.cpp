#include "../editor/component_property_renderers.hpp"
#include "test_component.hpp"

#include <AnalemmaEngine/components/all_components.hpp>
#include <AnalemmaEngine/editor/property_nodes/string.hpp>
#include <catch2/catch_all.hpp>

namespace {
    void RenderTestComponent(TestComponent &component, int &id) {
        component.m_value = ++id;
    }
}

TEST_CASE("Component property renderers: built-in and custom types") {
    AE::Editor::ComponentPropertyRenderers renderers;
    AE::Components::Name name;
    AE::Components::Transform2D transform;
    AE::Components::AudioSource audio;
    TestComponent custom;

    REQUIRE(renderers.Find(name));
    REQUIRE(renderers.Find(transform));
    REQUIRE_FALSE(renderers.Find(audio));
    REQUIRE_FALSE(renderers.Find(custom));

    renderers.Register<TestComponent>(RenderTestComponent);
    const auto *renderer = renderers.Find(custom);
    REQUIRE(renderer);
    int id = 0;
    (*renderer)(custom, id);
    REQUIRE(custom.m_value == 1);
}

TEST_CASE("String property accepts edits to an empty value", "[editor]") {
    ImGuiContext *context = ImGui::CreateContext();
    struct ContextGuard {
        ImGuiContext *context;
        ~ContextGuard() { ImGui::DestroyContext(context); }
    } guard{context};

    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(800, 600);
    io.DeltaTime = 1.0f / 60.0f;
    unsigned char *pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

    bool multiline = false;
    SECTION("single line") {}
    SECTION("multiline") { multiline = true; }

    std::string value;
    ImVec2 input_position;
    auto render_frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(600, 400));
        ImGui::Begin("String test", nullptr, ImGuiWindowFlags_NoTitleBar);
        int id = 0;
        bool changed = AE::Editor::PropertyNodes::String::RenderProperty(id, "Value", value, false, multiline);
        ImVec2 min = ImGui::GetItemRectMin();
        ImVec2 max = ImGui::GetItemRectMax();
        input_position = ImVec2((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
        ImGui::End();
        ImGui::Render();
        return changed;
    };

    render_frame();
    io.AddMousePosEvent(input_position.x, input_position.y);
    io.AddMouseButtonEvent(0, true);
    render_frame();
    io.AddMouseButtonEvent(0, false);
    render_frame();

    const std::string text(100, 'x');
    io.AddInputCharactersUTF8(text.c_str());
    REQUIRE(render_frame());
    REQUIRE(value == text);

    io.AddKeyEvent(ImGuiKey_Backspace, true);
    REQUIRE(render_frame());
    REQUIRE(value == text.substr(0, text.size() - 1));
}
