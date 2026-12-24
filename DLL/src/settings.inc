	// ---- 3.0.1: what the player set in the menu (menu.inc, SKSE Menu Framework) ----------------------------------------------------------
	// Data\SKSE\Plugins\HiddenBlade\Settings.ini, only the keys that were changed: read after every other file, so it wins. The first time
	// (no such file yet) the old MCM's settings (Data\MCM\Settings\HiddenBlade.ini, MCM Helper) are taken over into it; after that the old
	// file is not looked at again, also when Settings.ini is deleted for the defaults (OldMcmTaken.txt says it was done). Included after ParseIni, before FindPatchInis.
	namespace settings
	{
		constexpr const char* kDir = "Data\\SKSE\\Plugins\\HiddenBlade";
		constexpr const char* kFile = "Data\\SKSE\\Plugins\\HiddenBlade\\Settings.ini";
		constexpr const char* kOldMcm = "Data\\MCM\\Settings\\HiddenBlade.ini";
		constexpr const char* kTaken = "Data\\SKSE\\Plugins\\HiddenBlade\\OldMcmTaken.txt";

		struct Entry
		{
			std::string sec, key, val;   // the names as they are written
		};
		std::mutex                   g_mx;   // the menu's thread and the main thread; never held while another lock is taken
		std::map<std::string, Entry> g_set;  // "section\x1fkey" (lower case)
		bool                         g_memOnly = false;   // the file could not be written: what is in memory stays

		std::string Id(const std::string& a_sec, const std::string& a_key) { return IniLower(a_sec) + '\x1f' + IniLower(a_key); }

		void Take(const std::string& a_path)   // g_mx held
		{
			g_set.clear();
			std::vector<std::array<std::string, 3>> rows;
			ParseIni(a_path, &rows);
			for (auto& r : rows)
				g_set[Id(r[0], r[1])] = { r[0], r[1], r[2] };
		}

		bool Save()   // g_mx held
		{
			std::error_code ec;
			std::filesystem::create_directories(kDir, ec);
			std::string out = "; Hidden Blade: what was changed in the settings menu (SKSE Menu Framework). Delete this file for the defaults.\r\n";
			std::string sec;
			for (auto& [id, e] : g_set) {   // sorted by section
				if (IniLower(e.sec) != IniLower(sec) || sec.empty()) {
					sec = e.sec;
					out += "\r\n[" + sec + "]\r\n";
				}
				out += e.key + "=" + e.val + "\r\n";
			}
			std::ofstream f(kFile, std::ios::binary | std::ios::trunc);
			if (f)
				f.write(out.data(), static_cast<std::streamsize>(out.size()));
			f.flush();
			g_memOnly = !f.good();
			if (g_memOnly)
				SKSE::log::error("settings: {} could not be written - the changes last until the game is closed", kFile);
			return !g_memOnly;
		}

		void NoteTaken()   // the old MCM's file is done with
		{
			std::error_code ec;
			if (std::filesystem::exists(kTaken, ec) || !std::filesystem::exists(kOldMcm, ec))
				return;
			std::ofstream f(kTaken, std::ios::binary | std::ios::trunc);
			f << "Hidden Blade: the settings of the old MCM were taken over into Settings.ini once. Delete both files to take them over again.\r\n";
		}

		// LoadConfig: the file as it is on disk now; the values for the readers (as ParseIni gives them)
		std::unordered_map<std::string, std::string> Load()
		{
			std::scoped_lock lk(g_mx);
			std::error_code  ec;
			if (!g_memOnly) {
				if (std::filesystem::exists(kFile, ec)) {
					Take(kFile);
					NoteTaken();
				} else {
					g_set.clear();
					if (!std::filesystem::exists(kTaken, ec) && std::filesystem::exists(kOldMcm, ec)) {
						Take(kOldMcm);
						const bool ok = Save();
						if (ok)
							NoteTaken();
						SKSE::log::info("settings: {} setting(s) of the old MCM taken over{}", g_set.size(), ok ? "" : " (not saved)");
					}
				}
			}
			std::unordered_map<std::string, std::string> m;
			for (auto& [id, e] : g_set)
				m.emplace(id, e.val);
			return m;
		}

		std::optional<std::string> Get(const std::string& a_sec, const std::string& a_key)
		{
			std::scoped_lock lk(g_mx);
			const auto       it = g_set.find(Id(a_sec, a_key));
			return it == g_set.end() ? std::nullopt : std::optional<std::string>(it->second.val);
		}

		// a_val none = back to the default (the key goes)
		void Set(const std::string& a_sec, const std::string& a_key, const std::optional<std::string>& a_val)
		{
			std::scoped_lock lk(g_mx);
			if (a_val)
				g_set[Id(a_sec, a_key)] = { a_sec, a_key, *a_val };
			else
				g_set.erase(Id(a_sec, a_key));
			Save();
		}
	}
