// workspace_presets.h — workspace save/load and preset helpers.
// Extracted from main.cpp; included after autosave.h/history.h.
#pragma once

void loadworkspace(char *aFilename = nullptr)
{
	gDirty = 1;

    const char *FileName;

    if(aFilename)
        FileName = aFilename;
    else if ((FileName = openDialog("Load workspace",
                                    "Image Spectrumizer Workspace (*.isw)\0*.isw\0"
                                            "All Files (" ALL_FILES ")\0" ALL_FILES "\0\0")))
        {}

	if (FileName)
	{
		fprintf(stderr, "DIAG: loadworkspace() loading '%s'\n", FileName);

		JSON_Value *root_value = json_parse_file(FileName);
		if (root_value)
		{
			JSON_Object *root = json_value_get_object(root_value);
			fprintf(stderr, "DIAG: loadworkspace() JSON OK, magic=%s ver=%.0f\n",
				json_object_dotget_string(root, "About.Magic") ? json_object_dotget_string(root, "About.Magic") : "NULL",
				json_object_dotget_number(root, "About.Version"));
			if (_stricmp(json_object_dotget_string(root, "About.Magic"), "0x50534D49") == 0 &&
				json_object_dotget_number(root, "About.Version") == 4)
			{
#define READCONFIG(x) if (json_object_dotget_value(root, "Config." #x) != NULL) x = json_object_dotget_number(root, "Config." #x);
#pragma warning(disable:4244; disable:4800)
				READCONFIG(gWindowAbout);
				READCONFIG(gWindowAttribBitmap);
				READCONFIG(gWindowHelp);
				READCONFIG(gWindowHistograms);
				READCONFIG(gWindowCellInspector);
				READCONFIG(gWindowModifierPalette);
				READCONFIG(gWindowOptions);
				READCONFIG(gWindowZoomedOutput);
				READCONFIG(gWindowZoomedModified);
				READCONFIG(gWindowZoomedInput);
				READCONFIG(gOptShowOriginal);
				READCONFIG(gOptShowModified);
				READCONFIG(gOptShowResult);
				READCONFIG(gOptPreviewMode);
				READCONFIG(gOptScrubSkip);
				READCONFIG(gOptTheme);
				READCONFIG(gOptUiScale);
				READCONFIG(gOptAutosave);
				READCONFIG(gWindowKeyframes);
				READCONFIG(gWindowPalette);
				READCONFIG(gOptAsyncPreview);
				READCONFIG(gOptVideoMute);
				READCONFIG(gOptKeyEase);
				READCONFIG(gOptKeyAutoCapture);
				READCONFIG(gOptImagesDocked);
				READCONFIG(gOptTrackFile);
				READCONFIG(gOptTopmost);
				READCONFIG(gDeviceId);
#pragma warning(default:4244; default:4800)
#undef READCONFIG
				if (gDeviceId < 0 || gDeviceId > 4) gDeviceId = 0;
				deserialize_snapshot_from_json(root);
				history_reset();
				core::recent::add(FileName);
				s_workspaceDirty = false;
				ui_status_set(1, "Workspace loaded: %s", platform::path_basename(FileName).c_str());
				fprintf(stderr, "DIAG: loadworkspace() loaded, deviceId=%d\n", gDeviceId);
			}
			else
			{
				fprintf(stderr, "DIAG: loadworkspace() magic/version check failed\n");
			}
			json_value_free(root_value);
		}
		else
		{
			fprintf(stderr, "DIAG: loadworkspace() json_parse_file failed\n");
		}
	}
	else
	{
		fprintf(stderr, "DIAG: loadworkspace() FileName is NULL\n");
	}
}


bool saveworkspace_to(const char *FileName)
{
	if (!FileName || !FileName[0]) return false;
	JSON_Value *root_value = json_value_init_object();
	if (!root_value) return false;
	JSON_Object *root = json_value_get_object(root_value);
	json_object_dotset_string(root, "About.WhatIsThis", "Image Spectrumizer " VERSION " workspace file");
	json_object_dotset_string(root, "About.Magic", "0x50534D49");
	json_object_dotset_number(root, "About.Version", 4);

#define WRITECONFIG(x) json_object_dotset_number(root, "Config." #x, x);
	WRITECONFIG(gWindowAbout);
	WRITECONFIG(gWindowAttribBitmap);
	WRITECONFIG(gWindowHelp);
	WRITECONFIG(gWindowHistograms);
	WRITECONFIG(gWindowCellInspector);
	WRITECONFIG(gWindowModifierPalette);
	WRITECONFIG(gWindowOptions);
	WRITECONFIG(gWindowZoomedOutput);
	WRITECONFIG(gWindowZoomedModified);
	WRITECONFIG(gWindowZoomedInput);
	WRITECONFIG(gOptShowOriginal);
	WRITECONFIG(gOptShowModified);
	WRITECONFIG(gOptShowResult);
		WRITECONFIG(gOptPreviewMode);
		WRITECONFIG(gOptScrubSkip);
		WRITECONFIG(gOptTheme);
		WRITECONFIG(gOptUiScale);
		WRITECONFIG(gOptAutosave);
		WRITECONFIG(gWindowKeyframes);
		WRITECONFIG(gWindowPalette);
		WRITECONFIG(gOptAsyncPreview);
		WRITECONFIG(gOptVideoMute);
	WRITECONFIG(gOptKeyEase);
	WRITECONFIG(gOptKeyAutoCapture);
	WRITECONFIG(gOptImagesDocked);
	WRITECONFIG(gOptTrackFile);
	WRITECONFIG(gOptTopmost);
	WRITECONFIG(gDeviceId);
#undef WRITECONFIG

	build_applystack();
	serialize_snapshot_to_json(root);

	int rc = json_serialize_to_file_pretty(root_value, FileName);
	json_value_free(root_value);
	return rc == JSONSuccess;
}

void saveworkspace()
{
    const char *FileName;

	if ((FileName = saveDialog("Save workspace",
                               "Image Spectrumizer Workspace (*.isw)\0*.isw\0"
                                       "All Files (" ALL_FILES ")\0" ALL_FILES "\0\0",
                               "isw")))
	{
		if (saveworkspace_to(FileName))
		{
			s_workspaceDirty = false;
			ui_status_set(3, "Workspace saved");
		}
		else
			ui_status_set(2, "Failed to save workspace");
	}
	gDirty = 1;
	gDirtyPic = 1;
}

// Snapshots / presets (M4/M5): save and load Device + Stack only, without
// window layout or other Config settings. Same JSON schema as .isw/keyframe
// snapshots. Named presets live in <startup>/presets/*.json and are listed in
// the Modifiers panel.
void savepreset()
{
	const char *FileName = saveDialog("Save preset",
		"Image Spectrumizer preset (*.json)\0*.json\0"
		"All Files (" ALL_FILES ")\0" ALL_FILES "\0\0",
		"json");
	if (!FileName) return;
	JSON_Value *root_value = json_value_init_object();
	JSON_Object *root = json_value_get_object(root_value);
	json_object_dotset_string(root, "About.WhatIsThis", "Image Spectrumizer " VERSION " preset file");
	json_object_dotset_string(root, "About.Magic", "0x50534D49");
	json_object_dotset_number(root, "About.Version", 4);
	build_applystack();
	serialize_snapshot_to_json(root);
	json_serialize_to_file_pretty(root_value, FileName);
	json_value_free(root_value);
	fprintf(stderr, "DIAG: savepreset() wrote '%s'\n", FileName);
}

static bool preset_dir_path(std::string &dir)
{
	dir = platform::path_join(gUserConfigDir[0] ? gUserConfigDir : gStartupCwd, "presets");
	return true;
}

static bool loadpreset_file(const char *FileName);

void loadpreset()
{
	const char *FileName = openDialog("Load preset",
		"Image Spectrumizer preset (*.json)\0*.json\0"
		"All Files (" ALL_FILES ")\0" ALL_FILES "\0\0");
	if (!FileName) return;
	loadpreset_file(FileName);
}

static const char *kBuiltinStackOrderedBayer8 =
	"{\n"
	"    \"Item[0]\": {\n"
	"      \"Name\": \"OrderedDither\", \"Type\": 6, \"mEnabled\": 1,\n"
	"      \"mR_en\": 1, \"mG_en\": 1, \"mB_en\": 1,\n"
	"      \"mV\": 1.0, \"mXOfs\": 0, \"mYOfs\": 0, \"mMatrix\": 3, \"mSigma\": 0.0,\n"
	"      \"mCompare\": 1, \"mSeed\": 0, \"mVarStep\": 0, \"mGradSize\": 8,\n"
	"      \"mGradA\": 0.5, \"mGradB\": 0.5, \"mGradC\": 50.0\n"
	"    }\n"
	"  }";
static const char *kBuiltinStackMonoRiemersma =
	"{\n"
	"    \"Item[0]\": {\n"
	"      \"Name\": \"MonoDither\", \"Type\": 15, \"mEnabled\": 1,\n"
	"      \"mR_en\": 1, \"mG_en\": 1, \"mB_en\": 1,\n"
	"      \"mFamily\": 8, \"mSeed\": 0, \"mV\": 1.0, \"mInvert\": 0,\n"
	"      \"mMaskMode\": 0, \"mGamma\": 1, \"mRiemCurve\": 0, \"mRiemOrig\": 0\n"
	"    }\n"
	"  }";

static const char *gBuiltinPresets[][4] = {
	{ "ZX Spectrum default", "0", "ZXSpectrum", "{}" },
	{ "ZX 3x64", "1", "ZX3x64", "{}" },
	{ "C64 HiRes", "3", "C64Hires", "{}" },
	{ "ZX Ordered Bayer 8x8", "0", "ZXSpectrum", kBuiltinStackOrderedBayer8 },
	{ "ZX Mono Riemersma", "0", "ZXSpectrum", kBuiltinStackMonoRiemersma },
};

static void presets_ensure_builtin()
{
	std::string dir;
	preset_dir_path(dir);
	if (!platform::ensure_dir(dir)) return;
	for (size_t i = 0; i < sizeof(gBuiltinPresets) / sizeof(gBuiltinPresets[0]); i++)
	{
		std::string path = platform::path_join(dir, std::string(gBuiltinPresets[i][0]) + ".json");
		if (platform::file_exists(path)) continue;
		FILE *f = fopen(path.c_str(), "wb");
		if (!f) continue;
		fprintf(f,
			"{\n"
			"  \"About\": {\n"
			"    \"WhatIsThis\": \"Image Spectrumizer " VERSION " preset file\",\n"
			"    \"Magic\": \"0x50534D49\",\n"
			"    \"Version\": 4\n"
			"  },\n"
			"  \"Config\": { \"gDeviceId\": %s },\n"
			"  \"Device\": { \"Name\": \"%s\" },\n"
			"  \"Stack\": %s\n"
			"}\n", gBuiltinPresets[i][1], gBuiltinPresets[i][2], gBuiltinPresets[i][3]);
		fclose(f);
	}
}

extern bool gKeyframesLoaded;
extern int gVideoCurrentFrame;
static void keyframe_upsert(int frame);

static bool loadpreset_file(const char *FileName)
{
	if (!FileName) return false;
	JSON_Value *root_value = json_parse_file(FileName);
	if (!root_value)
	{
		fprintf(stderr, "DIAG: loadpreset() json_parse_file failed\n");
		ui_status_set(2, "Failed to load preset: %s", platform::path_basename(FileName).c_str());
		return false;
	}
	JSON_Object *root = json_value_get_object(root_value);
	const char *magic = root ? json_object_dotget_string(root, "About.Magic") : NULL;
	double ver = root ? json_object_dotget_number(root, "About.Version") : 0.0;
	bool ok = false;
	if (magic && strcmp(magic, "0x50534D49") == 0 && ver == 4)
	{
		deserialize_snapshot_from_json(root);
		gDirty = 1;
		gDirtyPic = 1;
		if (gVideoMode && gKeyframesLoaded)
		{
			if (gOptKeyAutoCapture)
				keyframe_upsert(gVideoCurrentFrame); // preset applies to current keyframe
		}
		else
			history_note_change();
		fprintf(stderr, "DIAG: loadpreset() loaded '%s'\n", FileName);
		ui_status_set(1, "Preset loaded: %s", platform::path_basename(FileName).c_str());
		ok = true;
	}
	else
	{
		fprintf(stderr, "DIAG: loadpreset() invalid preset file\n");
		ui_status_set(2, "Invalid preset file: %s", platform::path_basename(FileName).c_str());
	}
	json_value_free(root_value);
	return ok;
}

static void preset_list_names(std::vector<std::string> &names)
{
	names.clear();
	std::string dir;
	preset_dir_path(dir);
	std::error_code ec;
	std::filesystem::path root = std::filesystem::u8path(dir);
	if (!std::filesystem::is_directory(root, ec))
		return;
	for (std::filesystem::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec))
	{
		std::error_code entryEc;
		if (!it->is_regular_file(entryEc))
			continue;
		if (it->path().extension().string() != ".json")
			continue;
		names.push_back(it->path().stem().u8string());
	}
	std::sort(names.begin(), names.end(), [](const std::string &a, const std::string &b)
	{
		return _stricmp(a.c_str(), b.c_str()) < 0;
	});
}

static void preset_sanitize_name(const char *in, char *out, size_t cap)
{
	size_t j = 0;
	for (size_t i = 0; in && in[i] && j + 1 < cap; i++)
	{
		unsigned char c = (unsigned char)in[i];
		bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
			(c >= '0' && c <= '9') || c == '_' || c == '-' || c == ' ';
		out[j++] = ok ? (char)c : '_';
	}
	while (j > 0 && out[j - 1] == ' ') j--;
	out[j] = 0;
}

static bool preset_save_named(const char *name)
{
	char safe[64];
	preset_sanitize_name(name, safe, sizeof(safe));
	if (!safe[0]) return false;
	std::string dir;
	preset_dir_path(dir);
	if (!platform::ensure_dir(dir)) return false;
	std::string path = platform::path_join(dir, std::string(safe) + ".json");
	JSON_Value *root_value = json_value_init_object();
	if (!root_value) return false;
	JSON_Object *root = json_value_get_object(root_value);
	json_object_dotset_string(root, "About.WhatIsThis", "Image Spectrumizer " VERSION " preset file");
	json_object_dotset_string(root, "About.Magic", "0x50534D49");
	json_object_dotset_number(root, "About.Version", 4);
	build_applystack();
	serialize_snapshot_to_json(root);
	int rc = json_serialize_to_file_pretty(root_value, path.c_str());
	json_value_free(root_value);
	fprintf(stderr, "DIAG: preset_save_named() '%s' -> %s\n", safe, path.c_str());
	if (rc == JSONSuccess)
		ui_status_set(3, "Preset saved: %s", safe);
	else
		ui_status_set(2, "Failed to save preset: %s", safe);
	return rc == JSONSuccess;
}

char * mystrdup(char * aString)
{
	int len = 0;
	while (aString[len]) len++;
	char * data = new char[len + 1];
	memcpy(data, aString, len);
	data[len] = 0;
	return data;
}

unsigned int *loadscr(char *aFilename)
{
	unsigned int *data = (unsigned int *)stbi__malloc((192 * 256) * 4);
	unsigned char *t = new unsigned char[32 * 192 + 32 * 24];
	FILE * f = fopen(aFilename, "rb");
	fread(t, 1, 32*192+32*24, f);
	fclose(f);
	int i, j, c;
	for (i = 0, c = 0; i < 192; i++)
	{
		for (j = 0; j < 256; j++, c++)
		{
			int d = (t[SPEC_Y(i)*32 + (j / 8)] << (j & 7)) & 0x80;
			unsigned char a = t[32 * 192 + (i / 8) * 32 + j / 8];
			int idx = a;
			if (!d) idx >>= 3;
			idx &= 7;
			if (a & 0x40)
				idx |= 8;

			data[c] = gSpeccyPalette[idx] | 0xff000000;
		}
	}
	delete[] t;

	gDirty = 1;
	gDirtyPic = 1;

	return data;
}
