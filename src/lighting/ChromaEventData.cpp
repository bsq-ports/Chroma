#include "lighting/ChromaEventData.hpp"

#include "ChromaLogger.hpp"
#include "GlobalNamespace/BeatmapData.hpp"
#include "System/Collections/Generic/List_1.hpp"

#include "custom-json-data/shared/CustomBeatmapData.h"

#include "utils/ChromaUtils.hpp"

#include <limits>
#include <ranges>

using namespace ChromaUtils;

void Chroma::ChromaEventDataManager::deserialize(CustomJSONData::CustomBeatmapData* beatmapData) {
  auto* beatmapDataCast = beatmapData;

  bool v2 = beatmapDataCast->v2orEarlier;

  auto const& beatmapEventDatas = beatmapDataCast->beatmapEventDatas;

  ChromaLogger::Logger.debug("Deserializing Chroma events, count: {}", beatmapEventDatas.size());
  for (auto* beatmapEvent : beatmapEventDatas) {

    auto customBeatmapEvent = il2cpp_utils::try_cast<CustomJSONData::CustomBeatmapEventData>(beatmapEvent);

    if (!customBeatmapEvent) {
      continue;
    }

    if (!customBeatmapEvent.value()->customData) {
      continue;
    }
    auto const& optionalDynData = customBeatmapEvent.value()->customData->value;


    // ASSIGN
    ChromaEventData& chromaEventData = getLightAD(customBeatmapEvent.value()->customData);
    if (optionalDynData) {
      rapidjson::Value const& unwrappedData = *optionalDynData;

      if (v2) {
        auto gradientJSON = unwrappedData.FindMember(NewConstants::V2_LIGHT_GRADIENT.data());
        if (gradientJSON != unwrappedData.MemberEnd() && !gradientJSON->value.IsNull() && gradientJSON->value.IsObject()) {
          auto const& gValue = gradientJSON->value;

          float duration = ChromaUtils::getIfExists<float>(gValue, Chroma::NewConstants::V2_DURATION).value_or(0);

          Sombrero::FastColor initcolor =
              ChromaUtils::ChromaUtilities::GetColorFromData(gValue, Chroma::NewConstants::V2_START_COLOR).value();

          Sombrero::FastColor endcolor = ChromaUtils::ChromaUtilities::GetColorFromData(gValue, Chroma::NewConstants::V2_END_COLOR).value();

          std::string_view easingString = gValue.FindMember(Chroma::NewConstants::V2_EASING.data())->value.GetString();

          Functions easing;

          if (easingString.empty()) {
            easing = Functions::EaseLinear;
          } else {
            easing = FunctionFromStr(easingString);
          }

          chromaEventData.GradientObject = std::make_optional(
              ChromaEventData::GradientObjectData{ .Duration = duration, .StartColor = initcolor, .EndColor = endcolor, .Easing = easing });
        }

        auto propId = unwrappedData.FindMember(Chroma::NewConstants::V2_PROPAGATION_ID.data());
        // Prop ID is deprecated apparently.
        // https://github.com/Aeroluna/Chroma/commit/711cb19f7d03a1776a24cef52fd8ef6fd7685a2b#diff-b8fcfff3ebc4ceb7b43d8401d9f50750dc88326d0a87897c5593923e55b23879R41
        if (propId != unwrappedData.MemberEnd()) {
          rapidjson::Value const& propIDData = propId->value;

          std::vector<int> propIds;

          if (propIDData.IsNumber()) {
            auto propIdLong = propIDData.GetInt();
            propIds.push_back(propIdLong);
          } else {
            // It's a list
            if (propIDData.IsObject()) {
              auto const& propIDobjects = propIDData.GetObject();
              propIds.reserve(propIDobjects.MemberCount());

              for (auto const& lightId : propIDobjects) {
                auto propId = lightId.value.GetInt64();
                propIds.push_back(static_cast<int>(propId));
              }
            } else if (propIDData.IsArray()) {
              auto const& propIDArray = propIDData.GetArray();
              propIds.reserve(propIDArray.Size());

              for (auto const& lightId : propIDArray) {
                auto propId = lightId.GetInt64();
                propIds.push_back(static_cast<int>(propId));
              }
            } else {
              ChromaLogger::Logger.error("Prop id type is not array or number!");
            }
          }

          chromaEventData.PropID = propIds;
        }
      }

      auto easingString = getIfExistsOpt<std::string>(optionalDynData, v2 ? NewConstants::V2_EASING : NewConstants::EASING);

      if (easingString) {
        Functions easing;

        if (easingString->empty()) {
          easing = Functions::EaseLinear;
        } else {
          easing = FunctionFromStr(*easingString);
        }

        chromaEventData.Easing = easing;
      }

      auto lerpTypeStr = getIfExistsOpt<std::string>(optionalDynData, v2 ? NewConstants::V2_LERP_TYPE : NewConstants::LERP_TYPE);

      if (lerpTypeStr) {
        LerpType lerpType;

        if (easingString->empty()) {
          lerpType = LerpType::RGB;
        } else {
          lerpType = LerpTypeFromString(*easingString);
        }

        chromaEventData.LerpType = lerpType;
      }

      auto lightId = unwrappedData.FindMember(v2 ? NewConstants::V2_LIGHT_ID.data() : NewConstants::LIGHT_ID.data());

      if (lightId != unwrappedData.MemberEnd()) {
        rapidjson::Value const& lightIdData = lightId->value;
        std::vector<int> lightIds;

        if (lightIdData.IsNumber()) {
          auto lightIdLong = lightIdData.GetInt64();
          lightIds.push_back(static_cast<int>(lightIdLong));

        } else if (lightIdData.IsArray()) {
          lightIds.reserve(lightIdData.Size());
          // It's an array
          auto const& lightIDobjects = lightIdData.GetArray();
          for (auto const& lightId : lightIDobjects) {
            lightIds.push_back(lightId.GetInt());
          }
        } else {
          ChromaLogger::Logger.error("Light id type is not array or number!");
        }

        chromaEventData.LightID = lightIds;
      }

      // Light stuff
      chromaEventData.ColorData = ChromaUtilities::GetColorFromData(optionalDynData, v2);


      // RING STUFF
      chromaEventData.NameFilter =
          getIfExistsOpt<std::string>(optionalDynData, v2 ? NewConstants::V2_NAME_FILTER : NewConstants::NAME_FILTER);
      chromaEventData.Direction = getIfExistsOpt<int>(optionalDynData, v2 ? NewConstants::V2_DIRECTION : NewConstants::DIRECTION);
      chromaEventData.CounterSpin = v2 ? getIfExistsOpt<bool>(optionalDynData, NewConstants::V2_COUNTER_SPIN) : std::nullopt;
      chromaEventData.Reset = v2 ? getIfExistsOpt<bool>(optionalDynData, NewConstants::V2_RESET) : std::nullopt;

      std::optional<float> speed = getIfExistsOpt<float>(optionalDynData, v2 ? NewConstants::V2_SPEED : NewConstants::SPEED);

      if (!speed && v2) {
        speed = getIfExistsOpt<float>(optionalDynData, NewConstants::V2_PRECISE_SPEED);
      }

      chromaEventData.Prop = getIfExistsOpt<float>(optionalDynData, v2 ? NewConstants::V2_PROP : NewConstants::PROP);
      chromaEventData.Step = getIfExistsOpt<float>(optionalDynData, v2 ? NewConstants::V2_STEP : NewConstants::STEP);
      chromaEventData.Speed = speed;
      chromaEventData.Rotation = getIfExistsOpt<float>(optionalDynData, v2 ? NewConstants::V2_ROTATION : NewConstants::ROTATION);
    }

    chromaEventData.StepMult = v2 ? getIfExistsOpt<float>(optionalDynData, NewConstants::V2_STEP_MULT, 1.0F) : 1;
    chromaEventData.PropMult = v2 ? getIfExistsOpt<float>(optionalDynData, NewConstants::V2_PROP_MULT, 1.0F) : 1;
    chromaEventData.SpeedMult = v2 ? getIfExistsOpt<float>(optionalDynData, NewConstants::V2_SPEED_MULT, 1.0F) : 1;

    // Light stuff again
    chromaEventData.LockPosition =
        getIfExistsOpt<bool>(optionalDynData, v2 ? NewConstants::V2_LOCK_POSITION : NewConstants::LOCK_POSITION, false);
  }

  std::unordered_map<int, std::shared_ptr<LightEventTimeline>> timelines;
  for (auto* beatmapEventData : beatmapEventDatas) {
    auto basicBeatmapEventDataOpt = il2cpp_utils::try_cast<CustomJSONData::CustomBeatmapEventData>(beatmapEventData);
    if (!basicBeatmapEventDataOpt) {
      continue;
    }
    auto const& basicBeatmapEventData = *basicBeatmapEventDataOpt;
    if (!basicBeatmapEventData->customData) {
      ChromaLogger::Logger.warn("Beatmap event at time {} has no custom data, skipping for next same type logic", basicBeatmapEventData->time);
      continue;
    }

    auto& currentEventData = getLightAD(basicBeatmapEventData->customData);
    auto& timeline = timelines[(int)basicBeatmapEventData->basicBeatmapEventType.value__];
    if (!timeline) {
      timeline = std::make_shared<LightEventTimeline>();
    }

    currentEventData.TimelineIndex = timeline->Add({ basicBeatmapEventData, &currentEventData }, currentEventData.LightID);
    currentEventData.Timeline = timeline;
  }
}

int Chroma::LightEventTimeline::Add(Entry entry, std::optional<std::vector<int>> const& lightIds) {
  int index = static_cast<int>(events.size());
  events.push_back(entry);
  if (!lightIds) {
    forAllLights.push_back(index);
  } else {
    for (auto id : *lightIds) {
      forLight[id].push_back(index);
    }
  }
  return index;
}

Chroma::LightEventTimeline::Entry const* Chroma::LightEventTimeline::FindNext(int index, int lightId) const {
  int next = static_cast<int>(events.size());
  auto search = [&](std::vector<int> const& indices) {
    auto it = std::ranges::upper_bound(indices, index);
    if (it == indices.end()) {
      return false;
    }
    next = std::min(next, *it);
    return true;
  };
  auto searchLight = [&](int id) {
    auto it = forLight.find(id);
    return it != forLight.end() && search(it->second);
  };

  search(forAllLights);
  // An event for light -1 counts for lights that no later event names
  if (!searchLight(lightId)) {
    searchLight(-1);
  }
  return next < events.size() ? &events[next] : nullptr;
}
