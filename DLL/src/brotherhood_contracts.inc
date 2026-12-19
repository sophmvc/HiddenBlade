		// (HBBH_Roster) keeps the board, who is away and the claims; everything it shows comes from here.
		//   SKSE\Plugins\HiddenBlade_Contracts.txt: id|region|type|stars|cats|title|ok line|fail line (UTF-8, # comments)
		//   type: the six words of the text table (type1-type6): assassinate / infiltrate / escort / rescue / sabotage / purge
		//   cats: gold jewel weapon armor potion scroll ingot rare
		struct Contract
		{
			int         id = 0, type = 0, stars = 1;
			std::uint32_t cats = 0;
			std::string region, title, ok, fail;
		};
		enum Cat : std::uint32_t { kCatGold = 1, kCatJewel = 2, kCatWeapon = 4, kCatArmor = 8, kCatPotion = 16, kCatScroll = 32, kCatIngot = 64, kCatRare = 128 };
		constexpr std::pair<std::string_view, std::uint32_t> kCatNames[] = { { "gold", kCatGold }, { "jewel", kCatJewel }, { "weapon", kCatWeapon }, { "armor", kCatArmor },
			{ "potion", kCatPotion }, { "scroll", kCatScroll }, { "ingot", kCatIngot }, { "rare", kCatRare } };
		std::vector<Contract> g_contracts;
		std::once_flag        g_contractsOnce;
		std::mutex            g_poolMx;   // the pools and the rewards (Papyrus stacks)

		const Contract* ContractById(int id)
		{
			std::call_once(g_contractsOnce, [] {
				std::string all;
				if (std::FILE* f = std::fopen("Data\\SKSE\\Plugins\\HiddenBlade_Contracts.txt", "rb")) {
					char buf[4096];
					for (std::size_t got; (got = std::fread(buf, 1, sizeof buf, f)) > 0;)
						all.append(buf, got);
					std::fclose(f);
				}
				std::size_t at = 0;
				std::string line;
				while (at < all.size()) {
					const auto nl = all.find('\n', at);
					line = all.substr(at, nl == std::string::npos ? std::string::npos : nl - at);
					at = nl == std::string::npos ? all.size() : nl + 1;
					if (!line.empty() && line.back() == '\r')
						line.pop_back();
					if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF)
						line = line.substr(3);   // BOM
					if (line.empty() || line[0] == '#')
						continue;
					std::vector<std::string> p;
					std::size_t a = 0;
					for (std::size_t b; (b = line.find('|', a)) != std::string::npos; a = b + 1)
						p.push_back(line.substr(a, b - a));
					p.push_back(line.substr(a));
					if (p.size() < 8)
						continue;
					Contract c;
					c.id = std::atoi(p[0].c_str());
					c.region = p[1];
					for (int t = 1; t <= 6; ++t)
						if (p[2] == Text(fmt::format("type{}", t)))
							c.type = t;
					c.stars = std::clamp(std::atoi(p[3].c_str()), 1, 5);
					for (std::size_t s = 0, e; s <= p[4].size(); s = e + 1) {
						e = p[4].find(',', s);
						if (e == std::string::npos)
							e = p[4].size();
						const auto w = p[4].substr(s, e - s);
						for (auto& [n, bit] : kCatNames)
							if (w == n)
								c.cats |= bit;
					}
					c.title = p[5];
					c.ok = p[6];
					c.fail = p[7];
					if (c.id > 0)
						g_contracts.push_back(std::move(c));
				}
				SKSE::log::info("brotherhood: {} contract(s) read from HiddenBlade_Contracts.txt", g_contracts.size());
			});
			for (auto& c : g_contracts)
				if (c.id == id)
					return &c;
			return nullptr;
		}

		int RoleBonus(int type, int role)
		{
			switch (type) {
			case 1: return role == kRoleAssassin ? 2 : role == kRoleNoFighter ? -1 : 0;                                   // assassinate
			case 2: return role == kRoleAssassin ? 2 : 0;                                                                  // infiltrate (no fighters: no minus)
			case 3: return role == kRoleWarrior ? 1 : role == kRoleNoFighter ? -1 : 0;                                    // escort
			case 4: return role == kRoleWarrior || role == kRoleAssassin ? 1 : role == kRoleNoFighter ? -1 : 0;           // rescue
			case 5: return role == kRoleMage ? 1 : role == kRoleNoFighter ? -1 : 0;                                       // sabotage
			case 6: return role == kRoleWarrior || role == kRoleMage ? 1 : role == kRoleNoFighter ? -1 : 0;               // purge
			default: return 0;
			}
		}
		float ChanceOf(const Contract& c, const std::vector<RE::Actor*>& party)
		{
			int team = 0, n = 0;
			bool master = false;
			for (auto* a : party) {
				if (!a)
					continue;
				++n;
				const int lv = MemberLevel(a);
				master |= lv >= 10;
				team += lv + RoleBonus(c.type, RoleForSkill(a));
			}
			if (!n)
				return 0.f;
			float ch = 50.f + 10.f * static_cast<float>(team - 2 * c.stars);
			if (n >= 3)
				ch += 5.f;
			if (master)
				ch += 5.f;
			return std::clamp(ch, 5.f, 95.f);
		}
		float HoursOf(const Contract& c, int seed)
		{
			constexpr float kHours[] = { 12.f, 18.f, 24.f, 36.f, 48.f };
			std::mt19937 r(static_cast<std::uint32_t>(seed) ^ 0x9E3779B9u);
			return kHours[c.stars - 1] * std::uniform_real_distribution<float>(0.8f, 1.2f)(r);
		}
		std::string StarsOf(int n)
		{
			std::string s;
			for (int i = 0; i < n; ++i)
				s += HbTr("bh_star", "*");
			return s;
		}
		std::string CatsText(std::uint32_t cats)
		{
			std::string s;
			for (auto& [n, bit] : kCatNames)
				if (cats & bit)
					s += (s.empty() ? "" : " + ") + Text(fmt::format("cat_{}", n));
			return s;
		}

		// ---- the reward pools: every loaded item of a kind, vanilla only unless bContractModItems
		struct Pool
		{
			std::vector<RE::TESBoundObject*> items;
		};
		std::array<Pool, 8> g_pools;
		int  g_poolsFor = -1;   // the bContractModItems they were built for
		bool VanillaFile(RE::TESForm* f)
		{
			auto* file = f ? f->GetFile(0) : nullptr;
			if (!file)
				return false;
			std::string n(file->GetFilename());
			std::transform(n.begin(), n.end(), n.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return n == "skyrim.esm" || n == "update.esm" || n == "dawnguard.esm" || n == "hearthfires.esm" || n == "dragonborn.esm";
		}
		// 12-11: mod items that carry scripts (framework devices, quest items, gadgets) never come back. The game keeps no flag for
		// that, so each plugin's item groups are read once from disk; a VMAD on any record (original or override) marks the item.
		// Compressed records are not inflated (official masters, in practice: their items pass on the keyword rules above).
		std::unordered_set<RE::FormID> g_scripted;
		void ScanScripted()
		{
			static bool done = false;
			if (done)
				return;
			done = true;
			static const char* kTypes[] = { "ARMO", "WEAP", "MISC", "ALCH", "SCRL", "BOOK" };
			auto* dh = RE::TESDataHandler::GetSingleton();
			std::vector<RE::TESFile*> files;
			for (std::uint32_t i = 0; i < dh->GetLoadedModCount(); ++i) files.push_back(dh->GetLoadedMods()[i]);
			for (std::uint32_t i = 0; i < dh->GetLoadedLightModCount(); ++i) files.push_back(dh->GetLoadedLightMods()[i]);
			std::vector<char> buf;
			try {
				for (auto* f : files) {
					if (!f)
						continue;
					std::string fn(f->GetFilename());
					std::transform(fn.begin(), fn.end(), fn.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
					if (fn == "skyrim.esm" || fn == "update.esm" || fn == "dawnguard.esm" || fn == "hearthfires.esm" || fn == "dragonborn.esm")
						continue;   // never pooled through this check (vanilla items pass on the keyword rules)
					std::ifstream in(std::filesystem::path("Data") / std::string(f->GetFilename()), std::ios::binary);
					char hdr[24];
					if (!in || !in.read(hdr, 24) || std::memcmp(hdr, "TES4", 4) != 0)
						continue;
					std::uint32_t sz;
					std::memcpy(&sz, hdr + 4, 4);
					in.seekg(sz, std::ios::cur);
					while (in.read(hdr, 24)) {
						if (std::memcmp(hdr, "GRUP", 4) != 0)
							break;
						std::uint32_t gsize;
						std::int32_t gtype;
						std::memcpy(&gsize, hdr + 4, 4);
						std::memcpy(&gtype, hdr + 12, 4);
						if (gsize < 24)
							break;
						const std::streamoff end = static_cast<std::streamoff>(in.tellg()) + (gsize - 24);
						bool want = false;
						for (auto* t : kTypes)
							want |= std::memcmp(hdr + 8, t, 4) == 0;
						if (gtype != 0 || !want) {
							in.seekg(end);
							continue;
						}
						while (static_cast<std::streamoff>(in.tellg()) < end && in.read(hdr, 24)) {
							std::uint32_t rsize, flags, raw;
							std::memcpy(&rsize, hdr + 4, 4);
							std::memcpy(&flags, hdr + 8, 4);
							std::memcpy(&raw, hdr + 12, 4);
							if (std::memcmp(hdr, "GRUP", 4) == 0) {
								in.seekg(rsize >= 24 ? rsize - 24 : 0, std::ios::cur);
								continue;
							}
							if ((flags & 0x40000) || rsize > (16u << 20) || static_cast<std::streamoff>(rsize) > end - static_cast<std::streamoff>(in.tellg())) {
								in.seekg(rsize, std::ios::cur);
								continue;
							}
							buf.resize(rsize);
							if (!in.read(buf.data(), rsize))
								break;
							std::size_t o = 0;
							std::uint32_t big = 0;
							while (o + 6 <= rsize) {
								std::uint16_t n;
								std::memcpy(&n, &buf[o + 4], 2);
								const std::uint32_t len = big ? big : n;
								big = 0;
								if (std::memcmp(&buf[o], "XXXX", 4) == 0 && o + 10 <= rsize) {
									std::memcpy(&big, &buf[o + 6], 4);
									o += 6 + n;
									continue;
								}
								if (std::memcmp(&buf[o], "VMAD", 4) == 0) {
									g_scripted.insert(f->GetRuntimeFormID(raw));
									break;
								}
								o += 6 + len;
							}
						}
						in.clear();
						in.seekg(end);
					}
				}
			} catch (const std::exception& e) {
				SKSE::log::warn("brotherhood: reading the plugins for scripts stopped ({})", e.what());
			}
			SKSE::log::info("brotherhood: {} items with scripts left out of the rewards", g_scripted.size());
		}

		// sContractSkipPlugins / sContractSkipNames, lower-cased and split once per pool build (copied from cfg under g_mx:
		// the settings may be read again on the main thread while a reward is built here)
		std::vector<std::string> g_skipPlugins, g_skipNames;
		std::string g_poolKey;   // what the pools were built for: mod items on/off + both lists
		std::vector<std::string> SplitLower(const std::string& list)
		{
			std::vector<std::string> out;
			std::string w;
			for (std::size_t i = 0; i <= list.size(); ++i) {
				if (i == list.size() || list[i] == ',') {
					while (!w.empty() && w.back() == ' ') w.pop_back();
					if (!w.empty()) out.push_back(w);
					w.clear();
				} else if (!(w.empty() && list[i] == ' '))
					w += static_cast<char>(std::tolower(static_cast<unsigned char>(list[i])));
			}
			return out;
		}

		// glob on lower-case text: * any run, ? any one character
		bool SkipGlob(std::string_view p, std::string_view t)
		{
			std::size_t pi = 0, ti = 0, star = std::string_view::npos, mark = 0;
			while (ti < t.size()) {
				if (pi < p.size() && (p[pi] == '?' || p[pi] == t[ti]))
					++pi, ++ti;
				else if (pi < p.size() && p[pi] == '*')
					star = pi++, mark = ti;
				else if (star != std::string_view::npos)
					pi = star + 1, ti = ++mark;
				else
					return false;
			}
			while (pi < p.size() && p[pi] == '*')
				++pi;
			return pi == p.size();
		}

		bool PoolOk(RE::TESBoundObject* o, bool mods)
		{
			if (!o || o->GetGoldValue() <= 0)
				return false;
			if (auto* w = o->As<RE::TESObjectWEAP>(); w && !w->GetPlayable())
				return false;
			if ((o->Is(RE::FormType::Armor) || o->Is(RE::FormType::Misc)) && (o->formFlags & 0x4))   // non-playable
				return false;
			const char* nm = o->GetName();
			if (!nm || !*nm)
				return false;
			// 11-19 QA: nothing unique - no VendorNoSale, Daedric artifacts, items that cannot be enchanted (the uniques' mark), and no
			// enchanted armour / weapon that is not a template copy (the generic enchanted loot is: EnchArmor..., the uniques are not)
			static const std::array<RE::BGSKeyword*, 4> bad{ RE::TESForm::LookupByID<RE::BGSKeyword>(0x0FF9FB), RE::TESForm::LookupByID<RE::BGSKeyword>(0x0A8668),
				RE::TESForm::LookupByID<RE::BGSKeyword>(0x0917E8), RE::TESForm::LookupByID<RE::BGSKeyword>(0x0C27BD) };   // VendorNoSale, DaedricArtifact, VendorItemDaedricArtifact, MagicDisallowEnchanting
			if (auto* kf = o->As<RE::BGSKeywordForm>())
				for (auto* k : bad)
					if (k && kf->HasKeyword(k))
						return false;
			if (auto* a = o->As<RE::TESObjectARMO>(); a && a->formEnchanting && !a->templateArmor)
				return false;
			if (auto* w = o->As<RE::TESObjectWEAP>(); w && w->formEnchanting && !w->templateWeapon)
				return false;
			if (!o->GetFile(0))
				return false;   // made in game / no plugin
			if (VanillaFile(o))
				return true;
			if (!mods)
				return false;
			auto* file = o->GetFile(0);
			std::string n(file ? file->GetFilename() : "");
			std::transform(n.begin(), n.end(), n.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			for (const char* bad : { "hiddenblade", "test", "debug", "cheat" })
				if (n.find(bad) != std::string::npos)
					return false;
			// 12-11: no scripted items, and the plugins / name parts in sContractSkipPlugins / sContractSkipNames. No ground-model
			// rule: a reward goes straight to the bag, and some outfit packs ship real accessories without one
			if (g_scripted.contains(o->GetFormID()))
				return false;
			for (auto& pat : g_skipPlugins)
				if (SkipGlob(pat, n))
					return false;
			if (!g_skipNames.empty()) {
				std::string name(nm);
				std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				for (auto& w : g_skipNames)
					if (name.find(w) != std::string::npos)
						return false;
			}
			return true;
		}
		void BuildPools()
		{
			bool mods;
			std::string skip, names;
			{
				std::scoped_lock cl(g_mx);
				mods = cfg.contractModItems;
				skip = cfg.contractSkip;
				names = cfg.contractSkipNames;
			}
			// built again when any of the three changes (the MCM / ini read again), not only the mod-items switch
			std::string key = (mods ? "1|" : "0|") + skip + "|" + names;
			if (g_poolsFor == (mods ? 1 : 0) && key == g_poolKey)
				return;
			g_poolsFor = mods ? 1 : 0;
			g_poolKey = std::move(key);
			g_skipPlugins = SplitLower(skip);
			g_skipNames = SplitLower(names);
			if (mods)
				ScanScripted();
			for (auto& p : g_pools)
				p.items.clear();
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (!dh)
				return;
			auto kw = [](RE::FormID id) { return RE::TESForm::LookupByID<RE::BGSKeyword>(id); };
			auto* kJewelry = kw(0x08F95A);
			auto* kGem = kw(0x0914ED);
			auto* kLight = kw(0x06BBD3);
			auto* kPotion = kw(0x08CDEC);
			auto* kPoison = kw(0x08CDED);
			auto* kIngot = kw(0x0914EC);
			auto* kTome = kw(0x0937A5);
			auto add = [&](int cat, RE::TESBoundObject* o) { if (PoolOk(o, mods)) g_pools[cat].items.push_back(o); };
			for (auto* a : dh->GetFormArray<RE::TESObjectARMO>()) {
				if (!a)
					continue;
				if (kJewelry && a->HasKeyword(kJewelry))
					add(1, a);
				else if (kLight && a->HasKeyword(kLight))
					add(3, a);
			}
			for (auto* w : dh->GetFormArray<RE::TESObjectWEAP>())
				if (w && w->GetWeaponType() != RE::WEAPON_TYPE::kStaff && w->GetWeaponType() != RE::WEAPON_TYPE::kHandToHandMelee)
					add(2, w);
			for (auto* m : dh->GetFormArray<RE::TESObjectMISC>()) {
				if (m && kGem && m->HasKeyword(kGem))
					add(1, m);
				else if (m && kIngot && m->HasKeyword(kIngot))
					add(6, m);
			}
			for (auto* p : dh->GetFormArray<RE::AlchemyItem>())
				if (p && !p->IsFood() && ((kPotion && p->HasKeyword(kPotion)) || (kPoison && p->HasKeyword(kPoison))))
					add(4, p);
			for (auto* s : dh->GetFormArray<RE::ScrollItem>())
				add(5, s);
			for (auto* b : dh->GetFormArray<RE::TESObjectBOOK>())
				if (b && kTome && b->HasKeyword(kTome))
					add(5, b);
			// rare: the dearest tenth of jewels, weapons, armour, scrolls
			std::vector<RE::TESBoundObject*> all;
			for (int c : { 1, 2, 3, 5 })
				all.insert(all.end(), g_pools[c].items.begin(), g_pools[c].items.end());
			std::sort(all.begin(), all.end(), [](auto* x, auto* y) { return x->GetGoldValue() > y->GetGoldValue(); });
			all.resize(std::min<std::size_t>(all.size(), std::max<std::size_t>(20, all.size() / 10)));
			g_pools[7].items = std::move(all);
			SKSE::log::info("brotherhood: reward pools ({}) - jewel {} weapon {} armour {} potion {} scroll {} ingot {} rare {}", mods ? "with mod items" : "vanilla only",
				g_pools[1].items.size(), g_pools[2].items.size(), g_pools[3].items.size(), g_pools[4].items.size(), g_pools[5].items.size(), g_pools[6].items.size(), g_pools[7].items.size());
		}

		// what a contract brings home: items bought out of its budget, gold, and the blade's supplies (knives / bullets more, the rest a few)
		std::string GiveReward(const Contract& c, int seed, bool ok, int bestLevel)
		{
			auto* pc = RE::PlayerCharacter::GetSingleton();
			if (!pc)
				return {};
			std::scoped_lock lk(g_poolMx);
			BuildPools();
			std::mt19937 r(static_cast<std::uint32_t>(seed));
			auto U = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(r); };
			std::vector<std::string> lines;
			std::vector<std::pair<RE::TESBoundObject*, int>> gifts;   // given on the main thread (this runs on Papyrus's)
			auto give = [&](RE::TESBoundObject* o, int n) {
				if (!o || n <= 0)
					return;
				gifts.emplace_back(o, n);
				lines.push_back(n > 1 ? fmt::format("{} x{}", o->GetName(), n) : std::string(o->GetName()));
			};
			if (ok) {
				constexpr float kBudget[] = { 150.f, 350.f, 700.f, 1300.f, 2500.f };
				float budget = kBudget[c.stars - 1] * U(0.8f, 1.2f) * (1.f + 0.03f * static_cast<float>(std::clamp(bestLevel, 1, 10) - 1));
				std::vector<int> cats;
				for (int i = 0; i < 8; ++i)
					if (c.cats & (1u << i))
						cats.push_back(i);
				if (cats.empty())
					cats.push_back(0);
				int gold = 0;
				const float share = budget / static_cast<float>(cats.size());
				for (int cat : cats) {
					if (cat == 0) {
						gold += static_cast<int>(share * U(0.6f, 0.9f));
						continue;
					}
					float left = share;
					auto& pool = g_pools[cat].items;
					for (int tries = 0; tries < 30 && left > 5.f && !pool.empty(); ++tries) {
						auto* o = pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(r)];
						const float v = static_cast<float>(o->GetGoldValue());
						if (v > left || v < share * 0.04f)
							continue;
						const bool stack = cat == 4 || cat == 5 || cat == 6;
						const int n = stack ? std::clamp(static_cast<int>(left * U(0.3f, 0.7f) / v), 1, 5) : 1;
						give(o, n);
						left -= v * static_cast<float>(n);
						if (!stack && lines.size() >= 6)
							break;
					}
					gold += static_cast<int>(std::max(0.f, left) * 0.5f);   // what it could not buy, half back as gold
				}
				if (gold > 0)
					give(RE::TESForm::LookupByID<RE::TESBoundObject>(0x00000F), gold);
			}
			const float m = cfg.supplyMult;
			auto sup = [&](RE::FormID id, int n) {
				n = static_cast<int>(std::round(static_cast<float>(n) * m));
				if (n > 0)
					if (auto* dh = RE::TESDataHandler::GetSingleton())
						if (auto* f = dh->LookupForm(id, kPlugin))
							give(f->As<RE::TESBoundObject>(), n);
			};
			const int s = c.stars;
			const int kb = 6 + 2 * s;
			sup(0x900, ok ? kb : kb / 2);    // knives
			sup(0x917, ok ? kb : kb / 2);    // bullets
			if (ok) {
				sup(0x902, s >= 3 ? 2 : 1);  // sleep needles
				sup(0x903, s >= 3 ? 2 : 1);  // frenzy needles
				sup(0x901, s >= 4 ? 2 : 1);  // smoke bombs
			}
			SKSE::GetTaskInterface()->AddTask([gifts]() {
				if (auto* p = RE::PlayerCharacter::GetSingleton())
					for (auto& [o, n] : gifts)
						p->AddObjectToContainer(o, nullptr, n, nullptr);
			});
			std::string out;
			for (auto& l : lines)
				out += (out.empty() ? "" : "\n") + l;
			SKSE::log::info("brotherhood: contract {} {} - reward given: {}", c.id, ok ? "done" : "failed", lines.size());
			return out;
		}

		namespace ctr
		{
			std::vector<std::int32_t> Board(RE::StaticFunctionTag*, std::int32_t n, std::int32_t maxStars, std::vector<std::int32_t> exclude, std::int32_t seed)
			{
				ContractById(0);
				std::vector<const Contract*> can;
				for (auto& c : g_contracts)
					if (c.stars <= std::max(1, maxStars) && std::find(exclude.begin(), exclude.end(), c.id) == exclude.end())
						can.push_back(&c);
				std::mt19937 r(static_cast<std::uint32_t>(seed));
				std::shuffle(can.begin(), can.end(), r);
				std::vector<std::int32_t> out;
				for (auto* c : can) {
					if (static_cast<int>(out.size()) >= n)
						break;
					out.push_back(c->id);
				}
				return out;
			}
			RE::BSFixedString Line(RE::StaticFunctionTag*, std::int32_t id)
			{
				auto* c = ContractById(id);
				if (!c)
					return "?";
				return fmt::format(fmt::runtime(Text("contractLine")), StarsOf(c->stars), c->region, Text(fmt::format("type{}", c->type)), c->title);
			}
			float Chance(RE::StaticFunctionTag*, std::int32_t id, std::vector<RE::Actor*> party)
			{
				auto* c = ContractById(id);
				return c ? ChanceOf(*c, party) : 0.f;
			}
			float Hours(RE::StaticFunctionTag*, std::int32_t id, std::int32_t seed)
			{
				auto* c = ContractById(id);
				return c ? HoursOf(*c, seed) : 24.f;
			}
			std::int32_t Stars(RE::StaticFunctionTag*, std::int32_t id)
			{
				auto* c = ContractById(id);
				return c ? c->stars : 1;
			}
			RE::BSFixedString Info(RE::StaticFunctionTag*, std::int32_t id, std::vector<RE::Actor*> party, std::int32_t seed)
			{
				auto* c = ContractById(id);
				if (!c)
					return "?";
				std::string who;
				for (auto* a : party)
					if (a)
						who += (who.empty() ? "" : ", ") + ShortName(a->GetDisplayFullName());
				return fmt::format(fmt::runtime(Text("contractInfo")), c->title, StarsOf(c->stars), c->region, Text(fmt::format("type{}", c->type)),
					static_cast<int>(std::round(HoursOf(*c, seed))), CatsText(c->cats), who.empty() ? Text("nobody") : who,
					party.empty() ? 0 : static_cast<int>(std::round(ChanceOf(*c, party))));
			}
			RE::BSFixedString Title(RE::StaticFunctionTag*, std::int32_t id)
			{
				auto* c = ContractById(id);
				return c ? c->title : std::string("?");
			}
			RE::BSFixedString Report(RE::StaticFunctionTag*, std::int32_t id, bool ok)
			{
				auto* c = ContractById(id);
				return c ? (ok ? c->ok : c->fail) : std::string();
			}
			RE::BSFixedString Reward(RE::StaticFunctionTag*, std::int32_t id, std::int32_t seed, bool ok, std::int32_t bestLevel)
			{
				auto* c = ContractById(id);
				return c ? GiveReward(*c, seed, ok, bestLevel) : std::string();
			}
			void Register(RE::BSScript::IVirtualMachine* vm)
			{
				constexpr const char* k = "HiddenBladeBH";
				vm->RegisterFunction("ContractBoard", k, Board);
				vm->RegisterFunction("ContractLine", k, Line);
				vm->RegisterFunction("ContractChance", k, Chance);
				vm->RegisterFunction("ContractHours", k, Hours);
				vm->RegisterFunction("ContractStars", k, Stars);
				vm->RegisterFunction("ContractInfo", k, Info);
				vm->RegisterFunction("ContractReport", k, Report);
				vm->RegisterFunction("ContractTitle", k, Title);
				vm->RegisterFunction("ContractReward", k, Reward);
			}
		}
