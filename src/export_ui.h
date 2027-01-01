// export_ui.h — docked Export video window (extracted from main.cpp).
// Included after exportmanager.h.
#pragma once

static void export_window_ui()
{
	if (gWindowExport && gVideoMode)
	{
		if (ImGui::Begin("Export video", &gWindowExport))
		{
			// One-time ffmpeg/ffprobe availability check with manual recheck.
			static int s_exportToolsState = -1; // -1 unknown, 0 ok, 1 missing
			if (s_exportToolsState == -1)
			{
				platform::ProcessResult a = platform::run_capture({ "ffmpeg", "-version" });
				platform::ProcessResult b = platform::run_capture({ "ffprobe", "-version" });
				s_exportToolsState = (a.started && a.exit_code == 0 && b.started && b.exit_code == 0) ? 0 : 1;
			}
			if (s_exportToolsState == 0)
				ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1.0f), "ffmpeg / ffprobe: OK");
			else
			{
				ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f), "ffmpeg / ffprobe not found in PATH");
				ImGui::SameLine();
				if (ImGui::Button("Recheck")) s_exportToolsState = -1;
			}
			ImGuiInputTextFlags flags = gVideoExportActive ? ImGuiInputTextFlags_ReadOnly : 0;
			{
				static int s_exportPreset = 0;
				if (gVideoExportActive) ImGui::BeginDisabled();
				if (ImGui::Combo("Preset", &s_exportPreset,
					"Custom\0MP4 x1 CRF20\0MP4 x4 CRF17\0MKV x2 CRF18\0GIF x2\0"))
				{
					switch (s_exportPreset)
					{
					case 1: gOptExportFormat = 0; gOptExportEncoder = 2; gOptExportQuality = 20; gOptExportScale = 1; break;
					case 2: gOptExportFormat = 0; gOptExportEncoder = 2; gOptExportQuality = 17; gOptExportScale = 4; break;
					case 3: gOptExportFormat = 1; gOptExportEncoder = 2; gOptExportQuality = 18; gOptExportScale = 2; break;
					case 4: gOptExportFormat = 2; gOptExportScale = 2; break;
					default: break;
					}
					char *dot = strrchr(gOptExportFilename, '.');
					if (dot) *dot = 0;
					strcat(gOptExportFilename, ".");
					strcat(gOptExportFilename, export_format_ext());
				}
				if (gVideoExportActive) ImGui::EndDisabled();
			}
			ImGui::InputText("Output file", gOptExportFilename, 1024, flags);
			int maxFrame = (gVideoTotalFrames > 1) ? (gVideoTotalFrames - 1) : 0;
			if (!gVideoExportActive && ImGui::Combo("Format", &gOptExportFormat,
				"mp4\0mkv\0gif\0"))
			{
				// Keep the filename extension in sync with the format
				char *dot = strrchr(gOptExportFilename, '.');
				if (dot) *dot = 0;
				strcat(gOptExportFilename, ".");
				strcat(gOptExportFilename, export_format_ext());
			}
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("mp4/mkv: video + audio (AAC)\ngif: palettegen+paletteuse, no audio");
			bool isGif = (gOptExportFormat == 2);
			if (!isGif)
			{
				ImGui::Combo("Encoder", &gOptExportEncoder,
					"NVIDIA NVENC\0AMD AMF\0CPU x264\0");
				if (ImGui::IsItemHovered()) ImGui::SetTooltip("NVENC/AMF require a matching GPU and ffmpeg encoder;\nCPU x264 works everywhere");
				ImGui::SliderInt("Quality (CRF/QP)", &gOptExportQuality, 0, 51);
				if (ImGui::IsItemHovered()) ImGui::SetTooltip("Lower = better quality and larger file (CRF/QP 0..51)");
			}
			ImGui::SliderInt("Scale", &gOptExportScale, 1, 32);
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Output size multiplier: device resolution * scale (x1 = native)");
			ImGui::InputText("Extra ffmpeg params", gOptExportExtraParams, 1024);
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Appended to the encoder ffmpeg command line");
			ImGui::Combo("ffmpeg loglevel", &gOptExportLoglevel,
				"info\0error\0warning\0verbose\0debug\0");
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Verbosity of ffmpeg encode logs written to temp files");
			ImGui::Separator();
			ImGui::Text("Export range:");
			if (!gVideoExportActive)
			{
				export_clamp_range();
				if (ImGui::SliderInt("In", &gVideoExportIn, 0, maxFrame, "Frame %.0f"))
				{
					if (gVideoExportIn > gVideoExportOut) gVideoExportOut = gVideoExportIn;
				}
				ImGui::SameLine();
				ImGui::PushItemWidth(90);
				if (ImGui::InputInt("##in_frame", &gVideoExportIn, 1, 10))
				{
					if (gVideoExportIn < 0) gVideoExportIn = 0;
					if (gVideoExportIn > maxFrame) gVideoExportIn = maxFrame;
					if (gVideoExportIn > gVideoExportOut) gVideoExportOut = gVideoExportIn;
					gVideoCurrentFrame = gVideoExportIn;
					gVideoPendingFrame = gVideoExportIn;
				}
				ImGui::PopItemWidth();
				if (ImGui::SliderInt("Out", &gVideoExportOut, 0, maxFrame, "Frame %.0f"))
				{
					if (gVideoExportOut < gVideoExportIn) gVideoExportIn = gVideoExportOut;
				}
				ImGui::SameLine();
				ImGui::PushItemWidth(90);
				if (ImGui::InputInt("##out_frame", &gVideoExportOut, 1, 10))
				{
					if (gVideoExportOut < 0) gVideoExportOut = 0;
					if (gVideoExportOut > maxFrame) gVideoExportOut = maxFrame;
					if (gVideoExportOut < gVideoExportIn) gVideoExportIn = gVideoExportOut;
					gVideoCurrentFrame = gVideoExportOut;
					gVideoPendingFrame = gVideoExportOut;
				}
				ImGui::PopItemWidth();
				if (ImGui::Button("Set In to current"))
				{
					gVideoExportIn = gVideoCurrentFrame;
					if (gVideoExportIn > gVideoExportOut) gVideoExportOut = gVideoExportIn;
				}
				ImGui::SameLine();
				if (ImGui::Button("Set Out to current"))
				{
					gVideoExportOut = gVideoCurrentFrame;
					if (gVideoExportOut < gVideoExportIn) gVideoExportIn = gVideoExportOut;
				}
				ImGui::SameLine();
				if (ImGui::Button("Full range"))
				{
					gVideoExportIn = 0;
					gVideoExportOut = maxFrame;
				}
			}
			{
				double inSec = (gVideoFps > 0.0) ? (double)gVideoExportIn / gVideoFps : 0.0;
				double outSec = (gVideoFps > 0.0) ? (double)gVideoExportOut / gVideoFps : 0.0;
				ImGui::Text("Range: %02d:%02d (f%d) .. %02d:%02d (f%d), %.1f sec",
					(int)inSec / 60, (int)inSec % 60, gVideoExportIn,
					(int)outSec / 60, (int)outSec % 60, gVideoExportOut,
					outSec - inSec);
				int frames = (gVideoExportOut >= gVideoExportIn) ? (gVideoExportOut - gVideoExportIn + 1) : 0;
				int outW = gDevice->mXRes * gOptExportScale;
				int outH = gDevice->mYRes * gOptExportScale;
				if (gLastProcessMs > 0.0f && frames > 0)
					ImGui::Text("Output: %dx%d, %d frames; processing ~ %.1f s (last frame %.1f ms)", outW, outH,
						frames, frames * gLastProcessMs / 1000.0f, gLastProcessMs);
				else
					ImGui::Text("Output: %dx%d, %d frames", outW, outH, frames);
				if (frames > 0 && gVideoFps > 0.0 && !isGif)
				{
					double dur = (double)frames / gVideoFps;
					double bpp = 0.30 * pow(0.88, (double)gOptExportQuality - 20.0);
					if (bpp < 0.01) bpp = 0.01;
					double mb = (double)outW * outH * gVideoFps * bpp * dur / 8.0 / (1024.0 * 1024.0);
					ImGui::TextDisabled("Rough size: ~ %.1f MB (CRF/QP heuristic, no audio)", mb);
				}
			}
			ImGui::Separator();
			ImGui::Checkbox("Cleanup temporary files", &gOptExportCleanup);
			ImGui::Checkbox("Save per-frame device dump to temp/scr", &gOptExportDumpScr);
			ImGui::Checkbox("Save per-frame .png to temp/png", &gOptExportDumpPng);
			const char *encoders[] = {"NVENC", "AMF", "x264"};
			const char *formats[] = {"mp4", "mkv", "gif"};
			if (isGif)
			{
				ImGui::Text("Settings: %s | x%d | %g fps",
					formats[gOptExportFormat],
					gOptExportScale, gVideoFps);
				if (ImGui::IsItemHovered())
					ImGui::SetTooltip("GIF: ffmpeg palettegen/paletteuse at video fps.\nEncoder and CRF quality do not apply to GIF export.");
			}
			else
				ImGui::Text("Settings: %s | %s | x%d | Q%d | %g fps",
					formats[gOptExportFormat],
					encoders[gOptExportEncoder],
					gOptExportScale, gOptExportQuality, gVideoFps);

			if (gVideoExportActive)
			{
				float p = gVideoExportProgress;
				if (p < 0.0f) p = 0.0f;
				if (p > 1.0f) p = 1.0f;
				int pct = (int)(p * 100.0f);
				float barW = ImGui::GetContentRegionAvail().x;
				if (barW < 50.0f) barW = 50.0f;
				ImGui::ProgressBar(p, ImVec2(barW, 18.0f));
				// Elapsed + ETA from export start ticks
				Uint32 elapsedMs = 0;
				if (gExportStartTicks != 0)
				{
					Uint32 now = SDL_GetTicks();
					elapsedMs = (now >= gExportStartTicks) ? (now - gExportStartTicks) : 0;
				}
				int elS = (int)(elapsedMs / 1000);
				if (p > 0.005f)
				{
					int etaS = (int)((double)elapsedMs / (double)p / 1000.0 + 0.5) - elS;
					if (etaS < 0) etaS = 0;
					ImGui::Text("Progress: %d%% — elapsed %02d:%02d, ETA %02d:%02d",
						pct, elS / 60, elS % 60, etaS / 60, etaS % 60);
				}
				else
					ImGui::Text("Progress: %d%% — elapsed %02d:%02d", pct, elS / 60, elS % 60);
				if (ImGui::Button("Cancel"))
					cancel_video_export();
			}
			else
			{
				if (ImGui::Button("Start export"))
				{
					start_video_export();
				}
				ImGui::SameLine();
				if (ImGui::Button("Add to queue"))
				{
					ExportQueueJob job;
					_snprintf(job.filename, sizeof(job.filename), "%s", gOptExportFilename);
					job.format = gOptExportFormat;
					job.encoder = gOptExportEncoder;
					job.quality = gOptExportQuality;
					job.scale = gOptExportScale;
					job.in = gVideoExportIn;
					job.out = gVideoExportOut;
					gExportQueue.push_back(job);
					ui_status_set(1, "Added to export queue (%d jobs)", (int)gExportQueue.size());
				}
				ImGui::SameLine();
				if (ImGui::Button("Start queue") && !gExportQueue.empty())
				{
					gExportQueueRunning = true;
					ExportQueueJob job = gExportQueue.front();
					gExportQueue.erase(gExportQueue.begin());
					export_apply_job(job);
					export_clamp_range();
					start_video_export();
				}
				ImGui::SameLine();
				if (ImGui::Button("Clear queue")) gExportQueue.clear();
				if (!gExportQueue.empty())
					ImGui::Text("Queued: %d job(s)", (int)gExportQueue.size());
				if (gVideoExportStatus[0])
				{
					ImVec4 col = (gVideoExportStatusKind == 2)
						? ImVec4(1.0f, 0.45f, 0.45f, 1.0f)
						: (gVideoExportStatusKind == 1)
							? ImVec4(0.45f, 0.90f, 0.55f, 1.0f)
							: ImVec4(0.80f, 0.80f, 0.80f, 1.0f);
					ImGui::TextColored(col, "%s", gVideoExportStatus);
				}
			}
		}
		ImGui::End();
	}
	
}
