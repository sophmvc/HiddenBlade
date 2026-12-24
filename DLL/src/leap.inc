// (HiddenBlade_Ezio.esp GLOB 0x847 HBQ4_LeapOn >= 1), a fall the player starts high above deep water is a leap of faith:
//   the player in the air (a jump or a step off), the spot the fall comes down on (straight down, or ahead along the way the player goes)
//   has water fLeapMinDrop or more below the feet, nothing in the way down to it, and the bottom 100+ under the surface (or none found);
//   -> SPEL 0x849 HBQ4_LeapSpell added to the player (11-21 b: an ability, MGEF 0x848 HBQ4_LeapMark hidden: OAR swaps mt_jumpfall 1P / 3P by it), the eagle
//      cry (SNDR 0xC57, Ezio's third quest), ModEvent HB_LeapStart. Already falling when it is seen: the fall entered again (JumpFall) so
//      OAR looks at its conditions with the mark on.
//   -> in the water (swimming) or on the ground: the ability removed (whoever added it), ModEvent HB_LeapDone (numArg 1 = the water, 0 = the ground).
// A fall with the mark already on (the quest's own leap from the platform) is the quest's: left alone. The records missing (no plugin,
// an older one, the release): off. Main thread
namespace Leap
{
	RE::TESGlobal*              g_on = nullptr;
	RE::SpellItem*              g_spell = nullptr;
	RE::EffectSetting*          g_mark = nullptr;
	RE::BGSSoundDescriptorForm* g_eagle = nullptr;
	bool                        g_ready = false;

	struct State
	{
		bool         active = false;
		double       since = 0., groundSince = -1., checkedAt = -10., quietUntil = 0.;
		RE::NiPoint3 last{};
		double       lastAt = -1.;
		RE::NiPoint3 vel{};   // smoothed, units / s
		float        fromZ = 0.f, water = 0.f;
		bool         midairLogged = false;
	};
	inline State g_st;

	constexpr float kGravity = 686.f;   // units / s^2: 9.8 m/s^2 at 70 units to the metre

	inline void Load()
	{
		auto* dh = RE::TESDataHandler::GetSingleton();
		if (dh && dh->LookupModByName("HiddenBlade_Ezio.esp")) {
			g_on = dh->LookupForm<RE::TESGlobal>(0x847, "HiddenBlade_Ezio.esp");
			g_mark = dh->LookupForm<RE::EffectSetting>(0x848, "HiddenBlade_Ezio.esp");
			g_spell = dh->LookupForm<RE::SpellItem>(0x849, "HiddenBlade_Ezio.esp");
			g_eagle = dh->LookupForm<RE::BGSSoundDescriptorForm>(0xC57, "HiddenBlade_Ezio.esp");
		}
		g_ready = g_on && g_mark && g_spell;
		SKSE::log::info("leap: {} (switch {}, mark {}, spell {}, eagle {})", g_ready ? "ready" : "OFF - HiddenBlade_Ezio.esp has no leap records", g_on != nullptr,
			g_mark != nullptr, g_spell != nullptr, g_eagle != nullptr);
	}

	// the water's surface at a spot (the engine's own reading: the cell's water and placed water); lowest float = none
	inline float WaterAt(const RE::NiPoint3& p, RE::TESObjectCELL* a_fallback)
	{
		float w = -FLT_MAX;
		auto* tes = RE::TES::GetSingleton();
		RE::TESObjectCELL* cell = tes ? tes->GetCell(p) : nullptr;
		if (!cell)
			cell = a_fallback;
		if (!cell)
			return w;
		// 12-23 not TES::GetWaterHeight (13212 / 13358): the Address Library has no 13358 for 1.7.99 and later, and asking for it closed the
		// game at the first jump. The same reading made here, as read off the 1.5.97 function, with the cell's own (18543 / 19002, there on
		// every version): this cell's placed water or its own level; an outdoor cell with no placed water at the spot - the placed water of
		// the eight cells around it, if one reaches the spot. The cell's own sets h even when it says no (the cell's level, or none)
		const auto sane = [](float h) { return h > -1e7f && h < 1e7f; };
		float      h = -FLT_MAX;
		const bool placed = cell->GetWaterHeight(p, h);
		if (sane(h))
			w = h;
		if (placed || !tes || cell->IsInteriorCell())
			return w;
		for (int x = -1; x <= 1; ++x)
			for (int y = -1; y <= 1; ++y) {
				if (x == 0 && y == 0)
					continue;
				auto* c = tes->GetCell(RE::NiPoint3{ p.x + 4096.f * x, p.y + 4096.f * y, p.z });
				float n = -FLT_MAX;
				if (c && c != cell && c->IsAttached() && c->GetWaterHeight(p, n) && sane(n))
					return n;
			}
		return w;
	}

	inline bool HasMark(RE::PlayerCharacter* pc)
	{
		auto* mt = pc->AsMagicTarget();
		return mt && g_mark && mt->HasMagicEffect(g_mark);
	}

	inline void DropSpell(RE::PlayerCharacter* pc)
	{
		if (g_spell && pc->HasSpell(g_spell))
			pc->RemoveSpell(g_spell);
	}

	inline void End(RE::PlayerCharacter* pc, bool a_water, const char* a_why)
	{
		auto& s = g_st;
		if (!s.active)
			return;
		s.active = false;
		s.quietUntil = g_now + 0.6;
		DropSpell(pc);
		bh::Event("HB_LeapDone", "", a_water ? 1.f : 0.f, pc);
		SKSE::log::info("leap: over after {:.2f} s - {} (from {:.0f} above the water, now {:.0f})", g_now - s.since, a_why, s.fromZ - s.water, pc->GetPositionZ() - s.water);
	}

	inline void Stop()
	{
		g_st = {};
	}

	inline void Tick(RE::PlayerCharacter* pc, float a_dt)
	{
		auto& s = g_st;
		if (!pc || a_dt <= 0.f)
			return;
		// the player's velocity, from the positions (smoothed a little)
		const auto p = pc->GetPosition();
		if (s.lastAt >= 0. && g_now > s.lastAt) {
			const float dt = static_cast<float>(g_now - s.lastAt);
			if (dt < 0.25f) {
				const RE::NiPoint3 v = (p - s.last) / dt;
				s.vel = s.vel + (v - s.vel) * std::min(1.f, dt * 12.f);
			} else
				s.vel = {};
		}
		s.last = p;
		s.lastAt = g_now;
		auto* as = pc->AsActorState();
		const bool swimming = as->IsSwimming();
		const bool midair = pc->IsInMidair();
		if (s.active) {
			if (swimming)
				End(pc, true, "in the water");
			else if (!midair) {
				if (s.groundSince < 0.)
					s.groundSince = g_now;
				else if (g_now - s.groundSince > 0.1)
					End(pc, false, "on the ground");
			} else
				s.groundSince = -1.;
			if (s.active && g_now - s.since > 15.)
				End(pc, false, "15 s and still in the air");
			return;
		}
		// 11-21 c (quest four's QA): a save in the air, loaded - Stop() cleared our state, the save kept the ability: every jump after
		// it played the leap's fall. Past the ceremony (switch >= 1) the quest's own leap is over, so one on the player now is a leftover
		if (g_ready && g_on && g_on->value >= 1.f && g_spell && pc->HasSpell(g_spell)) {
			DropSpell(pc);
			SKSE::log::info("leap: the leap's ability still on the player with no leap going (a load in the air?) - taken off");
		}
		if (!g_ready || !g_cfg.leapEnable || !g_on || g_on->value < 1.f || !midair || swimming || g_now < s.quietUntil)
			return;
		if (g_killActive || g_airBusy || g_airRun.state != 0 || pc->IsInKillMove() || pc->IsOnMount() || pc->IsInRagdollState() || pc->IsDead())
			return;
		if (Chute::Active())   // 11-26 under the parachute (chute.inc ends a leap as it opens): no new one while it holds the fall
			return;
		if (!WearsBracer(pc))
			return;
		if (g_now - s.checkedAt < 0.1)
			return;
		s.checkedAt = g_now;
		if (HasMark(pc) || pc->HasSpell(g_spell))
			return;   // the quest's own leap (the ability added on the platform)
		auto* cell = pc->GetParentCell();
		// where the fall comes down: its time to the water from the current climb / drop, the way it goes on the ground meanwhile
		// 11-21 c (quest four's QA): the take-off cell's water was the guess for the time down - a cell with no water of its own gives
		// the worldspace's default (Tamriel -14000), the spot ahead went out to the 3000 cap and missed the lake in the next cell. Now
		// the guess starts from the take-off cell's water if it is a sane one (else 2000 below), and the spot's own water corrects it
		const float  hereWater = WaterAt(p, cell);
		RE::NiPoint3 land = p;
		float        water = hereWater;
		const auto   landAt = [&](float a_w) {
			const float h = p.z - a_w;
			if (h <= 0.f)
				return p;
			const float vz = s.vel.z;
			const float t = (vz + std::sqrt(std::max(0.f, vz * vz + 2.f * kGravity * h))) / kGravity;
			RE::NiPoint3 ahead{ s.vel.x * t, s.vel.y * t, 0.f };
			const float  al = ahead.Length();
			if (al > 3000.f)
				ahead = ahead * (3000.f / al);
			return RE::NiPoint3{ p.x + ahead.x, p.y + ahead.y, p.z };
		};
		float guess = (hereWater > -1e7f && p.z - hereWater < 8000.f) ? hereWater : p.z - 2000.f;
		bool  found = false;
		for (int i = 0; i < 3; ++i) {
			const auto  at = landAt(guess);
			const float w2 = WaterAt(at, cell);
			if (w2 <= -1e7f)
				break;
			land = at;
			water = w2;
			found = true;
			if (std::abs(w2 - guess) < 20.f)
				break;
			guess = w2;
		}
		if (!found) {   // no water where it goes: the spot under the feet
			land = p;
			water = hereWater;
		}
		if (water <= -1e7f)
			return;
		const float drop = p.z - water;
		if (drop < g_cfg.leapMinDrop)
			return;
		// the way down clear (a ledge, a rock, a roof under the player is no leap), the bottom deep enough
		RE::NiPoint3 hit;
		const RE::NiPoint3 surf{ land.x, land.y, water + 10.f };
		if (RayHit(pc, p, surf, hit, nullptr)) {
			HB_DEBUG("leap: {:.0f} above water, but something {:.0f} below the feet on the way down", drop, p.z - hit.z);
			return;
		}
		float depth = -1.f;
		if (RayHit(pc, RE::NiPoint3{ land.x, land.y, water + 5.f }, RE::NiPoint3{ land.x, land.y, water - 2000.f }, hit, nullptr))
			depth = water - hit.z;
		if (depth >= 0.f && depth < 100.f) {
			HB_DEBUG("leap: {:.0f} above water, but only {:.0f} deep there", drop, depth);
			return;
		}
		// a leap of faith
		s.active = true;
		s.since = g_now;
		s.groundSince = -1.;
		s.fromZ = p.z;
		s.water = water;
		pc->AddSpell(g_spell);   // 11-21 b: an ability (on until removed)
		if (g_cfg.leapEagle && g_eagle)
			Play(g_eagle, pc->Get3D());
		bh::Event("HB_LeapStart", "", drop, pc);
		// 11-21 c: no JumpFall sent again (the vanilla fall clips play once, JumpFallState does not re-enter itself); quest four's OAR
		// submod is interruptible - the mark alone swaps the clip
		SKSE::log::info("leap: a leap of faith - {:.0f} above the water ({:.0f} deep{}), {:.0f} ahead, climbing {:.0f}/s", drop,
			depth, depth < 0.f ? ": no bottom found" : "", std::hypot(land.x - p.x, land.y - p.y), s.vel.z);
	}
}
