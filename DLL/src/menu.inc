	// ---- 3.0.1: the settings menu, in SKSE Menu Framework (in place of the MCM) ------------------------------------------------------------
	// Its pages are read from Data\SKSE\Plugins\HiddenBlade\menu.json (the MCM's config format with a few more kinds of items), so a
	// translation is that one file. The values: what the player changed (settings.inc) over the inis; a change is saved and read again at
	// once. The framework is only looked for at run time: without it there is no page and everything else works. The pages are drawn on
	// the framework's thread - nothing of the game is touched there but the reading of one global's value.
	//   item: type (header / text / toggle / slider / enum / keymap / pad), id "key:Section", text, help, valueOptions (as MCM Helper's)
	//   + "file": the ini its default is in (else HiddenBlade.ini); "prefix": put before the section's name in Settings.ini (another plugin's)
	//   pad: "none" = true: may be off (0); "group": two buttons of one group must not be the same (said in red)
	//   page: "dll": only with that plugin loaded
	namespace menu
	{
		using hbui::ImVec2;
		using hbui::ImVec4;
#define HBMENU_FUNCS(X)                                                                 \
	X(bool, igCheckbox, const char*, bool*)                                             \
	X(bool, igButton, const char*, ImVec2)                                              \
	X(bool, igSliderInt, const char*, int*, int, int, const char*, int)                 \
	X(bool, igSliderFloat, const char*, float*, float, float, const char*, int)         \
	X(bool, igCombo_Str, const char*, int*, const char*, int)                           \
	X(bool, igIsItemDeactivatedAfterEdit)                                               \
	X(bool, igIsItemActive)                                                             \
	X(bool, igIsItemHovered, int)                                                       \
	X(void, igSameLine, float, float)                                                   \
	X(void, igSeparatorText, const char*)                                               \
	X(void, igTextUnformatted, const char*, const char*)                                \
	X(void, igPushID_Int, int)                                                          \
	X(void, igPopID)                                                                    \
	X(void, igSetNextItemWidth, float)                                                  \
	X(bool, igBeginTable, const char*, int, int, ImVec2, float)                         \
	X(void, igEndTable)                                                                 \
	X(void, igTableSetupColumn, const char*, int, float, unsigned int)                  \
	X(void, igTableNextRow, int, float)                                                 \
	X(bool, igTableNextColumn)                                                          \
	X(bool, igBeginTooltip)                                                             \
	X(void, igEndTooltip)                                                               \
	X(void, igPushTextWrapPos, float)                                                   \
	X(void, igPopTextWrapPos)                                                           \
	X(void, igBeginDisabled, bool)                                                      \
	X(void, igEndDisabled)                                                              \
	X(void, igPushStyleColor_Vec4, int, ImVec4)                                         \
	X(void, igPopStyleColor, int)                                                       \
	X(void, igAlignTextToFramePadding)                                                  \
	X(float, igGetFontSize)
#define HBMENU_DECL(ret, name, ...)        \
	using name##_t = ret (*)(__VA_ARGS__); \
	name##_t name = nullptr;
		HBMENU_FUNCS(HBMENU_DECL)
#undef HBMENU_DECL

		constexpr const char* kJson = "Data\\SKSE\\Plugins\\HiddenBlade\\menu.json";
		constexpr std::uint32_t kMsgSettings = 0x48425354;   // to HiddenBladeEagle.dll: a setting of its own changed

		enum class Kind
		{
			kHeader,
			kText,
			kToggle,
			kSlider,
			kEnum,
			kKey,
			kPad
		};
		struct Item
		{
			Kind        kind = Kind::kText;
			std::string key, sec, text, help;
			std::string store;          // the section's name in Settings.ini (prefix + sec)
			std::string def = "0";      // the inis' value
			float       lo = 0.f, hi = 1.f, step = 0.f;
			bool        whole = false;  // a slider of whole numbers
			std::string fmt = "%.0f";
			std::string options;        // the enum's, zero separated
			int         count = 0;
			std::string group;
			bool        none = false;
			std::string plugin;         // a toggle that is a global variable of this plugin
			RE::FormID  form = 0;
			RE::TESGlobal* global = nullptr;
			bool        editing = false;
			float       cur = 0.f;      // while it is dragged
		};
		struct Page
		{
			std::string       name;
			std::vector<Item> items;
		};
		std::vector<Page> g_pages;   // made once at kDataLoaded, before the first page is drawn
		constexpr int     kMaxPages = 12;

		std::map<std::string, std::string> g_ui = {   // the menu's own words ("ui" in menu.json)
			{ "reset", "Default" },
			{ "resetPage", "Everything on this page back to the defaults" },
			{ "press", "Press a key... (Esc: cancel)" },
			{ "unbind", "Clear" },
			{ "unbound", "Not bound" },
			{ "off", "None" },
			{ "same", "The same button as: " },
			{ "sameKey", "The same key as: " },
			{ "noPlugin", "Its plugin is not installed: " },
			{ "notSaved", "Settings.ini could not be written: the changes last until the game is closed." },
		};
		const char* Ui(const char* a_key)
		{
			const auto it = g_ui.find(a_key);
			return it == g_ui.end() ? a_key : it->second.c_str();
		}

		// ---- the keys' names (DirectInput codes; a mouse button 256 + its number, as SKSE has them)
		const std::map<int, const char*>& KeyNames()
		{
			static const std::map<int, const char*> names = {
				{ 1, "Esc" }, { 2, "1" }, { 3, "2" }, { 4, "3" }, { 5, "4" }, { 6, "5" }, { 7, "6" }, { 8, "7" }, { 9, "8" }, { 10, "9" }, { 11, "0" },
				{ 12, "-" }, { 13, "=" }, { 14, "Backspace" }, { 15, "Tab" }, { 16, "Q" }, { 17, "W" }, { 18, "E" }, { 19, "R" }, { 20, "T" }, { 21, "Y" },
				{ 22, "U" }, { 23, "I" }, { 24, "O" }, { 25, "P" }, { 26, "[" }, { 27, "]" }, { 28, "Enter" }, { 29, "Left Ctrl" }, { 30, "A" }, { 31, "S" },
				{ 32, "D" }, { 33, "F" }, { 34, "G" }, { 35, "H" }, { 36, "J" }, { 37, "K" }, { 38, "L" }, { 39, ";" }, { 40, "'" }, { 41, "`" },
				{ 42, "Left Shift" }, { 43, "\\" }, { 44, "Z" }, { 45, "X" }, { 46, "C" }, { 47, "V" }, { 48, "B" }, { 49, "N" }, { 50, "M" }, { 51, "," },
				{ 52, "." }, { 53, "/" }, { 54, "Right Shift" }, { 55, "Num *" }, { 56, "Left Alt" }, { 57, "Space" }, { 58, "Caps Lock" }, { 59, "F1" },
				{ 60, "F2" }, { 61, "F3" }, { 62, "F4" }, { 63, "F5" }, { 64, "F6" }, { 65, "F7" }, { 66, "F8" }, { 67, "F9" }, { 68, "F10" }, { 69, "Num Lock" },
				{ 70, "Scroll Lock" }, { 71, "Num 7" }, { 72, "Num 8" }, { 73, "Num 9" }, { 74, "Num -" }, { 75, "Num 4" }, { 76, "Num 5" }, { 77, "Num 6" },
				{ 78, "Num +" }, { 79, "Num 1" }, { 80, "Num 2" }, { 81, "Num 3" }, { 82, "Num 0" }, { 83, "Num ." }, { 86, "<" }, { 87, "F11" }, { 88, "F12" },
				{ 156, "Num Enter" }, { 157, "Right Ctrl" }, { 181, "Num /" }, { 183, "Print Screen" }, { 184, "Right Alt" }, { 197, "Pause" }, { 199, "Home" },
				{ 200, "Up" }, { 201, "Page Up" }, { 203, "Left" }, { 205, "Right" }, { 207, "End" }, { 208, "Down" }, { 209, "Page Down" }, { 210, "Insert" },
				{ 211, "Delete" }, { 256, "Left Mouse" }, { 257, "Right Mouse" }, { 258, "Middle Mouse" }, { 259, "Mouse 4" }, { 260, "Mouse 5" },
			};
			return names;
		}
		std::string KeyText(int a_code)
		{
			if (a_code <= 0)
				return Ui("unbound");
			const auto it = KeyNames().find(a_code);
			return it != KeyNames().end() ? std::string(it->second) : fmt::format("Key {}", a_code);
		}

		// Windows' key for a DirectInput code (GetAsyncKeyState: the framework keeps the game's own input to itself while a page is open)
		int VkOf(int a_dik)
		{
			switch (a_dik) {
			case 29: return VK_LCONTROL;
			case 42: return VK_LSHIFT;
			case 54: return VK_RSHIFT;
			case 56: return VK_LMENU;
			case 69: return VK_NUMLOCK;
			case 71: return VK_NUMPAD7;
			case 72: return VK_NUMPAD8;
			case 73: return VK_NUMPAD9;
			case 75: return VK_NUMPAD4;
			case 76: return VK_NUMPAD5;
			case 77: return VK_NUMPAD6;
			case 79: return VK_NUMPAD1;
			case 80: return VK_NUMPAD2;
			case 81: return VK_NUMPAD3;
			case 82: return VK_NUMPAD0;
			case 83: return VK_DECIMAL;
			case 156: return 0;   // the same Windows key as Enter
			case 157: return VK_RCONTROL;
			case 181: return VK_DIVIDE;
			case 183: return VK_SNAPSHOT;
			case 184: return VK_RMENU;
			case 197: return VK_PAUSE;
			case 199: return VK_HOME;
			case 200: return VK_UP;
			case 201: return VK_PRIOR;
			case 203: return VK_LEFT;
			case 205: return VK_RIGHT;
			case 207: return VK_END;
			case 208: return VK_DOWN;
			case 209: return VK_NEXT;
			case 210: return VK_INSERT;
			case 211: return VK_DELETE;
			case 256: case 257: return 0;   // the two that work the menu
			case 258: return VK_MBUTTON;
			case 259: return VK_XBUTTON1;
			case 260: return VK_XBUTTON2;
			default: return static_cast<int>(MapVirtualKeyA(static_cast<UINT>(a_dik), MAPVK_VSC_TO_VK_EX));
			}
		}
		// the first key that is down now (its DirectInput code), 0 none
		int KeyDown()
		{
			static const std::vector<std::pair<int, int>> vks = [] {
				std::vector<std::pair<int, int>> v;
				for (auto& [dik, name] : KeyNames())
					if (const int vk = VkOf(dik); vk > 0)
						v.emplace_back(dik, vk);
				return v;
			}();
			for (auto& [dik, vk] : vks)
				if (GetAsyncKeyState(vk) & 0x8000)
					return dik;
			return 0;
		}

		// ---- the values
		std::string Value(const Item& a_it)
		{
			if (auto v = settings::Get(a_it.store, a_it.key))
				return *v;
			return a_it.def;
		}
		float Num(const std::string& a_s) { return static_cast<float>(std::atof(a_s.c_str())); }
		bool  Changed(const Item& a_it) { return settings::Get(a_it.store, a_it.key).has_value(); }

		std::string Text(float a_v, const Item& a_it)
		{
			if (a_it.kind != Kind::kSlider || a_it.whole)
				return std::to_string(static_cast<int>(std::lround(a_v)));
			std::string s = fmt::format("{:.4f}", a_v);
			while (s.back() == '0')
				s.pop_back();
			if (s.back() == '.')
				s.pop_back();
			return s == "-0" ? "0" : s;
		}

		void Announce(const Item& a_it)   // the change taken in, on the main thread
		{
			if (a_it.store != a_it.sec) {   // Eagle Sense's
				SKSE::GetTaskInterface()->AddTask([] {
					if (auto* m = SKSE::GetMessagingInterface())
						m->Dispatch(kMsgSettings, nullptr, 0, "HiddenBladeEagle");
				});
				return;
			}
			QueueSettingsReread("the settings menu");
		}
		void Commit(const Item& a_it, float a_v)
		{
			const auto s = Text(a_v, a_it);
			if (std::fabs(Num(a_it.def) - Num(s)) < 1e-4f)
				settings::Set(a_it.store, a_it.key, std::nullopt);   // the default again: nothing kept
			else
				settings::Set(a_it.store, a_it.key, s);
			Announce(a_it);
		}
		void ToDefault(Item& a_it)
		{
			if (a_it.key.empty() || !Changed(a_it))
				return;
			settings::Set(a_it.store, a_it.key, std::nullopt);
			a_it.editing = false;
			Announce(a_it);
		}

		// ---- the drawing
		const Item* g_capture = nullptr;   // the key being asked for
		bool        g_capArmed = false;    // every key was up since
		ULONGLONG   g_capSeen = 0, g_capDone = 0;

		void Plain(const std::string& a_s) { igTextUnformatted(a_s.c_str(), nullptr); }
		void Help(const Item& a_it)   // the last item drawn is hovered (or the gamepad's cursor is on it)
		{
			if (a_it.help.empty() || !igIsItemHovered(0))
				return;
			igBeginTooltip();
			igPushTextWrapPos(igGetFontSize() * 34.f);
			Plain(a_it.help);
			igPopTextWrapPos();
			igEndTooltip();
		}
		void Red(const std::string& a_s)
		{
			igPushStyleColor_Vec4(0, { 1.f, 0.45f, 0.35f, 1.f });   // ImGuiCol_Text
			igPushTextWrapPos(0.f);
			Plain(a_s);
			igPopTextWrapPos();
			igPopStyleColor(1);
		}

		// the other items on the same key / the same button of its group
		std::string Same(const Page& a_page, const Item& a_it, int a_now)
		{
			std::string out;
			if (a_now <= 0)
				return out;
			for (auto& o : a_page.items)
				if (&o != &a_it && o.kind == a_it.kind && o.group == a_it.group && (a_it.kind == Kind::kKey || !a_it.group.empty()) &&
					static_cast<int>(Num(Value(o))) == a_now)
					out += (out.empty() ? "" : ", ") + o.text;
			return out;
		}

		void DrawKey(const Page& a_page, Item& a_it, float a_width)
		{
			const int now = static_cast<int>(Num(Value(a_it)));
			const auto t = GetTickCount64();
			if (g_capture == &a_it && t - g_capSeen > 500)
				g_capture = nullptr;   // the page was closed meanwhile
			if (g_capture == &a_it) {
				g_capSeen = t;
				igButton(Ui("press"), { a_width, 0.f });
				const int k = KeyDown();
				if (!g_capArmed)
					g_capArmed = k == 0;
				else if (k != 0) {
					g_capture = nullptr;
					g_capDone = t;
					if (k != 1)
						Commit(a_it, static_cast<float>(k));
				}
				return;
			}
			const float clear = igGetFontSize() * 4.f;
			if (igButton((KeyText(now) + "###key").c_str(), { a_width - clear - 8.f, 0.f }) && t - g_capDone > 400) {   // (Space / Enter just taken is no press of it)
				g_capture = &a_it;
				g_capArmed = false;
				g_capSeen = t;
			}
			Help(a_it);
			igSameLine(0.f, 8.f);
			igBeginDisabled(now <= 0);
			if (igButton(Ui("unbind"), { clear, 0.f }))
				Commit(a_it, 0.f);
			igEndDisabled();
			if (const auto o = Same(a_page, a_it, now); !o.empty())
				Red(Ui("sameKey") + o);
		}

		constexpr int kPadList[] = { 276, 277, 278, 279, 274, 275, 266, 267, 268, 269, 272, 273, 271, 270 };
		void DrawPad(const Page& a_page, Item& a_it)
		{
			static const std::string names = [] {
				std::string s;
				for (int c : kPadList)
					s += std::string(PadName(c)) + '\0';
				return s;
			}();
			const std::string list = a_it.none ? std::string(Ui("off")) + '\0' + names : names;
			const int         now = static_cast<int>(Num(Value(a_it)));
			const int         first = a_it.none ? 1 : 0;
			int               sel = a_it.none && now <= 0 ? 0 : -1;
			for (int i = 0; i < static_cast<int>(std::size(kPadList)); ++i)
				if (kPadList[i] == now)
					sel = i + first;
			if (igCombo_Str("##pad", &sel, list.c_str(), 10) && sel >= 0)
				Commit(a_it, sel < first ? 0.f : static_cast<float>(kPadList[sel - first]));
			Help(a_it);
			if (const auto o = Same(a_page, a_it, now); !o.empty())
				Red(Ui("same") + o);
		}

		void DrawSlider(Item& a_it)
		{
			float v = a_it.editing ? a_it.cur : Num(Value(a_it));
			bool  moved = false;
			if (a_it.whole) {
				int i = static_cast<int>(std::lround(v));
				moved = igSliderInt("##v", &i, static_cast<int>(a_it.lo), static_cast<int>(a_it.hi), a_it.fmt.c_str(), 0x10);   // AlwaysClamp
				v = static_cast<float>(i);
			} else
				moved = igSliderFloat("##v", &v, a_it.lo, a_it.hi, a_it.fmt.c_str(), 0x10);
			const bool active = igIsItemActive(), done = igIsItemDeactivatedAfterEdit();
			Help(a_it);
			if (moved) {
				if (a_it.step > 0.f)
					v = std::clamp(a_it.lo + std::round((v - a_it.lo) / a_it.step) * a_it.step, a_it.lo, a_it.hi);
				a_it.cur = v;
				a_it.editing = true;
			}
			if (a_it.editing && (done || (!active && !moved))) {
				a_it.editing = false;
				Commit(a_it, a_it.cur);
			}
		}

		void DrawGlobal(Item& a_it)
		{
			if (!a_it.global) {
				bool off = false;
				igBeginDisabled(true);
				igCheckbox("##g", &off);
				igEndDisabled();
				igSameLine(0.f, -1.f);
				Plain(Ui("noPlugin") + a_it.plugin);
				return;
			}
			bool on = a_it.global->value != 0.f;
			if (igCheckbox("##g", &on))
				SKSE::GetTaskInterface()->AddTask([g = a_it.global, on] {
					g->value = on ? 1.f : 0.f;
					SKSE::log::info("settings: {:08X} is now {}", g->GetFormID(), g->value);
				});
			Help(a_it);
		}

		void Draw(Page& a_page)
		{
			const float fs = igGetFontSize();
			if (settings::g_memOnly)
				Red(Ui("notSaved"));
			const float width = fs * 15.f, back = fs * 5.f;
			bool        open = false;
			int         tables = 0;
			const auto  close = [&] {
				if (open)
					igEndTable();
				open = false;
			};
			for (int n = 0; n < static_cast<int>(a_page.items.size()); ++n) {
				auto& it = a_page.items[n];
				if (it.kind == Kind::kHeader) {
					close();
					igSeparatorText(it.text.c_str());
					continue;
				}
				if (!open) {   // (a table has its own level on ImGui's id stack: begun and ended outside the row's)
					open = igBeginTable(fmt::format("{}{}", a_page.name, tables++).c_str(), 3, 1 << 6, { 0.f, 0.f }, 0.f);   // RowBg
					if (!open)
						return;
					igTableSetupColumn("a", 1 << 3, 1.f, 0);          // WidthStretch
					igTableSetupColumn("b", 1 << 4, width + 8.f, 0);   // WidthFixed
					igTableSetupColumn("c", 1 << 4, back + 4.f, 0);
				}
				igPushID_Int(n);
				igTableNextRow(0, 0.f);
				igTableNextColumn();
				igAlignTextToFramePadding();
				igPushTextWrapPos(0.f);
				Plain(it.text);
				igPopTextWrapPos();
				Help(it);
				igTableNextColumn();
				igSetNextItemWidth(width);
				switch (it.kind) {
				case Kind::kToggle:
					if (it.form != 0)
						DrawGlobal(it);
					else {
						bool on = Num(Value(it)) != 0.f;
						if (igCheckbox("##b", &on))
							Commit(it, on ? 1.f : 0.f);
						Help(it);
					}
					break;
				case Kind::kSlider:
					DrawSlider(it);
					break;
				case Kind::kEnum: {
					int i = std::clamp(static_cast<int>(Num(Value(it))), 0, std::max(0, it.count - 1));
					if (igCombo_Str("##e", &i, it.options.c_str(), 10))
						Commit(it, static_cast<float>(i));
					Help(it);
					break;
				}
				case Kind::kKey:
					DrawKey(a_page, it, width);
					break;
				case Kind::kPad:
					DrawPad(a_page, it);
					break;
				default:
					break;
				}
				igTableNextColumn();
				if (!it.key.empty() && Changed(it) && igButton(Ui("reset"), { back, 0.f }))
					ToDefault(it);
				igPopID();
			}
			close();
			igPushID_Int(200000);
			igTextUnformatted(" ", nullptr);
			bool any = false;
			for (auto& it : a_page.items)
				any = any || (!it.key.empty() && Changed(it));
			igBeginDisabled(!any);
			if (igButton(Ui("resetPage"), { 0.f, 0.f }))
				for (auto& it : a_page.items)
					ToDefault(it);
			igEndDisabled();
			igPopID();
		}

		template <int N>
		void __stdcall PageFn()
		{
			if (N < static_cast<int>(g_pages.size()))
				Draw(g_pages[N]);
		}
		using RenderFn = void(__stdcall*)();
		template <int... N>
		constexpr std::array<RenderFn, sizeof...(N)> PageFns(std::integer_sequence<int, N...>)
		{
			return { &PageFn<N>... };
		}

		// ---- menu.json
		// MCM Helper's "{1} s" -> "%.1f s"
		std::string Format(const std::string& a_s, bool a_whole)
		{
			std::string out;
			for (std::size_t i = 0; i < a_s.size(); ++i) {
				if (a_s[i] == '{' && i + 2 < a_s.size() && a_s[i + 2] == '}' && std::isdigit(static_cast<unsigned char>(a_s[i + 1]))) {
					out += a_whole ? std::string("%d") : fmt::format("%.{}f", a_s[i + 1]);
					i += 2;
				} else if (a_s[i] == '%')
					out += "%%";
				else
					out += a_s[i];
			}
			return out;
		}

		bool ReadPages()
		{
			std::ifstream f(kJson, std::ios::binary);
			if (!f) {
				SKSE::log::error("menu: {} not found - no settings menu", kJson);
				return false;
			}
			const auto j = nlohmann::json::parse(f, nullptr, false);
			if (j.is_discarded() || !j.contains("pages") || !j["pages"].is_array()) {
				SKSE::log::error("menu: {} is no valid JSON - no settings menu", kJson);
				return false;
			}
			if (j.contains("ui"))
				for (auto& [k, v] : j["ui"].items())
					if (v.is_string())
						g_ui[k] = v.get<std::string>();
			// the inis under the menu's own settings (HiddenBlade.ini, then the patches)
			std::map<std::string, std::unordered_map<std::string, std::string>> files;
			const auto ini = [&](const std::string& a_file) -> auto& {
				auto [it, fresh] = files.try_emplace(a_file);
				if (fresh)
					it->second = ParseIni("Data\\SKSE\\Plugins\\" + a_file);
				return it->second;
			};
			int items = 0;
			for (auto& p : j["pages"]) {
				if (const auto dll = p.value("dll", ""); !dll.empty() && !GetModuleHandleA(dll.c_str()))
					continue;
				Page page;
				page.name = p.value("pageDisplayName", "?");
				for (auto& c : p.at("content")) {
					Item       it;
					const auto type = c.value("type", "");
					it.text = c.value("text", "");
					it.help = c.value("help", "");
					const auto vo = c.value("valueOptions", nlohmann::json::object());
					it.kind = type == "header" ? Kind::kHeader : type == "toggle" ? Kind::kToggle : type == "slider" ? Kind::kSlider : type == "enum" ? Kind::kEnum :
					          type == "keymap" ? Kind::kKey : type == "pad" ? Kind::kPad : Kind::kText;
					if (const auto id = c.value("id", ""); !id.empty()) {
						const auto cut = id.find(':');
						it.key = id.substr(0, cut);
						it.sec = cut == std::string::npos ? "General" : id.substr(cut + 1);
						it.store = c.value("prefix", "") + it.sec;
						const auto file = c.value("file", "HiddenBlade.ini");
						const auto look = settings::Id(it.sec, it.key);
						if (auto& m = ini(file); m.contains(look))
							it.def = m.at(look);
						else
							SKSE::log::warn("menu: {} is not in {}", id, file);
						if (it.store == it.sec) {   // HiddenBlade_*.ini: a patch's value is the default here
							std::string v;
							if (PatchValue(it.sec.c_str(), it.key.c_str(), v, false))
								it.def = v;
						}
						if (const auto cm = it.def.find(';'); cm != std::string::npos)
							it.def = IniTrim(it.def.substr(0, cm));
					}
					if (const auto form = vo.value("sourceForm", ""); !form.empty()) {
						const auto cut = form.find('|');
						it.plugin = form.substr(0, cut);
						it.form = static_cast<RE::FormID>(std::strtoul(form.c_str() + cut + 1, nullptr, 16));
						if (auto* dh = RE::TESDataHandler::GetSingleton(); dh && dh->LookupModByName(it.plugin))
							it.global = dh->LookupForm<RE::TESGlobal>(it.form, it.plugin);
					}
					it.lo = vo.value("min", 0.f);
					it.hi = vo.value("max", 1.f);
					it.step = vo.value("step", 0.f);
					it.whole = vo.value("sourceType", "") == "ModSettingInt";
					it.fmt = Format(vo.value("formatString", "{0}"), it.whole);
					if (vo.contains("options"))
						for (auto& o : vo["options"]) {
							it.options += o.get<std::string>() + '\0';
							++it.count;
						}
					it.group = c.value("group", "");
					it.none = c.value("none", false);
					page.items.push_back(std::move(it));
					++items;
				}
				g_pages.push_back(std::move(page));
				if (g_pages.size() >= kMaxPages)
					break;
			}
			SKSE::log::info("menu: {} pages, {} items", g_pages.size(), items);
			return !g_pages.empty();
		}

		void Install()   // kDataLoaded
		{
			HMODULE m = GetModuleHandleW(L"SKSEMenuFramework.dll");
			if (!m) {
				SKSE::log::warn("menu: SKSE Menu Framework is not installed - no settings menu (the settings are in HiddenBlade.ini)");
				return;
			}
			bool ok = true;
#define HBMENU_GET(ret, name, ...)                               \
	name = reinterpret_cast<name##_t>(GetProcAddress(m, #name)); \
	if (!name) {                                                 \
		SKSE::log::error("menu: missing export " #name);         \
		ok = false;                                              \
	}
			HBMENU_FUNCS(HBMENU_GET)
#undef HBMENU_GET
			const auto add = reinterpret_cast<void (*)(const char*, RenderFn)>(GetProcAddress(m, "AddSectionItem"));
			if (!ok || !add) {
				SKSE::log::error("menu: this SKSE Menu Framework is too old - no settings menu");
				return;
			}
			try {
				if (!ReadPages())
					return;
			} catch (const std::exception& e) {
				SKSE::log::error("menu: {}: {} - no settings menu", kJson, e.what());
				g_pages.clear();
				return;
			}
			static constexpr auto fns = PageFns(std::make_integer_sequence<int, kMaxPages>{});
			for (std::size_t i = 0; i < g_pages.size(); ++i)
				add(("Hidden Blade/" + g_pages[i].name).c_str(), fns[i]);
		}
	}
