#include "recent_files.h"
#include "platform/platform.h"

#include <cctype>
#include <cstdio>
#include <cstring>

namespace core
{
	namespace recent
	{
		static std::vector<std::string> gFiles;
		static std::string gDir;

		static bool same_path(const std::string& a, const std::string& b)
		{
			if (a.size() != b.size()) return false;
			for (size_t i = 0; i < a.size(); i++)
				if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
					return false;
			return true;
		}

		static void save()
		{
			std::string path = platform::path_join(gDir, "recent.txt");
			FILE* f = fopen(path.c_str(), "wb");
			if (!f) return;
			for (size_t i = 0; i < gFiles.size(); i++)
				fprintf(f, "%s\n", gFiles[i].c_str());
			fclose(f);
		}

		void set_config_dir(const std::string& dir)
		{
			gDir = dir;
		}

		void load()
		{
			gFiles.clear();
			std::string path = platform::path_join(gDir, "recent.txt");
			FILE* f = fopen(path.c_str(), "rb");
			if (!f) return;
			char line[2048];
			while (fgets(line, sizeof(line), f) && gFiles.size() < 10)
			{
				size_t len = strlen(line);
				while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
					line[--len] = 0;
				if (len > 0) gFiles.push_back(line);
			}
			fclose(f);
		}

		void clear()
		{
			gFiles.clear();
			save();
		}

		void add(const char* path)
		{
			if (!path || !path[0]) return;
			std::string p(path);
			for (size_t i = 0; i < gFiles.size(); i++)
			{
				if (same_path(gFiles[i], p))
				{
					gFiles.erase(gFiles.begin() + i);
					break;
				}
			}
			gFiles.insert(gFiles.begin(), p);
			if (gFiles.size() > 10) gFiles.resize(10);
			save();
		}

		const std::vector<std::string>& list()
		{
			return gFiles;
		}
	}
}
