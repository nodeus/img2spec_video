// export_queue.h — sequential export queue jobs (P4). Included by main.cpp
// after the export option globals it captures into each job.
#pragma once

#include <cstdio>
#include <vector>

struct ExportQueueJob
{
	char filename[1024];
	int format, encoder, quality, scale, in, out;
};

static std::vector<ExportQueueJob> gExportQueue;
static bool gExportQueueRunning = false;

static void export_apply_job(const ExportQueueJob& j)
{
	_snprintf(gOptExportFilename, sizeof(gOptExportFilename), "%s", j.filename);
	gOptExportFormat = j.format;
	gOptExportEncoder = j.encoder;
	gOptExportQuality = j.quality;
	gOptExportScale = j.scale;
	gVideoExportIn = j.in;
	gVideoExportOut = j.out;
}
