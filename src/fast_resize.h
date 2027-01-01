// fast_resize.h — exact parallel fast path for stb_image_resize downsampling.
// Included after stb_image_resize.h (implementation) in main.cpp.
//
// The math is identical to stb's own downsampling path (same filter
// coefficients, same per-output accumulation order), but horizontal rows and
// vertical output rows are processed in parallel, so the result is
// byte-identical to stbir_resize_uint8.
#pragma once

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstring>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

class FastResizePool
{
public:
	static FastResizePool &instance()
	{
		static FastResizePool p;
		return p;
	}

	void parallel_for(int count, const std::function<void(int, int)> &fn)
	{
		if (count <= 0) return;
		int hw = (int)std::thread::hardware_concurrency();
		if (hw <= 1 || count <= 1)
		{
			fn(0, count);
			return;
		}
		int maxThreads = hw > 8 ? 8 : hw;
		int chunks = maxThreads < count ? maxThreads : count;
		if (chunks <= 1)
		{
			fn(0, count);
			return;
		}
		Batch batch;
		batch.remaining = chunks - 1;
		{
			std::lock_guard<std::mutex> lk(m);
			start_workers_locked();
			for (int c = 1; c < chunks; c++)
			{
				int begin = (int)((long long)count * c / chunks);
				int end = (int)((long long)count * (c + 1) / chunks);
				if (begin < end)
					jobs.push_back(Job{ &fn, begin, end, &batch });
			}
			cv.notify_all();
		}
		int firstEnd = (int)((long long)count / chunks);
		fn(0, firstEnd);
		{
			std::unique_lock<std::mutex> lk(batch.m);
			batch.cv.wait(lk, [&] { return batch.done; });
		}
	}

private:
	struct Batch
	{
		std::mutex m;
		std::condition_variable cv;
		int remaining;
		bool done;
		Batch() : remaining(0), done(false) {}
	};

	struct Job
	{
		const std::function<void(int, int)> *fn;
		int begin, end;
		Batch *batch;
	};

	FastResizePool() : started(false), stop(false) {}

	~FastResizePool()
	{
		{
			std::lock_guard<std::mutex> lk(m);
			stop = true;
		}
		cv.notify_all();
		for (size_t i = 0; i < workers.size(); i++)
			if (workers[i].joinable())
				workers[i].join();
	}

	void start_workers_locked()
	{
		if (started) return;
		started = true;
		int hw = (int)std::thread::hardware_concurrency();
		int n = hw > 8 ? 8 : hw;
		if (n < 2) n = 2;
		for (int i = 1; i < n; i++)
			workers.push_back(std::thread([this] { worker_main(); }));
	}

	void worker_main()
	{
		for (;;)
		{
			Job job;
			{
				std::unique_lock<std::mutex> lk(m);
				cv.wait(lk, [&] { return stop || !jobs.empty(); });
				if (stop && jobs.empty()) return;
				job = jobs.back();
				jobs.pop_back();
			}
			(*job.fn)(job.begin, job.end);
			{
				std::lock_guard<std::mutex> lk(job.batch->m);
				if (--job.batch->remaining == 0)
				{
					job.batch->done = true;
					job.batch->cv.notify_all();
				}
			}
		}
	}

	std::mutex m;
	std::condition_variable cv;
	std::vector<Job> jobs;
	std::vector<std::thread> workers;
	bool started;
	bool stop;
};

static bool fast_stbir_resize_uint8(const unsigned char *input_pixels, int input_w, int input_h,
	int input_stride_in_bytes, unsigned char *output_pixels, int output_w, int output_h,
	int output_stride_in_bytes, int num_channels)
{
	if (!input_pixels || !output_pixels) return false;
	if (input_w <= 0 || input_h <= 0 || output_w <= 0 || output_h <= 0) return false;
	if (num_channels < 1 || num_channels > STBIR_MAX_CHANNELS) return false;

	stbir__info info;
	stbir__setup(&info, input_w, input_h, output_w, output_h, num_channels);
	stbir__calculate_transform(&info, 0, 0, 1, 1, NULL);
	stbir__choose_filter(&info, STBIR_FILTER_DEFAULT, STBIR_FILTER_DEFAULT);
	bool heightUp = stbir__use_height_upsampling(&info) != 0;

	info.input_data = input_pixels;
	info.input_stride_bytes = input_stride_in_bytes ? input_stride_in_bytes : num_channels * input_w;
	info.output_data = output_pixels;
	info.output_stride_bytes = output_stride_in_bytes ? output_stride_in_bytes : num_channels * output_w;
	info.alpha_channel = -1;
	info.flags = STBIR_FLAG_ALPHA_USES_COLORSPACE | STBIR_FLAG_ALPHA_PREMULTIPLIED;
	info.type = STBIR_TYPE_UINT8;
	info.edge_horizontal = STBIR_EDGE_CLAMP;
	info.edge_vertical = STBIR_EDGE_CLAMP;
	info.colorspace = STBIR_COLORSPACE_LINEAR;
	info.horizontal_coefficient_width = stbir__get_coefficient_width(info.horizontal_filter, info.horizontal_scale);
	info.vertical_coefficient_width = stbir__get_coefficient_width(info.vertical_filter, info.vertical_scale);
	info.horizontal_filter_pixel_width = stbir__get_filter_pixel_width(info.horizontal_filter, info.horizontal_scale);
	info.vertical_filter_pixel_width = stbir__get_filter_pixel_width(info.vertical_filter, info.vertical_scale);
	info.horizontal_filter_pixel_margin = stbir__get_filter_pixel_margin(info.horizontal_filter, info.horizontal_scale);
	info.vertical_filter_pixel_margin = stbir__get_filter_pixel_margin(info.vertical_filter, info.vertical_scale);
	info.horizontal_num_contributors = stbir__get_contributors(info.horizontal_scale, info.horizontal_filter, input_w, output_w);
	info.vertical_num_contributors = stbir__get_contributors(info.vertical_scale, info.vertical_filter, input_h, output_h);
	info.decode_buffer_pixels = input_w + info.horizontal_filter_pixel_margin * 2;
	info.ring_buffer_length_bytes = output_w * num_channels * (int)sizeof(float);

	std::vector<stbir__contributors> hcontrib((size_t)info.horizontal_num_contributors);
	std::vector<float> hcoef((size_t)stbir__get_total_horizontal_coefficients(&info));
	std::vector<stbir__contributors> vcontrib((size_t)info.vertical_num_contributors);
	std::vector<float> vcoef((size_t)stbir__get_total_vertical_coefficients(&info));
	info.horizontal_contributors = hcontrib.data();
	info.horizontal_coefficients = hcoef.data();
	info.vertical_contributors = vcontrib.data();
	info.vertical_coefficients = vcoef.data();
	stbir__calculate_filters(&info, info.horizontal_contributors, info.horizontal_coefficients,
		info.horizontal_filter, info.horizontal_scale, info.horizontal_shift, input_w, output_w);
	stbir__calculate_filters(&info, info.vertical_contributors, info.vertical_coefficients,
		info.vertical_filter, info.vertical_scale, info.vertical_shift, input_h, output_h);

	// Source scanlines needed by the vertical pass.
	// Height downsample: vertical contributors are indexed by input scanline
	// (with margin), and each contributor scatters into output rows.
	// Height upsample: contributors are indexed by output row, and each gathers
	// from input scanlines.
	int srcFirst = 0, srcCount = 0;
	if (!heightUp)
	{
		srcFirst = -info.vertical_filter_pixel_margin;
		srcCount = info.vertical_num_contributors;
	}
	else
	{
		int mn = 0, mx = 0;
		for (int k = 0; k < info.vertical_num_contributors; k++)
		{
			if (k == 0 || vcontrib[(size_t)k].n0 < mn) mn = vcontrib[(size_t)k].n0;
			if (k == 0 || vcontrib[(size_t)k].n1 > mx) mx = vcontrib[(size_t)k].n1;
		}
		srcFirst = mn;
		srcCount = mx - mn + 1;
	}
	const int rowFloats = output_w * num_channels;
	const int decodeFloats = (input_w + info.horizontal_filter_pixel_margin * 2) * num_channels;
	std::vector<float> horizontal((size_t)srcCount * (size_t)rowFloats);
	const int decodeType = STBIR__DECODE(STBIR_TYPE_UINT8, STBIR_COLORSPACE_LINEAR);

	auto horizontal_rows = [&](int begin, int end)
	{
		static thread_local std::vector<float> decodeBuf;
		if ((int)decodeBuf.size() < decodeFloats)
			decodeBuf.resize((size_t)decodeFloats);
		stbir__info local = info;
		local.decode_buffer = decodeBuf.data();
		for (int y = begin; y < end; y++)
		{
			float *dst = horizontal.data() + (size_t)y * (size_t)rowFloats;
			memset(dst, 0, (size_t)rowFloats * sizeof(float));
			int sourceY = srcFirst + y;
			stbir__decode_scanline(&local, sourceY);
			if (stbir__use_width_upsampling(&info))
				stbir__resample_horizontal_upsample(&local, sourceY, dst);
			else
				stbir__resample_horizontal_downsample(&local, sourceY, dst);
		}
	};

	auto vertical_rows = [&](int begin, int end)
	{
		static thread_local std::vector<float> encodeBuf;
		if ((int)encodeBuf.size() < rowFloats)
			encodeBuf.resize((size_t)rowFloats);
		stbir__info local = info;
		for (int k = begin; k < end; k++)
		{
			memset(encodeBuf.data(), 0, (size_t)rowFloats * sizeof(float));
			if (!heightUp)
			{
				for (int y = 0; y < srcCount; y++)
				{
					const stbir__contributors &c = vcontrib[(size_t)y];
					if (k < c.n0 || k > c.n1) continue;
					float coeff = vcoef[(size_t)info.vertical_coefficient_width * (size_t)y + (size_t)(k - c.n0)];
					const float *src = horizontal.data() + (size_t)y * (size_t)rowFloats;
					for (int i = 0; i < rowFloats; i++)
						encodeBuf[(size_t)i] += src[i] * coeff;
				}
			}
			else
			{
				const stbir__contributors &c = vcontrib[(size_t)k];
				for (int sy = c.n0; sy <= c.n1; sy++)
				{
					float coeff = vcoef[(size_t)info.vertical_coefficient_width * (size_t)k + (size_t)(sy - c.n0)];
					const float *src = horizontal.data() + (size_t)(sy - srcFirst) * (size_t)rowFloats;
					for (int i = 0; i < rowFloats; i++)
						encodeBuf[(size_t)i] += src[i] * coeff;
				}
			}
			char *out = (char *)output_pixels + (size_t)k * (size_t)info.output_stride_bytes;
			stbir__encode_scanline(&local, output_w, out, encodeBuf.data(), num_channels, -1, decodeType);
		}
	};

	long long work = (long long)srcCount * rowFloats;
	bool usePool = work >= 65536;
	if (usePool)
	{
		FastResizePool::instance().parallel_for(srcCount, horizontal_rows);
		FastResizePool::instance().parallel_for(output_h, vertical_rows);
	}
	else
	{
		horizontal_rows(0, srcCount);
		vertical_rows(0, output_h);
	}
	return true;
}
