// Uncharted 3 1.02: the player's place for the Discord card (runtime_discord.h), read from the same game state the
// multiplayer helper publishes to friends (u3mp/helper-source/spec: G18 3.7 and its data table, G39, G20). Only reads:
// the presence thread asks every few seconds.
//
// Multiplayer is active from the helper's NetInit to its NetShutdown (a flag of the net state); outside it the
// player is in the campaign. In multiplayer: a match exists (the net game manager's match state), a matchmaking
// search runs (the net state), or the net menu mode says which multiplayer menu the player is in (1 Find Game,
// that is matchmaking; 2 Custom Game). Installed only when match_settings_netgame.cpp found its bytes, which places
// the game's data where these offsets are.
#include "u3fix_hook.h"

#include "../runtime_discord.h"

#include <cstring>

namespace u3fix {

namespace {

const unsigned char *g_image = nullptr;

// game data (image offsets)
constexpr uint64_t kMultiplayer = 0x17d5c61;   // u8 non-zero: multiplayer is active
constexpr uint64_t kSearch = 0x17d5c98;        // s32 non-zero: a matchmaking search runs
constexpr uint64_t kMenuMode = 0x17d603c;      // u32: the net menu mode (1 Find Game, 2 Custom Game)
constexpr uint64_t kMatch = 0x17d1868;         // s32 non-zero: a match exists

template <typename T> T at(uint64_t o) {
    T v;
    std::memcpy(&v, g_image + o, sizeof v);
    return v;
}

discord_presence::Place place() {
    using P = discord_presence::Place;
    if (!at<uint8_t>(kMultiplayer)) return P::Campaign;
    const uint32_t mode = at<uint32_t>(kMenuMode);
    if (at<int32_t>(kMatch)) return mode == 2 ? P::CustomMatch : P::MatchmakingMatch;
    if (at<int32_t>(kSearch) || mode == 1) return P::Matchmaking;
    return mode == 2 ? P::Custom : P::Lobby;
}

}  // namespace

void install_discord_place(const unsigned char *image) {
    g_image = image;
    discord_presence::set_sampler(place);
}

}  // namespace u3fix
