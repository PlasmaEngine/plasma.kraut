#include <KrautPlugin/Components/KrautTreeSelection.h>

#include <cassert>
#include <initializer_list>
#include <set>
#include <vector>

namespace
{
  struct Mesh
  {
    bool valid;
    bool IsValid() const { return valid; }
  };

  struct Lod
  {
    Mesh m_hMesh;
    float m_fMinLodDistance;
    float m_fMaxLodDistance;
  };

  template <typename T>
  struct Array : std::vector<T>
  {
    using std::vector<T>::vector;
    unsigned GetCount() const { return static_cast<unsigned>(this->size()); }
    bool IsEmpty() const { return this->empty(); }
    void PushBack(T value) { this->push_back(value); }
  };

  struct Pending
  {
    std::set<int> keys;
    bool Insert(int id) { return !keys.insert(id).second; } // Plasma set contract
  };

  struct Descriptor
  {
    Array<unsigned> m_GoodRandomSeeds;
    unsigned m_uiDefaultDisplaySeed = 42;
  };
}

int main()
{
  using namespace plKrautTreeSelection;
  Array<Lod> lods;
  auto choose = [&](float d, int forced = -1, float x = 1.0f, float y = 1.0f, float z = 1.0f)
  {
    return Select(lods, forced, d * d, x, y, z);
  };
  assert(choose(0) == -1);
  lods.push_back({{true}, 0, 0});
  assert(choose(5) == -1 && choose(100, 0) == 0);
  lods.push_back({{true}, 0, 10});
  lods.push_back({{true}, 10, 40});
  for (float d : {0.0f, 5.0f, 9.999f})
    assert(choose(d) == 1);
  for (float d : {10.0f, 39.0f, 40.0f, 41.0f, 100.0f})
    assert(choose(d) == 2);
  assert(choose(100, 0) == 0 && choose(100, 1) == 1 && choose(100, 17) == 2);
  assert(choose(19, -1, -3, 2, -1) == 1 && choose(20, -1, -3, 2, -1) == 2);
  assert(choose(5, -1, 0, 0, 0) == -1);
  lods[1].m_hMesh.valid = false;
  assert(choose(5) == 2 && choose(5, 1) == -1);
  lods[2].m_hMesh.valid = false;
  assert(choose(100) == -1);
  lods[1].m_hMesh.valid = true;
  assert(choose(100) == 1);

  Pending pending;
  Array<int> queue;
  for (int id : {1, 1, 2, 3, 2})
    EnqueueOnce(pending, queue, id);
  assert((queue == Array<int>{1, 2, 3}));
  pending.keys.clear();
  EnqueueOnce(pending, queue, 1);
  assert(queue.size() == 4 && queue.back() == 1);

  Descriptor desc;
  assert(ResolveSeed(desc, 0xFFFF, 5, 10) == 42);
  desc.m_GoodRandomSeeds = {7, 8, 9};
  assert(ResolveSeed(desc, 17, 5, 10) == 17);
  assert(ResolveSeed(desc, 0xFFFF, 5, 10) == 9);
  assert(ResolveSeed(desc, 0xFFFF, 0xFFFF, 0x10001) == 8);
  assert(ResolveSeed(desc, 0xFFFF, 0xFFFF, 0xFFFF) == 42);
}
