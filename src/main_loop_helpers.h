// main_loop_helpers.h — periodic main-loop logic extracted from main.cpp:
// export queue, history, async preview submission, autosave, quit prompt and
// video playback/audio docking. Included before main().
#pragma once

static bool s_histSkipNextNote = false;

static void main_loop_export_tick()
{
	if (gVideoExportActive)
		poll_video_export();
	if (gExportQueueRunning && !gVideoExportActive && !gExportRunning)
	{
		if (!gExportQueue.empty())
		{
			ExportQueueJob job = gExportQueue.front();
			gExportQueue.erase(gExportQueue.begin());
			export_apply_job(job);
			export_clamp_range();
			start_video_export();
		}
		else
			gExportQueueRunning = false;
	}
}

static void main_loop_history_tick()
{
	// Undo/Redo history: record debounced edits from UI/menu changes.
	if (s_histSkipNextNote)
	{
		s_histSkipNextNote = false;
		history_set_baseline();
	}
	else if (gDirty && !(gVideoMode && gKeyframesLoaded))
	{
		history_note_change();
	}
	else if (gDirty)
	{
		// Keyframe mode: edits belong to the current keyframe, not history.
		s_histSkipNextNote = true;
	}
	if (s_histPending && SDL_GetTicks() - s_histLastEditTick >= kHistDebounceMs)
		history_commit_pending();
}

static void main_loop_dirty_preview(SDL_SysWMinfo &wminfo)
{
	if (gDirty)
	{
		bool asyncOk = (gOptAsyncPreview != 0) && gSourceImageData && gSourceImageX > 0 && gSourceImageY > 0 &&
			!gVideoExportActive && !gExportRunning;
		if (asyncOk)
		{
			preview_async_submit();
			gDirty = 0;
			gDirtyPic = 0;
		}
		else
		{
			Uint64 t0 = SDL_GetPerformanceCounter();
			process_image();
			gDevice->filter();
			gImageEpoch++;
			Uint64 t1 = SDL_GetPerformanceCounter();
			Uint64 freq = SDL_GetPerformanceFrequency();
			if (freq > 0)
				gLastProcessMs = (float)((double)(t1 - t0) * 1000.0 / (double)freq);

			update_texture(gTextureProc, gBitmapProc);
			update_texture(gTextureSpec, gBitmapSpec);

			gDirty = 0;
			gDirtyPic = 0;
		}

		apply_window_topmost(wminfo);
	}
}

static void main_loop_periodic()
{
	preview_async_poll();
	keyframe_thumbs_poll();

	// Debounced keyframe sidecar write: flush ~500ms after the last change (2.3)
	if (gKeyframesSidecarDirty && SDL_GetTicks() - gKeyframesSidecarLastChange >= 500)
		keyframe_flush_sidecar();

	// Periodic workspace autosave (M5)
	{
		Uint32 now = SDL_GetTicks();
		if (s_autosaveDirty && s_autosaveLastTick == 0)
			s_autosaveLastTick = now;
		if (gOptAutosave && s_autosaveDirty && !gVideoExportActive
			&& now - s_autosaveLastTick >= kAutosaveIntervalMs)
		{
			char ap[MAX_PATH];
			autosave_path(ap, sizeof(ap));
			if (saveworkspace_to(ap))
			{
				s_autosaveDirty = false;
				s_autosaveLastTick = 0;
			}
			else
				s_autosaveLastTick = now;
		}
	}
}

static void main_loop_unsaved_prompt(bool &done)
{
	// Unsaved changes prompt before quitting.
	if (s_quitRequested)
	{
		s_quitRequested = false;
		ImGui::OpenPopup("Unsaved changes##quit");
	}
	if (ImGui::BeginPopupModal("Unsaved changes##quit", NULL, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::TextUnformatted("The workspace has unsaved changes.");
		if (ImGui::Button("Save"))
		{
			saveworkspace();
			if (!s_workspaceDirty) { done = true; ImGui::CloseCurrentPopup(); }
		}
		ImGui::SameLine();
		if (ImGui::Button("Discard"))
		{
			done = true;
			ImGui::CloseCurrentPopup();
		}
		ImGui::SameLine();
		if (ImGui::Button("Cancel"))
			ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
	}
}

static void main_loop_video_tick()
{
	// Queue pending scrub request (outside ImGui render pass). The actual
	// ffmpeg decode runs on the FrameLoader worker thread; completed
	// frames are applied by poll_video_frame() without blocking the UI.
	if (gVideoPendingFrame >= 0)
	{
		int seekFrame = gVideoPendingFrame;
		request_video_frame(seekFrame);
		gVideoPendingFrame = -1;
		if (gVideoPlaying)
		{
			video_audio_restart_at(seekFrame);
			gAudioWasWant = gAudioShouldPlay;
		}
	}
	bool dirtyBeforePoll = (gDirty != 0);
	poll_video_frame();
	if (!dirtyBeforePoll && gDirty)
		s_histSkipNextNote = true;  // frame/keyframe apply, not a user edit

	// Video playback: auto-advance frames at the video's FPS. Only issue
	// the next request when the previous frame has arrived, so a slow
	// decode slows playback instead of flooding/skipping frames.
	if (gVideoMode && gVideoPlaying && !gVideoExportActive && !gExportRunning
		&& !gVideoRequestInFlight)
	{
		Uint32 now = SDL_GetTicks();
		Uint32 frameMs = (gVideoFps > 0.0) ? (Uint32)(1000.0 / gVideoFps) : 40;
		if (now - gVideoPlayLastTick >= frameMs)
		{
			gVideoPlayLastTick = now;
			int next = gVideoCurrentFrame + 1;
			int playEnd = (gVideoTotalFrames > 1) ? gVideoTotalFrames - 1 : 0;
			if (gVideoExportOut >= 0 && gVideoExportOut < gVideoTotalFrames)
				playEnd = gVideoExportOut;
			if (next <= playEnd)
				request_video_frame(next);
			else if (gOptVideoLoop)
			{
				int loopStart = (gVideoExportIn >= 0 && gVideoExportIn <= playEnd) ? gVideoExportIn : 0;
				request_video_frame(loopStart);
				video_audio_restart_at(loopStart);
				gAudioWasWant = gAudioShouldPlay;
			}
			else
				gVideoPlaying = false;
		}
	}

	video_audio_sync();
}
