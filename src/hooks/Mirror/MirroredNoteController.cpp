#include "Chroma.hpp"

#include "ChromaController.hpp"
#include "ChromaLogger.hpp"

#include "GlobalNamespace/BaseNoteVisuals.hpp"
#include "GlobalNamespace/BombNoteController.hpp"
#include "GlobalNamespace/MirroredBombNoteController.hpp"
#include "GlobalNamespace/IGameNoteMirrorable.hpp"
#include "GlobalNamespace/INoteMirrorable.hpp"
#include "GlobalNamespace/SaberBurnMarkArea.hpp"

#include "colorizer/NoteColorizer.hpp"
#include "colorizer/BombColorizer.hpp"
#include "utils/ChromaUtils.hpp"

using namespace GlobalNamespace;
using namespace Chroma;
using namespace UnityEngine;

template <>
struct ::il2cpp_utils::il2cpp_type_check::MetadataGetter<
    &GlobalNamespace::MirroredNoteController_1<IGameNoteMirrorable*>::UpdatePositionAndRotation> {
  static constexpr std::size_t size = 0xFABC; // random garbage
  constexpr static std::size_t addrs = 0x260faf4; // random garbage

  static MethodInfo const* methodInfo() {
    return il2cpp_utils::FindMethod(classof(GlobalNamespace::MirroredNoteController_1<IGameNoteMirrorable*>*),
                                    "UpdatePositionAndRotation");
  }
};

template <>
struct ::il2cpp_utils::il2cpp_type_check::MetadataGetter<
    &GlobalNamespace::MirroredNoteController_1<INoteMirrorable*>::UpdatePositionAndRotation> {
  static constexpr std::size_t size = 0xFABC;     // random garbage
  constexpr static std::size_t addrs = 0x260faf4; // random garbage

  static MethodInfo const* methodInfo() {
    return il2cpp_utils::FindMethod(classof(GlobalNamespace::MirroredNoteController_1<INoteMirrorable*>*),
                                    "UpdatePositionAndRotation");
  }
};

void UpdateMirror(NoteControllerBase* noteController, GlobalNamespace::NoteControllerBase* followedNote) {
  static auto* MirroredBombNoteControllerKlass = classof(MirroredBombNoteController*);
  if (ASSIGNMENT_CHECK(MirroredBombNoteControllerKlass, noteController->klass)) {
    BombColorizer::ColorizeBomb(noteController, BombColorizer::GetBombColorizer(followedNote)->getColor());
  } else {
    if (ChromaController::DoColorizerSabers()) {
      NoteColorizer::ColorizeNote(noteController, NoteColorizer::GetNoteColorizer(followedNote)->getColor());
    }
  }
}

MAKE_HOOK_FIND_VERBOSE(MirroredNoteController_UpdatePositionAndRotationGeneric,
                       il2cpp_utils::il2cpp_type_check::MetadataGetter<
                           &GlobalNamespace::MirroredNoteController_1<INoteMirrorable*>::UpdatePositionAndRotation>::methodInfo(),
                       void,
                MirroredNoteController_1<INoteMirrorable*>* self, MethodInfo const* methodInfo) {
  MirroredNoteController_UpdatePositionAndRotationGeneric(self, methodInfo);

  // Shared generic code can also run for the other specialization.
  static auto* controllerClass = classof(MirroredNoteController_1<INoteMirrorable*>*);
  if (!ChromaController::DoChromaHooks() || !self || !ASSIGNMENT_CHECK(controllerClass, self->klass)) {
    return;
  }

  UpdateMirror(self, reinterpret_cast<NoteControllerBase*>(self->followedNote));
}

MAKE_HOOK_FIND_VERBOSE(MirroredNoteController_UpdatePositionAndRotationCubeGeneric,
                       il2cpp_utils::il2cpp_type_check::MetadataGetter<
                           &GlobalNamespace::MirroredNoteController_1<IGameNoteMirrorable*>::UpdatePositionAndRotation>::methodInfo(),
                       void,
                MirroredNoteController_1<IGameNoteMirrorable*>* self, MethodInfo const* methodInfo) {
  MirroredNoteController_UpdatePositionAndRotationCubeGeneric(self, methodInfo);

  // Shared generic code can also run for the other specialization.
  static auto* controllerClass = classof(MirroredNoteController_1<IGameNoteMirrorable*>*);
  if (!ChromaController::DoChromaHooks() || !self || !ASSIGNMENT_CHECK(controllerClass, self->klass)) {
    return;
  }

  UpdateMirror(self, reinterpret_cast<NoteControllerBase*>(self->followedNote));
}

void MirroredNoteControllerHook() {
  auto* iNoteGeneric = classof(GlobalNamespace::MirroredNoteController_1<INoteMirrorable*>*);
  auto* iNoteCubeGeneric = classof(GlobalNamespace::MirroredNoteController_1<IGameNoteMirrorable*>*);

  INSTALL_HOOK(ChromaLogger::Logger, MirroredNoteController_UpdatePositionAndRotationGeneric);
  INSTALL_HOOK(ChromaLogger::Logger, MirroredNoteController_UpdatePositionAndRotationCubeGeneric);
}

ChromaInstallHooks(MirroredNoteControllerHook)