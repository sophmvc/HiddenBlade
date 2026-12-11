// game's own aggro radius actors do (a giant by its mammoths). Until the player strikes someone, or assassinates someone while an enemy
// watches: then the fight is a fight, and the robes work again only once it is over. People only; only those who would have attacked;
// never one a quest holds in an alias (its fight may be the quest's), one angry with the player, or a frenzied one.
//
// How the game decides (SE 1.5.97, read off the disassembly on 11-19): the detection event of actor A about target T is worked in ID 38739:
//   +0x0F3  call 38715(A, T)  "attack?"  true -> 38375 starts the combat
//   +0x15A  call 38714(A, T)  "warn?"    A's base has Aggro Radius Behaviour, T inside its warn radius, A would be hostile -> 36411
//   +0x1DC  call 36411(A, &T) builds the warn package (type 14) and gives it the base's three radii (TESAIForm::GetAggroRadius = ID 14332,
//           called at 36411 +0x147 (the package's own radius, index 1), +0x1A3 (attack, 2), +0x1BB (warn / attack, 1), +0x1CF (warn, 0))
// Here: "attack?" answers no for the player in the robes; "warn?" answers yes inside fWarnRadius for one that would have attacked and is not
// warning already; the warn package is given our radii - warn fWarnRadius, warn / attack 0, attack 0: it never turns into an attack, face
// to face or not. Nothing in any form is changed (no base data, no factions), so nothing of it is ever in a save.
// SE only (the offsets are 1.5.97's); every site is checked before any is written - all or none.
namespace Disguise
{
	constexpr double kCalm = 3.0;        // out of combat this long: the robes work again
	constexpr double kProvoked = 8.0;    // an assassination was watched: off at least this long (the watchers attack, the fight keeps it off)
	constexpr double kWitnessWindow = 2.0;
	constexpr float  kWitnessRange = 3000.f;

	std::atomic<bool>  on{ false };      // worn, switched on, not suspended. Written on the main thread, read wherever the AI works
	std::atomic<bool>  wornA{ false };   // worn and switched on (suspended or not): for the log of what got through
	std::atomic<bool>  struck{ false };  // the player struck someone since the last Tick
	std::atomic<int>   nHeld{ 0 };       // starts of a fight held back (the gate below)
	std::atomic<int>   nHeldF{ 0 };      // 11-20 a follower's own starts of a fight held back
	std::atomic<std::uint32_t> heldSites{ 0 }, passSites{ 0 };   // sites logged once each with their trail
	thread_local int   t_explicit = 0;   // a script / the console is asking for this fight: never held back
	std::atomic<float> warnR{ 450.f };
	std::atomic<int>   nBlocked{ 0 }, nWarned{ 0 };
	thread_local bool  t_radii = false;  // the warn package being built is ours: the radii it asks for are ours
	bool               installed = false;
	// main thread
	std::vector<std::string> plugins;    // lower case: body armor from one of these is "the robes"
	// body clothing). The robes get it at load (Enchant below), it can be taken off them at the arcane enchanter and put on anything else
	// worn on the body. With it in the plugin the effect is what counts, not where the armor is from; an older HiddenBlade.esp without it:
	// the plugins' body armor, as before
	RE::EffectSetting*   mgef = nullptr;
	RE::EnchantmentItem* ench = nullptr;
	bool   worn = false, suspended = false;
	double calmSince = -1., checkAt = 0., witnessUntil = -1., holdUntil = -1., logAt = 0.;
	int    loggedBlocked = 0, loggedWarned = 0, loggedHeld = 0;

	void SetPlugins(std::string a_list)
	{
		plugins.clear();
		std::transform(a_list.begin(), a_list.end(), a_list.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		for (std::size_t a = 0; a < a_list.size();) {
			auto b = a_list.find(',', a);
			if (b == std::string::npos)
				b = a_list.size();
			auto k = a_list.substr(a, b - a);
			while (!k.empty() && k.front() == ' ') k.erase(k.begin());
			while (!k.empty() && k.back() == ' ') k.pop_back();
			if (!k.empty())
				plugins.push_back(k);
			a = b + 1;
		}
	}

	// why A is NOT kept from attacking the player (nullptr = it is kept from it). The robes' own state is not asked here
	const char* Exempt(RE::Actor* a)
	{
		if (g_kwNPC && !a->HasKeyword(g_kwNPC))   // people only
			return "not a person";
		if (a->GetActorRuntimeData().boolFlags.all(RE::Actor::BOOL_FLAGS::kAngryWithPlayer))   // the game's own "provoked by the player"
			return "angry with the player (the game's own flag)";
		// alias" says nothing about its fight - with comment / fame / scene mods about, every other NPC near the player is in some
		// quest's alias. A fight a quest really wants is started by its script, and that is let through whatever this says (t_explicit).
		// Off by default now: [Disguise] bSkipQuestActors=1 brings it back
		if (g_cfg.disguiseSkipQuest && a->extraList.HasType(RE::ExtraDataType::kAliasInstanceArray))
			return "a quest holds it in an alias ([Disguise] bSkipQuestActors=1)";
		if (a->AsActorValueOwner()->GetActorValue(RE::ActorValue::kAggression) >= 3.f)   // frenzied (the frenzy needle too)
			return "frenzied";
		if (a->IsGuard())   // 11-19 b: a guard fights criminals, by the arrest's own rules
			return "a guard";
		return nullptr;
	}
	// A would be kept from attacking T on sight
	bool Affects(RE::Actor* a, RE::Actor* t)
	{
		if (!on.load(std::memory_order_relaxed) || !a || !t || !t->IsPlayerRef())
			return false;
		return Exempt(a) == nullptr;
	}


	struct ShouldAttack
	{
		static bool thunk(RE::Actor* a, RE::Actor* t)
		{
			const bool r = func(a, t);
			if (r && Affects(a, t)) {
				nBlocked.fetch_add(1, std::memory_order_relaxed);
				return false;
			}
			return r;
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct ShouldWarn
	{
		static bool thunk(RE::Actor* a, RE::Actor* t)
		{
			if (func(a, t))   // the game's own aggro radius actors: as ever
				return true;
			if (!g_cfg.disguiseWarn || !Affects(a, t) || a->IsDead() || t->IsDead() || a->IsInCombat())
				return false;
			const float R = warnR.load(std::memory_order_relaxed);
			if (R <= 0.f || a->GetPosition().GetSquaredDistance(t->GetPosition()) >= R * R)
				return false;
			if (auto* pkg = a->GetCurrentPackage(); pkg && pkg->packData.packType.underlying() == 14)   // the warn package: warning already
				return false;
			if (!ShouldAttack::func(a, t))   // it would not have attacked: nothing to warn about
				return false;
			nWarned.fetch_add(1, std::memory_order_relaxed);
			return true;
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct StartWarn
	{
		static void thunk(RE::Actor* a, std::uint32_t* a_target)
		{
			auto* pc = RE::PlayerCharacter::GetSingleton();
			t_radii = pc && a_target && *a_target == pc->GetHandle().native_handle() && Affects(a, pc);
			func(a, a_target);
			t_radii = false;
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// the four radius reads of the warn package's builder: 0 its own radius, 1 attack, 2 warn / attack, 3 warn
	template <int I>
	struct Radius
	{
		static std::uint32_t thunk(RE::TESAIForm* a_ai, std::uint32_t a_index)
		{
			if (t_radii)
				return (I == 0 || I == 3) ? static_cast<std::uint32_t>(warnR.load(std::memory_order_relaxed)) : 0u;
			return func(a_ai, a_index);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct Site
	{
		int            fn;
		std::ptrdiff_t off;
		int            callee;
	};
	constexpr Site kSites[7] = { { 38739, 0x0F3, 38715 }, { 38739, 0x15A, 38714 }, { 38739, 0x1DC, 36411 },
		                         { 36411, 0x147, 14332 }, { 36411, 0x1A3, 14332 }, { 36411, 0x1BB, 14332 }, { 36411, 0x1CF, 14332 } };

	// detection event is one way into a fight of many: the game starts every one through Actor::StartCombat (ID 37608; it already turns
	// down the player, the restrained, the unconscious, the dead) from ten call sites - the search after a sound, the alarm, the group
	// joining in, the warn package running out. All ten ask here first: one the robes keep from attacking does not start a fight with
	// the player, by any way in. What still does: the robes suspended (the player struck someone - PlayerStruck - or was seen
	// assassinating), those Exempt names, and a fight a script or the console asks for (their six calls are marked: t_explicit).
	// The first start held back / let through at each site is logged with where it came from (addresses in SkyrimSE.exe)
	// the quests that hold it, for the log
	std::string Aliases(RE::Actor* a)
	{
		std::string s;
		if (auto* x = a->extraList.GetByType<RE::ExtraAliasInstanceArray>()) {
			RE::BSReadLockGuard l(x->lock);
			for (auto* d : x->aliases)
				if (d && d->quest && s.size() < 300)
					s += fmt::format(" {}/{}", d->quest->GetFormEditorID(), d->alias ? d->alias->aliasName.c_str() : "?");
		}
		return s.empty() ? std::string(" none") : s;
	}
	// each actor's first start held back / let through is logged, not every one
	std::mutex                       logMx;
	std::unordered_set<RE::FormID>   loggedHeldA, loggedPassA;
	bool FirstFor(std::unordered_set<RE::FormID>& a_set, RE::FormID a_id)
	{
		std::scoped_lock lk(logMx);
		return a_set.size() < 400 && a_set.insert(a_id).second;
	}
	std::string Trail()
	{
		void*      st[14]{};
		const auto n = CaptureStackBackTrace(1, 14, st, nullptr);
		const auto base = REL::Module::get().base(), end = base + 0x4000000;
		std::string s;
		for (int i = 0; i < n; ++i)
			if (const auto p = reinterpret_cast<std::uintptr_t>(st[i]); p >= base && p < end)
				s += fmt::format(" {:X}", p - base);
		return s;
	}
	constexpr Site kCombatSites[10] = { { 36299, 0x4E, 37608 }, { 36496, 0xF2, 37608 }, { 36496, 0x10D, 37608 }, { 38252, 0x0C, 37608 },
		                                { 38621, 0xE0, 37608 }, { 38621, 0x4AC, 37608 }, { 38667, 0x30C, 37608 }, { 39012, 0x21E, 37608 },
		                                { 39712, 0xDF, 37608 }, { 40393, 0xA4, 37608 } };
	// second later both were "kept from starting a fight" - through none of the six. A script's StartCombat does not start the fight
	// itself: it queues a request (the two handles) that the actor's update takes up a frame later, on a job thread - 36016 +E54, the
	// call the logged trail came through (39012 <- 38375 <- 36016 +E59 <- 35916 <- 35582 <- 38136, the job). A fight seen and
	// begun by the AI does not come this way (38739 and the others call 38375 themselves; their trails in the logs: 628B08, 677FE1).
	// What it did: the quest's enemies stood there hostile and never fought the player; the followers fought them; nobody in that
	// fight could be talked to
	constexpr Site kScriptSites[7] = { { 53917, 0x46, 38375 }, { 55215, 0x8B, 38375 }, { 21581, 0x1AE, 38375 },
		                               { 21724, 0xCB, 38375 }, { 21724, 0x113, 38375 }, { 21724, 0x19B, 38375 },
		                               { 36016, 0xE54, 38375 } };
	template <int I>
	struct Combat
	{
		static bool thunk(RE::Actor* a, RE::Actor* t, void* a3, void* a4)
		{
			// starts no fight with anyone while the run lasts; he stood in his fight stance and slid along. Being killed is no fight
			if (a && QuestRun::Holds(a)) {
				static double lastLog = -1e9;
				if (g_now - lastLog > 2.)
					SKSE::log::info("quest run: {:08X} '{}' kept from starting a fight with {:08X} '{}' - it runs its route", a->GetFormID(), a->GetName(),
						t ? t->GetFormID() : 0u, t ? t->GetName() : "");
				lastLog = g_now;
				return false;
			}
			if (a && t && a != t && g_cfg.noFriendFights && t_explicit == 0 && !a->IsPlayerRef() && !t->IsPlayerRef() && IsFriend(a) && IsFriend(t)) {
				if (FirstFor(loggedHeldA, a->GetFormID()))
					SKSE::log::info("friends: {:08X} '{}' kept from starting a fight with {:08X} '{}' - both on the player's side", a->GetFormID(), a->GetName(),
						t->GetFormID(), t->GetName());
				return false;
			}
			// stood there, and the follower went for it - a fight around a player nobody was fighting. While the robes work (worn, not
			// suspended: no fight of the player's, nobody struck) one on the player's side starts no fight; what it still does: answer
			// one that is already fighting the player's side (its target the player or one of them), a fight a script asks for. The
			// player strikes someone -> the robes are off -> the followers fight as ever
			if (a && t && !t->IsPlayerRef() && g_cfg.disguiseFollowers && t_explicit == 0 && wornA.load(std::memory_order_relaxed) &&
				on.load(std::memory_order_relaxed) && IsFriend(a)) {
				bool attacked = false;
				if (t->IsInCombat()) {
					auto ct = t->GetActorRuntimeData().currentCombatTarget.get();
					attacked = ct && (ct->IsPlayerRef() || ct.get() == a || IsFriend(ct.get()));
				}
				if (!attacked) {
					nHeldF.fetch_add(1, std::memory_order_relaxed);
					if (FirstFor(loggedHeldA, a->GetFormID()))
						SKSE::log::info("disguise: {:08X} '{}' (on the player's side) kept from starting a fight with {:08X} '{}' - the robes work, the followers start none "
							"([Disguise] bFollowersHold)", a->GetFormID(), a->GetName(), t->GetFormID(), t->GetName());
					return false;
				}
			}
			if (a && t && t->IsPlayerRef() && wornA.load(std::memory_order_relaxed)) {
				const char* why = t_explicit > 0 ? "a script / the console asks for it" :
				                  !on.load(std::memory_order_relaxed) ? "the robes are suspended (a fight, the player struck someone, an assassination was seen)" : Exempt(a);
				if (!why) {
					nHeld.fetch_add(1, std::memory_order_relaxed);
					heldSites.fetch_or(1u << I);
					if (FirstFor(loggedHeldA, a->GetFormID()))
						SKSE::log::info("disguise: {:08X} '{}' kept from starting a fight with the player (site {} +{:X}; quests holding it:{}) - from{}", a->GetFormID(),
							a->GetName(), kCombatSites[I].fn, kCombatSites[I].off, Aliases(a), Trail());
					return false;
				}
				passSites.fetch_or(1u << I);
				if (FirstFor(loggedPassA, a->GetFormID()))
					SKSE::log::info("disguise: {:08X} '{}' starts a fight with the player (site {} +{:X}) - not held back: {} (quests holding it:{}) - from{}", a->GetFormID(),
						a->GetName(), kCombatSites[I].fn, kCombatSites[I].off, why, Aliases(a), Trail());
			}
			return func(a, t, a3, a4);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};
	template <int I>
	struct Script
	{
		static bool thunk(void* a1, void* a2, void* a3, void* a4)
		{
			++t_explicit;
			const bool r = func(a1, a2, a3, a4);
			--t_explicit;
			return r;
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};
	// the player struck someone (the hit event, any thread): the robes are off from this moment - the struck one's fight starts with its
	// next look at the player. Tick does the rest (kProvoked)
	void PlayerStruck(RE::Actor*)
	{
		if (wornA.load(std::memory_order_relaxed) && on.exchange(false))
			struck = true;
	}

	void Install(SKSE::Trampoline& tr)
	{
		// for it, the robes did nothing and nothing got the enchantment). Only a site that is no call at all stops it
		std::string shared;
		for (const auto& s : kSites) {
			const auto info = LookAtCallSite(REL::ID(s.fn).address() + s.off, REL::ID(s.callee).address());
			if (!info.call) {
				SKSE::log::warn("disguise: {} +{:X} is no call (another plugin rewrote it, or not 1.5.97) - the robes' effect is off", s.fn, s.off);
				return;
			}
			if (!info.vanilla)
				shared += fmt::format(" {} +{:X} ({})", s.fn, s.off, info.owner);
		}
		const auto at = [](int i) { return REL::ID(kSites[i].fn).address() + kSites[i].off; };
		ShouldAttack::func = tr.write_call<5>(at(0), ShouldAttack::thunk);
		ShouldWarn::func = tr.write_call<5>(at(1), ShouldWarn::thunk);
		StartWarn::func = tr.write_call<5>(at(2), StartWarn::thunk);
		Radius<0>::func = tr.write_call<5>(at(3), Radius<0>::thunk);
		Radius<1>::func = tr.write_call<5>(at(4), Radius<1>::thunk);
		Radius<2>::func = tr.write_call<5>(at(5), Radius<2>::thunk);
		Radius<3>::func = tr.write_call<5>(at(6), Radius<3>::thunk);
		installed = true;
		SKSE::log::info("disguise: 7 sites hooked (attack on sight, warn, the warn package and its radii){}", shared.empty() ? std::string() :
			" - on top of another plugin's hook at" + shared);
		// 11-19 b every start of a fight (ten sites, calls and one jump), and the seven a script / the console start one from. All seventeen
		// or none: with only some, a fight would still start through the rest
		const auto look = [](const Site& s) {
			const auto at = REL::ID(s.fn).address() + s.off;
			const auto op = *reinterpret_cast<const std::uint8_t*>(at);
			return op == 0xE8 || op == 0xE9;
		};
		for (const auto& s : kCombatSites)
			if (!look(s)) {
				SKSE::log::warn("disguise: {} +{:X} is no call - the starts of a fight are not gated (attack on sight still is)", s.fn, s.off);
				return;
			}
		for (const auto& s : kScriptSites)
			if (!look(s)) {
				SKSE::log::warn("disguise: {} +{:X} is no call - the starts of a fight are not gated (attack on sight still is)", s.fn, s.off);
				return;
			}
		const auto hook = [&tr](const Site& s, auto a_thunk) {
			const auto at = REL::ID(s.fn).address() + s.off;
			return *reinterpret_cast<const std::uint8_t*>(at) == 0xE9 ? tr.write_branch<5>(at, a_thunk) : tr.write_call<5>(at, a_thunk);
		};
		Combat<0>::func = hook(kCombatSites[0], Combat<0>::thunk);
		Combat<1>::func = hook(kCombatSites[1], Combat<1>::thunk);
		Combat<2>::func = hook(kCombatSites[2], Combat<2>::thunk);
		Combat<3>::func = hook(kCombatSites[3], Combat<3>::thunk);
		Combat<4>::func = hook(kCombatSites[4], Combat<4>::thunk);
		Combat<5>::func = hook(kCombatSites[5], Combat<5>::thunk);
		Combat<6>::func = hook(kCombatSites[6], Combat<6>::thunk);
		Combat<7>::func = hook(kCombatSites[7], Combat<7>::thunk);
		Combat<8>::func = hook(kCombatSites[8], Combat<8>::thunk);
		Combat<9>::func = hook(kCombatSites[9], Combat<9>::thunk);
		Script<0>::func = hook(kScriptSites[0], Script<0>::thunk);
		Script<1>::func = hook(kScriptSites[1], Script<1>::thunk);
		Script<2>::func = hook(kScriptSites[2], Script<2>::thunk);
		Script<3>::func = hook(kScriptSites[3], Script<3>::thunk);
		Script<4>::func = hook(kScriptSites[4], Script<4>::thunk);
		Script<5>::func = hook(kScriptSites[5], Script<5>::thunk);
		Script<6>::func = hook(kScriptSites[6], Script<6>::thunk);
		SKSE::log::info("disguise: 10 starts of a fight gated, 7 script / console starts marked (the queued request of a script's StartCombat among them)");
	}

	// the game's data is in (main thread): the enchantment looked up, and given to every playable body armor of the robes' plugins that
	// has none (and may have one). On the form itself, each start: nothing of it is in a save or in any plugin
	void DataLoaded()
	{
		SetPlugins(g_cfg.disguisePlugins);
		auto* dh = RE::TESDataHandler::GetSingleton();
		if (!dh)
			return;
		mgef = dh->LookupForm<RE::EffectSetting>(0xA50, "HiddenBlade.esp");
		ench = dh->LookupForm<RE::EnchantmentItem>(0xA51, "HiddenBlade.esp");
		int given = 0, had = 0, barred = 0;
		if (mgef && ench && installed && g_cfg.disguiseEnchant) {
			auto* noEnch = RE::TESForm::LookupByID<RE::BGSKeyword>(0xC27BD);   // MagicDisallowEnchanting
			for (auto* armor : dh->GetFormArray<RE::TESObjectARMO>()) {
				if (!armor || !armor->HasPartOf(RE::BGSBipedObjectForm::BipedObjectSlot::kBody) || (armor->GetFormFlags() & RE::TESObjectARMO::RecordFlags::kNonPlayable))
					continue;
				auto* file = armor->GetFile(0);
				if (!file)
					continue;
				std::string from{ file->fileName };
				std::transform(from.begin(), from.end(), from.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				if (std::find(plugins.begin(), plugins.end(), from) == plugins.end())
					continue;
				if (armor->formEnchanting) {
					++had;
					continue;
				}
				if (noEnch && armor->HasKeyword(noEnch)) {
					++barred;
					continue;
				}
				armor->formEnchanting = ench;
				++given;
			}
		}
		SKSE::log::info("disguise: {} plugin(s) are the robes' ({}); the enchantment {} - given to {} body armor(s), {} had one of their own, {} may not be enchanted; warn {} inside {:.0f}",
			plugins.size(), g_cfg.disguisePlugins, mgef && ench ? "is in HiddenBlade.esp" : "is NOT in HiddenBlade.esp (an older one): the plugins' body armor counts instead",
			given, had, barred, g_cfg.disguiseWarn, g_cfg.disguiseWarnRadius);
	}

	// the player has the effect: the enchantment's effect is active on them (anything enchanted with it, the player's own work too), or
	// the body armor carries the enchantment (the robes, should its effect not be on yet). Without the enchantment in the plugin: body armor
	// from one of the plugins. a_from: what it was found by, for the log
	bool Worn(RE::PlayerCharacter* pc, std::string& a_from)
	{
		auto* body = pc->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kBody);
		if (mgef && ench) {
			if (auto* mt = pc->AsMagicTarget(); mt && mt->HasMagicEffect(mgef)) {
				a_from = "the enchantment's effect is on the player";
				return true;
			}
			if (body && body->formEnchanting == ench) {
				a_from = "the body armor carries the enchantment";
				return true;
			}
			a_from = "no enchantment";
			return false;
		}
		if (body)
			if (auto* file = body->GetFile(0)) {
				std::string from{ file->fileName };
				std::transform(from.begin(), from.end(), from.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				a_from = "body armor from '" + from + "'";
				return std::find(plugins.begin(), plugins.end(), from) != plugins.end();
			}
		a_from = "no body armor";
		return false;
	}

	// an enemy that sees the player right now (main thread)
	RE::Actor* Witness(RE::PlayerCharacter* pc)
	{
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return nullptr;
		const auto pp = pc->GetPosition();
		for (auto& h : pl->highActorHandles) {
			auto  ptr = h.get();
			auto* a = ptr.get();
			if (!a || a == pc || a->IsDead() || !a->Is3DLoaded() || a->IsPlayerTeammate() || (g_kwNPC && !a->HasKeyword(g_kwNPC)))
				continue;
			if (a->GetPosition().GetDistance(pp) > kWitnessRange || a->RequestDetectionLevel(pc) <= 0 || !a->IsHostileToActor(pc))
				continue;
			bool unused = false;
			if (a->HasLineOfSight(pc, unused))
				return a;
		}
		return nullptr;
	}

	// an assassination is over (UpdateKill's end): for a moment, an enemy seeing the player makes it a fight
	void KillEnded()
	{
		if (worn && !suspended)
			witnessUntil = g_now + kWitnessWindow;
	}

	void Reset()   // a game is loading / a new game
	{
		on = false;
		wornA = false;
		struck = false;
		worn = suspended = false;
		calmSince = witnessUntil = holdUntil = -1.;
		checkAt = 0.;
	}

	// 11-20 a fight between two on the player's side that is going already (started before the gate saw it, or loaded from a save): stopped
	double friendSweepAt = 0.;
	void StopFriendFights()
	{
		if (!g_cfg.noFriendFights || g_now < friendSweepAt)
			return;
		friendSweepAt = g_now + 0.5;
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return;
		for (auto& h : pl->highActorHandles) {
			auto  ap = h.get();
			auto* a = ap.get();
			if (!a || a->IsDead() || !a->IsInCombat() || !IsFriend(a))
				continue;
			auto tp = a->GetActorRuntimeData().currentCombatTarget.get();
			auto* t = tp.get();
			if (!t || t->IsPlayerRef() || t == a || !IsFriend(t))
				continue;
			SKSE::log::info("friends: {:08X} '{}' was fighting {:08X} '{}' - both on the player's side, stopped", a->GetFormID(), a->GetName(), t->GetFormID(),
				t->GetName());
			a->StopCombat();
			if (t->IsInCombat()) {
				auto tt = t->GetActorRuntimeData().currentCombatTarget.get();
				if (tt.get() == a)
					t->StopCombat();
			}
		}
	}

	void Tick(RE::PlayerCharacter* pc)   // every frame, main thread
	{
		StopFriendFights();
		if (g_now < checkAt)
			return;
		checkAt = g_now + 0.25;
		const bool cfgOn = g_cfg.disguise && installed;
		std::string from;
		const bool w = cfgOn && Worn(pc, from);
		if (w != worn)
			SKSE::log::info("disguise: {} ({})", w ? "on - enemies do not attack on sight" : "off", cfgOn ? from : std::string("switched off / not hooked"));
		worn = w;
		wornA = w;
		if (struck.exchange(false)) {   // 11-19 b the player struck someone: off, and for a while (PlayerStruck switched `on` off already)
			if (!suspended && worn)
				SKSE::log::info("disguise: the player struck someone - the robes do nothing for {:.0f} s at least, and until any fight is over", kProvoked);
			suspended = true;
			calmSince = -1.;
			holdUntil = g_now + kProvoked;
		}
		if (pc->IsInCombat()) {
			if (!suspended && worn)
				SKSE::log::info("disguise: a fight - the robes do nothing until it is over");
			suspended = true;
			calmSince = -1.;
		} else if (suspended) {
			if (calmSince < 0.)
				calmSince = g_now;
			if (g_now - calmSince >= kCalm && g_now >= holdUntil) {
				suspended = false;
				{
					std::scoped_lock lk(logMx);
					loggedHeldA.clear();
					loggedPassA.clear();
				}
				if (worn)
					SKSE::log::info("disguise: out of the fight - the robes work again");
			}
		}
		if (witnessUntil > 0.) {
			if (g_now > witnessUntil || !worn || suspended)
				witnessUntil = -1.;
			else if (auto* a = Witness(pc)) {
				suspended = true;
				calmSince = -1.;
				holdUntil = g_now + kProvoked;
				witnessUntil = -1.;
				SKSE::log::info("disguise: {:08X} '{}' saw the player right after the assassination - the robes are off, it may attack", a->GetFormID(), a->GetName());
			}
		}
		warnR = g_cfg.disguiseWarnRadius;
		on = cfgOn && worn && !suspended;
		if (g_now >= logAt) {
			logAt = g_now + 5.;
			const int b = nBlocked.load(), wn = nWarned.load(), hd = nHeld.load();
			if (b != loggedBlocked || wn != loggedWarned || hd != loggedHeld)
				SKSE::log::info("disguise: in the last 5 s {} attack(s) on sight held back, {} start(s) of a fight held back, {} warning(s) started", b - loggedBlocked,
					hd - loggedHeld, wn - loggedWarned);
			loggedBlocked = b;
			loggedWarned = wn;
			loggedHeld = hd;
		}
	}
}
