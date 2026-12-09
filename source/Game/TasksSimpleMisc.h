#pragma once

#include "Game/Task.h"
#include "Game/TaskTypes.h"
#include <cstdint>

namespace Game
{
    class CPed;
    class CVehicle;
    class CEntity;

    class CTaskSimpleAffectSecondaryBehaviour : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D93174;
    };

    class CTaskSimpleAssessInjuredPed : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00E9EDDC;
    };

    class CTaskSimpleBeHit : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D8ED5C;
    };

    class CTaskSimpleBlendFromNM : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1C6C;
    };

    class CTaskSimpleClearLookAt : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D86A84;
    };

    class CTaskSimpleCower : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D8D1B4;
    };

    class CTaskSimpleDead : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D93724;
    };

    class CTaskSimpleDie : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D935C4;
    };

    class CTaskSimpleDuck : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D931CC;
    };

    class CTaskSimpleDuckToggle : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D865F4;
    };

    class CTaskSimpleHandsUp : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D92C54;
    };

    class CTaskSimpleHitFromBack : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D906FC;
    };

    class CTaskSimpleHitFromFront : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D938DC;
    };

    class CTaskSimpleHitFromLeft : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D934F4;
    };

    class CTaskSimpleHitFromRight : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D9355C;
    };

    class CTaskSimpleHitHead : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D90764;
    };

    class CTaskSimpleHitWall : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D84354;
    };

    class CTaskSimpleInjuredOnGroundTransition : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D93674;
    };

    class CTaskSimpleLeaveGroup : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DAD964;
    };

    class CTaskSimpleLoadAnimPlayAnim : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D8E874;
    };

    class CTaskSimpleNM : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1564;
    };

    class CTaskSimpleNMBalance : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC18AC;
    };

    class CTaskSimpleNMBrace : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1744;
    };

    class CTaskSimpleNMExplosion : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1924;
    };

    class CTaskSimpleNMFallDown : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1BF4;
    };

    class CTaskSimpleNMFlinch : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1B04;
    };

    class CTaskSimpleNMHighFall : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1834;
    };

    class CTaskSimpleNMOnFire : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC199C;
    };

    class CTaskSimpleNMPose : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC16CC;
    };

    class CTaskSimpleNMRelax : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC15DC;
    };

    class CTaskSimpleNMRollUpAndRelax : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1654;
    };

    class CTaskSimpleNMScriptControl : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1A14;
    };

    class CTaskSimpleNMShot : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC17BC;
    };

    class CTaskSimpleNMSit : public CTaskSimpleNM
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DC1B7C;
    };

    class CTaskSimpleNetworkClone : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00E9FA9C;
    };

    class CTaskSimplePickUpObject : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DCB944;
    };

    class CTaskSimplePlaySwatSignalAnim : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D8E81C;
    };

    class CTaskSimplePutDownObject : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DCB9F4;
    };

    class CTaskSimplePutOnHelmet : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D93224;
    };

    class CTaskSimpleRunDictAnim : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D8C7AC;
    };

    class CTaskSimpleRunNamedAnim : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D84F94;
    };

    class CTaskSimpleRunScriptAnim : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D8C6FC;
    };

    class CTaskSimpleSay : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DAD754;
    };

    class CTaskSimpleSayAudio : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D86D54;
    };

    class CTaskSimpleSetCharDecisionMaker : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00DAD8B4;
    };

    class CTaskSimpleShakeFist : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D9311C;
    };

    class CTaskSimpleShovePed : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D86CF4;
    };

    class CTaskSimpleShunt : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D8F984;
    };

    class CTaskSimpleSidewaysDive : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D80824;
    };

    class CTaskSimpleSitDown : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D86704;
    };

    class CTaskSimpleStandUp : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D867BC;
    };

    class CTaskSimpleTakeOffHelmet : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D9327C;
    };

    class CTaskSimpleTired : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D866AC;
    };

    class CTaskSimpleWaitForBus : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D869CC;
    };

    class CTaskSimpleWaitUntilAreaCodesMatch : public CTaskSimple
    {
    public:
        static constexpr uintptr_t VTABLE = 0x00D86BEC;
    };

    void InstallTasksSimpleMiscHooks();
}
