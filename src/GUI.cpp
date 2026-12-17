#include "imgui.h"
#include "implot.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_glfw.h"

#include "GUI.h"
#include "Window.h"


GUI::GUI(Window* window){
	init(window);
}

GUI::~GUI(){
    ImPlot::DestroyContext();
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
}

bool GUI::init(Window* window){
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
    ImPlot::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

	// style
	ImGuiStyle& style = ImGui::GetStyle();
	style.FrameRounding = 3.0f;
	style.GrabRounding = 3.0f;

	// scaling
	main_scale = 1.0f;
	style.ScaleAllSizes(main_scale);
	style.FontScaleDpi = main_scale;

	// bind window
	ImGui_ImplGlfw_InitForOpenGL(window->getWindow(), true);
	ImGui_ImplOpenGL3_Init();

	return true;
}

void GUI::beginFrame(){
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
}

void GUI::cancelFrame(){
    ImGui::EndFrame();
}

void GUI::endFrame(){
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool GUI::wantsMouse() const{
    return ImGui::GetIO().WantCaptureMouse;
}

bool GUI::wantsKeyboard() const{
    return ImGui::GetIO().WantCaptureKeyboard;
}
