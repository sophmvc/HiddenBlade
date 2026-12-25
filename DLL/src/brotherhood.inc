	// LT + Y: a recruit appears unseen, kills the enemy nearest the player in the crosshair's direction (from the air when there is room, 70%),
	// fights, and vanishes once the fight is over. Held 1 s: the arrow storm, every enemy in view dies. A three-slot gauge above the item icon:
	// 24 game hours to fill, 1/20 of the whole gauge per enemy the player kills. HiddenBlade.esp 0xA00-0xA3D (build.py), the left arm's call
	// (a fist by the head) is summon_pose.inc laid over the body like the flick. Members (HB_BrotherhoodMemberFaction, the interface for later):
	// called first, sent back home afterwards, never deleted.
#include "summon_pose.inc"

	namespace bh
	{
		constexpr RE::FormID kChargeID = 0xA00, kLastDayID = 0xA01, kKwID = 0xA02, kFactionID = 0xA03, kMemberFactionID = 0xA04;
		constexpr RE::FormID kRecruitID = 0xA0E, kRecruitShroudedID = 0xA0F, kStormBowID = 0xA1F, kStormAmmo0 = 0xA20;
		constexpr int        kStormAmmoCount = 14;
		constexpr RE::FormID kStormLethalID = 0xA1E;   // 11-14: the bow of the arrows at the bodies (300 damage; the DLL adds the rest on the hit)
		constexpr int        kStormRetries = 1;        // arrows sent again at one still alive (none hit it), then it is killed (11-24: was 3, then left alive)
		constexpr RE::FormID kSLAnimating = 0xE50F, kSLForbidden = 0x49068;
		constexpr RE::FormID kShimmerID = 0x000E5C;                           // Skyrim.esm InvisFXShaderNightingale: the shimmer as one comes / goes
		constexpr float      kStormSpeed = 4200.f;                            // build.py storm_proj

		struct Cfg
		{
			bool  enable = true;
			float hoursToFull = 24.f;   // fHoursToFull
			float perKill = 0.15f;      // fPerKill: of one slot (the whole gauge's 1/20)
			float holdTime = 1.0f;      // fHoldTime: LT + Y held this long: the storm
			int   maxRecruits = 3;      // iMaxRecruits
			float cone = 25.f, range = 3000.f;
			float airChance = 0.7f, airDrop = 300.f;
			float healthMult = 0.8f, damageMult = 1.f;
			float leaveDelay = 3.f, leash = 4000.f, maxLife = 180.f;
			float leaveRadius = 1000.f;
			int   memberMode = 1;       // 0 never, 1 first, 2 only
			float stormRange = 4000.f;
			int   stormMax = 30, stormArrows = 150;
			float stormSky = 2000.f;
			float stormSpread = 1000.f;
			float stormIndoorHeight = 800.f;   // fStormIndoorHeight (11-14): inside, the headroom straight up the storm needs (Blackreach: thousands)
			bool  gauge = true;         // bGauge
			float offsetY = 105.f;
			int   key = 0;              // keyboard: tap / hold, no LT
			int   padButton = 279;      // iPadButton (3.0.1): the gamepad's, with LT held (Y)
			bool  forceShrouded = false;   // bForceShrouded: the vanilla shrouded look even with the AC meshes there (the release's look)
			float sceneRadius = 4000.f;    // fSceneRadius (11-19): a member loaded this near outside (or in the same interior) is 'here' - not called
			bool  contractModItems = false;   // bContractModItems (11-19): contract rewards from any plugin, not only the official masters
			std::string contractSkip;          // sContractSkipPlugins (12-11): more plugins (globs, comma separated) whose items never come back
			std::string contractSkipNames;     // sContractSkipNames (12-11): items whose name holds one of these (comma separated)
			float supplyMult = 1.f;           // fContractSupplyMult: the blade supplies a contract brings home
		} cfg;

		RE::TESGlobal*         g_charge = nullptr;
		RE::TESGlobal*         g_lastDay = nullptr;
		RE::BGSKeyword*        g_kwRecruit = nullptr;
		RE::TESFaction*        g_faction = nullptr;
		RE::TESFaction*        g_memberFaction = nullptr;
		RE::TESFaction*        g_slAnimating = nullptr;
		RE::TESFaction*        g_slForbidden = nullptr;
		RE::TESNPC*            g_base = nullptr;
		RE::TESObjectWEAP*     g_stormBow = nullptr;
		RE::TESAmmo*           g_stormAmmo[kStormAmmoCount] = {};
		int                    g_stormAmmoN = 0;
		RE::TESEffectShader*   g_shimmer = nullptr;
		bool                   g_acAssets = false;
		bool                   g_ready = false;

		// ---- input (BhPad, before ThrowFilter) and the requests it leaves for the frame
		bool              g_held = false;     // our Y (or key) is down and taken
		bool              g_kbHeld = false;   // ... from the keyboard key (no LT)
		bool              g_used = false;     // this hold already did something (or was called off)
		bool              g_stormed = false;  // ... the storm (the gauge's line stays full till the release)
		double            g_downAt = 0.;
		std::atomic<bool> g_reqSummon{ false };

		// ---- the HUD
		double g_shakeAt = -1e9, g_changedAt = -1e9, g_flashAt = -1e9;
		int    g_flashSlot = -1;

		// ---- the call (the left arm): started on the main thread, posed by the UpdateAnimation pass
		std::atomic<double> g_poseAt{ -1e9 };

		enum State
		{
			kSpawn,   // placed, invisible, waiting for its 3D
			kFall,    // the air kill: the drop onto the hang point
			kArm,     // markers on, the killmove asked for
			kKill,    // in the killmove
			kFight,
			kLeave
		};
		struct Recruit
		{
			RE::ActorHandle self, target;
			bool            member = false;
			RE::NiPoint3    homePos, homeRot;
			RE::FormID      homeCell = 0, homeWorld = 0;
			int             st = kSpawn;
			double          born = 0., stAt = 0., armAt = 0., nextTry = 0., sureAt = -1., lastFight = -1., nextScan = 0.;
			bool            air = false, noKill = false, visible = false, stabbed = false, retracted = false, guarded = false, kitMarked = false;
			int             type = kBack, kit = kKitNone, tries = 0;
			RE::NiPoint3    spot, S, Q;   // the ground spot / the air kill's drop start and hang point
			float           heading = 0.f;
			double          dur = 0.4;
			float           stabAt = 0.f, retractAt = 0.f, length = 0.f;
			float           alpha = 0.f;
			bool            slForbiddenAdded = false;
			bool            slReadd = false;            // 11-21: taken out for a save (BhPreSave), in again next frame
			bool            ownedCharge = true;   // a slot was paid for it: given back if it never shows
			bool            keep = false;         // 11-17 a quest's own NPC (QuestSummon akWho / QuestKill): handed back where it is, never sent home
			bool            questKill = false;    // 11-17 QuestKill: HB_QuestKillDone when it is handed back
			bool            stabbed2 = false;     // a set's second stab (its sound)
			RE::Actor*      guardA = nullptr;     // what went into the kill guard (raw: taken out by these, whatever the handles say)
			RE::Actor*      guardT = nullptr;
			std::string     why;
			// 11-12 evening: the air kill's reference spot (the victim's own, as the player's air kill: the clip lifts the body 152 off it)
			RE::NiPoint3    R;
			RE::NiPoint3    pinFrom;          // the victim as the killmove started (drawn onto its paired spot from there)
			float           pinFromYaw = 0.f;
			// measured spot in the plain backstab - put back every frame, the two fought. Its own offset learned once (killer's frame)
			bool            pinAdjSet = false;
			float           pinAdjX = 0.f, pinAdjY = 0.f;
			int             putBacks = 0;
			// 11-19 a member while called (brotherhood_members.inc): essential, the level buff, lent robe / bracer / sword
			bool            dressed = false, madeEssential = false, downed = false, deferHome = false;
			int             buffLevel = 0;
			std::vector<RE::TESBoundObject*> lent;
			std::vector<RE::TESObjectARMO*>  wornBefore;
			// the body watched for a jump between two frames (the log says where it hitched)
			bool            sinkOn = false;
			const char*     endTag = nullptr;
			bool            hasBody = false;
			RE::NiPoint3    lastBody;
			// MoveTo), and FSMP is told to reset its cloth there (SmpReset), or the cape and skirt stay behind and are pulled across
			bool            hasPos = false;
			RE::NiPoint3    lastPos;
			double          smpAgainAt = -1.;
			// the recruit and its victim off characters for the kill (the player's bKillNoCharCollision): what their controllers had, put back after
			struct NoChar
			{
				RE::ActorHandle who;
				bool            on = false, hadNoChar = false, hadNotPush = false;
			} ncA, ncT;
		};
		std::vector<Recruit> g_recruits;   // main thread
		// 11-17 Ezio's third quest: Summon() for a script - no slot paid, no bracer / Busy / switch / three-recruit test, akWho as the
		// recruit (kept). Set only around that one Summon() call (main thread)
		struct QuestReq
		{
			bool       on = false, kill = false;
			RE::Actor* who = nullptr;
			// no ledge / air kill, and the ground kill's run in starts where akFrom stands (akWho waits there), not at a spot it was put on
			bool         noAir = false, hasFrom = false;
			RE::NiPoint3 from;
			bool         dispose = false;   // 11-19 akWho is the quest's stand-in recruit: after its kill it leaves as a plain recruit (gone, deleted)
		} g_quest;

		// 11-13: Faster HDT-SMP's DynamicHDT.ResetPhysics(actor, full = true): the actor's physics bones back on the reference pose, all
		// speed gone. Nothing happens without FSMP (the call fails in the VM's log)
		void SmpReset(RE::Actor* a)
		{
			// 11-21 (a 1.2.0 player's crash the moment the eagle cried in Ezio's quest three - three recruits at once, each reset twice in
			// 0.1 s): the same FSMP call the release keeps off on the player since 1.1.1's air-kill crash ([Smp] bAirReset=0) was still made
			// on every recruit. Now under the same switch
			if (!g_cfg.smpAirReset)
				return;
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (!vm || !a)
				return;
			std::unique_ptr<RE::BSScript::IFunctionArguments> args{ RE::MakeFunctionArguments(std::move(a), true) };
			RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> cb;
			vm->DispatchStaticCall("DynamicHDT", "ResetPhysics", args.get(), cb);
		}
		std::mutex           g_recMx;      // g_recIds: asked from other threads
		std::vector<RE::FormID> g_recIds;
		std::array<std::atomic<RE::Actor*>, 8> g_guardActs{};   // in a recruit's killmove: the recruit and its victim (GuardDrops)
		thread_local bool    g_passOwn = false;

		// members: the faction's actors, found once a game (all loaded forms), then kept by AddMember
		std::vector<RE::ActorHandle> g_members;   // under g_memMx (Papyrus reads it)
		std::mutex                   g_memMx;
		bool                         g_membersScanned = false;
		std::atomic<bool>            g_loaded{ false };

		// ---- the storm
		struct Shot
		{
			double       at = 0.;
			RE::NiPoint3 from, to;
			int          ammo = 0;
			bool         body = false;   // at an enemy (the lethal bow), not the ground
		};
		// arrows should have come; still alive (none hit it) -> another arrow at it, up to kStormRetries, then left alive
		struct Doom
		{
			RE::ActorHandle who;
			double          at = 0.;
			int             tries = 0;
		};
		std::vector<Shot> g_shots;
		std::vector<Doom> g_doom;
		RE::TESObjectWEAP*           g_stormKill = nullptr;
		RE::BGSSoundDescriptorForm*  g_sndStormWhistle = nullptr;   // 11-14: HB_StormWhistle (SNDR 0xA11)
		std::mutex                   g_stormHitMx;
		std::vector<RE::ActorHandle> g_stormHits;   // hit by a lethal storm arrow (TESHitEvent, any thread) - finished on the main thread
		std::vector<RE::FormID> g_stormVictims;   // their deaths do not fill the gauge
		std::vector<RE::FormID> g_counted;        // deaths already counted (the event comes twice)
		std::mt19937 g_rng{ std::random_device{}() };
		float Rand(float a, float b) { return std::uniform_real_distribution<float>(a, b)(g_rng); }

		void Note(const char* a_text)
		{
			MinorNote(a_text);   // 11-14: a refusal is a minor message (bDebugNotify)
			SKSE::log::info("brotherhood: note '{}'", a_text);   // 11-12 evening: a refusal was only on screen (the storm "did nothing")
		}

		void Event(const char* a_name, const char* a_str, float a_num, RE::TESForm* a_sender)
		{
			SKSE::ModCallbackEvent ev{ a_name, a_str ? a_str : "", a_num, a_sender };
			if (auto* src = SKSE::GetModCallbackEventSource())
				src->SendEvent(&ev);
		}

		float Charge() { return g_charge ? std::clamp(g_charge->value, 0.f, 3.f) : 0.f; }
		void  SetCharge(float v)
		{
			if (!g_charge)
				return;
			const float before = Charge();
			v = std::clamp(v, 0.f, 3.f);
			g_charge->value = v;
			if (std::floor(v + 1e-4f) > std::floor(before + 1e-4f)) {   // a slot filled
				g_flashSlot = static_cast<int>(std::floor(v + 1e-4f)) - 1;
				g_flashAt = g_now;
			}
			g_changedAt = g_now;
		}

		template <class T>
		T* Look(RE::FormID id)
		{
			auto* dh = RE::TESDataHandler::GetSingleton();
			auto* f = dh ? dh->LookupForm<T>(id, kPlugin) : nullptr;
			if (!f)
				SKSE::log::warn("brotherhood: {} {:03X} not found", kPlugin, id);
			return f;
		}

		// TESObjectREFR::MoveTo_Impl (private in CommonLib): to a spot in a cell / worldspace that need not be loaded
		void MoveRefTo(RE::TESObjectREFR* a_ref, RE::TESObjectCELL* a_cell, RE::TESWorldSpace* a_world, const RE::NiPoint3& a_pos, const RE::NiPoint3& a_rot)
		{
			using func_t = void (*)(RE::TESObjectREFR*, const RE::ObjectRefHandle&, RE::TESObjectCELL*, RE::TESWorldSpace*, const RE::NiPoint3&, const RE::NiPoint3&);
			static REL::Relocation<func_t> func{ RELOCATION_ID(56227, 56626) };
			func(a_ref, RE::ObjectRefHandle{}, a_cell, a_world, a_pos, a_rot);
		}

		bool IsRecruitBase(RE::Actor* a)
		{
			auto* b = a ? a->GetActorBase() : nullptr;
			return b && g_kwRecruit && b->HasKeyword(g_kwRecruit);
		}
	}
#include "brotherhood_ledge.inc"   // 11-12 late: the air kill off a ledge (bh::LedgePlan / LedgeBegin / LedgeUpdate / LedgeFall / LedgeEnd)

	void BhLoadConfig(const char* p)
	{
		auto& c = bh::cfg;
		c.enable = ReadI("Brotherhood", "bEnable", 1, p) != 0;
		c.hoursToFull = std::clamp(ReadF("Brotherhood", "fHoursToFull", 24.f, p), 0.1f, 1000.f);
		c.perKill = std::clamp(ReadF("Brotherhood", "fPerKill", 0.15f, p), 0.f, 3.f);
		c.holdTime = std::clamp(ReadF("Brotherhood", "fHoldTime", 1.0f, p), 0.2f, 3.f);
		c.maxRecruits = std::clamp(ReadI("Brotherhood", "iMaxRecruits", 3, p), 1, 6);
		c.cone = std::clamp(ReadF("Brotherhood", "fCone", 25.f, p), 3.f, 90.f);
		c.range = std::clamp(ReadF("Brotherhood", "fRange", 3000.f, p), 300.f, 8000.f);
		c.airChance = std::clamp(ReadF("Brotherhood", "fAirChance", 0.7f, p), 0.f, 1.f);
		c.airDrop = std::clamp(ReadF("Brotherhood", "fAirDrop", 300.f, p), 100.f, 1000.f);
		c.healthMult = std::clamp(ReadF("Brotherhood", "fHealthMult", 0.8f, p), 0.1f, 10.f);
		c.damageMult = std::clamp(ReadF("Brotherhood", "fDamageMult", 1.f, p), 0.1f, 10.f);
		c.leaveDelay = std::clamp(ReadF("Brotherhood", "fLeaveDelay", 3.f, p), 0.5f, 60.f);
		c.leaveRadius = std::clamp(ReadF("Brotherhood", "fLeaveRadius", 1000.f, p), 200.f, 4000.f);
		c.leash = std::clamp(ReadF("Brotherhood", "fLeash", 4000.f, p), 500.f, 20000.f);
		c.maxLife = std::clamp(ReadF("Brotherhood", "fMaxLife", 180.f, p), 0.f, 3600.f);
		c.memberMode = std::clamp(ReadI("Brotherhood", "iMemberMode", 1, p), 0, 2);
		c.stormRange = std::clamp(ReadF("Brotherhood", "fStormRange", 4000.f, p), 500.f, 12000.f);
		c.stormMax = std::clamp(ReadI("Brotherhood", "iStormMax", 30, p), 1, 100);
		c.stormArrows = std::clamp(ReadI("Brotherhood", "iStormArrows", 150, p), 10, 400);
		c.stormSky = std::clamp(ReadF("Brotherhood", "fStormSky", 2000.f, p), 300.f, 6000.f);
		c.stormSpread = std::clamp(ReadF("Brotherhood", "fStormSpread", 1000.f, p), 300.f, 3000.f);
		c.stormIndoorHeight = std::clamp(ReadF("Brotherhood", "fStormIndoorHeight", 800.f, p), 300.f, 4000.f);
		c.gauge = ReadI("Brotherhood", "bGauge", 1, p) != 0;
		c.offsetY = std::clamp(ReadF("Brotherhood", "fOffsetY", 105.f, p), -500.f, 2000.f);
		c.key = std::clamp(ReadI("Brotherhood", "iKey", 0, p), 0, 300);
		c.padButton = PadOr(ReadI("Brotherhood", "iPadButton", 279, p), 279);
		c.forceShrouded = ReadI("Brotherhood", "bForceShrouded", 0, p) != 0;
		c.sceneRadius = std::clamp(ReadF("Brotherhood", "fSceneRadius", 4000.f, p), 500.f, 20000.f);
		c.contractModItems = ReadI("Brotherhood", "bContractModItems", 0, p) != 0;
		c.contractSkip = ReadS("Brotherhood", "sContractSkipPlugins", "", p);
		c.contractSkipNames = ReadS("Brotherhood", "sContractSkipNames", "", p);
		c.supplyMult = std::clamp(ReadF("Brotherhood", "fContractSupplyMult", 1.f, p), 0.f, 10.f);
		bh::LedgeLoadConfig(p);
	}

	bool BhIsRecruit(RE::Actor* a)
	{
		if (!a)
			return false;
		if (bh::IsRecruitBase(a))
			return true;
		std::scoped_lock lk(bh::g_recMx);
		return std::find(bh::g_recIds.begin(), bh::g_recIds.end(), a->GetFormID()) != bh::g_recIds.end();
	}

	bool BhInKill(RE::Actor* a)
	{
		if (!a)
			return false;
		for (auto& g : bh::g_guardActs)
			if (g.load() == a)
				return true;
		return false;
	}

	// a recruit's killmove: what would take it or its victim out of it is dropped (GuardDrops' list)
	bool BhGuard(const RE::IAnimationGraphManagerHolder* a_this, const RE::BSFixedString& a_event)
	{
		if (bh::g_passOwn || !a_event.c_str())
			return false;
		bool mine = false;
		RE::FormID who = 0;
		for (auto& g : bh::g_guardActs) {
			auto* a = g.load();
			if (a && a_this == static_cast<const RE::IAnimationGraphManagerHolder*>(a)) {
				mine = true;
				who = a->GetFormID();
				break;
			}
		}
		if (!mine)
			return false;
		std::string low = a_event.c_str();
		std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		if (low.ends_with("stop") && low != "idlestop" && low != "pairedstop")
			return false;
		static constexpr std::array<std::string_view, 15> kInterrupts{ "recoil", "stagger", "attack", "bash", "block", "dodge", "jump", "idleforcedefaultstate",
			"idlestop", "pairedstop", "mco_", "bfco_", "weapequip", "unequip", "magicforce" };
		for (const auto i : kInterrupts)
			if (low.starts_with(i)) {
				// 11-13: a recruit with a weapon in combat asks WeapEquip every frame through its kill (71 lines in 1.9 s) - the first
				// of each, then how many more every 2 s
				static std::mutex                                   logMx;
				static std::map<std::string, std::pair<double, int>> said;
				std::scoped_lock                                    lk(logMx);
				auto& [lastAt, more] = said[std::format("{:08X}:{}", who, low)];
				if (g_now - lastAt >= 2.0) {
					if (more > 0)
						SKSE::log::info("brotherhood: kill guard dropped '{}' to {:08X} ({} more since)", a_event.c_str(), who, more);
					else
						SKSE::log::info("brotherhood: kill guard dropped '{}' to {:08X}", a_event.c_str(), who);
					lastAt = g_now;
					more = 0;
				} else
					++more;
				return true;
			}
		return false;
	}

	namespace bh
	{
		void GuardOn(RE::Actor* a, RE::Actor* b)
		{
			for (RE::Actor* x : { a, b }) {
				bool placed = false;
				for (auto& g : g_guardActs) {
					RE::Actor* none = nullptr;
					if (g.compare_exchange_strong(none, x)) {
						placed = true;
						break;
					}
				}
				if (!placed)
					SKSE::log::warn("brotherhood: no room in the kill guard");
			}
		}
		void GuardOff(RE::Actor* a)
		{
			if (!a)
				return;
			for (auto& g : g_guardActs) {
				RE::Actor* x = a;
				g.compare_exchange_strong(x, nullptr);
			}
		}

		void SyncIds()
		{
			std::scoped_lock lk(g_recMx);
			g_recIds.clear();
			for (auto& r : g_recruits)
				if (auto a = r.self.get())
					g_recIds.push_back(a->GetFormID());
		}

		bool Open();   // brotherhood_members.inc: g_active
		bool Busy(RE::PlayerCharacter* pc, const char** a_why)
		{
			const char* why = nullptr;
			auto*       w = pc->GetEquippedObject(false);
			auto*       weap = w ? w->As<RE::TESObjectWEAP>() : nullptr;
			if (!g_ready || !cfg.enable)
				why = "off";
			else if (!Open())
				why = "closed";
			else if (!ThrowInGame())
				why = "menu";
			else if (!WearsBracer(pc))
				why = "no bracer";
			else if (weap && (weap->IsBow() || weap->IsCrossbow()))
				why = "bow / crossbow";
			else if (g_killActive || g_airBusy || g_airRun.state != 0 || pc->IsInKillMove())
				why = "a kill";
			else if (pc->IsOnMount() || pc->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
				why = "mounted / seated";
			else if (pc->IsDead() || pc->AsActorState()->IsBleedingOut())
				why = "down";
			else if (g_slAnimating && pc->GetFactionRank(g_slAnimating, true) >= 1)
				why = "a scene";
			if (a_why)
				*a_why = why;
			return why != nullptr;
		}

		// ---- the call: the left arm up, a fist (summon_pose.inc), under g_mx in the UpdateAnimation pass
		void Pose()
		{
			const float t = static_cast<float>(g_now - g_poseAt.load());
			if (t < 0.f || t > kSummonLength)
				return;
			if (g_throw.clip == kClipFlickL || g_killActive)
				return;   // the left arm is the flick's / the kill's
			const auto smooth = [](float x) {
				x = std::clamp(x, 0.f, 1.f);
				return x * x * (3.f - 2.f * x);
			};
			const auto mat = [](const float* m) {
				RE::NiMatrix3 r;
				for (int i = 0; i < 3; ++i)
					for (int j = 0; j < 3; ++j)
						r.entry[i][j] = m[i * 3 + j];
				return r;
			};
			const float w = smooth(t / kSummonEase) * (1.f - smooth((t - kSummonFade) / (kSummonLength - kSummonFade)));
			if (w <= 0.001f)
				return;
			const float grip = smooth(t / kSummonGrab) * (1.f - smooth((t - kSummonRelease) / 0.12f)) * w;
			const float at = t * kThrowFps;
			const int   i = std::clamp(static_cast<int>(at), 0, kSummonFrames - 2);
			const float u = at - static_cast<float>(i);
			for (int r = 0; r < 2; ++r) {
				auto* top = g_nodes.flickArm[r][0].get();
				if (!top || !top->parent)
					continue;
				const auto* pose = r == 0 ? kSummon3P : kSummon1P;
				for (std::size_t k = 0; k < std::size(kFlickBones); ++k)
					if (auto* o = g_nodes.flickArm[r][k].get())
						o->local.rotate = Slerp(o->local.rotate, Slerp(mat(pose[i][k]), mat(pose[i + 1][k]), u), w);
				if (grip > 0.001f)
					for (int k = 0; k < 15; ++k)
						if (auto* n = g_nodes.finger[r][kL][k].get())
							n->local.rotate = Slerp(n->local.rotate, mat(kSummonFist[r][k]), grip);
				RE::NiUpdateData ud{};
				top->Update(ud);
			}
			g_snap1P[kL].valid = false;
		}

		void Call(RE::PlayerCharacter* pc, bool a_storm)
		{
			g_poseAt = g_now;
			if (!a_storm)
				return;
			auto* root = pc->Get3D(false);
			auto* head = root ? root->GetObjectByName("NPC Head [Head]") : nullptr;
			auto  at = pc->GetPosition();
			at.z += 120.f;
			auto* snd = g_sndStormWhistle ? g_sndStormWhistle : g_sndWhistle;   // an older ESP: the lure whistle
			const int played = head ? Play(snd, head) : Play(snd, nullptr, &at);
			SKSE::log::info("brotherhood: the storm's whistle {:08X} - {}", snd ? snd->GetFormID() : 0, played == 0 ? "played" : "not played");
		}

		bool Usable(RE::Actor* a, RE::PlayerCharacter* pc)
		{
			return a && a != pc && !a->IsDead() && a->Is3DLoaded() && !a->IsDisabled() && !BhIsRecruit(a);
		}

		bool Claimed(RE::Actor* a)
		{
			for (auto& r : g_recruits)
				if (r.st != kLeave && r.target.get().get() == a)
					return true;
			return false;
		}

		// the enemy nearest the player within the cone round the crosshair (the TDM lock first)
		RE::Actor* PickTarget(RE::PlayerCharacter* pc)
		{
			RE::Actor* pending = nullptr;
			{
				std::scoped_lock lk(g_mx);
				pending = g_pending.target.get().get();
			}
			const auto ok = [&](RE::Actor* a) {
				return Usable(a, pc) && IsEnemy(a, pc) && !IsSurrendered(a) && !SkipGhost(a) && !a->IsInKillMove() && !a->IsOnMount() && !Claimed(a) && a != pending;
			};
			if (auto* t = TdmLockedTarget(); ok(t))
				return t;
			auto* cam = RE::PlayerCamera::GetSingleton();
			auto* root = cam ? cam->cameraRoot.get() : nullptr;
			auto* pl = RE::ProcessLists::GetSingleton();
			if (!root || !pl)
				return nullptr;
			const auto  eye = root->world.translate;
			const auto  fwd = root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
			const float cosCone = std::cos(cfg.cone * 0.0174532925f);
			const auto  pp = pc->GetPosition();
			RE::Actor*  best = nullptr;
			float       bestD = 1e30f;
			for (auto& h : pl->highActorHandles) {
				auto  ap = h.get();
				auto* a = ap.get();
				if (!ok(a))
					continue;
				const auto  to = ChestOf(a) - eye;
				const float d = to.Length();
				if (d < 1.f || d > cfg.range || to.Dot(fwd) / d < cosCone)
					continue;
				bool los = false;
				if (!pc->HasLineOfSight(a, los))
					continue;
				const float dp = a->GetPosition().GetDistance(pp);
				if (dp < bestD) {
					bestD = dp;
					best = a;
				}
			}
			return best;
		}

		// an actor out of the whole form map that is safe to ask things of: not one still being read in / made by a mod with no base yet
		// (11-12 20:04 a load crashed in IsInFaction on such a one - GomaPeroLand's, flags 0x200000, no kInitialized, base None)
		RE::Actor* MapActor(RE::TESForm* f)
		{
			if (!f || f->GetFormType() != RE::FormType::ActorCharacter || !f->IsInitialized() || f->IsDeleted())
				return nullptr;
			auto* a = static_cast<RE::Actor*>(f);
			if (a->IsPlayerRef() || !a->GetBaseObject() || !a->GetActorBase())
				return nullptr;
			return a;
		}

#include "brotherhood_members.inc"
		bool Open() { return g_active; }

		// ---- members
		void ScanMembers()
		{
			g_membersScanned = true;
			std::vector<RE::ActorHandle> found;
			if (g_memberFaction) {
				auto [map, lock] = RE::TESForm::GetAllForms();
				RE::BSReadLockGuard l(lock);
				if (map)
					for (auto& [id, f] : *map) {
						auto* a = MapActor(f);
						if (a && a->IsInFaction(g_memberFaction))
							found.push_back(a->GetHandle());
					}
			}
			std::scoped_lock lk(g_memMx);
			g_members = std::move(found);
			SKSE::log::info("brotherhood: {} member(s)", g_members.size());
		}

		// 11-21 the recruits, for the throwing star (3) and the crossbow (6): the members less Laura (her base, HiddenBlade_Ezio.esp 0xC68 HBQ3_Laura -
		// not there in the release: nobody to leave out), dead ones still counted (the unlock is earned once). Kept in HB_BhRecruitCount too: the
		// star's forge recipe goes by it
		constexpr RE::FormID kRecruitCountGlobID = 0x8AD;   // HB_BhRecruitCount (HiddenBlade.esp)
		RE::TESGlobal* g_recruitGlob = nullptr;
		void RecruitCountTick()
		{
			static RE::TESNPC* laura = []() -> RE::TESNPC* {
				auto* dh = RE::TESDataHandler::GetSingleton();
				return dh && dh->LookupModByName("HiddenBlade_Ezio.esp") ? dh->LookupForm<RE::TESNPC>(0xC68, "HiddenBlade_Ezio.esp") : nullptr;
			}();
			// 11-22 QA: asked for once - with a plugin that has no 0x8AD (an older one, the release's) Look's warning went into the log every second
			static bool looked = false;
			if (!looked) {
				looked = true;
				g_recruitGlob = Look<RE::TESGlobal>(kRecruitCountGlobID);
			}
			if (!g_membersScanned)
				ScanMembers();
			int n = 0;
			{
				std::scoped_lock lk(g_memMx);
				for (auto& h : g_members)
					if (auto a = h.get(); a && (!laura || a->GetActorBase() != laura))
						++n;
			}
			const int was = g_bhRecruits.exchange(n);
			if (was != n)
				SKSE::log::info("brotherhood: {} recruit(s) (throwing star {}, crossbow {}, grapple {})", n, n >= kStarRecruits ? "earned" : "not yet",
					n >= kXbowRecruits ? "earned" : "not yet", n >= kGrappleRecruits ? "earned" : "not yet");   // 11-26 lock + the grapple
			// 11-22 test: 'Craft without Ezio's quests' on - the star's recipe (HB_BhRecruitCount >= 3) and the crossbow's (6) open as well
			const bool free = (g_ezioCraft && g_ezioCraft->value >= 1.f) || HbNoQuests();
			if (g_recruitGlob)
				g_recruitGlob->value = static_cast<float>(free ? std::max(n, kGrappleRecruits) : n);   // 11-26 lock: the highest gate (the grapple's 9; was the crossbow's 6)
		}

		RE::Actor* PickMember(RE::PlayerCharacter* pc)
		{
			if (cfg.memberMode == 0 || !g_memberFaction || !g_active)   // 11-19: members only once the brotherhood is open
				return nullptr;
			if (!g_membersScanned)
				ScanMembers();
			std::vector<RE::ActorHandle> list;
			{
				std::scoped_lock lk(g_memMx);
				list = g_members;
			}
			std::vector<RE::Actor*> can;
			for (auto& h : list) {
				auto  ap = h.get();
				auto* a = ap.get();
				if (!a || a->IsDead() || a->IsDisabled() || !a->IsInFaction(g_memberFaction) || a->IsChild() || a->IsOnMount() || a->IsInKillMove())
					continue;
				if (a->IsPlayerTeammate() || BhIsRecruit(a))
					continue;   // already at the player's side / already called
				if (g_slAnimating && a->GetFactionRank(g_slAnimating, false) >= 1)
					continue;
				if (a->AsActorState()->IsBleedingOut() || a->GetCurrentScene())
					continue;   // down, or in a quest scene
				if (const char* why = nullptr; !MemberCallable(a, pc, &why)) {
					HB_DEBUG("brotherhood: member {:08X} '{}' not called - {}", a->GetFormID(), a->GetName(), why);
					continue;
				}
				can.push_back(a);
			}
			if (can.empty())
				return nullptr;
			return can[std::uniform_int_distribution<std::size_t>(0, can.size() - 1)(g_rng)];
		}

		// ---- where it comes from
		// a line from a to b meets something that is not a person (DualRay goes on through people: the victim, the recruit, anyone)
		bool Blocked(RE::PlayerCharacter* pc, const RE::NiPoint3& a, const RE::NiPoint3& b)
		{
			auto        d = b - a;
			const float len = d.Unitize();
			return len > 1.f && DualRay(pc, a, d, len) >= 0.f;
		}

		// the left blade's clip (its single bracer); [KillSets] says which are on; not the same twice running. kKitNone = the plain stab
		int PickKit()
		{
			if (!g_cfg.kitEnable)
				return kKitNone;
			static int       last = kKitNone - 1;
			std::vector<int> pool;
			if (g_cfg.kitTurn && Rand(0.f, 1.f) < g_cfg.kitTurnChance) {
				if (g_cfg.kitPlain)
					pool.push_back(kKitTurnStdAway);
				if (g_cfg.kitDouble)
					pool.push_back(kKitTurnDoubleAway);
				if (g_cfg.kitThroat)
					pool.push_back(kKitTurnThroatAway);
			}
			if (pool.empty()) {
				if (g_cfg.kitPlain)
					pool.push_back(kKitNone);
				if (g_cfg.kitDouble)
					pool.push_back(kKitDoubleBack);
				if (g_cfg.kitThroat)
					pool.push_back(kKitThroatBack);
				if (g_cfg.kitTackle)
					pool.push_back(kKitTackleBack);
				if (g_cfg.kitQuick && g_shortAIdle)
					pool.push_back(kKitQuickThroatBack);
			}
			std::erase_if(pool, [](int k) { return k != kKitNone && !MarkerSpell(kBack, kL, k); });   // an older ESP without that marker
			if (pool.size() > 1)
				std::erase(pool, last);
			if (pool.empty())
				return kKitNone;
			last = pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(g_rng)];
			return last;
		}

		// where the victim stands for the clip, from the recruit (the clips' own '2_' track: PinOf, the left blade's mirrored)
		RE::NiPoint3 PinSpot(const Recruit& r, const RE::NiPoint3& a_from, float a_heading, double a_t)
		{
			const auto         pin = PinOf(r.type, kL, r.kit);
			const RE::NiPoint3 fwd{ std::sin(a_heading), std::cos(a_heading), 0.f }, right{ std::cos(a_heading), -std::sin(a_heading), 0.f };
			float              y = pin.y0;
			if (pin.t1 > pin.t0) {
				const float u = std::clamp(static_cast<float>((a_t - pin.t0) / (pin.t1 - pin.t0)), 0.f, 1.f);
				y = pin.y0 + (pin.y1 - pin.y0) * u * u * (3.f - 2.f * u);
			}
			auto at = a_from + right * pin.x + fwd * y;
			at.z = a_from.z + pin.z;
			return at;
		}

		// the air kill's hang point over the victim and a drop start above it; false: no room (a roof, a wall)
		bool AirPlan(RE::PlayerCharacter* pc, RE::Actor* t, Recruit& r)
		{
			// there and leaps: brotherhood_ledge.inc), otherwise the ground kill. fAirChance 0 still turns the air kill off
			if (!g_airSpell[kL] || cfg.airChance <= 0.f)
				return false;
			return LedgePlan(pc, t, r);
		}

		// the ground spot: where the clip has the killer behind the victim (its own facing, or turned a little when a wall is right behind it -
		// the victim is turned to match when the kill starts). Every ray goes on through people: the victim is never the wall
		bool GroundPlan(RE::PlayerCharacter* pc, RE::Actor* t, Recruit& r)
		{
			r.type = kBack;
			const auto  V = t->GetPosition();
			const float va = t->GetAngleZ();
			const auto  reachOf = [](int kit) { return kit >= 0 ? KitOf(kit).reach : kPlainReach[0]; };
			for (const float off : { 0.f, 0.6f, -0.6f, 1.2f, -1.2f }) {
				const float h = va + off;   // the killer's facing: the way the victim (turned to it) faces
				const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f };
				auto chest = V;
				chest.z += 80.f;
				const auto pin = PinOf(r.type, kL, r.kit);
				// room behind the victim for the recruit (a little in the wall is fine)
				if (const float w = DualRay(pc, chest, fwd * -1.f, pin.y0 + 20.f); w >= 0.f && w < pin.y0 - 15.f)
					continue;
				auto spot = V - (PinSpot(r, V, h, 0.) - V);   // the pin turned round: the killer's place off the victim
				spot.z = V.z;
				// room ahead of the recruit for the set (the tackle bears it down 126 ahead): too little - the double stab, then the plain one
				const int was = r.kit;
				if (!IsCreatureKit(r.kit) && r.kit != kKitNone) {
					auto from = spot;
					from.z += 80.f;
					const float wall = DualRay(pc, from, fwd, 280.f);
					if (wall >= 0.f && reachOf(r.kit) - 20.f > wall && (r.kit == kKitTackleBack || reachOf(r.kit) > wall + 40.f))
						r.kit = reachOf(kKitDoubleBack) - 20.f <= wall && MarkerSpell(kBack, kL, kKitDoubleBack) ? kKitDoubleBack : kKitNone;
					if (r.kit != was) {
						SKSE::log::info("brotherhood: the set {} needs {:.0f}, the wall is {:.0f} ahead - {} instead", KitOf(was).name, reachOf(was), wall,
							r.kit >= 0 ? KitOf(r.kit).name : "the plain stab");
						spot = V - (PinSpot(r, V, h, 0.) - V);
						spot.z = V.z;
					}
				}
				auto up = spot;
				up.z += 80.f;
				if (const float g = DualRay(pc, up, { 0.f, 0.f, -1.f }, 200.f); g >= 0.f)
					spot.z = up.z - g;
				r.spot = spot;
				r.heading = h;
				return true;
			}
			return false;
		}

		void ApplyStats(RE::Actor* a, RE::PlayerCharacter* pc)
		{
			auto* av = a->AsActorValueOwner();
			auto* pav = pc->AsActorValueOwner();
			if (!av || !pav)
				return;
			const float hp = std::max(150.f, pav->GetPermanentActorValue(RE::ActorValue::kHealth) * cfg.healthMult);
			av->SetBaseActorValue(RE::ActorValue::kHealth, hp);
			av->RestoreActorValue(RE::ActorValue::kHealth, 1e6f);
			av->SetBaseActorValue(RE::ActorValue::kAttackDamageMult, cfg.damageMult);
			av->SetBaseActorValue(RE::ActorValue::kOneHanded, std::min(100.f, 50.f + static_cast<float>(pc->GetLevel())));
		}

		void Show(Recruit& r, RE::Actor* a)
		{
			if (r.visible)
				return;
			r.visible = true;
			r.alpha = 1.f;
			a->SetAlpha(1.f);
			if (auto* root = a->Get3D(false); root && root->GetAppCulled())
				root->SetAppCulled(false);
			if (g_shimmer)
				a->ApplyEffectShader(g_shimmer, 0.6f);
		}

		// the left blade out / in on a recruit's own bracer (HideNpcBlades leaves the ones in a kill alone)
		void Blade(RE::Actor* a, bool out)
		{
			auto* root = a ? a->Get3D(false) : nullptr;
			if (!root)
				return;
			if (auto* o = Find(root, "HiddenBlade_BladeOut_L"))
				o->SetAppCulled(!out);
			if (auto* o = Find(root, "HiddenBlade_BladeIn_L"))
				o->SetAppCulled(out);
		}

		void NcOff(Recruit::NoChar& n, RE::Actor* x)
		{
			if (n.on || !x || x->IsDead())
				return;
			auto* cc = x->GetCharController();
			if (!cc)
				return;
			n.who = x->GetHandle();
			n.hadNoChar = cc->flags.any(RE::CHARACTER_FLAGS::kNoCharacterCollisions);
			n.hadNotPush = cc->flags.any(RE::CHARACTER_FLAGS::kNotPushable);
			cc->flags.set(RE::CHARACTER_FLAGS::kNoCharacterCollisions, RE::CHARACTER_FLAGS::kNotPushable);
			n.on = true;
		}

		void NcBack(Recruit::NoChar& n)
		{
			if (!n.on)
				return;
			n.on = false;
			auto xp = n.who.get();
			auto* cc = xp ? xp->GetCharController() : nullptr;
			if (!cc)
				return;
			if (!n.hadNoChar)
				cc->flags.reset(RE::CHARACTER_FLAGS::kNoCharacterCollisions);
			if (!n.hadNotPush)
				cc->flags.reset(RE::CHARACTER_FLAGS::kNotPushable);
		}

		// a recruit's graph: the paired clip's end (PairEnd / KillMoveEnd / pairedStop), taken on the main thread
		std::mutex                                       g_endMx;
		std::vector<std::pair<RE::FormID, const char*>> g_ended;
		class RecruitEndSink : public RE::BSTEventSink<RE::BSAnimationGraphEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* e, RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override
			{
				if (!e || !e->tag.c_str() || !e->holder)
					return RE::BSEventNotifyControl::kContinue;
				const std::string_view tag = e->tag.c_str();
				const char* t = tag == "PairEnd" ? "PairEnd" : tag == "KillMoveEnd" ? "KillMoveEnd" : tag == "pairedStop" ? "pairedStop" : nullptr;
				if (t) {
					std::scoped_lock lk(g_endMx);
					g_ended.emplace_back(e->holder->GetFormID(), t);
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		} g_endSink;

		const char* TakeEnded(RE::FormID a_id)
		{
			std::scoped_lock lk(g_endMx);
			const char* t = nullptr;
			std::erase_if(g_ended, [&](const auto& x) {
				if (x.first != a_id)
					return false;
				if (!t)
					t = x.second;
				return true;
			});
			return t;
		}

		void SinkOff(Recruit& r)
		{
			if (!r.sinkOn)
				return;
			r.sinkOn = false;
			if (auto a = r.self.get())
				a->RemoveAnimationGraphEventSink(&g_endSink);
		}

		// KillMoveEnd, and SureKill there killed it still in its paired state - a corpse standing in that pose. As the player's (UpdateFall):
		// out of the pair first, knocked down from the recruit's side (up to 0.3 s), then killed; 1 s on a corpse still not limp gets RagdollInstant
		struct VictimFall
		{
			RE::ActorHandle t, by;
			double          t0 = 0., lastPush = -1., killedAt = -1.;
			int             pushes = 0;
		};
		std::vector<VictimFall> g_falls;

		void FallThenKill(RE::Actor* t, RE::Actor* by, const char* why)
		{
			if (!t || t->IsDead())
				return;
			bool synced = false;
			t->GetGraphVariableBool("bIsSynced", synced);
			const bool flagged = t->IsInKillMove();
			if (flagged)
				t->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
			if (synced || flagged)
				t->NotifyAnimationGraph("IdleForceDefaultState");
			SKSE::log::info("brotherhood: victim {:08X} alive at the kill's end ({}; synced {} flagged {}) - {}", t->GetFormID(), why, synced, flagged,
				t->IsEssential() ? "essential: the damage only" : "knocked down first, then killed");
			if (t->IsEssential()) {
				SureKill(t, by);
				return;
			}
			for (auto& f : g_falls)
				if (f.t.get().get() == t)
					return;
			VictimFall f;
			f.t = t->GetHandle();
			if (by)
				f.by = by->GetHandle();
			f.t0 = g_now;
			g_falls.push_back(f);
		}

		void WatchCorpse(RE::Actor* t)
		{
			if (!t)
				return;
			for (auto& f : g_falls)
				if (f.t.get().get() == t)
					return;
			VictimFall f;
			f.t = t->GetHandle();
			f.t0 = f.killedAt = g_now;
			g_falls.push_back(f);
		}

		void UpdateFalls(RE::PlayerCharacter* pc)
		{
			for (auto it = g_falls.begin(); it != g_falls.end();) {
				auto& f = *it;
				auto  tp = f.t.get();
				auto* t = tp.get();
				if (!t || !t->Is3DLoaded()) {
					it = g_falls.erase(it);
					continue;
				}
				if (f.killedAt >= 0.) {
					if (g_now - f.killedAt < 1.0) {
						++it;
						continue;
					}
					const bool rag = t->IsInRagdollState();
					const auto knock = static_cast<int>(t->AsActorState()->GetKnockState());
					bool       again = false;
					if (t->IsDead() && !rag && knock == 0) {
						g_guardPassOwn = true;
						again = t->NotifyAnimationGraph("RagdollInstant") || t->NotifyAnimationGraph("Ragdoll");
						g_guardPassOwn = false;
					}
					SKSE::log::info("brotherhood: victim {:08X} 1 s after it died: dead {} ragdoll {} knock {}{}", t->GetFormID(), t->IsDead(), rag, knock,
						t->IsDead() && !rag && knock == 0 ? (again ? " - standing: sent into the ragdoll" : " - standing, NO ragdoll event taken") : "");
					it = g_falls.erase(it);
					continue;
				}
				const auto knock = t->AsActorState()->GetKnockState();
				const bool down = knock != RE::KNOCK_STATE_ENUM::kNormal || t->IsInRagdollState();
				auto       byp = f.by.get();
				auto*      by = byp ? byp.get() : static_cast<RE::Actor*>(pc);
				if (!down && !t->IsDead() && g_now - f.t0 < 0.3) {
					if (g_now - f.lastPush >= 0.05)
						if (auto* proc = t->GetActorRuntimeData().currentProcess) {
							proc->KnockExplosion(t, by->GetPosition(), 1.5f);
							f.lastPush = g_now;
							++f.pushes;
						}
					++it;
					continue;
				}
				SureKill(t, by);
				SKSE::log::info("brotherhood: victim {:08X} killed {:.2f} s after the kill's end, {} push(es), down {} (knock {} ragdoll {}), dead {}", t->GetFormID(),
					g_now - f.t0, f.pushes, down, static_cast<int>(knock), t->IsInRagdollState(), t->IsDead());
				f.killedAt = g_now;
				++it;
			}
		}

		void GuardRelease(Recruit& r)
		{
			SinkOff(r);
			GuardOff(r.guardA);
			GuardOff(r.guardT);
			r.guardA = r.guardT = nullptr;
			NcBack(r.ncA);   // every way out of a kill comes through here (and Fight)
			NcBack(r.ncT);
		}

		void Leave(Recruit& r, const char* why)
		{
			if (r.st == kLeave)
				return;
			auto a = r.self.get();
			SKSE::log::info("brotherhood: recruit {:08X} leaves ({})", a ? a->GetFormID() : 0, why);
			if (r.st == kKill)
				if (auto t = r.target.get(); t && !t->IsDead()) {   // cut short: the victim not left in the pair
					FallThenKill(t.get(), a ? a.get() : nullptr, why);
					DropMarkers(t.get());
				}
			GuardRelease(r);
			LedgeEnd(r, a ? a.get() : nullptr);   // off the run / Invisibility back
			if (a) {
				if (r.st <= kArm && !r.visible && r.ownedCharge) {   // never seen: the slot back
					SetCharge(Charge() + 1.f);
					SKSE::log::info("brotherhood: the slot given back");
				}
				if (r.visible && g_shimmer && !r.keep)
					a->ApplyEffectShader(g_shimmer, 0.6f);
				a->StopCombat();
				r.downed = a->AsActorState()->IsBleedingOut();
				Event("HB_RecruitLeft", r.member ? a->GetName() : "", r.downed ? 1.f : 0.f, a.get());
			}
			r.st = kLeave;
			r.stAt = g_now;
		}

		void Gone(Recruit& r)
		{
			auto a = r.self.get();
			if (!a)
				return;
			DropMarkers(a.get());
			Blade(a.get(), false);
			if (r.keep) {   // 11-17 the quest's own: handed back where it stands
				a->SetAlpha(1.f);
				if (g_slForbidden && r.slForbiddenAdded)
					a->AddToFaction(g_slForbidden, -1);
				a->EvaluatePackage(true, false);
				auto t = r.target.get();
				SKSE::log::info("brotherhood: quest {} {:08X} handed back, its target {}", r.questKill ? "kill by" : "recruit", a->GetFormID(), t && t->IsDead() ? "dead" : "alive");
				if (r.questKill)
					Event("HB_QuestKillDone", "", t && t->IsDead() ? 1.f : 0.f, t.get());
				return;
			}
			if (!r.member) {
				a->Disable();
				a->SetDelete(true);
				return;
			}
			// a member: home again, as it was
			MemberUndress(r, a.get(), r.downed);   // 11-19
			a->SetAlpha(1.f);
			if (g_faction)
				a->AddToFaction(g_faction, -1);
			if (g_slForbidden && r.slForbiddenAdded)
				a->AddToFaction(g_slForbidden, -1);
			if (r.deferHome) {   // 11-19 from a save: MembersLoadTick sends it once the roster gave its home marker
				g_strayMembers.push_back(a->GetHandle());
				return;
			}
			auto* cell = r.homeCell ? RE::TESForm::LookupByID<RE::TESObjectCELL>(r.homeCell) : nullptr;
			auto* world = r.homeWorld ? RE::TESForm::LookupByID<RE::TESWorldSpace>(r.homeWorld) : nullptr;
			if (auto* home = HomeOf(a.get()))   // 11-19 the roster's marker (moved onto it as it was called)
				a->MoveTo(home);
			else if (cell)
				MoveRefTo(a.get(), cell, cell->IsInteriorCell() ? nullptr : world, r.homePos, r.homeRot);
			else if (!a->MoveToEditorLocation())
				SKSE::log::warn("brotherhood: member {:08X} has no home to go back to - left where it is", a->GetFormID());
			a->EvaluatePackage(true, false);
		}

		// LT + Y tapped
		void Summon(RE::PlayerCharacter* pc, RE::Actor* a_target = nullptr)
		{
			int out = 0;
			for (auto& r : g_recruits)
				if (r.st != kLeave)
					++out;
			if (out >= cfg.maxRecruits && !g_quest.on) {
				Note("Brotherhood: every recruit is already here");
				g_shakeAt = g_now;
				return;
			}
			if (Charge() < 1.f - 1e-4f && !g_quest.on) {
				Note("Brotherhood: not one slot is full yet");
				g_shakeAt = g_now;
				return;
			}
			auto* t = a_target ? a_target : PickTarget(pc);
			if (!t) {
				Note("Brotherhood: no enemy where you aim");
				g_shakeAt = g_now;
				return;
			}
			auto* member = g_quest.on ? g_quest.who : PickMember(pc);
			if (!member && cfg.memberMode == 2 && !g_quest.on) {
				Note("Brotherhood: nobody to call");
				g_shakeAt = g_now;
				return;
			}
			Recruit r;
			r.target = t->GetHandle();
			r.born = r.stAt = g_now;
			const int kind = CreatureKind(t);
			const bool npc = !g_kwNPC || t->HasKeyword(g_kwNPC);
			if (kind) {
				r.kit = kKitCreature + (kind - 1) * 2 + 1;   // from behind
				r.type = kBack;
				if (!MarkerSpell(r.type, kL, r.kit))
					r.noKill = true;
			} else if (!npc) {
				r.noKill = true;   // a creature with no kill: straight into the fight
			}
			if (!r.noKill && !kind && !(g_quest.on && g_quest.noAir))   // 11-19 QuestSummonEx: no air kill asked
				r.air = AirPlan(pc, t, r);
			if (!r.noKill && !kind && !r.air)
				r.kit = PickKit();
			if (!r.air && !GroundPlan(pc, t, r)) {
				r.noKill = true;   // walled in: behind the player, out of sight, and it runs over
				const float pa = pc->GetAngleZ();
				r.spot = pc->GetPosition() - RE::NiPoint3{ std::sin(pa), std::cos(pa), 0.f } * 200.f;
				r.heading = pa;
			}
			if (!r.air && !r.noKill) {
				if (g_quest.on && g_quest.hasFrom)
					ApproachFrom(t, r, g_quest.from);   // 11-19 the quest's spot: it runs in from where it already stands
				else
					ApproachPlan(pc, t, r);   // 11-13: from a spot the player cannot see, it runs in (brotherhood_ledge.inc); none: as before
			}
			RE::Actor* a = member;
			if (member) {
				r.member = true;
				r.homePos = member->GetPosition();
				r.homeRot = { 0.f, 0.f, member->GetAngleZ() };
				auto* cell = member->GetParentCell();
				auto* world = member->GetWorldspace();
				r.homeCell = cell ? cell->GetFormID() : 0;
				r.homeWorld = world && !(cell && cell->IsInteriorCell()) ? world->GetFormID() : 0;
				if (!g_quest.on) {   // 11-19: never one in this scene (MemberCallable) - its home marker on its spot, then fetched
					if (auto* home = HomeOf(member))
						home->MoveTo(member);
					member->MoveTo(pc);
				} else if (!g_quest.hasFrom && (member->GetParentCell() != pc->GetParentCell() || member->GetPosition().GetDistance(pc->GetPosition()) > 6000.f))
					member->MoveTo(pc);   // 11-21 not one the quest has standing where it starts from (it was fetched to the player and sent back in one frame)
				if (g_faction && !g_quest.on)   // 11-17 a quest's NPC stays out of it (a save's leftovers in it are sent away)
					member->AddToFaction(g_faction, 0);
				r.ownedCharge = !g_quest.on;
				r.keep = g_quest.on;
				r.questKill = g_quest.on && g_quest.kill;
				if (g_quest.on && g_quest.dispose) {   // 11-19 QuestSummonEx abKeep False: a plain recruit from here on (runs off, deleted)
					r.member = false;
					r.keep = false;
					r.questKill = false;
				}
			} else {
				auto* base = (g_acAssets && !cfg.forceShrouded) ? g_base : RE::TESDataHandler::GetSingleton()->LookupForm<RE::TESNPC>(kRecruitShroudedID, kPlugin);
				if (!base)
					base = g_base;
				auto ref = base ? pc->PlaceObjectAtMe(base, false) : RE::NiPointer<RE::TESObjectREFR>{};
				a = ref ? ref->As<RE::Actor>() : nullptr;
				if (!a) {
					SKSE::log::warn("brotherhood: the recruit could not be placed");
					return;
				}
			}
			if (g_quest.on)
				r.ownedCharge = false;   // 11-17 nothing paid for a quest's call
			a->SetAlpha(0.f);
			a->SetPosition(r.air ? r.S : r.spot, true);
			a->SetAngle({ 0.f, 0.f, r.heading });
			if (g_slForbidden && !(member && member->IsInFaction(g_slForbidden))) {
				a->AddToFaction(g_slForbidden, 0);
				r.slForbiddenAdded = true;
			}
			r.self = a->GetHandle();
			if (!g_quest.on) {
				SetCharge(Charge() - 1.f);
				Call(pc, false);
			}
			SKSE::log::info("brotherhood: called {} {:08X} '{}' for {:08X} '{}' ({}{}), {:.0f} away", member ? "member" : "a recruit", a->GetFormID(), a->GetName(),
				t->GetFormID(), t->GetName(), r.noKill ? "no kill: fights" : r.air ? (r.type == kAirBack ? "air kill from behind" : "air kill from the front") : r.kit >= 0 ? KitOf(r.kit).name : "plain backstab",
				g_acAssets && !cfg.forceShrouded ? "" : ", shrouded look", t->GetPosition().GetDistance(pc->GetPosition()));
			g_recruits.push_back(r);
			SyncIds();
		}

		// the recruit takes on is one fighting us - in combat, not calmed, its target the player, a teammate, a recruit or this one
		bool Threat(RE::Actor* x, RE::Actor* a, RE::PlayerCharacter* pc)
		{
			if (!x->IsInCombat() || IsCalmed(x) || !x->IsHostileToActor(pc))
				return false;
			auto* c = x->GetActorRuntimeData().currentCombatTarget.get().get();
			return c && (c == pc || c == a || c->IsPlayerTeammate() || BhIsRecruit(c));
		}

		RE::Actor* NearestEnemy(RE::PlayerCharacter* pc, RE::Actor* a, float a_range)
		{
			auto* pl = RE::ProcessLists::GetSingleton();
			if (!pl)
				return nullptr;
			RE::Actor* best = nullptr;
			float      bestD = a_range;
			const auto ap = a->GetPosition();
			for (auto& h : pl->highActorHandles) {
				auto  xp = h.get();
				auto* x = xp.get();
				if (!Usable(x, pc) || x == a || !Threat(x, a, pc))
					continue;
				const float d = x->GetPosition().GetDistance(ap);
				if (d < bestD) {
					bestD = d;
					best = x;
				}
			}
			return best;
		}

		void Fight(Recruit& r, RE::Actor* a, RE::PlayerCharacter* pc)
		{
			r.st = kFight;
			r.stAt = g_now;
			r.lastFight = g_now;
			r.nextScan = 0.;
			NcBack(r.ncA);
			NcBack(r.ncT);
			auto t = r.target.get();
			if (t && !t->IsDead() && t->Is3DLoaded())
				a->StartCombat(t.get());
			else if (auto* e = NearestEnemy(pc, a, r.stabbed ? cfg.leaveRadius : 2000.f))   // after its kill: only one near it
				a->StartCombat(e);
		}

		bool TryKill(Recruit& r, RE::Actor* a, RE::Actor* t)
		{
			auto* proc = a->GetActorRuntimeData().currentProcess;
			if (!proc)
				return false;
			RE::TESIdleForm* idle = IsCreatureKit(r.kit) ? g_creatureIdle[(r.kit - kKitCreature) / 2] :
			                        (r.kit >= 0 && KitOf(r.kit).slot == 1 && g_shortAIdle) ? g_shortAIdle : g_killIdle;
			if (!idle)
				return false;
			t->InterruptCast(false);
			KillProbe::trail.clear();
			KillProbe::groundSet = false;
			KillProbe::on = true;
			const bool taken = proc->PlayIdle(a, idle, t);
			KillProbe::on = false;
			HB_DEBUG("brotherhood: recruit {:08X} -> {:08X} killmove {} (try {}){}", a->GetFormID(), t->GetFormID(), taken ? "TAKEN" : "refused", r.tries,
				KillProbe::trail.empty() ? std::string() : KillProbe::trail);
			return taken;
		}

		void Update(RE::PlayerCharacter* pc, float delta)
		{
			bool changed = false;
			for (auto& r : g_recruits) {
				auto ap = r.self.get();
				auto* a = ap.get();
				if (a) {
					LedgeSaveOn(r, a);   // 11-21 after a save
					if (r.slReadd) {
						r.slReadd = false;
						if (g_slForbidden && r.st != kLeave)
							a->AddToFaction(g_slForbidden, 0);
					}
				}
				if (!a) {
					GuardRelease(r);
					r.st = -1;
					changed = true;
					continue;
				}
				auto tp = r.target.get();
				auto* t = tp.get();
				if (r.st == kLeave) {
					r.alpha = r.keep ? 1.f : std::max(0.f, 1.f - static_cast<float>((g_now - r.stAt) / 0.35));
					if (a->Is3DLoaded())
						a->SetAlpha(r.visible || r.keep ? r.alpha : 0.f);
					if (g_now - r.stAt >= 0.4) {
						Gone(r);
						r.st = -1;
						changed = true;
					}
					continue;
				}
				// the ones in sight of nothing to do any more
				if (pc->IsDead()) {
					Leave(r, "the player is dead");
					continue;
				}
				if (r.madeEssential && r.dressed)   // 11-19: the engine may work it out again (alias, 3D) - ours while called
					a->GetActorRuntimeData().boolFlags.set(RE::Actor::BOOL_FLAGS::kEssential);
				if (a->IsDead() || a->AsActorState()->IsBleedingOut()) {
					Leave(r, "down");
					continue;
				}
				if (r.st != kSpawn && (a->GetPosition().GetDistance(pc->GetPosition()) > cfg.leash || a->GetParentCell() == nullptr ||
					(a->GetWorldspace() != pc->GetWorldspace()) || (pc->GetParentCell() && pc->GetParentCell()->IsInteriorCell() && a->GetParentCell() != pc->GetParentCell()))) {
					Leave(r, "too far from the player");
					continue;
				}
				if (cfg.maxLife > 0.f && g_now - r.born > cfg.maxLife) {
					Leave(r, "fMaxLife");
					continue;
				}
				// 11-13: teleported since last frame (placed, put on its spot / ledge / the victim, a member fetched): the SMP cloth reset there,
				// and once more 0.1 s on (the first may run before the skeleton has its new place)
				{
					const auto p = a->GetPosition();
					// the first frame with its 3D too: a member fetched by MoveTo / a placed recruit put on its spot came with the cloth elsewhere
					if (a->Is3DLoaded() && (!r.hasPos || p.GetDistance(r.lastPos) > 150.f)) {
						SKSE::log::info("brotherhood: recruit {:08X} {} - SMP reset", a->GetFormID(), r.hasPos ? "teleported" : "first frame with its 3D");
						if (!r.hasPos) {
							auto* w = a->GetEquippedObject(false);
							auto* body = a->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kBody);
							SKSE::log::info("brotherhood: recruit {:08X} right hand '{}' ({:08X}), body '{}' ({:08X})", a->GetFormID(), w ? w->GetName() : "nothing",
								w ? w->GetFormID() : 0, body ? body->GetName() : "nothing", body ? body->GetFormID() : 0);
						}
						SmpReset(a);
						r.smpAgainAt = g_now + 0.1;
					} else if (r.smpAgainAt > 0. && g_now >= r.smpAgainAt) {
						r.smpAgainAt = -1.;
						SmpReset(a);
					}
					r.lastPos = p;
					r.hasPos = a->Is3DLoaded();
				}
				// the body (pelvis) between two frames: a jump of more than 35 in one frame is a visible hitch - logged with the state and time
				if (r.visible && (r.st == kFall || r.st == kArm || r.st == kKill)) {
					auto* root = a->Get3D(false);
					auto* pel = root ? Find(root, "NPC Pelvis [Pelv]") : nullptr;
					if (pel) {
						const auto b = pel->world.translate;
						if (r.hasBody && b.GetDistance(r.lastBody) > (r.st == kFall ? 90.f : 35.f))   // the drop itself is fast
							SKSE::log::info("brotherhood: recruit {:08X} body jumped {:.0f} (z {:+.0f}) in one frame - state {} at {:.2f} s, frame {:.3f} s",
								a->GetFormID(), b.GetDistance(r.lastBody), b.z - r.lastBody.z, r.st == kFall ? "fall" : r.st == kArm ? "arm" : "kill",
								g_now - r.stAt, delta);
						r.lastBody = b;
						r.hasBody = true;
					}
				} else
					r.hasBody = false;
				if (r.st == kLedgeWalk) {
					LedgeUpdate(pc, r, a, t);
					continue;
				}
				if (r.st == kApproach) {
					ApproachUpdate(pc, r, a, t);
					continue;
				}
				if (r.st == kExit) {
					ExitUpdate(pc, r, a);
					continue;
				}
				switch (r.st) {
				case kSpawn:
					{
						if (!r.visible) {
							a->SetAlpha(0.f);
							a->SetPosition(r.air ? r.S : r.spot, true);   // held there (in the air too) till it is ready
							if (auto* cc = a->GetCharController()) {
								cc->fallStartHeight = (r.air ? r.S : r.spot).z;
								cc->fallTime = 0.f;
							}
						}
						// the two off characters from that first frame, not only from the killmove's try (the engine pushed them apart)
						if (!r.noKill) {
							NcOff(r.ncA, a);
							if (t)
								NcOff(r.ncT, t);
						}
						RE::BSTSmartPointer<RE::BSAnimationGraphManager> mgr;
						const bool ready = a->Is3DLoaded() && a->GetAnimationGraphManager(mgr) && mgr;
						if (!ready) {
							if (g_now - r.born > 2.0) {
								r.why = "never loaded";
								Leave(r, "its 3D never came (2 s)");
							}
							break;
						}
						if (!r.member)
							ApplyStats(a, pc);   // a member keeps its own (nothing of it changed for good)
						else if (!r.keep)
							MemberDress(r, a);   // 11-19: essential, the level buff, robe / bracer / sword lent - all undone in Gone
						Blade(a, false);
						if (!t || t->IsDead() || t->IsInKillMove()) {
							Leave(r, "the target died / is being killed before it came");   // never seen: the slot back
							break;
						}
						if (!t->Is3DLoaded())
							r.noKill = true;
						Event("HB_RecruitSpawned", r.member ? a->GetName() : "", r.air ? 1.f : 0.f, a);
						if (r.noKill) {
							Show(r, a);
							Fight(r, a, pc);
							break;
						}
						// the markers on both now (they last 4 s): the clip is ours the moment the killmove starts
						if (auto* spell = MarkerSpell(r.type, kL, r.kit))
							for (RE::Actor* x : { a, t }) {
								DropMarkers(x);
								if (auto* caster = x->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant))
									caster->CastSpellImmediate(spell, true, x, 1.f, false, 0.f, x);
							}
						if (r.air && LedgeBegin(pc, r, a, t))
							break;   // on the ledge: kLedgeWalk
						if (!r.air && ApproachBegin(pc, r, a, t))
							break;   // out of a hidden spot: kApproach
						if (r.air) {
							Show(r, a);   // seen as it drops
							a->NotifyAnimationGraph("JumpStandingStart");
							if (g_cfg.killSting) {
								auto at = r.S;
								Play(g_sndKillAir, nullptr, &at);
							}
							r.st = kFall;
							r.stAt = g_now;
						} else {
							r.st = kArm;
							r.armAt = g_now;
							r.nextTry = g_now + g_cfg.leftDelay;
						}
						break;
					}
				case kFall:
					{
						if (!t || t->IsDead()) {
							Fight(r, a, pc);
							break;
						}
						// the hang point follows the victim if it moves
						const RE::NiPoint3 dir{ std::sin(r.heading), std::cos(r.heading), 0.f };
						const auto V = t->GetPosition();
						r.Q = V + dir * kAirStartFwd;
						r.Q.z = V.z + kAirStartUp;
						const float u = static_cast<float>(std::clamp((g_now - r.stAt) / r.dur, 0., 1.));
						const float e = u * u * (3.f - 2.f * u);
						auto pos = r.S + (r.Q - r.S) * e;
						pos.z = r.S.z + (r.Q.z - r.S.z) * (u * u);   // falling: faster as it comes
						const float fallH = LedgeFall(r, pos, u, e);   // off a ledge: the leap's arc and the turn onto the heading
						a->SetPosition(pos, true);
						a->SetAngle({ 0.f, 0.f, fallH });
						if (auto* cc = a->GetCharController()) {
							cc->fallStartHeight = pos.z;
							cc->fallTime = 0.f;
						}
						if (u >= 1.f) {
							r.st = kArm;
							r.armAt = g_now;
							r.nextTry = g_now;
						}
						if (r.st == kFall)
							break;
						[[fallthrough]];   // arrived: asked this frame (no frame on the ground spot before the clip lifts it)
					}
				case kArm:
					{
						if (!t || t->IsDead() || t->IsInKillMove()) {
							if (!r.visible) {
								Leave(r, "the target died / is being killed before it came");   // the slot back
								break;
							}
							DropMarkers(a);
							Fight(r, a, pc);
							break;
						}
						if (r.air) {
							// "taken" and never played - the clip lifts the body 152 off the reference by itself. As the player's air kill: the
							// reference on the victim's own spot (it is not moved or turned), out of the jump / fall state, then asked. Refused, it
							// stays on that spot and is asked again
							r.R = t->GetPosition();
							a->SetPosition(r.R, true);
							a->SetAngle({ 0.f, 0.f, r.heading });
							if (auto* cc = a->GetCharController()) {
								cc->fallStartHeight = r.R.z;
								cc->fallTime = 0.f;
							}
						}
						if (g_now < r.nextTry)
							break;
						NcOff(r.ncA, a);   // the two neither bump nor shove (on the one spot in the air kill)
						NcOff(r.ncT, t);
						if (r.air)
							a->NotifyAnimationGraph("IdleForceDefaultState");   // a killmove does not start from the jump state
						if (!r.air) {
							const auto pin = PinOf(r.type, kL, r.kit);
							const auto V = t->GetPosition();
							auto       spot = V - (PinSpot(r, V, r.heading, 0.) - V);
							spot.z = V.z;
							if (!r.visible) {   // unseen: it may still be put right
								a->SetPosition(spot, true);
								a->SetAngle({ 0.f, 0.f, r.heading });
							}
							MarkVictimTouched(t, false, 0);   // 11-12: turned for the recruit's kill - put back in step if it lives through it (ai_restore.inc)
							t->SetHeading(r.heading + pin.yaw);
						}
						if (TryKill(r, a, t)) {
							StripGore(t);
							r.pinFrom = t->GetPosition();
							r.pinFromYaw = t->GetAngleZ();
							r.pinAdjSet = false;
							r.pinAdjX = r.pinAdjY = 0.f;
							r.putBacks = 0;
							TakeEnded(a->GetFormID());   // nothing stale from an earlier kill
							r.endTag = nullptr;
							if (!r.sinkOn) {
								a->AddAnimationGraphEventSink(&g_endSink);
								r.sinkOn = true;
							}
							Show(r, a);
							Blade(a, true);
							GuardOn(a, t);
							r.guardA = a;
							r.guardT = t;
							KillState k;
							k.type = r.type;
							k.kit = r.kit;
							r.stabAt = StabTime(k);
							r.retractAt = ClipRetract(k);
							r.length = ClipLength(k);
							r.st = kKill;
							r.stAt = g_now;
							auto at = a->GetPosition();
							Play(g_sndOut, nullptr, &at);
							if (g_cfg.killSting) {
								auto vp = t->GetPosition();
								Play(g_sndKillBG, nullptr, &vp);
							}
							SKSE::log::info("brotherhood: recruit {:08X} killmove on {:08X} taken (try {}), stab at {:.2f} s, {:.2f} s long", a->GetFormID(), t->GetFormID(), r.tries + 1,
								r.stabAt, r.length);
							break;
						}
						++r.tries;
						r.nextTry = g_now + 0.1;
						if (g_now - r.armAt > 0.7) {   // turned down: in plain sight, and it dies anyway
							SKSE::log::info("brotherhood: recruit {:08X}: the engine turned the killmove on {:08X} down {} times - a plain fight, it dies in 0.8 s", a->GetFormID(),
								t->GetFormID(), r.tries);
							DropMarkers(a);
							DropMarkers(t);
							Show(r, a);
							Fight(r, a, pc);
							r.sureAt = g_now + 0.8;
						}
						break;
					}
				case kKill:
					{
						const float tt = static_cast<float>(g_now - r.stAt);
						if (t && t->IsDead())
							NcBack(r.ncT);   // its own collision back before it goes limp
						if (const char* et = TakeEnded(a->GetFormID()); et && !r.endTag) {
							r.endTag = et;
							SKSE::log::info("brotherhood: recruit {:08X} graph '{}' at {:.2f} s ({:.2f} s clip)", a->GetFormID(), et, tt, r.length);
						}
						if (t && !t->IsDead() && !r.air && tt < r.retractAt) {
							// as the player's PinVictim: drawn in from where it was (place and facing) over 0.15 s, then only put back when it drifts
							auto        want = PinSpot(r, a->GetPosition(), a->GetAngleZ(), tt);
							const auto  have = t->GetPosition();
							want.z = have.z;
							const float yaw = a->GetAngleZ() + PinOf(r.type, kL, r.kit).yaw;
							if (tt < 0.15f) {
								float u = std::clamp(tt / 0.15f, 0.f, 1.f);
								u = u * u * (3.f - 2.f * u);
								auto at = r.pinFrom + (want - r.pinFrom) * u;
								at.z = have.z;
								float d = yaw - r.pinFromYaw;
								while (d > 3.14159265f) d -= 6.2831853f;
								while (d < -3.14159265f) d += 6.2831853f;
								t->SetPosition(at, true);
								t->SetHeading(r.pinFromYaw + d * u);
							} else {
								// 11-13: where the engine holds it, in the recruit's frame. Learned once it settled (0.3 s); till then only a
								// far-off victim is put back. After that put back only when it drifts off the engine's own spot
								const float        h = a->GetAngleZ();
								const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
								const float        ex = have.x - want.x, ey = have.y - want.y;
								const float        dx = ex * right.x + ey * right.y, dy = ex * fwd.x + ey * fwd.y;
								constexpr float    kLearnMax = 30.f;   // more than this is a real drift ("two steps off"), not the engine's own placement
								if (!r.pinAdjSet) {
									if (tt >= 0.3f) {
										r.pinAdjSet = true;
										if (std::hypot(dx, dy) <= kLearnMax) {
											r.pinAdjX = dx;
											r.pinAdjY = dy;
										}
										SKSE::log::info("brotherhood: recruit's victim {:08X} held {:.0f} off the measured spot (x {:+.0f} y {:+.0f}) at {:.2f} s - {}",
											t->GetFormID(), std::hypot(dx, dy), dx, dy, tt, std::hypot(dx, dy) <= kLearnMax ? "taken as its spot" : "too far: put back");
									} else if (std::hypot(dx, dy) > kLearnMax) {
										t->SetPosition(want, true);
										++r.putBacks;
									}
								}
								if (r.pinAdjSet) {
									auto w2 = want + right * r.pinAdjX + fwd * r.pinAdjY;
									w2.z = have.z;
									if (std::hypot(w2.x - have.x, w2.y - have.y) > 12.f) {
										t->SetPosition(w2, true);
										++r.putBacks;
										HB_DEBUG("brotherhood: recruit's victim {:08X} put back on its paired spot at {:.2f} s", t->GetFormID(), tt);
									}
								}
							}
						}
						if (!r.stabbed2 && r.kit >= 0 && KitOf(r.kit).stab2 > 0.f && tt >= KitOf(r.kit).stab2) {
							r.stabbed2 = true;
							if (t) {
								auto cp = ChestOf(t);
								Play(g_sndStab, nullptr, &cp);
							}
						}
						if (!r.stabbed && tt >= r.stabAt) {
							r.stabbed = true;
							if (t) {
								auto cp = ChestOf(t);
								Play(g_sndStab, nullptr, &cp);
								Event("HB_RecruitKill", r.member ? a->GetName() : "", 0.f, a);
							}
						}
						if (!r.retracted && tt >= r.retractAt) {
							r.retracted = true;
							Blade(a, false);
						}
						// the end: the clip's own end event (as the player's kills), or its length (the air clip has no tail past it: +0.05, not +0.3)
						if ((r.endTag && tt >= r.stabAt + 0.2f) || tt >= r.length + (r.kit >= 0 || r.air ? 0.05f : 0.3f) ||
							(!a->IsInKillMove() && tt > 0.5f && tt >= r.stabAt + 0.2f)) {
							SKSE::log::info("brotherhood: recruit {:08X} kill over at {:.2f} s ({}), victim put back {} time(s)", a->GetFormID(), tt,
								r.endTag ? r.endTag : !a->IsInKillMove() ? "out of the killmove" : "clip length", r.putBacks);
							GuardRelease(r);
							if (r.air) {   // the clip ends with the body standing 13 ahead of the reference (as the player's)
								const auto end = r.R + RE::NiPoint3{ std::sin(r.heading), std::cos(r.heading), 0.f } * kAirEndFwd;
								a->SetPosition(end, true);
								if (auto* cc = a->GetCharController()) {
									cc->fallStartHeight = end.z;
									cc->fallTime = 0.f;
								}
							}
							// a set's clip is shorter than its slot: nothing took the recruit out of the pair yet
							bool synced = false;
							a->GetGraphVariableBool("bIsSynced", synced);
							if (synced || a->IsInKillMove()) {
								a->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
								if (synced)
									a->NotifyAnimationGraph("IdleForceDefaultState");
								HB_DEBUG("brotherhood: recruit {:08X} still paired at the end of the set - let go", a->GetFormID());
							}
							if (t) {
								if (!t->IsDead())
									FallThenKill(t, a, r.endTag ? r.endTag : "clip length");
								else
									WatchCorpse(t);   // killed by its clip: looked at 1 s on as well (standing still -> ragdoll)
								DropMarkers(t);
							}
							DropMarkers(a);
							Blade(a, false);
							Fight(r, a, pc);
						}
						break;
					}
				case kFight:
					{
						if (r.sureAt > 0. && g_now >= r.sureAt) {
							r.sureAt = -1.;
							if (t && !t->IsDead())
								SureKill(t, a);
						}
						// fighting the player over there or not even aware, does not: none within fLeaveRadius for fLeaveDelay, it goes, in
						// combat or not (and it is not off after the far one meanwhile). Before that (a fight instead of a kill) as it was
						const bool done = r.stabbed || !t || t->IsDead();
						if (!done && a->IsInCombat())
							r.lastFight = g_now;
						if (g_now >= r.nextScan) {
							r.nextScan = g_now + (done ? 0.5 : 1.0);
							auto* e = NearestEnemy(pc, a, done ? cfg.leaveRadius : 2000.f);
							if (done) {
								if (e) {
									r.lastFight = g_now;
									if (!a->IsInCombat())
										a->StartCombat(e);
								} else if (a->IsInCombat())
									a->StopCombat();   // only far ones left: it waits to go, not off after them
							} else if (e && !a->IsInCombat()) {
								a->StartCombat(e);
								r.lastFight = g_now;
							}
						}
						if (g_now - r.lastFight >= cfg.leaveDelay && (done || !NearestEnemy(pc, a, 2000.f)))
							if (!(done && ExitBegin(pc, r, a, t)))   // 11-14: off to a spot the player cannot see, gone there (brotherhood_ledge.inc)
								Leave(r, done ? "its kill done, no enemy near it" : "the fight is over");
						break;
					}
				default:
					break;
				}
			}
			if (changed || std::any_of(g_recruits.begin(), g_recruits.end(), [](const Recruit& r) { return r.st < 0; })) {
				std::erase_if(g_recruits, [](const Recruit& r) { return r.st < 0; });
				SyncIds();
			}
		}

		// ---- the arrow storm
		bool OnScreen(const RE::NiPoint3& p)
		{
			auto* c = RE::Main::WorldRootCamera();
			float x, y, z;
			return c && c->WorldPtToScreenPt3(p, x, y, z, 1e-5f) && z > 0.f && x >= 0.f && x <= 1.f && y >= 0.f && y <= 1.f;
		}

		// from the camera to the point: nothing but an actor in the way
		bool Seen(RE::PlayerCharacter* pc, const RE::NiPoint3& eye, const RE::NiPoint3& p)
		{
			RE::NiPoint3 hit;
			bool         actor = false;
			if (!RayHit(pc, eye, p, hit, &actor))
				return true;
			return actor || hit.GetDistance(p) < 30.f;
		}

		// under the roof: straight up at least fStormIndoorHeight, the four slanted lines 3/4 of it; the arrows then start under the roof
		// (SkyStart). a_room: the least headroom found, for the note
		bool g_stormIndoor = false;
		bool SkyOpen(RE::PlayerCharacter* pc, float& a_room)
		{
			auto from = pc->GetPosition();
			from.z += 130.f;
			auto* cell = pc->GetParentCell();
			g_stormIndoor = cell && cell->IsInteriorCell();
			const float L = g_stormIndoor ? std::max(cfg.stormSky, cfg.stormIndoorHeight * 1.5f) : cfg.stormSky, s = 0.5f, c = 0.866f;
			RE::NiPoint3 hit;
			bool         open = true;
			a_room = L;
			int k = 0;
			for (const auto& d : { RE::NiPoint3{ 0.f, 0.f, 1.f }, RE::NiPoint3{ s, 0.f, c }, RE::NiPoint3{ -s, 0.f, c }, RE::NiPoint3{ 0.f, s, c }, RE::NiPoint3{ 0.f, -s, c } }) {
				const float free = RayHit(pc, from, from + d * L, hit) ? hit.GetDistance(from) : L;
				a_room = std::min(a_room, free);
				if (g_stormIndoor ? free < cfg.stormIndoorHeight * (k == 0 ? 1.f : 0.75f) : free < L)
					open = false;
				++k;
			}
			SKSE::log::info("brotherhood: storm room check - {}, least headroom {:.0f} ({})", g_stormIndoor ? "inside" : "outside", a_room, open ? "open" : "too low");
			return open;
		}

		// what a line meets first (RayHit's, with the reference): nullptr = nothing / not a reference
		bool RayFirst(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, const RE::NiPoint3& a_to, RE::NiPoint3& a_hit, RE::TESObjectREFR*& a_ref)
		{
			a_ref = nullptr;
			auto* cell = pc->GetParentCell();
			auto* world = cell ? cell->GetbhkWorld() : nullptr;
			if (!world)
				return false;
			const float     sc = RE::bhkWorld::GetWorldScale();
			RE::bhkPickData pick;
			pick.rayInput.from = RE::hkVector4(a_from.x * sc, a_from.y * sc, a_from.z * sc, 0.f);
			pick.rayInput.to = RE::hkVector4(a_to.x * sc, a_to.y * sc, a_to.z * sc, 0.f);
			RE::CFilter own{};
			pc->GetCollisionFilterInfo(own);
			pick.rayInput.filterInfo.filter = (own.filter & 0xFFFF0000) | static_cast<std::uint32_t>(RE::COL_LAYER::kLOS);
			world->PickObject(pick);
			if (!pick.rayOutput.HasHit())
				return false;
			a_hit = a_from + (a_to - a_from) * pick.rayOutput.hitFraction;
			a_ref = pick.rayOutput.rootCollidable ? RE::TESHavokUtilities::FindCollidableRef(*pick.rayOutput.rootCollidable) : nullptr;
			return true;
		}

		// a start in the sky this side of the aim point with a clear line down to it (a body arrow: the first thing on its line is that body;
		// a ground arrow: nothing before the ground, no actor at all)
		bool SkyStart(RE::PlayerCharacter* pc, const RE::NiPoint3& to, RE::NiPoint3& from, RE::Actor* a_body)
		{
			RE::NiPoint3       hit;
			RE::TESObjectREFR* ref = nullptr;
			for (int i = 0; i < (g_stormIndoor ? 20 : 12); ++i) {
				const float  az = Rand(0.f, 6.2831853f), el = Rand(0.70f, 1.22f);
				float        d = Rand(1500.f, 2500.f);
				const RE::NiPoint3 dir{ std::cos(az) * std::cos(el), std::sin(az) * std::cos(el), std::sin(el) };
				if (g_stormIndoor) {   // under the roof: as high as that line goes, less a little; too little room that way: another line
					RE::NiPoint3 roof;
					if (RayHit(pc, to + dir * 40.f, to + dir * d, roof)) {
						d = roof.GetDistance(to) - 60.f;
						if (d < std::max(400.f, cfg.stormIndoorHeight * 0.5f))
							continue;
					}
				}
				from = to + dir * d;
				if (!RayFirst(pc, from, to, hit, ref))
					return true;
				if (a_body ? ref == a_body : (!ref || !ref->As<RE::Actor>()) && hit.GetDistance(to) < 25.f)
					return true;
			}
			return false;
		}

		void Storm(RE::PlayerCharacter* pc)
		{
			if (Charge() < 3.f - 1e-3f) {
				Note("Brotherhood: the arrow storm needs all three slots");
				g_shakeAt = g_now;
				return;
			}
			if (!g_stormBow || g_stormAmmoN == 0) {
				Note("Brotherhood: the arrow storm records are missing from the plugin");
				return;
			}
			if (float room = 0.f; !SkyOpen(pc, room)) {
				Note(g_stormIndoor ? "Brotherhood: not open enough here (too low overhead) for the arrow storm" : "Brotherhood: no open sky overhead for the arrow storm");
				g_shakeAt = g_now;
				return;
			}
			auto* cam = RE::PlayerCamera::GetSingleton();
			auto* root = cam ? cam->cameraRoot.get() : nullptr;
			auto* pl = RE::ProcessLists::GetSingleton();
			if (!root || !pl)
				return;
			const auto eye = root->world.translate;
			const auto pp = pc->GetPosition();
			std::vector<std::pair<float, RE::Actor*>> list;
			for (auto& h : pl->highActorHandles) {
				auto  ap = h.get();
				auto* a = ap.get();
				if (!Usable(a, pc) || !IsEnemy(a, pc) || IsSurrendered(a) || SkipGhost(a))   // 11-15 the storm spares one who gave up; 11-30 a ghost (bSkipGhosts)
					continue;
				const float d = a->GetPosition().GetDistance(pp);
				if (d > cfg.stormRange)
					continue;
				auto chest = ChestOf(a);
				auto head = a->GetPosition();
				head.z += a->GetHeight() * 0.92f;
				// was left - and took the other arrows' misses (the 0-damage bow) without dying. Now every enemy in range the camera can see
				// (any way it faces), and outside also one an arrow can reach from the sky (behind cover, its sky open)
				RE::NiPoint3 skyFrom;
				if (!(Seen(pc, eye, chest) || Seen(pc, eye, head) || (!g_stormIndoor && SkyStart(pc, chest, skyFrom, a))))
					continue;
				list.emplace_back(d, a);
			}
			if (list.empty()) {
				Note("Brotherhood: no enemy in sight");
				g_shakeAt = g_now;
				return;
			}
			std::sort(list.begin(), list.end(), [](auto& x, auto& y) { return x.first < y.first; });
			if (static_cast<int>(list.size()) > cfg.stormMax)
				list.resize(cfg.stormMax);
			SetCharge(0.f);
			Call(pc, true);
			g_shots.clear();
			const int   n = static_cast<int>(list.size());
			const int   bodyEach = std::clamp(cfg.stormArrows / std::max(1, n), 1, 3);
			const int   groundBudget = std::max(0, cfg.stormArrows - bodyEach * n);
			// thick near the enemy, thinner further out; still within iStormArrows in all
			const int   groundCap = std::clamp(static_cast<int>(std::lround(8.f * (cfg.stormSpread - 150.f) / 350.f)), 4, 40);
			const int   groundEach = std::min(groundCap, groundBudget / std::max(1, n));
			const float maxD = list.back().first;
			int         sky = 0, fallback = 0;
			for (auto& [d, a] : list) {
				// the far ones are fired first: the arrows come down together
				const double base = 0.2 + 0.6 * (1.0 - (maxD > 1.f ? d / maxD : 1.f));
				double       first = 1e9;
				const auto   V = a->GetPosition();
				const float  hgt = a->GetHeight();
				for (int i = 0; i < bodyEach; ++i) {
					auto to = i == 0 ? ChestOf(a) : V + RE::NiPoint3{ Rand(-12.f, 12.f), Rand(-12.f, 12.f), hgt * Rand(0.3f, 0.9f) };
					Shot s;
					s.to = to;
					s.body = true;
					s.ammo = std::uniform_int_distribution<int>(0, g_stormAmmoN - 1)(g_rng);
					s.at = g_now + base + Rand(0.f, 0.18f);
					if (SkyStart(pc, to, s.from, a))
						++sky;
					else {   // under a roof of its own: from over the player's shoulder, if that line meets it first (it dies on time either way)
						s.from = pp + RE::NiPoint3{ 0.f, 0.f, 420.f };
						RE::NiPoint3       hit;
						RE::TESObjectREFR* ref = nullptr;
						if (RayFirst(pc, s.from, to, hit, ref) && ref != a)
							s.at = -1.;   // not fired
						else
							++fallback;
					}
					if (s.at < 0.) {
						first = std::min(first, g_now + base + 0.5);
						continue;
					}
					first = std::min(first, s.at + static_cast<double>(s.from.GetDistance(to) / kStormSpeed));
					g_shots.push_back(s);
				}
				for (int i = 0; i < groundEach; ++i) {
					const float az = Rand(0.f, 6.2831853f), rr = Rand(150.f, cfg.stormSpread);
					auto g = V + RE::NiPoint3{ std::cos(az) * rr, std::sin(az) * rr, 0.f };
					auto up = g, down = g;
					up.z += 300.f + rr * 0.5f;     // further out the ground may be higher or lower than the enemy's feet (a slope)
					down.z -= 400.f + rr * 0.5f;
					RE::NiPoint3 hit;
					bool actor = false;
					if (!RayHit(pc, up, down, hit, &actor) || actor)
						continue;
					// at the player's feet (an arrow stuck in the player). Was: 120 clear of every one not an enemy (ClearOfFriends)
					if (hit.GetDistance(pp) < 180.f)
						continue;
					Shot s;
					s.to = hit;
					s.ammo = std::uniform_int_distribution<int>(0, g_stormAmmoN - 1)(g_rng);
					s.at = g_now + base + Rand(-0.1f, 0.3f);
					if (!SkyStart(pc, hit, s.from, nullptr))
						continue;
					g_shots.push_back(s);
				}
				g_doom.push_back({ a->GetHandle(), first + 0.35 });   // its hit had time to come
				g_stormVictims.push_back(a->GetFormID());
			}
			Event("HB_ArrowStorm", "", static_cast<float>(n), pc);
			SKSE::log::info("brotherhood: arrow storm on {} enemies, {} arrows ({} body each, from the sky {} / over the shoulder {}; up to {} on the ground within {:.0f} of each)", n,
				g_shots.size(), bodyEach, sky, fallback, groundEach, cfg.stormSpread);
		}

		void UpdateStorm(RE::PlayerCharacter* pc)
		{
			if (!g_shots.empty()) {
				for (auto& s : g_shots) {
					if (s.at > g_now)
						continue;
					s.at = 1e18;
					auto fly = s.to - s.from;
					if (fly.Unitize() < 1.f)
						continue;
					RE::Projectile::ProjectileRot rot{ std::atan2(-fly.z, std::sqrt(fly.x * fly.x + fly.y * fly.y)), std::atan2(fly.x, fly.y) };
					RE::ProjectileHandle ph;
					RE::Projectile::LaunchArrow(&ph, pc, g_stormAmmo[s.ammo], s.body && g_stormKill ? g_stormKill : g_stormBow, s.from, rot);
					FlyStraight(ph, kStormSpeed);   // 12-25: they came down at a half (the game's own settings: a seventh) of the speed the hits are timed for
				}
				std::erase_if(g_shots, [](const Shot& s) { return s.at > 1e17; });
			}
			// the lethal arrows' hits: the engine dealt the bow's 300 - one of the doomed still alive gets the rest from the player (a real
			// hit's damage: armour, difficulty, a dragon's hide do not save it). An essential one goes down instead
			std::vector<RE::ActorHandle> hits;
			{
				std::scoped_lock lk(g_stormHitMx);
				hits.swap(g_stormHits);
			}
			for (auto& h : hits) {
				auto a = h.get();
				if (!a || a->IsDead())
					continue;
				const bool doomed = std::any_of(g_doom.begin(), g_doom.end(), [&](const Doom& d) { return d.who == h; });
				const float hp = a->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth);
				// follower, a bystander) never had the hit (ApplyHitOther drops it: BhStormSpare)
				if (!doomed && (!IsEnemy(a.get(), pc) || IsSurrendered(a.get()) || IsFriend(a.get()) || SkipGhost(a.get()))) {
					SKSE::log::info("brotherhood: a storm arrow hit {:08X} '{}' - not an enemy, spared (health {:.0f})", a->GetFormID(), a->GetName(), hp);
					continue;
				}
				a->DoDamage(hp * 4.f + 50.f, pc, false);
				SKSE::log::info("brotherhood: storm arrow hit {:08X} '{}': health {:.0f} -> {:.0f}, {}", a->GetFormID(), a->GetName(), hp,
					a->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth), a->IsDead() ? "dead" : a->IsEssential() ? "essential: down" : "STILL ALIVE");
			}
			if (!g_doom.empty()) {
				const auto pp = pc->GetPosition();
				for (auto& d : g_doom) {
					if (d.at > g_now)
						continue;
					auto a = d.who.get();
					if (!a || a->IsDead() || !a->Is3DLoaded() || a->AsActorState()->IsBleedingOut()) {
						d.at = 1e18;
						continue;
					}
					if (d.tries >= kStormRetries) {
						// handling, an arrow through it); before this it was left alive
						const float hp = a->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth);
						a->DoDamage(hp * 4.f + 50.f, pc, false);
						SKSE::log::info("brotherhood: {:08X} '{}' still alive after {} more storm arrow(s) - killed without a hit: health {:.0f} -> {:.0f}, {}", a->GetFormID(),
							a->GetName(), d.tries, hp, a->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth), a->IsDead() ? "dead" : a->IsEssential() ? "essential: down" : "STILL ALIVE");
						d.at = 1e18;
						continue;
					}
					// another arrow at where it is now: from the sky, else over the player's shoulder
					++d.tries;
					Shot s;
					s.to = ChestOf(a.get());
					s.body = true;
					s.ammo = std::uniform_int_distribution<int>(0, g_stormAmmoN - 1)(g_rng);
					s.at = g_now;
					const char* how = "the sky";
					if (!SkyStart(pc, s.to, s.from, a.get())) {
						s.from = pp + RE::NiPoint3{ 0.f, 0.f, 420.f };
						how = "over the player's shoulder";
					}
					g_shots.push_back(s);
					d.at = g_now + s.from.GetDistance(s.to) / kStormSpeed + 0.35;
					SKSE::log::info("brotherhood: {:08X} '{}' still alive - storm arrow {} more at it from {}", a->GetFormID(), a->GetName(), d.tries, how);
				}
				std::erase_if(g_doom, [](const Doom& d) { return d.at > 1e17; });
			}
		}

		void Regen()
		{
			auto* cal = RE::Calendar::GetSingleton();
			if (!g_charge || !g_lastDay || !cal)
				return;
			const float now = cal->GetDaysPassed();
			const float d = now - g_lastDay->value;
			if (g_lastDay->value <= 0.f || d < 0.f || d > 3650.f) {   // a new game / a load of an older save / the console
				g_lastDay->value = now;
				return;
			}
			if (d < 1.f / 1440.f)   // a game minute
				return;
			g_lastDay->value = now;
			const float before = Charge();
			if (before >= 3.f)
				return;
			SetCharge(before + d * 24.f * 3.f / cfg.hoursToFull);
		}
	}

	// ---- HitSink (any thread): a lethal storm arrow's hit, finished in UpdateStorm. True: it was one
	bool BhStormHit(const RE::TESHitEvent* e)
	{
		using namespace bh;
		// 11-24: the 0-damage bow's arrows too (the ground ones, the body arrows of an older ESP): an enemy they hit dies (UpdateStorm)
		if (!e || !e->target || !((g_stormKill && e->source == g_stormKill->GetFormID()) || (g_stormBow && e->source == g_stormBow->GetFormID())))
			return false;
		if (auto* t = e->target->As<RE::Actor>()) {
			std::scoped_lock lk(g_stormHitMx);
			g_stormHits.push_back(t->GetHandle());
		}
		return true;
	}

	// are aimed: one fighting at the target's side, the player, a bystander can be in the way. Only enemies take them; anyone else, never
	bool BhStormSpare(RE::Actor* a_victim, const RE::HitData& a_hit)
	{
		using namespace bh;
		if (!a_victim || !a_hit.weapon || !((g_stormKill && a_hit.weapon == g_stormKill) || (g_stormBow && a_hit.weapon == g_stormBow)))
			return false;
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (a_victim != pc && !IsFriend(a_victim) && IsEnemy(a_victim, pc) && !IsSurrendered(a_victim) && !SkipGhost(a_victim))
			return false;
		static double lastLog = -1e9;
		if (g_now - lastLog > 0.5)
			SKSE::log::info("brotherhood: a storm arrow on {:08X} '{}' dropped - {}", a_victim->GetFormID(), a_victim->GetName(),
				a_victim == pc ? "the player" : IsFriend(a_victim) ? "on the player's side" : "not an enemy");
		lastLog = g_now;
		return true;
	}

	// ---- the gamepad's Y with LT held (and the keyboard key): from ThrowFilter, before the throwables see it
	void BhPad(RE::ButtonEvent* b);

	// the frame (OnFrame, main thread)
	void BhUpdate(RE::PlayerCharacter* pc, float delta)
	{
		using namespace bh;
		if (!g_ready)
			return;
		static double regenAcc = 0.;
		regenAcc += delta;
		if (regenAcc >= 0.5) {
			regenAcc = 0.;
			Regen();
		}
		MembersTick(pc);       // 11-19: HB_BhActive, the power
		MembersLoadTick();
		if (pc && !g_loaded.load())
			UpdateFalls(pc);
		if (g_loaded.exchange(false)) {
			g_falls.clear();
			ScanMembers();
			// the ones a save kept: the plain recruits go, the members home (their own place is not known any more: the editor's)
			auto [map, lock] = RE::TESForm::GetAllForms();
			std::vector<RE::Actor*> stray;
			{
				RE::BSReadLockGuard l(lock);
				if (map)
					for (auto& [id, f] : *map)
						if (auto* a = MapActor(f); a && !a->IsDisabled() &&
							(IsRecruitBase(a) || (g_faction && a->IsInFaction(g_faction))))
							stray.push_back(a);
			}
			g_loadAt = g_now;
			for (auto* a : stray) {
				Recruit r;
				r.self = a->GetHandle();
				r.member = !IsRecruitBase(a);
				r.visible = true;
				r.slForbiddenAdded = r.member && g_slForbidden && a->IsInFaction(g_slForbidden);   // ours most likely (a save cannot tell)
				if (r.member) {   // 11-19: lent things / buff / essential undone now, home once the roster has given the markers
					MemberCleanSaved(a);
					r.deferHome = true;
				}
				Gone(r);
			}
			{   // 11-19 any member a save kept with our temp faction (left without its Brotherhood faction somehow)
				std::vector<RE::ActorHandle> list;
				{
					std::scoped_lock lk(g_memMx);
					list = g_members;
				}
				for (auto& h : list)
					if (auto m = h.get(); m && g_tempFaction && m->IsInFaction(g_tempFaction))
						MemberCleanSaved(m.get());
			}
			if (!stray.empty())
				SKSE::log::info("brotherhood: {} recruit(s) from the save sent away", stray.size());
		}
		if (g_held && !g_used) {
			if (!g_kbHeld && !g_ltRaw.load() && g_now - g_ltUpAt.load() >= g_cfg.triggerDebounce) {
				g_used = true;   // LT let go first: nothing
				SKSE::log::info("brotherhood: LT up {:.2f} s into LT + Y - nothing", g_now - g_downAt);
			} else if (g_now - g_downAt >= cfg.holdTime) {
				g_used = true;
				g_stormed = true;
				SKSE::log::info("brotherhood: LT + Y held {:.2f} s - the arrow storm asked (charge {:.2f})", g_now - g_downAt, Charge());
				const char* why = nullptr;
				if (Busy(pc, &why))
					SKSE::log::info("brotherhood: storm not now ({})", why ? why : "?");
				else
					Storm(pc);
			}
		}
		if (g_reqSummon.exchange(false)) {
			const char* why = nullptr;
			if (Busy(pc, &why))
				SKSE::log::info("brotherhood: no call now ({})", why ? why : "?");
			else
				Summon(pc);
		}
		Update(pc, delta);
		UpdateStorm(pc);
		// the gauge
		{
			std::scoped_lock lk(hbui::g_mx2);
			auto& h = hbui::g_bh;
			h.on = cfg.gauge && cfg.enable && g_active && g_charge && WearsBracer(pc) && ThrowInGame();   // 11-21 g_active
			h.charge = Charge();
			h.bright = pc->IsInCombat() || g_ltRaw.load() || g_held || g_now - g_changedAt < 5.;
			h.hold = g_held && (!g_used || g_stormed) ? static_cast<float>(std::clamp((g_now - g_downAt) / cfg.holdTime, 0., 1.)) : -1.f;
			h.shake = static_cast<float>(g_now - g_shakeAt);
			h.flash = static_cast<float>(g_now - g_flashAt);
			h.flashSlot = g_flashSlot;
			h.offsetY = cfg.offsetY;
		}
	}

	// TESDeathEvent: an enemy the player killed fills 1/20 of the gauge (not the recruits' kills, not the storm's)
	class BhDeathSink : public RE::BSTEventSink<RE::TESDeathEvent>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(const RE::TESDeathEvent* e, RE::BSTEventSource<RE::TESDeathEvent>*) override
		{
			using namespace bh;
			auto* pc = RE::PlayerCharacter::GetSingleton();
			if (!e || !pc || !g_ready || !e->actorDying || !e->actorKiller || e->actorKiller.get() != pc)
				return RE::BSEventNotifyControl::kContinue;
			auto* a = e->actorDying->As<RE::Actor>();
			if (!a || a == pc)
				return RE::BSEventNotifyControl::kContinue;
			const auto id = a->GetFormID();
			if (std::find(g_counted.begin(), g_counted.end(), id) != g_counted.end())
				return RE::BSEventNotifyControl::kContinue;
			g_counted.push_back(id);
			if (g_counted.size() > 256)
				g_counted.erase(g_counted.begin(), g_counted.begin() + 128);
			if (std::find(g_stormVictims.begin(), g_stormVictims.end(), id) != g_stormVictims.end())
				return RE::BSEventNotifyControl::kContinue;
			if (BhIsRecruit(a) || a->IsCommandedActor() || a->IsPlayerTeammate() || !IsEnemy(a, pc))
				return RE::BSEventNotifyControl::kContinue;
			const float before = Charge();
			SetCharge(before + cfg.perKill);
			HB_DEBUG("brotherhood: {:08X} '{}' killed by the player: gauge {:.2f} -> {:.2f}", id, a->GetName(), before, Charge());
			return RE::BSEventNotifyControl::kContinue;
		}
	} g_bhDeathSink;

	void BhInit()
	{
		using namespace bh;
		auto* dh = RE::TESDataHandler::GetSingleton();
		g_charge = Look<RE::TESGlobal>(kChargeID);
		g_lastDay = Look<RE::TESGlobal>(kLastDayID);
		g_kwRecruit = Look<RE::BGSKeyword>(kKwID);
		g_faction = Look<RE::TESFaction>(kFactionID);
		g_memberFaction = Look<RE::TESFaction>(kMemberFactionID);
		g_base = Look<RE::TESNPC>(kRecruitID);
		g_stormBow = Look<RE::TESObjectWEAP>(kStormBowID);
		g_sndStormWhistle = Look<RE::BGSSoundDescriptorForm>(0xA11);
		g_stormKill = Look<RE::TESObjectWEAP>(kStormLethalID);   // an older ESP: none - the body arrows come off the 0-damage bow, and only the retries are left
		g_stormAmmoN = 0;
		for (int i = 0; i < kStormAmmoCount; ++i)
			if (auto* am = Look<RE::TESAmmo>(kStormAmmo0 + i))
				g_stormAmmo[g_stormAmmoN++] = am;
		g_shimmer = RE::TESForm::LookupByID<RE::TESEffectShader>(kShimmerID);
		std::error_code ec;
		g_acAssets = std::filesystem::exists("Data\\meshes\\ac2_ezio\\cuirass_1.nif", ec) && std::filesystem::exists("Data\\meshes\\ac2_ezio_f\\cuirass_1.nif", ec) &&
		             std::filesystem::exists("Data\\meshes\\weapons\\Altair`s sword\\Altair`s sword.nif", ec);
		g_ready = g_charge && g_lastDay && g_base && g_faction;
		MembersInit();   // 11-19
		if (auto* src = RE::ScriptEventSourceHolder::GetSingleton())
			src->AddEventSink<RE::TESDeathEvent>(&g_bhDeathSink);
		SKSE::log::info("brotherhood: {} (gauge {} recruit {} storm bow {} arrows {} shimmer {} scene factions {}/{}); AC Renaissance robe meshes {} - {}", g_ready ? "ready" : "OFF - the ESP is older",
			g_charge != nullptr, g_base != nullptr, g_stormBow != nullptr, g_stormAmmoN, g_shimmer != nullptr, g_slAnimating != nullptr, g_slForbidden != nullptr,
			g_acAssets ? "found" : "not installed", g_acAssets && !cfg.forceShrouded ? "the AC look" : "the vanilla shrouded look");
	}

	void BhPreSave()   // 11-21: kSaveGame, before the save is written
	{
		using namespace bh;
		// 11-21 b (the fourth quest's QA): a load drops g_recruits without handing anyone back - a quest's own NPC (keep: Laura, a
		// (MembersLoadTick) looks at g_faction only. Nothing of ours is written into a save now: all off before it, on next frame
		for (auto& r : g_recruits)
			if (auto a = r.self.get()) {
				LedgeSaveOff(r, a.get());
				if (g_slForbidden && r.slForbiddenAdded && !r.slReadd && a->IsInFaction(g_slForbidden)) {
					a->AddToFaction(g_slForbidden, -1);
					r.slReadd = true;
				}
			}
	}

	void BhPreLoad()
	{
		using namespace bh;
		// 11-19 QA (15): members out right now are put back as they were before another save comes in (essential flag, buff,
		// lent robe / bracer / sword) - the save may not hold these actors, and the next game would keep what we did to them
		for (auto& r : g_recruits)
			if (r.member && r.dressed)
				if (auto a = r.self.get()) {
					MemberUndress(r, a.get(), false);
					a->SetAlpha(1.f);
					SKSE::log::info("brotherhood: member {:08X} put back before a load", a->GetFormID());
				}
		g_recruits.clear();
		SyncIds();
		for (auto& g : g_guardActs)
			g = nullptr;
		g_shots.clear();
		g_doom.clear();
		g_stormVictims.clear();
		{
			std::scoped_lock lk(g_stormHitMx);
			g_stormHits.clear();
		}
		g_counted.clear();
		{
			std::scoped_lock lk(g_memMx);
			g_members.clear();
		}
		g_membersScanned = false;
		{   // 11-19 the next save's roster sends its own markers
			std::scoped_lock lk(g_memMx);
			g_homes.clear();
		}
		g_rosterSynced = false;
		g_strayMembers.clear();
		g_activeAt = -1e9;
		g_held = g_kbHeld = g_used = g_stormed = false;
		g_reqSummon = false;
		g_poseAt = -1e9;
		LedgeReset();
	}

	void BhPostLoad()
	{
		bh::g_loaded = true;
	}

	namespace bhpex
	{
		bool AddMember(RE::StaticFunctionTag*, RE::Actor* a, std::int32_t rank)
		{
			if (!a || !bh::g_memberFaction || a->IsPlayerRef())
				return false;
			const auto h = a->GetHandle();
			const auto rk = static_cast<std::int8_t>(std::clamp(rank, 0, 10));
			SKSE::GetTaskInterface()->AddTask([h, rk]() {
				if (auto x = h.get()) {
					x->AddToFaction(bh::g_memberFaction, rk);
					std::scoped_lock lk(bh::g_memMx);
					if (std::none_of(bh::g_members.begin(), bh::g_members.end(), [&](const RE::ActorHandle& m) { return m == h; }))
						bh::g_members.push_back(h);
					SKSE::log::info("brotherhood: {:08X} '{}' joined (rank {})", x->GetFormID(), x->GetName(), rk);
				}
			});
			return true;
		}
		bool RemoveMember(RE::StaticFunctionTag*, RE::Actor* a)
		{
			if (!a || !bh::g_memberFaction)
				return false;
			const auto h = a->GetHandle();
			SKSE::GetTaskInterface()->AddTask([h]() {
				if (auto x = h.get())
					x->AddToFaction(bh::g_memberFaction, -1);
				std::scoped_lock lk(bh::g_memMx);
				std::erase_if(bh::g_members, [&](const RE::ActorHandle& m) { return m == h; });
			});
			return true;
		}
		bool IsMember(RE::StaticFunctionTag*, RE::Actor* a)
		{
			return a && bh::g_memberFaction && a->IsInFaction(bh::g_memberFaction);
		}
		std::vector<RE::Actor*> GetMembers(RE::StaticFunctionTag*)
		{
			std::vector<RE::ActorHandle> list;
			{
				std::scoped_lock lk(bh::g_memMx);
				list = bh::g_members;
			}
			std::vector<RE::Actor*> out;
			for (auto& h : list)
				if (auto a = h.get())
					out.push_back(a.get());
			return out;
		}
		bool IsSummoned(RE::StaticFunctionTag*, RE::Actor* a)
		{
			if (!a)
				return false;
			std::scoped_lock lk(bh::g_recMx);
			return std::find(bh::g_recIds.begin(), bh::g_recIds.end(), a->GetFormID()) != bh::g_recIds.end();
		}
		float GetCharge(RE::StaticFunctionTag*) { return bh::Charge(); }
		void  SetCharge(RE::StaticFunctionTag*, float v)
		{
			SKSE::GetTaskInterface()->AddTask([v]() { bh::SetCharge(v); });
		}
		bool SummonOn(RE::StaticFunctionTag*, RE::Actor* t)
		{
			if (!t)
				return false;
			const auto h = t->GetHandle();
			SKSE::GetTaskInterface()->AddTask([h]() {
				auto* pc = RE::PlayerCharacter::GetSingleton();
				if (auto x = h.get(); x && pc && !bh::Busy(pc, nullptr))
					bh::Summon(pc, x.get());
			});
			return true;
		}
		// 11-17 Ezio's third quest: the recruits' kills for a script
		void QuestCall(RE::ActorHandle a_target, RE::ActorHandle a_who, bool a_kill, bool a_noAir = false, bool a_hasFrom = false, RE::NiPoint3 a_from = {},
			bool a_dispose = false)
		{
			auto* pc = RE::PlayerCharacter::GetSingleton();
			auto  t = a_target.get();
			auto  w = a_who.get();
			if (!pc || !t || t->IsDead() || !bh::g_ready) {
				SKSE::log::info("brotherhood: quest call refused ({})", !bh::g_ready ? "records missing" : "no target");
				if (a_kill && t)
					bh::Event("HB_QuestKillDone", "", 0.f, t.get());
				return;
			}
			bh::g_quest = { true, a_kill, w ? w.get() : nullptr, a_noAir, a_hasFrom, a_from, a_dispose };
			const auto before = bh::g_recruits.size();
			bh::Summon(pc, t.get());
			bh::g_quest = {};
			SKSE::log::info("brotherhood: quest {} on {:08X} '{}' by {} - {}", a_kill ? "kill" : "recruit", t->GetFormID(), t->GetName(),
				w ? w->GetName() : "a recruit", bh::g_recruits.size() > before ? "under way" : "refused");
			if (bh::g_recruits.size() == before && a_kill)
				bh::Event("HB_QuestKillDone", "", 0.f, t.get());
		}
		bool QuestSummon(RE::StaticFunctionTag*, RE::Actor* a_target, RE::Actor* a_who)
		{
			if (!a_target)
				return false;
			const auto t = a_target->GetHandle();
			const auto w = a_who ? a_who->GetHandle() : RE::ActorHandle{};
			SKSE::GetTaskInterface()->AddTask([t, w]() { QuestCall(t, w, false); });
			return bh::g_ready;
		}
		// 11-19 (Ezio quest three): as QuestSummon; abAir false = no ledge / air kill; akFrom set = the ground kill's run in starts at
		// akFrom's spot (akWho already standing there: no jump), not at a hidden spot the DLL picks
		bool QuestSummonEx(RE::StaticFunctionTag*, RE::Actor* a_target, RE::Actor* a_who, bool a_air, RE::TESObjectREFR* a_from, bool a_keep)
		{
			if (!a_target)
				return false;
			const auto t = a_target->GetHandle();
			const auto w = a_who ? a_who->GetHandle() : RE::ActorHandle{};
			const bool hasFrom = a_from != nullptr;
			const auto from = a_from ? a_from->GetPosition() : RE::NiPoint3{};
			SKSE::GetTaskInterface()->AddTask([t, w, a_air, hasFrom, from, a_keep]() { QuestCall(t, w, false, !a_air, hasFrom, from, !a_keep && w); });
			return bh::g_ready;
		}
		bool QuestKill(RE::StaticFunctionTag*, RE::Actor* a_killer, RE::Actor* a_victim, RE::TESObjectREFR* a_ledge)
		{
			if (!a_killer || !a_victim)
				return false;
			if (a_ledge)
				SKSE::log::info("brotherhood: quest kill - the ledge marker at {:.0f},{:.0f},{:.0f}", a_ledge->GetPositionX(), a_ledge->GetPositionY(), a_ledge->GetPositionZ());
			const auto t = a_victim->GetHandle();
			const auto w = a_killer->GetHandle();
			SKSE::GetTaskInterface()->AddTask([t, w]() { QuestCall(t, w, true); });
			return bh::g_ready;
		}
		// 3.0.1 [Quest] iEzioStart: when Ezio's first quest begins (HBQ_EzioQuestScript asks until it does)
		std::int32_t EzioStart(RE::StaticFunctionTag*) { return g_cfg.ezioStart; }
		bool Register(RE::BSScript::IVirtualMachine* vm)
		{
			constexpr const char* c = "HiddenBladeBH";
			vm->RegisterFunction("EzioStart", c, EzioStart, true);
			vm->RegisterFunction("QuestSummon", c, QuestSummon);
			vm->RegisterFunction("QuestSummonEx", c, QuestSummonEx);   // 11-19
			vm->RegisterFunction("QuestKill", c, QuestKill);
			vm->RegisterFunction("AddMember", c, AddMember);
			vm->RegisterFunction("RemoveMember", c, RemoveMember);
			vm->RegisterFunction("IsMember", c, IsMember);
			vm->RegisterFunction("GetMembers", c, GetMembers);
			vm->RegisterFunction("IsSummoned", c, IsSummoned);
			vm->RegisterFunction("GetCharge", c, GetCharge);
			vm->RegisterFunction("SetCharge", c, SetCharge);
			vm->RegisterFunction("SummonOn", c, SummonOn);
			bh::mem::Register(vm);   // 11-19 the roster's natives
			return true;
		}
	}
