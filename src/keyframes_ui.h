// keyframes_ui.h — docked Keyframes window (extracted from main.cpp).
// Included after keyframemanager.h and videopipeline.h.
#pragma once

static bool keyframe_live_differs_from_key(int frame);

static void keyframes_window_ui()
{
	if (gWindowKeyframes)
	{
		if (ImGui::Begin("Keyframes", &gWindowKeyframes))
		{
			if (!gVideoMode)
				ImGui::TextDisabled("Load a video to edit keyframes");
			else
			{
				ImGui::Text("%d key%s, current frame %d", gKeyframeCount, gKeyframeCount == 1 ? "" : "s", gVideoCurrentFrame);
				bool liveDiffers = keyframe_live_differs_from_key(gVideoCurrentFrame);
				if (liveDiffers)
					ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "Live state differs from the keyframe at this frame");
				if (ImGui::Button("Add / Update"))
				{
					gKeyframeSuspendCapture = true;
					keyframe_upsert(gVideoCurrentFrame);
					gKeyframeSuspendCapture = false;
				}
				ImGui::SameLine();
				if (ImGui::Button("Delete"))
					keyframe_delete(gVideoCurrentFrame);
				ImGui::SameLine();
				if (ImGui::Button("Copy"))
				{
					for (int i = 0; i < gKeyframeCount; i++)
						if (gKeyframes[i].frame == gVideoCurrentFrame && gKeyframes[i].snapshot)
						{
							if (gKeyframeClipboard) json_value_free(gKeyframeClipboard);
							gKeyframeClipboard = json_value_deep_copy(gKeyframes[i].snapshot);
							break;
						}
				}
				ImGui::SameLine();
				if (ImGui::Button("Paste") && gKeyframeClipboard)
				{
					keyframe_set_snapshot(gVideoCurrentFrame, json_value_deep_copy(gKeyframeClipboard));
					gKeyframeSuspendCapture = true;
					keyframe_apply(gVideoCurrentFrame);
					gKeyframeSuspendCapture = false;
				}
				if (ImGui::Checkbox("Interpolate", &gOptInterpolateKeys))
				{
					gLastAppliedKeyframeIdx = -1;
					gLastInterpFrame = -1;
				}
				if (ImGui::Combo("Easing", &gOptKeyEase, "Linear\0Ease in-out\0"))
				{
					gLastAppliedKeyframeIdx = -1;
					gLastInterpFrame = -1;
				}
				if (ImGui::Button("Undo key") && keyframe_can_undo()) keyframe_undo();
				ImGui::SameLine();
				if (ImGui::Button("Redo key") && keyframe_can_redo()) keyframe_redo();
				ImGui::Separator();
				if (ImGui::BeginChild("##keylist", ImVec2(0, 0)))
				{
					for (int i = 0; i < gKeyframeCount; i++)
					{
						char lbl[96];
						int modCount = 0;
						JSON_Object *kroot = gKeyframes[i].snapshot ? json_value_get_object(gKeyframes[i].snapshot) : NULL;
						if (kroot)
						{
							char kpath[64];
							while (modCount < 32)
							{
								snprintf(kpath, sizeof(kpath), "Stack.Item[%d]", modCount);
								if (!json_object_dotget_object(kroot, kpath)) break;
								modCount++;
							}
						}
						snprintf(lbl, sizeof(lbl), "#%d  frame %d  mods=%d%s%s##kf%d", i, gKeyframes[i].frame, modCount,
							(gKeyframes[i].frame == gVideoCurrentFrame) ? "  (current)" : "",
							(gKeyframes[i].frame == gVideoCurrentFrame && liveDiffers) ? " *" : "", i);
						if (gKeyThumbLoader.running() && gKeyThumbW > 0 && gKeyThumbH > 0)
						{
							KeyThumbEntry *thumb = keyframe_thumb_for(gKeyframes[i].frame, true);
							if (thumb && thumb->state == 2 && thumb->tex)
							{
								ImGui::Image((ImTextureID)thumb->tex, ImVec2((float)gKeyThumbW, (float)gKeyThumbH));
								if (ImGui::IsItemHovered())
									ImGui::SetTooltip("Source frame %d", gKeyframes[i].frame);
							}
							else
							{
								ImGui::Dummy(ImVec2((float)gKeyThumbW, (float)gKeyThumbH));
							}
							ImGui::SameLine();
						}
						if (ImGui::Selectable(lbl, gKeyframes[i].frame == gVideoCurrentFrame, 0, ImVec2(0, 0)))
							gVideoPendingFrame = gKeyframes[i].frame;
					}
				}
				ImGui::EndChild();
			}
		}
		ImGui::End();
	}
}
