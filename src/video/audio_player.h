// audio_player.h — video audio playback via ffmpeg pipe + SDL2 audio queue.
// The worker thread decodes PCM chunks from ffmpeg; SDL queue operations run
// on the main thread in update().
#pragma once

#include <string>

namespace video
{
	class AudioPlayer
	{
	public:
		AudioPlayer();
		~AudioPlayer();

		AudioPlayer(const AudioPlayer&) = delete;
		AudioPlayer& operator=(const AudioPlayer&) = delete;

		// Start playing audio of `filename` from start_seconds for
		// duration_seconds (< 0 = until end of stream).
		bool start(const std::string& filename, double start_seconds, double duration_seconds);
		void stop();
		bool active() const;
		// Move decoded chunks into the SDL audio queue; call from main thread.
		void update();
		void shutdown();

	private:
		struct Impl;
		Impl* impl_;
	};
}
