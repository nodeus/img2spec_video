// autosave.h — workspace autosave state and path helper (M5).
// Included by main.cpp after video-mode/global path declarations.
#pragma once

// Autosave (M5): periodically write the workspace to img2spec_autosave.isw in
// the startup directory when settings changed; File -> Recover autosave loads it.
int gOptAutosave = 1;
static bool s_autosaveDirty = false;
static Uint32 s_autosaveLastTick = 0;
static const Uint32 kAutosaveIntervalMs = 60000;

static void autosave_path(char *out, size_t cap)
{
	// In video mode keep the workspace autosave next to the video so it
	// travels with the keyframe sidecar; image mode uses the config dir.
	if (gVideoMode && gVideoFilename[0])
		_snprintf(out, cap, "%s.autosave.isw", gVideoFilename);
	else
		_snprintf(out, cap, "%s" PATH_SEP "img2spec_autosave.isw",
			gUserConfigDir[0] ? gUserConfigDir : gStartupCwd);
}
