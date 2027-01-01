// recent_files.h — recent files (MRU) list persisted in <config>/recent.txt.
#pragma once

#include <string>
#include <vector>

namespace core
{
	namespace recent
	{
		void set_config_dir(const std::string& dir);
		void load();
		void clear();
		void add(const char* path);
		const std::vector<std::string>& list();
	}
}
