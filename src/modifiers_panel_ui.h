// modifiers_panel_ui.h — docked Modifiers panel (presets bar + modifier stack).
// Extracted from main.cpp; included before main().
#pragma once

static void modifiers_panel_ui()
{
	if (ImGui::Begin("Modifiers"))
	{
		// Presets bar (M5): named snapshots in <startup>/presets/*.json
		static std::vector<std::string> s_presetList;
		static int s_presetSel = -1;
		static char s_presetName[64] = "";
		static bool s_presetRefresh = true;
		static bool s_renameMode = false;
		static std::string s_presetDir;
		if (s_presetRefresh)
		{
			s_presetRefresh = false;
			preset_list_names(s_presetList);
			preset_dir_path(s_presetDir);
			if (s_presetSel >= (int)s_presetList.size())
				s_presetSel = (int)s_presetList.size() - 1;
		}
		ImGui::TextUnformatted("Presets");
		if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", s_presetDir.c_str());
		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.5f);
		const char *curPre = (s_presetSel >= 0 && s_presetSel < (int)s_presetList.size())
			? s_presetList[s_presetSel].c_str() : "(no presets)";
		if (ImGui::BeginCombo("##preset_list", curPre))
		{
			for (int pi = 0; pi < (int)s_presetList.size(); pi++)
			{
				bool sel = (pi == s_presetSel);
				if (ImGui::Selectable(s_presetList[pi].c_str(), sel)) s_presetSel = pi;
				if (sel) ImGui::SetItemDefaultFocus();
			}
			if (s_presetList.empty())
				ImGui::TextDisabled("No presets yet");
			ImGui::EndCombo();
		}
		ImGui::SameLine();
		if (ImGui::Button("Load") && s_presetSel >= 0 && s_presetSel < (int)s_presetList.size())
		{
			std::string p = platform::path_join(s_presetDir, s_presetList[s_presetSel] + ".json");
			loadpreset_file(p.c_str());
		}
		ImGui::SameLine();
		{
			static int s_presetDelSel = -1;
			static Uint32 s_presetDelTick = 0;
			bool delArmed = (s_presetSel >= 0 && s_presetDelSel == s_presetSel &&
				SDL_GetTicks() - s_presetDelTick < 3000);
			if (ImGui::Button(delArmed ? "Confirm?" : "Del") && s_presetSel >= 0 && s_presetSel < (int)s_presetList.size())
			{
				if (delArmed)
				{
					std::string p = platform::path_join(s_presetDir, s_presetList[s_presetSel] + ".json");
					if (platform::remove_file(p))
						ui_status_set(1, "Preset deleted: %s", s_presetList[s_presetSel].c_str());
					else
						ui_status_set(2, "Failed to delete preset");
					s_presetDelSel = -1;
					s_presetRefresh = true;
				}
				else
				{
					s_presetDelSel = s_presetSel;
					s_presetDelTick = SDL_GetTicks();
				}
			}
		}
		ImGui::SameLine();
		if (ImGui::Button("Ren") && s_presetSel >= 0 && s_presetSel < (int)s_presetList.size())
		{
			strncpy(s_presetName, s_presetList[s_presetSel].c_str(), sizeof(s_presetName) - 1);
			s_presetName[sizeof(s_presetName) - 1] = 0;
			s_renameMode = true;
		}
		ImGui::SameLine();
		if (ImGui::Button("Refresh")) { s_presetRefresh = true; s_renameMode = false; }

		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.5f);
		ImGui::InputTextWithHint("##preset_name", "preset name", s_presetName, sizeof(s_presetName));
		ImGui::SameLine();
		{
			static char s_overwriteConfirm[64] = "";
			static Uint32 s_overwriteTick = 0;
			bool owArmed = s_presetName[0] && strcmp(s_overwriteConfirm, s_presetName) == 0 &&
				SDL_GetTicks() - s_overwriteTick < 3000;
			const char *saveLabel = s_renameMode ? "Rename" : (owArmed ? "Overwrite?" : "Save as");
			if (ImGui::Button(saveLabel) && s_presetName[0])
			{
				char safe[64];
				preset_sanitize_name(s_presetName, safe, sizeof(safe));
				std::string p = platform::path_join(s_presetDir, std::string(safe) + ".json");
				if (s_renameMode && s_presetSel >= 0 && s_presetSel < (int)s_presetList.size())
				{
					std::string oldPath = platform::path_join(s_presetDir, s_presetList[s_presetSel] + ".json");
					if (safe[0] && oldPath != p && !platform::file_exists(p))
					{
						std::error_code ec;
						std::filesystem::rename(std::filesystem::u8path(oldPath), std::filesystem::u8path(p), ec);
						if (!ec)
						{
							s_presetRefresh = true;
							s_renameMode = false;
							s_presetName[0] = 0;
						}
						else
							ui_status_set(2, "Failed to rename preset");
					}
					else if (!safe[0])
						s_renameMode = false;
					else if (oldPath != p)
						ui_status_set(2, "Preset name already exists");
					else
						s_renameMode = false;
				}
				else
				{
					bool exists = safe[0] && platform::file_exists(p);
					if (exists && !owArmed)
					{
						strncpy(s_overwriteConfirm, s_presetName, sizeof(s_overwriteConfirm) - 1);
						s_overwriteConfirm[sizeof(s_overwriteConfirm) - 1] = 0;
						s_overwriteTick = SDL_GetTicks();
					}
					else
					{
						if (preset_save_named(s_presetName))
						{
							s_presetRefresh = true;
							s_presetName[0] = 0;
						}
						s_overwriteConfirm[0] = 0;
					}
				}
			}
		}
		ImGui::Separator();

		ImGui::BeginChild("Mod");
		modifier_ui();
		ImGui::EndChild();
	}
	ImGui::End();
}
