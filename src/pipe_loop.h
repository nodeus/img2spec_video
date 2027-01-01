// pipe_loop.h — --pipe / --pipe-workers processing, per-frame dumps and
// the single-threaded pipe loop. Extracted from main.cpp.
#pragma once

static void pipe_ensure_dir(const char *path)
{
	if (!path || !path[0])
		return;
	platform::ensure_dir(path);
}

// Save one processed frame: raw device dump (frame%06d.<dumpext>) and/or PNG.
// Called from pipe_loop() after process_image() + gDevice->filter(), so
// gBitmapSpec and the device bitmap/attributes hold the current frame.
static void pipe_dump_frame(int frame)
{
	if (!gPipeDumpScrDir[0] && !gPipeDumpPngDir[0])
		return;
	char path[MAX_PATH + 64];
	if (gPipeDumpScrDir[0])
	{
		_snprintf(path, sizeof(path), "%s" PATH_SEP "frame%06d.%s",
			gPipeDumpScrDir, frame, gDevice->dumpext());
		FILE *f = fopen(path, "wb");
		if (f)
		{
			gDevice->savescr(f);
			fclose(f);
		}
		else
			fprintf(stderr, "pipe dump: cannot write '%s'\n", path);
	}
	if (gPipeDumpPngDir[0])
	{
		_snprintf(path, sizeof(path), "%s" PATH_SEP "frame%06d.png",
			gPipeDumpPngDir, frame);
		if (!stbi_write_png(path, gDevice->mXRes, gDevice->mYRes, 4,
			gBitmapSpec, gDevice->mXRes * 4))
			fprintf(stderr, "pipe dump: cannot write '%s'\n", path);
	}
}

// ---------- Multithreaded --pipe workers (P2) ----------
// Each worker thread owns a ProcContext with its own Device, modifier stack
// and frame buffers (all processing globals are thread_local via gProcCtx).
struct PipeWorkerSlot
{
	std::mutex m;
	std::condition_variable cv;
	std::thread th;
	std::vector<unsigned char> in;
	std::vector<unsigned char> out;
	bool job = false;
	bool done = false;
	bool stop = false;
	bool pending = false;
};

static std::string make_processing_snapshot()
{
	build_applystack();
	JSON_Value *v = json_value_init_object();
	if (!v) return std::string();
	serialize_snapshot_to_json(json_value_get_object(v));
	char *s = json_serialize_to_string(v);
	std::string out = s ? s : "";
	if (s) json_free_serialized_string(s);
	json_value_free(v);
	return out;
}

static int run_pipe_workers(int workers, int dw, int dh, int sw, int sh, int dpixels, int spixels)
{
	if (workers < 1) workers = 1;
	if (workers > 64) workers = 64;
	std::string snapshot = make_processing_snapshot();
	ensure_spec_pal_tables();
	std::vector<PipeWorkerSlot*> slots((size_t)workers);
	for (int wi = 0; wi < workers; wi++)
	{
		PipeWorkerSlot *sl = new PipeWorkerSlot();
		slots[(size_t)wi] = sl;
		sl->out.resize((size_t)dpixels * 4);
		sl->th = std::thread([sl, snapshot, dw, dh, sw, sh, dpixels, spixels]()
		{
			ProcContext *ctx = new ProcContext();
			gProcCtx = ctx;
			JSON_Value *rv = json_parse_string(snapshot.c_str());
			if (rv)
			{
				JSON_Object *ro = json_value_get_object(rv);
				if (ro) deserialize_snapshot_from_json(ro);
				json_value_free(rv);
			}
			build_applystack();
			ctx->dirty = 0;
			ctx->dirtyPic = 0;
			unsigned int *srcBuf = 0;
			int srcCap = 0;
			for (;;)
			{
				std::unique_lock<std::mutex> lk(sl->m);
				sl->cv.wait(lk, [&] { return sl->job || sl->stop; });
				if (sl->stop && !sl->job) break;
				lk.unlock();
				if ((int)sl->in.size() == spixels * 3 && ctx->device)
				{
					ctx->sourceImageX = sw;
					ctx->sourceImageY = sh;
					if (srcCap < spixels)
					{
						free(srcBuf);
						srcBuf = (unsigned int *)malloc((size_t)spixels * 4);
						srcCap = spixels;
					}
					ctx->sourceImageData = srcBuf;
					if (srcBuf)
						core::rgb24_to_word(spixels, sl->in.data(), srcBuf);
					gSourceVersion++;
					if (sw == dw && sh == dh && srcBuf)
						memcpy(ctx->bitmapOrig, srcBuf, (size_t)dpixels * 4);
					else
					{
						for (int y = 0; y < dh; y++)
							for (int x = 0; x < dw; x++)
							{
								unsigned int pix = 0xff000000;
								if (srcBuf && x < sw && y < sh)
									pix = srcBuf[y * sw + x];
								ctx->bitmapOrig[y * dw + x] = pix;
							}
					}
					ctx->dirty = 1;
					ctx->dirtyPic = 1;
					process_image();
					ctx->device->filter();
					core::words_to_rgba_bytes(dpixels, ctx->bitmapSpec, sl->out.data());
				}
				lk.lock();
				sl->in.clear();
				sl->job = false;
				sl->done = true;
				sl->cv.notify_all();
			}
			clear_modifiers();
			if (ctx->device) { delete ctx->device; ctx->device = 0; }
			free(srcBuf);
			gProcCtx = 0;
			delete ctx;
		});
	}

	std::vector<unsigned char> readBuf((size_t)spixels * 3);
	int frame = 0, nextFlush = 0;
	while (fread(readBuf.data(), 1, (size_t)spixels * 3, stdin) == (size_t)(spixels * 3))
	{
		PipeWorkerSlot *sl = slots[(size_t)(frame % workers)];
		{
			std::unique_lock<std::mutex> lk(sl->m);
			sl->cv.wait(lk, [&] { return !sl->pending || sl->done; });
			if (sl->pending && sl->done)
			{
				fwrite(sl->out.data(), 1, (size_t)dpixels * 4, stdout);
				sl->pending = false;
				sl->done = false;
				nextFlush++;
			}
			sl->in.assign(readBuf.begin(), readBuf.end());
			sl->job = true;
			sl->done = false;
			sl->pending = true;
		}
		sl->cv.notify_one();
		frame++;
	}
	while (nextFlush < frame)
	{
		PipeWorkerSlot *sl = slots[(size_t)(nextFlush % workers)];
		{
			std::unique_lock<std::mutex> lk(sl->m);
			sl->cv.wait(lk, [&] { return !sl->pending || sl->done; });
			if (sl->pending && sl->done)
			{
				fwrite(sl->out.data(), 1, (size_t)dpixels * 4, stdout);
				sl->pending = false;
				sl->done = false;
			}
		}
		nextFlush++;
	}
	fflush(stdout);
	for (int wi = 0; wi < workers; wi++)
	{
		PipeWorkerSlot *sl = slots[(size_t)wi];
		{
			std::lock_guard<std::mutex> lk(sl->m);
			sl->stop = true;
		}
		sl->cv.notify_one();
		sl->th.join();
		delete sl;
	}
	return frame;
}

void pipe_loop()
{
	int dw = gDevice->mXRes;
	int dh = gDevice->mYRes;
	int dpixels = dw * dh;

	fprintf(stderr, "DIAG: pipe_loop() device=%s res=%dx%d pipeRes=%dx%d\n",
		gDevice ? gDevice->getname() : "NULL", dw, dh, gPipeWidth, gPipeHeight);

	// Load keyframes if provided via --keys. The shared loader sorts by
	// frame and drops duplicate frames so step/interpolation lookups work
	// regardless of entry order in the file.
	bool hasKeys = false;
	if (gPipeKeysPath[0])
	{
		int loaded = keyframe_load_keys_file(gPipeKeysPath);
		hasKeys = loaded > 0;
		if (hasKeys)
			fprintf(stderr, "DIAG: pipe_loop() loaded %d keyframes from %s\n", loaded, gPipeKeysPath);
	}

	{
		int mc = 0;
		Modifier *w = gModifierRoot;
		while (w) { mc++; w = w->mNext; }
		fprintf(stderr, "DIAG: pipe_loop() modifier count = %d\n", mc);
	}

	platform::set_binary_stdio();

	// Large buffer for stdin (read frames from decoder), default stdout (fflush per frame)
	setvbuf(stdin, NULL, _IOFBF, 16 * 1024 * 1024);

	// Use original resolution from --width/--height if provided, else device res
	int sw = gPipeWidth > 0 ? gPipeWidth : dw;
	int sh = gPipeHeight > 0 ? gPipeHeight : dh;
	int spixels = sw * sh;

	// Multithreaded path (P2): disabled for keyframe switching and frame dumps,
	// which need the serial main-context path.
	int workers = gPipeWorkers;
	if (workers > 64) workers = 64;
	if (workers > 1 && !hasKeys && !gPipeDumpScrDir[0] && !gPipeDumpPngDir[0])
	{
		int n = run_pipe_workers(workers, dw, dh, sw, sh, dpixels, spixels);
		fprintf(stderr, "DIAG: pipe_loop() workers=%d processed %d frames\n", workers, n);
		return;
	}

	unsigned char *buf = new unsigned char[spixels * 3];
	unsigned char *frame_out = new unsigned char[dpixels * 4];
	unsigned int *sourceBuf = 0;
	int sourceCap = 0;
	int frameCount = 0;
	while (fread(buf, 1, spixels * 3, stdin) == (size_t)(spixels * 3))
	{
		// Store full-resolution source for modifiers (ScalePos etc.).
		// The buffer is reused across frames; only grow it when the input
		// resolution increases.
		if (sourceCap < spixels)
		{
			free(sourceBuf);
			sourceBuf = (unsigned int *)malloc((size_t)spixels * 4);
			sourceCap = spixels;
		}
		gSourceImageData = sourceBuf;
		gSourceImageX = sw;
		gSourceImageY = sh;
		if (gSourceImageData)
			core::rgb24_to_word(spixels, buf, gSourceImageData);
			gSourceVersion++;

		// Copy center-clipped version into device buffer
		if (sw == dw && sh == dh && gSourceImageData)
		{
			memcpy(gBitmapOrig, gSourceImageData, (size_t)dpixels * 4);
		}
		else
		{
			for (int y = 0; y < dh; y++)
			{
				for (int x = 0; x < dw; x++)
				{
					unsigned int pix = 0xff000000;
					if (x < sw && y < sh && gSourceImageData)
						pix = gSourceImageData[y * sw + x];
					gBitmapOrig[y * dw + x] = pix;
				}
			}
		}

		gDirtyPic = 1;
		gDirty = 1;

		// Apply effective keyframe for this frame if keys exist
		if (hasKeys)
			keyframe_apply(frameCount);

		process_image();
		gDevice->filter();
		pipe_dump_frame(frameCount);
		gDirty = 0;
		gDirtyPic = 0;

		// Build RGBA output buffer: one fwrite + fflush per frame
		core::words_to_rgba_bytes(dpixels, gBitmapSpec, frame_out);
		fwrite(frame_out, 1, dpixels * 4, stdout);
		fflush(stdout);
		frameCount++;
	}
	delete[] frame_out;
	fprintf(stderr, "DIAG: pipe_loop() processed %d frames\n", frameCount);
	delete[] buf;
	free(sourceBuf);
	gSourceImageData = 0;
}

// Updates the cell inspector target from the currently hovered preview image
// (main Original/Modified/Result views). view: 0=Result, 1=Modified, 2=Original.
