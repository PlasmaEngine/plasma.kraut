#pragma once

#include <cmath>

namespace plKrautTreeSelection
{
  /// A zero-width range is reserved for explicit previews. Automatic selection holds the last
  /// regular mesh beyond its far bound until an impostor handoff is available.
  template <class Lods>
  int Select(const Lods& lods, int iOverride, float fDistanceSquared, float x, float y, float z)
  {
    if (iOverride >= 0 && static_cast<unsigned>(iOverride) < lods.GetCount())
      return lods[iOverride].m_hMesh.IsValid() ? iOverride : -1;

    const float fScale = (std::abs(x) + std::abs(y) + std::abs(z)) / 3.0f;
    if (!(fScale > 0.0f) || !std::isfinite(fScale) || !(fDistanceSquared >= 0.0f))
      return -1;

    int iLast = -1;
    for (unsigned i = 0; i < lods.GetCount(); ++i)
    {
      const auto& lod = lods[i];
      if (!lod.m_hMesh.IsValid() || !(lod.m_fMaxLodDistance > lod.m_fMinLodDistance) || lod.m_fMinLodDistance < 0.0f)
        continue;

      // Intervals are ordered. If a mesh is missing, use the next coarser mesh across the gap.
      const float fMax = fScale * lod.m_fMaxLodDistance;
      if (fDistanceSquared < fMax * fMax)
        return static_cast<int>(i);
      iLast = static_cast<int>(i);
    }
    return iLast;
  }

  template <class Descriptor>
  unsigned ResolveSeed(const Descriptor& desc, unsigned customSeed, unsigned variationIndex, unsigned stableSeed)
  {
    if (customSeed != 0xFFFF)
      return customSeed;
    const unsigned index = variationIndex == 0xFFFF ? (stableSeed & 0xFFFF) : variationIndex;
    if (index == 0xFFFF || desc.m_GoodRandomSeeds.IsEmpty())
      return desc.m_uiDefaultDisplaySeed;
    return desc.m_GoodRandomSeeds[index % desc.m_GoodRandomSeeds.GetCount()];
  }

  template <class Set, class Queue, class Handle>
  void EnqueueOnce(Set& pending, Queue& queue, const Handle& handle)
  {
    // plHashSet::Insert reports whether a key already existed.
    if (!pending.Insert(handle))
      queue.PushBack(handle);
  }
}
