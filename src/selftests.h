// selftests.h — hidden CLI/self-test modes (no window required).
// Extracted from main.cpp. Included before main().
#pragma once

static int run_hidden_selftests(int aParamc, char **aParams)
{
	// Hidden workspace autosave save/load self-test (CTest autosave_selftest).
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (aParams[ai] && strcmp(aParams[ai], "--autosave-selftest") == 0)
		{
			clear_modifiers();
			delete gDevice;
			gDevice = new ZXSpectrumDevice;
			gDeviceId = 0;
			RGBModifier *rgb = new RGBModifier;
			rgb->mR = 0.33f;
			addModifier(rgb);
			gOptKeyAutoCapture = true; // verify Config persistence of the option (default is off)
			std::string path = platform::path_join(
				gUserConfigDir[0] ? gUserConfigDir : gStartupCwd, "_selftest_autosave.isw");
			if (!saveworkspace_to(path.c_str()))
			{
				fprintf(stderr, "FAIL autosave: saveworkspace_to failed\n");
				return 1;
			}
			clear_modifiers();
			delete gDevice;
			gDevice = new ZXSpectrumDevice;
			loadworkspace((char *)path.c_str());
			platform::remove_file(path);
			RGBModifier *r = dynamic_cast<RGBModifier*>(gModifierRoot);
			if (!r || fabs(r->mR - 0.33f) > 1e-4f)
			{
				fprintf(stderr, "FAIL autosave: restored state mismatch\n");
				return 1;
			}
			if (!gOptKeyAutoCapture)
			{
				fprintf(stderr, "FAIL autosave: gOptKeyAutoCapture config not restored\n");
				return 1;
			}
			fprintf(stderr, "PASS autosave: workspace save/load roundtrip ok\n");
			return 0;
		}
	}

	// Hidden cell inspector self-test (CTest cell_selftest); no window required.
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (aParams[ai] && strcmp(aParams[ai], "--cell-selftest") == 0)
		{
			clear_modifiers();
			delete gDevice;
			ZXSpectrumDevice *zx = new ZXSpectrumDevice;
			gDevice = zx;
			gDeviceId = 0;
			zx->mOptCellSize = 0;
			zx->mSpectrumAttributes[0] = (unsigned char)(3 | (4 << 3) | 64);
			gBitmapOrig[0] = 0x0000C0;
			gBitmapProc[0] = 0x00C000;
			gBitmapSpec[0] = 0x000000;
			char ibuf[512];
			ibuf[0] = 0;
			zx->cell_inspect(0, 0, 0, ibuf, sizeof(ibuf));
			if (!strstr(ibuf, "attr 0x63") || !strstr(ibuf, "ink #") || !strstr(ibuf, "paper #"))
			{
				fprintf(stderr, "FAIL cell: unexpected inspect output: %s\n", ibuf);
				return 1;
			}
			zx->mOptCellSize = 1;
			if (zx->cell_height() != 4) { fprintf(stderr, "FAIL cell: cell_height != 4\n"); return 1; }
			zx->cell_inspect(999, 0, 0, ibuf, sizeof(ibuf));
			if (!strstr(ibuf, "Hover a cell")) { fprintf(stderr, "FAIL cell: invalid cell text\n"); return 1; }
			fprintf(stderr, "PASS cell: inspector attributes and cell_height ok\n");
			return 0;
		}
	}

	// Hidden fast-resize self-test (CTest resize_selftest): parallel downscale
	// must be byte-identical to stbir_resize_uint8 across dimensions/scales.
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (aParams[ai] && strcmp(aParams[ai], "--resize-selftest") == 0)
		{
			struct Case { int iw, ih, ow, oh; };
			const Case cases[] = {
				{320,200,240,150}, {256,192,128,96}, {256,192,100,75},
				{333,211,200,150}, {100,200,200,150}, {64,64,32,32},
				{63,201,150,100}, {320,200,320,150}, {320,200,319,199},
				{17,5,9,3}, {1,1,1,1}, {1000,3,500,2}, {257,193,130,97},
				// height upsampling / mixed up+down cases
				{128,96,256,192}, {256,192,384,288}, {200,100,150,200},
				{10,10,25,17}, {63,17,100,50}, {32,32,32,64}
			};
			unsigned int seed = 123456789u;
			for (size_t ci = 0; ci < sizeof(cases)/sizeof(cases[0]); ci++)
			{
				const Case &c = cases[ci];
				size_t inN = (size_t)c.iw * c.ih * 4;
				size_t outN = (size_t)c.ow * c.oh * 4;
				std::vector<unsigned char> in(inN), a(outN), b(outN);
				for (size_t i = 0; i < inN; i++)
				{
					seed = seed * 1664525u + 1013904223u;
					in[i] = (unsigned char)(seed >> 24);
				}
				if (!stbir_resize_uint8(in.data(), c.iw, c.ih, 0, a.data(), c.ow, c.oh, 0, 4))
				{
					fprintf(stderr, "FAIL resize: reference resize failed for %dx%d -> %dx%d\n", c.iw, c.ih, c.ow, c.oh);
					return 1;
				}
				if (!fast_stbir_resize_uint8(in.data(), c.iw, c.ih, 0, b.data(), c.ow, c.oh, 0, 4))
				{
					fprintf(stderr, "FAIL resize: fast path declined %dx%d -> %dx%d\n", c.iw, c.ih, c.ow, c.oh);
					return 1;
				}
				if (memcmp(a.data(), b.data(), outN) != 0)
				{
					fprintf(stderr, "FAIL resize: mismatch for %dx%d -> %dx%d\n", c.iw, c.ih, c.ow, c.oh);
					return 1;
				}
			}
			fprintf(stderr, "PASS resize: parallel resize is byte-identical to stbir_resize_uint8\n");
			return 0;
		}
	}

	// Hidden parameter-sanity self-test (CTest params_selftest): malformed
	// device options and out-of-range modifier parameters must be clamped.
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (aParams[ai] && strcmp(aParams[ai], "--params-selftest") == 0)
		{
			const char *badZx =
				"{\"Config\":{\"gDeviceId\":999},\"Device\":{\"Name\":\"ZXSpectrum\","
				"\"mOptCellSize\":-5,\"mOptWidthCells\":99999,\"mOptHeightCells\":-7,"
				"\"mOptPaper\":999,\"mOptEmptyCellInkColor\":999,\"mOptConversionMode\":999,"
				"\"mOptAttribOrder\":999,\"mOptBright\":1e30,\"mOptPivotBias\":-1e30},\"Stack\":{}}";
			JSON_Value *v = json_parse_string(badZx);
			JSON_Object *o = v ? json_value_get_object(v) : NULL;
			if (!o) { fprintf(stderr, "FAIL params: bad zx json\n"); return 1; }
			deserialize_snapshot_from_json(o);
			json_value_free(v);
			ZXSpectrumDevice *zx = dynamic_cast<ZXSpectrumDevice*>(gDevice);
			if (gDeviceId != 0 || !zx || zx->mXRes < 8 || zx->mXRes > 1024 ||
				zx->mYRes < 8 || zx->mYRes > 512 || zx->mOptCellSize != 0 ||
				zx->mOptPaper != 8 || zx->mOptEmptyCellInkColor != 7 ||
				zx->mOptConversionMode != 3 || zx->mOptAttribOrder != 1)
			{
				fprintf(stderr, "FAIL params: zx device options not clamped (dev=%d %dx%d)\n",
					gDeviceId, gDevice ? gDevice->mXRes : 0, gDevice ? gDevice->mYRes : 0);
				return 1;
			}
			const char *badC64 =
				"{\"Config\":{\"gDeviceId\":3},\"Device\":{\"Name\":\"C64Hires\","
				"\"mOptCellSize\":99,\"mOptWidthCells\":-999,\"mOptHeightCells\":99999,"
				"\"mOptPaper\":999,\"mOptAttribOrder\":99},\"Stack\":{}}";
			v = json_parse_string(badC64);
			o = v ? json_value_get_object(v) : NULL;
			if (!o) { fprintf(stderr, "FAIL params: bad c64 json\n"); return 1; }
			deserialize_snapshot_from_json(o);
			json_value_free(v);
			if (gDeviceId != 3 || !gDevice || gDevice->mXRes < 8 || gDevice->mXRes > 1024 ||
				gDevice->mYRes < 8 || gDevice->mYRes > 512)
			{
				fprintf(stderr, "FAIL params: c64 device options not clamped\n");
				return 1;
			}

			// Modifier parameter stress: all of these must clamp/guard safely.
			clear_modifiers();
			delete gDevice;
			gDevice = new ZXSpectrumDevice;
			gDeviceId = 0;
			int n = gDevice->mXRes * gDevice->mYRes;
			for (int i = 0; i < n; i++) gBitmapOrig[i] = 0xff804020u;
			if (gSourceImageData) { free(gSourceImageData); gSourceImageData = 0; }
			gSourceImageX = 64;
			gSourceImageY = 48;
			gSourceImageData = (unsigned int *)malloc((size_t)gSourceImageX * gSourceImageY * 4);
			for (int i = 0; i < gSourceImageX * gSourceImageY; i++) gSourceImageData[i] = 0xff804020u;
			gSourceVersion++;
			QuantizeModifier *q = new QuantizeModifier;
			q->mLevels = 1000;
			q->mScale = -100.0f;
			q->mRange = -5.0f;
			addModifier(q);
			BlurModifier *bl = new BlurModifier;
			bl->mAreaX = -10;
			bl->mAreaY = 100000;
			addModifier(bl);
			MinmaxModifier *mm = new MinmaxModifier;
			mm->mAreaX = -10;
			mm->mAreaY = 100000;
			addModifier(mm);
			ScalePosModifier *sp = new ScalePosModifier;
			sp->mScale = 1e9f;
			sp->mX = 2000000000;
			sp->mY = -2000000000;
			addModifier(sp);
			CurveModifier *cv = new CurveModifier;
			cv->mPoints[0].x = 0.0f; cv->mPoints[0].y = 0.0f;
			cv->mPoints[1].x = 0.0f; cv->mPoints[1].y = 1.0f; // duplicate x (denom 0)
			cv->mPoints[2].x = 1.0f; cv->mPoints[2].y = 0.0f;
			cv->mPoints[3].x = -1.0f;
			addModifier(cv);
			gDirty = 1;
			gDirtyPic = 1;
			process_image();
			gDevice->filter();

			// Degenerate ordered/mono gradients with huge gradient size.
			clear_modifiers();
			OrderedDitherModifier *od = new OrderedDitherModifier;
			od->mMatrix = LD_ORDERED_FIXED + 2;
			od->mGradSize = 1000000;
			od->mGradA = 0.0f; od->mGradB = 0.0f; od->mGradC = 1e30f;
			od->mVarStep = 1000000;
			od->mXOfs = 1000000; od->mYOfs = -1000000;
			addModifier(od);
			MonoDitherModifier *md = new MonoDitherModifier;
			md->mFamily = 10;
			md->mOrdMatrix = 999;
			md->mOrdGradSize = -50;
			md->mOrdGradA = -1e30f; md->mOrdGradB = 1e30f; md->mOrdGradC = 1e30f;
			addModifier(md);
			gDirty = 1;
			gDirtyPic = 1;
			process_image();
			gDevice->filter();

			clear_modifiers();
			free(gSourceImageData);
			gSourceImageData = 0;
			fprintf(stderr, "PASS params: device/modifier parameters clamped safely\n");
			return 0;
		}
	}

	// Hidden ordered-dither self-test (CTest ordered_selftest): degenerate
	// Interleaved Gradient parameters (A=0/B=0 => libdither returns NULL)
	// must not crash OrderedDither or MonoDither.
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (aParams[ai] && strcmp(aParams[ai], "--ordered-selftest") == 0)
		{
			clear_modifiers();
			delete gDevice;
			gDevice = new ZXSpectrumDevice;
			gDeviceId = 0;
			int n = gDevice->mXRes * gDevice->mYRes;
			for (int i = 0; i < n; i++) gBitmapOrig[i] = 0xff0000ffu;
			OrderedDitherModifier *od = new OrderedDitherModifier;
			od->mMatrix = LD_ORDERED_FIXED + 2;
			od->mGradSize = 45;
			od->mGradA = 0.0f;
			od->mGradB = 0.0f;
			od->mGradC = 52.511f;
			od->mXOfs = 18;
			od->mYOfs = 18;
			od->mSigma = 0.138f;
			od->mSeed = 3881;
			od->mCompare = 1;
			od->mV = 0.952f;
			addModifier(od);
			MonoDitherModifier *md = new MonoDitherModifier;
			md->mFamily = 10;
			md->mOrdMatrix = LD_ORDERED_FIXED + 2;
			md->mOrdGradSize = 16;
			md->mOrdGradA = 0.0f;
			md->mOrdGradB = 0.0f;
			md->mOrdGradC = 50.0f;
			addModifier(md);
			gDirty = 1;
			gDirtyPic = 1;
			process_image();
			gDevice->filter();
			if (gBitmapSpec[0] == 0)
			{
				fprintf(stderr, "FAIL ordered: degenerate gradient produced empty frame\n");
				return 1;
			}
			clear_modifiers();
			fprintf(stderr, "PASS ordered: degenerate gradient matrices fall back safely\n");
			return 0;
		}
	}

	// Hidden async preview self-test (CTest preview_selftest): a new source
	// frame in the worker must invalidate per-thread modifier caches (ScalePos).
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (aParams[ai] && strcmp(aParams[ai], "--preview-selftest") == 0)
		{
			clear_modifiers();
			delete gDevice;
			gDevice = new ZXSpectrumDevice;
			gDeviceId = 0;
			ScalePosModifier *sp = new ScalePosModifier;
			sp->mX = 0; sp->mY = 0; sp->mScale = 1.0f; sp->mHQ = false;
			addModifier(sp);
			int vw = 256, vh = 192;
			if (gSourceImageData) { free(gSourceImageData); gSourceImageData = 0; }
			gSourceImageData = (unsigned int *)malloc((size_t)vw * vh * 4);
			if (!gSourceImageData)
			{
				fprintf(stderr, "FAIL preview: source alloc failed\n");
				return 1;
			}
			gSourceImageX = vw;
			gSourceImageY = vh;
			for (int i = 0; i < vw * vh; i++) gSourceImageData[i] = 0xff0000ffu; // red
			gSourceVersion++;
			gImageEpoch = 0;
			gBitmapSpec[0] = 0;
			gDirty = 1;
			gDirtyPic = 1;
			preview_async_submit();
			gDirty = 0;
			gDirtyPic = 0;
			unsigned int epoch = gImageEpoch;
			for (int t = 0; t < 2000 && gImageEpoch == epoch; t++)
			{
				preview_async_poll();
				std::this_thread::sleep_for(std::chrono::milliseconds(1));
			}
			unsigned int col1 = gBitmapSpec[0];
			ZXSpectrumDevice *zx = dynamic_cast<ZXSpectrumDevice*>(gDevice);
			unsigned char attr1 = zx ? zx->mSpectrumAttributes[0] : 0;
			unsigned char bitm1 = zx ? zx->mSpectrumBitmap[0] : 0;
			if (gImageEpoch == epoch || col1 == 0)
			{
				fprintf(stderr, "FAIL preview: first async frame not applied (epoch=%u col=%08x)\n",
					gImageEpoch, col1);
				preview_async_stop();
				return 1;
			}
			if (!zx || (attr1 == 0 && bitm1 == 0))
			{
				fprintf(stderr, "FAIL preview: device attribute/bitmap state not restored\n");
				preview_async_stop();
				return 1;
			}
			for (int i = 0; i < vw * vh; i++) gSourceImageData[i] = 0xff00ff00u; // green
			gSourceVersion++;
			epoch = gImageEpoch;
			gDirty = 1;
			gDirtyPic = 1;
			preview_async_submit();
			gDirty = 0;
			gDirtyPic = 0;
			for (int t = 0; t < 2000 && gImageEpoch == epoch; t++)
			{
				preview_async_poll();
				std::this_thread::sleep_for(std::chrono::milliseconds(1));
			}
			unsigned int col2 = gBitmapSpec[0];
			if (gImageEpoch == epoch || col2 == col1)
			{
				fprintf(stderr, "FAIL preview: frame did not update (col1=%08x col2=%08x)\n", col1, col2);
				preview_async_stop();
				return 1;
			}
			if (zx->mSpectrumAttributes[0] == attr1 && zx->mSpectrumBitmap[0] == bitm1)
			{
				fprintf(stderr, "FAIL preview: device attribute/bitmap state did not update\n");
				preview_async_stop();
				return 1;
			}
			preview_async_stop();
			free(gSourceImageData);
			gSourceImageData = 0;
			clear_modifiers();
			fprintf(stderr, "PASS preview: async worker updates frames (ScalePos cache invalidated)\n");
			return 0;
		}
	}

	// Hidden preset list self-test (CTest preset_selftest); no window required.
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (aParams[ai] && strcmp(aParams[ai], "--preset-selftest") == 0)
		{
			clear_modifiers();
			delete gDevice;
			gDevice = new ZXSpectrumDevice;
			gDeviceId = 0;
			RGBModifier *rgb = new RGBModifier;
			rgb->mR = 0.4f;
			addModifier(rgb);
			build_applystack();
			if (!preset_save_named("_selftest_preset"))
			{
				fprintf(stderr, "FAIL preset: save failed\n");
				return 1;
			}
			std::vector<std::string> names;
			preset_list_names(names);
			bool found = false;
			for (size_t i = 0; i < names.size(); i++)
				if (names[i] == "_selftest_preset") found = true;
			if (!found)
			{
				fprintf(stderr, "FAIL preset: saved preset not listed\n");
				return 1;
			}
			clear_modifiers();
			delete gDevice;
			gDevice = new ZXSpectrumDevice;
			std::string dir;
			preset_dir_path(dir);
			std::string p = platform::path_join(dir, "_selftest_preset.json");
			if (!loadpreset_file(p.c_str()))
			{
				fprintf(stderr, "FAIL preset: load failed\n");
				platform::remove_file(p);
				return 1;
			}
			RGBModifier *r = dynamic_cast<RGBModifier*>(gModifierRoot);
			if (!r || fabs(r->mR - 0.4f) > 1e-4f)
			{
				fprintf(stderr, "FAIL preset: restored mR mismatch\n");
				platform::remove_file(p);
				return 1;
			}
			platform::remove_file(p);
			fprintf(stderr, "PASS preset: save/list/load ok\n");
			return 0;
		}
	}

	// Hidden Undo/Redo self-test (CTest history_selftest); no window required.
	for (int ai = 1; ai < aParamc; ai++)
	{
		if (aParams[ai] && strcmp(aParams[ai], "--history-selftest") == 0)
		{
			clear_modifiers();
			delete gDevice;
			gDevice = new ZXSpectrumDevice;
			gDeviceId = 0;
			history_reset();
			auto fail = [](const char *msg, int a, int b) -> int
			{
				fprintf(stderr, "FAIL history: %s (got %d, expected %d)\n", msg, a, b);
				return 1;
			};
			RGBModifier *rgb = new RGBModifier;
			rgb->mR = 0.25f;
			addModifier(rgb);
			gDirty = 1;
			history_note_change();
			history_commit_pending();
			if (s_undoStack.size() != 1) return fail("undo count after add", (int)s_undoStack.size(), 1);
			rgb->mR = 0.75f;
			gDirty = 1;
			history_note_change();
			history_commit_pending();
			if (s_undoStack.size() != 2) return fail("undo count after edit", (int)s_undoStack.size(), 2);
			// undo edit: back to 0.25
			history_undo();
			RGBModifier *r1 = dynamic_cast<RGBModifier*>(gModifierRoot);
			if (!r1) return fail("stack after undo", 0, 1);
			if (fabs(r1->mR - 0.25f) > 1e-4f) return fail("mR after undo1", (int)(r1->mR * 1000), 250);
			if (s_redoStack.size() != 1) return fail("redo count after undo1", (int)s_redoStack.size(), 1);
			// undo add: empty stack
			history_undo();
			if (gModifierRoot != 0) return fail("stack after undo2", 1, 0);
			// redo add then redo edit: 0.75
			history_redo();
			history_redo();
			RGBModifier *r2 = dynamic_cast<RGBModifier*>(gModifierRoot);
			if (!r2) return fail("stack after redo", 0, 1);
			if (fabs(r2->mR - 0.75f) > 1e-4f) return fail("mR after redo2", (int)(r2->mR * 1000), 750);
			// debounced burst of edits -> single undo step
			size_t before = s_undoStack.size();
			r2->mR = 0.10f; history_note_change();
			r2->mR = 0.20f; history_note_change();
			r2->mR = 0.30f; history_note_change();
			history_commit_pending();
			if (s_undoStack.size() != before + 1) return fail("debounced burst undo count", (int)s_undoStack.size(), (int)before + 1);
			history_undo();
			RGBModifier *r3 = dynamic_cast<RGBModifier*>(gModifierRoot);
			if (!r3 || fabs(r3->mR - 0.75f) > 1e-4f) return fail("mR after burst undo", r3 ? (int)(r3->mR * 1000) : -1, 750);
			fprintf(stderr, "PASS history: undo/redo and debounced burst ok\n");
			return 0;
		}
	}
	return -1;
}
