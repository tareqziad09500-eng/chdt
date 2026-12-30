// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <cstdint>

namespace offsets {

namespace Il2Cpp {
    constexpr uint64_t Class_Name          = 0x10;
    constexpr uint64_t Class_Namespace     = 0x18;
    constexpr uint64_t Class_StaticFields  = 0xB8;
    constexpr uint64_t Image_Name          = 0x00;
}

// Static class-pointer slots from the KittyHook dump of 0.7.2 / Steam build
// 27148287 (offset/offsts.cs, klass_global).  Kept only as documentation for
// the runtime resolver, which still finds these by name in the metadata.
namespace TiSlot {
    constexpr uint64_t BattleModel     = 0x8265610;
    constexpr uint64_t CinemachineCore = 0x81F00C8;
}

namespace Object {
    constexpr uint64_t Klass = 0x00;
}

namespace Chain {
    constexpr uint64_t UnityEntry_Game              = 0x28;
    // Game.Game: BuiltInModel 0xD8, GameModel 0xE0, PaymentsProcessor 0xE8
    // (27503816 dump; live get_GameModel @0x8405E0 reads [rcx+0xE0]).
    constexpr uint64_t Game_GameModel               = 0xE0;
    constexpr uint64_t GameModel_BattleModel        = 0x10;
    constexpr uint64_t BattleModel_WorldEntities    = 0x518;
    constexpr uint64_t BattleModel_BattleCamera     = 0x358;
    constexpr uint64_t BattleModel_PlayerRotation   = 0x40;
    constexpr uint64_t BattleModel_BattleInput      = 0x50;
    constexpr uint64_t BattleModel_BattleEntities   = 0x90;
    constexpr uint64_t BattleModel_AimTarget        = 0x198; // AimTargetModel backing field
    constexpr uint64_t BattleEntities_Player        = 0xD0;
    constexpr uint64_t BattleEntities_WorldEntities = 0x60;
    constexpr uint64_t PlayerEntity_ClientModel     = 0x18;
    constexpr uint64_t PlayerEntity_ServerModel     = 0x20;
    constexpr uint64_t PlayerEntity_PublicId        = 0x28;
    constexpr uint64_t WorldEntities_BattleChars    = 0x18;
    constexpr uint64_t WorldEntities_NotSpawned     = 0x10;
    constexpr uint64_t WorldEntities_Containers     = 0x20;
    constexpr uint64_t WorldEntities_Vehicles       = 0x58;
    constexpr uint64_t WorldEntities_Cars           = 0x60;
    constexpr uint64_t WorldEntities_Helicopters    = 0x68;
    constexpr uint64_t WorldEntities_Loots          = 0x38;
    constexpr uint64_t WorldEntities_HideObjects    = 0x1B0;
}

// Dropped loot / bags. TransformModel stores one primitive per axis and the
// float lives at PrimitiveData::Value inside it, same as every other model.
namespace LootModel {
    constexpr uint64_t Id                    = 0x10;
    constexpr uint64_t Transform             = 0x20;
    constexpr uint64_t InteractPositionModel = 0x28;
    constexpr uint64_t BagDescription        = 0x30;
    constexpr uint64_t Role                  = 0x38;
}

namespace TransformModel {
    constexpr uint64_t X = 0x10;
    constexpr uint64_t Y = 0x18;
    constexpr uint64_t Z = 0x20;
}

namespace Dict {
    constexpr uint64_t Entries   = 0x18;
    constexpr uint64_t Count     = 0x20;
    constexpr uint64_t ArrayData = 0x20;
    constexpr uint64_t EntrySize = 0x18;
    constexpr uint64_t EntryKey  = 0x08;
    constexpr uint64_t EntryValue= 0x10;
}

namespace List {
    constexpr uint64_t Items = 0x10;
    constexpr uint64_t Size  = 0x18;
    constexpr uint64_t ArrayData = 0x20;
}

namespace Loot {
    constexpr uint64_t Updater_ScreenContent        = 0x68;
    constexpr uint64_t ScreenContent_RevealViews    = 0x540;
    constexpr uint64_t RevealViews_List             = 0x18;
    constexpr uint64_t List_Items                   = 0x10;
    constexpr uint64_t List_Size                    = 0x18;
    constexpr uint64_t Array_Data                   = 0x20;
    constexpr uint64_t Pair_Stride                  = 0x18;
    constexpr uint64_t Pair_Description             = 0x10;
    constexpr uint64_t Description_TimeToOneCell    = 0x58;
    constexpr uint64_t Description_ShineDuration    = 0x40;
    constexpr uint64_t Description_IconDuration     = 0x68;
}

namespace ViewChain {
    constexpr uint64_t Updater_CharacterViews  = 0x110;
    constexpr uint64_t CharacterView_Animation = 0x28;
    constexpr uint64_t Animation_HeadControl   = 0x28;
    constexpr uint64_t Animation_Sibling       = 0x30;
    constexpr uint64_t HeadControl_Neck        = 0x20;
    constexpr uint64_t HeadControl_Head        = 0x28;
    constexpr uint64_t HeadControl_SpineTop    = 0x30;
}

namespace BattleCharacterConfig {
    constexpr uint64_t MaxHealth      = 0x28;
    constexpr uint64_t CriticalHealth = 0x2C;
}

namespace BattleCharacter {
    constexpr uint64_t PrivateModel          = 0x10;
    constexpr uint64_t Data                  = 0x40;
    constexpr uint64_t Config                = 0x48;
    constexpr uint64_t Transform             = 0x58;
    constexpr uint64_t Id                    = 0x38;
    constexpr uint64_t ReplicatedTransform   = 0x60;
    constexpr uint64_t LookDirection         = 0x70;
    constexpr uint64_t ReplicatedLookDirection = 0x78;
    constexpr uint64_t Input                 = 0x98;
    constexpr uint64_t LastInput             = 0xA0;
    constexpr uint64_t MoveInput             = 0xA8;
    constexpr uint64_t LookDirectionInput    = 0xB0;
    constexpr uint64_t Velocity              = 0xB8;
    constexpr uint64_t IsDead                = 0xF0;
    constexpr uint64_t ShotArgsModel         = 0xF8;
    constexpr uint64_t SkeletonModel         = 0x138;
    constexpr uint64_t Weapon                = 0x150;
    constexpr uint64_t CrouchModel           = 0x160;
    constexpr uint64_t HasArmor              = 0x1B8;
    constexpr uint64_t Nickname              = 0x1C0;
    constexpr uint64_t InVehicleModel        = 0x1D0;
    constexpr uint64_t StateModel            = 0x1E8;
    constexpr uint64_t Role                  = 0x210;
    constexpr uint64_t CustomizationModel    = 0x238;
    constexpr uint64_t PlayerBattleModel     = 0x260;
    constexpr uint64_t KnockoutModel         = 0x2A0;
    constexpr uint64_t CapsuleCollider       = 0x320;
}

namespace BattleCharacterData {
    constexpr uint64_t CommonData  = 0x20;
    constexpr uint64_t PrivateData = 0x28;
    constexpr uint64_t PublicData  = 0x30;
}

namespace CommonData {
    constexpr uint64_t Position        = 0x28;
    constexpr uint64_t IsDead          = 0xE0;
    constexpr uint64_t VehicleEntityId = 0xF0;
    constexpr uint64_t VehicleSeatSlot = 0xF8;
}

namespace BattleCharacterPublicData {
    constexpr uint64_t ShotPosition  = 0x20;
    constexpr uint64_t ShotDirection = 0x28;
    constexpr uint64_t ShotWeapon    = 0x30;
    constexpr uint64_t HasArmor      = 0x38;
    constexpr uint64_t VehicleType   = 0x40;
    constexpr uint64_t Nickname      = 0x48;
}

namespace BattleCharacterStateModel {
    constexpr uint64_t IsDead   = 0x10;
    constexpr uint64_t InVehicle= 0x18;
    constexpr uint64_t Hidden   = 0x20;
    constexpr uint64_t Knockout = 0x30;
}

namespace CharacterHideObjectState {
    constexpr uint64_t IdData = 0x10;
}

namespace InVehicleModel {
    constexpr uint64_t EntityId    = 0x10;
    constexpr uint64_t SeatSlot    = 0x18;
    constexpr uint64_t VehicleType = 0x20;
}

namespace CrouchModel {
    constexpr uint64_t IsCrouching = 0x10;
}

namespace KnockoutModel {
    constexpr uint64_t Phase = 0x18;
}

namespace HideObjectModel {
    constexpr uint64_t EntityId    = 0x10;
    constexpr uint64_t Description = 0x18;
}

namespace HideObjectDescription {
    constexpr uint64_t EntityId       = 0x20;
    constexpr uint64_t Position       = 0x30;
    constexpr uint64_t Orientation    = 0x3C;
    constexpr uint64_t InteractPoint  = 0x4C;
}

namespace ShotArgs {
    constexpr uint64_t Position  = 0x10;
    constexpr uint64_t Direction = 0x18;
    constexpr uint64_t Weapon    = 0x20;
    constexpr uint64_t StartOffset = 0x28;
}

namespace BattleCharacterPrivate {

    // Verified against sdk/IsilDump/.../BattleCharacterPrivateModel.txt:
    // get_Health() = [rcx+0x1B0]. 0x1A8 is QuickSlots, not health.
    constexpr uint64_t Health = 0x1B0;
}

namespace HealthModel {
    constexpr uint64_t HealthData     = 0x10;
    constexpr uint64_t IsDead         = 0x18;
    constexpr uint64_t MaxAmount      = 0x20;
    constexpr uint64_t CriticalHealth = 0x24;
}

namespace BattleCharacterPrivateData {
    constexpr uint64_t Health = 0x38;
}

// Models.Data.Party.BattlePartyMemberData (replicated party snapshot).
namespace PartyMember {
    constexpr uint64_t EntityId = 0x40;
    constexpr uint64_t Health   = 0x50;
    constexpr uint64_t Armor    = 0x58;
}

namespace Car {
    constexpr uint64_t OwnerRole = 0x48;
    constexpr uint64_t Transform = 0xC0;
    constexpr uint64_t Seats     = 0xE0;
}

namespace VehicleModel {
    constexpr uint64_t Transform = 0x28;
}
namespace Helicopter {
    constexpr uint64_t Transform = 0x70;
}

namespace VehicleSeatsModel {
    constexpr uint64_t Data = 0x10;
}

namespace VehicleSeatData {
    constexpr uint64_t Occupied = 0x20;
    constexpr uint64_t EntityId = 0x28;
}

namespace VehicleTransform {
    constexpr uint64_t PositionPrim      = 0x10;
    constexpr uint64_t OrientationPrim   = 0x18;
    constexpr uint64_t CenterOfMass      = 0x38;
    constexpr uint64_t CenterOfMassPivot = 0x54;
}

namespace VehicleVelocity {
    constexpr uint64_t Model   = 0x10;
    constexpr uint64_t Payload = 0x18;
}
namespace CarVelocity {
    constexpr uint64_t Linear  = 0xC8;
    constexpr uint64_t Angular = 0xD0;
}
namespace VehicleVel {
    constexpr uint64_t Linear  = 0x60;
    constexpr uint64_t Angular = 0x68;
}
namespace HelicopterVel {
    constexpr uint64_t Linear  = 0x78;
    constexpr uint64_t Angular = 0x80;
}

namespace ReadOnlyDict {
    constexpr uint64_t Dictionary = 0x10;
}

namespace Skeleton {
    constexpr uint64_t Description      = 0x10;
    constexpr uint64_t BonesData        = 0x18;
    constexpr uint64_t CfgBonesCount    = 0x10;
    constexpr uint64_t CfgBoneDataSize  = 0x14;
    constexpr uint64_t CfgLocalOriOff   = 0x18;
    constexpr uint64_t CfgModelOriOff   = 0x1C;
    constexpr uint64_t CfgLengthOff     = 0x20;
    constexpr uint64_t CfgHierarchy     = 0x28;
    constexpr uint64_t CfgMaxChildren   = 0x30;
    constexpr uint64_t CfgRootIndex     = 0x34;
    constexpr uint64_t CfgLegsIndex     = 0x38;
    constexpr uint64_t CfgSpine2Index   = 0x3C;
    constexpr uint64_t CfgSpine3Index   = 0x40;
    constexpr uint64_t CfgNeckIndex     = 0x44;
    constexpr uint64_t CfgHead1Index    = 0x48;
    constexpr uint64_t CfgHead2Index    = 0x4C;
    constexpr int      MaxBones         = 96;
}

namespace RoleDescription {
    constexpr uint64_t Id      = 0x10;
    constexpr uint64_t Index   = 0x18;
}

// BattleEntitiesModel._characterSlotModel (0x80) -> BattleCharacterSlotsModel.
// <Slots> (0x18) maps entityId -> BattleCharacterSlotModel:
//   _data (0x10) -> BattleCharacterSlotData { EntityId 0x20, PublicId 0x28,
//                                            ClanTag 0x30, EOSProductUserId 0x38 }
//   <Nickname> (0x20) is the nickname property.
namespace CharacterSlots {
    constexpr uint64_t Model         = 0x80;
    constexpr uint64_t SlotByEntity  = 0x18;
    constexpr uint64_t SlotModelData = 0x10;
    constexpr uint64_t SlotEntityId  = 0x20;
    constexpr uint64_t SlotNickname  = 0x20;   // on BattleCharacterSlotModel
    constexpr uint64_t SlotClanTag   = 0x30;   // on BattleCharacterSlotData
}

namespace CharacterTransform {
    constexpr uint64_t X = 0x10, Y = 0x14, Z = 0x18;
    constexpr uint64_t Pitch = 0x1C, Yaw = 0x20, Roll = 0x24;
}

namespace Noclip {
    constexpr uint64_t PrivateCtrl  = 0x2D8;
    constexpr uint64_t CtrlState    = 0x20;
    constexpr uint64_t CtrlConfig   = 0x50;
    constexpr uint64_t CtrlAirY     = 0x8C;
    constexpr uint64_t CtrlAirX     = 0x90;
    constexpr uint64_t CtrlAirZ     = 0x94;
    constexpr uint64_t CtrlImpulse  = 0x98;
    constexpr uint64_t CfgRadiusVs  = 0x14;
    constexpr uint64_t CfgRadius    = 0x18;
    constexpr uint64_t CfgStandLen  = 0x1C;
    constexpr uint64_t CfgCrouchLen = 0x20;
    constexpr uint64_t CfgGravUp    = 0x58;
    constexpr uint64_t CfgGravDown  = 0x5C;
    constexpr uint64_t LastPosition = 0x68;
}

// Entry points of the systems that reconcile a moved character back to the
// server position.  Each value is the managed method start, checked against the
// first 8 bytes before the first byte is replaced with `ret`.
//
// The qwords are the identity check, not the address: `0x4857415541535540` is
// UpdatePhysicsScenePositionSystem.Tick and `0x8D48574156415540` is
// CharacterInsideVehicleUpdateTransformSystem.Tick.  `tools/gen_sig_spec.py`
// re-derives both the RVA and the AOB from the installed build by type+method,
// so a patch shows up as DRIFT instead of a wrong patch target.
namespace AntiTp {
    constexpr uint64_t PhysScenePos = 0x4371DA0;   // UpdatePhysicsScenePositionSystem.Tick
    constexpr uint64_t StuckFalling = 0x40FB090;   // CharacterControllerStuckInFallingSystem.Tick
    constexpr uint64_t InVehicleXf  = 0x40FC870;   // CharacterInsideVehicleUpdateTransformSystem.Tick
    constexpr uint64_t PhysPredict  = 0x9513D0;    // PhysicsPredictionEntitiesUpdater.Update

    constexpr uint64_t PhysScenePosSig = 0x4857415541535540ULL;
    constexpr uint64_t StuckFallingSig = 0x68EC834855415540ULL;
    constexpr uint64_t InVehicleXfSig  = 0x8D48574156415540ULL;
    constexpr uint64_t PhysPredictSig  = 0x38418B4828EC8348ULL;
}

// Entry RVAs of the managed field getters, resolved from the installed build's
// metadata by tools/il2cpp_methods.py and pinned by tools/signatures_spec.json.
// These live in the `il2cpp` section (~100 MB).  Scanning that section through
// the 4 KB shared-memory channel is far too slow, so the RVA is embedded and
// the first 8 bytes are checked as an opcode guard before the displacement is
// read.  If the guard fails the cheat falls back to the field offsets below,
// which come from the same dump.  Regenerate after a game patch with
// `python tools/gen_sig_spec.py && python tools/signature_dump.py --spec
// tools/signatures_spec.json --emit-cpp` (drift must be 0).
namespace Getter {
    // GameAssembly GA-6B1BFD8F-8587b1e5 (Unity 6000.3.29f1, build 27503816,
    // 18 Dec 2026).  Every RVA is checked live against the installed
    // GameAssembly.dll: the bytes decode to the expected `mov rax,[rcx+disp];
    // ret` getter.  Linker ICF merges getters that load the same displacement,
    // so several managed names share one RVA; the displacement is what matters.
    // Game.Battle.BattleModel.get_WorldEntitiesModel -> [rcx+0x518]
    constexpr uint64_t WorldEntitiesModel = 0x866CE0;
    // Game.Battle.BattleModel.get_BattleCameraModel -> [rcx+0x358]
    constexpr uint64_t BattleCameraModel = 0x866550;
    // WorldEntitiesModel.get_BattleCharacters in this build returns the
    // ReadOnly.Dictionary wrapper at +0x498; the raw populated dictionary is
    // still _battleCharacters at +0x18.  0x745A60 is an ICF-folded getter
    // (`mov rax,[rcx+0x18]; ret`) so c_chars() resolves +0x18 directly.
    constexpr uint64_t BattleCharacters = 0x745A60;
    // Game.Battle.BattleModel.get_BattleEntitiesModel -> [rcx+0x90]
    constexpr uint64_t BattleEntitiesModel = 0x708F90;
    // Game.Battle.BattleEntitiesModel.get_Player -> [rcx+0xD0]
    constexpr uint64_t BattleEntitiesPlayer = 0x840650;
    // BattleCharacterPrivateModel.get_Health -> [rcx+0x1B0]
    constexpr uint64_t BattleCharacterHealth = 0x851D60;
    // BattleCharacterModel.get_Transform -> [rcx+0x58]
    constexpr uint64_t BattleCharacterTransform = 0x808850;
}

namespace ManagedString {
    constexpr uint64_t Length = 0x10;
    constexpr uint64_t Chars  = 0x14;
}

namespace Capsule {
    constexpr uint64_t Radius           = 0x10;
    constexpr uint64_t Length           = 0x14;
    constexpr uint64_t DistanceToGround = 0x18;
}

namespace ReplicatedTransform {
    constexpr uint64_t PositionData = 0x10;
}

namespace PrimitiveData {
    constexpr uint64_t Value = 0x18;
}

namespace Camera {
    constexpr uint64_t Position                  = 0x10;
    constexpr uint64_t Orientation               = 0x1C;
    constexpr uint64_t LookAtCameraOrientation   = 0x2C;
    constexpr uint64_t Forward                   = 0x3C;
    constexpr uint64_t Right                     = 0x48;
    constexpr uint64_t Up                        = 0x54;
    constexpr uint64_t DistanceToFollowTarget    = 0x60;
    constexpr uint64_t FloatsFromBase            = 0x10;
}

namespace Cinemachine {
    // Cinemachine 3.x (com.unity.cinemachine 3.1) layout from the 27503816 dump.
    // CinemachineBrain static fields: private static readonly
    // List<CinemachineBrain> s_ActiveBrains at +0x0.
    constexpr uint64_t Brain_ActiveBrains = 0x00;
    constexpr uint64_t List_Items          = 0x10;
    constexpr uint64_t List_Size           = 0x18;
    constexpr uint64_t Array_Data          = 0x20;
    // CinemachineBrain: m_OutputCamera 0x60, m_BlendManager 0x88,
    // m_CameraState 0x90 (CameraState.Lens.FieldOfView is +0).
    constexpr uint64_t Brain_OutputCam     = 0x60;
    constexpr uint64_t Brain_BlendManager  = 0x88;
    constexpr uint64_t Brain_StateLensFov  = 0x90;
    // BlendManager : CameraBlendStack: m_CurrentLiveCameras (CinemachineBlend) 0x28.
    constexpr uint64_t BlendMgr_LiveBlend  = 0x28;
    // CinemachineBlend: CamA 0x10, CamB 0x18, Duration 0x38.
    constexpr uint64_t Blend_CamA          = 0x10;
    constexpr uint64_t Blend_CamB          = 0x18;
    // CinemachineCamera (the 3.x camera): Lens (LensSettings) at 0xB8.
    constexpr uint64_t NewCam_LensFov      = 0xB8;
    // Legacy CinemachineVirtualCamera.m_Lens (LegacyLensSettings) at 0xB0.
    constexpr uint64_t Vcam_LensFov        = 0xB0;
    // Legacy CinemachineFreeLook.m_Lens (LegacyLensSettings) at 0xB4.
    constexpr uint64_t Freelook_LensFov    = 0xB4;
    // CinemachineMixingCamera (CinemachineCameraManagerBase): children list
    // 0xD8, inline Weight0..7 0x208..0x224, m_CameraState 0x228.
    constexpr uint64_t Mix_Children        = 0xD8;
    constexpr uint64_t Mix_Weight0         = 0x208;
    // HVR CinemachineTPSO.MixingCamera / ZoomCamera helper: _cameras list
    // 0xA0, _weights list 0xA8, _state 0xB8.
    constexpr uint64_t Tpso_Cameras        = 0xA0;
    constexpr uint64_t Tpso_Weights        = 0xA8;
}

// BattleAimTargetUpdater (Game.Battle.Entities.Player.Updaters):
//   _aimTargetModel 0x28, _battleEntitiesModel 0x30, _cinemachineBrain 0x48.
// The supplied FOV guide resolves the brain through this updater (aim+0x48).
namespace AimUpdater {
    constexpr uint64_t AimTargetModel      = 0x28;
    constexpr uint64_t BattleEntitiesModel = 0x30;
    constexpr uint64_t CinemachineBrain    = 0x48;
}

namespace UnityCamera {
    constexpr uint64_t CachedPtr            = 0x10;
    constexpr uint64_t WorldToCameraMatrix  = 0x70;
}

namespace Silent {
    constexpr uint64_t BattleInput        = 0x50;
    constexpr uint64_t InputLook          = 0x18;
    constexpr uint64_t InputTargetAiming  = 0x30;
    constexpr uint64_t InputLookChanged   = 0x32;
    constexpr uint64_t InputShotLook      = 0x38;
    constexpr uint64_t BattleShotAuto     = 0x1F8;
    constexpr uint64_t BattleShotSingle   = 0x200;
    constexpr uint64_t ShotIntentionModel = 0x1F0;
    constexpr uint64_t ShotIntentionIsSet = 0x10;
    constexpr uint64_t ShotParamsIsSet    = 0x10;
    constexpr uint64_t ShotParamsLook     = 0x20;
    constexpr uint64_t ShotArgsLook       = 0x18;
    constexpr uint64_t ShotArgsPosition   = 0x10;

    constexpr uint64_t ShotArgsSetPosCall = 0x48EA7CE;
    constexpr uint64_t ShotArgsSetDirCall = 0x48EA7E5;

    constexpr uint64_t LookSkip           = 0xA95BE6;
    constexpr uint64_t ShotStoreManual    = 0xA95D4D;
    constexpr uint64_t ShotStoreAuto      = 0xA87017;
    constexpr uint64_t ShotCurXYManual    = 0xA95D10;
    constexpr uint64_t ShotCurZManual     = 0xA95D19;
    constexpr uint64_t ShotPrevXYManual   = 0xA95D22;
    constexpr uint64_t ShotPrevZManual    = 0xA95D2B;
    constexpr uint64_t ShotCurXYAuto      = 0xA86FD1;
    constexpr uint64_t ShotCurZAuto       = 0xA86FDA;
    constexpr uint64_t ShotPrevXYAuto     = 0xA86FE3;
    constexpr uint64_t ShotPrevZAuto      = 0xA86FEC;
}

namespace BattleCharacterModel {
    constexpr uint64_t LookDirection       = 0x70;
    constexpr uint64_t LastLookDirection   = 0x88;
    constexpr uint64_t LookDirectionInput  = 0xB0;
    constexpr uint64_t ShotInterpolation   = 0x108;
}

namespace LookDirectionModel {
    constexpr uint64_t Value   = 0x10;
    constexpr uint64_t Yaw     = 0x1C;
    constexpr uint64_t Pitch   = 0x20;
}

// Per-frame look delta the character reads its rotation from: X/Y are in the
// same arbitrary units the game's own mouse path produces, Contains marks the
// pair as fresh. Writing it is functionally identical to moving the mouse,
// except it never touches the desktop cursor and no input filter can drop it.
namespace LookDirectionInputModel {
    constexpr uint64_t X        = 0x10;
    constexpr uint64_t Y        = 0x14;
    constexpr uint64_t Contains = 0x18;
}

// The live camera/character rotation the whole view hangs off. Yaw/Pitch are
// absolute, and every input updater nudges them by a delta per tick, so writing
// an absolute value here is the game's own "the player looked this way" state.
namespace PlayerRotationInputModel {
    constexpr uint64_t Yaw      = 0x10;
    constexpr uint64_t Pitch    = 0x14;
    constexpr uint64_t Roll     = 0x18;
    constexpr uint64_t Rotation = 0x1C;
    constexpr uint64_t Look     = 0x2C;
}

namespace LastLookDirectionModel {
    constexpr uint64_t Yaw        = 0x10;
    constexpr uint64_t Pitch      = 0x14;
    constexpr uint64_t Direction  = 0x18;
}

namespace ShotInterpolationModel {
    constexpr uint64_t LookDirection = 0x1C;
}

namespace ItemHands {
    constexpr uint64_t InHands = 0x170;
    constexpr uint64_t Wrap    = 0x10;
    constexpr uint64_t Data    = 0x10;
    constexpr uint64_t Value   = 0x18;
    constexpr uint64_t Ident   = 0x10;
}

namespace Vis {
    constexpr float CharacterHeight = 1.55f;
    constexpr float CharacterRadius = 0.40f;
    constexpr float MinHeight       = 0.5f;
    constexpr float MaxHeight       = 3.0f;

    constexpr float SeatHeight      = 0.62f;
    constexpr float SeatDrop        = 0.55f;
    constexpr float SeatedHeight    = 1.05f;
    constexpr float SeatedRadius    = 0.32f;

    constexpr float MaxJump         = 40.0f;
    constexpr int   JumpVotes       = 12;
}

}
