// windows_ui.h — auxiliary docked windows: Add Modifiers, About, Help,
// Options, Attrib/Bitmap, Zoomed*, Palette editor, Cell inspector, Histograms.
// Extracted from main.cpp; included before main().
#pragma once

static void auxiliary_windows_ui()
{
	if (gWindowModifierPalette)
	{
		if (ImGui::Begin("Add Modifiers", &gWindowModifierPalette))
		{
			if (ImGui::Button("Scale/Position", ImVec2(-1, 0))) { addModifier(new ScalePosModifier); }
			ImGui::Separator();
			if (ImGui::Button("RGB", ImVec2(-1, 0))) { addModifier(new RGBModifier); }
			if (ImGui::Button("HSV", ImVec2(-1, 0))) { addModifier(new HSVModifier); }
			if (ImGui::Button("YIQ", ImVec2(-1, 0))) { addModifier(new YIQModifier); }
			if (ImGui::Button("Contrast", ImVec2(-1, 0))) { addModifier(new ContrastModifier); }
			ImGui::Separator();
			if (ImGui::Button("Superblack", ImVec2(-1, 0))) { addModifier(new SuperblackModifier); }
			if (ImGui::Button("Curve", ImVec2(-1, 0))) { addModifier(new CurveModifier); }
			if (ImGui::Button("Blur", ImVec2(-1, 0))) { addModifier(new BlurModifier); }
			if (ImGui::Button("Edge", ImVec2(-1, 0))) { addModifier(new EdgeModifier); }
			if (ImGui::Button("Quantize", ImVec2(-1, 0))) { addModifier(new QuantizeModifier); }
			if (ImGui::Button("Min/max", ImVec2(-1, 0))) { addModifier(new MinmaxModifier); }
			ImGui::Separator();
			if (ImGui::Button("Noise", ImVec2(-1, 0))) { addModifier(new NoiseModifier); }
			if (ImGui::Button("Ordered Dither", ImVec2(-1, 0))) { addModifier(new OrderedDitherModifier); }
		if (ImGui::Button("Error Diffusion Dither", ImVec2(-1, 0))) { addModifier(new ErrorDiffusionDitherModifier); }
		if (ImGui::Button("Mono Dither", ImVec2(-1, 0))) { addModifier(new MonoDitherModifier); }
		}
		ImGui::End();
	}


	if (gWindowAbout)
	{
		ImGui::SetNextWindowSize(ImVec2(420, 420));
		if (ImGui::Begin("About Image Spectrumizer " VERSION, &gWindowAbout))
		{
			ImGui::TextWrapped(
				"Image Spectrumizer " VERSION "\n"
				"\n"
				"Original by Jari Komppa, http://iki.fi/sol\n"
				"Sources: https://github.com/jarikomppa/img2spec\n"
				"\n"
				"Video mode, keyframes, CLI & pipe processing\n"
				"by nodeus, https://nodeus.ru\n"
				"Fork: https://github.com/nodeus/img2spec_video\n"
				"\n"
				"--- 8< --- 8< --- 8< ---\n"
				"\n");
			ImGui::TextWrapped(
				"zlib/libpng License (img2spec)\n"
				"Copyright(c) 2015-2016 Jari Komppa\n"
				"\n"
				"Permission is granted to anyone to use this software for any purpose, "
				"including commercial applications, and to alter it and redistribute it "
				"freely, subject to the following restrictions:\n"
				"1. The origin of this software must not be misrepresented.\n"
				"2. Altered source versions must be plainly marked as such.\n"
				"3. This notice may not be removed or altered.\n"
				"\n"
				"--- 8< --- 8< --- 8< ---\n"
				"\n");
			ImGui::TextWrapped(
				"MIT License (Dear ImGui)\n"
				"Copyright(c) 2014-2016 Omar Cornut and ImGui contributors\n"
				"https://github.com/ocornut/imgui\n"
				"\n"
				"MIT License (Parson)\n"
				"Copyright(c) 2012-2016 Krzysztof Gabis\n"
				"http://kgabis.github.com/parson/\n"
				"\n"
				"Public Domain (stb libraries)\n"
				"by Sean Barrett, https://github.com/nothings/stb\n"
				"\n"
				"zlib License (SDL2)\n"
				"https://www.libsdl.org/\n"
				"\n"
				"--- 8< --- 8< --- 8< ---\n"
				"\n");
			ImGui::TextWrapped(
				"This software is provided 'as-is', without any express or implied "
				"warranty. In no event will the authors be held liable for any damages "
				"arising from the use of this software.\n"
				);
		}
		ImGui::End();
	}

	if (gWindowHelp)
	{
		ImGui::SetNextWindowSize(ImVec2(520, 400));
		if (ImGui::Begin("Halp!", &gWindowHelp))
		{
			ImGui::TextWrapped(
				"Tips:\n"
				"----\n"
				"- The window can be resized.\n"
				"- Various helper windows can be opened from the window menu.\n"
				"- Don't hesitate to play with conversion options.\n"
				"\n"
				"Image workflow:\n"
				"---------------\n"
				"1. Load an image (file->load image)\n"
				"2. Add modifiers (modifiers->...)\n"
				"3. (optionally) open options (window->options) and change conversion options\n"
				"4. Tweak modifiers until result is acceptable\n"
				"5. Save result (file->save ...)\n"
				"\n"
				"Image editor interoperation\n"
				"--------------------------\n"
				"If you keep the image file open in image spectrumizer and the image editor of your "
				"choice (such as photoshop), image spectrumizer can detect when the file has changed "
				"and reloads the image automatically.\n"
				"\n"
				"File formats:\n"
				"------------\n"
				".scr is a binary format, basically memory dump of the spectrum screen.\n"
				".h is C array: const char myimagedata[]= { #include \"myimagedata.h\" };\n"
				".inc is assembler .db lines.\n"
				"\n"
				"Video mode:\n"
				"-----------\n"
				"1. Load a video file (file->load video) - MP4, MOV, AVI, etc.\n"
				"2. Use the timeline slider to scrub through frames\n"
				"3. Use play/pause and skip buttons for playback\n"
				"4. All modifiers apply to each video frame in real time\n"
				"5. Export video (window->export): encoder, quality, scale;\n"
				"   audio muxed in the same pass, input fps kept;\n"
				"   optional per-frame dumps to temp/scr + temp/png;\n"
				"   cleanup removes temp files\n"
				"\n"
				"Video keyframes:\n"
				"----------------\n"
				"Keyframes let you change modifier settings at specific frames.\n"
				"- Navigate to a frame, change modifiers -> keyframe auto-created\n"
				"- Use |<  <  >  >| buttons to jump between keyframes\n"
				"- Hold semantics: settings apply until the next keyframe\n"
				"- Enable Interpolate checkbox for smooth transitions between keyframes\n"
				"- Keyframes saved as <video>.keyframes.json next to the video file\n"
				"\n"
				"CLI & Pipe mode:\n"
				"----------------\n"
				"img2spec input.png workspace.isw -p output.png\n"
				"\n"
				"Flags: -p (PNG) -h (C header) -i (ASM include) -s (SCR)\n"
				"  --pipe --width W --height H  process raw frames via stdin/stdout\n"
				"  --interpolate                enable keyframe interpolation in pipe mode\n"
				"  --keys <file>                load keyframes for per-frame switching\n"
				"  --dump-scr <dir>             save each frame as raw dump (frameNNNNNN.ext)\n"
				"  --dump-png <dir>             save each frame as PNG (frameNNNNNN.png)\n"
				"  --batch-stdin                read batch jobs as JSON lines from stdin\n"
				"\n"
				"3x64 mode:\n"
				"----------\n"
				"Three sets of attributes are calculated and swapped every frame, creating\n"
				"approximately 3*64 colors. Flickers on emulators but works on CRTs.\n"
				"\n"
				"Halftile mode:\n"
				"--------------\n"
				"Display bitmap filled with half-filled tiles for super-low res,\n"
				"relatively high color mode.\n"
				"\n"
				"Dithering (libdither):\n"
				"----------------------\n"
				"- Error Diffusion: 19 kernels (Floyd-Steinberg ... Xot), direction,\n"
				"  jitter (sigma+seed), 10 color distance modes\n"
				"- Ordered: 43 matrices (Bayer ... Blue Noise, Variable, Gradient),\n"
				"  X/Y offsets, jitter, color distance\n"
				"- Mono Dither: 11 luminance families (Threshold ... Riemersma),\n"
				"  mask apply Modulate/Replace B/W + Invert\n"
				);
		}
		ImGui::End();
	}


	if (gWindowOptions)
	{
		if (ImGui::Begin("Options", &gWindowOptions))
		{
			int gDirtyPreOpt = gDirty;
			gDevice->options();
			if (gOptKeyAutoCapture && gVideoMode && gKeyframesLoaded && !gKeyframeSuspendCapture
				&& gDirty == 1 && gDirtyPreOpt == 0)
			{
				keyframe_upsert(gVideoCurrentFrame);
			}
			ImGui::Separator();
			ImGui::SliderInt("Zoomed window zoom factor", &gOptZoom, 1, 8);
			ImGui::Combo("Zoomed window style", &gOptZoomStyle, "Normal\0Separated cells\0");
			ImGui::Separator();
			ImGui::Combo("Track changes to source image", &gOptTrackFile, "Do not track\0Reload when changed\0");
			if (ImGui::Combo("Keep window topmost", &gOptTopmost, "Normal window\0Topmost window\0")) gDirty = 1;
			{ bool t = (gOptAutosave != 0); if (ImGui::Checkbox("Autosave every 60 s", &t)) gOptAutosave = t ? 1 : 0; }
			{ bool t = (gOptAsyncPreview != 0); if (ImGui::Checkbox("Async GUI preview", &t)) gOptAsyncPreview = t ? 1 : 0; }
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Process preview frames in a worker thread (drop-frame);\nfalls back to sync when unavailable");
			{ bool t = gOptVideoMute; if (ImGui::Checkbox("Mute video audio", &t)) gOptVideoMute = t; }
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Mute audio during video preview playback (export audio is unaffected)");
			{ bool t = gOptKeyAutoCapture; if (ImGui::Checkbox("Auto keyframe on parameter change", &t)) gOptKeyAutoCapture = t; }
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("On: changing modifier/device parameters automatically adds/updates the keyframe at the current frame.\nOff: keyframes are created/updated only with the Update key / Add key buttons.");
			if (ImGui::Combo("UI theme", &gOptTheme, "Classic\0Dark\0Light\0"))
				apply_ui_style();
			if (ImGui::SliderFloat("UI scale", &gOptUiScale, 0.75f, 2.0f, "%.2fx"))
				apply_ui_style();
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Scales fonts and UI spacing (HiDPI); 1.00x = default");
			if (ImGui::SliderInt("Video scrub frame skip", &gOptScrubSkip, 1, 8)) { if (gOptScrubSkip < 1) gOptScrubSkip = 1; }
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Refresh preview every N-th frame while dragging the timeline\n(1 = every frame, 3-4 = smoother on heavy modifier stacks)");
		}
		ImGui::End();
	}

	if (gWindowAttribBitmap)
	{
		if (ImGui::Begin("Attrib/bitmap", &gWindowAttribBitmap))
		{
			gDevice->attr_bitm();
		}
		ImGui::End();
	}

	if (gWindowZoomedOutput)
	{
		if (ImGui::Begin("Zoomed output", &gWindowZoomedOutput))
		{
			gDevice->zoomed(0);
		}
		ImGui::End();
	}

	if (gWindowZoomedModified)
	{
		if (ImGui::Begin("Zoomed modified", &gWindowZoomedModified))
		{
			gDevice->zoomed(1);
		}
		ImGui::End();
	}

	if (gWindowZoomedInput)
	{
		if (ImGui::Begin("Zoomed input", &gWindowZoomedInput))
		{
			gDevice->zoomed(2);
		}
		ImGui::End();
	}

	if (gWindowPalette)
	{
		if (ImGui::Begin("Palette editor", &gWindowPalette))
		{
			int *arr = 0; int offset = 0, count = 0;
			palette_get_info(&arr, &offset, &count);
			ImGui::Text("%s palette (%d colors)", gDevice ? gDevice->getname() : "?", count);
			if (ImGui::Button("Export JSON...")) palette_export_json();
			ImGui::SameLine();
			if (ImGui::Button("Import JSON...")) palette_import_json();
			ImGui::SameLine();
			if (ImGui::Button("Reset defaults")) palette_reset_defaults();
			ImGui::Separator();
			if (ImGui::BeginChild("##palgrid", ImVec2(0, 0)))
			{
				for (int i = 0; i < count; i++)
				{
					ImGui::PushID(i);
					int w = arr[offset + i];
					float col[3] = {
						(float)(w & 0xff) / 255.0f,
						(float)((w >> 8) & 0xff) / 255.0f,
						(float)((w >> 16) & 0xff) / 255.0f
					};
					if (ImGui::ColorEdit3("##pc", col, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel))
					{
						int r = (int)(col[0] * 255.0f + 0.5f);
						int g = (int)(col[1] * 255.0f + 0.5f);
						int b = (int)(col[2] * 255.0f + 0.5f);
						if (r < 0) r = 0; if (r > 255) r = 255;
						if (g < 0) g = 0; if (g > 255) g = 255;
						if (b < 0) b = 0; if (b > 255) b = 255;
						arr[offset + i] = (unsigned int)r | ((unsigned int)g << 8) | ((unsigned int)b << 16);
						palette_changed();
					}
					if (ImGui::IsItemHovered())
						ImGui::SetTooltip("#%d  #%06X", i,
							(w & 0xff) << 16 | (w & 0xff00) | ((w >> 16) & 0xff));
					ImGui::PopID();
					if ((i % 8) != 7) ImGui::SameLine();
				}
			}
			ImGui::EndChild();
		}
		ImGui::End();
	}

	if (gWindowCellInspector)
	{
		if (ImGui::Begin("Cell inspector", &gWindowCellInspector))
		{
			char ibuf[512];
			ibuf[0] = 0;
			if (gDevice)
				gDevice->cell_inspect(gHoverCellX, gHoverCellY, gHoverView, ibuf, sizeof(ibuf));
			ImGui::TextUnformatted(ibuf);
		}
		ImGui::End();
	}

	if (gWindowHistograms)
	{
		if (ImGui::Begin("Histograms", &gWindowHistograms))
		{
			// Compute once per processed image; reuse while bitmaps are unchanged (2.5)
			if (!gHistCacheValid)
			{
				calc_histogram(gBitmapOrig);
				histogram_to_cache(gHistCacheOrigR, gHistCacheOrigG, gHistCacheOrigB);
				calc_histogram(gBitmapProc);
				histogram_to_cache(gHistCacheProcR, gHistCacheProcG, gHistCacheProcB);
				calc_histogram(gBitmapSpec);
				histogram_to_cache(gHistCacheSpecR, gHistCacheSpecG, gHistCacheSpecB);
				gHistCacheValid = true;
			}
			ImGui::PlotHistogram("###hist1", gHistCacheOrigR, 256, 0, 0, 0, 1024, ImVec2(256, 32)); ImGui::SameLine(); ImGui::Text(" "); ImGui::SameLine();
			ImGui::PlotHistogram("###hist2", gHistCacheOrigG, 256, 0, 0, 0, 1024, ImVec2(256, 32)); ImGui::SameLine(); ImGui::Text(" "); ImGui::SameLine();
			ImGui::PlotHistogram("###hist3", gHistCacheOrigB, 256, 0, 0, 0, 1024, ImVec2(256, 32));
			ImGui::PlotHistogram("###hist4", gHistCacheProcR, 256, 0, 0, 0, 1024, ImVec2(256, 32)); ImGui::SameLine(); ImGui::Text(" "); ImGui::SameLine();
			ImGui::PlotHistogram("###hist5", gHistCacheProcG, 256, 0, 0, 0, 1024, ImVec2(256, 32)); ImGui::SameLine(); ImGui::Text(" "); ImGui::SameLine();
			ImGui::PlotHistogram("###hist6", gHistCacheProcB, 256, 0, 0, 0, 1024, ImVec2(256, 32));
			ImGui::PlotHistogram("###hist7", gHistCacheSpecR, 256, 0, 0, 0, 1024, ImVec2(256, 32)); ImGui::SameLine(); ImGui::Text(" "); ImGui::SameLine();
			ImGui::PlotHistogram("###hist8", gHistCacheSpecG, 256, 0, 0, 0, 1024, ImVec2(256, 32)); ImGui::SameLine(); ImGui::Text(" "); ImGui::SameLine();
			ImGui::PlotHistogram("###hist9", gHistCacheSpecB, 256, 0, 0, 0, 1024, ImVec2(256, 32));
		}
		ImGui::End();
	}
}
