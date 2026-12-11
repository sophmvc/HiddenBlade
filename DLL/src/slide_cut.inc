// out and cuts the ankle with the hidden blade (the target moved to the right spot), and it falls from the momentum; damage: the blade's attack damage, it may kill.
// The slide is SkyParkour's (SkyParkourNG.dll CrouchSliding: sprint + sneak; its clip SprintSlide, 1.18 s, ~525 forward a second, its
// graph variable SkyParkourSliding). Nothing of it is touched: no clip of ours, no event, the player never moved. Pressing LT / RT during
// the slide arms the cut on someone on the slide's line (ahead <= fAhead, across <= fLateral); that one is moved once, sideways, to the
// blade's side (fSideGap) as the player comes near; the blade arm reaches down and out in our pose pass (Pose, like the throw's / the gun's
// arm), the blade goes past the ankle as the player slides by. At the cut: the blade's attack damage (as a hit in a fight, x fDamageMult)
// - it may kill (a murder, HB_PlayerKill with the tag "slide"); alive, it is knocked down along the slide (it falls on its face facing the
// player, on its back facing away) and gets up as the engine has it: getting up / lying there it is the ground kill's (bGetUpKill, the pin).
// The pin project's scripts\prev_211.py drew it (the 2.1.1 slide cut previews). SkyParkour's own [Experimental] bSlideTackle does its own
// knock-down: the log warns when both are on.
namespace SlideCut
{
	struct Cfg
	{
		bool  on = true;            // [SlideCut] bEnable
		float ahead = 260.f;        // fAhead: how far ahead on the slide's line a target may be
		float lateral = 70.f;       // fLateral: how far off the line (either side)
		float height = 40.f;        // fHeight: feet this much higher / lower at most
		float window = 0.9f;        // fWindow: s from the slide's start a press counts (its clip stands up from ~0.85 s)
		float sideGap = 44.f;       // fSideGap: its root put this far to the blade's side of the player's line (once)
		float contact = 14.f;       // fContact: the cut when its ankle is this far ahead of the player's root
		float lead = 0.2f;          // fArmLead: s the arm goes out before the cut
		float damageMult = 1.f;     // fDamageMult: x the blade's attack damage ([Damage] fBladeDamage + One-Handed x fSkillMult; the right blade as fRightBladeSword)
		float knock = 0.6f;         // fKnockForce: the knock-down's force (FloorKeep's is 0.5)
		float bladeLen = 26.f;      // fBladeReach: the blade's tip this far past the wrist along the forearm
		// (SkyParkour's SprintSlide clip has no root motion): at the cut it drops to fHookSpeedKeep x and on to 0 over fHookStopTime s (the
		// controller's level velocity capped every frame), and the movement keys are off for fHookInputOff s (0: not touched) so the
		// locomotion has nothing to carry on with. fHookStopTime 0: no brake
		float hookKeep = 0.35f;     // fHookSpeedKeep
		float hookStop = 0.35f;     // fHookStopTime
		float hookInput = 0.6f;     // fHookInputOff
		// (its playbackSpeed bound to nothing in skyparkour_behavior.hkx) is played at fHookClipSpeed for fHookHoldTime s from the cut, back to
		// 1 over 0.2 s - the slide's way is that clip's animdata motion (650 over 1.24 s), it slows with it; its get-up (the clip's end, then
		// SkyParkour_SlideStop) comes that much later. The blade stays on the ankle and draws back to beside the hip over fHookDragTime s, and
		// the hooked leg's calf / foot (its ragdoll's bodies; the thigh half as much) are driven toward the blade's tip all that while
		// (fHookDragSpeed at most): the body goes over around its foot toward the player. fHookDragTime 0: knocked along the slide, the arm
		// back at once (as 12-08); fHookHoldTime 0: the clip left alone
		float hookHold = 0.5f;        // fHookHoldTime
		float hookClipSpeed = 0.3f;   // fHookClipSpeed
		float hookDrag = 0.4f;        // fHookDragTime
		float hookDragSpeed = 650.f;  // fHookDragSpeed
		// [Sound] fBladeHitVolume 0.6, left at the ankle as the player slid on - unheard. Now iHitSound 0 that blade hit, 1 the assassination's
		// stab (its layers, [Sound] fStabVolume), 2 both; at fHitVolume, on the blade hand (it goes with the player)
		int   hitSound = 2;           // iHitSound
		float hitVol = 1.f;           // fHitVolume
	} g_c;

	// what Tick (main thread) leaves for Pose (the pose pass, under g_mx)
	struct Arm
	{
		bool         on = false;
		int          s = kR;
		float        w = 0.f;
		RE::NiPoint3 tip, dir;      // world: the blade's tip wanted here, pointing this way
	} g_arm;   // under g_mx

	struct State
	{
		bool           armed = false;
		bool           cut = false;
		bool           moved = false;
		RE::ActorHandle target;
		int            s = kR;
		int            foot = 0;            // 0 its left foot, 1 its right (the one nearer the player's line)
		bool           facing = false;      // it faced the player when armed
		double         armedAt = -1., cutAt = -1.;
		RE::NiPoint3   cutOff;              // the tip at the cut, in the player's frame (right, ahead, up): held there as the arm comes back
		RE::NiPoint3   cutDir;
	} g_st;   // main thread (Ask takes g_mx for it)

	std::atomic<bool>   g_slideNow{ false };
	std::atomic<double> g_slideAt{ -1e9 };
	std::atomic<int>    g_bladeOut{ -1 };   // the side whose blade is held out for the cut (-1 none)
	RE::NiPoint3        g_lastPos{};
	double              g_lastT = -1.;
	float               g_speed = 525.f;    // the player's speed over the ground (smoothed)
	RE::NiPoint3        g_move{ 0.f, 1.f, 0.f };   // the way the player goes (level, unit)
	bool                g_tackleWarned = false;

	void LoadConfig(const char* p)
	{
		g_c.on = ReadI("SlideCut", "bEnable", 1, p) != 0;
		g_c.ahead = std::clamp(ReadF("SlideCut", "fAhead", 260.f, p), 50.f, 600.f);
		g_c.lateral = std::clamp(ReadF("SlideCut", "fLateral", 70.f, p), 10.f, 200.f);
		g_c.height = std::clamp(ReadF("SlideCut", "fHeight", 40.f, p), 5.f, 150.f);
		g_c.window = std::clamp(ReadF("SlideCut", "fWindow", 0.9f, p), 0.1f, 3.f);
		g_c.sideGap = std::clamp(ReadF("SlideCut", "fSideGap", 44.f, p), 15.f, 120.f);
		g_c.contact = std::clamp(ReadF("SlideCut", "fContact", 14.f, p), -40.f, 80.f);
		g_c.lead = std::clamp(ReadF("SlideCut", "fArmLead", 0.2f, p), 0.05f, 0.6f);
		g_c.damageMult = std::clamp(ReadF("SlideCut", "fDamageMult", 1.f, p), 0.f, 20.f);
		g_c.knock = std::clamp(ReadF("SlideCut", "fKnockForce", 0.6f, p), 0.f, 5.f);
		g_c.bladeLen = std::clamp(ReadF("SlideCut", "fBladeReach", 26.f, p), 5.f, 60.f);
		g_c.hookKeep = std::clamp(ReadF("SlideCut", "fHookSpeedKeep", 0.35f, p), 0.f, 1.f);   // 12-08 b
		g_c.hookStop = std::clamp(ReadF("SlideCut", "fHookStopTime", 0.35f, p), 0.f, 2.f);
		g_c.hookInput = std::clamp(ReadF("SlideCut", "fHookInputOff", 0.6f, p), 0.f, 2.f);
		SKSE::log::info("slide cut: the hook's brake - x{:.2f} at once, 0 in {:.2f} s, movement keys off {:.2f} s", g_c.hookKeep, g_c.hookStop, g_c.hookInput);
		g_c.hookHold = std::clamp(ReadF("SlideCut", "fHookHoldTime", 0.5f, p), 0.f, 2.f);   // 12-09
		g_c.hookClipSpeed = std::clamp(ReadF("SlideCut", "fHookClipSpeed", 0.3f, p), 0.05f, 1.f);
		g_c.hookDrag = std::clamp(ReadF("SlideCut", "fHookDragTime", 0.4f, p), 0.f, 1.5f);
		g_c.hookDragSpeed = std::clamp(ReadF("SlideCut", "fHookDragSpeed", 650.f, p), 50.f, 2000.f);
		g_c.hitSound = std::clamp(ReadI("SlideCut", "iHitSound", 2, p), 0, 2);   // 12-09
		g_c.hitVol = std::clamp(ReadF("SlideCut", "fHitVolume", 1.f, p), 0.f, 1.f);
		SKSE::log::info("slide cut: the hook seen - the slide's clip x{:.2f} for {:.2f} s, the foot drawn to the blade {:.2f} s (at most {:.0f}/s)", g_c.hookClipSpeed,
			g_c.hookHold, g_c.hookDrag, g_c.hookDragSpeed);
		SKSE::log::info("slide cut (2.1.1): on {} ahead {:.0f} across {:.0f} window {:.2f} s side gap {:.0f} damage x{:.2f} knock {:.2f}", g_c.on, g_c.ahead,
			g_c.lateral, g_c.window, g_c.sideGap, g_c.damageMult, g_c.knock);
		// SkyParkour's own slide tackle (a knock-down of its own): both at once fight over the one slid into
		char buf[16]{};
		GetPrivateProfileStringA("Experimental", "bSlideTackle", "", buf, sizeof(buf), "Data\\SKSE\\Plugins\\SkyParkourNG.ini");
		const std::string_view v = buf;
		if (g_c.on && (v == "true" || v == "1" || v == "True" || v == "TRUE")) {
			g_tackleWarned = true;
			SKSE::log::warn("slide cut: SkyParkourNG.ini [Experimental] bSlideTackle is on - its tackle knocks down the one slid into as well; turn one of the two off");
		}
	}

	bool Sliding(RE::PlayerCharacter* pc)
	{
		bool b = false;
		int  i = 0;
		if (pc->GetGraphVariableBool("SkyParkourSliding", b) && b)
			return true;
		return pc->GetGraphVariableInt("SkyParkourSliding", i) && i != 0;
	}

	// the blade's attack damage, as a hit in a fight lands (g_hitSink): fBladeDamage + One-Handed x fSkillMult; the right blade as a one-handed
	// sword of fRightBladeSword (the game's formula + perks). No sneak multiplier: the slide is no sneak attack
	float BladeAttackDamage(RE::PlayerCharacter* pc, RE::Actor* t, int s)
	{
		const float skill = pc->AsActorValueOwner()->GetActorValue(RE::ActorValue::kOneHanded);
		float dmg = g_cfg.bladeDamage + skill * g_cfg.skillMult;
		if (s == kR && g_cfg.rightSword > 0.f) {
			dmg = g_cfg.rightSword * (1.f + skill * 0.005f);
			if (auto* sword = RE::TESForm::LookupByID<RE::TESObjectWEAP>(0x012EB7))   // IronSword
				RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModAttackDamage, pc, sword, t, &dmg);
		}
		return dmg * g_c.damageMult;
	}

	RE::NiAVObject* FootNode(RE::Actor* a, int f)
	{
		auto* r3 = a->Get3D(false);
		return r3 ? r3->GetObjectByName(f == 0 ? "NPC L Foot [Lft ]" : "NPC R Foot [Rft ]") : nullptr;
	}

	// someone on the slide's line: a person (ActorTypeNPC), standing, alive, not on the player's side - the assassination's own filters
	RE::Actor* Pick(RE::PlayerCharacter* pc, std::string& why)
	{
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return nullptr;
		const auto pp = pc->GetPosition();
		const RE::NiPoint3 f = g_move, r{ f.y, -f.x, 0.f };
		RE::Actor* best = nullptr;
		float      bestA = 1e9f;
		for (auto& h : pl->highActorHandles) {
			auto ptr = h.get();
			auto* a = ptr.get();
			if (!a || a == pc || a->IsDead() || !a->Is3DLoaded())
				continue;
			const auto d = a->GetPosition() - pp;
			const float along = d.x * f.x + d.y * f.y, across = d.x * r.x + d.y * r.y;
			if (along < 20.f || along > g_c.ahead || std::abs(across) > g_c.lateral || std::abs(d.z) > g_c.height)
				continue;
			const char* no = nullptr;
			if (CreatureKind(a) || (g_kwNPC && !a->HasKeyword(g_kwNPC)))
				no = "not a person";
			else if (a->IsInKillMove() || a->IsOnMount())
				no = "in a killmove / mounted";
			else if (BhIsRecruit(a) || IsFriend(a) || IsArrested(a) || SkipGhost(a))
				no = "a recruit / on the player's side / arrested / a ghost";
			else if (a->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
				no = "in furniture";
			else if (a->AsActorState()->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal || a->IsInRagdollState())
				no = "down already";
			if (no) {
				why = fmt::format("{:08X} '{}' {:.0f} ahead: {}", a->GetFormID(), a->GetName(), along, no);
				continue;
			}
			if (along < bestA) {
				bestA = along;
				best = a;
			}
		}
		return best;
	}

	// LT / RT pressed (TryAssassinate, any thread): sliding - the press is the slide cut's, with a target or not (nothing else while sliding:
	// the crouch of the slide would have the sneak kills take it)
	bool Ask(RE::PlayerCharacter* pc, int s)
	{
		if (!g_c.on || !g_slideNow.load() || g_now - g_slideAt.load() > g_c.window)
			return false;
		{
			std::scoped_lock lk(g_mx);
			if (g_nodes.out[s].empty())
				return false;   // no blade on that arm: as before (the other may have one)
			if (g_st.armed)
				return true;    // one at a time
		}
		if (!HandEmpty(pc, s))
			return false;
		std::string why;
		auto* t = Pick(pc, why);
		if (!t) {
			SKSE::log::info("slide cut: pressed ({} blade) {:.2f} s into the slide - nobody on its line{}{}", kTag[s], g_now - g_slideAt.load(),
				why.empty() ? "" : "; nearest refused: ", why);
			return true;
		}
		const auto tp = t->GetPosition(), pp = pc->GetPosition();
		RE::NiPoint3 tf{ std::sin(t->GetAngleZ()), std::cos(t->GetAngleZ()), 0.f };
		const bool facing = tf.x * (pp.x - tp.x) + tf.y * (pp.y - tp.y) > 0.f;
		{
			std::scoped_lock lk(g_mx);
			g_st = {};
			g_st.armed = true;
			g_st.target = t->GetHandle();
			g_st.s = s;
			g_st.facing = facing;
			g_st.armedAt = g_now;
		}
		g_bladeOut = s;
		SKSE::log::info("slide cut: armed on {:08X} '{}' ({} blade, {:.0f} ahead, {}) {:.2f} s into the slide, speed {:.0f}", t->GetFormID(), t->GetName(), kTag[s],
			(tp - pp).Length(), facing ? "facing the player" : "back to the player", g_now - g_slideAt.load(), g_speed);
		return true;
	}

	bool BladeOut(int s) { return g_bladeOut.load() == s; }
	bool Active() { return g_bladeOut.load() >= 0; }

	// 12-08 b the hook's brake (main thread)
	struct Brake
	{
		bool   on = false;
		bool   inputOff = false;   // we turned the movement controls off (and turn them on again)
		bool   said = false;
		double t0 = 0.;
		float  v0 = 0.;
		int    capped = 0;         // frames the controller's velocity was capped
	} g_brake;
	// 12-09 the same cap after the graph's update (BrakePost, PlayerUpdateAnimation: its root motion is in by then; the 12-09 log: capped
	// before it on 3-12 frames of ~28, the speed hardly down)
	std::atomic<bool>   g_brakeOn{ false };
	std::atomic<double> g_brakeT0{ 0. };
	std::atomic<float>  g_brakeV0{ 0.f };
	std::atomic<int>    g_brakePostCapped{ 0 };

	bool CapLevelSpeed(RE::PlayerCharacter* pc, float a_allowed)
	{
		auto* cc = pc->GetCharController();
		if (!cc)
			return false;
		const float allowed = a_allowed * RE::bhkWorld::GetWorldScale();
		RE::hkVector4 hv;
		cc->GetLinearVelocityImpl(hv);
		float vf[4];
		_mm_storeu_ps(vf, hv.quad);
		const float h = std::sqrt(vf[0] * vf[0] + vf[1] * vf[1]);
		if (h <= allowed || h <= 1e-4f)
			return false;
		const float k = allowed / h;
		cc->SetLinearVelocityImpl(RE::hkVector4(vf[0] * k, vf[1] * k, vf[2], 0.f));
		return true;
	}

	void BrakePost(RE::PlayerCharacter* pc)
	{
		if (!pc || !g_brakeOn.load() || g_c.hookStop <= 0.f || pc->IsInMidair())
			return;
		const double t = g_now - g_brakeT0.load();
		if (t < 0. || t >= g_c.hookStop)
			return;
		const float u = static_cast<float>(t / g_c.hookStop);
		if (CapLevelSpeed(pc, g_brakeV0.load() * g_c.hookKeep * (1.f - u)))
			++g_brakePostCapped;
	}

	void BrakeEnd(const char* a_why)
	{
		if (!g_brake.on)
			return;
		if (g_brake.inputOff)
			if (auto* cm = RE::ControlMap::GetSingleton())
				cm->ToggleControls(RE::ControlMap::UEFlag::kMovement, true, false);
		g_brakeOn = false;
		SKSE::log::info("slide cut: the brake over ({}) - speed {:.0f} after {:.2f} s (was {:.0f}), capped {} frame(s) before the graph, {} after it{}", a_why, g_speed,
			g_now - g_brake.t0, g_brake.v0, g_brake.capped, g_brakePostCapped.exchange(0), g_brake.inputOff ? ", movement keys on again" : "");
		g_brake = {};
	}

	void BrakeStart()
	{
		if (g_c.hookStop <= 0.f && g_c.hookInput <= 0.f)
			return;
		BrakeEnd("a new hook");
		g_brake.on = true;
		g_brake.t0 = g_now;
		g_brake.v0 = g_speed;
		g_brakeT0 = g_now;
		g_brakeV0 = g_speed;
		g_brakePostCapped = 0;
		g_brakeOn = true;
		if (g_c.hookInput > 0.f)
			if (auto* cm = RE::ControlMap::GetSingleton(); cm && cm->IsMovementControlsEnabled()) {
				cm->ToggleControls(RE::ControlMap::UEFlag::kMovement, false, false);
				g_brake.inputOff = true;
			}
		SKSE::log::info("slide cut: the hook brakes the slide - speed {:.0f}, x{:.2f} at once and 0 in {:.2f} s{}", g_speed, g_c.hookKeep, g_c.hookStop,
			g_brake.inputOff ? fmt::format(", movement keys off {:.2f} s", g_c.hookInput) : std::string(", movement keys left (already off / fHookInputOff 0)"));
	}

	void BrakeTick(RE::PlayerCharacter* pc)
	{
		if (!g_brake.on)
			return;
		const double t = g_now - g_brake.t0;
		if (g_brake.inputOff && t >= g_c.hookInput) {
			if (auto* cm = RE::ControlMap::GetSingleton())
				cm->ToggleControls(RE::ControlMap::UEFlag::kMovement, true, false);
			g_brake.inputOff = false;
		}
		if (t < g_c.hookStop && !pc->IsInMidair()) {
			const float u = static_cast<float>(t / g_c.hookStop);
			if (CapLevelSpeed(pc, g_brake.v0 * g_c.hookKeep * (1.f - u)))
				++g_brake.capped;
		}
		if (!g_brake.said && t >= g_c.hookStop) {
			g_brake.said = true;
			HB_DEBUG("slide cut: {:.2f} s after the hook - speed {:.0f} (was {:.0f})", t, g_speed, g_brake.v0);
		}
		if (t >= std::max(g_c.hookStop, g_c.hookInput) + 0.3f)
			BrakeEnd("done");
	}

	// 12-09 the hold: SkyParkour's SprintSlide slowed from the cut (main thread). Written on the clip generator active in each of the
	// player's graphs (its clone where it has one) every frame of the hold, 1 again at the end on the ones still active; one left slow
	// (its node went inactive first) is put back to 1 as the next slide starts (HoldHeal)
	struct Hold
	{
		bool   on = false;
		double t0 = 0.;
		int    frames = 0, clips = 0;
		float  clip0 = -1.f, clipLast = -1.f;   // SprintSlide's time at the hook / last seen
	} g_hold;

	template <class F>
	void ForSlideClips(RE::PlayerCharacter* pc, F&& a_f)
	{
		RE::BSAnimationGraphManagerPtr manager;
		if (!pc || !pc->GetAnimationGraphManager(manager) || !manager)
			return;
		static const std::uintptr_t vtClip = REL::Relocation<std::uintptr_t>(RE::VTABLE_hkbClipGenerator[0]).address();
		for (auto& graph : manager->graphs) {
			auto* behavior = graph ? graph->behaviorGraph : nullptr;
			if (!behavior || !behavior->activeNodes)
				continue;
			for (auto& node : *behavior->activeNodes) {
				auto* n = node.nodeClone ? node.nodeClone : node.nodeTemplate;
				if (!n || *reinterpret_cast<const std::uintptr_t*>(n) != vtClip)
					continue;
				auto*       c = static_cast<RE::hkbClipGenerator*>(static_cast<RE::hkbGenerator*>(n));
				const char* an = c->animationName.c_str();
				if (an && (std::strstr(an, "SprintSlide") || std::strstr(an, "sprintslide")))
					a_f(c);
			}
		}
	}

	void HoldForget()   // a game loaded: the graphs are new
	{
		g_hold = {};
	}

	void HoldEnd(RE::PlayerCharacter* pc, const char* a_why)
	{
		if (!g_hold.on)
			return;
		int back = 0;
		ForSlideClips(pc, [&](RE::hkbClipGenerator* c) {
			c->playbackSpeed = 1.f;
			++back;
		});
		SKSE::log::info("slide cut: the hold over ({}) - SprintSlide {:.2f} -> {:.2f} s in {:.2f} s ({} frame(s) slowed, {} clip(s); {} put back to 1)", a_why,
			g_hold.clip0, g_hold.clipLast, g_now - g_hold.t0, g_hold.frames, g_hold.clips, back);
		g_hold = {};
	}

	void HoldStart(RE::PlayerCharacter* pc)
	{
		if (g_c.hookHold <= 0.f || g_c.hookClipSpeed >= 1.f)
			return;
		HoldEnd(pc, "a new hook");
		g_hold.on = true;
		g_hold.t0 = g_now;
	}

	void HoldHeal(RE::PlayerCharacter* pc)   // a slide starting, no hold of ours: its clip at 1
	{
		if (g_hold.on)
			return;
		ForSlideClips(pc, [&](RE::hkbClipGenerator* c) {
			if (c->playbackSpeed != 1.f) {
				SKSE::log::info("slide cut: SprintSlide found at x{:.2f} as a slide starts (a hold's clip went inactive first) - back to 1", c->playbackSpeed);
				c->playbackSpeed = 1.f;
			}
		});
	}

	void HoldTick(RE::PlayerCharacter* pc)
	{
		if (!g_hold.on)
			return;
		const double t = g_now - g_hold.t0;
		constexpr double kRamp = 0.2;
		float k = 1.f;
		if (t < g_c.hookHold)
			k = g_c.hookClipSpeed;
		else if (t < g_c.hookHold + kRamp)
			k = g_c.hookClipSpeed + (1.f - g_c.hookClipSpeed) * static_cast<float>((t - g_c.hookHold) / kRamp);
		if (k >= 1.f || t > 4.0) {
			HoldEnd(pc, "done");
			return;
		}
		int n = 0;
		ForSlideClips(pc, [&](RE::hkbClipGenerator* c) {
			c->playbackSpeed = k;
			if (g_hold.clip0 < 0.f)
				g_hold.clip0 = c->localTime;
			g_hold.clipLast = c->localTime;
			++n;
		});
		if (n == 0) {
			HoldEnd(pc, g_hold.frames ? "SprintSlide no longer playing" : "no SprintSlide playing");
			return;
		}
		g_hold.clips = std::max(g_hold.clips, n);
		++g_hold.frames;
	}

	// 12-09 the drag: the hooked leg's ragdoll bodies driven toward the blade's tip (main thread, in Tick)
	struct Drag
	{
		int          frames = 0, noRag = 0, noBody = 0;
		bool         said = false;
		RE::NiPoint3 foot0;
		float        toTip0 = 0.f;
	} g_drag;

	RE::bhkRigidBody* RagBody(RE::NiAVObject* a_n)
	{
		if (!a_n || !a_n->collisionObject)
			return nullptr;
		auto* co = a_n->collisionObject->AsBhkNiCollisionObject();
		auto* wo = co ? co->body.get() : nullptr;
		return wo ? wo->AsBhkRigidBody() : nullptr;
	}

	void DragStep(RE::Actor* t, int a_foot, const RE::NiPoint3& a_tip)
	{
		auto* r3 = t->Get3D(false);
		if (!r3)
			return;
		if (!t->IsInRagdollState()) {
			++g_drag.noRag;
			return;
		}
		static constexpr const char* kNames[2][3] = { { "NPC L Foot [Lft ]", "NPC L Calf [LClf]", "NPC L Thigh [LThg]" },
			{ "NPC R Foot [Rft ]", "NPC R Calf [RClf]", "NPC R Thigh [RThg]" } };
		auto* foot = r3->GetObjectByName(kNames[a_foot][0]);
		if (!foot)
			return;
		const auto fp = foot->world.translate;
		if (!g_drag.said) {
			g_drag.said = true;
			g_drag.foot0 = fp;
			g_drag.toTip0 = (a_tip - fp).Length();
		}
		RE::NiPoint3 v = (a_tip - fp) / 0.1f;   // there in 0.1 s
		const float  len = v.Length();
		if (len > g_c.hookDragSpeed)
			v = v * (g_c.hookDragSpeed / len);
		v.z = std::clamp(v.z, -200.f, 250.f);
		auto* cell = t->GetParentCell();
		auto* world = cell ? cell->GetbhkWorld() : nullptr;
		if (!world)
			return;
		const float ws = RE::bhkWorld::GetWorldScale();
		int         set = 0;
		{
			RE::BSWriteLockGuard lk(world->worldLock);
			for (int i = 0; i < 3; ++i) {
				auto* body = RagBody(r3->GetObjectByName(kNames[a_foot][i]));
				if (!body)
					continue;
				const float w = i == 2 ? 0.5f : 1.f;
				body->SetLinearVelocity(RE::hkVector4(v.x * w * ws, v.y * w * ws, v.z * w * ws, 0.f));
				++set;
			}
		}
		if (set)
			++g_drag.frames;
		else
			++g_drag.noBody;
	}

	void DragEnd(RE::Actor* t, int a_foot, const RE::NiPoint3& a_tip)
	{
		if (!g_drag.said && !g_drag.noRag && !g_drag.noBody)
			return;
		float moved = 0.f, left = 0.f;
		if (auto* r3 = t ? t->Get3D(false) : nullptr)
			if (auto* foot = r3->GetObjectByName(a_foot == 0 ? "NPC L Foot [Lft ]" : "NPC R Foot [Rft ]")) {
				moved = (foot->world.translate - g_drag.foot0).Length();
				left = (a_tip - foot->world.translate).Length();
			}
		SKSE::log::info("slide cut: the drag over - the foot moved {:.0f} ({:.0f} from the blade at first, {:.0f} now), {} frame(s) driven, {} not a ragdoll yet, {} with no body",
			moved, g_drag.toTip0, left, g_drag.frames, g_drag.noRag, g_drag.noBody);
		g_drag = {};
	}

	void Stop(const char* a_why)
	{
		{
			std::scoped_lock lk(g_mx);
			if (!g_st.armed && !g_arm.on)
				return;
			g_st = {};
			g_arm = {};
		}
		g_bladeOut = -1;
		g_drag = {};   // 12-09
		SKSE::log::info("slide cut: over ({})", a_why);
	}

	// the cut: the blade's damage, then dead (a murder) or knocked down along the slide
	void Cut(RE::PlayerCharacter* pc, RE::Actor* t, int s, const RE::NiPoint3& ankle)
	{
		RE::TESFaction* crime = nullptr;
		std::uint32_t   before = 0;
		bool            smoked = false;   // 12-08 bSmokeHidesKill
		if (g_cfg.witnessBounty && !IsEnemy(t, pc) && (crime = t->GetCrimeFaction()) != nullptr) {
			before = pc->GetCrimeGoldValue(crime);
			smoked = g_cfg.smokeHidesKill && InSmoke(t, pc);
		}
		const float hp = t->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth);
		const float dmg = BladeAttackDamage(pc, t, s);
		const bool  fighting = t->IsInCombat();   // 12-08 before the cut: it knew of the player
		t->DoDamage(dmg, pc, true);
		const bool dead = t->IsDead() || (!t->IsEssential() && t->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) <= 0.f);
		RE::NiPointer<RE::NiAVObject> hand;   // 12-09 the cut's sound on the blade hand
		{
			std::scoped_lock lk(g_mx);
			hand = g_nodes.hand[0][s];
		}
		int sHit = -1, sStab = -1;   // 0 = played
		if (g_c.hitSound != 1 && g_sndBladeHit)
			sHit = Play(g_sndBladeHit, hand.get(), &ankle, g_c.hitVol);
		if (g_c.hitSound != 0 || !g_sndBladeHit)
			sStab = Play(g_sndStab, hand.get(), &ankle, g_c.hitVol);
		SKSE::log::info("slide cut: the cut's sound (iHitSound {}, x{:.2f}) on the {} hand - blade hit {}, stab {} (0 = played, -1 = not asked)", g_c.hitSound, g_c.hitVol,
			kTag[s], sHit, sStab);
		// down along the slide: the push from behind its feet, low (it goes over the way the player slides). 12-09 dragged (fHookDragTime):
		// a light push from above its chest - into the ragdoll where it stands, the drag takes its foot from there
		RE::NiPoint3 from = ankle - g_move * 30.f - RE::NiPoint3{ 0.f, 0.f, 8.f };
		float        force = g_c.knock;
		if (g_c.hookDrag > 0.f) {
			from = t->GetPosition();
			if (auto* r3 = t->Get3D(false))
				if (auto* spine = r3->GetObjectByName("NPC Spine2 [Spn2]"))
					from = spine->world.translate;
			from.z += 60.f;
			force = std::min(g_c.knock, 0.35f);
		}
		bool rag = false;
		if (force > 0.f)
			if (auto* proc = t->GetActorRuntimeData().currentProcess) {
				proc->KnockExplosion(t, from, force);
				rag = true;
			}
		if (dead) {
			SureKill(t, pc);   // the damage took it to 0: dead for sure (the kill counted to the player)
			FloorDied(pc, t);  // a ragdoll for sure
			SKSE::ModCallbackEvent ev{ "HB_PlayerKill", "assassinate", 1.f, t };
			SKSE::ModCallbackEvent tev{ "HB_PlayerKillTag", "slide", 1.f, t };
			if (auto* src = SKSE::GetModCallbackEventSource()) {
				src->SendEvent(&ev);
				src->SendEvent(&tev);
			}
		}
		if (!dead) {
			CutDownAdd(t, fighting);   // 12-08 finds nobody until it is up
			DownWatchAdd(t, "cut down by the slide");   // 12-08 b watched until it is up (with bDownUnseen off too)
		}
		BrakeStart();   // 12-08 b the hook slows the slide
		HoldStart(pc);  // 12-09 and the player stays low
		if (crime) {
			// 12-08 left alive and seen by nobody else: what the game put on the player for it goes back (the one cut finds nobody either)
			if (!dead && !smoked && g_cfg.cutDownUnseen && !FindWitness(pc, t)) {
				SKSE::log::info("crime: slide cut - nobody but the one cut saw it (refunded +{})", SmokeRefund(pc, crime, before));
				g_smokeRefunds.push_back({ crime, before, g_now + kSmokeRefundAgain });
			} else
				ReportCrime(pc, t, crime, before, dead, smoked);
		}
		SKSE::log::info("slide cut: {:08X} '{}' cut at the ankle - {:.0f} damage of {:.0f} health, {}{}", t->GetFormID(), t->GetName(), dmg, hp,
			dead ? "dead (HB_PlayerKill slide)" : "down",
			!rag ? std::string(", not knocked (fKnockForce 0)") :
			g_c.hookDrag > 0.f ? fmt::format(", into its ragdoll ({:.2f}) - its foot drawn to the blade {:.2f} s", force, g_c.hookDrag) :
			                     fmt::format(", knocked along the slide ({:.2f})", force));
	}

	void Tick(RE::PlayerCharacter* pc, float a_dt)
	{
		(void)a_dt;
		if (!pc)
			return;
		// the slide, the player's way and speed
		const auto pp = pc->GetPosition();
		if (g_lastT > 0. && g_now > g_lastT) {
			const RE::NiPoint3 d{ pp.x - g_lastPos.x, pp.y - g_lastPos.y, 0.f };
			const float v = d.Length() / static_cast<float>(g_now - g_lastT);
			if (v < 3000.f)
				g_speed += (v - g_speed) * 0.35f;
			if (d.Length() > 0.5f && g_speed > 150.f)
				g_move = d / d.Length();
		}
		g_lastPos = pp;
		g_lastT = g_now;
		BrakeTick(pc);   // 12-08 b
		HoldTick(pc);    // 12-09
		const bool sliding = g_c.on && Sliding(pc);
		if (sliding && g_slideNow.load() && g_now - g_slideAt < 0.3)
			HoldHeal(pc);   // 12-09 e (QA) its clip may come a frame or two after the flag
		if (sliding && !g_slideNow.load()) {
			HoldHeal(pc);   // 12-09
			g_slideAt = g_now;
			g_move = { std::sin(pc->GetAngleZ()), std::cos(pc->GetAngleZ()), 0.f };
			HB_DEBUG("slide cut: the slide began (speed {:.0f})", g_speed);
		}
		g_slideNow = sliding;
		State st;
		{
			std::scoped_lock lk(g_mx);
			st = g_st;
		}
		if (!st.armed)
			return;
		auto tp = st.target.get();
		auto* t = tp.get();
		const double since = g_now - st.armedAt;
		if (!t || !t->Is3DLoaded() || (!st.cut && (t->IsDead() || since > 1.6))) {
			Stop(!t ? "the target is gone" : t->IsDead() ? "the target died" : "no cut in 1.6 s");
			return;
		}
		const RE::NiPoint3 f = g_move, r{ f.y, -f.x, 0.f }, up{ 0.f, 0.f, 1.f };
		const float sideSign = st.s == kR ? 1.f : -1.f;
		if (st.cut) {
			// after the cut: the arm held where it cut (in the player's frame), eased back in 0.3 s. 12-09 dragged: first drawn back from
			// the cut to beside the hip over fHookDragTime s (the hooked foot driven to the tip all that while), then eased back
			const double since = g_now - st.cutAt;
			const float  dur = g_c.hookDrag;
			const RE::NiPoint3 pullOff{ sideSign * 30.f, -6.f, 14.f };
			const RE::NiPoint3 pullDir{ 0.75f * sideSign, 0.35f, -0.45f };
			RE::NiPoint3 off = st.cutOff, dir = st.cutDir;
			float        w = 1.f;
			if (since < dur) {
				const float u = Smooth01(static_cast<float>(since / dur));
				off = st.cutOff + (pullOff - st.cutOff) * u;
				dir = st.cutDir + (pullDir - st.cutDir) * u;
			} else {
				if (dur > 0.f) {
					off = pullOff;
					dir = pullDir;
				}
				const float u = static_cast<float>((since - dur) / 0.35);
				if (u >= 1.f) {
					std::scoped_lock lk(g_mx);
					g_arm = {};
					g_st = {};
					g_bladeOut = -1;
					return;
				}
				w = 1.f - Smooth01(std::clamp((u - 0.25f) / 0.75f, 0.f, 1.f));
			}
			const RE::NiPoint3 tipW = pp + r * off.x + f * off.y + up * off.z;
			if (dur > 0.f) {
				if (since < dur)
					DragStep(t, st.foot, tipW);
				else
					DragEnd(t, st.foot, tipW);
			}
			std::scoped_lock lk(g_mx);
			g_arm.on = true;
			g_arm.s = st.s;
			g_arm.w = w;
			g_arm.tip = tipW;
			g_arm.dir = r * dir.x + f * dir.y + up * dir.z;
			return;
		}
		// the foot nearer the player's line, its ankle ahead by how much
		auto* fl = FootNode(t, 0);
		auto* fr = FootNode(t, 1);
		if (!fl || !fr) {
			Stop("no feet");
			return;
		}
		auto acrossOf = [&](const RE::NiPoint3& p) { return (p.x - pp.x) * r.x + (p.y - pp.y) * r.y; };
		auto aheadOf = [&](const RE::NiPoint3& p) { return (p.x - pp.x) * f.x + (p.y - pp.y) * f.y; };
		const int foot = std::abs(acrossOf(fl->world.translate) - sideSign * g_c.sideGap) < std::abs(acrossOf(fr->world.translate) - sideSign * g_c.sideGap) ? 0 : 1;
		const auto ankle = (foot == 0 ? fl : fr)->world.translate;
		const float ahead = aheadOf(ankle) - g_c.contact;
		const float v = std::max(g_speed, 150.f);
		const float ttc = ahead / v;   // s to the cut
		// moved once, sideways, onto the blade's side - a moment before the arm goes out (never the player)
		if (!st.moved && ttc <= g_c.lead + 0.12f) {
			const auto P = t->GetPosition();
			const float want = sideSign * g_c.sideGap, now = acrossOf(P);
			auto to = P + r * (want - now);
			t->SetPosition(to, true);
			std::scoped_lock lk(g_mx);
			g_st.moved = true;
			SKSE::log::info("slide cut: {:08X} moved {:+.0f} across (now {:.0f} to the {} of the line), {:.0f} ahead, the cut in {:.2f} s", t->GetFormID(), want - now,
				std::abs(want), st.s == kR ? "right" : "left", aheadOf(P), ttc);
		}
		if (ahead <= 0.f) {   // the blade at the ankle: cut
			const RE::NiPoint3 tipW = ankle + up * 4.f;
			const RE::NiPoint3 d = r * (0.45f * sideSign) + f * 0.8f - up * 0.4f;
			const auto rel = tipW - pp;
			{
				std::scoped_lock lk(g_mx);
				g_st.cut = true;
				g_st.cutAt = g_now;
				g_st.cutOff = { rel.x * r.x + rel.y * r.y, rel.x * f.x + rel.y * f.y, rel.z };
				g_st.cutOff.y -= 10.f;   // carried a little back as it goes through
				g_st.cutDir = { 0.45f * sideSign, 0.8f, -0.4f };
				g_st.foot = foot;
			}
			Cut(pc, t, st.s, ankle);
			return;
		}
		if (!g_slideNow.load() && g_now - g_slideAt.load() > 1.4) {
			Stop("the slide ended before the cut");
			return;
		}
		// the arm: out low to the blade's side as the cut comes, the tip just ahead of the ankle, sweeping back to it
		const float w = Smooth01(std::clamp((g_c.lead - ttc) / 0.12f, 0.f, 1.f));
		const float sweep = std::clamp(ttc / 0.06f, 0.f, 1.f);   // 1 -> 0 over the last 0.06 s
		std::scoped_lock lk(g_mx);
		g_arm.on = w > 0.001f;
		g_arm.s = st.s;
		g_arm.w = w;
		g_arm.tip = ankle + up * 4.f + f * (12.f * sweep) + r * (4.f * sideSign);
		g_arm.dir = r * (0.45f * sideSign) + f * 0.8f - up * 0.4f;
	}

	// the pose pass (under g_mx): the blade arm reaches for g_arm.tip, the blade along g_arm.dir. Two-bone (upper arm, forearm), the hidden blade
	// lies along the forearm past the wrist: the wrist aimed at the tip less the blade, twice (the tip checked after the first)
	void Pose()
	{
		if (!g_arm.on || g_arm.w < 0.001f)
			return;
		const int s = g_arm.s;
		auto* up = g_nodes.upper[s].get();
		auto* fo = g_nodes.fore[s].get();
		auto* hd = g_nodes.hand[0][s].get();
		if (!up || !fo || !hd)
			return;
		RE::NiPoint3 dir = g_arm.dir;
		if (dir.Length() < 1e-3f)
			return;
		dir = dir / dir.Length();
		const auto H0 = hd->world.translate;
		auto fdir0 = H0 - fo->world.translate;
		if (fdir0.Length() < 1.f)
			return;
		fdir0 = fdir0 / fdir0.Length();
		const auto tip0 = H0 + fdir0 * g_c.bladeLen;
		const auto tipW = tip0 + (g_arm.tip - tip0) * g_arm.w;   // where the tip goes this frame (the graph's own tip, blended)
		auto       dW = fdir0 + (dir - fdir0) * g_arm.w;
		if (dW.Length() < 1e-3f)
			dW = dir;
		dW = dW / dW.Length();
		RE::NiPoint3 H = tipW - dW * g_c.bladeLen;
		for (int it = 0; it < 2; ++it) {
			const auto S = up->world.translate, E = fo->world.translate, W = hd->world.translate;
			const auto tU = E - S, tF = W - E;
			const float a = tU.Length(), b = tF.Length();
			if (a < 1.f || b < 1.f)
				return;
			const float D = std::clamp((H - S).Length(), std::abs(a - b) + 0.5f, a + b - 0.2f);
			const float bendNow = std::acos(std::clamp(tU.Dot(tF) / (a * b), -1.f, 1.f));
			const float bendWant = 3.14159265f - std::acos(std::clamp((a * a + b * b - D * D) / (2.f * a * b), -1.f, 1.f));
			auto n = tU.Cross(tF);
			n = n.Length() < 1e-3f * a * b ? RE::NiPoint3{ 0.f, 0.f, 1.f } : n / n.Length();
			RotateWorld(fo, n, bendWant - bendNow);
			AimBone(up, hd->world.translate, H);
			// the tip as it is now: off by this much - the wrist moved by it for the second pass
			auto fd = hd->world.translate - fo->world.translate;
			if (fd.Length() < 1.f)
				return;
			fd = fd / fd.Length();
			const auto tipNow = hd->world.translate + fd * g_c.bladeLen;
			H = H + (tipW - tipNow);
		}
	}
}
