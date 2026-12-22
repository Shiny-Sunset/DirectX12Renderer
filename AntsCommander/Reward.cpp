#include "Reward.h"
#include "Ally.h"
#include "AllyPool.h"
#include "Player.h"
#include "Summoner.h"
#include <iterator>

namespace
{
    enum class Category { Count, Quality, Self, Stock };

    struct Entry
    {
        const wchar_t* name;
        const wchar_t* detail;
        Category       category;
        void (*apply)(const RewardContext&);
    };

    constexpr Entry kRewards[] = {
        // -- 数（どれだけ送れるか）--
        { L"増援",   L"同時出撃数 +2",     Category::Count,
            [](const RewardContext& c) { c.allies.SetActiveLimit(c.allies.ActiveLimit() + 2); } },
        { L"早撃ち", L"召喚の間隔 -15%",   Category::Count,
            [](const RewardContext& c) { c.summon.cooldown *= 0.85f; } },
        { L"遠投",   L"召喚できる距離 +1.5", Category::Count,
            [](const RewardContext& c) { c.summon.maxRange += 1.5f; } },

        // -- 質（1 体がどれだけ働くか）--
        { L"頑丈",   L"味方の体力 +1",     Category::Quality,
            [](const RewardContext& c) { c.ally.maxHp += 1; } },
        { L"俊足",   L"味方の速さ +0.5",   Category::Quality,
            [](const RewardContext& c) { c.ally.moveSpeed += 0.5f; } },
        { L"鋭い牙", L"味方の攻撃間隔 +15%",   Category::Quality,
            [](const RewardContext& c) { c.ally.attackInterval *= 0.85f; } },
        { L"嗅覚",   L"味方の索敵範囲 +1.0",   Category::Quality,
            [](const RewardContext& c) { c.ally.detectRange += 1.0f; c.ally.leashRange += 1.5f; } },

        // -- 自分（プレイヤー）--
        { L"体力",   L"自分の体力 +1",     Category::Self,
            [](const RewardContext& c) { c.player.maxHp += 1; } },
        { L"逃げ足", L"自分の速さ +0.5",   Category::Self,
            [](const RewardContext& c) { c.player.walkSpeed += 0.5f; } },
        { L"手際",   L"自分の攻撃間隔 -20%",   Category::Self,
            [](const RewardContext& c) { c.player.attackCooldown *= 0.8f; } },

        { L"増員", L"アリの在庫 +6", Category::Stock,
            [](const RewardContext& c) { c.summoner.AddStock(6); } },
    };

    constexpr size_t CountOf(Category c)
    {
        size_t n = 0;
        for (const auto& e : kRewards) if (e.category == c) ++n;
        return n;
    }

    static_assert(CountOf(Category::Count) > 0, "数のカテゴリに報酬が無い");
    static_assert(CountOf(Category::Quality) > 0, "質のカテゴリに報酬が無い");
    static_assert(CountOf(Category::Self) > 0, "自分のカテゴリに報酬が無い");
    static_assert(CountOf(static_cast<Category>(RewardCategoryCount - 1)) > 0,
        "RewardCategoryCount と Category が食い違っている");
}

size_t Reward::Count() { return std::size(kRewards); }

const wchar_t* Reward::Name(size_t index)
{
    return kRewards[index].name;
}

const wchar_t* Reward::Detail(size_t index)
{
    return kRewards[index].detail;
}

void Reward::Apply(size_t index, const RewardContext& ctx)
{
    kRewards[index].apply(ctx);
}

std::array<size_t, RewardCategoryCount> Reward::DrawOffer(std::mt19937& rng)
{
    std::array<size_t, RewardCategoryCount> offer{};

    for (int cat = 0; cat < RewardCategoryCount; ++cat)
    {
        const Category target = static_cast<Category>(cat);

        // ① そのカテゴリの候補を集める
        // ★ 表と同じ大きさの固定長配列。候補がいくつでも必ず収まるので、
        //   std::vector のような確保が要らない（抽選はステージ遷移で 2 回しか走らない）
        size_t candidates[std::size(kRewards)];
        size_t n = 0;
        for (size_t i = 0; i < std::size(kRewards); ++i)
            if (kRewards[i].category == target) candidates[n++] = i;

        // ② 1 つ引く
        // ★★ uniform_int_distribution の範囲は「閉区間」[a, b]。
        //   他のほとんどの C++ の範囲と違って b を含むので、(0, n) と書くと表の外を指す
        std::uniform_int_distribution<size_t> pick(0, n - 1);
        offer[cat] = candidates[pick(rng)];
    }

    return offer;
}