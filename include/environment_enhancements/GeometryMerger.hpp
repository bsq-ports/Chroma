#pragma once

#include <vector>

#include "beatsaber-hook/shared/utils/gc-alloc.hpp"
#include "beatsaber-hook/shared/utils/typedefs-wrappers.hpp"

#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Mesh.hpp"

namespace Chroma {

/// Merges geometry that never moves, as drawing every piece is slow even with GPU instancing
class GeometryMerger {
public:
  void Add(UnityEngine::GameObject* geometry);
  void Remove(UnityEngine::GameObject* geometry);
  /// Simpler spheres only work if the player never gets closer to them
  void Merge(bool simplifySpheres) const;

  static void Reset();

private:
  // gc_allocator keeps these from being collected
  std::vector<UnityEngine::GameObject*, gc_allocator<UnityEngine::GameObject*>> geometries;

  inline static std::vector<SafePtrUnity<UnityEngine::Mesh>> createdMeshes;
};

} // namespace Chroma
