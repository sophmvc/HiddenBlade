// True Directional Movement turns the player every frame on its own - onto its lock-on target, or the way the stick points - also while one of
// ours plays (a kill's set, the flick and the gun's half kneel after a kill, a knife throw): the body pulled off where the action faces (the
// log: the flick's gun at 000592FC while TDM was locked on FF0031EE).
// TDM's API (TrueDirectionalMovement.dll 2.2.7 Patch, the one in use - read off its TDMInterface vtable, the same order as TDM_API.h's
// IVTDM2): [10] RequestYawControl(handle, float speed), [11] SetPlayerYaw(handle, float yaw), [12] ReleaseYawControl(handle). Held, TDM's
// update (0x31700) no longer works out a yaw of its own (lock-on or the stick), and its turn (0x33d90) goes for SetPlayerYaw's yaw only -
// -1 (none) from the request on: TDM does not turn the player at all. So: held for as long as one of ours has the player, let go after.
// The heading is then ours alone (each action's own turn, SetHeading) - and a knife thrown with TDM locked on turns the body onto that target
// itself (TDM no longer does it).
// The diagnostic: how far the heading moved between the end of our pass and the start of the next one - the engine's or another mod's turn
// while one of ours played (a paired killmove's own alignment shows here too: logged, not undone)
namespace HeadingGuard
{
	inline void* Api()
	{
		static void* api = []() -> void* {
			auto* mod = GetModuleHandleA("TrueDirectionalMovement.dll");
			auto  req = mod ? reinterpret_cast<void* (*)(std::uint8_t)>(GetProcAddress(mod, "RequestPluginAPI")) : nullptr;
			void* r = req ? req(1) : nullptr;   // InterfaceVersion::V2 (the same object as V1's: one vtable)
			SKSE::log::info("heading guard: TDM API {}", r ? "found (yaw control)" : "not found");
			return r;
		}();
		return api;
	}

	inline bool   held = false;
	inline bool   wasBusy = false;
	inline float  lastEnd = 0.f;     // the heading as our pass left it
	inline bool   haveEnd = false;
	inline float  drift = 0.f, worst = 0.f;   // turned by something else during this action (sum / the largest in a frame)
	inline int    frames = 0;
	inline double since = 0.;
	inline const char* what = "";

	// what of ours has the player now (nullptr = nothing)
	inline const char* Busy(RE::PlayerCharacter* pc)
	{
		if (g_killActive)
			return "a kill";
		if (g_airBusy || g_airRun.state != 0)
			return "an air kill";
		if (g_flick.state == 1 || FlickAnimArmed() || g_flickGunOn || g_kneelAt.load() >= 0.)
			return "the flick after a kill";
		{
			std::scoped_lock lk(g_mx);
			if (g_throw.clip >= 0)
				return g_throw.flick ? "the flick after a kill" : "a throw";
		}
		if (pc->IsInKillMove())
			return "a killmove";
		if (Grapple::Busy())   // 11-23 the rope launcher turns the player onto the wall
			return "the rope launcher";
		if (Chute::Active())   // 11-26 the parachute turns the body to the way it drifts
			return "the parachute";
		return nullptr;
	}

	inline void Hold(bool a_on)
	{
		auto* api = Api();
		if (!api || a_on == held)
			return;
		auto** vt = *reinterpret_cast<void***>(api);
		const auto h = SKSE::GetPluginHandle();
		std::uint8_t res;
		if (a_on)
			res = reinterpret_cast<std::uint8_t (*)(void*, SKSE::PluginHandle, float)>(vt[10])(api, h, 0.f);
		else
			res = reinterpret_cast<std::uint8_t (*)(void*, SKSE::PluginHandle)>(vt[12])(api, h);
		held = a_on && (res == 0 || res == 3);   // OK / already ours
		SKSE::log::info("heading guard: TDM yaw control {} (result {}{})", a_on ? "taken" : "given back", res,
			res == 4 ? ": another mod holds it" : res == 2 ? ": TDM must keep it" : "");
	}

	// the start of our pass: anything else turn the player since the last one?
	inline void Begin(RE::PlayerCharacter* pc)
	{
		const char* busy = Busy(pc);
		if (busy && !wasBusy) {
			Hold(true);
			drift = worst = 0.f;
			frames = 0;
			since = g_now;
			what = busy;
		} else if (busy && haveEnd) {
			const float d = WrapPi(pc->GetAngleZ() - lastEnd);
			if (std::abs(d) > 0.0005f) {
				drift += d;
				worst = std::max(worst, std::abs(d));
				++frames;
			}
		}
		if (!busy && wasBusy) {
			Hold(false);
			if (frames > 0)
				SKSE::log::info("heading guard: during {} ({:.2f} s) something else turned the player {:+.1f} deg in all, {} frame(s), at most {:.1f} deg in one{}", what,
					g_now - since, drift / kDeg, frames, worst / kDeg, std::string_view(what) == "a kill" || std::string_view(what) == "a killmove" ? " (a paired killmove aligns itself: expected there)" : "");
		}
		wasBusy = busy != nullptr;
	}

	// a knife thrown (not the flick: that turns itself) while TDM is locked on - the body onto that target, as TDM used to do it
	inline void FaceThrowTarget(RE::PlayerCharacter* pc, float delta)
	{
		if (!held)
			return;
		bool knife = false;
		{
			std::scoped_lock lk(g_mx);
			knife = g_throw.clip >= 0 && !g_throw.flick && g_throw.item == 0 && !g_throw.released;
		}
		if (!knife)
			return;
		auto* t = TdmLockedTarget();
		if (!t || t->IsDead())
			return;
		const auto  me = pc->GetPosition(), to = t->GetPosition();
		const float dh = WrapPi(std::atan2(to.x - me.x, to.y - me.y) - pc->GetAngleZ());
		const float step = 12.f * delta;
		pc->SetHeading(pc->GetAngleZ() + std::clamp(dh, -step, step));
	}

	// the end of our pass: the heading as we leave it
	inline void End(RE::PlayerCharacter* pc, float delta)
	{
		if (wasBusy)
			FaceThrowTarget(pc, delta);
		lastEnd = pc->GetAngleZ();
		haveEnd = true;
	}

	inline void Reset()
	{
		if (held)
			Hold(false);
		wasBusy = false;
		haveEnd = false;
	}
}
