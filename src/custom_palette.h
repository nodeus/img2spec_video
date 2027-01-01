// custom_palette.h — custom device palette defaults, JSON export/import and
// reset helpers (P4). Extracted from main.cpp.
#pragma once

// ---------- Custom palette (P4) ----------
static int sDefaultSpeccyPalette[208];
static int sDefaultC64Palette[16];

static void palette_save_defaults()
{
	memcpy(sDefaultSpeccyPalette, gSpeccyPalette, sizeof(sDefaultSpeccyPalette));
	memcpy(sDefaultC64Palette, gC64Palette, sizeof(sDefaultC64Palette));
}

static void palette_get_info(int **arr, int *offset, int *count)
{
	if (gDeviceId >= 3)
	{
		*arr = gC64Palette;
		*offset = 0;
		*count = 16;
	}
	else
	{
		*arr = gSpeccyPalette;
		if (gDeviceId == 1) { *offset = 16; *count = 192; }
		else { *offset = 0; *count = 16; }
	}
}

static void palette_changed()
{
	gPaletteVersion++;
	gDirty = 1;
}

static void palette_reset_defaults()
{
	int *arr = 0; int offset = 0, count = 0;
	palette_get_info(&arr, &offset, &count);
	if (gDeviceId >= 3)
		memcpy(arr + offset, sDefaultC64Palette, sizeof(int) * 16);
	else if (gDeviceId == 1)
		memcpy(arr + offset, sDefaultSpeccyPalette + 16, sizeof(int) * 192);
	else
		memcpy(arr + offset, sDefaultSpeccyPalette, sizeof(int) * 16);
	palette_changed();
	ui_status_set(1, "Palette reset to defaults");
}

static void palette_export_json()
{
	int *arr = 0; int offset = 0, count = 0;
	palette_get_info(&arr, &offset, &count);
	const char *fn = saveDialog("Export palette",
		"Image Spectrumizer palette (*.json)\0*.json\0All Files (" ALL_FILES ")\0" ALL_FILES "\0\0", "json");
	if (!fn) return;
	JSON_Value *v = json_value_init_object();
	JSON_Object *o = json_value_get_object(v);
	json_object_dotset_string(o, "Palette.Device", gDevice->getname());
	json_object_dotset_number(o, "Palette.Count", count);
	JSON_Value *colorsVal = json_value_init_array();
	JSON_Array *colors = json_value_get_array(colorsVal);
	char hex[16];
	for (int i = 0; i < count; i++)
	{
		int w = arr[offset + i];
		snprintf(hex, sizeof(hex), "%02X%02X%02X", w & 0xff, (w >> 8) & 0xff, (w >> 16) & 0xff);
		JSON_Value *cv = json_value_init_string(hex);
		json_array_append_value(colors, cv);
	}
	json_object_set_value(o, "Palette.Colors", colorsVal);
	json_serialize_to_file_pretty(v, fn);
	json_value_free(v);
	ui_status_set(3, "Palette exported: %s", platform::path_basename(fn).c_str());
}

static void palette_import_json()
{
	const char *fn = openDialog("Import palette",
		"Image Spectrumizer palette (*.json)\0*.json\0All Files (" ALL_FILES ")\0" ALL_FILES "\0\0");
	if (!fn) return;
	JSON_Value *v = json_parse_file(fn);
	if (!v) { ui_status_set(2, "Invalid palette file"); return; }
	JSON_Object *o = json_value_get_object(v);
	int *arr = 0; int offset = 0, count = 0;
	palette_get_info(&arr, &offset, &count);
	JSON_Array *colors = o ? json_object_dotget_array(o, "Palette.Colors") : NULL;
	int n = colors ? (int)json_array_get_count(colors) : 0;
	if (!colors || n != count)
	{
		ui_status_set(2, "Palette size mismatch (expected %d colors)", count);
		json_value_free(v);
		return;
	}
	int applied = 0;
	for (int i = 0; i < count; i++)
	{
		const char *s = json_array_get_string(colors, (size_t)i);
		if (!s) continue;
		unsigned long rgb = strtoul(s, NULL, 16);
		int r = (int)((rgb >> 16) & 0xff);
		int g = (int)((rgb >> 8) & 0xff);
		int b = (int)(rgb & 0xff);
		arr[offset + i] = (int)(r | (g << 8) | (b << 16));
		applied++;
	}
	json_value_free(v);
	if (applied > 0)
	{
		palette_changed();
		ui_status_set(3, "Palette imported: %s (%d colors)", platform::path_basename(fn).c_str(), applied);
	}
}

#include "preview_async.h"
