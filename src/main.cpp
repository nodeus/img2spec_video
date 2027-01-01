/*
 *	Copyright (c) 2015-2016 Jari Komppa, http://iki.fi/sol
 *
 *	This software is provided 'as-is', without any express or implied
 *	warranty. In no event will the authors be held liable for any damages
 *	arising from the use of this software.
 *
 *	Permission is granted to anyone to use this software for any purpose,
 *	including commercial applications, and to alter it and redistribute it
 *	freely, subject to the following restrictions:
 *
 *	1. The origin of this software must not be misrepresented; you must not
 *	claim that you wrote the original software. If you use this software
 *	in a product, an acknowledgement in the product documentation would be
 *	appreciated but is not required.
 *	2. Altered source versions must be plainly marked as such, and must not be
 *	misrepresented as being the original software.
 *	3. This notice may not be removed or altered from any source distribution.
 */

/*
Note that this is (largely) a quick hack, so the
code quality leaves a lot to be desired..
Still, if you find it useful, great!
*/

#ifdef _WIN32
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#define NOMINMAX
#endif

#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#else
#include <sys/stat.h>
#endif
#include "platform/common.h"

#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl2.h"
#include "imgui_internal.h"
#include "imgui_user.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <algorithm>
#include <string>
#include <vector>
#include <filesystem>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <SDL.h>
#include <SDL_syswm.h>
#include <SDL_opengl.h>

#include "platform/platform.h"
#include "platform/process.h"
#include "core/cli.h"
#include "core/convert.h"
#include "core/recent_files.h"

#include "parson/parson.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize.h"
#include "fast_resize.h"

#ifndef VERSION
#define VERSION "5.9"
#endif
#ifndef PACKAGE_VERSION
#define PACKAGE_VERSION "5.9.8"
#endif

#define SERIALIZE(x) json_object_dotset_number(root, #x, x);
#define DESERIALIZE(x) if (json_object_dotget_value(root, #x) != NULL) x = json_object_dotget_number(root, #x);


// Custom palette (P4): incremented on any palette edit so lookup caches and
// precomputed palette tables are rebuilt.
unsigned int gPaletteVersion = 0;
// Incremented whenever source pixels change (per-thread for pipe workers).
thread_local unsigned long long gSourceVersion = 0;
// Main (GUI/OpenGL) thread id: worker threads must not touch GL textures.
static std::thread::id gMainThreadId;
int gOptAsyncPreview = 1; // async GUI preview worker (Options)

// ---------- Per-thread processing context (P2 refactor) ----------
// All state touched while processing a frame lives here. The main thread uses
// gMainProcContext; future --pipe workers allocate their own ProcContext and
// set the thread-local gProcCtx, so frames can be processed in parallel
// without touching the UI globals.
class Device;
class Modifier;
struct ProcContext
{
	Device *device = 0;
	Modifier *modifierRoot = 0;
	Modifier *modifierApplyStack = 0;
	char *sourceImageName = 0;
	unsigned int *sourceImageData = 0;
	int sourceImageX = 0, sourceImageY = 0;
	int dirty = 1;
	int dirtyPic = 0;
	unsigned int bitmapOrig[1024 * 512] = {};
	unsigned int bitmapProc[1024 * 512] = {};
	unsigned int bitmapSpec[1024 * 512] = {};
	float bitmapProcFloat[1024 * 512 * 3] = {};
};
static ProcContext gMainProcContext;
thread_local ProcContext *gProcCtx = &gMainProcContext;

#define gDevice (gProcCtx->device)
#define gModifierRoot (gProcCtx->modifierRoot)
#define gModifierApplyStack (gProcCtx->modifierApplyStack)
#define gSourceImageName (gProcCtx->sourceImageName)
#define gSourceImageData (gProcCtx->sourceImageData)
#define gSourceImageX (gProcCtx->sourceImageX)
#define gSourceImageY (gProcCtx->sourceImageY)
#define gDirty (gProcCtx->dirty)
#define gDirtyPic (gProcCtx->dirtyPic)
#define gBitmapOrig (gProcCtx->bitmapOrig)
#define gBitmapProc (gProcCtx->bitmapProc)
#define gBitmapSpec (gProcCtx->bitmapSpec)
#define gBitmapProcFloat (gProcCtx->bitmapProcFloat)

int gSourceImageDate = 0;

int float_to_color(float aR, float aG, float aB);
void bitmap_to_float(unsigned int *aBitmap);
void update_texture(GLuint aTexture, unsigned int *aBitmap);


// used to avoid id collisions in ImGui
int gUniqueValueCounter = 0;

bool gWindowZoomedOutput = false;
bool gWindowZoomedInput = false;
bool gWindowZoomedModified = false;
bool gWindowAttribBitmap = false;
bool gWindowHistograms = false;
bool gWindowCellInspector = false;
int gHoverCellX = -1;
int gHoverCellY = -1;
int gHoverView = -1;
bool gWindowOptions = false;
bool gWindowModifierPalette = false;
bool gWindowAbout = false;
bool gWindowHelp = false;
bool gOptShowOriginal = true;
bool gOptShowModified = true;
bool gOptShowResult = true;
int gOptPreviewMode = 0; // 0 All, 1 Original, 2 Modified, 3 Result, 4 A/B split
float gOptSplitPos = 0.5f; // A/B split divider (0..1)
int gOptScrubSkip = 1;   // video scrub refresh every N-th frame (1 = every frame)
int gOptTheme = 0;       // 0 Classic, 1 Dark, 2 Light
float gOptUiScale = 1.0f; // UI + font scale for HiDPI (0.75 .. 2.0)
int gOptKeyEase = 0;     // 0 linear, 1 smoothstep ease-in-out
bool gOptKeyAutoCapture = false; // default off: keyframes only via Add/Update key buttons
bool gWindowKeyframes = false;
bool gWindowPalette = false;
float gLastProcessMs = 0.0f;
unsigned int gImageEpoch = 0; // incremented after filter() for texture caches
bool gOptImagesDocked = true;
int gOptTopmost = 0;
int gOptZoom = 2;
int gOptZoomStyle = 0;
int gOptTrackFile = 1;
int gDeviceId = 0;
char gStartupCwd[MAX_PATH] = "";
char gUserConfigDir[MAX_PATH] = "";
// Transient status message shown in the main menu bar (M5/P0.4): kind 1=info,
// 2=error, 3=success. Message expires after a few seconds.
static char gUiStatus[256] = "";
static int gUiStatusKind = 0;
static Uint32 gUiStatusUntil = 0;
static bool s_workspaceDirty = false;
static bool s_quitRequested = false;

static void ui_status_set(int kind, const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	std::vsnprintf(gUiStatus, sizeof(gUiStatus), fmt, args);
	va_end(args);
	gUiStatus[sizeof(gUiStatus) - 1] = 0;
	gUiStatusKind = kind;
	gUiStatusUntil = SDL_GetTicks() + 4000;
}

// Видео-режим
bool gVideoMode = false;
char gVideoFilename[1024] = "";
double gVideoDuration = 0.0;
double gVideoFps = 25.0;
int gVideoFpsNum = 25000;
int gVideoFpsDen = 1000;
int gVideoTotalFrames = 0;
int gVideoCurrentFrame = 0;
int gVideoWidth = 0;
int gVideoHeight = 0;
bool gVideoPlaying = false;
bool gOptVideoLoop = false;
bool gOptVideoMute = false;
Uint32 gVideoPlayLastTick = 0;
bool gWindowExport = false;
bool gVideoExportActive = false;
float gVideoExportProgress = 0.0f;
int gOptExportScale = 8;
int gOptExportEncoder = 0;
int gOptExportQuality = 17;
int gOptExportFormat = 0;  // 0=mp4, 1=mkv, 2=gif
char gOptExportFilename[1024] = "";
char gOptExportExtraParams[1024] = "";
int gOptExportLoglevel = 0;  // 0=info, 1=error, 2=warning, 3=verbose, 4=debug
bool gOptExportCleanup = true;
bool gOptExportDumpScr = false;  // save per-frame raw dump to temp/scr
bool gOptExportDumpPng = false;  // save per-frame .png to temp/png
int gVideoExportIn = 0;   // first frame to export (inclusive)
int gVideoExportOut = 0;  // last frame to export (inclusive)

// Export queue (P4): jobs captured from the Export window settings, run
// sequentially through start_video_export().
#include "export_queue.h"
int gTimelineDragSide = 0;  // RMB-dragged export marker on timeline: 1=In, 2=Out

static const char *export_format_ext()
{
	switch (gOptExportFormat)
	{
		case 1: return "mkv";
		case 2: return "gif";
		default: return "mp4";
	}
}

// Build default output filename from the loaded video basename:
// "<base>_spmz.<ext>" where ext follows gOptExportFormat. Basename only (CWD).
static void export_set_default_filename()
{
	const char *base = strrchr(gVideoFilename, '\\');
	if (!base) base = strrchr(gVideoFilename, '/');
	if (base) base++; else base = gVideoFilename;
	_snprintf(gOptExportFilename, sizeof(gOptExportFilename) - 12, "%s", base);
	char *dot = strrchr(gOptExportFilename, '.');
	if (dot) *dot = 0;
	strcat(gOptExportFilename, "_spmz.");
	strcat(gOptExportFilename, export_format_ext());
}

// Keep export range valid against the loaded video length.
static void export_clamp_range()
{
	if (gVideoTotalFrames > 1)
	{
		if (gVideoExportIn < 0) gVideoExportIn = 0;
		if (gVideoExportOut < 0) gVideoExportOut = 0;
		if (gVideoExportIn >= gVideoTotalFrames) gVideoExportIn = gVideoTotalFrames - 1;
		if (gVideoExportOut >= gVideoTotalFrames) gVideoExportOut = gVideoTotalFrames - 1;
		if (gVideoExportIn > gVideoExportOut) gVideoExportIn = gVideoExportOut;
	}
	else
	{
		gVideoExportIn = 0;
		gVideoExportOut = 0;
	}
}

int gVideoPendingFrame = -1;  // frame to load after ImGui::Render()
bool gKeyframesSidecarDirty = false;     // sidecar needs a disk write (debounced, 2.3)
Uint32 gKeyframesSidecarLastChange = 0;  // SDL_GetTicks() of the last mark

int gPipeWidth = 0;   // --width for --pipe mode
int gPipeHeight = 0;  // --height for --pipe mode
int gPipeWorkers = 1; // --pipe-workers N (P2 multithreaded pipe)
char gPipeKeysPath[MAX_PATH] = "";  // --keys for --pipe mode
char gPipeDumpScrDir[MAX_PATH] = "";  // --dump-scr dir for --pipe mode
char gPipeDumpPngDir[MAX_PATH] = "";  // --dump-png dir for --pipe mode

// Texture handles
GLuint gTextureOrig, gTextureProc, gTextureSpec, gTextureAttr, gTextureAttr2, gTextureBitm;
bool gGlTextureReady = false;  // true only after GUI initializes SDL/OpenGL

// Bitmaps for the textures (gBitmapOrig/Proc/Spec and gBitmapProcFloat live
// in ProcContext above)
unsigned int gBitmapAttr[1024 * 512];
unsigned int gBitmapAttr2[1024 * 512];
unsigned int gBitmapBitm[1024 * 512];

// Histogram arrays
float gHistogramR[256];
float gHistogramG[256];
float gHistogramB[256];

// Cached histograms (2.5): recomputed once per processed image, not every frame
thread_local bool gHistCacheValid = false;
float gHistCacheOrigR[256], gHistCacheOrigG[256], gHistCacheOrigB[256];
float gHistCacheProcR[256], gHistCacheProcG[256], gHistCacheProcB[256];
float gHistCacheSpecR[256], gHistCacheSpecG[256], gHistCacheSpecB[256];

class Modifier;
// Modifier stack lives in ProcContext (gModifierRoot / gModifierApplyStack).

enum MODIFIERS
{
	MOD_SCALEPOS = 1,
	MOD_RGB,
	MOD_YIQ,
	MOD_HSV,
	MOD_NOISE,
	MOD_ORDEREDDITHER,
	MOD_ERRORDIFFUSION,
	MOD_CONTRAST,
	MOD_BLUR,
	MOD_EDGE,
	MOD_MINMAX,
	MOD_QUANTIZE,
	MOD_SUPERBLACK,
	MOD_CURVE,
	MOD_MONODITHER
};

#include "device.h"
#include "imgui_utils.h"
#include "modifier.h"

#include "zxspectrumdevice.h"
#include "zx3x64device.h"
#include "zxhalftiledevice.h"
#include "c64hiresdevice.h"
#include "c64multicolordevice.h"

#include "dither_bridge.h"

#include "scaleposmodifier.h"
#include "rgbmodifier.h"
#include "yiqmodifier.h"
#include "hsvmodifier.h"
#include "noisemodifier.h"
#include "blurmodifier.h"
#include "edgemodifier.h"
#include "quantizemodifier.h"
#include "minmaxmodifier.h"
#include "ordereddithermodifier.h"
#include "errordiffusiondithermodifier.h"
#include "contrastmodifier.h"
#include "superblackmodifier.h"
#include "curvemodifier.h"
#include "monodithermodifier.h"

void update_texture(GLuint aTexture, unsigned int *aBitmap)
{
	// One-shot CLI and pipe mode do not create an OpenGL context; texture
	// uploads are a GUI-only concern. Worker threads must never call GL.
	if (!gGlTextureReady || std::this_thread::get_id() != gMainThreadId)
		return;
	glBindTexture(GL_TEXTURE_2D, aTexture);
	//glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1024, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*)aBitmap);
	glTexSubImage2D(
		GL_TEXTURE_2D,			// target
		0,						// level
		0,						// xofs
		0,						// yofs
		gDevice->mXRes,			// width
		gDevice->mYRes,			// height
		GL_RGBA,				// format
		GL_UNSIGNED_BYTE,		// type
		(GLvoid*)aBitmap);		// data
}

void bitmap_to_float(unsigned int *aBitmap)
{
	core::bitmap_to_float(gDevice->mXRes * gDevice->mYRes, aBitmap, gBitmapProcFloat);
}

int float_to_color(float aR, float aG, float aB)
{
	return core::float_to_color(aR, aG, aB);
}

void float_to_bitmap()
{
	core::float_to_bitmap(gDevice->mXRes * gDevice->mYRes, gBitmapProcFloat, gBitmapProc);
}

#include "modifier_ui.h"

void build_applystack()
{
	gModifierApplyStack = gModifierRoot;
	if (gModifierApplyStack)
	{
		gModifierApplyStack->mApplyNext = 0;

		Modifier *walker = gModifierRoot->mNext;
		while (walker)
		{
			walker->mApplyNext = gModifierApplyStack;
			gModifierApplyStack = walker;
			walker = walker->mNext;
		}
	}
}

void process_image()
{
	build_applystack();

	// Skip the initial conversion when an enabled ScalePos is present and will
	// overwrite the float buffer anyway by resampling from gSourceImageData (1.2).
	// Otherwise the conversion result is the base for all other modifiers.
	bool scalePosWillRun = false;
	Modifier *probe = gModifierApplyStack;
	while (probe)
	{
		if (probe->mEnabled && probe->gettype() == MOD_SCALEPOS)
		{
			scalePosWillRun = true;
			break;
		}
		probe = probe->mApplyNext;
	}
	if (!scalePosWillRun || !gDirtyPic || !gSourceImageData)
		bitmap_to_float(gBitmapOrig);

	// ScalePos must be applied FIRST: it resamples from gSourceImageData into
	// gBitmapOrig and calls bitmap_to_float, resetting all float data.
	// All other modifiers work on that resampled base.
	Modifier *walker = gModifierApplyStack;
	while (walker)
	{
		if (walker->mEnabled && walker->gettype() == MOD_SCALEPOS)
		{
			walker->process();
			break;
		}
		walker = walker->mApplyNext;
	}

	// All other modifiers
	walker = gModifierApplyStack;
	while (walker)
	{
		if (walker->mEnabled && walker->gettype() != MOD_SCALEPOS)
			walker->process();
		walker = walker->mApplyNext;
	}

	float_to_bitmap();

	gHistCacheValid = false; // histogram window recomputes on demand (2.5)
}


int mix(int a, int b)
{
	return core::mix_color(a, b);
}


void calc_histogram(unsigned int *src)
{
	int i;
	for (i = 0; i < 256; i++)
	{
		gHistogramR[i] = 0;
		gHistogramG[i] = 0;
		gHistogramB[i] = 0;
	}
	for (i = 0; i < gDevice->mYRes * gDevice->mXRes; i++)
	{
		gHistogramR[(src[i] >> 0) & 0xff]++;
		gHistogramG[(src[i] >> 8) & 0xff]++;
		gHistogramB[(src[i] >> 16) & 0xff]++;
	}
}

static void histogram_to_cache(float *dR, float *dG, float *dB)
{
	memcpy(dR, gHistogramR, sizeof(gHistogramR));
	memcpy(dG, gHistogramG, sizeof(gHistogramG));
	memcpy(dB, gHistogramB, sizeof(gHistogramB));
}

// Should probably add to the end of the list instead of beginning..
void addModifier(Modifier *aNewModifier)
{
	aNewModifier->mNext = gModifierRoot;
	gModifierRoot = aNewModifier;
	gDirty = 1;
}

// Free all modifiers in the stack
void clear_modifiers()
{
	Modifier *walker = gModifierRoot;
	while (walker)
	{
		Modifier *last = walker;
		walker = walker->mNext;
		delete last;
	}
	gModifierRoot = 0;
}

// Serialize Device + Stack into a JSON object (no Config/About — for snapshots)
void serialize_snapshot_to_json(JSON_Object *root)
{
	json_object_dotset_number(root, "Config.gDeviceId", gDeviceId);
	json_object_dotset_string(root, "Device.Name", gDevice->getname());
	gDevice->writeOptions(root);

	Modifier *walker = gModifierApplyStack;
	int number = 0;
	while (walker)
	{
		char path[256], temp[256];
		sprintf(path, "Stack.Item[%d]", number);
		sprintf(temp, "%s.Name", path);
		json_object_dotset_string(root, temp, walker->getname());
		sprintf(temp, "%s.Type", path);
		json_object_dotset_number(root, temp, walker->gettype());
		JSON_Object *item = json_object_dotget_object(root, path);
		walker->serialize_common(item);
		walker->serialize(item);
		walker = walker->mApplyNext;
		number++;
	}
}

// Deserialize Device + Stack from a JSON object (clears existing state)
void deserialize_snapshot_from_json(JSON_Object *root)
{
	// Device
	int deviceId = (int)json_object_dotget_number(root, "Config.gDeviceId");
	if (deviceId < 0 || deviceId > 4)
		deviceId = 0;
	if (json_object_dotget_value(root, "Device.Name") != NULL)
	{
		delete gDevice;
		gDevice = 0;
		switch (deviceId)
		{
		case 0: gDevice = new ZXSpectrumDevice; break;
		case 1: gDevice = new ZX3x64Device; break;
		case 2: gDevice = new ZXHalfTileDevice; break;
		case 3: gDevice = new C64HiresDevice; break;
		case 4: gDevice = new C64MulticolorDevice; break;
		default: gDevice = new ZXSpectrumDevice; break;
		}
		gDevice->readOptions(root);
		gDeviceId = deviceId;
	}

	// Stack
	clear_modifiers();
	int number = 0;
	char path[256];
	sprintf(path, "Stack.Item[%d]", number);
	JSON_Object *item = json_object_dotget_object(root, path);

	while (item)
	{
		int m;
		if (json_object_get_value(item, "Type"))
		{
			m = (int)json_object_get_number(item, "Type");
			Modifier *n = 0;
			switch (m)
			{
			case MOD_SCALEPOS: n = new ScalePosModifier; break;
			case MOD_RGB: n = new RGBModifier; break;
			case MOD_YIQ: n = new YIQModifier; break;
			case MOD_HSV: n = new HSVModifier; break;
			case MOD_NOISE: n = new NoiseModifier; break;
			case MOD_ORDEREDDITHER: n = new OrderedDitherModifier; break;
			case MOD_ERRORDIFFUSION: n = new ErrorDiffusionDitherModifier; break;
			case MOD_CONTRAST: n = new ContrastModifier; break;
			case MOD_BLUR: n = new BlurModifier; break;
			case MOD_EDGE: n = new EdgeModifier; break;
			case MOD_MINMAX: n = new MinmaxModifier; break;
			case MOD_QUANTIZE: n = new QuantizeModifier; break;
		case MOD_SUPERBLACK: n = new SuperblackModifier; break;
		case MOD_CURVE: n = new CurveModifier; break;
		case MOD_MONODITHER: n = new MonoDitherModifier; break;
			default:
				number++;
				sprintf(path, "Stack.Item[%d]", number);
				item = json_object_dotget_object(root, path);
				continue;
			}
			addModifier(n);
			n->deserialize_common(item);
			n->deserialize(item);
		}
		number++;
		sprintf(path, "Stack.Item[%d]", number);
		item = json_object_dotget_object(root, path);
	}
}

#include "autosave.h"
#include "history.h"

#include "workspace_presets.h"

bool loadimg(char *aFilename = nullptr)
{
    const char *FileName;

    if(aFilename)
        FileName = aFilename;
    else if ((FileName = openDialog("Load image",
                                    "All supported types\0*.png;*.jpg;*.jpeg;*.tga;*.bmp;*.psd;*.gif;*.hdr;*.pic;*.pnm;*.scr\0"
                                            "PNG (*.png)\0*.png\0"
                                            "JPG (*.jpg)\0*.jpg;*.jpeg\0"
                                            "TGA (*.tga)\0*.tga\0"
                                            "BMP (*.bmp)\0*.bmp\0"
                                            "PSD (*.psd)\0*.psd\0"
                                            "GIF (*.gif)\0*.gif\0"
                                            "HDR (*.hdr)\0*.hdr\0"
                                            "PIC (*.pic)\0*.pic\0"
                                            "PNM (*.pnm)\0*.pnm\0"
                                            "SCR (*.scr)\0*.scr\0"
                                            "All Files (" ALL_FILES ")\0" ALL_FILES "\0\0")))
        {}

	if (FileName)
	{
		FILE *f = fopen(FileName, "rb");
		if (!f)
			return false;
		fseek(f, 0, SEEK_END);
		int len = ftell(f);
		fclose(f);

		// gSourceImageName may be the same pointer as aFilename, so freeing it first
		// and then trying to duplicate it to itself might... well..
		char *name = mystrdup((char *)FileName);
		int n, iters = 0, x, y;
		unsigned int *data = 0;
		while (data == 0 && iters < 16)
		{
			data = (unsigned int*)stbi_load(name, &x, &y, &n, 4);
			if (data == 0)
				platform::sleep_ms(20);
			iters++;
		}

		if (data == 0)
		{
			if (len == (32 * 192 + 32 * 24))
			{
				data = loadscr(name);
				x = 256;
				y = 192;
			}
			else
			{
				delete[] name;
				return false;
			}
		}

		gSourceImageX = x;
		gSourceImageY = y;

		if (gSourceImageName)
			delete[] gSourceImageName;
		gSourceImageName = name;
		if (gSourceImageData)
			stbi_image_free(gSourceImageData);
		gSourceImageData = data;
		gSourceVersion++;


		int i, j;
		for (i = 0; i < gDevice->mYRes; i++)
		{
			for (j = 0; j < gDevice->mXRes; j++)
			{
				int pix = 0xff000000;
				if (j < gSourceImageX && i < gSourceImageY)
					pix = gSourceImageData[i * gSourceImageX + j] | 0xff000000;
				gBitmapOrig[i * gDevice->mXRes + j] = pix;
			}
		}

		update_texture(gTextureOrig, gBitmapOrig);
		
		gSourceImageDate = getFileDate(gSourceImageName);
		core::recent::add(gSourceImageName);
		gDirty = 1;
		gDirtyPic = 1;
		return true;
	}
	gDirty = 1;
	gDirtyPic = 1;
	return false;
}

void generateimg()
{
	int x, y;
	float re0 = -0.7f;
	float im0 = 0.27f;

	for (x = 0; x < gDevice->mXRes; x++)
	{
		for (y = 0; y < gDevice->mYRes; y++)
		{
			float re2 = 1.5f * (x - gDevice->mXRes / 2) / (0.5f * gDevice->mXRes);
			float im2 = (y - gDevice->mYRes / 2) / (0.5f * gDevice->mYRes);
			int iter = 0;
			while (iter < 100)
			{
				iter++;

				float re1 = re2;
				float im1 = im2;

				re2 = re1 * re1 - im1 * im1 + re0;
				im2 = 2 * re1 * im1 + im0;

				if ((re2 * re2 + im2 * im2) > 4) break;
			}
			gBitmapOrig[y * gDevice->mXRes + x] = 0xff000000 | ((iter == 100) ? 0 : ((int)(sin(iter * 0.179) * 120 + 120) << 16) | ((int)(sin(iter * 0.13) * 120 + 120) << 8) | ((int)(sin(iter * 0.1) * 120 + 120) << 0));
		}
	}

	// Keep the generated image as the source image for modifiers that
	// resample from gSourceImageData (ScalePos), matching the loaded-image
	// path. Without this Scale/Position had no effect on the startup fractal.
	if (!gSourceImageData || gSourceImageX != gDevice->mXRes || gSourceImageY != gDevice->mYRes)
	{
		if (gSourceImageData)
			stbi_image_free(gSourceImageData);
		gSourceImageData = (unsigned int *)malloc((size_t)gDevice->mXRes * (size_t)gDevice->mYRes * 4);
	}
	gSourceImageX = gDevice->mXRes;
	gSourceImageY = gDevice->mYRes;
	if (gSourceImageData)
	{
		memcpy(gSourceImageData, gBitmapOrig, (size_t)gDevice->mXRes * (size_t)gDevice->mYRes * 4);
		gSourceVersion++;
	}

	update_texture(gTextureOrig, gBitmapOrig);
	gDirty = 1;
	gDirtyPic = 1;

}


void savepng(char *aFilename = nullptr)
{
    const char *FileName;

    if(aFilename)
        FileName = aFilename;
    else if ((FileName = saveDialog("Save png",
                        "PNG (*.png)\0*.png\0"
                        "All Files (" ALL_FILES ")\0" ALL_FILES "\0\0",
                        "png")))
        {}

	if (FileName)
	{
		stbi_write_png(FileName, gDevice->mXRes, gDevice->mYRes, 4, gBitmapSpec, gDevice->mXRes * 4);
	}
}


void savescr(char *aFilename = nullptr)
{
    const char *FileName;

    if(aFilename)
        FileName = aFilename;
    else if ((FileName = saveDialog("Save scr",
                                    "scr (*.scr)\0*.scr\0"
                                    "All Files (" ALL_FILES ")\0" ALL_FILES "\0\0",
                                    "scr")))
        {}

    if (FileName)
    {
        FILE * f = fopen(FileName, "wb");
        gDevice->savescr(f);
        fclose(f);
    }
}

void saveh(char *aFilename = 0)
{
    const char *FileName;

    if(aFilename)
        FileName = aFilename;
    else if ((FileName = saveDialog("Save h",
                                    "C header (*.h)\0*.h\0"
                                            "All Files (" ALL_FILES ")\0" ALL_FILES "\0\0",
                                    "h")))
        {}

    if (FileName)
    {
        FILE * f = fopen(FileName, "w");
        gDevice->saveh(f);
        fclose(f);
    }
}


void saveinc(char *aFilename = 0)
{
    const char *FileName;

    if(aFilename)
        FileName = aFilename;
    else if ((FileName = saveDialog("Save inc",
                                    "inc (*.inc)\0*.inc\0"
                                            "All Files (" ALL_FILES ")\0" ALL_FILES "\0\0",
                                    "inc")))
        {}

    if (FileName)
    {
        FILE * f = fopen(FileName, "w");
        gDevice->saveinc(f);
        fclose(f);
    }
}


/*

void calccrap()
{
	FILE * f = fopen("test.h", "w");
	int i, j;
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			fprintf(f, "0x%06x,\n", mix(gSpeccyPalette[i], gSpeccyPalette[j]));
		}
	}
	fprintf(f, "\n");
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			fprintf(f, "0x%06x,\n", mix(gSpeccyPalette[i], gSpeccyPalette[j + 8]));
		}
	}
	fprintf(f, "\n");
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			fprintf(f, "0x%06x,\n", mix(gSpeccyPalette[i + 8], gSpeccyPalette[j + 8]));
		}
	}
	fclose(f);
	exit(0);
}

void measurecrap()
{
	int x, y, n;
	unsigned char *data = stbi_load("grid.png", &x, &y, &n, 4);
	FILE * f = fopen("test.h", "w");
	int i, j, k, l;
	for (i = 0; i < 12; i++)
	{
		for (j = 0; j < 16; j++)
		{
			float r = 0, g = 0, b = 0;
			for (k = 1; k < y/12-2; k++)
			{
				for (l = 1; l < x/16-2; l++)
				{
					r += (float)data[((i * (y / 12) + k)*x + j*(x / 16) + l) * 4 + 2] / (((y / 12)-2) * ((x / 16)-2));
					g += (float)data[((i * (y / 12) + k)*x + j*(x / 16) + l) * 4 + 1] / (((y / 12)-2) * ((x / 16)-2));
					b += (float)data[((i * (y / 12) + k)*x + j*(x / 16) + l) * 4 + 0] / (((y / 12)-2) * ((x / 16)-2));
				}
			}
			int color = ((int)floor(r * 1) << 16) | ((int)floor(g * 1) << 8) | ((int)floor(b * 1) << 0);
			fprintf(f, "0x%06x, // %d\n", color, i * 16 + j);
		}
	}
	fclose(f);
	exit(0);
}
*/

// Forward declarations for keyframe functions (defined after load_video)
static void keyframe_clear();
static void keyframe_load_sidecar();
static void keyframe_apply(int frame);
static void keyframe_save_sidecar();
static void keyframe_flush_sidecar();

#include "keyframemanager.h"

#include "videopipeline.h"
#include "keyframes_ui.h"

int pipe_mode = 0;

#include "exportmanager.h"
#include "export_ui.h"
#include "image_panel_ui.h"

#include "pipe_loop.h"

static void update_hover_cell_from_item(int view)
{
	if (!gDevice) return;
	ImVec2 mn = ImGui::GetItemRectMin();
	ImVec2 mx = ImGui::GetItemRectMax();
	ImVec2 mp = ImGui::GetMousePos();
	float w = mx.x - mn.x, h = mx.y - mn.y;
	if (w <= 0.0f || h <= 0.0f) return;
	int px = (int)((mp.x - mn.x) / w * (float)gDevice->mXRes);
	int py = (int)((mp.y - mn.y) / h * (float)gDevice->mYRes);
	if (px < 0) px = 0;
	if (px >= gDevice->mXRes) px = gDevice->mXRes - 1;
	if (py < 0) py = 0;
	if (py >= gDevice->mYRes) py = gDevice->mYRes - 1;
	int cellht = gDevice->cell_height();
	if (cellht < 1) cellht = 8;
	gHoverCellX = px / 8;
	gHoverCellY = py / cellht;
	gHoverView = view;
}

// True when the live Device+Stack state differs from the keyframe at frame.
static bool keyframe_live_differs_from_key(int frame)
{
	int idx = keyframe_find_exact(frame);
	if (idx < 0 || !gKeyframes[idx].snapshot) return false;
	build_applystack();
	JSON_Value *live = json_value_init_object();
	if (!live) return false;
	serialize_snapshot_to_json(json_value_get_object(live));
	int eq = json_value_equals(live, gKeyframes[idx].snapshot);
	json_value_free(live);
	return eq == 0;
}

#include "custom_palette.h"

#include "ui_chrome.h"

#include "batch_cli.h"



#include "selftests.h"

int main(int aParamc, char**aParams)
{
	SDL_SysWMinfo wminfo;

	gMainThreadId = std::this_thread::get_id();
	GetCurrentDirectoryA(MAX_PATH, gStartupCwd);
	{
		std::string cfg = platform::user_config_dir();
		_snprintf(gUserConfigDir, sizeof(gUserConfigDir), "%s", cfg.c_str());
	}
	presets_ensure_builtin();
	core::recent::set_config_dir(gUserConfigDir[0] ? gUserConfigDir : gStartupCwd);
	core::recent::load();
	palette_save_defaults();

	// --version / --help: no GUI or SDL needed.
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (!aParams[ai]) continue;
		if (strcmp(aParams[ai], "--version") == 0)
		{
			printf("img2spec_video %s\n", PACKAGE_VERSION);
			return 0;
		}
		if (strcmp(aParams[ai], "--help") == 0)
		{
			printf("img2spec_video %s\n\n", PACKAGE_VERSION);
			printf("Usage: img2spec_video [input image] [workspace.isw] [options]\n\n");
			printf("One-shot export:\n");
			printf("  -p <file>   save PNG\n  -h <file>   save C header\n  -i <file>   save assembler include\n  -s <file>   save raw device dump\n");
			printf("Video/pipe mode:\n");
			printf("  --pipe --width W --height H   process raw RGB24 frames from stdin -> RGBA stdout\n");
			printf("  --pipe-workers N              parallel frame workers for --pipe (default 1)\n");
			printf("  --keys <file>                 keyframes JSON for per-frame switching\n");
			printf("  --interpolate                 interpolate modifier params between keyframes\n");
			printf("  --dump-scr <dir>              save each processed frame as raw dump\n");
			printf("  --dump-png <dir>              save each processed frame as PNG\n");
			printf("Presets/batch:\n");
			printf("  --preset <file>               apply preset JSON (Device + Stack snapshot)\n");
			printf("  --batch <in-dir> <out-dir>    convert all images in folder\n");
			printf("  --batch-format png|scr|h|inc  batch output format (default png)\n");
			printf("  --batch-recursive             recurse into subfolders (preserves structure)\n");
			printf("  --batch-stdin                 read JSON lines {input,output,format} from stdin\n");
			printf("Other:\n  --version\n  --help\n");
			return 0;
		}
	}

#ifdef _WIN32
	AddVectoredExceptionHandler(0, exportVectoredHandler);
#endif

	gDevice = new ZXSpectrumDevice;

	// Auto-load conv.isw if present in startup directory
	char convPath[MAX_PATH];
	_snprintf(convPath, MAX_PATH, "%s" PATH_SEP "conv.isw", gStartupCwd);
	if (GetFileAttributesA(convPath) != INVALID_FILE_ATTRIBUTES)
	{
		fprintf(stderr, "DIAG: main() auto-loading '%s'\n", convPath);
		loadworkspace(convPath);
	}

	// Parse CLI before touching SDL/OpenGL: --pipe and one-shot exports
	// (-p/-h/-i/-s) never initialize the GUI.
	core::CliOptions opts = core::parse_cli(aParamc, aParams);
	pipe_mode = opts.pipe_mode ? 1 : 0;
	gPipeWidth = opts.pipe_width;
	gPipeHeight = opts.pipe_height;
	gPipeWorkers = opts.pipe_workers;
	if (gPipeWorkers < 1) gPipeWorkers = 1;
	if (gPipeWorkers > 64) gPipeWorkers = 64;
	if (!opts.keys_path.empty())
		_snprintf(gPipeKeysPath, sizeof(gPipeKeysPath), "%s", opts.keys_path.c_str());
	if (!opts.dump_scr_dir.empty())
	{
		_snprintf(gPipeDumpScrDir, sizeof(gPipeDumpScrDir), "%s", opts.dump_scr_dir.c_str());
		pipe_ensure_dir(gPipeDumpScrDir);
	}
	if (!opts.dump_png_dir.empty())
	{
		_snprintf(gPipeDumpPngDir, sizeof(gPipeDumpPngDir), "%s", opts.dump_png_dir.c_str());
		pipe_ensure_dir(gPipeDumpPngDir);
	}
	if (opts.interpolate)
		gOptInterpolateKeys = 1;

	for (size_t pi = 0; pi < opts.positional.size(); ++pi)
	{
		const std::string& arg = opts.positional[pi];
		fprintf(stderr, "DIAG: main() loading arg '%s'\n", arg.c_str());
		// Dispatch by extension so .isw workspaces are never passed to the
		// image decoder (removes the 16x20ms retry delay on workspace loads).
		if (platform::path_extension_lower(arg) == ".isw")
		{
			loadworkspace((char*)arg.c_str());
		}
		else
		{
			if (!loadimg((char*)arg.c_str()))
				loadworkspace((char*)arg.c_str());
		}
	}

	if (!opts.preset_path.empty())
	{
		if (!loadpreset_file(opts.preset_path.c_str()))
			fprintf(stderr, "DIAG: main() preset load failed: %s\n", opts.preset_path.c_str());
	}

	if (opts.batch_stdin)
		return run_batch_stdin();

	if (!opts.batch_in.empty() && !opts.batch_out.empty())
		return run_batch_convert(opts.batch_in, opts.batch_out, opts.batch_format, opts.batch_recursive);

	// --pipe mode: workspace loaded above, now enter pipe loop (no SDL/GL)
	if (pipe_mode)
	{
		fprintf(stderr, "DIAG: main() --pipe mode, device=%s res=%dx%d gPipeWidth=%d gPipeHeight=%d\n",
			gDevice ? gDevice->getname() : "NULL",
			gDevice ? gDevice->mXRes : 0,
			gDevice ? gDevice->mYRes : 0,
			gPipeWidth, gPipeHeight);
		pipe_loop();
		return 0;
	}

	// One-shot CLI export: process and write without initializing SDL/OpenGL.
	if (opts.export_kind != core::EXPORT_NONE)
	{
		if (opts.export_path.empty())
			return 0;
		process_image();
		gDevice->filter();
		switch (opts.export_kind)
		{
		case core::EXPORT_PNG: savepng((char*)opts.export_path.c_str()); break;
		case core::EXPORT_HEADER: saveh((char*)opts.export_path.c_str()); break;
		case core::EXPORT_INCLUDE: saveinc((char*)opts.export_path.c_str()); break;
		case core::EXPORT_SCR: savescr((char*)opts.export_path.c_str()); break;
		}
		return 0;
	}

	int selftestResult = run_hidden_selftests(aParamc, aParams);
	if (selftestResult >= 0) return selftestResult;

	// Hidden GUI smoke mode (--ui-smoke [--ui-smoke-frames N]): open the window,
	// move a synthetic cursor across the viewport, run N frames and fail on
	// ImGui ID conflicts. Used by CTest (skipped on headless systems).
	bool uiSmoke = false;
	int uiSmokeFrames = 40;
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (aParams[ai] && strcmp(aParams[ai], "--ui-smoke") == 0)
			uiSmoke = true;
		else if (aParams[ai] && strcmp(aParams[ai], "--ui-smoke-frames") == 0 && ai + 1 < aParamc)
			uiSmokeFrames = atoi(aParams[++ai]);
	}
	int uiSmokeIdConflicts = 0;
	int uiSmokeFrame = 0;

	SDL_Window *window = 0;
	SDL_GLContext glcontext = 0;
	ImVec4 clear_color(114, 144, 154, 255);

	// Setup SDL (GUI mode only)
	if (SDL_Init(SDL_INIT_EVERYTHING) != 0)
	{
		printf("Error: %s\n", SDL_GetError());
		return -1;
	}

		// Setup window
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
		SDL_DisplayMode current;
		SDL_GetCurrentDisplayMode(0, &current);
		window = SDL_CreateWindow("Image Spectrumizer " VERSION " - https://github.com/nodeus/img2spec_video", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,     1600, 800,
    SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
		glcontext = SDL_GL_CreateContext(window);
		SDL_VERSION(&wminfo.version);
		SDL_GetWindowWMInfo(window, &wminfo);
		// Setup ImGui binding (SDL2 + OpenGL2 fixed pipeline, docking branch)
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO();
		static std::string s_iniPath = platform::path_join(
			gUserConfigDir[0] ? gUserConfigDir : gStartupCwd, "imgui.ini");
		io.IniFilename = s_iniPath.c_str();
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
		apply_ui_style();
		ImGui_ImplSDL2_InitForOpenGL(window, glcontext);
		ImGui_ImplOpenGL2_Init();

	glGenTextures(1, &gTextureOrig);
	glBindTexture(GL_TEXTURE_2D, gTextureOrig);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1024, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*)0);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glGenTextures(1, &gTextureProc);
	glBindTexture(GL_TEXTURE_2D, gTextureProc);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1024, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*)0);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glGenTextures(1, &gTextureSpec);
	glBindTexture(GL_TEXTURE_2D, gTextureSpec);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1024, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*)0);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glGenTextures(1, &gTextureAttr);
	glBindTexture(GL_TEXTURE_2D, gTextureAttr);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1024, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*)0);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glGenTextures(1, &gTextureAttr2);
	glBindTexture(GL_TEXTURE_2D, gTextureAttr2);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1024, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*)0);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glGenTextures(1, &gTextureBitm);
	glBindTexture(GL_TEXTURE_2D, gTextureBitm);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1024, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*)0);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	gGlTextureReady = true;

	bool done = false;
	if (!gSourceImageName)
		generateimg();
	if (uiSmoke)
	{
		// Exercise every docked window during the smoke run.
		gWindowAttribBitmap = gWindowHistograms = gWindowModifierPalette = gWindowOptions = true;
		gWindowZoomedOutput = gWindowZoomedModified = gWindowZoomedInput = true;
		gWindowCellInspector = gWindowKeyframes = gWindowPalette = true;
		gWindowAbout = gWindowHelp = true;
	}
	SDL_ShowWindow(window);

    // Main loop
    while (!done)
    {
		ImVec2 picsize((float)gDevice->mXRes, (float)gDevice->mYRes);
		
		SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
            {
                cancel_video_export();
                if (s_workspaceDirty)
                    s_quitRequested = true;
                else
                    done = true;
            }
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
                gVideoPlaying = false;
        }

        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        if (uiSmoke)
        {
            ImGuiIO& sio = ImGui::GetIO();
            const int cols = 16, rows = 10;
            int cell = uiSmokeFrame;
            float fx = sio.DisplaySize.x * ((float)(cell % cols) + 0.5f) / (float)cols;
            float fy = sio.DisplaySize.y * ((float)((cell / cols) % rows) + 0.5f) / (float)rows;
            sio.AddMousePosEvent(fx, fy);
        }
        ImGui::NewFrame();

        // Docking host covering the main viewport. Build a sensible default
        // layout on first run (no saved dockspace node yet) or on request.
        static ImGuiID s_dockSpaceId = 0;
        static bool s_dockLayoutPending = false;
        if (s_dockSpaceId == 0)
        {
            s_dockSpaceId = ImHashStr("img2spec_dockspace");
            if (ImGui::DockBuilderGetNode(s_dockSpaceId) == NULL)
                s_dockLayoutPending = true;
        }
        if (s_dockLayoutPending)
        {
            s_dockLayoutPending = false;
            build_default_dock_layout(s_dockSpaceId);
        }
        ImGui::DockSpaceOverViewport(s_dockSpaceId, ImGui::GetMainViewport(), ImGuiDockNodeFlags_None);

		// Undo/Redo keyboard shortcuts (Ctrl+Z, Ctrl+Y, Ctrl+Shift+Z).
		static bool s_histSkipNextNote = false;
		bool histReqUndo = false, histReqRedo = false;
		bool kfReqUndo = false, kfReqRedo = false;
		bool keyframeMode = (gVideoMode && gKeyframesLoaded);
		bool historyAvailable = !keyframeMode;
		{
			ImGuiIO& io = ImGui::GetIO();
			if (!io.WantTextInput && io.KeyCtrl && (historyAvailable || keyframeMode))
			{
				if (ImGui::IsKeyPressed(ImGuiKey_Z, false))
				{
					if (io.KeyShift) { if (keyframeMode) kfReqRedo = true; else histReqRedo = true; }
					else { if (keyframeMode) kfReqUndo = true; else histReqUndo = true; }
				}
				if (ImGui::IsKeyPressed(ImGuiKey_Y, false))
				{
					if (keyframeMode) kfReqRedo = true; else histReqRedo = true;
				}
			}
			if (!io.WantTextInput && io.KeyCtrl)
			{
				if (ImGui::IsKeyPressed(ImGuiKey_S, false)) saveworkspace();
				if (ImGui::IsKeyPressed(ImGuiKey_O, false)) loadworkspace();
				if (ImGui::IsKeyPressed(ImGuiKey_E, false) && gVideoMode)
				{
					export_set_default_filename();
					export_clamp_range();
					gWindowExport = true;
				}
			}
			if (gVideoMode && !io.WantTextInput && !io.KeyCtrl)
			{
				if (ImGui::IsKeyPressed(ImGuiKey_Space, false))
					gVideoPlaying = !gVideoPlaying;
				if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false))
					gVideoPendingFrame = std::max(0, gVideoCurrentFrame - 1);
				if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, false))
					gVideoPendingFrame = std::min(gVideoTotalFrames - 1, gVideoCurrentFrame + 1);
			}
		}

		if (ImGui::BeginMainMenuBar())
		{
			if (ImGui::BeginMenu("File"))
			{
				if (ImGui::MenuItem("Load image")) { loadimg(); }
				if (ImGui::MenuItem("Load video")) { const char *fn = openDialog("Load video",
					"All supported video\0*.mp4;*.avi;*.mkv;*.mov;*.webm;*.flv\0"
					"MP4 (*.mp4)\0*.mp4\0"
					"AVI (*.avi)\0*.avi\0"
					"MKV (*.mkv)\0*.mkv\0"
					"All Files (" ALL_FILES ")\0" ALL_FILES "\0\0");
					if (fn) load_video(fn); }
				if (ImGui::MenuItem("Reload changed image", 0, (bool*)&gOptTrackFile)) {};
				if (ImGui::MenuItem("Topmost window", 0, (bool*)&gOptTopmost)) { gDirty = 1; };
				ImGui::Separator();
				if (ImGui::MenuItem("Load workspace")) { loadworkspace(); }
				if (!core::recent::list().empty() && ImGui::BeginMenu("Recent"))
				{
					for (size_t ri = 0; ri < core::recent::list().size(); ri++)
					{
						if (ImGui::MenuItem(core::recent::list()[ri].c_str()))
						{
							std::string rp = core::recent::list()[ri];
							std::string ext = platform::path_extension_lower(rp);
							if (ext == ".isw")
								loadworkspace((char *)rp.c_str());
							else if (ext == ".mp4" || ext == ".avi" || ext == ".mkv" ||
								ext == ".mov" || ext == ".webm" || ext == ".flv")
								load_video(rp.c_str());
							else if (!loadimg((char *)rp.c_str()))
								loadworkspace((char *)rp.c_str());
						}
					}
					ImGui::Separator();
					if (ImGui::MenuItem("Clear recent")) { core::recent::clear(); }
					ImGui::EndMenu();
				}
				if (ImGui::MenuItem("Recover autosave"))
				{
					char ap[MAX_PATH];
					autosave_path(ap, sizeof(ap));
					FILE *af = fopen(ap, "rb");
					if (!af && gVideoMode && gVideoFilename[0])
					{
						// Fall back to the global autosave if the video has none.
						_snprintf(ap, sizeof(ap), "%s" PATH_SEP "img2spec_autosave.isw",
							gUserConfigDir[0] ? gUserConfigDir : gStartupCwd);
						af = fopen(ap, "rb");
					}
					if (af) { fclose(af); loadworkspace(ap); }
				}
				ImGui::Separator();
				if (ImGui::MenuItem("Save workspace")) { saveworkspace(); }
				ImGui::Separator();
				if (ImGui::MenuItem("Load preset...")) { loadpreset(); }
				if (ImGui::MenuItem("Save preset...")) { savepreset(); }
				ImGui::Separator();
				if (ImGui::MenuItem("Export .png")) { savepng(); }
				if (ImGui::MenuItem("Export .scr (binary)")) { savescr(); }
				if (ImGui::MenuItem("Export .h")) { saveh(); }
				if (ImGui::MenuItem("Export .inc")) { saveinc(); }
				ImGui::Separator();
				if (ImGui::MenuItem("Export video...", 0, false, gVideoMode))
				{
					export_set_default_filename();
					export_clamp_range();
					gWindowExport = true;
				}
				ImGui::EndMenu();
			}
			if (ImGui::BeginMenu("Edit"))
			{
				int undoCount = (int)s_undoStack.size() + (s_histPending ? 1 : 0);
				if (keyframeMode)
				{
					if (ImGui::MenuItem("Undo keyframe", "Ctrl+Z", false, keyframe_can_undo())) kfReqUndo = true;
					if (ImGui::MenuItem("Redo keyframe", "Ctrl+Y", false, keyframe_can_redo())) kfReqRedo = true;
				}
				else
				{
					if (ImGui::MenuItem("Undo", "Ctrl+Z", false, undoCount > 0)) histReqUndo = true;
					if (ImGui::MenuItem("Redo", "Ctrl+Y", false, !s_redoStack.empty())) histReqRedo = true;
				}
				ImGui::Separator();
				if (keyframeMode)
				{
					// In keyframe mode Ctrl+Z/Y work on the keyframe table
					// (modifier stack undo is disabled, edits auto-capture).
				}
				else
					ImGui::Text("History: %d undo, %d redo", undoCount, (int)s_redoStack.size());
				ImGui::EndMenu();
			}
			if (ImGui::BeginMenu("Window"))
			{
				if (ImGui::MenuItem("Open all windows")) { gWindowAttribBitmap = true; gWindowHistograms = true; gWindowModifierPalette = true; gWindowZoomedOutput = true; gWindowZoomedModified = true; gWindowZoomedInput = true; gWindowOptions = true; gWindowPalette = true; }
				ImGui::Separator();
				if (ImGui::MenuItem("Attribute/bitmap", 0, &gWindowAttribBitmap)) {}
				if (ImGui::MenuItem("Histogram", 0, &gWindowHistograms)) {}
				if (ImGui::MenuItem("Cell inspector", 0, &gWindowCellInspector)) {}
				if (ImGui::MenuItem("Modifier palette", 0, &gWindowModifierPalette)) {}
				ImGui::Separator();
				if (ImGui::MenuItem("Zoomed output", 0, &gWindowZoomedOutput)) {}
				if (ImGui::MenuItem("Zoomed modified", 0, &gWindowZoomedModified)) {}
				if (ImGui::MenuItem("Zoomed input", 0, &gWindowZoomedInput)) {}
				ImGui::Separator();
				if (ImGui::MenuItem("Options", 0, &gWindowOptions)) {}
				if (ImGui::MenuItem("Keyframes", 0, &gWindowKeyframes)) {}
				if (ImGui::MenuItem("Palette editor", 0, &gWindowPalette)) {}
				ImGui::Separator();
				if (ImGui::MenuItem("Reset layout")) { s_dockLayoutPending = true; }
				ImGui::EndMenu();
			}
			if (ImGui::BeginMenu("Modifier"))
			{
				if (ImGui::MenuItem("Open modifier palette")) { gWindowModifierPalette = !gWindowModifierPalette; }
				ImGui::Separator();
				if (ImGui::MenuItem("Add Scale/Position modifier")) { addModifier(new ScalePosModifier); }
				ImGui::Separator();
				if (ImGui::MenuItem("Add RGB modifier")) { addModifier(new RGBModifier); }
				if (ImGui::MenuItem("Add HSV modifier")) { addModifier(new HSVModifier); }
				if (ImGui::MenuItem("Add YIQ modifier")) { addModifier(new YIQModifier); }
				if (ImGui::MenuItem("Add Contrast modifier")) { addModifier(new ContrastModifier); }
				ImGui::Separator();
				if (ImGui::MenuItem("Add Superblack modifier")) { addModifier(new SuperblackModifier); }
				if (ImGui::MenuItem("Add Curve modifier")) { addModifier(new CurveModifier); }
				if (ImGui::MenuItem("Add Blur modifier")) { addModifier(new BlurModifier); }
				if (ImGui::MenuItem("Add Edge modifier")) { addModifier(new EdgeModifier); }
				if (ImGui::MenuItem("Add Quantize modifier")) { addModifier(new QuantizeModifier); }
				if (ImGui::MenuItem("Add Min/max modifier")) { addModifier(new MinmaxModifier); }
				ImGui::Separator();
				if (ImGui::MenuItem("Add Noise modifier")) { addModifier(new NoiseModifier); }
			if (ImGui::MenuItem("Add Ordered Dither modifier")) { addModifier(new OrderedDitherModifier); }
			if (ImGui::MenuItem("Add Error Diffusion Dither modifier")) { addModifier(new ErrorDiffusionDitherModifier); }
			if (ImGui::MenuItem("Add Mono Dither modifier")) { addModifier(new MonoDitherModifier); }
				ImGui::EndMenu();
			}
			if (ImGui::BeginMenu("Device"))
			{
				if (ImGui::MenuItem("ZX Spectrum (16 colors)", 0, gDeviceId == 0, gDeviceId != 0)) { gDirty = 1; gDeviceId = 0; delete gDevice; gDevice = new ZXSpectrumDevice; }
				if (ImGui::MenuItem("ZX Spectrum 3x64 mode", 0, gDeviceId == 1, gDeviceId != 1)) { gDirty = 1; gDeviceId = 1; delete gDevice; gDevice = new ZX3x64Device; }
				if (ImGui::MenuItem("ZX Spectrum halftile mode", 0, gDeviceId == 2, gDeviceId != 2)) { gDirty = 1; gDeviceId = 2; delete gDevice; gDevice = new ZXHalfTileDevice; }
				ImGui::Separator();
				if (ImGui::MenuItem("C64 hires mode (experimental)", 0, gDeviceId == 3, gDeviceId != 3)) { gDirty = 1; gDeviceId = 3; delete gDevice; gDevice = new C64HiresDevice; }
				if (ImGui::MenuItem("C64 multicolor mode (experimental)", 0, gDeviceId == 4, gDeviceId != 4)) { gDirty = 1; gDeviceId = 4; delete gDevice; gDevice = new C64MulticolorDevice; }
				ImGui::EndMenu();
			}
			if (ImGui::BeginMenu("Help"))
			{
				if (ImGui::MenuItem("About")) { gWindowAbout = !gWindowAbout; }
				ImGui::Separator();
				if (ImGui::MenuItem("Show help")) { gWindowHelp= !gWindowHelp; }

				ImGui::EndMenu();
			}
			if (gSourceImageName)
			{
				if (ImGui::BeginMenu(gSourceImageName))
				{
					if (ImGui::MenuItem("Reload")) loadimg(gSourceImageName);
					ImGui::Separator();
					if (ImGui::MenuItem("Reload automatically", 0, (bool*)&gOptTrackFile)) {};

					ImGui::EndMenu();
				}
			}
			// Transient status message on the right side of the menu bar.
			if (gUiStatus[0] && (Sint32)(gUiStatusUntil - SDL_GetTicks()) > 0)
			{
				float tw = ImGui::CalcTextSize(gUiStatus).x;
				float avail = ImGui::GetWindowWidth() - ImGui::GetCursorPosX() - tw - 16.0f;
				if (avail > 0.0f)
				{
					ImGui::SameLine();
					ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail);
					ImVec4 col = (gUiStatusKind == 2) ? ImVec4(1.0f, 0.5f, 0.5f, 1.0f)
						: (gUiStatusKind == 3) ? ImVec4(0.6f, 1.0f, 0.65f, 1.0f)
						: ImVec4(0.85f, 0.85f, 0.85f, 1.0f);
					ImGui::TextColored(col, "%s", gUiStatus);
				}
			}
			ImGui::EndMainMenuBar();
		}

		if (histReqUndo)
			history_undo();
		else if (histReqRedo)
			history_redo();
		else if (kfReqUndo)
			keyframe_undo();
		else if (kfReqRedo)
			keyframe_redo();

		auxiliary_windows_ui();

		keyframes_window_ui();

		export_window_ui();

		image_panel_ui(picsize);

		int gDirtyPreUI = gDirty;
		modifiers_panel_ui();

		// Auto-capture: if modifier UI changed gDirty from 0->1 in video mode
		if (gOptKeyAutoCapture && gVideoMode && gKeyframesLoaded && !gKeyframeSuspendCapture
			&& gDirty == 1 && gDirtyPreUI == 0)
		{
			keyframe_upsert(gVideoCurrentFrame);
		}

		if (gOptTrackFile && !gVideoMode && gSourceImageName)
		{
			int fd = getFileDate(gSourceImageName);
			if (fd != gSourceImageDate)
				loadimg(gSourceImageName);
		}

		if (gDirtyPic && !gVideoMode)
		{
			// Loaded images are reloaded from disk (fresh source pixels);
			// the startup fractal is regenerated and re-registered as source.
			if (gSourceImageName && gSourceImageData)
				loadimg(gSourceImageName);
			else
				generateimg();
		}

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

#ifdef _WIN32
			if (gOptTopmost)
				SetWindowPos(wminfo.info.win.window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
			else
				SetWindowPos(wminfo.info.win.window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
#endif
				
		}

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

        // Rendering
        glViewport(0, 0, (int)ImGui::GetIO().DisplaySize.x, (int)ImGui::GetIO().DisplaySize.y);
        glClearColor(clear_color.x, clear_color.y, clear_color.z, clear_color.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui::Render();
        if (uiSmoke)
        {
            if (GImGui->DebugDrawIdConflictsId != 0 || GImGui->HoveredIdPreviousFrameItemCount > 1)
            {
                uiSmokeIdConflicts++;
                if (uiSmokeIdConflicts <= 3)
                    fprintf(stderr, "ui-smoke: ID conflict at frame %d (count=%d)\n",
                        uiSmokeFrame, GImGui->HoveredIdPreviousFrameItemCount);
            }
        }
        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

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
        SDL_GL_SwapWindow(window);
        if (uiSmoke)
        {
            uiSmokeFrame++;
            if (uiSmokeFrame >= uiSmokeFrames)
                done = true;
        }
    }

    // Don't lose keyframe edits made within the debounce window (2.3)
    keyframe_flush_sidecar();
    gFrameLoader.stop();
    preview_async_stop();
    keyframe_thumbs_clear();
    video_audio_shutdown();

    if (uiSmoke)
    {
        if (uiSmokeIdConflicts > 0)
            fprintf(stderr, "FAIL ui_smoke: %d ID conflict frame(s)\n", uiSmokeIdConflicts);
        else
            fprintf(stderr, "PASS ui_smoke: %d frames, no ID conflicts\n", uiSmokeFrame);
    }

    // Cleanup
    if (!pipe_mode)
    {
        ImGui_ImplOpenGL2_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(glcontext);  
        SDL_DestroyWindow(window);
        SDL_Quit();
    }

    if (uiSmoke && uiSmokeIdConflicts > 0)
        return 2;
    return 0;
}
