// Why not: TESNPC::Activate (SE 1.5.97 id 24211) returns false at once for a living target whose life state is unconscious
// (+0x176) and again for one with the paralysed bit (+0x187) - the needle's sleeper is both (HB_SleepNeedleEffect). The prompt is
// still shown (GetActivateText asks neither), the press is swallowed.
// What this does: the Activate press, the player sneaking, the needle's sleeper under the crosshair or the nearest one within fPickReach
// in front -> TESObjectREFR::OpenContainer(sleeper, 2 = pickpocket) (id 50211, void(this, int32): it only stores the target handle and
// the mode and queues the ContainerMenu; nothing about the actor's state). The gates Activate would have asked are asked here: not a
// teammate, not a ghost, the race allows pickpocketing. Each item then goes through the game's own AttemptPickpocket (a knocked-down
// target: no roll; otherwise the usual chance). SE 1.5.97 only (the id was read there).
namespace SleepPick
{
	std::atomic<bool> g_req{ false };
	bool              g_said = false;

	void OnActivateDown() { g_req = true; }   // the input thread

	void Tick(RE::PlayerCharacter* pc)   // every frame, main thread
	{
		if (!g_req.exchange(false) || !g_cfg.sleepPick)
			return;
		if (REL::Module::get().version() != REL::Version{ 1, 5, 97, 0 }) {
			if (!g_said) {
				g_said = true;
				SKSE::log::info("sleep pick: off - game {} (the container call is known for 1.5.97 only)", REL::Module::get().version().string());
			}
			return;
		}
		auto* ui = RE::UI::GetSingleton();
		if (!ui || ui->GameIsPaused() || ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME) || ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME))
			return;
		if (!pc->IsSneaking() || pc->IsInKillMove() || g_killActive.load() || pc->IsOnMount())
			return;
		const auto ok = [&](RE::Actor* a) {
			if (!a || a == pc || a->IsDead() || !a->Is3DLoaded() || !NeedleAsleep(a) || a->IsPlayerTeammate() || a->IsGhost() || a->IsInKillMove())
				return false;
			auto* race = a->GetRace();
			return race && race->data.flags.any(RE::RACE_DATA::Flag::kAllowPickpocket);
		};
		RE::Actor* best = nullptr;
		if (auto* cp = RE::CrosshairPickData::GetSingleton()) {
			auto t = cp->GetActiveTarget().get();   // talk_probe.inc reads it the same way
			auto* a = t ? t->As<RE::Actor>() : nullptr;
			if (ok(a) && a->GetPosition().GetDistance(pc->GetPosition()) <= g_cfg.sleepPickReach + 60.f)
				best = a;
			else if (t)
				return;   // the press is for what the crosshair is on (a chest, a door, someone else): the game's own Activate has it
		}
		if (!best)
			if (auto* pl = RE::ProcessLists::GetSingleton()) {
				float bestD = g_cfg.sleepPickReach;
				for (auto& h : pl->highActorHandles) {
					auto  ptr = h.get();
					auto* a = ptr.get();
					if (!ok(a))
						continue;
					// by its chest, the root says little of a ragdoll
					auto*       root = a->Get3D(false);
					auto*       sp = root ? root->GetObjectByName("NPC Spine2 [Spn2]") : nullptr;
					const auto  at = sp ? sp->world.translate : a->GetPosition();
					const float d = at.GetDistance(pc->GetPosition());
					if (d < bestD && std::abs(pc->GetHeadingAngle(at, false)) <= 75.f) {
						bestD = d;
						best = a;
					}
				}
			}
		if (!best)
			return;
		using func_t = void (*)(RE::TESObjectREFR*, std::int32_t);
		static REL::Relocation<func_t> openContainer{ REL::ID(50211) };
		openContainer(best, 2);
		SKSE::log::info("sleep pick: the pickpocket menu on the needle's sleeper {:08X} '{}' ({:.0f} away, knock state {})", best->GetFormID(), best->GetName(),
			best->GetPosition().GetDistance(pc->GetPosition()), static_cast<int>(best->AsActorState()->GetKnockState()));
	}
}
