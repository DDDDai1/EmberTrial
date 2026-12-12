#pragma once

#include "NativeGameplayTags.h"

// 原生Tag名字属于稳定契约；能力 / Life持有状态，消费者不临时拼字符串。
namespace ETGameplayTags
{
    // ---- 攻击能力与状态 ----
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack_Light);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack_Ranged);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_RangedShot);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_RangedShot_AfterRetreat);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_RangedShot);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Attacking);
    // ---- 有符号属性增量；Instant GE的SetByCaller通道 ----
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_HealthDelta);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_StaminaDelta);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_PoiseDelta);
    // ---- Infinite装备GE聚合幅度，不是Instant资源增量 ----
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_EquipmentMaxHealth);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_EquipmentLightAttackBonus);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_EquipmentHealingBonus);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_EquipmentStaminaRecoveryBonus);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_EquipmentBreakPulsePoiseBonus);
    // ---- 受击与死亡状态 ----
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_HitReact);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_HitReact);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
    // ---- 闪避与短无敌 ----
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Dodge);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dodging);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Invulnerable);
    // ---- 破势反应 ----
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Stagger);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Stunned);
    // ---- 破势施放与独立冷却 ----
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_BreakPulse);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_CastingBreakPulse);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_BreakPulse);
    // ---- 治疗动作 ----
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Heal);
    EMBERTRIAL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Healing);
} // namespace ETGameplayTags
