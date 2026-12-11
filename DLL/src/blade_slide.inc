// The bracer's two blades (bl_bracer_build.py) are the same piece in two places, both weighted 100% to NPC <S> ForearmTwist1, apart by a
// fixed move (EXTEND 11.5 along the arm and a little across; the body morphs move them as one piece, so the move is the same on any body).
// Each extended blade's skin is pointed at a node of ours under that bone (its skin's bone world transform -> our node's world): moved back
// by that offset it draws where the retracted one is. Sliding: the extended blade shown and moved from there to its own place (out) or back
// (in); fully in, the retracted blade is shown again. The offset is read off the skin data (each bone's bound centre is in the bone's space).
namespace BladeSlide
{
	struct Rig
	{
		RE::NiPointer<RE::NiAVObject> shape;       // the extended blade (3rd or 1st person)
		RE::NiPointer<RE::NiNode>     proxy;       // ours, under its bone
		RE::NiPointer<RE::NiAVObject> bone;
		RE::NiSkinInstance*           skin = nullptr;
		std::uint32_t                 index = 0;   // its bone in the skin
		RE::NiPoint3                  d;           // retracted -> extended, in the bone's space
	};
	inline std::vector<Rig> g_rigs[2];   // [side], main thread
	inline float            g_pos[2] = { 0.f, 0.f };   // 0 in, 1 out

	// the skin's ForearmTwist1 entry of a shape: its index, its bone, the bound centre in that bone's space
	inline bool TwistOf(RE::NiAVObject* a_shape, RE::NiSkinInstance*& a_skin, std::uint32_t& a_index, RE::NiAVObject*& a_bone, RE::NiPoint3& a_centre)
	{
		auto* geom = a_shape ? a_shape->AsGeometry() : nullptr;
		auto* skin = geom ? geom->GetGeometryRuntimeData().skinInstance.get() : nullptr;
		auto* data = skin ? skin->skinData.get() : nullptr;
		if (!data || !skin->bones || !skin->boneWorldTransforms)
			return false;
		for (std::uint32_t i = 0; i < data->GetBoneCount(); ++i) {
			auto* b = skin->bones[i];
			if (b && b->name.c_str() && std::string_view(b->name.c_str()).find("ForearmTwist1") != std::string_view::npos) {
				a_skin = skin;
				a_index = i;
				a_bone = b;
				a_centre = data->GetBoneDataBound(i).center;
				return true;
			}
		}
		return false;
	}

	inline void Unhook(Rig& r)
	{
		if (r.skin && r.bone && r.proxy && r.skin->boneWorldTransforms[r.index] == &r.proxy->world)
			r.skin->boneWorldTransforms[r.index] = &r.bone->world;   // its own bone again
		if (r.proxy && r.proxy->parent)
			r.proxy->parent->DetachChild(r.proxy.get());
	}

	// after every rescan (main thread): the extended blades of each side hooked once, the gone ones let go
	inline void Sync(const std::vector<RE::NiPointer<RE::NiAVObject>> (&a_out)[2], const std::vector<RE::NiPointer<RE::NiAVObject>> (&a_in)[2],
		const std::vector<RE::NiPointer<RE::NiAVObject>> (&a_in1P)[2], bool a_on)
	{
		for (int s = 0; s < 2; ++s) {
			auto& rigs = g_rigs[s];
			// let go of what is no longer a worn blade (or everything, the slide off)
			for (auto it = rigs.begin(); it != rigs.end();) {
				const bool keep = a_on && std::any_of(a_out[s].begin(), a_out[s].end(), [&](const auto& o) { return o.get() == it->shape.get(); }) &&
				                  it->skin->boneWorldTransforms[it->index] == &it->proxy->world;
				if (keep) {
					++it;
					continue;
				}
				Unhook(*it);
				it = rigs.erase(it);
			}
			if (!a_on)
				continue;
			// the retracted blade's centre in the bone's space: any of this side's (the same piece in every copy)
			RE::NiPoint3 inC;
			bool         haveIn = false;
			for (auto* list : { &a_in[s], &a_in1P[s] })
				for (auto& o : *list) {
					RE::NiSkinInstance* sk;
					std::uint32_t       ix;
					RE::NiAVObject*     bn;
					if (!haveIn && TwistOf(o.get(), sk, ix, bn, inC))
						haveIn = true;
				}
			if (!haveIn)
				continue;
			for (auto& o : a_out[s]) {
				if (std::any_of(rigs.begin(), rigs.end(), [&](const Rig& r) { return r.shape.get() == o.get(); }))
					continue;
				Rig          r;
				RE::NiAVObject* bone = nullptr;
				RE::NiPoint3 outC;
				if (!TwistOf(o.get(), r.skin, r.index, bone, outC) || !bone->AsNode())
					continue;
				r.d = outC - inC;
				const float len = r.d.Length();
				if (len < 3.f || len > 30.f) {   // not the bracer we know: left as it is (swapped in one frame)
					SKSE::log::warn("blade slide: {} side {} - offset {:.1f} ({:.1f} {:.1f} {:.1f}) is not a rail's, not hooked", o->name.c_str(), s, len, r.d.x, r.d.y, r.d.z);
					continue;
				}
				r.shape = o;
				r.bone.reset(bone);
				auto* p = RE::NiNode::Create(0);
				p->name = "HB_BladeSlide";
				p->local.translate = r.d * -(1.f - g_pos[s]);
				bone->AsNode()->AttachChild(p, true);
				RE::NiUpdateData ud{};
				p->Update(ud);
				r.proxy.reset(p);
				r.skin->boneWorldTransforms[r.index] = &p->world;
				SKSE::log::info("blade slide: {} side {} hooked on '{}' (skin bone {} of {}), rail {:.1f} ({:.2f} {:.2f} {:.2f})", o->name.c_str(), s, bone->name.c_str(),
					r.index, r.skin->skinData->GetBoneCount(), len, r.d.x, r.d.y, r.d.z);
				rigs.push_back(std::move(r));
			}
		}
	}

	inline bool Hooked(int s) { return !g_rigs[s].empty(); }

	// every frame (main thread): toward a_out over fSlideOutTime / fSlideInTime; the extended blade placed along its rail
	inline void Step(int s, bool a_out, float a_dt, float a_outTime, float a_inTime)
	{
		auto& p = g_pos[s];
		if (a_out)
			p = a_outTime <= 0.f ? 1.f : std::min(1.f, p + a_dt / a_outTime);
		else
			p = a_inTime <= 0.f ? 0.f : std::max(0.f, p - a_dt / a_inTime);
		const float e = a_out ? 1.f - (1.f - p) * (1.f - p) : p * p * (3.f - 2.f * p);   // out: a spring's start; in: eased both ends
		RE::NiUpdateData ud{};
		for (auto& r : g_rigs[s]) {
			r.proxy->local.translate = r.d * -(1.f - e);
			r.proxy->Update(ud);
		}
	}
}
