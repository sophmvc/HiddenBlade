// the engine's own checks on PlayIdle's way, logged while OUR PlayIdle runs (main thread, StartKill), taken or refused alike.
// SE 1.5.97, read off the exe:
//   SetupSpecialIdle 38290: +0x7A 32054 (the actor already in a synced anim -> no), +0xD9 36485 (-> no), +0x1D9 36224 (the idle in its race's
//     idle tree), +0x1F6 29074 (the idle's conditions, player subject / victim target), then 38596 -> TESActionData::Process 40551 -> 37996:
//   37996: +0x3C 37998 (pass 1, the checks), +0x6B 37999 (pass 2, perform)
//   37999: +0x33 32049 (the paired start), +0x49 42411
//   32049: +0xAA / +0xC3 32054 (player / victim already synced -> no), +0xFF 32029 player, +0x117 32029 victim (that actor's graph takes its
//     half of the event: no active transition for it in the state its graph is in -> false), +0x122 32039
namespace KillProbe
{
	inline thread_local bool on = false;   // StartKill's thread only, around its PlayIdle (these functions run on the AI threads too)
	inline std::string trail;        // what each step answered

	inline std::string Who(std::uint32_t a_handle)
	{
		RE::NiPointer<RE::TESObjectREFR> r;
		RE::LookupReferenceByHandle(a_handle, r);
		return r ? fmt::format("{:08X}", r->GetFormID()) : std::string("?");
	}

	inline const char* HkStr(const void* a_strPtr)   // an hkStringPtr's text (its low bit is a flag)
	{
		const auto p = *reinterpret_cast<const std::uintptr_t*>(a_strPtr) & ~static_cast<std::uintptr_t>(1);
		return p ? reinterpret_cast<const char*>(p) : "";
	}

	// the active state of every state machine in the actor's root behavior graph(s): "machine:state" (nested behaviors are their own graphs,
	// referenced from the root - their machines show as the reference node)
	inline std::string States(RE::Actor* a)
	{
		std::string out;
		if (!a)
			return out;
		RE::BSTSmartPointer<RE::BSAnimationGraphManager> mgr;
		if (!a->GetAnimationGraphManager(mgr) || !mgr)
			return "(no graph)";
		const auto smVt = RE::VTABLE_hkbStateMachine[0].address();
		for (auto& g : mgr->graphs) {
			auto* bg = g ? g->behaviorGraph : nullptr;
			auto* nodes = bg ? bg->activeNodes : nullptr;
			if (!nodes)
				continue;
			for (auto& ni : *nodes) {
				auto* n = ni.nodeClone ? ni.nodeClone : ni.nodeTemplate;
				if (!n || *reinterpret_cast<std::uintptr_t*>(n) != smVt)
					continue;
				const auto base = reinterpret_cast<std::uintptr_t>(n);
				const int cur = *reinterpret_cast<std::int32_t*>(base + 0x80);
				const auto* arr = reinterpret_cast<const std::uintptr_t*>(base + 0x90);   // hkArray<StateInfo*>: data, size
				const auto* data = reinterpret_cast<const std::uintptr_t*>(arr[0]);
				const int size = *reinterpret_cast<const std::int32_t*>(base + 0x98);
				const char* sname = "?";
				for (int i = 0; data && i < size && i < 512; ++i) {
					const auto si = data[i];
					if (si && *reinterpret_cast<const std::int32_t*>(si + 0x68) == cur) {
						sname = HkStr(reinterpret_cast<const void*>(si + 0x60));
						break;
					}
				}
				out += fmt::format("{}{}:{}", out.empty() ? "" : " > ", HkStr(reinterpret_cast<const char*>(base) + 0x38), sname);
				if (out.size() > 900)
					return out + " ...";
			}
		}
		return out.empty() ? "(none active)" : out;
	}

	inline std::string Vars(RE::Actor* a)
	{
		const auto b = [&](const char* n) { bool v = false; a->GetGraphVariableBool(n, v); return static_cast<int>(v); };
		const auto i = [&](const char* n) { int v = -1; a->GetGraphVariableInt(n, v); return v; };
		const auto f = [&](const char* n) { float v = -1.f; a->GetGraphVariableFloat(n, v); return v; };
		return fmt::format("IsEquipping={} IsUnequipping={} bEquipOk={} iState={} bIsSynced={} bAnimationDriven={} IsAttacking={} IsBlocking={} "
						   "IsSprinting={} IsStaggering={} IsRecoiling={} bInJumpState={} Speed={:.0f} weap={} attack={} knock={} sit={}",
			b("IsEquipping"), b("IsUnequipping"), b("bEquipOk"), i("iState"), b("bIsSynced"), b("bAnimationDriven"), b("IsAttacking"), b("IsBlocking"),
			b("IsSprinting"), b("IsStaggering"), b("IsRecoiling"), b("bInJumpState"), f("Speed"), static_cast<int>(a->AsActorState()->GetWeaponState()),
			static_cast<int>(a->AsActorState()->GetAttackState()), static_cast<int>(a->AsActorState()->GetKnockState()),
			static_cast<int>(a->AsActorState()->GetSitSleepState()));
	}

	inline RE::Actor* ActorOf(std::uint32_t a_handle)
	{
		RE::NiPointer<RE::TESObjectREFR> r;
		RE::LookupReferenceByHandle(a_handle, r);
		return r ? r->As<RE::Actor>() : nullptr;   // the reference is kept alive by the scene (the caller's own handle)
	}

	template <int N>
	struct Bool2   // bool f(mgr, data) at a call site: the answer noted
	{
		static bool thunk(void* a1, void* a2)
		{
			const bool r = func(a1, a2);
			if (on)
				trail += fmt::format(" | {} {}", name, r ? "yes" : "NO");
			return r;
		}
		static inline REL::Relocation<decltype(thunk)> func;
		static inline const char*                      name = "";
	};

	template <int N>
	struct Synced   // 32054(mgr, &handle): that actor is already in a synchronized anim
	{
		static bool thunk(void* a_mgr, std::uint32_t* a_handle)
		{
			const bool r = func(a_mgr, a_handle);
			if (on)
				trail += fmt::format(" | {} {} already synced {}", name, a_handle ? Who(*a_handle) : std::string("?"), r ? "YES" : "no");
			return r;
		}
		static inline REL::Relocation<decltype(thunk)> func;
		static inline const char*                      name = "";
	};

	template <int N>
	struct Half   // 32029(sync, &handle, &event): that actor's graph takes its half of the pair
	{
		static bool thunk(void* a_sync, std::uint32_t* a_handle, RE::BSFixedString* a_event)
		{
			std::string pre;
			RE::Actor* a = nullptr;
			if (on && a_handle) {
				a = ActorOf(*a_handle);
				if (a)
					pre = fmt::format("{} [{}]", States(a), Vars(a));   // before: the state it was asked in
			}
			const bool r = func(a_sync, a_handle, a_event);
			if (on)
				trail += fmt::format(" | {} {} event '{}' {}{}", name, a_handle ? Who(*a_handle) : std::string("?"), a_event ? a_event->c_str() : "",
					r ? "TAKEN" : "REFUSED", pre.empty() ? std::string() : " in: " + pre);
			return r;
		}
		static inline REL::Relocation<decltype(thunk)> func;
		static inline const char*                      name = "";
	};

	// 11-11 round 2: every refusal was 32039 (the sync object: the two graphs both took their halves). It is true only if both of:
	//  62122 (+0x1F0 the lead, +0x3FC each other one): the paired clip's alignment for that participant (where it goes relative to the lead)
	//  76421 (+0x5C7, the follower only) - 11-11 corrected, read again: NOT a ground support check. It returns !blocked: the victim's controller
	//    shape put AT THE SPOT THE CLIP PUTS IT (closest points) and swept there from where it stands (linear cast), blocked if it sinks more
	//    than 0.1 havok (~7 units) into the layers asked for. 32039 asks {0,0,1,1}: the Ground layer + the static world (Static, AnimStatic,
	//    Transparent, Trees, Terrain, TransparentWall, InvisibleWall, TransparentSmallAnim, StairHelper) - never characters (76458's table),
	//    so character collision on or off cannot change it. Every refusal of the 14:35 log (10 of 16, the victim 1.6-10 below the player) was it.
	inline RE::NiPoint3 groundAsked{};   // the spot of the last check (this thread)
	inline bool         groundSet = false;
	inline int          spotForced = 0;  // this session: blocked spots let through
	inline bool         leadRefused = false;   // 12-05: our last PlayIdle was refused on the lead's (the player's) clip alignment - UpdateKill does not retry it

	template <int N>
	struct Align
	{
		static bool thunk(void* a1, void* a2, void* a3)
		{
			const bool r = func(a1, a2, a3);
			if (on) {
				trail += fmt::format(" | clip alignment ({}) {}", N == 0 ? "lead" : "follower", r ? "yes" : "NO");
				if constexpr (N == 0) {
					if (!r)
						leadRefused = true;
				}
			}
			return r;
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct Support
	{
		static bool thunk(void* a_cc, float* a_pos, void* a_layers, bool a_flag)
		{
			const bool r = func(a_cc, a_pos, a_layers, a_flag);
			if (!on)
				return r;
			if (a_pos) {
				trail += fmt::format(" | victim's spot at ({:.0f} {:.0f} {:.1f}) {}", a_pos[0], a_pos[1], a_pos[2],
					r ? "clear" : "BLOCKED by the ground / a static - let through");
				groundAsked = { a_pos[0], a_pos[1], a_pos[2] };
				groundSet = true;
			}
			if (!r) {
				++spotForced;
				SKSE::log::info("assassinate: the victim's spot sinks into the ground / a static - the engine would refuse; let through ({} this session)",
					spotForced);
			}
			return true;
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct Cond   // 29074(conditions, subject, target): the idle's own conditions
	{
		static bool thunk(void* a_cond, RE::TESObjectREFR* a_subject, RE::TESObjectREFR* a_target)
		{
			const bool r = func(a_cond, a_subject, a_target);
			if (on)
				trail += fmt::format(" | idle conditions {}", r ? "pass" : "FAIL");
			return r;
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	// the ground under a spot (a ray down, LOS layer): its height, or NaN when nothing within 200 either way
	inline float GroundZ(RE::Actor* a_ref, const RE::NiPoint3& a_at)
	{
		auto* cell = a_ref ? a_ref->GetParentCell() : nullptr;
		auto* world = cell ? cell->GetbhkWorld() : nullptr;
		if (!world)
			return std::numeric_limits<float>::quiet_NaN();
		const float sc = RE::bhkWorld::GetWorldScale();
		const RE::NiPoint3 from{ a_at.x, a_at.y, a_at.z + 200.f }, to{ a_at.x, a_at.y, a_at.z - 200.f };
		RE::bhkPickData pick;
		pick.rayInput.from = RE::hkVector4(from.x * sc, from.y * sc, from.z * sc, 0.f);
		pick.rayInput.to = RE::hkVector4(to.x * sc, to.y * sc, to.z * sc, 0.f);
		RE::CFilter own{};
		a_ref->GetCollisionFilterInfo(own);
		pick.rayInput.filterInfo.filter = (own.filter & 0xFFFF0000) | static_cast<std::uint32_t>(RE::COL_LAYER::kLOS);
		world->PickObject(pick);
		return pick.rayOutput.HasHit() ? from.z - pick.rayOutput.hitFraction * 400.f : std::numeric_limits<float>::quiet_NaN();
	}

	inline void Install(SKSE::Trampoline& tr)
	{
		if (!REL::Module::IsSE()) {
			SKSE::log::info("kill probe: not SE 1.5.97 - off");
			return;
		}
		const auto callsTo = [](std::uintptr_t a_site, std::uintptr_t a_target) {
			return *reinterpret_cast<const std::uint8_t*>(a_site) == 0xE8 && a_site + 5 + *reinterpret_cast<const std::int32_t*>(a_site + 1) == a_target;
		};
		int n = 0, bad = 0;
		const auto put = [&](std::uint64_t a_fn, std::uintptr_t a_off, std::uint64_t a_callee, auto& a_func, auto a_thunk) {
			const auto site = REL::ID(a_fn).address() + a_off;
			if (!callsTo(site, REL::ID(a_callee).address())) {
				SKSE::log::warn("kill probe: {} +{:X} is not a call to {} - not hooked", a_fn, a_off, a_callee);
				++bad;
				return;
			}
			a_func = tr.write_call<5>(site, a_thunk);
			++n;
		};
		Bool2<0>::name = "pass 1 (checks)";
		put(37996, 0x3C, 37998, Bool2<0>::func, Bool2<0>::thunk);
		Bool2<1>::name = "pass 2 (perform)";
		put(37996, 0x6B, 37999, Bool2<1>::func, Bool2<1>::thunk);
		Bool2<2>::name = "paired start";
		put(37999, 0x33, 32049, Bool2<2>::func, Bool2<2>::thunk);
		Bool2<3>::name = "after start (42411)";
		put(37999, 0x49, 42411, Bool2<3>::func, Bool2<3>::thunk);
		Synced<0>::name = "player";
		put(32049, 0xAA, 32054, Synced<0>::func, Synced<0>::thunk);
		Synced<1>::name = "victim";
		put(32049, 0xC3, 32054, Synced<1>::func, Synced<1>::thunk);
		Synced<2>::name = "idle setup: actor";
		put(38290, 0x7A, 32054, Synced<2>::func, Synced<2>::thunk);
		Half<0>::name = "player graph";
		put(32049, 0xFF, 32029, Half<0>::func, Half<0>::thunk);
		Half<1>::name = "victim graph";
		put(32049, 0x117, 32029, Half<1>::func, Half<1>::thunk);
		Bool2<4>::name = "sync object (32039)";
		put(32049, 0x122, 32039, Bool2<4>::func, Bool2<4>::thunk);
		put(38290, 0x1F6, 29074, Cond::func, Cond::thunk);
		put(32039, 0x1F0, 62122, Align<0>::func, Align<0>::thunk);
		put(32039, 0x3FC, 62122, Align<1>::func, Align<1>::thunk);
		put(32039, 0x5C7, 76421, Support::func, Support::thunk);
		SKSE::log::info("kill probe: {} call sites hooked, {} not the expected call", n, bad);
	}
}
