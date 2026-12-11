	// Whoever wears HiddenBlade_Ezio.esp's KYWD 0xC47 HBQ3_RangedWard has ranged hits turned aside: arrows and bolts, missiles, lobbed
	// and cone projectiles, aimed fire-and-forget spells, our gun and thrown knives. Not streams: flamethrower / beam projectiles and
	// concentration spells (flames, frost, sparks) go through. Turned aside = the hit data dropped (no damage, no stagger, no hit
	// reaction) and an arrow's stick turned into a bounce (nothing left in the body). The player pays kCost Magicka a hit (too little:
	// it fails); the quest's NPC pays nothing. Mod event HB_Warded (sender = the one who wears it): the quest script shows it.
	namespace ward
	{
		constexpr RE::FormID kKwID = 0xC47;
		constexpr float      kCost = 25.f;
		RE::BGSKeyword*      g_kw = nullptr;
		std::mutex           g_wmx;
		RE::FormID           g_lastWho = 0;
		std::chrono::steady_clock::time_point g_lastAt{};

		void Load()
		{
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (dh && dh->LookupModByName("HiddenBlade_Ezio.esp"))
				g_kw = dh->LookupForm<RE::BGSKeyword>(kKwID, "HiddenBlade_Ezio.esp");
			SKSE::log::info("ward: the ring's keyword {}", g_kw ? "found" : "not there (HiddenBlade_Ezio.esp without quest three) - off");
		}

		// the ring slot (a ring is all that carries it today)
		bool Wears(RE::Actor* a)
		{
			if (!g_kw || !a || a->IsDead())
				return false;
			auto* worn = a->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kRing);
			return worn && worn->HasKeyword(g_kw);
		}

		// one hit of one thing may come by two roads (the engine's hit data, then our own damage): paid / told once
		bool Again(RE::Actor* a)
		{
			std::scoped_lock lk(g_wmx);
			return g_lastWho == a->GetFormID() && std::chrono::steady_clock::now() - g_lastAt < std::chrono::milliseconds(300);
		}
		void Remember(RE::Actor* a)
		{
			std::scoped_lock lk(g_wmx);
			g_lastWho = a->GetFormID();
			g_lastAt = std::chrono::steady_clock::now();
		}

		// the player pays; false = no Magicka left, the hit goes through
		bool Pay(RE::Actor* a)
		{
			if (!a->IsPlayerRef())
				return true;
			auto* av = a->AsActorValueOwner();
			if (!av || av->GetActorValue(RE::ActorValue::kMagicka) < kCost) {
				SKSE::log::info("ward: the player's Magicka is too low - the hit goes through");
				return false;
			}
			av->DamageActorValue(RE::ActorValue::kMagicka, kCost);
			return true;
		}

		void Note(RE::Actor* a, const char* a_what)
		{
			SKSE::log::info("ward: {:08X} '{}' turned aside {}", a->GetFormID(), a->GetName(), a_what);
			const auto h = a->GetHandle();
			SKSE::GetTaskInterface()->AddTask([h]() {
				if (auto x = h.get()) {
					SKSE::ModCallbackEvent ev{ "HB_Warded", "", 0.f, x.get() };
					if (auto* src = SKSE::GetModCallbackEventSource())
						src->SendEvent(&ev);
				}
			});
		}

		// true: turned aside (the caller drops what it was going to do)
		bool Turn(RE::Actor* a, const char* a_what)
		{
			if (!Wears(a))
				return false;
			if (Again(a))
				return true;
			if (!Pay(a))
				return false;
			Remember(a);
			Note(a, a_what);
			return true;
		}

		// the engine's hit data from a projectile (ApplyHitOther: arrows, spells' projectiles, traps)
		bool Hit(RE::Actor* a_victim, RE::HitData& a_hit)
		{
			if (!Wears(a_victim))
				return false;
			auto  src = a_hit.sourceRef.get();
			auto* proj = src ? src->As<RE::Projectile>() : nullptr;
			auto* base = proj ? proj->GetProjectileBase() : nullptr;
			if (!base || base->IsFlamethrower() || base->IsBeam())
				return false;   // a trap, or a stream
			if (!Turn(a_victim, base->IsArrow() ? "an arrow / bolt" : "a projectile"))
				return false;
			// nothing stays in it: a stick (or impale) on it becomes a bounce
			auto& rt = proj->GetProjectileRuntimeData();
			for (auto* imp : rt.impacts)
				if (imp && (imp->impactResult == RE::ImpactResult::kStick || imp->impactResult == RE::ImpactResult::kImpale)) {
					imp->impactResult = RE::ImpactResult::kBounce;
					SKSE::log::info("ward: the {} on {:08X} bounces off", base->IsArrow() ? "arrow" : "projectile", a_victim->GetFormID());
				}
			return true;
		}

		// a spell's effect landing on it (MagicTarget::AddTarget): aimed and not concentration - a firebolt, an ice spike, a fireball's
		// blast - is turned aside (one spell's several effects come one after another: paid once)
		bool Spell(RE::Actor* a_victim, RE::MagicTarget::AddTargetData& d)
		{
			if (!Wears(a_victim) || !d.magicItem || d.caster == a_victim)
				return false;
			auto* m = d.magicItem;
			if (m->GetDelivery() != RE::MagicSystem::Delivery::kAimed || m->GetCastingType() == RE::MagicSystem::CastingType::kConcentration)
				return false;
			return Turn(a_victim, m->GetName());
		}
	}
