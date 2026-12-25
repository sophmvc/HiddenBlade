	// ---- the hidden gun (11-08): LT + RT held = aim, RT let go = fire, LT let go = called off ------------------------------
	// Both arms are written over whatever runs (absolute locals, from gun_pose.py), the legs are left to the animation, so one walks while aiming. In 3rd person the rest of the
	// aim is the spine's: the error of the arm against the crosshair goes into Spine1 + Spine2, so the whole upper body turns as one and the right hand stays on the left wrist.
	// 1st person: the arms alone (the camera hangs on the head). No camera work: as with a bow, the body only faces where the camera looks
#include "gun_pose.inc"
#include "xbow_pose.inc"
	static_assert(kXbowFrames == kGunRecoilFrames, "the crossbow's clip runs on the gun's clock");
	// line of the shot closing twice as fast". Item 5 of the gun: LT + RB held aims (the tool chosen with LB + X), RB let go fires. The bolt is
	// the one equipped, else the best one carried; the launcher is Dawnguard's crossbow (DLC1CrossBow, 0x801): the engine's own arrow, damage by
	// the bolt + that crossbow + Archery and its perks, the bolt's own projectile
	constexpr int   kXbowItem = 5;
	constexpr float kXbowTurn = 1.40f;   // 3rd person: the body turned right this far (rad, ~80 deg), its left side to the aim
	constexpr float kXbowLookMax = 1.90f;
	                                         // 11-23 1.50 -> 1.90: walking backward the walk's own head / spine turn came on top and the cap held the face off)
	constexpr float kXbowLookNear = 800.f;   // 11-23 an aim point nearer the head than this: taken further along the camera's ray (the face)
	// 11-22 the crossbow's model at g_cfg.xbowScale about this point of its frame (crossbow_shape.py): the front of the mount pad, on top of the bracer -
	// the bow arms stay by the hand and the pad on the bracer
	constexpr float kXbowAnchor[3] = { 11.0f, -1.0f, 4.12f };
	constexpr float kXbowPivot[3] = { 0.0f, -1.0f, 0.0f };   // 11-23 the forearm's axis in LLt2's frame (the bracer's middle line, y -1 z 0)
	// beside the hidden blade - then "hugging the wrist, sitting on the bracer, closer to the blade's mechanism": on the mechanism's thumb-side
	// for exactly this placement - change one, rebuild the other)
	constexpr float kXbowRoll = -140.f * 0.0174532925f;
	constexpr float kXbowTilt = 7.f * 0.0174532925f;   // 11-25 its front let down about its own Y through kXbowAnchor (the mechanism tapers to the wrist)
	constexpr float kXbowLift = -0.14f;                 // 11-25 then along its own up (after the roll)
	constexpr float kXbowLiftM = 0.75f;                 // 11-25 a man's: bracer_l_m.nif is the same mesh a size up (1 to 1.4 units further out) - lifted
	                                                    // this much instead, with its own fitted model (crossbow_*_m.nif, crossbow_shape.py MOUNT_LIFT_M)
	constexpr float kXbowShift = -3.0f;                 // 11-25 and back along the forearm (LLt2's X): the bow's pins over the bracer's front, not out over the hand
	inline std::atomic<double> g_xbowShotAt{ -1e9 };   // 11-22 the last bolt out (main thread): its hit gets g_cfg.xbowBonus (HitSink); its launch noise muted (MuteNoise, any thread)
	// (fired; the reload cut short or the arm put down before it was done): the next raise does the reload first. No sound of its own (bow-like)
	inline bool     g_xbowLoaded = true;   // under g_mx
	constexpr float kXbowLoadedAt = 1.48f;   // the clip's string home (gun_pose.py: the slide home)
	constexpr float kXbowReloadFrom = 0.45f;   // a reload owed at the raise: the clip from here (the arm coming in from the aim)
	// reload (Dawnguard's crossbow's, in place of the gun's slide and click). Dawnguard.esm: WPNCrossbowAim 018B75, WPNCrossbowSheatheSD 017ECA,
	// WPNCrossbowReload 008E3A; with the bracer's own spring (the blade's out / in)
	inline RE::BGSSoundDescriptorForm* XbowSound(int a_which)
	{
		static RE::BGSSoundDescriptorForm* s[3] = {};
		static bool tried = false;
		if (!tried) {
			tried = true;
			if (auto* dh = RE::TESDataHandler::GetSingleton()) {
				constexpr RE::FormID kIDs[3] = { 0x018B75, 0x017ECA, 0x008E3A };
				for (int i = 0; i < 3; ++i)
					s[i] = dh->LookupForm<RE::BGSSoundDescriptorForm>(kIDs[i], "Dawnguard.esm");
			}
			SKSE::log::info("crossbow: sounds aim {} sheathe {} reload {}", s[0] ? "found" : "missing", s[1] ? "found" : "missing", s[2] ? "found" : "missing");
		}
		return a_which >= 0 && a_which < 3 ? s[a_which] : nullptr;
	}
	inline RE::TESObjectWEAP* XbowWeap()
	{
		static RE::TESObjectWEAP* w = []() -> RE::TESObjectWEAP* {
			auto* dh = RE::TESDataHandler::GetSingleton();
			auto* f = dh ? dh->LookupForm<RE::TESObjectWEAP>(0x801, "Dawnguard.esm") : nullptr;
			SKSE::log::info("crossbow: Dawnguard's crossbow {}", f ? "found" : "NOT found - no crossbow");
			return f;
		}();
		return w;
	}
	// the equipped bolt; none equipped (or arrows): the best bolt carried. a_count: how many of it
	inline RE::TESAmmo* XbowBolt(RE::PlayerCharacter* pc, int* a_count = nullptr)
	{
		auto inv = pc->GetInventoryCounts([](RE::TESBoundObject& o) { return o.Is(RE::FormType::Ammo); });
		RE::TESAmmo* best = nullptr;
		int          n = 0;
		// 11-22 QA: TESObjectREFR's wrapper (vtable 0x9E). CommonLib-NG's Actor::GetCurrentAmmo goes to 0x9F, which is GetDecalGroup in the game
		// (1.5.97 looked at): the equipped bolt was never found, and a decal group came back read as ammo
		if (auto* eq = pc->TESObjectREFR::GetCurrentAmmo(); eq && eq->IsBolt())
			if (auto it = inv.find(eq); it != inv.end() && it->second > 0) {
				best = eq;
				n = it->second;
			}
		if (!best)
			for (auto& [o, c] : inv) {
				auto* a = o ? o->As<RE::TESAmmo>() : nullptr;
				if (a && c > 0 && a->IsBolt() && a->GetPlayable() && (!best || a->GetRuntimeData().data.damage > best->GetRuntimeData().data.damage)) {
					best = a;
					n = c;
				}
			}
		if (a_count)
			*a_count = n;
		return best;
	}

	constexpr float kGunRaise = 0.34f;    // the arm up
	constexpr float kGunLower = 0.40f;    // ... and down, after the shot / called off
	constexpr float kGunReAim = 0.30f;    // from wherever the reload was, back on the aim
	constexpr float kGunRightLag = 0.20f; // of the raise: the left arm goes out first, the right hand reaches for it (and lets go first on the way down)
	constexpr float kGunMaxSpine = 1.05f; // radians of spine correction, at most
	constexpr float kGunNearAim = 250.f;  // 11-19 the aim's point nearer the shoulder than this: taken further along the camera's ray
	constexpr float kGunLean = 0.14f;     // the upper body thrown back by the shot, radians
	// 11-09 the reload (gun_pose.py: the same clip goes on from the recoil): the left arm comes down, the right hand on its bracer, the head turns to the left hand, the sound
	constexpr float kGunRecoilEnd = 0.46f;
	constexpr float kGunSlideSoundAt = 0.94f;    // the hand starts along the bracer
	constexpr float kGunReloadSoundAt = 1.02f;   // clicks 0.05 and 0.42-0.59 s in: on the draw (the key at 1.20) and the slide going home (1.48)
	constexpr float kGunNeedleLean = 0.25f;      // of kGunLean
	constexpr float kGunReloadEnd = 1.96f;
	constexpr float kGunHunch = 0.13f;     // the upper body over the wrist, radians
	constexpr float kGunLookMax = 1.05f;   // the neck + head turn, at most
	constexpr float kGunFlashTime = 0.075f;
	constexpr const char* kGunFlashNif = "HiddenBlade\\throw\\muzzle_flash.nif";   // bl_muzzle_nif.py: +Y along the shot

	struct GunRun
	{
		int             state = 0;     // 0 none, 1 aiming, 2 recoil, 3 lowering
		float           w = 0.f;       // how far the pose is in
		float           t = 0.f;       // recoil time
		float           fromT = 0.f;   // back up for the next shot: the clip time it came from ...
		bool            fromReload = false;
		float           xf = 1.f;      // ... and how far it has crossed to the aim, 1 = done
		bool            reload = false;   // bullets left: the clip goes on into the reload
		int             item = -1;        // what it shoots: -1 the lead shot, 2 / 3 a needle (11-09: small kick, no flash)
		bool            queued = false;   // RT let go before the arm was up
		float           lock = 0.f;    // the reticle closing on the target, 0..1
		RE::ActorHandle target;
		RE::NiPoint3    aim;           // where the crosshair points (world)
		RE::NiPoint3    aimDir;        // 11-19 the camera's ray through it (unit; zero = none)
		RE::NiPoint3    spineAxis{ 0.f, 0.f, 1.f };
		float           spineAngle = 0.f;   // kept through the recoil
		RE::NiPoint3    spineRV;       // the same as axis * angle, followed smoothly
		bool            spineSet = false;
		double          poseAt = 0.;
		RE::NiPoint3    leanAxis{ 1.f, 0.f, 0.f };
		float           spineHeading = 0.f;   // 11-11 the body's heading when spineAxis was last measured: the axis turns with the body after that
		bool            tdm = false;   // TDM's directional movement held off
		bool            hidWeapon = false;
		bool            flick = false; // 11-11 the flick's gun branch: aimed at its target, fired once the body is round, no reload, no reticle
		float           aimT = 0.f;    // 11-11 how long on the aim with the arm up (a needle needs fNeedleAimTime)
	} g_gun;   // under g_mx

	struct GunHud
	{
		bool  on = false, target = false, tooFar = false;
		float x = 0.5f, y = 0.5f, lock = 0.f;
		// 11-11 the line of the shot: short white lines round it closing in as the aim locks (screen 0..1: x0 y0 x1 y1), one line at the lock
		int   lines = 0;
		float line[32][4]{};
		float lineAlpha = 0.f;
	};
	std::mutex g_gunHudMx;
	GunHud     g_gunHud;   // under g_gunHudMx (render thread reads it)
	double     g_gunNext = -1e9;   // no shot before this
	double     g_gunFarSaid = -1e9;
	std::atomic<bool> g_gunWant{ false };   // the press came (main thread)

	RE::TESObjectWEAP*          g_gunBow = nullptr;
	RE::TESAmmo*                g_gunAmmo = nullptr;
	RE::TESObjectMISC*          g_gunBullet = nullptr;
	RE::BGSSoundDescriptorForm* g_sndGunFire = nullptr;
	RE::BGSSoundDescriptorForm* g_sndGunReload = nullptr;
	RE::BGSSoundDescriptorForm* g_sndGunFireOut = nullptr;   // outdoors: the crisper one
	RE::BGSSoundDescriptorForm* g_sndGunSlide = nullptr;
	RE::BGSSoundDescriptorForm* g_sndGunDry = nullptr;       // pulled with nothing to fire
	RE::BGSSoundDescriptorForm* g_sndNeedleFire = nullptr;
	std::atomic<int>            g_gunReqItem{ -1 };          // what g_gunWant is asking for
	RE::TESBoundObject*         g_gunLight = nullptr;

	// the flash: hung under the player's root (as the smoke bomb's ring, drawn in both views), held where the shot left, gone in a few frames. Main thread
	struct GunFlash
	{
		RE::NiPointer<RE::NiAVObject> node;
		RE::NiPointer<RE::NiNode>     host;
		RE::NiPoint3                  at;
		RE::NiMatrix3                 rot;
		double                        born = 0.;
		float                         scale = 1.f;
	} g_gunFlash;

	// main thread only, like every write of g_gun.state; ThrowBusy calls it under g_mx, so no lock here
	bool GunBusy()
	{
		return g_gun.state != 0;
	}

	// LT counted as held / the RT press taken: a release only counts after fTriggerDebounce (the triggers bounce: Down, Up 0.02 s later, Down again)
	void UpdateChord(RE::PlayerCharacter* pc)
	{
		const double now = g_now;
		if (g_ltRaw && now - g_ltSeen > 0.5) {   // its release was lost to a menu
			g_ltRaw = false;
			g_ltUpAt = now - 1.;
		}
		if (g_rtRaw && now - g_rtSeen > 0.5) {
			g_rtRaw = false;
			g_rtUpAt = now - 1.;
		}
		const bool ltUp = !g_ltRaw && now - g_ltUpAt >= g_cfg.triggerDebounce;
		const bool rtUp = !g_rtRaw && now - g_rtUpAt >= g_cfg.triggerDebounce;
		if (g_chBlockStop.exchange(false) && (pc->IsBlocking() || pc->AsActorState()->actorState2.wantBlocking)) {
			pc->NotifyAnimationGraph("blockStop");
			pc->AsActorState()->actorState2.wantBlocking = 0;
			SKSE::log::info("chord: the game's block let go");
		}
		// RT before LT: both let go together is a shot
		if (g_rtSwallow && rtUp) {
			g_rtSwallow = false;
			g_gunFireReq = true;
			g_rtNeedleHeld = false;   // 11-22 QA: a needle on RT goes on the debounced release
		}
		if (g_ltChord && ltUp) {
			if (g_chThrowing.exchange(false)) {
				g_throwCancel = true;
				g_thCharging = false;
				g_thAimHeld = false;
				SKSE::log::info("chord: LT let go, the throw called off");
			}
			g_gunCancelReq = true;
			g_ltChord = false;
			std::scoped_lock lk(g_mx);
			g_side[kL].released = -1e9;   // and no blade for the linger time
		}
	}

	RE::NiMatrix3 GunAxisAngle(const RE::NiPoint3& a, float ang)
	{
		const float c = std::cos(ang), s = std::sin(ang), t = 1.f - c;
		RE::NiMatrix3 m;
		m.entry[0][0] = t * a.x * a.x + c;
		m.entry[0][1] = t * a.x * a.y - s * a.z;
		m.entry[0][2] = t * a.x * a.z + s * a.y;
		m.entry[1][0] = t * a.x * a.y + s * a.z;
		m.entry[1][1] = t * a.y * a.y + c;
		m.entry[1][2] = t * a.y * a.z - s * a.x;
		m.entry[2][0] = t * a.x * a.z - s * a.y;
		m.entry[2][1] = t * a.y * a.z + s * a.x;
		m.entry[2][2] = t * a.z * a.z + c;
		return m;
	}

	// a_turn (world) added at a bone: its parent's world and its local as they stand now
	void GunTurnBone(RE::NiAVObject* o, const RE::NiMatrix3& a_turn)
	{
		if (!o || !o->parent)
			return;
		const auto& P = o->parent->world.rotate;
		o->local.rotate = P.Transpose() * a_turn * P * o->local.rotate;
	}

	// 11-22 how far into the reload the crossbow is (under g_mx): its right hand on it, the face off the aim, the drawn weapon out of the way. In from
	inline float XbowReloadW()
	{
		if (g_gun.item != kXbowItem)
			return 0.f;
		const auto sm = [](float x) {
			x = std::clamp(x, 0.f, 1.f);
			return x * x * (3.f - 2.f * x);
		};
		if (g_gun.state >= 2 && g_gun.reload)
			return sm((g_gun.t - 0.50f) / 0.25f);
		if (g_gun.state == 1 && g_gun.fromReload)
			return 1.f - sm(g_gun.xf);
		return 0.f;
	}

	// under g_mx, right after the animation (PoseFingers)
	void GunPose()
	{
		if (g_gun.w <= 0.001f)
			return;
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
		// the arm goes in from the shoulder down, the right one after the left: not every joint at once along a straight blend
		static constexpr float kBoneLag[8] = { 0.f, 0.05f, 0.05f, 0.05f, 0.11f, 0.11f, 0.11f, 0.14f };
		const float g = g_gun.w;
		const auto  boneW = [&](int a_side, int a_k) { return smooth((g - (a_side == 1 ? kGunRightLag : 0.f) - kBoneLag[a_k]) / (1.f - kGunRightLag - kBoneLag[7])); };
		const float w = smooth(g);
		const auto  frameOf = [](float a_t) {
			const float at = std::min(a_t * kGunFps, static_cast<float>(kGunRecoilFrames - 1));
			const int   i = std::clamp(static_cast<int>(at), 0, kGunRecoilFrames - 2);
			return std::pair<int, float>{ i, at - static_cast<float>(i) };
		};
		const auto [i, u] = frameOf(g_gun.t);
		const auto [i0, u0] = frameOf(g_gun.fromT);
		const float xf = smooth(g_gun.xf);
		const auto  clip = [&](const float (*a_pose)[16][9], int a_bone) {
			auto m = Slerp(mat(a_pose[i][a_bone]), mat(a_pose[i + 1][a_bone]), u);
			return xf < 1.f ? Slerp(Slerp(mat(a_pose[i0][a_bone]), mat(a_pose[i0 + 1][a_bone]), u0), m, xf) : m;
		};
		const bool xbow = g_gun.item == kXbowItem;
		const float xbowReloadW = XbowReloadW();   // 11-22
		if (xbow) {   // 11-21 side-on (3rd person): the whole body turned on the COM, the heading and the camera as they are
			auto* cam0 = RE::PlayerCamera::GetSingleton();
			if (cam0 && !cam0->IsInFirstPerson())
				if (auto* com = g_nodes.gunCom.get(); com && com->parent) {
					GunTurnBone(com, GunAxisAngle(RE::NiPoint3{ 0.f, 0.f, 1.f }, -kXbowTurn * w));
					smpg::PoseUpdate(com);
				}
		}
		for (int r = 0; r < 2; ++r) {
			// 11-23 the crossbow in 1st person: kXbow1P (the needle clip's, the aim lower and turned: its top in sight - xbow_pose.py keys_xbow1p)
			const auto* pose = xbow ? (r == 0 ? kXbow3P : kXbow1P) : g_gun.item >= 0 ? (r == 0 ? kGunNeedle3P : kGunNeedle1P) : (r == 0 ? kGunRecoil3P : kGunRecoil1P);
			if (r == 0 && g_gun.flick && g_flickAnimOn)
				continue;   // 11-12 the flick's clip has the 3rd-person arms
			RE::NiAVObject* tops[2] = { r == 0 ? g_nodes.block3P[0].get() : g_nodes.guard[0].get(), g_nodes.throwArm[r][0].get() };
			for (int s = 0; s < 2; ++s) {
				if (!tops[s] || !tops[s]->parent)
					continue;
				// person), but for the reload (xbowReloadW: the right hand on the crossbow)
				const float sideW = xbow && s == 1 ? xbowReloadW : 1.f;
				if (sideW <= 0.001f)
					continue;
				for (int k = 0; k < 8; ++k) {
					auto* o = s == 0 ? (r == 0 ? g_nodes.block3P[k].get() : g_nodes.guard[k].get()) : g_nodes.throwArm[r][k].get();
					if (o)
						o->local.rotate = Slerp(o->local.rotate, clip(pose, s * 8 + k), boneW(s, k) * sideW);
				}
				// (xbow_pose.py fist_table: kGunFingers' fist eased off per joint; 3rd person's binds sit further curled)
				for (int k = 0; k < 15; ++k)
					if (auto* n = g_nodes.finger[r][s == 0 ? kL : kR][k].get())
						n->local.rotate = Slerp(n->local.rotate, mat(xbow && s == 0 ? kXbowFist[r][k] : kGunFingers[s * 15 + k]), boneW(s, 7) * sideW);
				RE::NiUpdateData ud{};
				smpg::PoseUpdate(tops[s]);   // clavicle down: arm, twist, hand, fingers
			}
		}
		g_snap1P[kL].valid = g_snap1P[kR].valid = false;   // ReassertFirstPersonHand must not put the open hands back over it
		if (g_gun.flick && g_flickAnimOn)
			return;   // ... and the spine, the lean
		auto* cam = RE::PlayerCamera::GetSingleton();
		auto* s1 = g_nodes.gunSpine[0].get();
		auto* s2 = g_nodes.gunSpine[1].get();
		if (!cam || cam->IsInFirstPerson() || !s1 || !s2 || !s1->parent)
			return;
		RE::NiUpdateData ud{};
		smpg::PoseUpdate(s1);   // this frame's world for all that hangs under it, with the arms as just written
		auto* upper = g_nodes.block3P[1].get();
		auto* hand = g_nodes.block3P[7].get();
		auto* top = g_nodes.block3P[0].get();
		if (g_gun.state == 1 && upper && hand && top) {
			// 11-09: the error is the one of the finished aim. Measured on the arm halfway up it was huge, and the spine wrung itself for it all through the raise
			RE::NiMatrix3 was[8];
			const auto* aimPose = xbow ? kXbow3P[0] : g_gun.item >= 0 ? kGunNeedle3P[0] : kGunRecoil3P[0];
			for (int k = 0; k < 8; ++k)
				if (auto* o = g_nodes.block3P[k].get()) {
					was[k] = o->local.rotate;
					o->local.rotate = mat(aimPose[k]);
				}
			smpg::PoseUpdate(top);
			auto cur = hand->world.translate - upper->world.translate;
			auto want = g_gun.aim - upper->world.translate;
			// under (or behind) the shoulder, and the shoulder's own bob on the walk / the breath swings the direction to it - and the spine with it,
			// up to 60 deg. A point that close is taken further along the camera's ray (the crosshair stays on it), kGunNearAim off the shoulder
			const float nearAt = want.Length();
			if (nearAt < kGunNearAim && g_gun.aimDir.SqrLength() > 0.5f)
				want = g_gun.aim + g_gun.aimDir * (kGunNearAim - nearAt) - upper->world.translate;
			{   // the log, once a second while aiming: how close the point came and how much the spine's correction turned in a frame
				static double saidAt = -1e9;
				static float  minNear = 1e9f, maxStep = 0.f, minAng = 1e9f, maxAng = 0.f;
				static RE::NiPoint3 lastRV;
				minNear = std::min(minNear, nearAt);
				minAng = std::min(minAng, g_gun.spineAngle);
				maxAng = std::max(maxAng, g_gun.spineAngle);
				if (g_gun.spineSet)
					maxStep = std::max(maxStep, (g_gun.spineRV - lastRV).Length());
				lastRV = g_gun.spineRV;
				if (g_now - saidAt >= 1.) {
					SKSE::log::info("gun pose: the aim's point {:.0f} units off the shoulder at the closest (under {:.0f} taken further along the ray), "
									"spine correction {:.0f}..{:.0f} deg, changed up to {:.1f} deg in a frame",
						minNear, kGunNearAim, minAng / 0.0174533f, maxAng / 0.0174533f, maxStep / 0.0174533f);
					saidAt = g_now;
					minNear = minAng = 1e9f;
					maxStep = maxAng = 0.f;
				}
			}
			for (int k = 0; k < 8; ++k)
				if (auto* o = g_nodes.block3P[k].get())
					o->local.rotate = was[k];
			smpg::PoseUpdate(top);
			RE::NiPoint3 rv{};
			if (cur.Unitize() > 0.f && want.Unitize() > 0.f) {
				auto axis = cur.Cross(want);
				const float len = axis.Unitize();
				if (len > 1e-5f)
					rv = axis * std::min(std::atan2(len, cur.Dot(want)), kGunMaxSpine);
			}
			// followed, not copied: the crosshair's point jumps as it crosses an edge
			const float dt = std::clamp(static_cast<float>(g_now - g_gun.poseAt), 0.f, 0.05f);
			g_gun.poseAt = g_now;
			g_gun.spineRV = g_gun.spineSet ? g_gun.spineRV + (rv - g_gun.spineRV) * (1.f - std::exp(-dt / 0.05f)) : rv;
			g_gun.spineSet = true;
			auto axis = g_gun.spineRV;
			g_gun.spineAngle = axis.Unitize();
			if (g_gun.spineAngle > 1e-5f)
				g_gun.spineAxis = axis;
			g_gun.spineHeading = g_heading;
		}
		// thrown back by the shot, then (the reload) over the wrist; the aim's correction goes out of the spine as the arm comes down
		struct Upper
		{
			float lean, spine, look;
		};
		const auto upperAt = [&](float a_t, bool a_reload, bool a_shot) {
			Upper v{ 0.f, 1.f, 0.f };
			if (a_shot)
				v.lean = kGunLean * (g_gun.item >= 0 ? kGunNeedleLean : 1.f) * smooth(a_t / 0.12f) * (1.f - smooth((a_t - 0.24f) / 0.55f));
			if (a_reload) {
				v.lean -= kGunHunch * smooth((a_t - 0.46f) / 0.42f);
				v.spine = 1.f - smooth((a_t - 0.30f) / 0.60f);
				v.look = smooth((a_t - 0.52f) / 0.36f);
			}
			return v;
		};
		auto v = upperAt(g_gun.t, g_gun.reload, g_gun.state >= 2);
		if (xf < 1.f) {
			const auto f = upperAt(g_gun.fromT, g_gun.fromReload, true);
			v = { f.lean + (v.lean - f.lean) * xf, f.spine + (v.spine - f.spine) * xf, f.look + (v.look - f.look) * xf };
		}
		if (g_gun.state == 1)
			v.lean += 0.007f * std::sin(static_cast<float>(g_now) * 1.7f);   // a breath: both arms ride on the spine, so the hand stays on the wrist
		const float lean = v.lean * w;
		const float ang = g_gun.spineAngle * w * v.spine;
		// turn again after the recoil: walking off, the same turns went on in a direction the body no longer faced. Now the body's own: the spine's
		// axis turned on by as much as the body has turned since, the lean about the body's right as it is now
		const RE::NiPoint3 upZ{ 0.f, 0.f, 1.f };
		const auto spineAxisNow = GunAxisAngle(upZ, -(g_heading - g_gun.spineHeading)) * g_gun.spineAxis;   // heading + is clockwise, about up + is counter
		const RE::NiPoint3 leanAxisNow{ std::cos(g_heading), -std::sin(g_heading), 0.f };
		auto  turn = GunAxisAngle(spineAxisNow, ang * 0.5f);
		if (lean != 0.f)
			turn = GunAxisAngle(leanAxisNow, lean * 0.5f) * turn;
		auto* head = g_nodes.gunHead.get();
		const bool keepHead = head && head->parent;
		const auto headWas = keepHead ? head->parent->world.rotate * head->local.rotate : RE::NiMatrix3{};
		GunTurnBone(s1, turn);
		GunTurnBone(s2, turn);   // half each: the same turn, in the frame of the parent as it stood
		smpg::PoseUpdate(s1);
		if (keepHead) {   // the head stays looking where it looked
			head->local.rotate = head->parent->world.rotate.Transpose() * headWas;
			smpg::PoseUpdate(head);
			// the reload: neck and head turn to the left hand, half each (the head's local +Y is its face, skeleton_female)
			const float look = v.look * w;
			auto* neck = g_nodes.gunNeck.get();
			if (look > 0.001f && hand && neck) {   // 11-09: not head->parent: XPMSE's skeletons have CME Neck between the two
				auto fwd = head->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
				auto want = hand->world.translate - head->world.translate;
				if (fwd.Unitize() > 0.f && want.Unitize() > 0.f) {
					auto axis = fwd.Cross(want);
					const float len = axis.Unitize();
					if (len > 1e-5f) {
						const auto half = GunAxisAngle(axis, std::min(std::atan2(len, fwd.Dot(want)), kGunLookMax) * look * 0.5f);
						GunTurnBone(neck, half);
						smpg::PoseUpdate(neck);
						GunTurnBone(head, half);
						smpg::PoseUpdate(head);
					}
				}
			}
			// half each, toward the aim's point; with the arm's weight, so it comes and goes with the raise and the lowering
			if (xbow && neck && w * (1.f - xbowReloadW) > 0.001f && g_gun.aim.SqrLength() > 1.f) {   // 11-22 off the aim through the reload (the reload's own look: the left hand)
				auto fwd = head->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
				// then (the ground near the feet, something close by) - the head turned to that near point, off to the side of the camera's line. A near
				// point is taken further along the camera's ray (as the spine's, kGunNearAim): the face stays on the line the crosshair is on
				auto target = g_gun.aim;
				if (g_gun.aimDir.SqrLength() > 0.5f)
					if (const float d = (target - head->world.translate).Length(); d < kXbowLookNear)
						target += g_gun.aimDir * (kXbowLookNear - d);
				auto want = target - head->world.translate;
				if (want.Length() > 50.f && fwd.Unitize() > 0.f && want.Unitize() > 0.f) {
					auto axis = fwd.Cross(want);
					const float len = axis.Unitize();
					if (len > 1e-5f) {
						const auto half = GunAxisAngle(axis, std::min(std::atan2(len, fwd.Dot(want)), kXbowLookMax) * w * (1.f - xbowReloadW) * 0.5f);
						GunTurnBone(neck, half);
						smpg::PoseUpdate(neck);
						GunTurnBone(head, half);
						smpg::PoseUpdate(head);
					}
				}
			}
		}
	}

	int GunOwned(RE::PlayerCharacter* pc, int a_item)
	{
		if (a_item == kXbowItem) {   // 11-21 the bolts
			int n = 0;
			XbowBolt(pc, &n);
			return n;
		}
		RE::TESObjectMISC* m = a_item >= 0 ? g_throwMisc[a_item] : g_gunBullet;
		if (!m)
			return 0;
		auto inv = pc->GetInventoryCounts([m](RE::TESBoundObject& o) { return &o == m; });
		auto it = inv.find(m);
		return it != inv.end() ? it->second : 0;
	}

	bool GunDryPress(RE::PlayerCharacter* pc, const char* a_what)
	{
		if (g_cfg.throwFree)
			return false;
		const int item = g_gunReqItem.load();
		if (GunOwned(pc, item) > 0)
			return false;
		g_gunWant = false;
		g_gunNext = g_now + 0.25;
		Play(g_sndGunDry, pc->Get3D());
		PlayerNote(item == 2 ? HbTr("no_sleep", "No sleep needles left") : item == 3 ? HbTr("no_frenzy", "No frenzy needles left") : item == kXbowItem ? HbTr("no_bolt", "No bolts left") : HbTr("no_bullet", "No bullets left"));
		SKSE::log::info("gun: dry, item {} - {}", item, a_what);
		return true;
	}

	// TDM: while a bow is drawn its directional movement is off and the body faces the crosshair; the gun gets the same by asking for it (RequestDisableDirectionalMovement is
	// slot 4 of IVTDM1, Release... slot 8, by the interface's order: slots 2, 3 are the two read in TdmLockedTarget, checked by disassembly)
	void GunTdmHold(bool a_on)
	{
		static void* api = []() -> void* {
			auto* mod = GetModuleHandleA("TrueDirectionalMovement.dll");
			auto  req = mod ? reinterpret_cast<void* (*)(std::uint8_t)>(GetProcAddress(mod, "RequestPluginAPI")) : nullptr;
			return req ? req(0) : nullptr;
		}();
		if (!api)
			return;
		auto** vt = *reinterpret_cast<void***>(api);
		const auto h = SKSE::GetPluginHandle();
		const auto res = reinterpret_cast<std::uint8_t (*)(void*, SKSE::PluginHandle)>(vt[a_on ? 4 : 8])(api, h);
		SKSE::log::info("gun: TDM directional movement {} (result {})", a_on ? "off" : "back on", res);
	}

	// where the crosshair points; who it points at (the TDM lock, else the nearest to the crosshair within fGunCone, in sight)
	// crosshair and HasLineOfSight - and the lock went back to 0 the frame it was not: a step, the target moving, one failed sight check. Now the
	// one picked is held while it stays within kGunKeepCone x fCone (15 deg at least) and its sight is not lost for longer than kGunSightGrace
	constexpr float kGunKeepCone = 2.5f;
	constexpr float kGunSightGrace = 0.4f;
	double          g_gunSightLostAt = -1.;   // when the held target was last out of sight (< 0: in sight)
	RE::ActorHandle g_gunHeld;

	void GunLook(RE::PlayerCharacter* pc, RE::NiPoint3& a_aim, RE::Actor*& a_who, bool& a_far)
	{
		a_who = nullptr;
		a_far = false;
		auto* cam = RE::PlayerCamera::GetSingleton();
		auto* root = cam ? cam->cameraRoot.get() : nullptr;
		if (!root)
			return;
		const auto eye = root->world.translate;
		const auto fwd = root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
		RE::NiPoint3 hit;
		a_aim = RayHit(pc, eye, eye + fwd * g_cfg.gunRange, hit) ? hit : eye + fwd * g_cfg.gunRange;
		if (auto* locked = TdmLockedTarget(); locked && !locked->IsDead()) {
			a_who = locked;
			a_far = ChestOf(locked).GetDistance(pc->GetPosition()) > g_cfg.gunRange;
			g_gunHeld = locked->GetHandle();
			g_gunSightLostAt = -1.;
			return;
		}
		// the one already picked, held
		{
			auto  hp = g_gunHeld.get();
			auto* h = hp.get();
			bool  keep = false;
			if (h && !h->IsDead() && h->Is3DLoaded()) {
				const auto  to = ChestOf(h) - eye;
				const float dist = to.Length();
				const float keepDeg = std::max(15.f, g_cfg.gunCone * kGunKeepCone);
				if (dist >= 1.f && dist <= g_cfg.gunRange * 1.6f && to.Dot(fwd) / dist > std::cos(keepDeg * 3.14159265f / 180.f)) {
					bool los = false;
					if (pc->HasLineOfSight(h, los)) {
						g_gunSightLostAt = -1.;
						keep = true;
					} else {
						if (g_gunSightLostAt < 0.)
							g_gunSightLostAt = g_now;
						keep = g_now - g_gunSightLostAt < kGunSightGrace;
					}
				}
			}
			if (keep) {
				a_who = h;
				a_far = h->GetPosition().GetDistance(pc->GetPosition()) > g_cfg.gunRange;
				return;
			}
			if (h)
				SKSE::log::info("gun: aim let go of {:08X} '{}' (off the crosshair / out of sight)", h->GetFormID(), h->GetName());
			g_gunHeld = {};
			g_gunSightLostAt = -1.;
		}
		float best = std::cos(g_cfg.gunCone * 3.14159265f / 180.f);
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return;
		for (auto& h : pl->highActorHandles) {
			auto  ap = h.get();
			auto* a = ap.get();
			if (!a || a == pc || a->IsDead() || !a->Is3DLoaded() || IsFriend(a))
				continue;
			const auto to = ChestOf(a) - eye;
			const float dist = to.Length();
			if (dist < 1.f || dist > g_cfg.gunRange * 1.6f)
				continue;
			const float c = to.Dot(fwd) / dist;
			bool los = false;
			if (c > best && pc->HasLineOfSight(a, los)) {
				best = c;
				a_who = a;
			}
		}
		if (a_who) {
			a_far = a_who->GetPosition().GetDistance(pc->GetPosition()) > g_cfg.gunRange;
			g_gunHeld = a_who->GetHandle();
			g_gunSightLostAt = -1.;
			SKSE::log::info("gun: aim picked {:08X} '{}'", a_who->GetFormID(), a_who->GetName());
		}
	}

	// the needles leave from the left wrist with the right hand on it: LT + RB has checked that the left hand is empty (ChordReady), a keyboard key has not
	bool GunNeedleAllowed(RE::PlayerCharacter* pc)
	{
		if (HandEmpty(pc, kL))
			return true;
		MinorNote(HbTr("left_hand", "The left hand must be empty"));
		SKSE::log::info("gun: a needle asked for with something in the left hand");
		return false;
	}

	void GunFlashDrop()
	{
		auto& f = g_gunFlash;
		if (f.node && f.host && f.node->parent == f.host.get())
			f.host->DetachChild(f.node.get());
		f.node.reset();
		f.host.reset();
	}

	void GunFlashUpdate()
	{
		auto& f = g_gunFlash;
		if (!f.node)
			return;
		const float a = static_cast<float>((g_now - f.born) / kGunFlashTime);
		if (a >= 1.f || !f.host || f.node->parent != f.host.get()) {
			GunFlashDrop();
			return;
		}
		PlaceWorld(f.node.get(), f.at, f.rot, f.scale * (0.85f + 0.45f * a));
		RE::NiUpdateData ud{};
		f.node->Update(ud);
	}

	void GunFlashStart(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at, const RE::NiPoint3& a_dir)
	{
		GunFlashDrop();
		auto* host = WorldParent(pc);
		auto* cam = RE::PlayerCamera::GetSingleton();
		if (host) {
			auto& f = g_gunFlash;
			f.node.reset(LoadModel(kGunFlashNif));
			if (f.node) {
				auto x = std::abs(a_dir.z) < 0.98f ? a_dir.Cross(RE::NiPoint3{ 0.f, 0.f, 1.f }) : RE::NiPoint3{ 1.f, 0.f, 0.f };
				x.Unitize();
				static std::minstd_rand rng{ std::random_device{}() };
				const float roll = std::uniform_real_distribution<float>(0.f, 6.2831853f)(rng);
				f.rot = GunAxisAngle(a_dir, roll) * Axes(x, a_dir, x.Cross(a_dir));
				f.at = a_at;
				f.born = g_now;
				f.scale = cam && cam->IsInFirstPerson() ? 0.55f : 1.f;   // an arm's length from the eye
				host->AttachChild(f.node.get(), true);
				f.host.reset(host);
				GunFlashUpdate();
			} else
				SKSE::log::warn("gun: {} not loaded, no flash", kGunFlashNif);
		}
		// and what it lights up round about, for as long
		auto* cell = pc->GetParentCell();
		auto* dh = RE::TESDataHandler::GetSingleton();
		if (cell && dh && g_gunLight) {
			auto h = dh->CreateReferenceAtLocation(g_gunLight, a_at, RE::NiPoint3{}, cell, pc->GetWorldspace(), nullptr, nullptr, RE::ObjectRefHandle(), false, true);
			if (h.get())
				g_smokeFxRefs.push_back({ h, g_now + 0.09 });
		}
	}

	// Now the same model, not a reference at all (nothing placed in the world, nothing a killmove can trip on): hung under the player's root like the flash, the DLL moves, grows and thins it
	constexpr const char* kGunSmokeNif = "effects\\ambient\\fxsmokesmokelgvol.nif";
	constexpr float kGunSmokeLife = 2.8f;
	struct GunPuff
	{
		RE::NiPointer<RE::NiAVObject> node;
		RE::NiPointer<RE::NiNode>     host;
		RE::NiPoint3                  at, drift;
		double                        born = 0.;
		float                         scale = 1.f, peak = 1.f;
		bool                          owned = false;
	};
	std::vector<GunPuff> g_gunPuffs;   // main thread

	void GunPuffsClear()
	{
		for (auto& p : g_gunPuffs)
			if (p.node && p.host && p.node->parent == p.host.get())
				p.host->DetachChild(p.node.get());
		g_gunPuffs.clear();
	}

	void GunPuffsUpdate()
	{
		const auto smooth = [](float x) {
			x = std::clamp(x, 0.f, 1.f);
			return x * x * (3.f - 2.f * x);
		};
		for (auto it = g_gunPuffs.begin(); it != g_gunPuffs.end();) {
			const float age = static_cast<float>(g_now - it->born);
			if (age >= kGunSmokeLife || !it->host || it->node->parent != it->host.get()) {
				if (it->host && it->node->parent == it->host.get())
					it->host->DetachChild(it->node.get());
				it = g_gunPuffs.erase(it);
				continue;
			}
			const float life = age / kGunSmokeLife;
			// out fast and slowing down as the air takes it, a little upward all along
			const float go = 1.f - (1.f - life) * (1.f - life);
			PlaceWorld(it->node.get(), it->at + it->drift * go + RE::NiPoint3{ 0.f, 0.f, 36.f * life }, RE::NiMatrix3{}, it->scale * (0.42f + 0.58f * go));
			RE::NiUpdateData ud{};
			it->node->Update(ud);
			FxSetAlpha(it->node.get(), it->peak * smooth(age / 0.07f) * (1.f - smooth((age - 0.3f) / (kGunSmokeLife - 0.3f))), !it->owned);
			it->owned = true;
			++it;
		}
	}

	void GunPuffStart(RE::PlayerCharacter* pc, const RE::NiPoint3& a_at, const RE::NiPoint3& a_dir)
	{
		auto* host = WorldParent(pc);
		if (!host)
			return;
		static std::minstd_rand rng{ std::random_device{}() };
		std::uniform_real_distribution<float> r(-1.f, 1.f);
		const float base = g_cfg.gunSmokeScale / 100.f;
		for (int i = 0; i < 2; ++i) {   // one where it leaves the muzzle, one thrown ahead with the shot
			while (g_gunPuffs.size() >= 8) {
				auto& o = g_gunPuffs.front();
				if (o.host && o.node->parent == o.host.get())
					o.host->DetachChild(o.node.get());
				g_gunPuffs.erase(g_gunPuffs.begin());
			}
			GunPuff p;
			p.node.reset(LoadModel(kGunSmokeNif));
			if (!p.node) {
				SKSE::log::warn("gun: {} not loaded, no smoke", kGunSmokeNif);
				return;
			}
			if (auto* marker = p.node->GetObjectByName("EditorMarker"))   // a placed object has it taken off by the game, a bare model does not
				marker->SetAppCulled(true);
			p.at = a_at + a_dir * (i == 0 ? 10.f : 26.f);
			p.drift = a_dir * (i == 0 ? 34.f : 78.f) + RE::NiPoint3{ r(rng) * 10.f, r(rng) * 10.f, r(rng) * 6.f };
			p.born = g_now;
			p.scale = base * (i == 0 ? 0.8f : 1.f);
			p.peak = i == 0 ? 0.85f : 1.f;
			host->AttachChild(p.node.get(), true);
			p.host.reset(host);
			g_gunPuffs.push_back(p);
		}
		GunPuffsUpdate();
	}

	void GunApply(RE::ActorHandle a_who, bool a_flagged, bool a_blocked, bool a_noEngineHit)
	{
		auto* me = RE::PlayerCharacter::GetSingleton();
		auto  ta = a_who.get();
		if (!me || !ta || ta->IsDead())
			return;
		if (ward::Turn(ta.get(), "the hidden gun's shot"))   // 11-17 the ring of deflection
			return;
		if (IsFriend(ta.get())) {   // 11-20 a follower in the bullet's way: nothing added to the engine's hit (it was "caught unarmed": dead)
			SKSE::log::info("gun: {:08X} '{}' is on the player's side - nothing added to the engine's hit", ta->GetFormID(), ta->GetName());
			return;
		}
		RangedKillOnExit tell{ ta.get(), "gun" };
		if (g_now < g_gunSureUntil && ta->GetHandle() == g_gunSure) {   // 11-11 the flick's gun branch: it kills (an essential one: knocked out)
			g_gunSureUntil = -1e9;
			g_flickHitAt = g_now;
			if (ta->IsEssential())
				ta->DoDamage(ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f, me, true);
			else
				SureKill(ta.get(), me);
			me->AddSkillExperience(RE::ActorValue::kArchery, 10.f);
			SKSE::log::info("flick gun: hit {:08X} '{}' - {}{}", ta->GetFormID(), ta->GetName(), ta->IsDead() ? "killed" : "knocked out / alive", a_noEngineHit ? " (no engine hit: applied directly)" : "");
			return;
		}
		if (g_cfg.killUnarmed && (!g_kwNPC || ta->HasKeyword(g_kwNPC)) && !ta->AsActorState()->IsWeaponDrawn()) {
			if (ta->IsEssential())
				ta->DoDamage(ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f, me, true);
			else
				SureKill(ta.get(), me);
			me->AddSkillExperience(RE::ActorValue::kArchery, 8.f);
			SKSE::log::info("gun: hit {:08X} '{}' with no weapon drawn - {}{}", ta->GetFormID(), ta->GetName(), ta->IsDead() ? "killed" : "knocked out", a_noEngineHit ? " (no engine hit)" : "");
			if (a_noEngineHit && !ta->IsDead() && !ta->IsInCombat() && !ta->IsPlayerTeammate())
				ta->StartCombat(me);
			return;
		}
		const bool sneak = a_flagged || (me->IsSneaking() && ta->RequestDetectionLevel(me) <= 0);
		if (sneak && g_cfg.throwSneakKill && HumanoidPrey(ta.get())) {
			if (ta->IsEssential())
				ta->DoDamage(ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f, me, true);
			else
				SureKill(ta.get(), me);
			me->AddSkillExperience(RE::ActorValue::kArchery, 10.f);
			SKSE::log::info("gun: hit {:08X} '{}' unseen (sneak attack{}) - {}{}", ta->GetFormID(), ta->GetName(), a_flagged ? ", flagged" : "", ta->IsDead() ? "killed" : "knocked out",
				a_noEngineHit ? " (no engine hit)" : "");
			return;
		}
		auto*  bow = RE::TESForm::LookupByID<RE::TESObjectWEAP>(0x03B562);   // Longbow: what the perks' conditions look at
		float  v = g_cfg.gunDamage * (1.f + me->AsActorValueOwner()->GetActorValue(RE::ActorValue::kArchery) * g_cfg.gunArchery);
		if (bow)
			RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModAttackDamage, me, bow, ta.get(), &v);
		float sneakMult = 1.f;
		if (sneak) {
			auto* gs = RE::GameSettingCollection::GetSingleton();
			auto* s = gs ? gs->GetSetting("fCombatSneakBowMult") : nullptr;
			sneakMult = s ? s->GetFloat() : 2.f;
			if (bow)
				RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModSneakAttackMult, me, bow, ta.get(), &sneakMult);
			v *= sneakMult;
		}
		v *= 1.f - std::clamp(ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kDamageResist) * 0.0012f, 0.f, 0.8f);
		if (a_blocked)
			v *= 0.3f;
		const float was = ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth);
		ta->DoDamage(v, me, false);
		me->AddSkillExperience(RE::ActorValue::kArchery, 8.f);
		if (!ta->IsDead() && g_cfg.gunStagger > 0.f && !ta->IsInKillMove()) {
			const float h = ta->GetHeadingAngle(me->GetPosition(), false);
			ta->SetGraphVariableFloat("staggerDirection", (h >= 0.f ? h : 360.f + h) / 360.f);
			ta->SetGraphVariableFloat("staggerMagnitude", g_cfg.gunStagger);
			const bool went = ta->NotifyAnimationGraph("staggerStart");
			SKSE::log::info("gun: {:08X} staggered ({})", ta->GetFormID(), went ? "taken" : "its graph turned it down");
		}
		SKSE::log::info("gun: hit {:08X} '{}' {:.1f}, health {:.1f} -> {:.1f}{}{}{}", ta->GetFormID(), ta->GetName(), v, was, ta->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth), sneak ? fmt::format(", sneak x{:.1f}", sneakMult) : std::string(), a_blocked ? ", blocked" : "", a_noEngineHit ? ", NO ENGINE HIT: applied directly" : "");
		if (a_noEngineHit && !ta->IsDead() && !ta->IsInCombat() && !ta->IsPlayerTeammate())
			ta->StartCombat(me);   // what the arrow's hit would have done
	}

	// empty model). So who gets hit is decided here, along the line of the shot; the arrow only starts just in front of that one, as a real, ordinary arrow: the hit reaction, the blood
	// and the "attacked" all the engine's. If its hit still has not come after a moment, the damage goes in anyway
	constexpr float kGunPointBlank = 45.f;
	struct GunPending
	{
		RE::ActorHandle who;
		double          by = 0.;
		bool            on = false;
	} g_gunPending;   // main thread

	RE::Actor* GunVictim(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, const RE::NiPoint3& a_aim, RE::Actor* a_locked, RE::NiPoint3& a_at)
	{
		const auto inSight = [&](const RE::NiPoint3& p) {
			RE::NiPoint3 hit;
			bool isActor = false;
			return !RayHit(pc, a_from, p, hit, &isActor) || isActor || hit.GetDistance(p) < 40.f;
		};
		if (a_locked) {
			a_at = ChestOf(a_locked);
			return inSight(a_at) ? a_locked : nullptr;
		}
		auto dir = a_aim - a_from;
		const float len = dir.Unitize();
		if (len <= 0.f)
			return nullptr;
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return nullptr;
		RE::Actor* best = nullptr;
		float      bestT = len + 30.f;
		for (auto& h : pl->highActorHandles) {
			auto  ap = h.get();
			auto* a = ap.get();
			if (!a || a == pc || a->IsDead() || !a->Is3DLoaded() || IsFriend(a))
				continue;
			auto* root = a->Get3D();
			auto* head = root ? root->GetObjectByName("NPC Head [Head]") : nullptr;
			const auto chest = ChestOf(a);
			const auto feet = a->GetPosition();
			const std::array<std::pair<RE::NiPoint3, float>, 4> parts{ {
				{ chest, head ? 21.f : 45.f },
				{ head ? head->world.translate : chest, 13.f },
				{ (chest + feet) * 0.5f, head ? 20.f : 40.f },
				{ feet + (chest - feet) * 0.2f, head ? 14.f : 30.f } } };
			for (const auto& [p, r] : parts) {
				const float t = (p - a_from).Dot(dir);
				if (t < 0.f || t >= bestT)
					continue;
				if ((a_from + dir * t).GetDistance(p) <= r && inSight(p)) {
					best = a;
					bestT = t;
					a_at = p;
				}
			}
		}
		return best;
	}

	// being that bone's (+X along the forearm to the hand, +Z the back of the hand). Both states hang there, one culled. Main thread
	struct XbowModel
	{
		RE::NiPointer<RE::NiAVObject> folded, open;
		RE::NiPointer<RE::NiNode>     host;
		bool                          male = false;      // 11-25 the man's pair is the one loaded (crossbow_*_m.nif, at kXbowLiftM)
		bool                          forMale = false;   // the wearer it was loaded for (the man's missing: the woman's, not tried every frame)
		// 11-30 the arms' swing (XbowModelUpdate): the open model's CB_ArmL / CB_ArmR, their open rotation, how far about their pin's Z the
		// folded file has them turned from it (read off the two files), its CB_String (hidden while they move)
		RE::NiPointer<RE::NiAVObject> arm[2], string;
		RE::NiMatrix3                 armOpen[2];
		float                         armSwing[2] = {};
	};
	constexpr float kXbowSwingTime = 0.25f;   // 11-30 s the arms take to swing open / folded (eased)
	inline float    g_xbowSwing = 0.f;        // 11-30 0 folded .. 1 open (main thread)
	inline double   g_xbowSwingAt = -1.;      // its last step's g_now
	inline XbowModel g_xbowM[2];   // [3rd, 1st person]
	inline void XbowModelDrop(int r)
	{
		auto& x = g_xbowM[r];
		if (x.host) {
			for (auto* o : { x.folded.get(), x.open.get() })
				if (o && o->parent == x.host.get())
					x.host->DetachChild(o);
		}
		x = {};
	}
	bool ToolReady(int a_item);
	inline bool g_xbowLoadFailed = false;   // 11-22 QA: the nifs missing: said once, not tried every frame

	// 11-23 the crossbow hangs on LLt2 alone, the bracer under it is skinned to LLt2 0.59, LLt1 0.18 and the forearm (LLar) 0.23 (bracer_l.nif, its
	// back over x 0..11: bl_bracer_weights.py). Turning the forearm (the twist bones take 1/3 and 2/3 of it) the crossbow turned further than the bracer
	// and slid off its middle - in the 1st-person aim (its palm turned for the crossbow's top to be seen: xbow_pose.py keys_xbow1p) by 38 deg. Each
	// frame: the twist of LLt1 / LLt2 about their own X (the forearm) from their bind rotation under the forearm, and the crossbow turned back about
	// LLt2's X by as much as LLt2 is ahead of the bracer. Binds: skeleton_female.nif / skeleton_1p.nif (the hkx reference rigs), [3rd, 1st][LLt1, LLt2]
	constexpr float kXbowTwistBind[2][2][9] = {
		{ { 0.f, 0.07705f, 0.99703f, 0.f, -0.99703f, 0.07705f, 1.f, 0.f, 0.f }, { 0.f, 0.09266f, 0.99570f, 0.f, -0.99570f, 0.09266f, 1.f, 0.f, 0.f } },
		{ { 0.f, 0.06763f, 0.99771f, 0.f, -0.99771f, 0.06763f, 1.f, 0.f, 0.f }, { 0.f, 0.08807f, 0.99611f, 0.f, -0.99611f, 0.08807f, 1.f, 0.f, 0.f } },
	};
	constexpr float kXbowFollowT2 = 0.61f, kXbowFollowT1 = 0.21f;   // 11-25 the bracer and the blade's mechanism under the wrist, where it is now (were the back's .59 / .18)
	inline float XbowTwistOf(const RE::NiAVObject* a_bone, const float (&a_bind)[9])
	{
		// D = bind^T * local: its turn about X
		const auto& L = a_bone->local.rotate;
		const auto D = [&](int i, int j) { return a_bind[0 * 3 + i] * L.entry[0][j] + a_bind[1 * 3 + i] * L.entry[1][j] + a_bind[2 * 3 + i] * L.entry[2][j]; };
		return std::atan2(D(2, 1), D(1, 1));
	}
	inline float XbowFollow(int r, RE::NiAVObject* a_root, RE::NiAVObject* a_t2)
	{
		auto* t1 = a_root ? a_root->GetObjectByName("NPC L ForearmTwist1 [LLt1]") : nullptr;
		if (!t1 || !a_t2)
			return 0.f;
		const float th1 = XbowTwistOf(t1, kXbowTwistBind[r][0]);
		const float th2 = XbowTwistOf(a_t2, kXbowTwistBind[r][1]);
		if (std::abs(th1) > 2.6f || std::abs(th2) > 2.6f)
			return 0.f;   // not a twist this reads right (another skeleton's twist bones): left as LLt2 has it
		const float corr = kXbowFollowT2 * th2 + kXbowFollowT1 * th1 - th2;
		static double said = -1e9;
		if (g_cfg.logPose && g_now - said > 2.0) {
			said = g_now;
			SKSE::log::info("crossbow: {} twist LLt1 {:.0f} LLt2 {:.0f} deg - turned back {:.0f} to the bracer's", r ? "1st person" : "3rd person", th1 / 0.0174533f,
				th2 / 0.0174533f, corr / 0.0174533f);
		}
		return corr;
	}
	inline void XbowModelUpdate(RE::PlayerCharacter* pc)
	{
		const bool want = g_cfg.throwEnable && g_thSel.load() == kXbowItem && !g_xbowLoadFailed && ToolReady(kXbowItem) && WearsBracer(pc);
		if (!want && !g_xbowM[0].host && !g_xbowM[1].host)
			return;   // nothing shown, nothing to show
		bool open = false, bolt = true;
		{
			std::scoped_lock lk(g_mx);
			if (g_gun.item == kXbowItem && g_gun.state >= 1 && g_gun.state <= 2) {
				open = true;
				bolt = g_xbowLoaded;   // 11-22 fired: no bolt until the reload has drawn the string home (kXbowLoadedAt)
			}
		}
		// 11-23 the unfolding / folding: the bracer's spring and the crossbow's own sound, at the forearm of the view in use
		static bool wasOpen = false;
		if (want && open != wasOpen) {
			auto* cam = RE::PlayerCamera::GetSingleton();
			const int  rv = cam && cam->IsInFirstPerson() ? 1 : 0;
			auto*      at = g_xbowM[rv].host ? static_cast<RE::NiAVObject*>(g_xbowM[rv].host.get()) : pc->Get3D(rv == 1);
			Play(open ? g_sndOut : g_sndIn, at);
			Play(XbowSound(open ? 0 : 1), at);
			SKSE::log::info("crossbow: {}", open ? "unfolded" : "folded");
		}
		wasOpen = want && open;
		// 11-30 the arms' swing toward open / folded (reversed from where it is if it turns back halfway); smoothstep for the angle
		{
			const float dt = g_xbowSwingAt < 0. ? 0.f : std::clamp(static_cast<float>(g_now - g_xbowSwingAt), 0.f, 0.1f);
			g_xbowSwingAt = g_now;
			const float target = want && open ? 1.f : 0.f;
			if (!want)
				g_xbowSwing = 0.f;
			else if (g_xbowSwing < target)
				g_xbowSwing = std::min(target, g_xbowSwing + dt / kXbowSwingTime);
			else
				g_xbowSwing = std::max(target, g_xbowSwing - dt / kXbowSwingTime);
		}
		const float swing = g_xbowSwing, swingE = swing * swing * (3.f - 2.f * swing);
		for (int r = 0; r < 2; ++r) {
			auto* root = pc->Get3D(r == 1);
			auto* bone = root ? root->GetObjectByName("NPC L ForearmTwist2 [LLt2]") : nullptr;
			auto* host = bone ? bone->AsNode() : nullptr;
			auto& x = g_xbowM[r];
			if (!want || !host) {
				if (x.folded || x.open)
					XbowModelDrop(r);
				continue;
			}
			// 11-25 a man wears bracer_l_m.nif (the ARMA's male models, 3rd and 1st person): the crossbow made for it. Changed sex (RaceMenu): loaded again
			auto*       npc = pc->GetActorBase();   // (as main.cpp's GetSex() calls: non-const)
			const bool  male = npc && npc->GetSex() == RE::SEX::kMale;
			if (x.host.get() != host || !x.folded || !x.open || x.folded->parent != host || x.forMale != male) {
				XbowModelDrop(r);
				x.forMale = male;
				if (male) {
					x.folded.reset(LoadModel("HiddenBlade\\crossbow\\crossbow_folded_m.nif"));
					x.open.reset(LoadModel("HiddenBlade\\crossbow\\crossbow_open_m.nif"));
					x.male = x.folded && x.open;
					if (!x.male)
						SKSE::log::warn("crossbow: the man's model not loaded (crossbow_*_m.nif) - the woman's, it will sink into his bracer");
				}
				if (!x.folded || !x.open) {
					x.folded.reset(LoadModel("HiddenBlade\\crossbow\\crossbow_folded.nif"));
					x.open.reset(LoadModel("HiddenBlade\\crossbow\\crossbow_open.nif"));
				}
				if (!x.folded || !x.open) {
					SKSE::log::warn("crossbow: model not loaded (meshes\\HiddenBlade\\crossbow\\crossbow_*.nif) - not tried again");
					g_xbowLoadFailed = true;
					x = {};
					continue;
				}
				x.host.reset(host);
				for (auto* o : { x.folded.get(), x.open.get() }) {
					o->local = RE::NiTransform{};
					host->AttachChild(o, true);
				}
				// folded file's angle to their own (crossbow_shape.py: both turned about the pin's Z only - 90 / 8 deg - the same pins)
				for (int k = 0; k < 2; ++k) {
					const char* nm = k == 0 ? "CB_ArmL" : "CB_ArmR";
					auto*       ao = x.open->GetObjectByName(nm);
					auto*       af = x.folded->GetObjectByName(nm);
					x.arm[k].reset(ao);
					x.armSwing[k] = 0.f;
					if (ao && af) {
						x.armOpen[k] = ao->local.rotate;
						const auto rel = ao->local.rotate.Transpose() * af->local.rotate;   // a turn about Z: [[c -s 0] [s c 0] [0 0 1]]
						x.armSwing[k] = std::atan2(rel.entry[1][0], rel.entry[0][0]);
					}
				}
				x.string.reset(x.open->GetObjectByName("CB_String"));
				SKSE::log::info("crossbow: arms {} / {} swing {:.0f} / {:.0f} deg, string {}", static_cast<bool>(x.arm[0]), static_cast<bool>(x.arm[1]),
					x.armSwing[0] / 0.0174533f, x.armSwing[1] / 0.0174533f, static_cast<bool>(x.string));
			}
			{
				// toward +Y (bl_bracer_sym.py; the blade under it too), the crossbow was built on +Z and sat round toward the thumb: turned about
				// the forearm's axis (kXbowPivot) onto the bracer's middle. v' = R (s v + A (1 - s) - C) + C (bl_crossbow_nif.py game_xf, its fit:
				// nothing of it behind the bracer's surface). Every frame: then turned with the bracer, not with LLt2 alone (XbowFollow)
				// 11-25 the wrist's underside: v' = R (A + s T (v - A) - C) + C + R z lift + x shift (T: kXbowTilt, the front down; bl_crossbow_nif.py mount_xf)
				const float  s = g_cfg.xbowScale;
				const auto   R = GunAxisAngle(RE::NiPoint3{ 1.f, 0.f, 0.f }, -kXbowRoll);   // +Z toward +Y
				const auto   T = GunAxisAngle(RE::NiPoint3{ 0.f, 1.f, 0.f }, kXbowTilt);    // +X toward -Z
				const RE::NiPoint3 A{ kXbowAnchor[0], kXbowAnchor[1], kXbowAnchor[2] }, C{ kXbowPivot[0], kXbowPivot[1], kXbowPivot[2] };
				const auto   F = GunAxisAngle(RE::NiPoint3{ 1.f, 0.f, 0.f }, XbowFollow(r, root, host));
				const auto   t = R * (A - T * (A * s) - C) + C + R * RE::NiPoint3{ 0.f, 0.f, x.male ? kXbowLiftM : kXbowLift } + RE::NiPoint3{ kXbowShift, 0.f, 0.f };
				const auto   RT = R * T;
				for (auto* o : { x.folded.get(), x.open.get() }) {
					o->local.scale = s;
					o->local.rotate = F * RT;
					o->local.translate = F * t;
				}
			}
			// 11-30 the folded file only at rest folded (its string along the stock); else the open one, its arms at the swing's angle, the
			// string hidden while they move (the drawn one's ends are the open arms' tips)
			const bool restFolded = swing <= 0.f;
			x.folded->SetAppCulled(!restFolded);
			x.open->SetAppCulled(restFolded);
			for (int k = 0; k < 2; ++k)
				if (x.arm[k] && x.armSwing[k] != 0.f) {
					const float a = (1.f - swingE) * x.armSwing[k], c = std::cos(a), sn = std::sin(a);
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
					x.arm[k]->local.rotate = x.armOpen[k] * rz;
				}
			if (x.string)
				x.string->SetAppCulled(swing < 1.f);
			if (auto* b = x.open->GetObjectByName("CB_Bolt"))
				b->SetAppCulled(!bolt);
			RE::NiUpdateData ud{};
			x.folded->Update(ud);
			x.open->Update(ud);
		}
	}

	void GunFire(RE::PlayerCharacter* pc)
	{
		RE::NiPoint3 aim, from;
		RE::Actor*   who = nullptr;
		bool         locked = false;
		int          item = -1;
		{
			std::scoped_lock lk(g_mx);
			item = g_gun.item;
			auto* cam = RE::PlayerCamera::GetSingleton();
			auto* hand = g_nodes.hand[cam && cam->IsInFirstPerson() ? 1 : 0][kL].get();
			if (!hand || !g_gunBow || !g_gunAmmo)
				return;
			aim = g_gun.aim;
			from = hand->world.translate;
			auto t = g_gun.target.get();
			who = t.get();
			locked = who && g_gun.lock >= 1.f;
		}
		if (locked && who)
			aim = ChestOf(who);
		auto dir = aim - from;
		if (dir.Unitize() <= 0.f)
			return;
		from += dir * 6.f;   // out of the wrist
		const int owned = GunOwned(pc, item);
		if (!g_cfg.throwFree && owned <= 0) {   // 11-09: nothing in it: the click, and the arm comes down
			Play(g_sndGunDry, nullptr, &from);
			PlayerNote(item == 2 ? HbTr("no_sleep", "No sleep needles left") : item == 3 ? HbTr("no_frenzy", "No frenzy needles left") : item == kXbowItem ? HbTr("no_bolt", "No bolts left") : HbTr("no_bullet", "No bullets left"));
			SKSE::log::info("gun: dry, item {}", item);
			std::scoped_lock lk(g_mx);
			g_gun.state = 3;
			g_gun.t = 0.f;
			g_gun.reload = false;
			g_gunNext = g_now + 0.25;
			return;
		}
		RE::TESAmmo* bolt = nullptr;
		if (item == kXbowItem) {   // 11-21 the crossbow: the bolt, the engine's arrow from Dawnguard's crossbow
			{
				auto* cam = RE::PlayerCamera::GetSingleton();
				const int r = cam && cam->IsInFirstPerson() ? 1 : 0;
				if (auto& o = g_xbowM[r].open; o)
					if (auto* tip = o->GetObjectByName("CB_BoltTip")) {
						from = tip->world.translate;
						dir = aim - from;
						if (dir.Unitize() <= 0.f)
							return;
					}
			}
			bolt = XbowBolt(pc);
			auto* xw = XbowWeap();
			if (bolt && xw) {
				RE::Projectile::ProjectileRot rot{ std::atan2(-dir.z, std::sqrt(dir.x * dir.x + dir.y * dir.y)), std::atan2(dir.x, dir.y) };
				RE::ProjectileHandle ph;
				g_xbowShotAt = g_now;   // 11-22 its hit: the bonus (HitSink); before the launch: its noise is raised inside it (MuteNoise)
				RE::Projectile::LaunchArrow(&ph, pc, bolt, xw, from, rot);
				{
					std::scoped_lock lk(g_mx);
					g_xbowLoaded = false;   // 11-22 the reload owed
				}
				// crossbow's shot (HB_XbowFire) in place of Dawnguard's crossbow's attack sound
				if (auto* snd = g_sndXbowFire ? g_sndXbowFire : xw->attackSound)
					Play(snd, nullptr, &from);
				SKSE::log::info("crossbow: {:08X} '{}' fired at ({:.0f} {:.0f} {:.0f}) {}, {:08X} '{}', projectile {}", bolt->GetFormID(), bolt->GetName(), aim.x, aim.y, aim.z,
					locked ? "locked" : "free", who ? who->GetFormID() : 0, who ? who->GetName() : "", ph.get() ? "made" : "NOT made");
			}
		} else if (item >= 0) {   // a needle: the throw's own launch (spell, streak), where the reticle says; quiet
			ThrowLaunch(pc, item, from, 1.f, &aim);
			Play(g_sndNeedleFire, nullptr, &from);
		} else {
			RE::NiPoint3 start = from, hitAt = aim;
			auto* victim = GunVictim(pc, from, aim, locked ? who : nullptr, hitAt);
			auto fly = dir;
			if (victim) {
				auto to = hitAt - from;
				const float dist = to.Unitize();
				if (dist > 1.f)
					fly = to;
				if (dist > kGunPointBlank + 15.f)
					start = hitAt - fly * kGunPointBlank;
				g_gunPending = { victim->GetHandle(), g_now + 0.3, true };
				bool flickShot;
				{
					std::scoped_lock lk(g_mx);
					flickShot = g_gun.flick;
				}
				if (flickShot && (!g_kwNPC || victim->HasKeyword(g_kwNPC)) && IsEnemy(victim, pc)) {
					g_gunSure = victim->GetHandle();
					g_gunSureUntil = g_now + 1.0;
				}
			}
			RE::Projectile::ProjectileRot rot{ std::atan2(-fly.z, std::sqrt(fly.x * fly.x + fly.y * fly.y)), std::atan2(fly.x, fly.y) };
			RE::ProjectileHandle ph;
			RE::Projectile::LaunchArrow(&ph, pc, g_gunAmmo, g_gunBow, start, rot);
			FlyStraight(ph, kGunFlySpeed);   // 12-25
			SKSE::log::info("gun: fired from ({:.0f} {:.0f} {:.0f}) at ({:.0f} {:.0f} {:.0f}) {}, victim {:08X} '{}', projectile {}", from.x, from.y, from.z, aim.x, aim.y, aim.z, locked ? "locked" : "free", victim ? victim->GetFormID() : 0, victim ? victim->GetName() : "", ph.get() ? "made" : "NOT made");
			auto* shotCell = pc->GetParentCell();
			Play(shotCell && !shotCell->IsInteriorCell() ? g_sndGunFireOut : g_sndGunFire, nullptr, &from);
			GunFlashStart(pc, from, dir);
			if (auto* proc = pc->GetActorRuntimeData().currentProcess)
				proc->SetActorsDetectionEvent(pc, pc->GetPosition(), g_cfg.gunLoudness, pc);
			RE::ShakeCamera(0.3f, pc->GetPosition(), 0.15f);
			GunPuffStart(pc, from, dir);
		}
		const bool more = g_cfg.throwFree || owned > 1;   // the last one fired: nothing to load
		bool flicked = false;
		{
			std::scoped_lock lk(g_mx);
			g_gun.reload = more && !g_gun.flick;   // 11-11 the flick's shot: the recoil, no reload
			flicked = g_gun.flick;
		}
		if (flicked)
			FlickGunFired(pc);
		if (item == kXbowItem) {
			if (bolt && !g_cfg.throwFree)
				pc->RemoveItem(bolt, 1, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
		} else if (auto* used = item >= 0 ? g_throwMisc[item] : g_gunBullet; !g_cfg.throwFree && used)
			pc->RemoveItem(used, 1, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
		g_gunNext = g_now + g_cfg.gunCooldown;
	}

	void GunEnd(RE::PlayerCharacter* pc)   // not under g_mx
	{
		g_flickGunOn = false;   // the gun branch's left hand free again (the blade, the block pose)
		bool tdm = false;
		{
			std::scoped_lock lk(g_mx);
			tdm = g_gun.tdm;
			g_gun = {};
			for (auto& w : g_nodes.throwWeapon)
				if (w && w->GetAppCulled())
					w->SetAppCulled(false);
		}
		HideDrawnWeapon(pc, false);
		if (tdm)
			GunTdmHold(false);
		std::scoped_lock lk(g_gunHudMx);
		g_gunHud = {};
	}

	// 11-11 the line of the shot while aiming: from the muzzle (the left wrist, 6 out) to the target's chest (or where the crosshair is), and round it
	// iTraceLines short white pieces, each in its own stretch along the line and turned round it, fTraceSpread off it at the far end (the near end on the
	// wrist). As the aim locks they close in and grow, until at the lock they lie end to end on the line: one line. Projected here (main thread), drawn
	// by the HUD (ImGui) - seen in either view
	void GunTraceLines(RE::PlayerCharacter* pc, GunHud& a_hud, const RE::NiPoint3& a_aim, RE::Actor* a_who, float a_lock)
	{
		a_hud.lines = 0;
		if (!g_cfg.gunTrace)
			return;
		auto* c = RE::Main::WorldRootCamera();
		auto* cam = RE::PlayerCamera::GetSingleton();
		RE::NiPoint3 from;
		{
			std::scoped_lock lk(g_mx);
			auto* hand = g_nodes.hand[cam && cam->IsInFirstPerson() ? 1 : 0][kL].get();
			if (!hand)
				return;
			from = hand->world.translate;
		}
		const auto to = a_who ? ChestOf(a_who) : a_aim;
		auto       dir = to - from;
		const float len = dir.Unitize();
		if (!c || len < 30.f)
			return;
		from += dir * 6.f;
		// two directions across the line
		RE::NiPoint3 up{ 0.f, 0.f, 1.f };
		auto u = dir.Cross(up);
		if (u.Unitize() < 1e-3f)
			u = { 1.f, 0.f, 0.f };
		auto v = u.Cross(dir);
		v.Unitize();
		const float lock = std::clamp(a_lock, 0.f, 1.f);
		const float close = 1.f - lock * lock * (3.f - 2.f * lock);   // eased: 1 apart .. 0 on the line
		const int   n = std::min(g_cfg.gunTraceLines, 32);
		const float spin = static_cast<float>(g_now) * 1.3f;
		const auto  screen = [&](const RE::NiPoint3& p, float& x, float& y) {
			float z;
			if (!c->WorldPtToScreenPt3(p, x, y, z, 1e-5f) || z <= 0.f)
				return false;
			y = 1.f - y;
			return true;
		};
		for (int i = 0; i < n; ++i) {
			const float slot0 = static_cast<float>(i) / n, slot1 = static_cast<float>(i + 1) / n;
			const float mid = (slot0 + slot1) * 0.5f;
			const float half = (slot1 - slot0) * 0.5f * (0.35f + 0.65f * (1.f - close));   // short pieces, end to end at the lock
			const float a0 = mid - half, a1 = mid + half;
			const float ang = spin + static_cast<float>(i) * 2.39996f;   // the golden angle: spread all round
			const auto  off = (u * std::cos(ang) + v * std::sin(ang)) * (g_cfg.gunTraceSpread * close);
			const auto  p0 = from + dir * (len * a0) + off * a0;   // off the line in proportion to how far along (none at the wrist)
			const auto  p1 = from + dir * (len * a1) + off * a1;
			float x0, y0, x1, y1;
			if (!screen(p0, x0, y0) || !screen(p1, x1, y1))
				continue;
			auto& L = a_hud.line[a_hud.lines++];
			L[0] = x0;
			L[1] = y0;
			L[2] = x1;
			L[3] = y1;
		}
		a_hud.lineAlpha = 0.35f + 0.6f * lock;
	}

	void UpdateGun(RE::PlayerCharacter* pc, float delta)
	{
		XbowModelUpdate(pc);   // 11-21
		const bool fireReq = g_gunFireReq.exchange(false);
		const bool cancelReq = g_gunCancelReq.exchange(false);
		GunFlashUpdate();
		GunPuffsUpdate();
		if (g_gunPending.on && g_now >= g_gunPending.by) {
			g_gunPending.on = false;
			GunApply(g_gunPending.who, false, false, true);
		}
		int state = 0;
		{
			std::scoped_lock lk(g_mx);
			state = g_gun.state;
		}
		// the press came: up as soon as the arm is free, as long as RT is held
		if (g_gunWant) {
			if (cancelReq || fireReq) {
				if (cancelReq || !g_rtSwallow)
					g_gunWant = false;
			}
			if (g_gunWant && g_gunReqItem >= 0 && !g_thCharging && !g_rtNeedleHeld)   // a needle's button let go while the arm was not free
				g_gunWant = false;
			if (g_gunWant && state == 0) {
				const char* why = ThrowBusy(pc);
				if (!why && g_now >= g_gunNext && GunDryPress(pc, "not raised")) {
				} else if (!why && g_now >= g_gunNext) {
					bool owed = false;
					{   // 11-09: raised even with nothing to fire: the release clicks dry
						std::scoped_lock lk(g_mx);
						g_gun = {};
						g_gun.item = g_gunReqItem;
						owed = g_gun.item == kXbowItem && !g_xbowLoaded;
						if (owed) {   // 11-22 the crossbow not loaded: the reload first, then up on the aim (the press kept: RT still held)
							g_gun.state = state = 2;
							g_gun.t = kXbowReloadFrom;
							g_gun.reload = true;
							g_gun.xf = 1.f;
						} else {
							g_gun.state = state = 1;
							g_gun.tdm = true;
						}
					}
					if (owed)
						SKSE::log::info("crossbow: not loaded - the reload first");
					else {
						g_gunWant = false;
						GunTdmHold(true);
						SKSE::log::info("gun: aiming, item {}", g_gunReqItem.load());
					}
				}
			}
		}
		if (state == 0)
			return;
		auto* as = pc->AsActorState();
		const char* abort = nullptr;
		if (g_killActive || pc->IsInKillMove())
			abort = "a kill";
		else if ((as->IsStaggered() && !(g_gun.flick && g_flickAnimOn)) || as->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal)   // 11-12: not our own clip's stagger
			abort = "staggered / knocked";
		else if (!ThrowInGame() || !WearsBracer(pc))
			abort = "a menu / the bracer";
		else if (pc->IsOnMount())
			abort = "mounted";
		else if (pc->IsDead() || as->IsBleedingOut())
			abort = "dead / bleeding out";
		else if (as->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
			abort = "sitting / sleeping";
		else if (as->IsSwimming())
			abort = "swimming";
		RE::NiPoint3 aim;
		RE::Actor*   who = nullptr;
		bool         outRange = false;
		bool flickGun = false;
		RE::ActorHandle flickWho;
		{
			std::scoped_lock lk(g_mx);
			flickGun = g_gun.flick;
			flickWho = g_gun.target;
		}
		if (flickGun) {   // 11-11 the flick's gun branch: its own target, not the crosshair's
			auto fp = flickWho.get();
			who = fp.get();
			if (who)
				aim = ChestOf(who);
			else
				abort = "the target is gone";
		} else if ((state == 1 || g_gunWant) && !abort)
			GunLook(pc, aim, who, outRange);
		bool fire = false, over = false, tdmOff = false, tdmOn = false;
		bool dryAgain = false;
		if (g_gunWant && g_now >= g_gunNext && (state == 2 || state == 3))
			dryAgain = GunDryPress(pc, "not raised again");
		// what takes the arms from the reload. A block only when it is not the LT of a chord still held (LT stays down through the shot and the reload)
		const bool swinging = as->GetAttackState() != RE::ATTACK_STATE_ENUM::kNone || pc->WhoIsCasting() != 0 || (pc->IsBlocking() && !g_ltChord);
		RE::NiPointer<RE::NiAVObject> reloadAt, slideAt;
		bool xbowFree = false;   // 11-22 the crossbow aimed, its right hand free: the drawn weapon stays
		{
			std::scoped_lock lk(g_mx);
			if (g_gun.state == 2 && g_gun.reload && g_gun.t >= kGunRecoilEnd && (abort || swinging)) {
				SKSE::log::info("gun: reload given up, {}", abort ? abort : "an attack / a block / a spell");
				g_gun.state = 3;
			}
			// ... the next shot straight back up from where it is, no dropping the arm first (11-12: not with nothing left to fire - dryAgain)
			// 11-22 the crossbow: not before its reload is done (kXbowLoadedAt); not loaded (the reload cut short): the reload again, from where it comes in
			const bool xbowNext = g_gunReqItem.load() == kXbowItem;
			if (g_gunWant && g_now >= g_gunNext && !abort && !swinging && !dryAgain && xbowNext && !g_xbowLoaded && g_gun.state == 3) {
				SKSE::log::info("crossbow: not loaded - the reload again, from {:.2f} s", g_gun.t);
				g_gun.state = state = 2;
				g_gun.t = kXbowReloadFrom;
				g_gun.reload = true;
				g_gun.item = kXbowItem;
				g_gun.xf = 1.f;
			}
			if (g_gunWant && g_now >= g_gunNext && !abort && !swinging && !dryAgain && (!xbowNext || g_xbowLoaded) &&
				((g_gun.state == 2 && g_gun.reload && g_gun.t >= (g_gun.item == kXbowItem ? kXbowLoadedAt : kGunRecoilEnd)) || g_gun.state == 3)) {
				SKSE::log::info("gun: back up for the next shot, from {:.2f} s", g_gun.t);
				g_gun.fromT = g_gun.t;
				g_gun.fromReload = g_gun.reload;
				g_gun.xf = 0.f;
				g_gun.t = 0.f;
				g_gun.reload = false;
				g_gun.state = state = 1;
				g_gun.queued = false;
				g_gun.lock = 0.f;
				g_gun.target = {};
				g_gun.item = g_gunReqItem;
				g_gun.spineSet = false;
				g_gun.aimT = 0.f;
				g_gunWant = false;
				if (!g_gun.tdm) {
					g_gun.tdm = true;
					tdmOn = true;
				}
			}
			if (abort && g_gun.state <= 1) {
				SKSE::log::info("gun: called off, {}", abort);
				g_gun.state = 3;
				g_gun.t = 0.f;
				g_gun.queued = false;
			}
			if (g_gun.state == 1 && cancelReq) {
				SKSE::log::info("gun: LT let go, called off");
				g_gun.state = 3;
				g_gun.t = 0.f;
				g_gun.queued = false;
			}
			if (g_gun.state == 1) {
				if (!g_gun.flick)
					g_gun.w = std::min(1.f, g_gun.w + delta / kGunRaise);
				else if (g_now >= g_kneelAt.load() + kFlickGunRaiseLag)   // 11-11 the flick's gun: up a moment after the knees go, slower
					g_gun.w = std::min(1.f, g_gun.w + delta / static_cast<float>(kFlickGunRaise));
				g_gun.xf = std::min(1.f, g_gun.xf + delta / kGunReAim);
				g_gun.aim = aim;
				g_gun.aimDir = {};
				if (auto* gc = RE::PlayerCamera::GetSingleton(); gc && gc->cameraRoot && !flickGun) {
					auto d = aim - gc->cameraRoot->world.translate;
					if (d.Unitize() > 1.f)
						g_gun.aimDir = d;
				}
				const auto bodyYaw = pc->GetAngleZ();
				g_gun.leanAxis = { std::cos(bodyYaw), -std::sin(bodyYaw), 0.f };
				if (g_gun.flick) {
					g_gun.lock = 1.f;   // no wind-up: locked from the start
					if (FlickGunGo())
						g_gun.queued = true;
				} else if (who && !outRange && g_gun.target == who->GetHandle())
					g_gun.lock = std::min(1.f, g_gun.lock + delta / std::max(0.05f, g_cfg.gunLockTime * (g_gun.item == kXbowItem ? 0.5f : 1.f)));   // 11-21 the crossbow: twice as fast
				else {
					g_gun.lock = 0.f;
					g_gun.target = who ? who->GetHandle() : RE::ActorHandle{};
				}
				// the needles: LT + RB, RB let go (or their keyboard key). LT already up and only waiting out its debounce: that is a call-off coming, not a shot
				if (fireReq || (g_gun.item >= 0 && !g_thCharging && !g_rtNeedleHeld && (g_ltRaw || !g_ltChord)))
					g_gun.queued = true;
				if (g_gun.w >= 0.95f && g_gun.xf >= 0.9f)
					g_gun.aimT += delta;   // on the aim
				const bool aimed = g_gun.item < 0 || (g_gun.item == kXbowItem && g_xbowLoaded) || g_gun.aimT >= g_cfg.needleAim;   // 11-22 the crossbow: loaded
				if (g_gun.queued && g_gun.w >= 0.95f && g_gun.xf >= 0.9f && aimed)
					fire = true;
			} else if (g_gun.state == 2) {
				const float was = g_gun.t;
				g_gun.t += delta;
				const bool xb = g_gun.item == kXbowItem;
				if (xb && g_gun.w < 1.f)
					g_gun.w = std::min(1.f, g_gun.w + delta / kGunRaise);   // 11-22 a reload owed at the raise: the arms come in with it
				if (xb && g_gun.reload && !g_xbowLoaded && g_gun.t >= kXbowLoadedAt) {
					g_xbowLoaded = true;
					SKSE::log::info("crossbow: loaded");
				}
				if (g_gun.reload && was < kGunReloadSoundAt && g_gun.t >= kGunReloadSoundAt)
					reloadAt = g_nodes.hand[0][kL];
				if (g_gun.reload && was < kGunSlideSoundAt && g_gun.t >= kGunSlideSoundAt)
					slideAt = g_nodes.hand[0][kL];
				if (g_gun.reload && g_gun.t >= kGunRecoilEnd && g_gun.tdm) {   // the aim is over: walking turns the body again
					g_gun.tdm = false;
					tdmOff = true;
				}
				if (g_gun.t >= (g_gun.reload ? kGunReloadEnd : kGunRecoilEnd + (g_gun.flick ? kFlickGunHold : 0.f)))   // the flick: a beat on the aim after the kick
					g_gun.state = 3;
			} else if (g_gun.state == 3) {
				if (g_gun.t > 0.f)
					g_gun.t += delta;
				g_gun.w = std::max(0.f, g_gun.w - delta / (g_gun.flick ? kFlickGunLower : kGunLower));
				if (g_gun.flick && g_kneelRiseAt.load() < 0.)
					g_kneelRiseAt = g_now;   // the knees follow the arm up, a moment later
				if (g_gun.w <= 0.f)
					over = true;
			}
			if (fire) {
				g_gun.state = 2;
				g_gun.t = 0.f;
				g_gun.xf = 1.f;
				const auto yaw = pc->GetAngleZ();
				g_gun.leanAxis = { std::cos(yaw), -std::sin(yaw), 0.f };   // the body's right: turning about it takes the front up, the upper body back
			}
			// the right hand holds the left bracer: the drawn weapon out of the way. 11-22 the crossbow: its right hand is free while aiming (both views),
			// on the crossbow only through the reload - the weapon hidden then, back after
			const bool xbowHand = g_gun.item == kXbowItem && XbowReloadW() > 0.05f;
			xbowFree = g_gun.item == kXbowItem && !xbowHand;
			const bool hide = (g_gun.state != 3 || g_gun.w > 0.4f) && !xbowFree;
			if (pc->AsActorState()->IsWeaponDrawn())
				for (auto& w : g_nodes.throwWeapon)
					if (w && w->GetAppCulled() != hide && (hide || g_gun.item == kXbowItem))   // shown again only by the crossbow (the rest: GunEnd)
						w->SetAppCulled(hide);
		}
		if (over) {
			GunEnd(pc);
			return;
		}
		HideDrawnWeapon(pc, pc->AsActorState()->IsWeaponDrawn() && !xbowFree);   // 11-22 QA: the crossbow leaves the right hand alone (but for its reload)
		if (fire)
			GunFire(pc);
		if (tdmOff)
			GunTdmHold(false);
		if (tdmOn)
			GunTdmHold(true);
		bool xbowNow = false;
		{
			std::scoped_lock lk(g_mx);
			xbowNow = g_gun.item == kXbowItem;
		}
		if (xbowNow) {   // 11-23 the crossbow: its own reload (the string drawn), once, as the hand draws it back
			if (slideAt) {
				// subject, so it never passed. HiddenBlade.esp's HB_XbowReload (0x894): the same file, no condition
				const int rc = Play(g_sndXbowReload ? g_sndXbowReload : XbowSound(2), slideAt.get());
				SKSE::log::info("crossbow: reloading (sound {}{})", g_sndXbowReload ? "HB_XbowReload" : "Dawnguard's - no 0x894 in the ESP",
					rc == 0 ? std::string() : fmt::format(", not played {}", rc));
			}
		} else {
			if (slideAt)
				Play(g_sndGunSlide, slideAt.get());
			if (reloadAt) {
				Play(g_sndGunReload, reloadAt.get());
				SKSE::log::info("gun: reloading");
			}
		}
		// the body to where the camera looks, 3rd person (1st person looks there already). As in UpdateThrow: the free camera's angle given back, so the view does not swing with it
		if (auto* cam = RE::PlayerCamera::GetSingleton(); state == 1 && !flickGun && cam && !cam->IsInFirstPerson())
			if (auto* st = cam->currentState.get(); st && st->id == RE::CameraState::kThirdPerson)
				if (auto* tps = skyrim_cast<RE::ThirdPersonState*>(st); tps && tps->freeRotationEnabled) {
					float dh = tps->freeRotation.x;
					while (dh > 3.14159265f) dh -= 6.2831853f;
					while (dh < -3.14159265f) dh += 6.2831853f;
					const float step = 12.f * delta;
					const float turn = std::clamp(dh, -step, step);
					pc->SetHeading(pc->GetAngleZ() + turn);
					tps->freeRotation.x -= turn;
				}
		// the reticle: on the target, or the middle of the screen
		GunHud hud;
		hud.on = state == 1 && !abort && !flickGun;
		if (hud.on) {
			float lock = 0.f;
			{
				std::scoped_lock lk(g_mx);
				lock = g_gun.item >= 0 && g_gun.item != kXbowItem ? (g_cfg.needleAim > 0.f ? std::min(1.f, g_gun.aimT / g_cfg.needleAim) : 1.f) : g_gun.lock;   // a needle: its 0.5 s
			}
			hud.lock = lock;
			hud.tooFar = outRange;
			hud.target = who != nullptr;
			GunTraceLines(pc, hud, aim, who, lock);
			if (who) {
				if (auto* c = RE::Main::WorldRootCamera()) {
					float x, y, z;
					const auto p = ChestOf(who);
					if (c->WorldPtToScreenPt3(p, x, y, z, 1e-5f) && z > 0.f) {
						hud.x = x;
						hud.y = 1.f - y;
					}
				}
				if (outRange && g_now - g_gunFarSaid > 3.) {
					g_gunFarSaid = g_now;
					MinorNote(HbTr("out_of_range", "Target out of range"));
				}
			}
		}
		std::scoped_lock lk(g_gunHudMx);
		g_gunHud = hud;
	}

	// a bullet hit: the bow's 1 damage is the engine's, the rest here
	void GunOnHit(const RE::TESHitEvent* e)
	{
		auto* t = e->target->As<RE::Actor>();
		if (!t || t->IsDead())
			return;
		const bool blocked = e->flags.any(RE::TESHitEvent::Flag::kHitBlocked);
		const bool flagged = e->flags.any(RE::TESHitEvent::Flag::kSneakAttack);
		auto th = t->GetHandle();
		SKSE::GetTaskInterface()->AddTask([th, flagged, blocked]() {
			g_gunPending.on = false;
			GunApply(th, flagged, blocked, false);
		});
	}
