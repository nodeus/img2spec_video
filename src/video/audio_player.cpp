#include "audio_player.h"

#include "platform/process.h"

#include <SDL.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>

namespace video
{
	struct AudioPlayer::Impl
	{
		SDL_AudioDeviceID dev;
		int freq;
		std::thread worker;
		std::mutex m;              // guards pending
		std::mutex stream_mutex;   // guards active_proc
		platform::Process* active_proc;
		std::vector<unsigned char> pending;
		std::atomic<bool> stop_flag;
		std::atomic<bool> active_flag;
		std::atomic<bool> worker_done;

		Impl()
			: dev(0), freq(48000), active_proc(NULL),
			  stop_flag(false), active_flag(false), worker_done(true)
		{
		}

		~Impl()
		{
			shutdown();
		}

		bool open_device()
		{
			if (dev)
				return true;
			if (!(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO))
			{
				if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
					return false;
			}
			SDL_AudioSpec want;
			SDL_zero(want);
			want.freq = 48000;
			want.format = AUDIO_S16SYS;
			want.channels = 2;
			want.samples = 1024;
			SDL_AudioSpec have;
			SDL_zero(have);
			SDL_AudioDeviceID id = SDL_OpenAudioDevice(NULL, 0, &want, &have,
				SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
			if (!id)
				return false;
			if (have.format != AUDIO_S16SYS || have.channels != 2)
			{
				SDL_CloseAudioDevice(id);
				return false;
			}
			dev = id;
			freq = (have.freq > 0) ? have.freq : 48000;
			SDL_PauseAudioDevice(dev, 1);
			return true;
		}

		void thread_main(std::string filename, double start_seconds, double duration_seconds)
		{
			char ss[64], dur[64], ar[32];
			std::snprintf(ss, sizeof(ss), "%.3f", start_seconds > 0.0 ? start_seconds : 0.0);
			std::snprintf(ar, sizeof(ar), "%d", freq);
			std::vector<std::string> args;
			args.push_back("ffmpeg");
			args.push_back("-nostdin");
			args.push_back("-ss");
			args.push_back(ss);
			args.push_back("-i");
			args.push_back(filename);
			if (duration_seconds >= 0.0)
			{
				std::snprintf(dur, sizeof(dur), "%.3f", duration_seconds);
				args.push_back("-t");
				args.push_back(dur);
			}
			args.push_back("-vn");
			args.push_back("-sn");
			args.push_back("-dn");
			args.push_back("-f");
			args.push_back("s16le");
			args.push_back("-acodec");
			args.push_back("pcm_s16le");
			args.push_back("-ac");
			args.push_back("2");
			args.push_back("-ar");
			args.push_back(ar);
			args.push_back("-v");
			args.push_back("error");
			args.push_back("-");

			if (stop_flag.load())
			{
				worker_done.store(true);
				return;
			}
			platform::PipeStream* pipe = NULL;
			platform::Process* proc = NULL;
			if (!platform::spawn_stdout_pipe(args, true, &pipe, &proc))
			{
				worker_done.store(true);
				return;
			}
			{
				std::lock_guard<std::mutex> lk(stream_mutex);
				active_proc = proc;
			}

			std::vector<unsigned char> buf(8192);
			const size_t kMaxPending = 65536;
			while (!stop_flag.load())
			{
				bool full = false;
				{
					std::lock_guard<std::mutex> lk(m);
					full = pending.size() >= kMaxPending;
				}
				if (full)
				{
					std::this_thread::sleep_for(std::chrono::milliseconds(5));
					continue;
				}
				size_t n = platform::read_pipe(pipe, buf.data(), buf.size());
				if (n == 0)
					break;
				if (stop_flag.load())
					break;
				std::lock_guard<std::mutex> lk(m);
				pending.insert(pending.end(), buf.data(), buf.data() + n);
			}

			if (pipe)
				platform::close_pipe_stream(pipe);
			if (proc)
			{
				{
					std::lock_guard<std::mutex> lk(stream_mutex);
					if (active_proc == proc)
					{
						if (stop_flag.load())
							platform::terminate_process(proc);
						active_proc = NULL;
					}
				}
				platform::wait_process(proc);
				platform::free_process(proc);
			}
			worker_done.store(true);
		}

		void stop()
		{
			stop_flag.store(true);
			{
				std::lock_guard<std::mutex> lk(stream_mutex);
				if (active_proc)
					platform::terminate_process(active_proc);
			}
			if (worker.joinable())
				worker.join();
			{
				std::lock_guard<std::mutex> lk(m);
				pending.clear();
			}
			if (dev)
			{
				SDL_ClearQueuedAudio(dev);
				SDL_PauseAudioDevice(dev, 1);
			}
			active_flag.store(false);
			worker_done.store(true);
		}

		bool start(const std::string& filename, double start_seconds, double duration_seconds)
		{
			stop();
			if (filename.empty() || duration_seconds <= 0.0)
				return false;
			if (!open_device())
				return false;
			stop_flag.store(false);
			worker_done.store(false);
			active_flag.store(true);
			SDL_ClearQueuedAudio(dev);
			SDL_PauseAudioDevice(dev, 0);
			worker = std::thread(&Impl::thread_main, this, filename, start_seconds, duration_seconds);
			return true;
		}

		void update()
		{
			if (!dev)
				return;
			Uint32 q = SDL_GetQueuedAudioSize(dev);
			// Keep up to ~0.5 s of stereo 16-bit audio queued.
			Uint32 target = (Uint32)freq * 2u;
			std::vector<unsigned char> chunk;
			while (q < target)
			{
				{
					std::lock_guard<std::mutex> lk(m);
					if (pending.empty())
						break;
					size_t take = pending.size();
					if (take > 32768)
						take = 32768;
					chunk.assign(pending.begin(), pending.begin() + (ptrdiff_t)take);
					pending.erase(pending.begin(), pending.begin() + (ptrdiff_t)take);
				}
				if (!stop_flag.load())
					SDL_QueueAudio(dev, chunk.data(), (Uint32)chunk.size());
				q += (Uint32)chunk.size();
			}
			if (worker_done.load() && active_flag.load())
			{
				bool empty = false;
				{
					std::lock_guard<std::mutex> lk(m);
					empty = pending.empty();
				}
				if (empty && SDL_GetQueuedAudioSize(dev) == 0)
					active_flag.store(false);
			}
		}

		void shutdown()
		{
			stop();
			if (dev)
			{
				SDL_CloseAudioDevice(dev);
				dev = 0;
			}
		}
	};

	AudioPlayer::AudioPlayer() : impl_(new Impl()) {}
	AudioPlayer::~AudioPlayer() { delete impl_; }

	bool AudioPlayer::start(const std::string& filename, double start_seconds, double duration_seconds)
	{
		return impl_->start(filename, start_seconds, duration_seconds);
	}

	void AudioPlayer::stop() { impl_->stop(); }
	bool AudioPlayer::active() const { return impl_->active_flag.load(); }
	void AudioPlayer::update() { impl_->update(); }
	void AudioPlayer::shutdown() { impl_->shutdown(); }
}
