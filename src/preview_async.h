// preview_async.h — asynchronous GUI preview worker (ProcContext +
// drop-frame by generation, GL updates on main thread). Extracted from main.cpp.
#pragma once

// ---------- Asynchronous GUI preview (P2) ----------
struct PreviewAsyncState
{
	std::mutex m;
	std::condition_variable cv;
	std::thread th;
	bool started = false;
	bool stop = false;
	bool hasPending = false;
	unsigned int pendingGen = 0;
	std::string pendingSnapshot;
	std::vector<unsigned int> pendingSrc;
	int psw = 0, psh = 0;
	bool hasResult = false;
	unsigned int resultGen = 0;
	int rw = 0, rh = 0;
	std::vector<unsigned int> rOrig, rProc, rSpec;
	std::vector<unsigned char> rDevState;
	unsigned int nextGen = 0;
};
static PreviewAsyncState gPreviewAsync;

static void preview_async_thread()
{
	ProcContext *ctx = new ProcContext();
	gProcCtx = ctx;
	unsigned int *srcBuf = 0;
	int srcCap = 0;
	std::string workerSnapshot;
	for (;;)
	{
		std::string snap;
		std::vector<unsigned int> src;
		int sw = 0, sh = 0;
		unsigned int gen = 0;
		{
			std::unique_lock<std::mutex> lk(gPreviewAsync.m);
			gPreviewAsync.cv.wait(lk, [&] { return gPreviewAsync.stop || gPreviewAsync.hasPending; });
			if (gPreviewAsync.stop && !gPreviewAsync.hasPending) break;
			snap = std::move(gPreviewAsync.pendingSnapshot);
			src = std::move(gPreviewAsync.pendingSrc);
			sw = gPreviewAsync.psw;
			sh = gPreviewAsync.psh;
			gen = gPreviewAsync.pendingGen;
			gPreviewAsync.hasPending = false;
		}
		if (ctx->device == 0 || snap != workerSnapshot)
		{
			JSON_Value *rv = json_parse_string(snap.c_str());
			if (rv)
			{
				JSON_Object *ro = json_value_get_object(rv);
				if (ro) deserialize_snapshot_from_json(ro);
				json_value_free(rv);
			}
			build_applystack();
			workerSnapshot = snap;
		}
		ctx->dirty = 0;
		ctx->dirtyPic = 0;
		if (ctx->device && sw > 0 && sh > 0)
		{
			int n = sw * sh;
			if (srcCap < n)
			{
				free(srcBuf);
				srcBuf = (unsigned int *)malloc((size_t)n * 4);
				srcCap = n;
			}
			ctx->sourceImageX = sw;
			ctx->sourceImageY = sh;
			ctx->sourceImageData = srcBuf;
			if (srcBuf && (int)src.size() >= n)
				memcpy(srcBuf, src.data(), (size_t)n * 4);
			int dw = ctx->device->mXRes, dh = ctx->device->mYRes;
			int dp = dw * dh;
			if (sw == dw && sh == dh && srcBuf)
				memcpy(ctx->bitmapOrig, srcBuf, (size_t)dp * 4);
			else
			{
				for (int y = 0; y < dh; y++)
					for (int x = 0; x < dw; x++)
						ctx->bitmapOrig[y * dw + x] = (srcBuf && x < sw && y < sh)
							? srcBuf[y * sw + x] : 0xff000000u;
			}
			ctx->dirty = 1;
			ctx->dirtyPic = 1;
			// New source frame in this worker: invalidate per-thread modifiers
			// caches (ScalePos resample cache is keyed by gSourceVersion).
			gSourceVersion++;
			process_image();
			ctx->device->filter();
			std::vector<unsigned int> ro(ctx->bitmapOrig, ctx->bitmapOrig + dp);
			std::vector<unsigned int> rp(ctx->bitmapProc, ctx->bitmapProc + dp);
			std::vector<unsigned int> rs(ctx->bitmapSpec, ctx->bitmapSpec + dp);
			std::vector<unsigned char> rst;
			ctx->device->snapshot_preview_state(rst);
			{
				std::lock_guard<std::mutex> lk(gPreviewAsync.m);
				gPreviewAsync.resultGen = gen;
				gPreviewAsync.rw = dw;
				gPreviewAsync.rh = dh;
				gPreviewAsync.rOrig.swap(ro);
				gPreviewAsync.rProc.swap(rp);
				gPreviewAsync.rSpec.swap(rs);
				gPreviewAsync.rDevState.swap(rst);
				gPreviewAsync.hasResult = true;
			}
		}
	}
	clear_modifiers();
	if (ctx->device) { delete ctx->device; ctx->device = 0; }
	free(srcBuf);
	gProcCtx = 0;
	delete ctx;
}

static void preview_async_submit()
{
	if (!gPreviewAsync.started)
	{
		gPreviewAsync.started = true;
		gPreviewAsync.stop = false;
		gPreviewAsync.th = std::thread(preview_async_thread);
	}
	if (!gSourceImageData || !gDevice) return;
	std::string snap = make_processing_snapshot();
	std::lock_guard<std::mutex> lk(gPreviewAsync.m);
	gPreviewAsync.pendingSnapshot = snap;
	gPreviewAsync.psw = gSourceImageX;
	gPreviewAsync.psh = gSourceImageY;
	int n = gSourceImageX * gSourceImageY;
	if (n > 0)
		gPreviewAsync.pendingSrc.assign(gSourceImageData, gSourceImageData + n);
	gPreviewAsync.pendingGen = ++gPreviewAsync.nextGen;
	gPreviewAsync.hasPending = true;
	gPreviewAsync.cv.notify_one();
}

static void preview_async_poll()
{
	if (!gPreviewAsync.started) return;
	std::vector<unsigned int> ro, rp, rs;
	std::vector<unsigned char> rst;
	int rw = 0, rh = 0;
	unsigned int gen = 0;
	{
		std::lock_guard<std::mutex> lk(gPreviewAsync.m);
		if (!gPreviewAsync.hasResult) return;
		gPreviewAsync.hasResult = false;
		gen = gPreviewAsync.resultGen;
		rw = gPreviewAsync.rw;
		rh = gPreviewAsync.rh;
		ro.swap(gPreviewAsync.rOrig);
		rp.swap(gPreviewAsync.rProc);
		rs.swap(gPreviewAsync.rSpec);
		rst.swap(gPreviewAsync.rDevState);
	}
	if (gen != gPreviewAsync.nextGen) return; // stale (dropped frame)
	if (!gDevice || gDevice->mXRes != rw || gDevice->mYRes != rh) return;
	int n = rw * rh;
	if ((int)ro.size() != n || (int)rp.size() != n || (int)rs.size() != n) return;
	memcpy(gBitmapOrig, ro.data(), (size_t)n * 4);
	memcpy(gBitmapProc, rp.data(), (size_t)n * 4);
	memcpy(gBitmapSpec, rs.data(), (size_t)n * 4);
	gDevice->restore_preview_state(rst);
	gImageEpoch++;
	update_texture(gTextureOrig, gBitmapOrig);
	update_texture(gTextureProc, gBitmapProc);
	update_texture(gTextureSpec, gBitmapSpec);
	gHistCacheValid = false;
}

static void preview_async_stop()
{
	if (!gPreviewAsync.started) return;
	{
		std::lock_guard<std::mutex> lk(gPreviewAsync.m);
		gPreviewAsync.stop = true;
	}
	gPreviewAsync.cv.notify_one();
	if (gPreviewAsync.th.joinable())
		gPreviewAsync.th.join();
	gPreviewAsync.started = false;
}
