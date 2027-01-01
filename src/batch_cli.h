// batch_cli.h — folder/stdin batch conversion helpers (--batch, --batch-stdin).
// Extracted from main.cpp.
#pragma once

static int batch_format_kind(const std::string &fmt)
{
	if (fmt == "png") return 0;
	if (fmt == "scr") return 1;
	if (fmt == "h") return 2;
	if (fmt == "inc") return 3;
	return -1;
}

static const char *batch_format_ext(int kind)
{
	if (kind == 0) return "png";
	if (kind == 1) return gDevice->dumpext();
	if (kind == 2) return "h";
	return "inc";
}

static void batch_export_one(int kind, const char *outPath)
{
	if (kind == 0) savepng((char *)outPath);
	else if (kind == 1) savescr((char *)outPath);
	else if (kind == 2) saveh((char *)outPath);
	else saveinc((char *)outPath);
}

// --batch-stdin: read JSON lines {"input":"...","output":"...","format":"png"}
// from stdin, apply the loaded workspace/preset and write each result.
static int run_batch_stdin()
{
	char line[4096];
	int ok = 0, failed = 0;
	while (fgets(line, sizeof(line), stdin))
	{
		size_t len = strlen(line);
		while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' '))
			line[--len] = 0;
		if (len == 0) continue;
		JSON_Value *v = json_parse_string(line);
		if (!v)
		{
			fprintf(stderr, "batch-stdin: invalid JSON line\n");
			failed++;
			continue;
		}
		JSON_Object *o = json_value_get_object(v);
		const char *inPath = o ? json_object_get_string(o, "input") : NULL;
		const char *outPath = o ? json_object_get_string(o, "output") : NULL;
		const char *fmt = o ? json_object_get_string(o, "format") : NULL;
		int kind = batch_format_kind(fmt ? fmt : "png");
		if (!inPath || !outPath || kind < 0)
		{
			fprintf(stderr, "batch-stdin: missing input/output or bad format\n");
			json_value_free(v);
			failed++;
			continue;
		}
		// Ensure parent directory exists for the output file.
		std::string outParent = std::filesystem::u8path(outPath).parent_path().u8string();
		if (!outParent.empty())
			platform::ensure_dir(outParent);
		if (!loadimg((char *)inPath))
		{
			fprintf(stderr, "batch-stdin: failed to load '%s'\n", inPath);
			failed++;
		}
		else
		{
			process_image();
			gDevice->filter();
			batch_export_one(kind, outPath);
			ok++;
		}
		json_value_free(v);
	}
	fprintf(stderr, "batch-stdin: %d converted, %d failed\n", ok, failed);
	return failed ? 1 : 0;
}

// Batch folder conversion (P4): process every image in inDir and write the
// selected export format into outDir. No GUI / SDL required.
static int run_batch_convert(const std::string &inDir, const std::string &outDir, const std::string &fmt, bool recursive)
{
	int kind = batch_format_kind(fmt);
	if (kind < 0)
	{
		fprintf(stderr, "batch: unknown format '%s' (use png|scr|h|inc)\n", fmt.c_str());
		return 2;
	}
	const char *ext = batch_format_ext(kind);
	std::error_code ec;
	std::filesystem::path root = std::filesystem::u8path(inDir);
	if (!std::filesystem::is_directory(root, ec))
	{
		fprintf(stderr, "batch: input directory not found: %s\n", inDir.c_str());
		return 1;
	}
	if (!platform::ensure_dir(outDir))
	{
		fprintf(stderr, "batch: cannot create output directory: %s\n", outDir.c_str());
		return 1;
	}
	std::vector<std::filesystem::path> files;
	if (recursive)
	{
		for (std::filesystem::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec))
		{
			std::error_code fec;
			if (it->is_regular_file(fec))
				files.push_back(it->path());
		}
	}
	else
	{
		for (std::filesystem::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec))
		{
			std::error_code fec;
			if (it->is_regular_file(fec))
				files.push_back(it->path());
		}
	}
	std::sort(files.begin(), files.end());
	int ok = 0, failed = 0;
	std::filesystem::path outRoot = std::filesystem::u8path(outDir);
	for (const auto &p : files)
	{
		std::string inPath = p.u8string();
		std::string extLower = platform::path_extension_lower(inPath);
		if (extLower == ".isw" || extLower == ".json")
			continue;
		// Recursive mode preserves the input folder structure under outDir.
		std::filesystem::path relPath = recursive
			? std::filesystem::relative(p, root, ec)
			: std::filesystem::path(p.filename());
		std::filesystem::path outFile = outRoot / relPath;
		outFile.replace_extension(ext);
		std::string outPath = outFile.u8string();
		std::string outParent = outFile.parent_path().u8string();
		if (!outParent.empty())
			platform::ensure_dir(outParent);
		if (!loadimg((char *)inPath.c_str()))
		{
			fprintf(stderr, "batch: failed to load '%s'\n", inPath.c_str());
			failed++;
			continue;
		}
		process_image();
		gDevice->filter();
		batch_export_one(kind, outPath.c_str());
		ok++;
	}
	fprintf(stderr, "batch: %d converted, %d failed -> %s\n", ok, failed, outDir.c_str());
	return failed ? 1 : 0;
}

// Build the default docking layout: previews in the centre, modifier stack on
// the right, add/options on the left, histograms/attributes at the bottom.
