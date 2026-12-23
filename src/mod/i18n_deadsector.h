#pragma once
#include <cstring>

// Trilingual (Simplified Chinese / Traditional Chinese / English) dictionaries
// for DEAD SECTOR Demo (MOTH_ZOMBIES): 40 Field Upgrades (CL-18352), 9 Weapon Families, Props & Enemies.
namespace ds_i18n {

constexpr int kFieldUpgradeCount = 40;
constexpr int kMaxUpgradeId      = 46; // IDs 0..32 + 39..45 (sparse)

struct UpgradeLoc {
    uint8_t id;
    uint8_t cat; // 0=Weapon, 1=Survival, 2=Explosives, 3=Elemental, 4=Utility
    uint8_t rar; // 0=Common, 1=Rare, 2=Epic
    const wchar_t* scName;
    const wchar_t* tcName;
    const wchar_t* enName;
    const wchar_t* scDesc;
    const wchar_t* tcDesc;
    const wchar_t* enDesc;
};

static const UpgradeLoc kFieldUpgrades[kFieldUpgradeCount] = {
    {  0, 0, 0, L"空尖弹",     L"空尖彈",     L"HOLLOW POINT",      L"武器伤害 +22%，撕裂尸潮。",                       L"武器傷害 +22%，撕裂屍潮。",                       L"+22% weapon damage. Cut through the horde." },
    {  1, 1, 0, L"疾步如飞",   L"疾步如飛",   L"FLEET FOOT",        L"移动速度 +12%，甩开尸群追击。",                   L"移動速度 +12%，甩開屍群追擊。",                   L"+12% movement speed. Stay ahead of the swarm." },
    {  2, 0, 0, L"快手换弹",   L"快手換彈",   L"SLEIGHT OF HAND",   L"基础换弹时间缩短 18%。",                          L"基礎換彈時間縮短 18%。",                          L"Reload time reduced by 18% of the base time." },
    {  3, 1, 0, L"铁肺",       L"鐵肺",       L"IRON LUNG",         L"最大生命值 +35，承受更多攻击。",                  L"最大生命值 +35，承受更多攻擊。",                  L"+35 maximum health. Take another hit." },
    {  4, 4, 0, L"血腥赏金",   L"血腥賞金",   L"BLOOD MONEY",       L"造成伤害与击杀获得的点数 +25%。",                 L"造成傷害與擊殺獲得的點數 +25%。",                 L"+25% points from damage and eliminations." },
    {  5, 0, 0, L"深邃弹匣",   L"深邃彈匣",   L"DEEP POCKETS",      L"所有武器弹匣容量 +25%。",                         L"所有武器彈匣容量 +25%。",                         L"+25% magazine capacity on every weapon." },
    {  6, 1, 0, L"绝地复苏",   L"絕地復甦",   L"SECOND WIND",       L"脱离受击后的生命恢复速度 +30%。",                 L"脫離受擊後的生命恢復速度 +30%。",                 L"+30% health recovery rate after avoiding damage." },
    {  7, 0, 1, L"超压穿甲",   L"超壓穿甲",   L"OVERPRESSURE",      L"子弹额外穿透 1 名活体目标。",                     L"子彈額外穿透 1 名活體目標。",                     L"Bullets penetrate one additional living target." },
    {  8, 0, 1, L"致命神眼",   L"致命神眼",   L"DEAD EYE",          L"爆头伤害 +40%，枪枪致命。",                       L"爆頭傷害 +40%，槍槍致命。",                       L"+40% headshot damage. Make it count." },
    {  9, 1, 1, L"防弹内衬",   L"防彈內襯",   L"FLAK LINING",       L"额外减免 8% 所受伤害（上限 40%）。",              L"額外減免 8% 所受傷害（上限 40%）。",              L"Absorb 8% more incoming damage. Maximum 40%." },
    { 10, 0, 0, L"战壕搏斗",   L"戰壕搏鬥",   L"TRENCH FIGHTER",    L"近战伤害 +35%，弹尽时杀出血路。",                 L"近戰傷害 +35%，彈盡時殺出血路。",                 L"+35% melee damage. Make room when ammo runs dry." },
    { 11, 3, 1, L"高能装药",   L"高能裝藥",   L"HOT LOADS",         L"火焰、冰霜与电击效果威力 +30%。",                 L"火焰、冰霜與電擊效果威力 +30%。",                 L"+30% fire, frost and shock potency." },
    { 12, 2, 0, L"爆破专家",   L"爆破專家",   L"DEMOLITIONS",       L"爆炸物与手雷爆炸半径 +18%。",                     L"爆炸物與手雷爆炸半徑 +18%。",                     L"+18% explosive and grenade blast radius." },
    { 13, 0, 0, L"稳固瞄具",   L"穩固瞄具",   L"STEADY SIGHTS",     L"弹着点密集度 +20%，提升霰弹与远射命中。",         L"彈著點密集度 +20%，提升霰彈與遠射命中。",         L"+20% shot grouping. Land more pellets and longer shots." },
    { 14, 0, 0, L"加固枪托",   L"加固槍托",   L"BRACED STOCK",      L"后坐力控制 +20%，稳压枪口。",                     L"後座力控制 +20%，穩壓槍口。",                     L"+20% recoil control. Keep the muzzle on target." },
    { 15, 2, 1, L"重装炸药",   L"重裝炸藥",   L"HEAVY CHARGE",      L"手雷伤害 +30%，击溃密集敌群。",                   L"手雷傷害 +30%，擊潰密集敵群。",                   L"+30% grenade damage. Break clustered infantry." },
    { 16, 2, 0, L"手雷弹带",   L"手雷彈帶",   L"BANDOLIER",         L"手雷携带上限 +1，每波补给恢复 1 颗。",            L"手雷攜帶上限 +1，每波補給恢復 1 顆。",            L"+1 grenade capacity. Wave resupply restores one." },
    { 17, 4, 0, L"长臂拾取",   L"長臂拾取",   L"LONG REACH",        L"战场补给拾取半径 +35%。",                         L"戰場補給拾取半徑 +35%。",                         L"+35% supply collection radius." },
    { 18, 4, 1, L"军需官",     L"軍需官",     L"QUARTERMASTER",     L"战场补给的效果强度与持续时间 +25%。",             L"戰場補給的效果強度與持續時間 +25%。",             L"+25% strength and duration of battlefield supplies." },
    { 19, 4, 0, L"战地医疗兵", L"戰地醫療兵", L"BATTLEFIELD MEDIC", L"救援倒地队友速度 +35%。",                         L"救援倒地隊友速度 +35%。",                         L"+35% teammate revival speed." },
    { 20, 1, 0, L"马拉松",     L"馬拉松",     L"MARATHON",          L"冲刺耐力上限与耐力恢复速度 +25%。",               L"衝刺耐力上限與耐力恢復速度 +25%。",               L"+25% sprint endurance and stamina recovery." },
    { 21, 0, 1, L"强力制止",   L"強力制止",   L"STOPPING POWER",    L"非致命命中的硬直与击退效果 +30%。",               L"非致命命中的硬直與擊退效果 +30%。",               L"+30% nonlethal hit stagger and shove." },
    { 22, 1, 2, L"嗜血输血",   L"嗜血輸血",   L"BLOOD TRANSFUSION", L"对活体感染者造成伤害的 1.5% 转为治疗（上限 8%）。",L"對活體感染者造成傷害的 1.5% 轉為治療（上限 8%）。",L"Heal for 1.5% of damage dealt to living infected (max 8%)." },
    { 23, 1, 1, L"肾上腺素",   L"腎上腺素",   L"ADRENALINE",        L"击杀获得 0.8 秒移速加成，叠层延长持续时间。",      L"擊殺獲得 0.8 秒移速加成，疊層延長持續時間。",      L"Kills grant 0.8s movement speed; stacks extend duration." },
    { 24, 3, 2, L"不稳定底火", L"不穩定底火", L"VOLATILE PRIMERS",  L"普通弹药有 12% 概率附加火焰、冰霜或电击。",        L"普通彈藥有 12% 機率附加火焰、冰霜或電擊。",        L"12% chance for ordinary rounds to apply fire, frost or shock." },
    { 25, 3, 1, L"白磷弹药",   L"白磷彈藥",   L"WHITE PHOSPHORUS",  L"火焰威力与燃烧伤害 +35%。",                       L"火焰威力與燃燒傷害 +35%。",                       L"+35% fire potency and burn damage." },
    { 26, 3, 1, L"深度冻结",   L"深度凍結",   L"DEEP FREEZE",       L"冰霜累积效率 +35%，更快冻结敌人。",               L"冰霜累積效率 +35%，更快凍結敵人。",               L"+35% frost buildup. Freeze with fewer hits." },
    { 27, 3, 1, L"高压电线",   L"高壓電線",   L"LIVE WIRE",         L"电击威力与麻痹时间 +35%。",                       L"電擊威力與麻痺時間 +35%。",                       L"+35% shock potency and stun duration." },
    { 28, 3, 2, L"闭合电路",   L"閉合電路",   L"CLOSED CIRCUIT",    L"电弧额外跳跃至 1 名附近敌人。",                   L"電弧額外跳躍至 1 名附近敵人。",                   L"Shock arcs to one additional nearby target." },
    { 29, 3, 1, L"导体扩展",   L"導體擴展",   L"CONDUCTOR",         L"电弧传导范围 +30%（混凝土仍可阻挡）。",           L"電弧傳導範圍 +30%（混凝土仍可阻擋）。",           L"+30% shock arc range. Concrete still blocks it." },
    { 30, 2, 1, L"排爆服",     L"排爆服",     L"BOMB SUIT",         L"自身爆炸伤害降低 15%（上限 60%）。",              L"自身爆炸傷害降低 15%（上限 60%）。",              L"Reduce self-inflicted blast damage by 15% (max 60%)." },
    { 31, 4, 2, L"弹壳拾荒者", L"彈殼拾荒者", L"BRASS SCROUNGER",   L"击杀掉落战场补给的概率 +6%。",                    L"擊殺掉落戰場補給的機率 +6%。",                    L"+6% chance for a kill to drop a battlefield supply." },
    { 32, 1, 1, L"背水一战",   L"背水一戰",   L"LAST STAND",        L"生命低于 35% 时武器伤害 +15%。",                  L"生命低於 35% 時武器傷害 +15%。",                  L"+15% weapon damage while below 35% health." },
    { 39, 0, 0, L"跳弹",       L"跳彈",       L"RICOCHET",          L"命中子弹可弹射至附近额外 1 名僵尸，每次弹射伤害略减。", L"命中子彈可彈射至附近額外 1 名殭屍，每次彈射傷害略減。", L"Hits skip on to one more nearby zombie. Each skip lands softer." },
    { 40, 0, 0, L"撕裂伤口",   L"撕裂傷口",   L"OPEN WOUNDS",       L"命中造成流血伤口，叠层快、消退快。",              L"命中造成流血傷口，疊層快、消退快。",              L"Hits open wounds that bleed. Builds fast, fades fast." },
    { 41, 3, 0, L"腐蚀弹药",   L"腐蝕彈藥",   L"CORROSIVE ROUNDS",  L"命中残留强酸持续腐蚀，叠层慢但持久。",            L"命中殘留強酸持續腐蝕，疊層慢但持久。",            L"Hits leave acid that keeps eating. Builds slowly, lasts." },
    { 42, 3, 0, L"冻伤",       L"凍傷",       L"FROSTBITE",         L"命中叠加霜冻减速僵尸并造成冰蚀伤害。",            L"命中疊加霜凍減速殭屍並造成冰蝕傷害。",            L"Hits stack frost that slows zombies and bites." },
    { 43, 2, 1, L"高爆弹",     L"高爆彈",     L"HIGH EXPLOSIVE",    L"命中时有 +8% 概率触发爆炸。",                     L"命中時有 +8% 機率觸發爆炸。",                     L"+8% chance a hit explodes." },
    { 44, 4, 0, L"弹药带",     L"彈藥帶",     L"AMMO BELT",         L"所有武器备弹容量 +50%。",                         L"所有武器備彈容量 +50%。",                         L"+50% reserve ammo on every weapon." },
    { 45, 0, 1, L"幸运一击",   L"幸運一擊",   L"LUCKY STRIKE",      L"任意命中 +10% 概率造成双倍伤害。",                L"任意命中 +10% 機率造成雙倍傷害。",                L"+10% chance any hit deals double damage." }
};

enum WeaponFamIdx : int {
    WF_PISTOL  = 0,
    WF_SMG     = 1,
    WF_RIFLE   = 2,
    WF_SHOTGUN = 3,
    WF_SNIPER  = 4,
    WF_LMG     = 5,
    WF_SPECIAL = 6,
    WF_MELEE   = 7,
    WF_THROWN  = 8,
    WF_COUNT   = 9
};

struct FamLoc {
    const char* key;
    const wchar_t* sc;
    const wchar_t* tc;
    const wchar_t* en;
};

static const FamLoc kWeaponFamilies[WF_COUNT] = {
    { "Pistol",  L"手枪",   L"手槍",   L"Pistol"  },
    { "Smg",     L"冲锋枪", L"衝鋒槍", L"SMG"     },
    { "Rifle",   L"步枪",   L"步槍",   L"Rifle"   },
    { "Shotgun", L"霰弹枪", L"霰彈槍", L"Shotgun" },
    { "Sniper",  L"狙击枪", L"狙擊槍", L"Sniper"  },
    { "Lmg",     L"轻机枪", L"輕機槍", L"LMG"     },
    { "Special", L"特殊",   L"特殊",   L"Special" },
    { "Melee",   L"近战",   L"近戰",   L"Melee"   },
    { "Thrown",  L"投掷物", L"投擲物", L"Thrown"  }
};

inline int FamilyToIndex(const char* fam) {
    if (!fam || !fam[0]) return WF_SPECIAL;
    for (int i = 0; i < WF_COUNT; ++i) {
        if (_stricmp(fam, kWeaponFamilies[i].key) == 0) return i;
    }
    return WF_SPECIAL;
}

inline const wchar_t* FamilyLabel(int idx, int lang) {
    if (idx < 0 || idx >= WF_COUNT) idx = WF_SPECIAL;
    return lang == 0 ? kWeaponFamilies[idx].sc : (lang == 1 ? kWeaponFamilies[idx].tc : kWeaponFamilies[idx].en);
}

} // namespace ds_i18n
