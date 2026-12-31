#pragma once

#include "beatsaber-hook/shared/config/rapidjson-utils.hpp"

#include "tracks/shared/Animation/Easings.h"

#include <functional>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

#include "sombrero/shared/ColorUtils.hpp"

#include "lighting/LerpType.hpp"
#include "custom-json-data/shared/CustomBeatmapData.h"

namespace GlobalNamespace {
class BasicBeatmapEventData;
class BeatmapObjectSpawnController;
}; // namespace GlobalNamespace

namespace Chroma {
class ChromaEventData;

// The light events of one type, in the order they happen
class LightEventTimeline {
public:
  using Entry = std::pair<GlobalNamespace::BeatmapEventData*, ChromaEventData*>;

  int Add(Entry entry, std::optional<std::vector<int>> const& lightIds);

  // The first event after `index` that changes this light, or nullptr
  Entry const* FindNext(int index, int lightId) const;

private:
  std::vector<Entry> events;
  std::vector<int> forAllLights;
  std::unordered_map<int, std::vector<int>> forLight;
};

class ChromaEventData {
public:
  ChromaEventData() = default;
  [[deprecated("Copy invoked")]]
  ChromaEventData(ChromaEventData const&) = default;
  ChromaEventData(ChromaEventData&&) = default;

  ChromaEventData& operator=(ChromaEventData&&) noexcept = default;
  ChromaEventData& operator=(ChromaEventData const&) = default;

  std::optional<Functions> Easing;

  std::optional<LerpType> LerpType;

  std::optional<std::vector<int>> LightID;

  std::optional<std::vector<int>> PropID;

  std::optional<Sombrero::FastColor> ColorData;

  struct GradientObjectData {
    float Duration;

    Sombrero::FastColor StartColor;

    Sombrero::FastColor EndColor;

    Functions Easing;
  };

  std::optional<GradientObjectData> GradientObject;

  // ChromaRingRotationEventData

  std::optional<std::string> NameFilter;

  std::optional<int> Direction;

  std::optional<bool> CounterSpin;

  std::optional<bool> Reset;

  std::optional<float> Step;

  std::optional<float> Prop;

  std::optional<float> Speed;

  std::optional<float> Rotation;

  float StepMult;

  float PropMult;

  float SpeedMult;

  // ChromaLaserSpeedEventData

  bool LockPosition;

  std::shared_ptr<LightEventTimeline> Timeline;

  int TimelineIndex = 0;
};

class ChromaEventDataManager {
public:
  static void deserialize(CustomJSONData::CustomBeatmapData* beatmapData);
};

constexpr ChromaEventData& getLightAD(CustomJSONData::JSONWrapper* customData) {
  auto& ad = customData->associatedData['C'];
  if (!ad.has_value()) {
    ad = std::make_any<Chroma::ChromaEventData>();
  }
  return std::any_cast<Chroma::ChromaEventData&>(ad);
}

constexpr ChromaEventData* getLightAD(GlobalNamespace::BeatmapEventData* beatmap) {
  auto customBeatmapEvent = il2cpp_utils::try_cast<CustomJSONData::CustomBeatmapEventData>(beatmap);
  if (!customBeatmapEvent) {
    return nullptr;
  }
  return &getLightAD(customBeatmapEvent.value()->customData);
}

} // namespace Chroma