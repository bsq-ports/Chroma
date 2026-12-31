#include "environment_enhancements/GeometryMerger.hpp"
#include "ChromaLogger.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numbers>
#include <ranges>
#include <vector>

#include "UnityEngine/Bounds.hpp"
#include "UnityEngine/CombineInstance.hpp"
#include "UnityEngine/Material.hpp"
#include "UnityEngine/Mesh.hpp"
#include "UnityEngine/MeshFilter.hpp"
#include "UnityEngine/MeshRenderer.hpp"
#include "UnityEngine/Rendering/IndexFormat.hpp"
#include "UnityEngine/Rendering/ShadowCastingMode.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/Vector2.hpp"
#include "UnityEngine/Vector3.hpp"

using namespace UnityEngine;

namespace {

// Fewer aren't worth merging
constexpr size_t MIN_PIECES = 100;
// Unity's sphere has 768 triangles, so distant ones use the first of these that still looks round
constexpr std::array SPHERE_SIDES = { 10, 14, 20, 26 };
// How far a simpler sphere may be from round, in radians as the player sees it
constexpr float MAX_SPHERE_ERROR = 0.0026F;

Mesh* GetSphereMesh(int around) {
  static std::map<int, SafePtrUnity<Mesh>> meshes;
  auto& mesh = meshes[around];
  if (mesh) {
    return mesh.ptr();
  }

  int down = around / 2;
  int count = (around + 1) * (down + 1);
  ArrayW<Vector3> vertices(count);
  ArrayW<Vector3> normals(count);
  ArrayW<Vector2> uv(count);
  std::vector<int> triangles;

  for (int y = 0; y <= down; y++) {
    float v = static_cast<float>(y) / static_cast<float>(down);
    float height = std::numbers::pi_v<float> * (v - 0.5F);
    for (int x = 0; x <= around; x++) {
      float u = static_cast<float>(x) / static_cast<float>(around);
      float angle = 2 * std::numbers::pi_v<float> * u;
      int i = (y * (around + 1)) + x;
      normals[i] = Vector3(std::cos(height) * std::cos(angle), std::sin(height), std::cos(height) * std::sin(angle));
      vertices[i] = Vector3(normals[i].x / 2, normals[i].y / 2, normals[i].z / 2);
      uv[i] = Vector2(u, v);

      if (x == around || y == down) {
        continue;
      }
      int above = i + around + 1;
      if (y > 0) {
        triangles.insert(triangles.end(), { i, above, i + 1 });
      }
      if (y < down - 1) {
        triangles.insert(triangles.end(), { i + 1, above, above + 1 });
      }
    }
  }

  mesh = Mesh::New_ctor();
  mesh->set_vertices(vertices);
  mesh->set_normals(normals);
  mesh->set_uv(uv);
  mesh->set_triangles(ArrayW<int>(triangles));
  return mesh.ptr();
}

Mesh* SimplifySphere(Mesh* sphere, Bounds bounds) {
  auto extents = bounds.get_extents();
  float radius = std::max({ extents.x, extents.y, extents.z });
  float apparentRadius = radius / std::max(bounds.get_center().get_magnitude() - radius, 0.5F);

  for (int sides : SPHERE_SIDES) {
    if (apparentRadius * (1 - std::cos(std::numbers::pi_v<float> / static_cast<float>(sides))) < MAX_SPHERE_ERROR) {
      return GetSphereMesh(sides);
    }
  }
  return sphere;
}

} // namespace

void Chroma::GeometryMerger::Add(GameObject* geometry) {
  geometries.emplace_back(geometry);
}

void Chroma::GeometryMerger::Remove(GameObject* geometry) {
  std::erase(geometries, geometry);
}

void Chroma::GeometryMerger::Merge(bool simplifySpheres) const {
  if (geometries.size() < MIN_PIECES) {
    return;
  }

  // By distance, as drawing the nearest first lets the GPU skip what's hidden behind
  std::map<Material*, std::multimap<float, CombineInstance>> groups;

  for (auto* geometry : geometries) {
    if (!geometry->get_activeInHierarchy()) {
      continue;
    }

    auto* renderer = geometry->GetComponent<MeshRenderer*>();
    auto bounds = renderer->get_bounds();
    auto mesh = geometry->GetComponent<MeshFilter*>()->get_sharedMesh();
    if (simplifySpheres && mesh->get_name() == "Sphere") {
      mesh = SimplifySphere(mesh, bounds);
    }

    CombineInstance instance{};
    instance.set_mesh(mesh);
    instance.set_subMeshIndex(0); // the constructor leaves it uninitialized
    instance.set_transform(geometry->get_transform()->get_localToWorldMatrix());
    groups[renderer->get_sharedMaterial()].emplace(bounds.get_center().get_sqrMagnitude(), instance);

    // Keep the original for collision and lookups
    renderer->set_enabled(false);
  }

  for (auto const& [material, pieces] : groups) {
    ArrayW<CombineInstance> instances(pieces.size());
    std::ranges::copy(pieces | std::views::values, instances.begin());

    auto* mesh = Mesh::New_ctor();
    mesh->set_indexFormat(Rendering::IndexFormat::UInt32);
    mesh->CombineMeshes(instances, true, true);
    createdMeshes.emplace_back(mesh);

    auto* merged = GameObject::New_ctor("MergedGeometry");
    merged->set_layer(geometries.front()->get_layer());
    merged->AddComponent<MeshFilter*>()->set_sharedMesh(mesh);

    auto* renderer = merged->AddComponent<MeshRenderer*>();
    renderer->set_sharedMaterial(material);
    renderer->set_shadowCastingMode(Rendering::ShadowCastingMode::Off);
    renderer->set_receiveShadows(false);
  }

  ChromaLogger::Logger.info("Merged {} geometries into {} meshes", geometries.size(), groups.size());
}

void Chroma::GeometryMerger::Reset() {
  for (auto& mesh : createdMeshes) {
    if (mesh) {
      Object::Destroy(mesh.ptr());
    }
  }
  createdMeshes.clear();
}
