	// ACB (Prowler) capes / mantle had part of their top weighted to the upper arms (so the elbow swinging back takes the cape with it
	// instead of cutting through it) - an arm raised over the head took that part up and out, the chains below hung: a stretched sheet.
	// arm's own bind, a child of it, local = identity - FSMP merges it into the skeleton renamed "hdtSSEPhysics_AutoRename_Armor_<id> HBCapeArmL"
	// under NPC L UpperArm. Here, right after the graph wrote the bones (the 0x7D UpdateAnimation hooks), its LOCAL rotation is set so that
	// it follows the arm's lift (elbow direction vs the chest's down, in NPC Spine2's frame - the locals the graph just wrote, not last
	// frame's worlds) only up to a soft cap: lift e, e' = e up to fCapeLiftKnee, then knee + span (1 - exp(-(e - knee) / span)). No
	// NiAVObject::Update anywhere: the engine's world pass later in the frame takes the local (the helper is a leaf, not an SMP bone).
	// Measured (tools_check\armswing.py): idles / hands on hips <= 47 deg, parachute 155-165, grapple 100-173.
	//
	// SkirtGuard (player, main thread): 11-18's Papyrus guard looked the robes' chains up by their plain names - FSMP renames them
	// (prefix above), so it never found one. Here by the name's end: each chain's tip against its root - much further than the chain's
	// rest length, or up toward the head, or no number (NaN), on two checks 0.5 s apart -> PlayerSmpReset
	namespace capeh
	{
		constexpr float kDown[3] = { 0.f, 0.1336f, -0.991f };   // the chest's down in NPC Spine2's frame (bind; the female and male skeletons agree)

		bool EndsWith(const char* s, const char* tail)
		{
			if (!s || !tail)
				return false;
			const auto n = std::strlen(s), m = std::strlen(tail);
			return n >= m && std::memcmp(s + n - m, tail, m) == 0;
		}

		struct Arm
		{
			RE::NiPointer<RE::NiAVObject>              ua, fa;
			std::vector<RE::NiPointer<RE::NiAVObject>> helpers;
		};
		struct Entry
		{
			RE::NiPointer<RE::NiAVObject> root, spine2;
			Arm                           arm[2];
			bool                          any = false;
			double                        scanAt = -1e9, usedAt = 0.;
		};
		std::mutex                              mx;      // the animation hooks run on job threads
		std::unordered_map<RE::FormID, Entry>   cache;
		std::atomic<int>                        seen{ 0 };   // actors found with a helper (log once per new one)
		// to nothing as the arm comes straight over the head and swings round with the least sway of the arm - the helper flipped
		// between coming down in front and behind (tools_check\helperjitter.py on the grapple clips: zip 71 of 255 frames, the
		// wall swing 85 deg in a frame for the arm's 24). It keeps last frame's axis: k = normalize(kAxisMemory * k_prev + d x down)
		// - the nearer vertical the arm, the more the old one wins (zip 0 jumps, the swing / launch now turn as the arm does).
		// Per upper arm node (under mx); forgotten after 0.5 s without an update (a new lift starts from its own axis)
		constexpr float kAxisMemory = 3.f;
		struct AxisMem
		{
			RE::NiPoint3 k;
			double       at = -1e9;
		};
		std::unordered_map<const RE::NiAVObject*, AxisMem> axes;   // under mx

		void Scan(RE::NiAVObject* a_root, Entry& e)
		{
			e = {};
			e.root.reset(a_root);
			e.spine2.reset(a_root->GetObjectByName("NPC Spine2 [Spn2]"));
			static const char* kUA[2] = { "NPC L UpperArm [LUar]", "NPC R UpperArm [RUar]" };
			static const char* kFA[2] = { "NPC L Forearm [LLar]", "NPC R Forearm [RLar]" };
			static const char* kH[2] = { "HBCapeArmL", "HBCapeArmR" };
			for (int i = 0; i < 2; ++i) {
				auto* ua = a_root->GetObjectByName(kUA[i]);
				auto* fa = a_root->GetObjectByName(kFA[i]);
				if (!ua || !fa)
					continue;
				e.arm[i].ua.reset(ua);
				e.arm[i].fa.reset(fa);
				if (auto* n = ua->AsNode())
					for (auto& c : n->GetChildren())
						if (c && EndsWith(c->name.c_str(), kH[i]))
							e.arm[i].helpers.emplace_back(c.get());
			}
			e.any = e.spine2 && (!e.arm[0].helpers.empty() || !e.arm[1].helpers.empty());
		}

		RE::NiMatrix3 AxisAngle(const RE::NiPoint3& k, float a)
		{
			const float c = std::cos(a), s = std::sin(a), t = 1.f - c;
			return RE::NiMatrix3(RE::NiPoint3{ c + k.x * k.x * t, k.x * k.y * t - k.z * s, k.x * k.z * t + k.y * s },
				RE::NiPoint3{ k.y * k.x * t + k.z * s, c + k.y * k.y * t, k.y * k.z * t - k.x * s },
				RE::NiPoint3{ k.z * k.x * t - k.y * s, k.z * k.y * t + k.x * s, c + k.z * k.z * t });
		}

		void Apply(RE::Actor* a)
		{
			if (!g_cfg.capeHelper || !a)
				return;
			auto* root = a->Get3D(false);
			if (!root)
				return;
			Entry e;   // a copy (the NiPointers hold the nodes): the cache is shared between the animation threads
			bool  fresh = false;
			{
				std::scoped_lock lk(mx);
				auto& c = cache[a->GetFormID()];
				if (c.root.get() != root || g_now - c.scanAt > (c.any ? 2.0 : 1.0)) {
					const bool had = c.any;
					Scan(root, c);
					c.scanAt = g_now;
					fresh = c.any && !had;
				}
				c.usedAt = g_now;
				if (!c.any)
					return;
				e = c;
			}
			if (fresh && seen.fetch_add(1) < 40)
				SKSE::log::info("cape helper: {:08X} '{}' - {} left / {} right helper bone(s) under the upper arms", a->GetFormID(), a->GetName(),
					e.arm[0].helpers.size(), e.arm[1].helpers.size());
			const float knee = g_cfg.capeLiftKnee, span = std::max(1.f, g_cfg.capeLiftSpan);
			const RE::NiPoint3 down{ kDown[0], kDown[1], kDown[2] };
			bool rescan = false;
			for (auto& arm : e.arm) {
				if (arm.helpers.empty() || !arm.ua || !arm.fa)
					continue;
				// the upper arm in NPC Spine2's frame, from this frame's locals (UpperArm <- CME L Clavicle <- Clavicle <- CME L Shoulder <- CME Spine2)
				RE::NiTransform M;
				bool ok = false;
				int  guard = 0;
				for (auto* o = arm.ua.get(); o && guard < 16; o = o->parent, ++guard) {
					if (o == e.spine2.get()) {
						ok = true;
						break;
					}
					M = o->local * M;
				}
				if (!ok || arm.fa->parent != arm.ua.get()) {
					rescan = true;
					continue;
				}
				const RE::NiMatrix3& R = M.rotate;
				RE::NiPoint3 d = R * arm.fa->local.translate;   // the elbow from the shoulder, in Spine2's frame
				const float dl = d.Length();
				RE::NiMatrix3 L;   // identity: the helper at rest under its arm
				if (dl > 1e-3f) {
					d /= dl;
					const float lift = std::acos(std::clamp(d.Dot(down), -1.f, 1.f)) * 57.2957795f;
					if (lift > knee) {
						const float capped = knee + span * (1.f - std::exp(-(lift - knee) / span));
						RE::NiPoint3 k = d.Cross(down);
						{   // 11-27: with last frame's axis (see AxisMem)
							std::scoped_lock lk(mx);
							auto& m = axes[arm.ua.get()];
							if (g_now - m.at < 0.5)
								k += m.k * kAxisMemory;
						}
						const float kl = k.Length();
						if (kl > 1e-4f) {
							k /= kl;
							{
								std::scoped_lock lk(mx);
								auto& m = axes[arm.ua.get()];
								m.k = k;
								m.at = g_now;
							}
							L = R.Transpose() * AxisAngle(k, (lift - capped) / 57.2957795f) * R;   // turned back down about the lift axis
						}
					}
				}
				for (auto& h : arm.helpers) {
					if (!h || h->parent != arm.ua.get()) {
						rescan = true;
						continue;
					}
					h->local.rotate = L;
					h->local.translate = { 0.f, 0.f, 0.f };
				}
			}
			if (rescan) {
				std::scoped_lock lk(mx);
				if (auto it = cache.find(a->GetFormID()); it != cache.end())
					it->second.scanAt = -1e9;
			}
		}

		// ---- the player's robe chains (main thread)
		struct Chain
		{
			RE::NiPointer<RE::NiAVObject> root, tip;
			float                         rest = 0.f;   // root -> tip at rest, in the root's own units
			std::string                   name;
		};
		std::vector<Chain>            g_chains;
		RE::NiPointer<RE::NiAVObject> g_r3, g_pelvis, g_spine1;
		double                        g_scanAt = -1e9, g_next = 0., g_quietUntil = 0.;
		int                           g_bad = 0, g_resets = 0;
		constexpr const char*         kRoots[] = { "HBEzSkirtA0", "HBEzSkirtD0", "HBEzSkirtG0", "HBEzSkirtJ0", "HBEzCapeA0",
			"HBSkirtB0", "HBSkirtD0", "HBSkirtG0", "HBSkirtJ0", "HBCapeL10", "HBCapeR10" };

		void Collect(RE::NiAVObject* o, int depth)
		{
			if (!o || depth > 40)
				return;
			for (auto* r : kRoots)
				if (EndsWith(o->name.c_str(), r)) {
					Chain c;
					c.root.reset(o);
					c.name = r;
					RE::NiTransform T;   // root -> tip, through the chain's own locals (FSMP writes worlds only: the locals stay at rest)
					auto* t = o;
					for (int k = 0; k < 64; ++k) {
						auto* n = t->AsNode();
						RE::NiAVObject* next = nullptr;
						if (n)
							for (auto& ch : n->GetChildren())
								if (ch) {
									next = ch.get();
									break;
								}
						if (!next)
							break;
						T = T * next->local;
						t = next;
					}
					if (t != o) {
						c.tip.reset(t);
						c.rest = T.translate.Length();
						g_chains.push_back(std::move(c));
					}
					return;
				}
			if (auto* n = o->AsNode())
				for (auto& ch : n->GetChildren())
					Collect(ch.get(), depth + 1);
		}

		void SkirtGuard(RE::PlayerCharacter* pc)
		{
			if (!g_cfg.skirtGuard || !pc || g_now < g_next)
				return;
			g_next = g_now + 0.5;
			{   // the animation threads' cache: actors not seen for 10 s go (main thread, here)
				std::scoped_lock lk(mx);
				for (auto it = cache.begin(); it != cache.end();)
					it = g_now - it->second.usedAt > 10. ? cache.erase(it) : std::next(it);
				for (auto it = axes.begin(); it != axes.end();)   // 11-27: the axes too (keys are raw pointers: only their time is trusted)
					it = g_now - it->second.at > 10. ? axes.erase(it) : std::next(it);
			}
			auto* r3 = pc->Get3D(false);
			if (!r3) {
				g_chains.clear();
				g_r3.reset();
				return;
			}
			if (r3 != g_r3.get() || g_now - g_scanAt > 3.0) {
				g_chains.clear();
				g_r3.reset(r3);
				g_pelvis.reset(r3->GetObjectByName("NPC Pelvis [Pelv]"));
				g_spine1.reset(r3->GetObjectByName("NPC Spine1 [Spn1]"));
				Collect(r3, 0);
				g_scanAt = g_now;
			}
			if (g_chains.empty() || !g_pelvis || !g_spine1 || g_now < g_quietUntil)
				return;
			RE::NiPoint3 up = g_spine1->world.translate - g_pelvis->world.translate;
			const float ul = up.Length();
			if (!(ul > 0.5f))
				return;
			up /= ul;
			const Chain* badC = nullptr;
			float badD = 0.f, badUp = 0.f, badRest = 0.f;
			for (auto& c : g_chains) {
				if (!c.root || !c.tip)
					continue;
				const float s = c.root->world.scale > 0.f ? c.root->world.scale : 1.f;   // the rest is in the root's own units
				const RE::NiPoint3 v = c.tip->world.translate - c.root->world.translate;
				const float d = v.Length(), u = v.Dot(up), rest = c.rest * s;
				if (!(d < rest * 1.5f + 5.f * s) || !(u < rest * 0.5f)) {   // written as !(ok): a NaN counts as bad
					badC = &c;
					badD = d;
					badUp = u;
					badRest = rest;
					break;
				}
			}
			if (!badC) {
				g_bad = 0;
				return;
			}
			if (++g_bad < 2)
				return;
			g_bad = 0;
			g_quietUntil = g_now + 1.5;
			++g_resets;
			SKSE::log::info("skirt guard: {} {:.0f} long ({:.0f} up), rest {:.0f} - SMP reset #{}", badC->name, badD, badUp, badRest, g_resets);
			PlayerSmpReset("the robe's skirt / cape stretched or flipped");
		}
	}
