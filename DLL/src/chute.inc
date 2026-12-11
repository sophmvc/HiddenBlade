// Learned (not copied) from Skyrim's Paraglider (Nexus 53256, read only): the fall's vertical speed eased to a set one every frame, the
// horizontal left to the physics; the fall counted from where it is folded; a landing only when the controller is really on the ground.
// Here: no behaviour edit - the player stays in the game's own fall state, OAR swaps its clips by HB_ChuteAnimFaction's rank (as the
// grapple's), the DLL sets the character controller's velocity (never SetPosition, but the updraft's first 0.18 s off the ground).
//   D-pad left + Y (keyboard: V, the mouse up) chooses it (g_wristSel 6). LT + RT (Shift + V):
//     in the air, falling, fMinHeight or more above the ground -> opens (ChuteOpen, the canopy pops up out of the left fist);
//     open -> folds it (the fall counted from there);
//     on the ground -> the updraft (HB_ChuteUpdraft >= 1): blown up to fUpdraftHeight (less under a roof), opened on the way.
//   Open: down at fDescentSpeed, the stick steers (camera-relative) up to fDriftSpeed; no fall damage; landed -> the canopy falls over.
//   An air kill from it (AirTarget, as the rappel's rope), the grapple from it (Grapple::Fired -> Stop): let go, it drifts away.
// HiddenBlade.esp 0xE20 FACT HB_ChuteAnimFaction (rank 1 open, 2 / 3 the glide's loop and its twin), 0xE21 MISC the parachute,
// the origin = the fist's middle, +Z up the lines, the lines meet 10.6 up). Main thread but Ask / AirFrom / Active / Guard (atomics)
namespace Chute
{
	struct Cfg
	{
		bool  on = true;              // [Chute] bEnable
		float descent = 140.f;
		float drift = 250.f;          // fDriftSpeed: the stick's most, units / s
		float idleDrift = 60.f;       // fIdleDrift: no stick - on forward this slowly
		float accel = 1000.f;
		float minHeight = 400.f;      // fMinHeight: opened only this high or higher above the ground
		float openTime = 0.47f;       // fOpenTime: the opening (ChuteOpen's length)
		// slowly. (Round 3's fTurnRate / fStickResponse are not read any more: an ini keeps them harmlessly)
		float glideTurn = 45.f;       // fGlideTurnRate: degrees / s it turns with the stick full left / right (3rd person)
		float sideDrift = 0.6f;       // fSideDrift: left / right drifts this much of fDriftSpeed sideways
		float lean = 12.f;            // fLeanAngle: degrees the body swings under the bar toward the stick (0 = none)
		float leanTime = 0.3f;        // fLeanTime: s the lean eases in / out (bBoneLean only)
		// opened in the air - the canopy catches the air: braked hard to a near hover, held that slow for a moment, then eased to fDescentSpeed
		float openHold = 30.f;        // fOpenHoldSpeed: units / s down while the canopy holds (0 = a hover)
		float openHoldTime = 0.5f;    // fOpenHoldTime: s of it from the opening
		// turned in our pose pass, before / after FSMP's frame sync by turns) is off
		bool  leanClips = true;       // bLeanClips
		bool  boneLean = false;       // bBoneLean
		// one hot-air bomb (HiddenBlade.esp MISC 0xE28, made at the forge) - it bursts at the feet, a column of air goes up (updraft_fx.nif)
		bool  needBomb = true;        // bUpdraftNeedsBomb
		bool  logGraph = false;       // bLogGraph: the player's graph events and the clips playing while it is open (the test's flipping)
		bool  zeroGrav = false;       // bZeroGravity: the controller's gravity 0 while it is open (11-26: off - Paraglider never touches it)
		bool  refall = true;          // bRefall: the graph in a landing clip while the ground is far below -> JumpFall again
		bool  updraft = true;         // bUpdraft
		float upSpeed = 600.f;        // fUpdraftSpeed: units / s up
		float upHeight = 900.f;       // fUpdraftHeight: how high above where it began
		float upRoom = 350.f;         // fUpdraftMinRoom: at least this much clear over the head
		float upCool = 6.f;           // fUpdraftCooldown: s
		bool  hideLeft = true;        // bHideLeftHand: the left hand's weapon / shield / torch hidden while it is held
		float windVol = 1.0f;         // fWindVolume: the wind's loop while open (0 = none; 11-26 g the test: 0.35 unheard -> 1.0)
		float openVol = 1.0f;
	} g_cc;

	void LoadConfig(const char* p)
	{
		g_cc.on = ReadI("Chute", "bEnable", 1, p) != 0;
		g_cc.descent = std::clamp(ReadF("Chute", "fDescentSpeed", 140.f, p), 40.f, 800.f);
		g_cc.openHold = std::clamp(ReadF("Chute", "fOpenHoldSpeed", 30.f, p), 0.f, 400.f);
		g_cc.openHoldTime = std::clamp(ReadF("Chute", "fOpenHoldTime", 0.5f, p), 0.f, 2.f);
		g_cc.leanClips = ReadI("Chute", "bLeanClips", 1, p) != 0;
		g_cc.boneLean = ReadI("Chute", "bBoneLean", 0, p) != 0;
		g_cc.drift = std::clamp(ReadF("Chute", "fDriftSpeed", 250.f, p), 0.f, 1000.f);
		g_cc.idleDrift = std::clamp(ReadF("Chute", "fIdleDrift", 60.f, p), 0.f, g_cc.drift);
		g_cc.accel = std::clamp(ReadF("Chute", "fDriftAccel", 1000.f, p), 50.f, 5000.f);
		g_cc.minHeight = std::clamp(ReadF("Chute", "fMinHeight", 400.f, p), 100.f, 3000.f);
		g_cc.openTime = std::clamp(ReadF("Chute", "fOpenTime", 0.47f, p), 0.15f, 2.f);
		g_cc.glideTurn = std::clamp(ReadF("Chute", "fGlideTurnRate", 45.f, p), 0.f, 180.f);
		g_cc.sideDrift = std::clamp(ReadF("Chute", "fSideDrift", 0.6f, p), 0.f, 1.f);
		g_cc.lean = std::clamp(ReadF("Chute", "fLeanAngle", 12.f, p), 0.f, 30.f);
		g_cc.leanTime = std::clamp(ReadF("Chute", "fLeanTime", 0.3f, p), 0.02f, 2.f);
		g_cc.logGraph = ReadI("Chute", "bLogGraph", 0, p) != 0;
		g_cc.zeroGrav = ReadI("Chute", "bZeroGravity", 0, p) != 0;
		g_cc.refall = ReadI("Chute", "bRefall", 1, p) != 0;
		g_cc.updraft = ReadI("Chute", "bUpdraft", 1, p) != 0;
		g_cc.upSpeed = std::clamp(ReadF("Chute", "fUpdraftSpeed", 600.f, p), 100.f, 3000.f);
		g_cc.upHeight = std::clamp(ReadF("Chute", "fUpdraftHeight", 900.f, p), 200.f, 5000.f);
		g_cc.upRoom = std::clamp(ReadF("Chute", "fUpdraftMinRoom", 350.f, p), 150.f, 3000.f);
		g_cc.upCool = std::clamp(ReadF("Chute", "fUpdraftCooldown", 6.f, p), 0.f, 120.f);
		g_cc.hideLeft = ReadI("Chute", "bHideLeftHand", 1, p) != 0;
		g_cc.windVol = std::clamp(ReadF("Chute", "fWindVolume", 1.0f, p), 0.f, 1.f);
		g_cc.openVol = std::clamp(ReadF("Chute", "fOpenVolume", 1.0f, p), 0.f, 1.f);
		g_cc.needBomb = ReadI("Chute", "bUpdraftNeedsBomb", 1, p) != 0;
	}

	constexpr const char* kHandleNif = "HiddenBlade\\chute\\chute_handle.nif";
	constexpr const char* kCanopyNif = "HiddenBlade\\chute\\chute_canopy.nif";
	constexpr float       kEye = 14.8f;        // bl_chute.py: the lines meet this far over the bar's middle (LINES_AT; 11-26 b the T-bar, d both hands: 14 + 0.8)
	constexpr int         kROpen = 1, kRGlide = 2, kRGlideB = 3;
	constexpr int         kRLeanF = 4, kRLeanB = 5, kRLeanL = 6, kRLeanR = 7;   // 11-26 f the lean clips
	// 11-26 f: 0_Master's fall clip generators (MT_JumpFall*, single play) fire JumpLand / JumpLandDirectional 0.1 s before their clip's end
	// (their own trigger - inside the graph, past NotifyAnimationGraph): no clip of ours may get there - the loops over to their twin / back
	// to their start at 8.0 s (8.47 s long), ChuteOpen made long (held at its end) and left at fOpenTime
	constexpr double      kTwinAt = 8.0;
	constexpr float       kLiftWait = 0.6f;    // 11-26 e: the updraft's jump: off the ground within this, or it is called off
	constexpr float       kRoomMin = 150.f;    // 11-26 e: an updraft only refused under something this close over the head
	constexpr float       kFoldTime = 0.3f, kLandTime = 0.4f, kLooseTime = 1.6f;   // 11-26 g the landing's fall-over 0.6 -> 0.4 s

	enum class Ph
	{
		kIdle,
		kLift,    // the updraft: the game's own jump asked for, waiting for it to leave the ground
		kOpen,    // opening (ChuteOpen)
		kGlide,   // open (rising first after an updraft)
		kFold,    // folded in the air (LT + RT again): the canopy goes back into the fist
		kLand,    // on the ground: the canopy falls over
		kLoose    // let go (a kill, the grapple, the water, a stagger ...): it drifts off
	};
	const char* PhName(Ph p)
	{
		switch (p) {
		case Ph::kLift: return "lift";
		case Ph::kOpen: return "opening";
		case Ph::kGlide: return "open";
		case Ph::kFold: return "folding";
		case Ph::kLand: return "landed";
		case Ph::kLoose: return "let go";
		default: return "idle";
		}
	}

	struct State
	{
		Ph           ph = Ph::kIdle;
		double       t0 = 0.;          // this phase's start
		double       opened = 0.;      // the canopy came out
		bool         rising = false;   // an updraft carries it up
		float        riseTo = 0.f;
		float        liftZ = 0.f;
		RE::NiPoint3 liftXY;
		RE::NiPoint3 vh;               // the horizontal velocity we hold (units / s)
		float        vz = 0.f;
		float        yaw = 0.f;        // the way the body faces (3rd person)
		float        sxy = 0.f, sz = 0.f;   // the canopy's opening (0..1)
		RE::NiPoint3 up{ 0.f, 0.f, 1.f };    // the canopy's axis (eased)
		int          rank = -1;
		double       rankSince = 0.;
		bool         gravSet = false;
		float        grav = 1.f;
		int          ground = 0;       // frames on the ground in a row
		double       coolUntil = -1e9;
		double       logAt = 0.;
		RE::NiPoint3 lastP;
		double       lastAt = -1.;
		RE::NiPoint3 looseAt, looseV, looseUp;
		bool         resave = false;   // taken off for a save: on again next frame
		bool         flapped = false;  // the canopy's catch of the air played
		float        leanX = 0.f, leanY = 0.f;   // 11-26 e the lean now (radians; x right, y forward, the body's)
		int          leanRank = 0;     // 11-26 f the lean clip the stick asks for (0 none)
		bool         puff = false;     // 11-26 f opened in the air: the canopy's hold first
		double       reenterAt = -1.;  // 11-26 f the second half of the fall state's fresh entry (JumpFall), due then (11-26 g: none, one frame)
		double       probe1 = -1., probe2 = -1.;   // 11-26 g the clip probes after the opening
		// Fired -> OneHand(true), the pull -> Stop, no hold / an end before the pull -> OneHand(false)): the left hand off the bar
		bool         oneHand = false;
		double       backAt = -1.;     // OneHand(false): the bar kept in the right fist until the left is back on it (Bar) ...
		double       blendAt = -1.;    // ... then eased onto both from here
		RE::NiPoint3 rC, rA;           // the bar (its middle, its way) in the right hand's bone, the last frame drawn (rOk: one kept, in rFp's skeleton)
		RE::NiPoint3 bC, bA;           // ... as it was when OneHand(false) came (the blend back's start)
		bool         rOk = false, rFp = false;
		double       wrongAt = -1.;    // 12-05 the fall clip looked at then (WrongFall: not ours - the fall state entered afresh)
		int          wrongTries = 0;
	};
	State g_s;

	struct Gfx
	{
		RE::NiPointer<RE::NiNode> root, handle, canopy;
		RE::NiPointer<RE::NiNode> host;   // the hand it hangs under (or the world parent, let go)
		bool                      fp = false;
		bool                      right = false;   // 12-05 under the right hand (one-handed, OneHand)
		bool                      warned = false;
	};
	Gfx g_gfx;
	bool RightHeld() { return g_s.oneHand || g_s.backAt >= 0.; }   // 12-05 the bar in the right fist alone (one-handed, or not yet both again)

	RE::TESFaction*    g_fac = nullptr;
	RE::TESObjectMISC* g_item = nullptr;
	RE::TESGlobal*     g_upGlob = nullptr;
	RE::BGSSoundDescriptorForm *g_sndOpen = nullptr, *g_sndCloth = nullptr, *g_sndWind = nullptr, *g_sndFold = nullptr, *g_sndGust = nullptr;
	RE::BGSExplosion*  g_dust = nullptr;
	RE::TESObjectMISC* g_bomb = nullptr;                 // 11-26 g the hot-air bomb (0xE28)
	RE::BGSSoundDescriptorForm* g_sndWhoosh = nullptr;   // 11-26 g the opening's short whoosh (0xE2A), if the plugin has it
	bool               g_looked = false;
	RE::BSSoundHandle  g_wind;
	std::vector<RE::NiPointer<RE::NiAVObject>> g_hidden;   // the left hand's things culled by us

	std::atomic<bool>  g_ask{ false };     // LT + RT / Shift + V asked (any thread)
	std::atomic<bool>  g_active{ false };  // anything of ours going (the input thread reads)
	std::atomic<bool>  g_airOk{ false };   // open: an air kill may start from it
	std::atomic<float> g_fx{ 0.f }, g_fy{ 1.f };
	std::atomic<int>   g_guard{ 0 };       // 0 none, 1 the landings dropped, 2 dropped when the ground is far (g_far)
	std::atomic<bool>  g_far{ false };
	std::atomic<int>   g_owned{ 0 };   // (declared extern in main.cpp: the layer and the HUD)
	std::atomic<int>   g_dropped{ 0 };
	std::atomic<bool>  g_fallIn{ false };  // a JumpFall / JumpFallDirectional let through since it opened (later ones: dropped)
	std::atomic<int>   g_seen{ 0 };        // the graph's events logged this time (bLogGraph)
	std::atomic<bool>  g_ownFall{ false }; // our own JumpFall going in (the guard lets it through)
	// the ground once in four): the updraft takes off with the game's own jump - a Y press put in front of the input (ThrowDispatch makes it
	// from g_wantJump on the input's thread: LayerInject, the release the next poll), as the grapple's Y tap on a bridge
	std::atomic<bool>  g_wantJump{ false };
	LayerTap           g_tapJump;
	std::atomic<float> g_leanRx{ 0.f }, g_leanRy{ 0.f };   // the lean for the pose pass (Lean)

	void Look()
	{
		if (g_looked)
			return;
		g_looked = true;
		if (auto* dh = RE::TESDataHandler::GetSingleton()) {
			g_fac = dh->LookupForm<RE::TESFaction>(0xE20, "HiddenBlade.esp");
			g_item = dh->LookupForm<RE::TESObjectMISC>(0xE21, "HiddenBlade.esp");
			g_upGlob = dh->LookupForm<RE::TESGlobal>(0xE23, "HiddenBlade.esp");
			// the vanilla sounds (Skyrim.esm): NPCDragonWingFlapSD (the canopy catches the air), ITMClothingUpSD / DownSD, AMBrWindMountainHeavyLPSD (a
			// loop), AMBrWindMountainGustA (the updraft); FXdustDropMedExplosion (a dust burst, no damage) where the updraft starts
			g_sndOpen = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x03CE00, "Skyrim.esm");
			g_sndCloth = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x03E879, "Skyrim.esm");
			g_sndWind = dh->LookupForm<RE::BGSSoundDescriptorForm>(0xE24, "HiddenBlade.esp");   // 11-26 f ours (the vanilla loop's file)
			if (!g_sndWind)
				g_sndWind = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x03E606, "Skyrim.esm");
			g_sndFold = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x03E909, "Skyrim.esm");
			g_sndGust = dh->LookupForm<RE::BGSSoundDescriptorForm>(0xE26, "HiddenBlade.esp");   // 11-26 f ours (no weather conditions)
			if (!g_sndGust)
				g_sndGust = dh->LookupForm<RE::BGSSoundDescriptorForm>(0x03E602, "Skyrim.esm");
			g_dust = dh->LookupForm<RE::BGSExplosion>(0x01A13B, "Skyrim.esm");
			g_bomb = dh->LookupForm<RE::TESObjectMISC>(0xE28, "HiddenBlade.esp");
			g_sndWhoosh = dh->LookupForm<RE::BGSSoundDescriptorForm>(0xE2A, "HiddenBlade.esp");
		}
		SKSE::log::info("chute: faction {} item {} updraft global {} sounds {}{}{}{}{} dust {}", g_fac != nullptr, g_item != nullptr, g_upGlob != nullptr,
			g_sndOpen != nullptr, g_sndCloth != nullptr, g_sndWind != nullptr, g_sndFold != nullptr, g_sndGust != nullptr, g_dust != nullptr);
	}

	RE::TESObjectMISC* Item() { return g_item; }
	RE::TESObjectMISC* Bomb() { return g_bomb; }               // 11-30 the HUD's count on the parachute's square
	bool               NeedBomb() { return g_cc.needBomb; }
	constexpr int      kChuteRecruits = 3;
	bool               Earned() { return (bh::g_ezioCraft && bh::g_ezioCraft->value >= 1.f) || HbNoQuests() || g_bhRecruits.load() >= kChuteRecruits; }

	// player's head now (its return code in the log)
	void PlayMe(RE::PlayerCharacter* pc, RE::BGSSoundDescriptorForm* a_d, float a_vol, const char* a_what)
	{
		if (!a_d || !pc)
			return;
		RE::NiAVObject* at = nullptr;
		if (auto* r = pc->Get3D(false))
			at = r->GetObjectByName("NPC Head [Head]");
		if (!at)
			at = pc->Get3D(false);
		const int rc = Play(a_d, at, nullptr, a_vol);
		SKSE::log::info("chute: sound '{}' {}", a_what, rc == 0 ? "played" : fmt::format("not played ({})", rc));
	}
	bool               Active() { return g_active.load(); }

	// LT + RT with the parachute chosen (the input thread): true = the press is the parachute's (the main thread looks at the rest)
	bool Ask(RE::PlayerCharacter* pc)
	{
		if (!g_cc.on || !pc)
			return false;
		if (g_wristSel.load() != 6 && !(pc->IsInMidair() && g_owned.load() > 0 && Earned()))   // 11-26 g in the air: chosen or not
			return false;
		g_ask = true;
		return true;
	}

	// open: the air kill may leap from here (AirTarget: as the rappel's rope) - a_dir the way the player drifts / faces
	bool AirFrom(RE::NiPoint3& a_dir)
	{
		if (!g_airOk.load())
			return false;
		a_dir = { g_fx.load(), g_fy.load(), 0.f };
		return true;
	}

	// PlayerNotifyGraph (any thread): the landings the engine sends while the parachute holds the fall state - dropped while it lifts off,
	// and when the ground is far below (the capsule touched a wall / a lip: the grapple's "landed in the air")
	bool Guard(const RE::IAnimationGraphManagerHolder* a_this, const RE::BSFixedString& a_event)
	{
		const int g = g_guard.load();
		if (g == 0)
			return false;
		const char* ev = a_event.c_str();
		if (!ev)
			return false;
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc || a_this != static_cast<const RE::IAnimationGraphManagerHolder*>(pc))
			return false;
		// DLL's): every landing event (JumpLandFast / Soft / End too), and once the fall state is in, the fall's own events again
		// (JumpFall <-> JumpFallDirectional are root states 2 and 3: the stick held or not could swap them). bLogGraph: every event the
		// player's graph gets while it is open, in the log
		const bool  land = _strnicmp(ev, "JumpLand", 8) == 0;
		const bool  fall = _stricmp(ev, "JumpFall") == 0 || _stricmp(ev, "JumpFallDirectional") == 0;
		bool        drop = false;
		const char* why = "";
		if (land && (g == 1 || g_far.load())) {
			drop = true;
			why = g == 1 ? "lifting off" : "the ground far below";
		} else if (fall && g == 2 && !g_ownFall.load() && g_fallIn.exchange(true)) {
			drop = true;
			why = "the fall state is in already";
		}
		if (g_cc.logGraph && g_seen.fetch_add(1) < 150)
			SKSE::log::info("chute: graph event '{}'{}{}", ev, drop ? " - dropped: " : "", why);
		else if (drop && g_dropped.fetch_add(1) < 30)
			SKSE::log::info("chute: '{}' dropped ({})", ev, why);
		return drop;
	}

	// the fall counted from here, its time left alone (11-26: ResetFall's fallTime 0 every frame is a suspect for the flipping; the damage
	// is the height - fallStartHeight)
	void HoldFall(RE::PlayerCharacter* pc, float z)
	{
		if (auto* cc = pc->GetCharController())
			cc->fallStartHeight = z;
	}

	float Ground(RE::PlayerCharacter* pc, const RE::NiPoint3& p)   // how far below the feet the ground is (5000 = none found)
	{
		RE::NiPoint3 hit;
		if (RayHit(pc, p + RE::NiPoint3{ 0.f, 0.f, 30.f }, p - RE::NiPoint3{ 0.f, 0.f, 5000.f }, hit))
			return std::max(0.f, p.z - hit.z);
		return 5000.f;
	}

	void SetRank(RE::PlayerCharacter* pc, int a_rank)
	{
		if (!g_fac || !pc || a_rank == g_s.rank)
			return;
		pc->AddToFaction(g_fac, static_cast<std::int8_t>(a_rank));
		g_s.rank = a_rank;
		g_s.rankSince = g_now;
		// any more. Our submods are interruptible - OAR swaps them as kRestart (the new clip from 0 by itself) and hands the old one to a
		// blend-out that plays on from its time at the swap: put back to 0 first, the opening blended in the old fall clip's first frames
	}

	void Gravity(RE::PlayerCharacter* pc, bool a_ours)
	{
		auto* cc = pc ? pc->GetCharController() : nullptr;
		if (!cc)
			return;
		if (a_ours && !g_cc.zeroGrav)
			return;
		if (a_ours && !g_s.gravSet) {
			g_s.grav = cc->gravity;
			g_s.gravSet = true;
			cc->gravity = 0.f;
		} else if (!a_ours && g_s.gravSet) {
			cc->gravity = g_s.grav > 0.01f ? g_s.grav : 1.f;
			g_s.gravSet = false;
		}
	}

	void WindOff(bool a_now = false)
	{
		if (g_wind.IsValid()) {
			if (a_now)
				g_wind.Stop();
			else
				g_wind.FadeOutAndRelease(400);
		}
		g_wind = RE::BSSoundHandle();
	}
	void WindOn(RE::PlayerCharacter* pc)
	{
		if (g_wind.IsValid() || !g_cfg.sound || !g_sndWind || g_cc.windVol <= 0.f)
			return;
		auto* am = RE::BSAudioManager::GetSingleton();
		if (!am || !am->GetSoundHandle(g_wind, g_sndWind))
			return;
		auto* root = pc->Get3D(false);
		auto* node = root ? root->GetObjectByName("NPC Spine2 [Spn2]") : nullptr;
		if (node) {
			g_wind.SetPosition(node->world.translate);
			g_wind.SetObjectToFollow(node);
		}
		g_wind.SetVolume(g_cc.windVol);
		const bool ok = g_wind.FadeInPlay(400);
		SKSE::log::info("chute: the wind's loop {} (volume {:.2f})", ok ? "playing" : "would not play", g_cc.windVol);
	}

	void HideLeft(RE::PlayerCharacter* pc, bool a_hide)
	{
		if (!a_hide) {
			for (auto& o : g_hidden)
				if (o)
					o->SetAppCulled(false);
			g_hidden.clear();
			return;
		}
		if (!g_cc.hideLeft || !g_hidden.empty())
			return;
		for (bool fp : { false, true })
			if (auto* root = pc->Get3D(fp))
				if (auto* sh = root->GetObjectByName("SHIELD"); sh && !sh->GetAppCulled()) {   // a left-hand weapon / shield / torch hangs there
					sh->SetAppCulled(true);
					g_hidden.emplace_back(sh);
				}
	}

	void DropGfx()
	{
		auto& G = g_gfx;
		if (G.root && G.root->parent)
			G.root->parent->DetachChild(G.root.get());
		G.root.reset();
		G.handle.reset();
		G.canopy.reset();
		G.host.reset();
		G.right = false;
	}

	// the models under the hand the player sees (1st person: the arms' skeleton), or under the world parent once let go. 12-05: one-handed
	// (RightHeld) under the right hand - the left arm is the grapple's then (its launch's arm table, after the graph), the canopy not to go with it
	bool Attach(RE::PlayerCharacter* pc, bool a_world)
	{
		auto&      G = g_gfx;
		auto*      cam = RE::PlayerCamera::GetSingleton();
		const bool fp = cam && cam->IsInFirstPerson();
		const bool right = !a_world && RightHeld();
		RE::NiNode* host = nullptr;
		if (a_world)
			host = WorldParent(pc);
		else if (auto* r = pc->Get3D(fp); r)
			if (auto* h = r->GetObjectByName(right ? "NPC R Hand [RHnd]" : "NPC L Hand [LHnd]"))
				host = h->AsNode();
		if (!host)
			return false;
		if (G.root && G.host.get() == host)
			return true;
		if (!G.root) {
			auto* root = RE::NiNode::Create(2);
			if (!root)
				return false;
			root->name = "HiddenBlade_Chute";
			G.root.reset(root);
			auto* h = LoadModel(kHandleNif);
			auto* c = LoadModel(kCanopyNif);
			if (!h || !c) {
				if (!G.warned) {
					G.warned = true;
					SKSE::log::warn("chute: {} / {} not loaded - the parachute works, unseen", kHandleNif, kCanopyNif);
				}
			}
			if (h) {
				root->AttachChild(h, true);
				G.handle.reset(h);
			}
			if (c) {
				root->AttachChild(c, true);
				G.canopy.reset(c);
			}
		}
		if (G.root->parent)
			G.root->parent->DetachChild(G.root.get());
		host->AttachChild(G.root.get(), true);
		G.host.reset(host);
		G.fp = fp && !a_world;
		G.right = right;
		G.root->local = RE::NiTransform{};
		G.root->SetAppCulled(true);   // 11-30 unseen until Draw has placed it (not a frame in the nif's own pose on the hand)
		return true;
	}

	// a world transform for an object under the root, the root on its host (identity local): from the host's world
	void PlaceAt(RE::NiAVObject* o, const RE::NiPoint3& a_pos, const RE::NiMatrix3& a_rot)
	{
		auto* host = g_gfx.host.get();
		if (!o || !host)
			return;
		const auto& hw = host->world;
		const float hs = hw.scale > 1e-4f ? hw.scale : 1.f;
		const auto  rt = hw.rotate.Transpose();
		o->local.rotate = rt * a_rot;
		o->local.translate = (rt * (a_pos - hw.translate)) / hs;
		o->local.scale = 1.f / hs;
	}

	RE::NiMatrix3 Frame(RE::NiPoint3 z, RE::NiPoint3 fwd)   // +Z onto z, +Y as near fwd as it goes
	{
		z.Unitize();
		auto y = fwd - z * fwd.Dot(z);
		if (y.Length() < 1e-3f)
			y = std::abs(z.z) < 0.9f ? RE::NiPoint3{ 0.f, 0.f, 1.f } - z * z.z : RE::NiPoint3{ 0.f, 1.f, 0.f } - z * z.y;
		y.Unitize();
		const auto x = y.Cross(z);
		return Axes(x, y, z);
	}

	// 11-26 b the bar in the left fist: its middle at the grapple's fist point (Grapple::Fist), its way across the palm - perpendicular to the
	// hand's long axis in the palm's plane (l: about along the knuckles; the grapple's rope channel is 40° off that, a slanted rope grip).
	// 1st person: the arms' skeleton
	// one fist's middle and its way across the palm (l), in one skeleton (as Grapple::Fist's point)
	bool FistBar(RE::NiAVObject* a_root, bool a_left, bool a_fp, RE::NiPoint3& a_c, RE::NiPoint3& a_l)
	{
		auto* h = a_root ? a_root->GetObjectByName(a_left ? "NPC L Hand [LHnd]" : "NPC R Hand [RHnd]") : nullptr;
		auto* f20 = a_root ? a_root->GetObjectByName(a_left ? "NPC L Finger20 [LF20]" : "NPC R Finger20 [RF20]") : nullptr;
		auto* f00 = a_root ? a_root->GetObjectByName(a_left ? "NPC L Finger00 [LF00]" : "NPC R Finger00 [RF00]") : nullptr;
		if (!h || !f20 || !f00)
			return false;
		const auto H = h->world.translate;
		auto       f = f20->world.translate - H;
		auto       t = f00->world.translate - H;
		if (f.Length() < 1e-3f || t.Length() < 1e-3f)
			return false;
		f.Unitize();
		t.Unitize();
		auto n = t.Cross(f);
		if (a_left)
			n = n * -1.f;
		n = n - f * n.Dot(f);
		if (n.Length() < 1e-3f)
			return false;
		n.Unitize();
		const auto l = f.Cross(n);
		if (a_left)
			a_c = H + f * (a_fp ? 7.67f : 6.83f) + n * (a_fp ? 3.18f : 2.67f) + l * (a_fp ? -0.75f : -0.56f);
		else
			a_c = H + f * (a_fp ? 6.69f : 7.64f) + n * (a_fp ? 2.44f : 2.56f) + l * (a_fp ? 0.75f : 0.33f);
		a_l = l;
		return true;
	}

	// they are 12-40 apart (both on it); else the left fist alone (the opening's start, an older clip)
	bool BarOf(RE::PlayerCharacter* pc, RE::NiPoint3& a_c, RE::NiPoint3& a_x, bool* a_fp = nullptr, bool* a_both = nullptr)   // (12-05: the skeleton, both fists on it)
	{
		auto*      cam = RE::PlayerCamera::GetSingleton();
		const bool fpNow = cam && cam->IsInFirstPerson();
		for (bool fp : { fpNow, false }) {
			auto*        root = pc->Get3D(fp);
			RE::NiPoint3 cl, ll, cr, lr;
			if (!FistBar(root, true, fp, cl, ll))
				continue;
			if (a_fp)
				*a_fp = fp;
			if (FistBar(root, false, fp, cr, lr)) {
				auto        d = cr - cl;
				const float dl = d.Length();
				if (dl > 12.f && dl < 40.f) {
					a_c = (cl + cr) * 0.5f;
					a_x = d * (1.f / dl);
					if (a_both)
						*a_both = true;
					return true;
				}
			}
			a_c = cl;
			a_x = ll;
			if (a_both)
				*a_both = false;
			return true;
		}
		return false;
	}

	// 12-05 one-handed (OneHand): the bar kept where it was in the right fist - its place in the right hand's bone, from the last frame drawn
	// with both fists on it (rigid in that hand: no jump when the left lets go, and the left arm the grapple's)
	RE::NiAVObject* RightHandOf(RE::PlayerCharacter* pc, bool a_fp)
	{
		auto* r = pc->Get3D(a_fp);
		return r ? r->GetObjectByName("NPC R Hand [RHnd]") : nullptr;
	}

	void KeepInRight(RE::PlayerCharacter* pc, bool a_fp, const RE::NiPoint3& a_c, const RE::NiPoint3& a_x)   // the bar drawn: its place in the right hand
	{
		auto& s = g_s;
		auto* h = RightHandOf(pc, a_fp);
		if (!h) {
			s.rOk = false;
			return;
		}
		const auto& w = h->world;
		const float sc = w.scale > 1e-4f ? w.scale : 1.f;
		const auto  rt = w.rotate.Transpose();
		s.rC = (rt * (a_c - w.translate)) / sc;
		s.rA = rt * a_x;
		s.rFp = a_fp;
		s.rOk = true;
	}

	bool InRight(RE::PlayerCharacter* pc, bool a_fp, const RE::NiPoint3& a_lc, const RE::NiPoint3& a_la, RE::NiPoint3& a_c, RE::NiPoint3& a_x)   // a_lc / a_la in its hand
	{
		auto* h = RightHandOf(pc, a_fp);
		if (!h)
			return false;
		const auto& w = h->world;
		const float sc = w.scale > 1e-4f ? w.scale : 1.f;
		a_c = w.translate + (w.rotate * a_lc) * sc;
		a_x = w.rotate * a_la;
		return true;
	}

	bool RightAlone(RE::PlayerCharacter* pc, bool a_fp, RE::NiPoint3& a_c, RE::NiPoint3& a_x)   // none kept for this skeleton: the right fist's own bar
	{
		RE::NiPoint3 l;
		if (!FistBar(pc->Get3D(a_fp), false, a_fp, a_c, l))
			return false;
		const RE::NiPoint3 right{ std::cos(g_s.yaw), -std::sin(g_s.yaw), 0.f };   // its way to the body's right (as both fists': left to right)
		if (l.Dot(right) < 0.f)
			l = l * -1.f;
		a_x = l;
		return true;
	}

	// the bar this frame: both fists (BarOf); one-handed the right fist alone, kept as it was in it; one-handed no more: kept in the right fist
	// until the left is back on the bar (both fists 12-40 apart, kBackWait on - the grapple's arm table fading), then eased onto both
	constexpr float kBackWait = 0.2f, kBackBlend = 0.15f;
	bool Bar(RE::PlayerCharacter* pc, RE::NiPoint3& a_c, RE::NiPoint3& a_x)
	{
		auto& s = g_s;
		if (!RightHeld()) {
			bool fp = false, both = false;
			if (!BarOf(pc, a_c, a_x, &fp, &both))
				return false;
			if (both)
				KeepInRight(pc, fp, a_c, a_x);
			return true;
		}
		auto*      cam = RE::PlayerCamera::GetSingleton();
		const bool fpNow = cam && cam->IsInFirstPerson();
		bool         fpR = false, okR = false;
		RE::NiPoint3 rc, rx;
		for (bool fp : { fpNow, false }) {
			const bool kept = s.rOk && s.rFp == fp;
			if (kept ? InRight(pc, fp, s.oneHand ? s.rC : s.bC, s.oneHand ? s.rA : s.bA, rc, rx) : RightAlone(pc, fp, rc, rx)) {
				okR = true;
				fpR = fp;
				if (!kept) {   // (the view changed while one-handed: this skeleton's own, kept from here)
					KeepInRight(pc, fp, rc, rx);
					s.bC = s.rC;
					s.bA = s.rA;
				}
				break;
			}
		}
		if (!okR)
			return s.oneHand ? false : BarOf(pc, a_c, a_x);
		if (s.oneHand) {
			a_c = rc;
			a_x = rx;
			return true;
		}
		RE::NiPoint3 c2, x2;
		bool         fp2 = false, both = false;
		const bool   two = BarOf(pc, c2, x2, &fp2, &both) && both && fp2 == fpR;
		if (!two && s.blendAt >= 0. && s.rOk && s.rFp == fpR) {   // the left fist off it again mid-blend: held where last drawn, eased again from there
			s.blendAt = -1.;
			s.bC = s.rC;
			s.bA = s.rA;
			return InRight(pc, fpR, s.rC, s.rA, a_c, a_x);
		}
		if (s.blendAt < 0. && two && g_now - s.backAt >= kBackWait)
			s.blendAt = g_now;
		float w = 0.f;
		if (s.blendAt >= 0. && two) {
			const float u = std::clamp(static_cast<float>((g_now - s.blendAt) / kBackBlend), 0.f, 1.f);
			w = u * u * (3.f - 2.f * u);
		}
		if (w >= 1.f) {   // both again (the host back to the left hand: Tick, the next frame)
			s.backAt = s.blendAt = -1.;
			a_c = c2;
			a_x = x2;
			KeepInRight(pc, fp2, a_c, a_x);
			SKSE::log::info("chute: both hands on the bar again");
			return true;
		}
		a_c = rc + (c2 - rc) * w;
		auto x = rx * (1.f - w) + x2 * w;
		const float xl = x.Length();
		a_x = xl > 1e-3f ? x * (1.f / xl) : rx;
		KeepInRight(pc, fpR, a_c, a_x);   // (one-handed again mid-blend: from here, no jump)
		return true;
	}

	// 11-26 e the lean (the pose pass, after the graph): the 3rd-person body swung about a point over its COM where the hands hold the bar
	// (the COM's parent, NPC Root, has the body's own axes: x right, y forward, z up) - toward the stick: its top that way, the feet the
	// other. Applied to the COM's local (the graph writes it again every frame) and its subtree updated
	constexpr float kLeanPivotUp = 80.f;   // the bar over the COM (the clip: the fists 152, the COM 72)
	void Lean()
	{
		const float lx = g_leanRx.load(), ly = g_leanRy.load();
		const float a = std::hypot(lx, ly);
		if (a < 1e-4f || !g_active.load() || !g_cc.boneLean)
			return;
		auto* pc = RE::PlayerCharacter::GetSingleton();
		auto* root = pc ? pc->Get3D(false) : nullptr;
		auto* com = root ? root->GetObjectByName("NPC COM [COM ]") : nullptr;
		if (!com || !com->parent)
			return;
		// the axis: up x the lean's way (a top toward (lx, ly) turns about z x d)
		RE::NiPoint3 ax{ -ly / a, lx / a, 0.f };
		const float  c = std::cos(a), sn = std::sin(a), t = 1.f - c;
		RE::NiMatrix3 R;
		R.entry[0][0] = t * ax.x * ax.x + c;
		R.entry[0][1] = t * ax.x * ax.y - sn * ax.z;
		R.entry[0][2] = t * ax.x * ax.z + sn * ax.y;
		R.entry[1][0] = t * ax.x * ax.y + sn * ax.z;
		R.entry[1][1] = t * ax.y * ax.y + c;
		R.entry[1][2] = t * ax.y * ax.z - sn * ax.x;
		R.entry[2][0] = t * ax.x * ax.z - sn * ax.y;
		R.entry[2][1] = t * ax.y * ax.z + sn * ax.x;
		R.entry[2][2] = t * ax.z * ax.z + c;
		const RE::NiPoint3 P = com->local.translate + RE::NiPoint3{ 0.f, 0.f, kLeanPivotUp };
		com->local.rotate = R * com->local.rotate;
		com->local.translate = P + R * (com->local.translate - P);
		RE::NiUpdateData ud;
		com->Update(ud);
	}

	// spot it burst on; the swirl turns and its streaks scroll up (its own material: FxSetAlpha's copy), the dust ring grows; all fade out
	constexpr const char* kFxNif = "HiddenBlade\\chute\\updraft_fx.nif";
	constexpr float       kFxLife = 2.4f;
	struct Fx
	{
		RE::NiPointer<RE::NiNode>     root;
		RE::NiPointer<RE::NiAVObject> swirl, ring;
		RE::NiPoint3                  at;
		double                        t0 = 0.;
	};
	Fx g_upFx;

	void FxStop()
	{
		if (g_upFx.root && g_upFx.root->parent)
			g_upFx.root->parent->DetachChild(g_upFx.root.get());
		g_upFx = {};
	}

	void FxStart(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at)
	{
		FxStop();
		auto* parent = WorldParent(pc);
		auto* m = parent ? LoadModel(kFxNif) : nullptr;
		if (!m) {
			SKSE::log::info("chute: {} not loaded - no column of air", kFxNif);
			return;
		}
		parent->AttachChild(m, true);
		g_upFx.root.reset(m);
		g_upFx.swirl.reset(m->GetObjectByName("HB_UpdraftSwirl"));
		g_upFx.ring.reset(m->GetObjectByName("HB_UpdraftRing"));
		g_upFx.at = a_at;
		g_upFx.t0 = g_now;
		FxSetAlpha(m, 1.f, true);   // its own materials (the scroll and the fade are this copy's)
	}

	void FxTick()
	{
		auto& f = g_upFx;
		if (!f.root)
			return;
		const float t = static_cast<float>(g_now - f.t0);
		if (t > kFxLife || !f.root->parent) {
			FxStop();
			return;
		}
		const float fade = std::clamp((kFxLife - t) / 0.8f, 0.f, 1.f) * std::clamp(t / 0.15f, 0.f, 1.f);
		const float c = std::cos(t * 2.4f), sn = std::sin(t * 2.4f);
		RE::NiMatrix3 rz;
		rz.entry[0][0] = c;
		rz.entry[0][1] = -sn;
		rz.entry[0][2] = 0.f;
		rz.entry[1][0] = sn;
		rz.entry[1][1] = c;
		rz.entry[1][2] = 0.f;
		rz.entry[2][0] = 0.f;
		rz.entry[2][1] = 0.f;
		rz.entry[2][2] = 1.f;
		PlaceWorld(f.root.get(), f.at + RE::NiPoint3{ 0.f, 0.f, 12.f * t }, RE::NiMatrix3{}, 1.f);
		if (f.swirl) {
			f.swirl->local.rotate = rz;
			f.swirl->local.scale = 0.85f + 0.15f * std::min(1.f, t / 0.5f);
		}
		if (f.ring)
			f.ring->local.scale = 1.f + 0.5f * std::min(1.f, t / 1.2f);
		RE::BSVisit::TraverseScenegraphGeometries(f.root.get(), [&](RE::BSGeometry* g) {
			auto* fx = netimmerse_cast<RE::BSEffectShaderProperty*>(g->GetGeometryRuntimeData().shaderProperty.get());
			if (auto* mat = fx ? static_cast<RE::BSEffectShaderMaterial*>(fx->material) : nullptr) {
				const bool swirl = g->name == "HB_UpdraftSwirl";
				mat->baseColor.alpha = fade * (swirl ? 0.75f : 0.9f);   // the nif's own (bl_updraft_fx.py) at the full
				if (swirl)
					mat->texCoordOffset[0].y = -0.9f * t;   // the streaks go up
			}
			return RE::BSVisit::BSVisitControl::kContinue;
		});
		RE::NiUpdateData ud;
		f.root->Update(ud);
	}

	// the handle in the fist, the canopy's lines meeting at its top, the canopy up its own axis (eased toward up, tilted back against the drift),
	// scaled about where the lines meet (xy: how open, z: how far out the lines are)
	void Draw(RE::PlayerCharacter* pc, float a_dt)
	{
		auto& G = g_gfx;
		auto& s = g_s;
		if (!G.root)
			return;
		RE::NiPoint3 C, A;
		RE::NiPoint3 fwd{ std::sin(s.yaw), std::cos(s.yaw), 0.f };
		RE::NiPoint3 targetUp{ 0.f, 0.f, 1.f };
		if (s.ph == Ph::kLoose) {
			// let go: it drifts on (the world parent), turning over and shrinking
			s.looseAt = s.looseAt + s.looseV * a_dt;
			s.looseV = s.looseV * std::max(0.f, 1.f - a_dt * 0.6f) + RE::NiPoint3{ 0.f, 0.f, 30.f * a_dt };
			const float u = std::clamp(static_cast<float>((g_now - s.t0) / kLooseTime), 0.f, 1.f);
			s.looseUp = s.looseUp + (RE::NiPoint3{ fwd.x, fwd.y, 0.3f } - s.looseUp) * std::min(1.f, a_dt * 1.2f);
			C = s.looseAt;
			A = s.looseUp;
			A.Unitize();
			s.sxy = std::max(0.05f, 1.f - u * 0.8f);
			s.sz = std::max(0.1f, 1.f - u * 0.5f);
			targetUp = A;
		} else if (!Bar(pc, C, A)) {   // (12-05: one-handed, the right fist's)
			G.root->SetAppCulled(true);
			return;
		}
		G.root->SetAppCulled(false);
		if (A.Length() < 1e-3f)
			A = { 1.f, 0.f, 0.f };
		A.Unitize();
		// fist's channel, its Z (up to the ring the lines meet at) the world's up less the channel's part. Let go: Z is the drifting canopy's axis
		RE::NiPoint3 bz = s.ph == Ph::kLoose ? A : RE::NiPoint3{ 0.f, 0.f, 1.f };
		RE::NiPoint3 bx = s.ph == Ph::kLoose ? fwd.Cross(bz) : A;
		bz = bz - bx * (bx.Dot(bz) / std::max(1e-6f, bx.SqrLength()));
		if (bz.Length() < 1e-3f)
			bz = fwd.Cross(bx);
		bz.Unitize();
		bx = bx - bz * bx.Dot(bz);
		if (bx.Length() < 1e-3f)
			bx = fwd.Cross(bz);
		bx.Unitize();
		const auto by = bz.Cross(bx);
		if (s.ph != Ph::kLoose) {
			// against the drift: ~12° at the stick's most, a slow sway
			RE::NiPoint3 back = s.vh * (-0.21f / std::max(60.f, g_cc.drift));
			const float  sw = static_cast<float>(g_now - s.opened);
			targetUp = RE::NiPoint3{ back.x + 0.03f * std::sin(sw * 1.7f), back.y + 0.03f * std::cos(sw * 1.3f), 1.f };
			if (s.ph == Ph::kLand) {   // falls over forward
				const float u = std::clamp(static_cast<float>((g_now - s.t0) / kLandTime), 0.f, 1.f);
				const float e = u * u * (3.f - 2.f * u);
				targetUp = RE::NiPoint3{ 0.f, 0.f, 1.f } * (1.f - e) + RE::NiPoint3{ fwd.x * 3.f, fwd.y * 3.f, 0.3f } * e;
			}
			targetUp.Unitize();
			const float k = s.ph == Ph::kOpen || s.ph == Ph::kLand ? 1.f : std::min(1.f, a_dt * 3.f);
			s.up = s.up + (targetUp - s.up) * k;
			s.up.Unitize();
		}
		const auto  hRot = Axes(bx, by, bz);
		const auto  E = C + bz * kEye;
		const auto  U = s.ph == Ph::kLoose ? bz : s.up;
		auto        cRot = Frame(U, fwd);
		const float sxy = std::max(0.02f, s.sxy), sz = std::max(0.05f, s.sz);
		for (int i = 0; i < 3; ++i) {
			cRot.entry[i][0] *= sxy;
			cRot.entry[i][1] *= sxy;
			cRot.entry[i][2] *= sz;
		}
		const auto O = E - cRot * RE::NiPoint3{ 0.f, 0.f, kEye };   // the lines meet at E whatever the scale
		if (G.handle)
			PlaceAt(G.handle.get(), C, hRot);
		if (G.canopy)
			PlaceAt(G.canopy.get(), O, cRot);
		RE::NiUpdateData ud;
		G.root->Update(ud);
	}

	void Rank(RE::PlayerCharacter* pc)   // the clip for the phase (the loop and its twin)
	{
		auto& s = g_s;
		if (s.resave) {
			s.resave = false;
			s.rank = -2;   // (put back below)
			Gravity(pc, s.ph == Ph::kLift || s.ph == Ph::kOpen || s.ph == Ph::kGlide);
		}
		int want = -1;
		if (s.ph == Ph::kOpen || s.ph == Ph::kLift)
			want = kROpen;
		else if (s.ph == Ph::kGlide) {
			if (s.leanRank && g_cc.leanClips && !s.rising) {
				want = s.leanRank;   // a lean clip: back to its start before its end (no twin)
				if (s.rank == want && g_now - s.rankSince >= kTwinAt) {
					Grapple::ClipFix::Restart(pc);
					s.rankSince = g_now;
				}
			} else {
				want = s.rank == kRGlideB ? kRGlideB : kRGlide;
				if ((s.rank == kRGlide || s.rank == kRGlideB) && g_now - s.rankSince >= kTwinAt)
					want = s.rank == kRGlide ? kRGlideB : kRGlide;
			}
		}
		SetRank(pc, want);
	}

	// person's 'MT_JumpFall' at t 0.05 yet on OAR's 'Female' (the gender pack, priority 500, not interruptible) from then on - its generator never
	// let go, OAR never picked again - while 'MT_JumpFall.hkx' beside it had ChuteOpen): the net. Once the blends are over, a fall clip on
	// anything but ours: the fall state entered afresh - the other fall state now, the plain one kWrongBack later (the stuck generator out by
	// then: OAR picks again, with our rank on). At most kWrongTries times; nothing done when it is ours
	// the grapple session: the gender pack's Female submod not interruptible, an active node never picks again whatever the events): no tries -
	// the log only (the gender pack's fall clips moved to interruptible FemaleFall / MaleFall submods: OAR swaps on our rank itself)
	constexpr int    kWrongTries = 0;
	constexpr double kWrongFirst = 0.5, kWrongBack = 0.4, kWrongAgain = 0.5, kWrongUntil = 1.5;
	bool WrongFall(RE::PlayerCharacter* pc, std::string& a_what)
	{
		namespace CF = Grapple::ClipFix;
		if (!CF::tried) {   // (as CF::Log: OAR's Animations API, asked for once)
			CF::tried = true;
			auto* dll = GetModuleHandleA("OpenAnimationReplacer.dll");
			auto* req = dll ? reinterpret_cast<Cover::Request_t>(GetProcAddress(dll, "RequestPluginAPI_Animations")) : nullptr;
			if (req)
				CF::api = req(0, "HiddenBlade", Cover::OARVersion{ { 1, 2, 0, 0 } });
		}
		if (!CF::api)
			return false;
		bool wrong = false;
		CF::ForClips(pc, [&](RE::hkbClipGenerator* c) {
			if (wrong || !CF::IsFall(c))
				return;
			std::string sub;
			alignas(8) std::byte buf[sizeof(Cover::Info)]{};
			auto* info = reinterpret_cast<Cover::Info*>(buf);
			reinterpret_cast<Cover::GetInfo_t>((*reinterpret_cast<void***>(CF::api))[0])(CF::api, info, c);
			if (!info->subMod.empty())
				sub = info->subMod.c_str();
			std::destroy_at(info);
			if (sub.rfind("Chute", 0) != 0) {   // ours: "Chute: ..." (3rd and 1st person)
				wrong = true;
				a_what = fmt::format("'{}' t {:.2f} {}", c->name.c_str() ? c->name.c_str() : "?", c->localTime, sub.empty() ? "(no OAR submod)" : sub);
			}
		});
		return wrong;
	}

	void Begin(RE::PlayerCharacter* pc, Ph a_ph)
	{
		g_s.ph = a_ph;
		g_s.t0 = g_now;
	}

	// over (the models, the rank, the gravity, the guard, the left hand); a_loose: the canopy let go to drift off first
	void Finish(RE::PlayerCharacter* pc, const char* a_why)
	{
		auto& s = g_s;
		SKSE::log::info("chute: over - {} ({:.2f} s open)", a_why, s.opened > 0. ? g_now - s.opened : 0.);
		if (pc) {
			Gravity(pc, false);
			SetRank(pc, -1);
			HideLeft(pc, false);
		}
		WindOff();
		DropGfx();
		g_guard = 0;
		g_airOk = false;
		g_active = false;
		g_leanRx = 0.f;
		g_leanRy = 0.f;
		const double cool = s.coolUntil;
		s = {};
		s.coolUntil = cool;
	}

	void Loose(RE::PlayerCharacter* pc, const char* a_why)   // let go: the canopy drifts away (the player is someone else's now)
	{
		auto& s = g_s;
		if (s.ph == Ph::kIdle || s.ph == Ph::kLoose)
			return;
		SKSE::log::info("chute: let go - {}", a_why);
		g_leanRx = 0.f;
		g_leanRy = 0.f;
		Gravity(pc, false);
		SetRank(pc, -1);
		HideLeft(pc, false);
		WindOff();
		g_guard = 0;
		g_airOk = false;
		const bool right = RightHeld();   // 12-05 one-handed: it drifts off from the right fist
		s.oneHand = false;
		s.backAt = s.blendAt = -1.;
		RE::NiPoint3 C, A;
		if (!g_gfx.root || s.sxy < 0.2f || !Grapple::FistOf(pc, !right, C, &A)) {
			Finish(pc, a_why);
			return;
		}
		if (A.z < 0.f)
			A = A * -1.f;
		s.looseAt = C;
		s.looseUp = s.up;
		s.looseV = s.vh * 0.4f + RE::NiPoint3{ 0.f, 0.f, 60.f };
		Begin(pc, Ph::kLoose);
		Attach(pc, true);
	}

	void Stop(const char* a_why)   // main thread: the grapple fired, a kill ...
	{
		if (g_s.ph == Ph::kIdle)
			return;
		Loose(RE::PlayerCharacter::GetSingleton(), a_why);
	}

	// thread. Gliding: open and gliding (an updraft's rise too) - not opening, folding, landed, let go. OneHand(true) (the grapple fired from
	// it): the left hand off the bar - the bar and the canopy in the right fist alone (as they were in it), the grapple's g_active no reason to
	// let go, no air kill from it, LT + RT no fold; the rest (the descent, the drift, the lean, the guard) as ever. OneHand(false) (no hold /
	// over before the pull - with g_active false in the same call): both again once the left fist is back on it. The pull: Stop (let go)
	bool Gliding() { return g_s.ph == Ph::kGlide; }

	void OneHand(bool a_on)
	{
		auto& s = g_s;
		if (a_on) {
			if (s.ph != Ph::kGlide || s.oneHand)
				return;
			s.oneHand = true;
			s.backAt = s.blendAt = -1.;
			g_airOk = false;
			SKSE::log::info("chute: one-handed - the grapple fired from it (the bar in the right fist{})", s.rOk ? ", kept as it was" : "");
		} else {
			if (!s.oneHand)
				return;
			s.oneHand = false;
			s.backAt = g_now;
			s.blendAt = -1.;
			s.bC = s.rC;
			s.bA = s.rA;
			SKSE::log::info("chute: one-handed no more (the grapple over before its pull) - both hands again once the left is back on the bar");
		}
	}

	void PreSave()   // no rank / gravity of ours in a save; on again next frame
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc || g_s.ph == Ph::kIdle)
			return;
		if (g_fac && g_s.rank > 0)
			pc->AddToFaction(g_fac, -1);
		Gravity(pc, false);
		g_s.rank = -1;
		g_s.resave = true;
	}

	void Reset()   // a game loading / a new one
	{
		FxStop();   // 11-26 g the column of air off the player (the message is the main thread's, the 3D still alive)
		HideLeft(nullptr, false);
		WindOff(true);
		DropGfx();
		g_guard = 0;
		g_airOk = false;
		g_active = false;
		g_s = {};
	}

	bool WeaponBlocks(RE::PlayerCharacter* pc)   // two hands on a drawn weapon (a two-hander, a bow, a crossbow, a staff)
	{
		if (!pc->AsActorState()->IsWeaponDrawn())
			return false;
		auto* w = pc->GetEquippedObject(false);
		if (!w || !w->Is(RE::FormType::Weapon))
			return false;
		auto* weap = w->As<RE::TESObjectWEAP>();
		return weap->IsTwoHandedSword() || weap->IsTwoHandedAxe() || weap->IsBow() || weap->IsCrossbow() || weap->IsStaff();
	}

	bool Blocked(RE::PlayerCharacter* pc, const char*& a_why)
	{
		auto* as = pc->AsActorState();
		if (pc->IsDead() || pc->IsOnMount() || as->IsSwimming() || pc->IsInRagdollState() || pc->IsInKillMove())
			a_why = "now";
		else if (g_killActive || g_airBusy || g_airRun.state != 0)
			a_why = "a kill";
		else if (Grapple::g_active.load())
			a_why = "the grapple";
		else if (as->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
			a_why = "sitting";
		else
			return false;
		return true;
	}

	void Open(RE::PlayerCharacter* pc, bool a_up, float a_riseTo, float a_vz)
	{
		auto& s = g_s;
		s.vz = a_vz;   // eased from here to the descent (or the updraft's rise)
		s.flapped = a_up;   // (the updraft's flap is played at its start)
		s.puff = !a_up;     // 11-26 f opened in the air: held up a moment first
		s.leanRank = 0;
		s.opened = g_now;
		s.rising = a_up;
		s.riseTo = a_riseTo;
		s.sxy = 0.f;
		s.sz = 0.f;
		s.up = { 0.f, 0.f, 1.f };
		s.yaw = pc->GetAngleZ();
		s.ground = 0;
		Begin(pc, Ph::kOpen);
		g_active = true;
		g_seen = 0;
		g_dropped = 0;
		{   // in the fall state already (the graph's jump state on, falling): its own JumpFall again would be a re-entry - dropped
			bool inJump = false;
			pc->GetGraphVariableBool("bInJumpState", inJump);
			g_fallIn = !a_up && inJump && s.vz < 0.f;
		}
		g_guard = 2;
		if (Leap::g_st.active)
			Leap::End(pc, false, "the parachute opened");
		Gravity(pc, true);
		HideLeft(pc, true);
		Attach(pc, false);
		Rank(pc);
		if (!a_up) {
			// 11-26 f (the grapple session: OAR picks a replacement when the fall's clip node becomes active - a node already playing
			// another pack's non-interruptible submod, e.g. the gender pack's 'Female', keeps it whatever the rank; the 12:45 probe had the
			// directional fall generator on 'Female' beside ChuteOpen): the fall state entered afresh - JumpFallDirectional now (a real
			// transition from state 2), JumpFall the next frame (back from 3): one of them makes the nodes active again with rank 1 set
			g_ownFall = true;
			pc->NotifyAnimationGraph("JumpFallDirectional");
			pc->NotifyAnimationGraph("JumpFall");   // 11-26 g the same frame (0.03 s apart: a frame of the other state showed)
			g_ownFall = false;
		}
		PlayMe(pc, g_sndCloth, g_cc.openVol, "cloth up");
		s.probe1 = g_now + 0.05;   // 11-26 g what plays just after (the test: a frame's flash at the start)
		s.probe2 = g_now + 0.15;
		s.wrongAt = g_now + kWrongFirst;   // 12-05 the net (WrongFall)
		s.wrongTries = 0;
		RE::NiPoint3 C, A;
		SKSE::log::info("chute: opened{} ({:.0f} above the ground, falling {:.0f}/s){}", a_up ? " - the updraft" : "", Ground(pc, pc->GetPosition()), -s.vz,
			Grapple::FistOf(pc, true, C, &A) ? "" : " - no fist found");
	}

	void Fold(RE::PlayerCharacter* pc)
	{
		g_leanRx = 0.f;
		g_leanRy = 0.f;
		SKSE::log::info("chute: folded in the air ({:.0f} above the ground)", Ground(pc, pc->GetPosition()));
		Gravity(pc, false);
		SetRank(pc, -1);
		g_guard = 0;
		g_airOk = false;
		ResetFall(pc, pc->GetPositionZ());   // the fall counted from here
		PlayMe(pc, g_sndFold, 0.8f, "fold");
		WindOff();
		Begin(pc, Ph::kFold);
	}

	void OnAsk(RE::PlayerCharacter* pc)
	{
		auto& s = g_s;
		if (s.ph == Ph::kOpen || s.ph == Ph::kGlide) {
			if (s.oneHand) {   // 12-05 the grapple's out from it: no fold now
				SKSE::log::info("chute: LT + RT - one-handed (the grapple's out): not folded");
				return;
			}
			Fold(pc);
			return;
		}
		if (s.ph != Ph::kIdle)
			return;
		Look();
		const char* why = nullptr;
		if (!Earned()) {
			RE::PlaySound("UIMenuCancel");
			SKSE::log::info("chute: locked ({} recruit(s))", g_bhRecruits.load());
			return;
		}
		if (!g_item || g_owned.load() <= 0) {
			PlayerNote(HbTr("chute_none", "No parachute on you"));
			return;
		}
		if (Blocked(pc, why)) {
			MinorNote(HbTr("chute_not_now", "The parachute cannot be used now"));
			SKSE::log::info("chute: not now ({})", why);
			return;
		}
		if (WeaponBlocks(pc)) {
			PlayerNote(HbTr("chute_two_hand", "No parachute with a two-handed weapon or a bow"));
			return;
		}
		if (Leap::HasMark(pc) && !Leap::g_st.active) {   // the quest's own leap (the platform's)
			MinorNote(HbTr("chute_leap", "No parachute during a leap of faith"));
			return;
		}
		const auto p = pc->GetPosition();
		if (pc->IsInMidair()) {
			const float h = Ground(pc, p);
			if (h < g_cc.minHeight) {
				MinorNote(HbTr("chute_too_low", "Too close to the ground to open the parachute"));
				SKSE::log::info("chute: {:.0f} above the ground - fMinHeight {:.0f}", h, g_cc.minHeight);
				return;
			}
			float vz = 0.f;
			if (auto* cc = pc->GetCharController()) {
				RE::hkVector4 hv;
				cc->GetLinearVelocityImpl(hv);
				float vf[4];
				_mm_storeu_ps(vf, hv.quad);
				vz = vf[2] / RE::bhkWorld::GetWorldScale();
				s.vh = { vf[0] / RE::bhkWorld::GetWorldScale(), vf[1] / RE::bhkWorld::GetWorldScale(), 0.f };
			}
			Open(pc, false, 0.f, vz);
			return;
		}
		// on the ground: the updraft
		if (!g_cc.updraft || !g_upGlob || g_upGlob->value < 1.f) {
			PlayerNote(HbTr("chute_no_updraft", "The updraft is not learnt yet"));
			return;
		}
		if (g_now < s.coolUntil) {
			MinorNote(HbTr("chute_updraft_wait", "The updraft is not ready yet"));
			SKSE::log::info("chute: the updraft ready in {:.1f} s", s.coolUntil - g_now);
			return;
		}
		// lookout saw a lip 247-336 over the head there at the same time: a ledge out of sight overhead). Refused now only right under
		// something (kRoomMin); less room = a lower updraft (it rises to under it, the rise also stops at a roof on the way)
		RE::NiPoint3       hit;
		const RE::NiPoint3 head = p + RE::NiPoint3{ 0.f, 0.f, 120.f };
		float              room = g_cc.upHeight + 200.f;
		if (RayHit(pc, head, head + RE::NiPoint3{ 0.f, 0.f, g_cc.upHeight + 200.f }, hit))
			room = std::max(0.f, hit.z - head.z);
		if (room < kRoomMin) {
			PlayerNote(HbTr("chute_overhead", "Something overhead: no updraft here"));
			SKSE::log::info("chute: the updraft - {:.0f} clear over the head (under {:.0f}: refused)", room, kRoomMin);
			return;
		}
		if (g_cc.needBomb) {
			int bombs = 0;
			if (g_bomb) {
				auto inv = pc->GetInventoryCounts([](RE::TESBoundObject& o) { return &o == g_bomb; });
				for (auto& [o, c] : inv)
					bombs += c;
			}
			if (bombs <= 0) {
				PlayerNote(HbTr("chute_need_bomb", "A hot-air bomb is needed to take off from the ground (made at the forge)"));
				SKSE::log::info("chute: the updraft - no hot-air bomb{}", g_bomb ? "" : " (no 0xE28 in HiddenBlade.esp)");
				return;
			}
			pc->RemoveItem(g_bomb, 1, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
			SKSE::log::info("chute: the updraft - a hot-air bomb used ({} left)", bombs - 1);
		}
		FxStart(pc, p);
		s.coolUntil = g_now + g_cc.upCool;
		s.liftZ = p.z;
		s.liftXY = p;
		s.vh = {};
		s.vz = g_cc.upSpeed;
		s.yaw = pc->GetAngleZ();
		s.riseTo = p.z + std::min(g_cc.upHeight, room + 120.f - 80.f);
		Begin(pc, Ph::kLift);
		g_active = true;
		g_seen = 0;
		g_dropped = 0;
		g_fallIn = false;
		g_guard = 1;
		g_wantJump = true;   // the game's jump (ThrowDispatch): off the ground as any jump
		if (g_dust)
			pc->PlaceObjectAtMe(g_dust, false);
		PlayMe(pc, g_sndGust, 1.f, "updraft gust");
		SKSE::log::info("chute: the updraft - up to {:.0f} above ({:.0f} clear)", s.riseTo - p.z, room);
	}

	void Tick(RE::PlayerCharacter* pc, float a_dt)
	{
		auto& s = g_s;
		if (!pc)
			return;
		Look();
		{   // what the player owns (the HUD and the asks): twice a second
			static double at = -1.;
			if (g_now - at > 0.5) {
				at = g_now;
				int n = 0;
				if (g_item) {
					auto inv = pc->GetInventoryCounts([](RE::TESBoundObject& o) { return &o == g_item; });
					for (auto& [o, c] : inv)
						n += c;
				}
				g_owned = n;
			}
		}
		if (g_ask.exchange(false) && g_cc.on)
			OnAsk(pc);
		FxTick();   // 11-26 g the hot-air bomb's column (outlives the parachute's own phases)
		if (s.ph == Ph::kIdle)
			return;
		for (double* pr : { &s.probe1, &s.probe2 })
			if (*pr > 0. && g_now >= *pr) {
				*pr = -1.;
				if (g_cc.logGraph)
					Grapple::ClipFix::Log(pc, "chute opening", g_now - s.opened);
			}
		if (s.reenterAt > 0. && g_now >= s.reenterAt) {   // 11-26 f the fall state's fresh entry, its second half (Open)
			s.reenterAt = -1.;
			if (s.ph == Ph::kOpen || s.ph == Ph::kGlide) {
				g_ownFall = true;
				pc->NotifyAnimationGraph("JumpFall");
				g_ownFall = false;
			}
		}
		// 12-05 the net: a fall clip not ours once the opening's blends are over (WrongFall) - the other fall state now, the plain one (JumpFall,
		// reenterAt above) kWrongBack later; looked at until kWrongUntil after the opening / the last try (not one-handed: the grapple's)
		if (s.wrongAt > 0. && g_now >= s.wrongAt && s.reenterAt < 0.) {
			s.wrongAt = -1.;
			std::string what;
			if ((s.ph == Ph::kOpen || s.ph == Ph::kGlide) && !s.oneHand) {
				if (WrongFall(pc, what)) {
					if (s.wrongTries < kWrongTries) {
						++s.wrongTries;
						SKSE::log::info("chute: {:.2f} s open, a fall clip not ours ({}) - the fall state entered afresh (try {} of {})", g_now - s.opened, what, s.wrongTries,
							kWrongTries);
						g_ownFall = true;
						pc->NotifyAnimationGraph("JumpFallDirectional");
						g_ownFall = false;
						s.reenterAt = g_now + kWrongBack;
						s.wrongAt = s.reenterAt + kWrongAgain;
					} else
						SKSE::log::info("chute: {:.2f} s open, a fall clip not ours ({}){} - left as it is (a non-interruptible OAR submod on the fall slot?)",
							g_now - s.opened, what, s.wrongTries > 0 ? fmt::format(" after {} tries", s.wrongTries) : std::string());
				} else if (g_now - s.opened < kWrongUntil + (kWrongBack + kWrongAgain) * s.wrongTries)
					s.wrongAt = g_now + kWrongAgain;
				else if (s.wrongTries > 0)
					SKSE::log::info("chute: the fall clip ours again after {} tr{}", s.wrongTries, s.wrongTries == 1 ? "y" : "ies");
			}
		}
		const float dt = std::clamp(a_dt, 0.f, 0.1f);
		auto*       cc = pc->GetCharController();
		const auto  p = pc->GetPosition();
		auto*       as = pc->AsActorState();
		// someone else's now: let it go (an air kill leaping from it, the grapple, a stagger / a ragdoll, the water, a ride, death)
		if (s.ph != Ph::kLoose && s.ph != Ph::kFold && s.ph != Ph::kLand) {
			const char* why = nullptr;
			if (!g_cc.on)
				why = "switched off";
			else if (g_killActive || g_airBusy || g_airRun.state != 0)
				why = "a kill";
			else if (Grapple::g_active.load() && !s.oneHand)   // (12-05 one-handed: the grapple fired from it, the right hand keeps it)
				why = "the grapple";
			else if (as->IsSwimming())
				why = "the water";
			else if (pc->IsDead() || pc->IsOnMount() || pc->IsInRagdollState() || pc->IsInKillMove())
				why = "dead / riding / ragdoll / killmove";
			else if (as->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
				why = "furniture";
			if (why) {
				Loose(pc, why);
				return;
			}
		}
		if (!cc) {
			Finish(pc, "no character controller");
			return;
		}
		const float sc = RE::bhkWorld::GetWorldScale();
		RE::hkVector4 hv;
		cc->GetLinearVelocityImpl(hv);
		float vf[4];
		_mm_storeu_ps(vf, hv.quad);
		const RE::NiPoint3 vNow{ vf[0] / sc, vf[1] / sc, vf[2] / sc };
		const bool onGround = cc->context.currentState == RE::hkpCharacterStateType::kOnGround || !pc->IsInMidair();
		auto* cam = RE::PlayerCamera::GetSingleton();
		const bool fp = cam && cam->IsInFirstPerson();
		const float since = static_cast<float>(g_now - s.t0);
		// the way the body faces / drifts (the air kill's cone: AirFrom)
		const RE::NiPoint3 fwd{ std::sin(s.yaw), std::cos(s.yaw), 0.f };
		g_fx = fwd.x;
		g_fy = fwd.y;
		g_far = Ground(pc, p) > 60.f;

		switch (s.ph) {
		case Ph::kLift:
			{   // 11-26 e the game's own jump asked for (g_wantJump): once it has the player off the ground (the controller in the air / jumping,
				// rising) the updraft takes it on; not off within kLiftWait (a jump the game would not do: over-encumbered, ...) - called off
				HoldFall(pc, p.z);
				const bool up = !onGround && (pc->IsInMidair() || vNow.z > 50.f);
				if (up && since > 0.03f) {
					pc->NotifyAnimationGraph("JumpFall");   // (g_guard 1: a fall event goes through)
					Open(pc, true, s.riseTo, std::max(vNow.z, 0.f));
					g_fallIn = true;   // ours just went in
					PlayMe(pc, g_sndOpen, g_cc.openVol, "the canopy (updraft)");
					g_guard = 1;   // a moment more: the fall state just entered
					SKSE::log::info("chute: the updraft - off the ground by the jump after {:.2f} s ({:.0f}/s up)", since, vNow.z);
				} else if (since > kLiftWait) {
					MinorNote(HbTr("chute_no_takeoff", "No take-off: the updraft did not rise"));
					SKSE::log::info("chute: the updraft - the jump did not leave the ground in {:.1f} s (on the ground {}, {:.0f}/s) - called off", kLiftWait,
						onGround, vNow.z);
					s.coolUntil = g_now + 0.5;
					Finish(pc, "the updraft's jump did not take off");
					return;
				}
			}
			break;
		case Ph::kOpen:
		case Ph::kGlide:
			{
				const float ot = static_cast<float>(g_now - s.opened);
				if (s.ph == Ph::kOpen) {
					// the lines out first, then the canopy spreads with a little overshoot
					const float u = std::clamp(ot / g_cc.openTime, 0.f, 1.f);
					const float uz = std::clamp(u / 0.55f, 0.f, 1.f);
					s.sz = 0.1f + 0.9f * uz * uz * (3.f - 2.f * uz);
					const float x = std::clamp((u - 0.25f) / 0.75f, 0.f, 1.f);
					s.sxy = x <= 0.f ? 0.06f : 0.06f + 0.94f * (1.f - std::exp(-5.f * x) * std::cos(8.f * x));
					if (!s.flapped && ot >= g_cc.openTime * 0.5f) {
						s.flapped = true;
						PlayMe(pc, g_sndOpen, g_cc.openVol, "the canopy");   // the canopy catches the air
						if (g_sndWhoosh)
							PlayMe(pc, g_sndWhoosh, g_cc.openVol * 0.7f, "the canopy's whoosh");
					}
					if (u >= 1.f) {
						s.sxy = s.sz = 1.f;
						Begin(pc, Ph::kGlide);
						WindOn(pc);
					}
				}
				if (since > 0.35f || s.ph == Ph::kGlide)
					g_guard = 2;
				g_airOk = ot > 0.25f && !s.rising && !s.oneHand;   // (12-05 one-handed: the grapple's out)
				// 11-26 e the stick in the body's own frame (3rd person: no turn to the stick's way - its left / right turns it slowly; 1st person:
				// the view is the body's way, the mouse / right stick turns it): forward / back drifts that way, left / right sideways (fSideDrift)
				// and the body leans toward the stick (Lean, the pose pass); none: on forward, slowly
				auto*              ctl = RE::PlayerControls::GetSingleton();
				const RE::NiPoint2 mv = ctl ? ctl->data.moveInputVec : RE::NiPoint2{};
				const float        mlen = std::min(1.f, std::hypot(mv.x, mv.y));
				const float        sx = mlen > 0.15f ? std::clamp(mv.x, -1.f, 1.f) : 0.f, sy = mlen > 0.15f ? std::clamp(mv.y, -1.f, 1.f) : 0.f;
				// right stick (the view) turns: the body to where the 3rd-person view looks, at fGlideTurnRate, the free view's offset down as
				// much (the view stays put while the body comes round); a view locked to the body: the game's own turn
				if (fp)
					s.yaw = pc->GetAngleZ();
				else {
					auto* tps = cam && cam->currentState && cam->currentState->id == RE::CameraState::kThirdPerson ?
					                skyrim_cast<RE::ThirdPersonState*>(cam->currentState.get()) : nullptr;
					if (tps && tps->freeRotationEnabled) {
						float d = tps->freeRotation.x;
						while (d > 3.14159265f)
							d -= 6.2831853f;
						while (d < -3.14159265f)
							d += 6.2831853f;
						const float maxT = g_cc.glideTurn * 0.0174532925f * dt;
						const float step = std::clamp(d, -maxT, maxT);
						s.yaw += step;
						tps->freeRotation.x -= step;
						pc->SetHeading(s.yaw);
					} else {   // the view locked behind: whatever the game turns the body to, followed as slowly
						float d = pc->GetAngleZ() - s.yaw;
						while (d > 3.14159265f)
							d -= 6.2831853f;
						while (d < -3.14159265f)
							d += 6.2831853f;
						const float maxT = g_cc.glideTurn * 0.0174532925f * dt;
						s.yaw += std::clamp(d, -maxT, maxT);
						pc->SetHeading(s.yaw);
					}
				}
				const RE::NiPoint3 bf{ std::sin(s.yaw), std::cos(s.yaw), 0.f };
				const RE::NiPoint3 br{ bf.y, -bf.x, 0.f };
				RE::NiPoint3       want = mlen > 0.15f ? bf * (sy * g_cc.drift) + br * (sx * g_cc.drift * g_cc.sideDrift) : bf * g_cc.idleDrift;
				if (s.ph == Ph::kOpen && !s.rising)
					want = want * 0.3f;   // the canopy only opening
				auto        d = want - s.vh;
				const float dl = d.Length(), maxd = g_cc.accel * dt;
				if (dl > maxd)
					d = d * (maxd / dl);
				s.vh = s.vh + d;
				{   // 11-26 f the lean clip: the stick's stronger way past 0.5, kept while that way stays past 0.3
					const float ax = std::abs(sx), ay = std::abs(sy);
					const auto  rankOf = [&](bool a_x) { return a_x ? (sx < 0.f ? kRLeanL : kRLeanR) : (sy > 0.f ? kRLeanF : kRLeanB); };
					int lr = s.leanRank;
					const bool keep = (lr == kRLeanL && sx < -0.3f) || (lr == kRLeanR && sx > 0.3f) || (lr == kRLeanF && sy > 0.3f) || (lr == kRLeanB && sy < -0.3f);
					if (!keep)
						lr = std::max(ax, ay) > 0.5f ? rankOf(ax >= ay) : 0;
					s.leanRank = s.ph == Ph::kGlide ? lr : 0;
				}
				{   // the lean toward the stick, eased (none while it opens / rises)
					const float k = std::min(1.f, dt / g_cc.leanTime);
					const float on = s.ph == Ph::kGlide && !s.rising ? 1.f : 0.f;
					const float L = g_cc.lean * 0.0174532925f * on;
					s.leanX += (sx * L - s.leanX) * k;
					s.leanY += (sy * L - s.leanY) * k;
					g_leanRx = s.leanX;
					g_leanRy = s.leanY;
				}
				// down at fDescentSpeed (eased from the fall's speed while it opens); an updraft carries it up to riseTo first
				float wantZ = -g_cc.descent, rate = 400.f;   // easing down to it; braking from a faster fall (below) is quicker
				if (s.rising) {
					RE::NiPoint3 hit;
					const bool roof = static_cast<int>(g_now * 10.) % 2 == 0 &&
					                  RayHit(pc, p + RE::NiPoint3{ 0.f, 0.f, 130.f }, p + RE::NiPoint3{ 0.f, 0.f, 330.f }, hit);
					if (p.z >= s.riseTo - 60.f || roof || g_now - s.opened > 4.) {
						s.rising = false;
						SKSE::log::info("chute: the updraft over ({:.0f} up{})", p.z - s.liftZ, roof ? ", a roof" : "");
					} else {
						wantZ = g_cc.upSpeed * std::clamp((s.riseTo - p.z) / 250.f, 0.25f, 1.f);
						rate = 3000.f;
					}
				}
				if (s.puff && !s.rising && ot < g_cc.openHoldTime) {
					wantZ = -g_cc.openHold;   // 11-26 f the canopy catches the air: held up a moment (never rising)
					rate = 2400.f;
				} else if (s.vz < wantZ && !s.rising)
					rate = 1800.f;   // the canopy brakes a fast fall hard (~2.6 g)
				const float dz = wantZ - s.vz;
				s.vz += std::clamp(dz, -rate * dt, rate * dt);
				Gravity(pc, true);
				cc->SetLinearVelocityImpl(RE::hkVector4(s.vh.x * sc, s.vh.y * sc, s.vz * sc, 0.f));
				HoldFall(pc, p.z);
				// landed: the controller on the ground two frames in a row (not while an updraft still lifts it off)
				if (onGround && !(s.rising && g_now - s.opened < 0.5))
					++s.ground;
				else
					s.ground = 0;
				if (s.ground >= 2) {
					SKSE::log::info("chute: landed ({:.2f} s open, falling {:.0f}/s)", g_now - s.opened, -vNow.z);
					g_leanRx = 0.f;
					g_leanRy = 0.f;
					Gravity(pc, false);
					SetRank(pc, -1);
					g_guard = 0;
					g_airOk = false;
					g_active = false;
					ResetFall(pc, p.z);
					WindOff();
					PlayMe(pc, g_sndFold, 0.8f, "fold (landed)");
					Begin(pc, Ph::kLand);
				}
				// 11-26 the net: the graph gone into a landing clip (the engine's JumpLand reaches it without NotifyAnimationGraph - the grapple
				// session's probe) while the ground is far below: back into the fall (JumpFall, ours past the guard), at most every 0.25 s
				if (g_cc.refall && g_far.load()) {
					bool landing = false;
					Grapple::ClipFix::ForClips(pc, [&](RE::hkbClipGenerator* c) {
						const char* a = c->animationName.c_str();
						if (!a || landing)
							return;
						std::string n(a);
						for (auto& ch : n)
							ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
						landing = n.find("jumpland") != std::string::npos;
					});
					static double refallAt = -1.;
					static int    refalls = 0;
					if (landing && g_now - refallAt > 0.25) {
						refallAt = g_now;
						g_ownFall = true;
						pc->NotifyAnimationGraph("JumpFall");
						g_ownFall = false;
						if (refalls++ < 40)
							SKSE::log::info("chute: the graph in a landing clip {:.0f} above the ground ({:.2f} s open) - JumpFall again", Ground(pc, p),
								g_now - s.opened);
						if (g_cc.logGraph)
							Grapple::ClipFix::Log(pc, "chute landing clip", g_now - s.opened);
					}
				}
				if (g_cc.logGraph && static_cast<int>((g_now - s.opened) * 2.) != static_cast<int>((g_now - s.opened - dt) * 2.))
					Grapple::ClipFix::Log(pc, "chute", g_now - s.opened);   // every 0.5 s: the clips playing, OAR's submod
				if (g_now - s.logAt > 1.) {   // what the controller really does with ours (the log)
					s.logAt = g_now;
					float moved = 0.f;
					if (s.lastAt > 0. && g_now - s.lastAt > 0.01)
						moved = (p.z - s.lastP.z) / static_cast<float>(g_now - s.lastAt);
					SKSE::log::info("chute: {} - set z {:.0f}/s, the controller {:.0f}/s, moved {:.0f}/s; drift {:.0f}/s; {:.0f} above the ground{}",
						PhName(s.ph), s.vz, vNow.z, moved, s.vh.Length(), Ground(pc, p), s.rising ? " (rising)" : "");
					s.lastP = p;
					s.lastAt = g_now;
				}
			}
			break;
		case Ph::kFold:
			{
				const float u = std::clamp(since / kFoldTime, 0.f, 1.f);
				s.sxy = std::max(0.02f, 1.f - u * 1.1f);
				s.sz = std::max(0.05f, 1.f - u);
				if (u >= 1.f) {
					Finish(pc, "folded");
					return;
				}
			}
			break;
		case Ph::kLand:
			{
				const float u = std::clamp(since / kLandTime, 0.f, 1.f);
				s.sz = 1.f - 0.65f * u;
				s.sxy = 1.f - 0.5f * u;
				ResetFall(pc, p.z);
				if (u >= 1.f) {
					Finish(pc, "landed");
					return;
				}
			}
			break;
		case Ph::kLoose:
			if (g_now - s.t0 >= kLooseTime) {
				Finish(pc, "let go, drifted off");
				return;
			}
			break;
		default:
			break;
		}
		if (s.ph != Ph::kLoose && s.ph != Ph::kIdle && g_gfx.root && (g_gfx.fp != fp || g_gfx.right != RightHeld()))
			Attach(pc, false);   // the view changed: the other skeleton's hand (12-05 or one-handed / both again: the other hand)
		Rank(pc);
		Draw(pc, dt);
	}
}
