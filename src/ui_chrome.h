// ui_chrome.h — ImGui style application and default DockSpace layout.
// Extracted from main.cpp.
#pragma once

static void apply_window_topmost(SDL_SysWMinfo &wminfo)
{
#ifdef _WIN32
	if (gOptTopmost)
		SetWindowPos(wminfo.info.win.window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	else
		SetWindowPos(wminfo.info.win.window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
#else
	(void)wminfo;
#endif
}

static void apply_ui_style()
{
	ImGuiStyle st = ImGuiStyle();
	ImGui::GetStyle() = st;
	if (gOptTheme == 1) ImGui::StyleColorsDark();
	else if (gOptTheme == 2) ImGui::StyleColorsLight();
	else ImGui::StyleColorsClassic();
	if (gOptUiScale < 0.75f) gOptUiScale = 0.75f;
	if (gOptUiScale > 2.0f) gOptUiScale = 2.0f;
	ImGui::GetStyle().FontScaleMain = gOptUiScale;
	ImGui::GetStyle().ScaleAllSizes(gOptUiScale);
}

static void build_default_dock_layout(ImGuiID dockspace_id)
{
	ImGuiViewport* vp = ImGui::GetMainViewport();
	ImVec2 dsSize = vp->WorkSize;
	if (dsSize.x < 200.0f || dsSize.y < 200.0f)
		dsSize = ImVec2(1600.0f, 800.0f);
	ImGui::DockBuilderRemoveNode(dockspace_id);
	ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
	ImGui::DockBuilderSetNodeSize(dockspace_id, dsSize);
	ImGuiID dock_main = dockspace_id;
	ImGuiID dock_left = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Left, 0.20f, NULL, &dock_main);
	ImGuiID dock_right = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Right, 0.38f, NULL, &dock_main);
	ImGuiID dock_bottom = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Down, 0.26f, NULL, &dock_main);
	ImGui::DockBuilderDockWindow("Image", dock_main);
	ImGui::DockBuilderDockWindow("Zoomed output", dock_main);
	ImGui::DockBuilderDockWindow("Zoomed modified", dock_main);
	ImGui::DockBuilderDockWindow("Zoomed input", dock_main);
	ImGui::DockBuilderDockWindow("Modifiers", dock_right);
	ImGui::DockBuilderDockWindow("Export video", dock_right);
	ImGui::DockBuilderDockWindow("Keyframes", dock_right);
	ImGui::DockBuilderDockWindow("Add Modifiers", dock_left);
	ImGui::DockBuilderDockWindow("Options", dock_left);
	ImGui::DockBuilderDockWindow("Attrib/bitmap", dock_bottom);
	ImGui::DockBuilderDockWindow("Histograms", dock_bottom);
	ImGui::DockBuilderDockWindow("Cell inspector", dock_bottom);
	ImGui::DockBuilderDockWindow("Palette editor", dock_bottom);
	ImGui::DockBuilderFinish(dockspace_id);
}

#include "windows_ui.h"
#include "modifiers_panel_ui.h"
