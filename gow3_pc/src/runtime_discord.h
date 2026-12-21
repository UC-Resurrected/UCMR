/* Discord "Playing" card for the game being played (runtime_discord.cpp): the game's own title (one Discord
 * application per game), whether the player is in the campaign or in multiplayer, and in multiplayer whether they are
 * in the lobby, matchmaking or a custom game, with the launcher's logo and two buttons (the UCMR Discord server and the
 * download page). It talks to the Discord app on this computer over its local socket; without Discord nothing happens. */
#pragma once

namespace discord_presence {

// Where the player is. The campaign is the default: Uncharted: Drake's Fortune and a game without multiplayer never
// report anything else.
enum class Place { Campaign, Lobby, Matchmaking, Custom, MatchmakingMatch, CustomMatch };

// Once, before the game runs: picks the game's Discord application from UNCHARTED_GAME (u1, u2, u3) and starts the
// thread that keeps the card up to date. Does nothing when started a second time.
void start();
// The player's place now (any thread; cheap, only a change is sent).
void set(Place place);
// A function the presence thread asks every few seconds for the place (Uncharted 3: read from the game's own state).
// It must only read memory. nullptr: none (set() alone).
void set_sampler(Place (*sampler)());

}  // namespace discord_presence
