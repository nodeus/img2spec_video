// image_panel_ui.h — Image/Video panel with video controls/timeline
// (extracted from main.cpp). Included after export_ui.h.
#pragma once

static void update_hover_cell_from_item(int view);

static void image_panel_ui(ImVec2 picsize)
{
	ImGui::Begin("Image");

	// Preview mode selector (M5/P1): tab-styled buttons, persisted in Config.
	{
		ImGui::PushID("preview_modes");
		const char *previewModes[] = { "All", "Original", "Modified", "Result", "A/B" };
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12.0f, 5.0f));
		ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.26f, 0.45f, 0.78f, 1.0f));
		ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.32f, 0.52f, 0.85f, 1.0f));
		for (int pi = 0; pi < 5; pi++)
		{
			if (pi) ImGui::SameLine();
			if (ImGui::Selectable(previewModes[pi], gOptPreviewMode == pi, 0,
				ImVec2(ImGui::CalcTextSize(previewModes[pi]).x + 20.0f, 0.0f)))
				gOptPreviewMode = pi;
		}
		ImGui::PopStyleColor(2);
		ImGui::PopStyleVar();
		ImGui::PopID();
	}
	if (gOptPreviewMode < 0 || gOptPreviewMode > 4) gOptPreviewMode = 0;
	bool splitView = (gOptPreviewMode == 4);
	bool showOrig = !splitView && ((gOptPreviewMode == 0) ? (gOptShowOriginal != 0) : (gOptPreviewMode == 1));
	bool showMod = !splitView && ((gOptPreviewMode == 0) ? (gOptShowModified != 0) : (gOptPreviewMode == 2));
	bool showRes = !splitView && ((gOptPreviewMode == 0) ? (gOptShowResult != 0) : (gOptPreviewMode == 3));

	if (splitView)
	{
		ImVec2 p0 = ImGui::GetCursorScreenPos();
		ImVec2 sz((float)gDevice->mXRes, (float)gDevice->mYRes);
		ImGui::InvisibleButton("##split_ab", sz);
		if (ImGui::IsItemActive() && ImGui::IsMouseDown(0))
		{
			ImVec2 mp = ImGui::GetMousePos();
			gOptSplitPos = (mp.x - p0.x) / sz.x;
			if (gOptSplitPos < 0.0f) gOptSplitPos = 0.0f;
			if (gOptSplitPos > 1.0f) gOptSplitPos = 1.0f;
		}
		float x = p0.x + sz.x * gOptSplitPos;
		ImDrawList *dl = ImGui::GetWindowDrawList();
		ImVec2 uv1((float)gDevice->mXRes / 1024.0f, (float)gDevice->mYRes / 512.0f);
		ImVec2 p1(p0.x + sz.x, p0.y + sz.y);
		dl->AddImage((ImTextureID)gTextureSpec, p0, p1, ImVec2(0, 0), uv1);
		dl->PushClipRect(p0, ImVec2(x, p1.y), true);
		dl->AddImage((ImTextureID)gTextureOrig, p0, p1, ImVec2(0, 0), uv1);
		dl->PopClipRect();
		dl->AddLine(ImVec2(x, p0.y), ImVec2(x, p1.y), 0xFFFFFF40, 2.0f);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("A/B split: left = Original, right = Result\\nDrag to move the divider");
	}

	if (showOrig)
	{
		ImVec2 tex_screen_pos = ImGui::GetCursorScreenPos();
		ImGui::Image((ImTextureID)gTextureOrig, picsize, ImVec2(0, 0), ImVec2(gDevice->mXRes / 1024.0f, gDevice->mYRes / 512.0f));
		if (ImGui::IsItemHovered())
		{
			update_hover_cell_from_item(2);
			ImGui::BeginTooltip();
			float focus_sz = 32.0f;
			float focus_x = ImGui::GetMousePos().x - tex_screen_pos.x - focus_sz * 0.5f; if (focus_x < 0.0f) focus_x = 0.0f; else if (focus_x > gDevice->mXRes - focus_sz) focus_x = gDevice->mXRes - focus_sz;
			float focus_y = ImGui::GetMousePos().y - tex_screen_pos.y - focus_sz * 0.5f; if (focus_y < 0.0f) focus_y = 0.0f; else if (focus_y > gDevice->mYRes - focus_sz) focus_y = gDevice->mYRes - focus_sz;
			ImVec2 uv0 = ImVec2((focus_x) / 1024.0f, (focus_y) / 512.0f);
			ImVec2 uv1 = ImVec2((focus_x + focus_sz) / 1024.0f, (focus_y + focus_sz) / 512.0f);
			ImGui::ImageWithBg((ImTextureID)gTextureOrig, ImVec2(128, 128), uv0, uv1, ImColor(255, 255, 255, 255), ImColor(255, 255, 255, 128));
			ImGui::EndTooltip();
		}
		if (showMod || showRes) { ImGui::SameLine(); ImGui::Text(" "); ImGui::SameLine(); }
	}

	if (showMod)
	{
		ImVec2 tex_screen_pos = ImGui::GetCursorScreenPos();
		ImGui::Image((ImTextureID)gTextureProc, picsize, ImVec2(0, 0), ImVec2(gDevice->mXRes / 1024.0f, gDevice->mYRes / 512.0f));
		if (ImGui::IsItemHovered())
		{
			update_hover_cell_from_item(1);
			ImGui::BeginTooltip();
			float focus_sz = 32.0f;
			float focus_x = ImGui::GetMousePos().x - tex_screen_pos.x - focus_sz * 0.5f; if (focus_x < 0.0f) focus_x = 0.0f; else if (focus_x > gDevice->mXRes - focus_sz) focus_x = gDevice->mXRes - focus_sz;
			float focus_y = ImGui::GetMousePos().y - tex_screen_pos.y - focus_sz * 0.5f; if (focus_y < 0.0f) focus_y = 0.0f; else if (focus_y > gDevice->mYRes - focus_sz) focus_y = gDevice->mYRes - focus_sz;
			ImVec2 uv0 = ImVec2((focus_x) / 1024.0f, (focus_y) / 512.0f);
			ImVec2 uv1 = ImVec2((focus_x + focus_sz) / 1024.0f, (focus_y + focus_sz) / 512.0f);
			ImGui::ImageWithBg((ImTextureID)gTextureProc, ImVec2(128, 128), uv0, uv1, ImColor(255, 255, 255, 255), ImColor(255, 255, 255, 128));
			ImGui::EndTooltip();
		}
		if (showRes) { ImGui::SameLine(); ImGui::Text(" "); ImGui::SameLine(); }
	}

	if (showRes)
	{
		ImVec2 tex_screen_pos = ImGui::GetCursorScreenPos();
		ImGui::Image((ImTextureID)gTextureSpec, picsize, ImVec2(0, 0), ImVec2(gDevice->mXRes / 1024.0f, gDevice->mYRes / 512.0f));
		if (ImGui::IsItemHovered())
		{
			update_hover_cell_from_item(0);
			ImGui::BeginTooltip();
			float focus_sz = 32.0f;
			float focus_x = ImGui::GetMousePos().x - tex_screen_pos.x - focus_sz * 0.5f; if (focus_x < 0.0f) focus_x = 0.0f; else if (focus_x > gDevice->mXRes - focus_sz) focus_x = gDevice->mXRes - focus_sz;
			float focus_y = ImGui::GetMousePos().y - tex_screen_pos.y - focus_sz * 0.5f; if (focus_y < 0.0f) focus_y = 0.0f; else if (focus_y > gDevice->mYRes - focus_sz) focus_y = gDevice->mYRes - focus_sz;
			ImVec2 uv0 = ImVec2((focus_x) / 1024.0f, (focus_y) / 512.0f);
			ImVec2 uv1 = ImVec2((focus_x + focus_sz) / 1024.0f, (focus_y + focus_sz) / 512.0f);
			ImGui::ImageWithBg((ImTextureID)gTextureSpec, ImVec2(128, 128), uv0, uv1, ImColor(255, 255, 255, 255), ImColor(255, 255, 255, 128));
			ImGui::EndTooltip();
		}



	}

	if (gOptPreviewMode == 0)
	{
		ImGui::PushID("preview_visible");
		ImGui::Checkbox("Original", &gOptShowOriginal); ImGui::SameLine();
		ImGui::Checkbox("Modified", &gOptShowModified); ImGui::SameLine();
		ImGui::Checkbox("Result", &gOptShowResult);
		ImGui::PopID();
	}

	if (gVideoMode)
	{
		ImGui::Separator();

		// Double-height timeline: grow FramePadding so the slider is 2x tall
		// (frame height = text height + vertical padding on both sides)
		float tlFrameH = ImGui::GetTextLineHeight() + ImGui::GetStyle().FramePadding.y * 2.0f;
		float tlPadY = ImGui::GetStyle().FramePadding.y + tlFrameH * 0.5f;
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, tlPadY));
		{
			static int s_scrubCounter = 0;
			int skip = (gOptScrubSkip < 1) ? 1 : gOptScrubSkip;
			if (ImGui::SliderInt("##timeline", &gVideoCurrentFrame, 0,
				(gVideoTotalFrames > 1) ? (gVideoTotalFrames - 1) : 1,
				"Frame %.0f"))
			{
				if (skip <= 1 || (s_scrubCounter % skip) == 0)
					gVideoPendingFrame = gVideoCurrentFrame;
				s_scrubCounter++;
			}
			if (ImGui::IsItemDeactivatedAfterEdit())
				gVideoPendingFrame = gVideoCurrentFrame;
			if (!ImGui::IsItemActive())
				s_scrubCounter = 0;
		}
		ImGui::PopStyleVar();

	// Shade timeline parts outside the export range + keyframe markers.
	// The slider rect is saved for the draggable In/Out handles below.
	ImVec2 tlMin, tlMax;
	{
		export_clamp_range();
		ImDrawList *drawList = ImGui::GetWindowDrawList();
		tlMin = ImGui::GetItemRectMin();
		tlMax = ImGui::GetItemRectMax();
		ImVec2 sliderMin = tlMin;
		ImVec2 sliderMax = tlMax;
		float sliderWidth = sliderMax.x - sliderMin.x;
		float midY = (sliderMin.y + sliderMax.y) * 0.5f;

		if (gVideoTotalFrames > 1)
		{
			float tIn = (float)gVideoExportIn / (float)(gVideoTotalFrames - 1);
			float tOut = (float)gVideoExportOut / (float)(gVideoTotalFrames - 1);
			float xIn = sliderMin.x + tIn * sliderWidth;
			float xOut = sliderMin.x + tOut * sliderWidth;
			// Dimmed regions that will NOT be exported
			if (xIn > sliderMin.x)
				drawList->AddRectFilled(ImVec2(sliderMin.x, sliderMin.y), ImVec2(xIn, sliderMax.y), 0x99000000, 0.0f);
			if (xOut < sliderMax.x)
				drawList->AddRectFilled(ImVec2(xOut, sliderMin.y), ImVec2(sliderMax.x, sliderMax.y), 0x99000000, 0.0f);
			// Range edge guide lines through the full bar height
			drawList->AddLine(ImVec2(xIn, sliderMin.y), ImVec2(xIn, sliderMax.y), 0xFF3CD43C, 2.0f);
			drawList->AddLine(ImVec2(xOut, sliderMin.y), ImVec2(xOut, sliderMax.y), 0xFF3C78DC, 2.0f);
			// In marker (green triangle up), Out marker (blue triangle down)
			drawList->AddTriangleFilled(ImVec2(xIn - 8, sliderMax.y + 2), ImVec2(xIn + 8, sliderMax.y + 2), ImVec2(xIn, sliderMax.y - 9), 0xFF3CD43C);
			drawList->AddTriangleFilled(ImVec2(xOut - 8, sliderMin.y - 2), ImVec2(xOut + 8, sliderMin.y - 2), ImVec2(xOut, sliderMin.y + 9), 0xFF3C78DC);
		}

			if (gKeyframesLoaded && gKeyframeCount > 0)
			{
				for (int i = 0; i < gKeyframeCount; i++)
				{
					float t = (gVideoTotalFrames > 1)
						? (float)gKeyframes[i].frame / (float)(gVideoTotalFrames - 1)
						: 0.0f;
					float x = sliderMin.x + t * sliderWidth;
					// Red diamond marker
					ImVec2 center(x, midY);
				ImVec2 p1(center.x, center.y - 5);
				ImVec2 p2(center.x + 4, center.y);
				ImVec2 p3(center.x, center.y + 5);
				ImVec2 p4(center.x - 4, center.y);
				ImVec2 pts[4] = { p1, p2, p3, p4 };
				drawList->AddConvexPolyFilled(pts, 4, 0xDC3C3CFF, true);
				}
			}
		}

		ImGui::SameLine();
		if (ImGui::Button("|<")) gVideoPendingFrame = 0;
		ImGui::SameLine();
		if (ImGui::Button("<"))
			gVideoPendingFrame = std::max(0, gVideoCurrentFrame - 1);
		ImGui::SameLine();
		if (ImGui::Button("-10"))
			gVideoPendingFrame = std::max(0, gVideoCurrentFrame - 10);
		ImGui::SameLine();
		if (ImGui::Button("+10"))
			gVideoPendingFrame = std::min(gVideoTotalFrames - 1, gVideoCurrentFrame + 10);
		ImGui::SameLine();
		if (ImGui::Button(">"))
			gVideoPendingFrame = std::min(gVideoTotalFrames - 1, gVideoCurrentFrame + 1);
		ImGui::SameLine();
		if (ImGui::Button(">|"))
			gVideoPendingFrame = gVideoTotalFrames - 1;
		ImGui::SameLine();
		if (ImGui::Button("In"))
			gVideoPendingFrame = gVideoExportIn;
		ImGui::SameLine();
		if (ImGui::Button("Out"))
			gVideoPendingFrame = gVideoExportOut;
		ImGui::SameLine();
		if (ImGui::Button(gVideoPlaying ? "||##play" : ">##play"))
			gVideoPlaying = !gVideoPlaying;
		ImGui::SameLine();
		ImGui::Checkbox("Loop", &gOptVideoLoop);
		ImGui::SameLine();

		int sec = (int)(gVideoCurrentFrame / gVideoFps);
		int totalSec = (int)(gVideoDuration);
		ImGui::Text("%02d:%02d / %02d:%02d (%.0f fps)",
			sec / 60, sec % 60,
			totalSec / 60, totalSec % 60,
			gVideoFps);
		if (ImGui::IsItemHovered() && gLastProcessMs > 0.0f)
			ImGui::SetTooltip("Last processing time: %.1f ms", gLastProcessMs);
		if (gVideoRequestInFlight)
		{
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "loading...");
		}


		// Export range markers are dragged with RMB (right mouse button):
		// grab the marker's triangle/column and move it, LMB keeps scrubbing
		// the current frame everywhere. No widgets are submitted here
		// (InvisibleButton would steal LMB from the slider), only manual
		// hit-testing against the saved timeline rect.
		if (gVideoTotalFrames > 1)
		{
			float sliderWidth = tlMax.x - tlMin.x;
			float xIn = tlMin.x + (float)gVideoExportIn / (float)(gVideoTotalFrames - 1) * sliderWidth;
			float xOut = tlMin.x + (float)gVideoExportOut / (float)(gVideoTotalFrames - 1) * sliderWidth;
			float grabR = 9.0f;
			ImVec2 mpos = ImGui::GetMousePos();
			// Hit zone covers the full bar height plus the triangles
			// (In triangle below, Out triangle above the bar).
			bool inRow = (mpos.y >= tlMin.y - 12.0f && mpos.y <= tlMax.y + 12.0f);
			float din = mpos.x - xIn; if (din < 0) din = -din;
			float dout = mpos.x - xOut; if (dout < 0) dout = -dout;
			int hovSide = 0;  // 1=In, 2=Out hovered this frame
			if (inRow && ImGui::IsWindowHovered())
			{
				bool inHit = (din <= grabR);
				bool outHit = (dout <= grabR);
				if (inHit && outHit)
					// Markers coincide: pick by half relative to center
					hovSide = (mpos.x < (xIn + xOut) * 0.5f) ? 1 : 2;
				else if (inHit)
					hovSide = 1;
				else if (outHit)
					hovSide = 2;
			}
			if (hovSide != 0 && gTimelineDragSide == 0)
			{
				ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
				if (hovSide == 1)
				{
					int inS = (int)((double)gVideoExportIn / gVideoFps);
					ImGui::SetTooltip("In: f%d %02d:%02d (RMB-drag)", gVideoExportIn, inS / 60, inS % 60);
				}
				else
				{
					int outS = (int)((double)gVideoExportOut / gVideoFps);
					ImGui::SetTooltip("Out: f%d %02d:%02d (RMB-drag)", gVideoExportOut, outS / 60, outS % 60);
				}
			}
			if (gTimelineDragSide == 0)
			{
				if (hovSide != 0 && ImGui::IsMouseClicked(1))
					gTimelineDragSide = hovSide;
			}
			else
			{
				if (ImGui::IsMouseDown(1))
				{
					int f = (int)((mpos.x - tlMin.x) / sliderWidth * (float)(gVideoTotalFrames - 1) + 0.5f);
					if (f < 0) f = 0;
					if (f >= gVideoTotalFrames) f = gVideoTotalFrames - 1;
					if (gTimelineDragSide == 1)
					{
						gVideoExportIn = f;
						if (gVideoExportIn > gVideoExportOut) gVideoExportIn = gVideoExportOut;
						gVideoCurrentFrame = gVideoExportIn;
					}
					else
					{
						gVideoExportOut = f;
						if (gVideoExportOut < gVideoExportIn) gVideoExportOut = gVideoExportIn;
						gVideoCurrentFrame = gVideoExportOut;
					}
					// Preview follows the dragged marker (loaded after Render())
					gVideoPendingFrame = gVideoCurrentFrame;
					ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
					if (gTimelineDragSide == 1)
					{
						int inS = (int)((double)gVideoExportIn / gVideoFps);
						ImGui::SetTooltip("In: f%d %02d:%02d", gVideoExportIn, inS / 60, inS % 60);
					}
					else
					{
						int outS = (int)((double)gVideoExportOut / gVideoFps);
						ImGui::SetTooltip("Out: f%d %02d:%02d", gVideoExportOut, outS / 60, outS % 60);
					}
				}
				else
					gTimelineDragSide = 0;
			}
		}
		else
			gTimelineDragSide = 0;

		// Keyframe controls
		if (gKeyframesLoaded)
		{
			ImGui::Separator();
			bool onKey = false;
			for (int i = 0; i < gKeyframeCount; i++)
			{
				if (gKeyframes[i].frame == gVideoCurrentFrame)
				{
					onKey = true;
					break;
				}
			}

			if (onKey)
			{
				if (ImGui::Button("Update key"))
				{
					gKeyframeSuspendCapture = true;
					keyframe_upsert(gVideoCurrentFrame);
					gKeyframeSuspendCapture = false;
				}
				ImGui::SameLine();
				if (ImGui::Button("Delete key"))
				{
					keyframe_delete(gVideoCurrentFrame);
				}
				ImGui::SameLine();
				// Copy key: snapshot from the keyframe at current frame
				if (ImGui::Button("Copy key"))
				{
					for (int i = 0; i < gKeyframeCount; i++)
					{
						if (gKeyframes[i].frame == gVideoCurrentFrame && gKeyframes[i].snapshot)
						{
							if (gKeyframeClipboard) json_value_free(gKeyframeClipboard);
							gKeyframeClipboard = json_value_deep_copy(gKeyframes[i].snapshot);
							break;
						}
					}
				}
			}
			else
			{
				if (ImGui::Button("Add key"))
				{
					gKeyframeSuspendCapture = true;
					keyframe_upsert(gVideoCurrentFrame);
					gKeyframeSuspendCapture = false;
				}
			}

			// Paste key: always visible when clipboard has data
			if (gKeyframeClipboard)
			{
				ImGui::SameLine();
				if (ImGui::Button("Paste key"))
				{
					// Replace or insert at current frame (keeps sorted order)
					keyframe_set_snapshot(gVideoCurrentFrame,
						json_value_deep_copy(gKeyframeClipboard));
					gKeyframeSuspendCapture = true;
					keyframe_apply(gVideoCurrentFrame);
					gKeyframeSuspendCapture = false;
				}
			}

			// Navigate between keys
			if (gKeyframeCount > 0)
			{
				ImGui::SameLine();
				if (ImGui::Button("|< key"))
				{
					// Jump to first key
					int bestFrame = gKeyframes[0].frame;
					for (int i = 1; i < gKeyframeCount; i++)
						if (gKeyframes[i].frame < bestFrame)
							bestFrame = gKeyframes[i].frame;
					gVideoPendingFrame = bestFrame;
				}
				ImGui::SameLine();
				if (ImGui::Button("< key"))
				{
					// Jump to prev key
					int bestFrame = -1;
					for (int i = 0; i < gKeyframeCount; i++)
					{
						if (gKeyframes[i].frame < gVideoCurrentFrame)
						{
							if (bestFrame < 0 || gKeyframes[i].frame > bestFrame)
								bestFrame = gKeyframes[i].frame;
						}
					}
					if (bestFrame >= 0) gVideoPendingFrame = bestFrame;
				}
				ImGui::SameLine();
				if (ImGui::Button("> key"))
				{
					// Jump to next key
					int bestFrame = -1;
					for (int i = 0; i < gKeyframeCount; i++)
					{
						if (gKeyframes[i].frame > gVideoCurrentFrame)
						{
							if (bestFrame < 0 || gKeyframes[i].frame < bestFrame)
								bestFrame = gKeyframes[i].frame;
						}
					}
					if (bestFrame >= 0) gVideoPendingFrame = bestFrame;
				}
				ImGui::SameLine();
				if (ImGui::Button(">| key"))
				{
					// Jump to last key
					int bestFrame = gKeyframes[0].frame;
					for (int i = 1; i < gKeyframeCount; i++)
						if (gKeyframes[i].frame > bestFrame)
							bestFrame = gKeyframes[i].frame;
					gVideoPendingFrame = bestFrame;
				}
			}

			ImGui::SameLine();
			ImGui::Text(" %d key%s", gKeyframeCount, gKeyframeCount == 1 ? "" : "s");
			ImGui::SameLine();
			if (ImGui::Checkbox("Interpolate", &gOptInterpolateKeys))
			{
				gLastAppliedKeyframeIdx = -1;
				gLastInterpFrame = -1;
			}
		}

	}

	ImGui::End();
}
