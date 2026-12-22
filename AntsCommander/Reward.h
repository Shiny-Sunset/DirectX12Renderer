#pragma once
#include <array>
#include <random>

struct AllyTuning;
struct SummonerTuning;
struct PlayerTuning;
class  AllyPool;
class Summoner;

constexpr int RewardCategoryCount = 4;

// 報酬が書き換えてよいものを、まとめて渡す
// ★ Application& を渡さない。報酬からゲームの何でも触れると、どこが変わるか追えなくなる
struct RewardContext
{
    AllyTuning& ally;
    SummonerTuning& summon;
    PlayerTuning& player;
    AllyPool& allies;     // SetActiveLimit のため
    Summoner& summoner;
};

namespace Reward
{
    size_t Count();          // ★ 表の大きさ。文字集めと抽選の両方で要る
    // 表の中身は Reward.cpp にある。外からは添字で引く
    const wchar_t* Name(size_t index);
    const wchar_t* Detail(size_t index);
    void Apply(size_t index, const RewardContext& ctx);

    // ★ カテゴリごとに 1 つずつ引く。戻り値は kRewards の添字
    //   乱数は Application が持つ（シードを撒く場所を 1 か所にするため）
    std::array<size_t, RewardCategoryCount> DrawOffer(std::mt19937& rng);
}