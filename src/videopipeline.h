// videopipeline.h — video decode / navigation.
// Textually included into main.cpp after globals and keyframe forward
// declarations; uses gDevice, bitmaps, textures, gDirty flags.
// GUI preview uses an asynchronous video::FrameLoader (persistent ffmpeg
// stream + request coalescing), so scrubbing and playback never block the UI
// thread on a per-frame process spawn. A synchronous helper remains for
// callers that need an immediate frame.
#pragma once

#include "video/frame_loader.h"
#include "video/video_decode.h"
#include "video/audio_player.h"

static video::FrameLoader gFrameLoader;
static uint64_t gVideoRequestToken = 0;
static bool gVideoRequestInFlight = false;

// Video preview audio (SDL2 audio queue + ffmpeg PCM stream).
static video::AudioPlayer gAudioPlayer;
static bool gAudioShouldPlay = false;
static bool gAudioWasWant = false;

static void video_audio_stop()
{
	gAudioPlayer.stop();
	gAudioShouldPlay = false;
}

static void video_audio_restart_at(int frame)
{
	if (!gVideoMode || !gVideoFilename[0] || gOptVideoMute || gVideoExportActive)
	{
		video_audio_stop();
		return;
	}
	double fps = (gVideoFps > 0.0) ? gVideoFps : 25.0;
	int playEndFrame = (gVideoTotalFrames > 1) ? (gVideoTotalFrames - 1) : 0;
	if (gVideoExportOut >= 0 && gVideoExportOut < gVideoTotalFrames)
		playEndFrame = gVideoExportOut;
	if (frame < 0) frame = 0;
	double t = (double)frame / fps;
	double dur = (double)(playEndFrame + 1) / fps - t;
	if (dur <= 0.0)
	{
		video_audio_stop();
		return;
	}
	gAudioShouldPlay = gAudioPlayer.start(gVideoFilename, t, dur);
}

static void video_audio_sync()
{
	gAudioPlayer.update();
	bool want = gVideoMode && gVideoPlaying && !gOptVideoMute && !gVideoExportActive;
	if (!want)
	{
		if (gAudioShouldPlay || gAudioWasWant)
			video_audio_stop();
		gAudioWasWant = false;
		return;
	}
	if (!gAudioWasWant)
	{
		gAudioWasWant = true;
		video_audio_restart_at(gVideoCurrentFrame);
	}
	else if (gAudioShouldPlay && !gAudioPlayer.active())
	{
		// Audio stream reached its end (or failed to start): stay silent until
		// playback restarts, seeks or loops.
		gAudioShouldPlay = false;
	}
}

static void video_audio_shutdown()
{
	video_audio_stop();
	gAudioPlayer.shutdown();
	gAudioWasWant = false;
}

// Copy a decoded RGB24 frame into the source/device buffers, apply the
// effective keyframe and refresh the Original texture.
static void video_apply_frame(int frameNum, const unsigned char *buf)
{
	int vw = gVideoWidth;
	int vh = gVideoHeight;
	if (!buf || vw <= 0 || vh <= 0) return;

	// Store original frame as RGBA in gSourceImageData (for ScalePosModifier)
	if (gSourceImageData)
		stbi_image_free(gSourceImageData);
	gSourceImageData = (unsigned int *)malloc((size_t)vw * (size_t)vh * 4);
	gSourceImageX = vw;
	gSourceImageY = vh;

	if (gSourceImageData)
		core::rgb24_to_word(vw * vh, buf, gSourceImageData);
	gSourceVersion++;

	// Copy into device buffer (clipped to device resolution)
	for (int y = 0; y < gDevice->mYRes; y++)
	{
		for (int x = 0; x < gDevice->mXRes; x++)
		{
			int pix = 0xff000000;
			if (x < vw && y < vh)
			{
				int r = buf[(y * vw + x) * 3 + 0];
				int g = buf[(y * vw + x) * 3 + 1];
				int b = buf[(y * vw + x) * 3 + 2];
				pix = r | (g << 8) | (b << 16) | 0xff000000;
			}
			gBitmapOrig[y * gDevice->mXRes + x] = pix;
		}
	}

	// Apply effective keyframe if it changed
	if (gKeyframesLoaded && gKeyframeCount > 0)
		keyframe_apply(frameNum);

	// Update Original texture so the window shows the current scrubbed frame
	update_texture(gTextureOrig, gBitmapOrig);
}

// Synchronous single-frame decode (blocking). GUI paths prefer
// request_video_frame()/poll_video_frame(); this stays for load fallback and
// headless callers.
void get_video_frame(int frameNum)
{
	gDirty = 1;
	gDirtyPic = 1;
	// Clamp to the valid range (defensive: seeking past EOF yields no output)
	if (frameNum < 0) frameNum = 0;
	if (gVideoTotalFrames > 0 && frameNum >= gVideoTotalFrames)
		frameNum = gVideoTotalFrames - 1;
	gVideoCurrentFrame = frameNum;

	if (gVideoWidth <= 0 || gVideoHeight <= 0) return;

	double sec = (double)frameNum / gVideoFps;
	int vw = gVideoWidth;
	int vh = gVideoHeight;

	std::vector<unsigned char> buf((size_t)vw * (size_t)vh * 3);
	std::string err;
	if (!video::decode_frame(gVideoFilename, sec, vw, vh, buf.data(), &err))
	{
		fprintf(stderr, "DIAG: get_video_frame(%d) %s\n", frameNum, err.c_str());
		return;
	}
	video_apply_frame(frameNum, buf.data());
}

// Queue an asynchronous frame request (coalesces scrub requests). If the
// loader is unavailable, falls back to a synchronous decode.
static void request_video_frame(int frameNum)
{
	if (frameNum < 0) frameNum = 0;
	if (gVideoTotalFrames > 0 && frameNum >= gVideoTotalFrames)
		frameNum = gVideoTotalFrames - 1;

	if (!gFrameLoader.running())
	{
		get_video_frame(frameNum);
		gVideoRequestToken = 0;
		gVideoRequestInFlight = false;
		return;
	}
	gVideoRequestToken = gFrameLoader.request(frameNum);
	gVideoRequestInFlight = (gVideoRequestToken != 0);
}

// Non-blocking poll from the main loop; applies the latest completed frame.
static void poll_video_frame()
{
	if (!gVideoMode || !gFrameLoader.running())
		return;
	video::FrameResult res;
	if (!gFrameLoader.take(&res))
		return;
	if (res.token != gVideoRequestToken)
		return;  // stale result from a superseded request

	gVideoRequestInFlight = false;
	if (!res.ok)
	{
		fprintf(stderr, "DIAG: video frame %d decode failed: %s\n", res.frame, res.error.c_str());
		return;
	}
	gVideoCurrentFrame = res.frame;
	video_apply_frame(res.frame, res.rgb.data());
	gDirty = 1;
	gDirtyPic = 1;
}

// ---------- Keyframe thumbnails (P1) ----------
// Source-frame mini previews shown in the Keyframes list. A second FrameLoader
// decodes small frames asynchronously (one request in flight at a time); GL
// textures are created/updated only on the main thread.
struct KeyThumbEntry
{
	int frame;
	int state;   // 0 = none, 1 = requested, 2 = ready, 3 = failed
	unsigned int tex;
};
static video::FrameLoader gKeyThumbLoader;
static std::vector<KeyThumbEntry> gKeyThumbs;
static int gKeyThumbW = 0, gKeyThumbH = 0;
static int gKeyThumbPendingFrame = -1;

static void keyframe_thumbs_clear()
{
	gKeyThumbLoader.stop();
	if (gGlTextureReady)
	{
		for (size_t i = 0; i < gKeyThumbs.size(); i++)
			if (gKeyThumbs[i].tex)
			{
				GLuint t = gKeyThumbs[i].tex;
				glDeleteTextures(1, &t);
			}
	}
	gKeyThumbs.clear();
	gKeyThumbW = 0;
	gKeyThumbH = 0;
	gKeyThumbPendingFrame = -1;
}

static void keyframe_thumbs_start()
{
	keyframe_thumbs_clear();
	if (!gVideoMode || gVideoWidth <= 0 || gVideoHeight <= 0) return;
	double scale = 64.0 / (double)gVideoWidth;
	double sy = 48.0 / (double)gVideoHeight;
	if (sy < scale) scale = sy;
	int tw = (int)((double)gVideoWidth * scale + 0.5);
	int th = (int)((double)gVideoHeight * scale + 0.5);
	if (tw < 1) tw = 1;
	if (th < 1) th = 1;
	if (!gKeyThumbLoader.start(gVideoFilename, tw, th, gVideoFps)) return;
	gKeyThumbW = tw;
	gKeyThumbH = th;
}

static KeyThumbEntry *keyframe_thumb_for(int frame, bool request)
{
	if (!gKeyThumbLoader.running() || gKeyThumbW <= 0) return NULL;
	KeyThumbEntry *e = NULL;
	for (size_t i = 0; i < gKeyThumbs.size(); i++)
		if (gKeyThumbs[i].frame == frame) { e = &gKeyThumbs[i]; break; }
	if (!e)
	{
		if (gKeyThumbs.size() >= 256) return NULL;
		KeyThumbEntry ne;
		ne.frame = frame;
		ne.state = 0;
		ne.tex = 0;
		gKeyThumbs.push_back(ne);
		e = &gKeyThumbs.back();
	}
	if (request && e->state == 0 && gKeyThumbPendingFrame < 0)
	{
		uint64_t tok = gKeyThumbLoader.request(frame);
		if (tok)
		{
			e->state = 1;
			gKeyThumbPendingFrame = frame;
		}
		else
			e->state = 3;
	}
	return e;
}

static void keyframe_thumbs_poll()
{
	if (!gKeyThumbLoader.running()) return;
	video::FrameResult res;
	if (!gKeyThumbLoader.take(&res)) return;
	if (gKeyThumbPendingFrame == res.frame)
		gKeyThumbPendingFrame = -1;
	KeyThumbEntry *e = NULL;
	for (size_t i = 0; i < gKeyThumbs.size(); i++)
		if (gKeyThumbs[i].frame == res.frame) { e = &gKeyThumbs[i]; break; }
	if (!e) return;
	if (!res.ok || gKeyThumbW <= 0 || gKeyThumbH <= 0 ||
		res.rgb.size() < (size_t)gKeyThumbW * (size_t)gKeyThumbH * 3u)
	{
		e->state = 3;
		return;
	}
	if (!gGlTextureReady) { e->state = 0; return; }
	int n = gKeyThumbW * gKeyThumbH;
	std::vector<unsigned int> rgba((size_t)n);
	for (int i = 0; i < n; i++)
	{
		unsigned int r = res.rgb[(size_t)i * 3 + 0];
		unsigned int g = res.rgb[(size_t)i * 3 + 1];
		unsigned int b = res.rgb[(size_t)i * 3 + 2];
		rgba[(size_t)i] = r | (g << 8) | (b << 16) | 0xff000000u;
	}
	GLuint tex = 0;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, gKeyThumbW, gKeyThumbH, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	if (e->tex)
	{
		GLuint old = e->tex;
		glDeleteTextures(1, &old);
	}
	e->tex = tex;
	e->state = 2;
}

void load_video(const char *filename)
{
	if (!filename) return;

	// Flush any pending sidecar write for the previous video before switching
	keyframe_flush_sidecar();
	keyframe_thumbs_clear();
	video_audio_stop();
	gAudioWasWant = false;
	// Clear any existing keyframes from previous video
	keyframe_clear();
	gVideoPlaying = false;
	gVideoPlayLastTick = 0;
	gVideoPendingFrame = -1;
	gFrameLoader.stop();
	gVideoRequestToken = 0;
	gVideoRequestInFlight = false;

	video::VideoInfo info;
	std::string err;
	if (!video::probe(filename, &info, &err))
	{
		if (!err.empty())
			printf("%s", err.c_str());
		return;
	}

	int vw = info.width;
	int vh = info.height;
	int num = info.fps_num;
	int den = info.fps_den;
	double dur = info.duration;

	gVideoWidth = vw;
	gVideoHeight = vh;
	gVideoDuration = dur;
	gVideoFpsNum = num;
	gVideoFpsDen = den;
	gVideoFps = (den > 0) ? (double)num / den : 25.0;
	if (gVideoFps <= 0) { gVideoFps = 25.0; gVideoFpsNum = 25000; gVideoFpsDen = 1000; }

	gVideoTotalFrames = (int)(gVideoDuration * gVideoFps + 0.5);
	gVideoCurrentFrame = 0;
	gVideoExportIn = 0;
	gVideoExportOut = (gVideoTotalFrames > 1) ? (gVideoTotalFrames - 1) : 0;
	gTimelineDragSide = 0;
	gVideoMode = true;
	strcpy(gVideoFilename, filename);

	core::recent::add(gVideoFilename);
	keyframe_thumbs_start();

	// Load keyframe sidecar before the first frame so a key at frame 0 is
	// applied to the initially displayed frame.
	keyframe_load_sidecar();

	// Decode the first frame synchronously so the window has content as soon
	// as the load returns; subsequent frames use the async loader.
	if (gFrameLoader.start(filename, vw, vh, gVideoFps))
	{
		uint64_t token = gFrameLoader.request(0);
		gVideoRequestToken = token;
		gVideoRequestInFlight = (token != 0);
		video::FrameResult res;
		if (token && gFrameLoader.wait_for(token, &res, 15000) && res.token == token)
		{
			gVideoRequestInFlight = false;
			if (res.ok)
			{
				gVideoCurrentFrame = res.frame;
				video_apply_frame(res.frame, res.rgb.data());
				gDirty = 1;
				gDirtyPic = 1;
			}
			else
			{
				fprintf(stderr, "DIAG: load_video initial frame failed: %s\n", res.error.c_str());
			}
		}
		else
		{
			gVideoRequestToken = 0;
			gVideoRequestInFlight = false;
			fprintf(stderr, "DIAG: load_video initial frame timed out\n");
		}
	}
	else
	{
		get_video_frame(0);
	}

	// Arm auto-capture: allow modifier changes to create keyframes
	// even if no sidecar existed yet
	if (!gKeyframesLoaded)
		gKeyframesLoaded = true;
}
