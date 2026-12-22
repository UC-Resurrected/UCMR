/* U3 LAN profile restoration: native IME provider, private persistence and
 * the existing type-0xcf frontend list. No network/session success is faked.
 */
#include <stdint.h>
#include <stddef.h>
extern "C" {   /* every name keeps its C spelling: the generated block, the builder and BearSSL call them by name */
#define MAGIC 0x504c3355u
#define VERSION 1u
#define LIMIT 8u
#define NAME_BYTES 64u
/* v4.93 split link (build_u3_pool_blob.py): EXT code goes to the second code segment rx2 (rw+0x4000, 0x20000
 * bytes), EXT_BSS data to the ext data segment rw2 (rx2+0x20000, 0x10000 bytes, zeroed at load). Calls and
 * data references across segments are plain PC-relative ones resolved by the linker. */
#define EXT __attribute__((section(".text.ext"),noinline))
#define EXT_BSS __attribute__((section(".bss.u3ext"),aligned(16)))

typedef struct { uint32_t magic,version,count,selected; char names[LIMIT][NAME_BYTES]; } ProfileFile;
typedef struct {
 uintptr_t init,status,result,term,open,read,write,close,rename;
 uint32_t initialized,phase,error,reserved;
 uint16_t text[16];
 ProfileFile profiles;
 uintptr_t show_page,lookup,loader,pool_init;
 uint32_t startup_phase,startup_error,startup_ticks,lobby_selected;
 uint32_t focus_done,focus_page,focus_moves,focus_busy;
 uint32_t k6_calls,k6_last,focus_tries,focus_fail;
 uint32_t lobby_error,reserved3;
 uint16_t ime_title[12];  /* IME title for the clan tag dialog (was padding) */
 uintptr_t profile_base;
 uintptr_t natives[64];  /* relocated native PS4 functions, see NATIVE_* */
} ProfileState;
#include "plat.h"   /* PLAN.md part A: the only door to the OS; prototypes, file wrappers, PLAT_DATA_DIR */
/* v4.93 ext data segment (rw2 = image 0x2088000 when state = 0x2064100). One object, so field offsets are
 * stable for runtime peeks: append new fields at the end only. */
typedef struct {
 char fmt[256];             /* +0x000 fmt() buffer (was state+0x2a00, which overlapped MedalList) */
 uint32_t coop[32];         /* +0x100 co-op debug: [0] lan-choice calls, [1] last ctx, [2] coop flag set, [3] spectate
                               ticks, [4] spoiler page opens, [5] 0x5e sends, [6] AI cycles, [7] spoiler source events,
                               [8] spoiler picks, [9] last picked class, [10] menu_back/close, [11] coop cams (f_360c28
                               coop branch), [12] last selected AI spawner id, [13] spectate list count, [14] fixed-camera steps (right/left),
                               [15] follow steps, [16] follow fallbacks (f_3638c8), [17] HUD draws (kind 19) */
 int32_t spoiler_sel[4];    /* +0x180 PS3 0x1233340[user]: LIST_SPOILER_CLASS selection (no PS4 storage) */
 uint8_t spoiler_toggle[4]; /* +0x190 PS3 0x1232ab0[user]: op 9 button 0xc toggle (no PS4 storage) */
 uint8_t pad0[0x6c];        /* +0x194 */
 uintptr_t net[16];         /* +0x200 libSceNet imports, filled by the builder's relocations (NET_IMPORTS, see NETF_*) */
 uint32_t lan[32];          /* +0x280 unused since agent B b010 (kept for the layout); was the LAN discovery (PS3 room browser slots 1/5): [0] state 0 closed / 1 open / 2 failed,
                               [1] socket, [2] own IPv4 (network order), [3] datagrams in, [4] requests answered,
                               [5] responses parsed, [6] rooms added, [7] broadcasts, [8] last error, [9] last broadcast
                               (net clock), [10]/[11] hosted room id lo/hi, [12] mode bits (bit0 = do not advertise),
                               [13] last sender IPv4 */
 uint8_t buf[0x800];        /* +0x300 datagram buffer */
 uint32_t stg[16];          /* +0xb00 v4.95 lobby stage guard (stage_guard): [0] watched stage sid, [1] watch start (net clock),
                               [2] frames watched, [3] fallbacks, [4] last failed sid, [5] last reason (1 level error 0xc,
                               2 timeout, 3 won't fit the loading heap), [6] free loading-heap pages at the last check,
                               [7] pages the stage package needs (0 until its header is read), [8] heap pages total,
                               [9] heap pages used, [10] heap peak pages, [11] map entries redirected, [12] gave up
                               (retail stage failed too), [13] fallback show pending, [14] last watched level state,
                               [15] guard ticks */
 uint32_t stg_bad[16];      /* +0xb40 stage sids that failed this session (map entries redirected away from them) */
 uint32_t taunt[16];        /* +0xb80 v4.95 taunt packs (taunt_tick): {list index+1, sid} for [0..1] user 0 equipped taunt,
                               [2..3] user 1, [4..5] PAGE_TAUNT hovered row; [8] list writes, [9] taunt sids without a
                               pack (disc taunts, served by anim-proto-multiplayer), [10] last such sid, [11] packs dropped
                               after a load error, [12..15] sids whose pack failed (state 0xc), never requested again */
 uint32_t room[32];         /* +0xbc0 unused since agent B b010 (kept for the layout); was the v4.98 LAN room (room_tick): [0] mode 0 idle / 1 hosting / 2 joining / 3 joined /
                               4 socket failed, [1] listen socket, [2] client socket, [3] own member id, [4] host member id,
                               [5] next member id, [6] messages in, [7] messages out, [8] last socket error, [9] joins
                               accepted, [10] members left, [11]/[12] room id lo/hi (PS3 f_924b54 form: hi = IPv4,
                               lo = TCP port << 16 | counter), [13] join start (net clock), [14] client rx fill,
                               [15]/[16] last party target handled lo/hi (0x17dd5d8), [17] mode bits (bit0: put remote
                               members into the host's match session at Create), [18] kicks, [19] last message id,
                               [20] room counter, [21] join message pending, [22] joins failed, [23] session fills */
 struct { char name[32]; uint32_t id,ip; uint8_t active,host,pad[2]; uint32_t len; uint8_t data[0x40]; int32_t fd; uint32_t rx; }
  rm[10];                   /* +0xc40 unused since b010: room members (slot 0 = this PC when hosting), 0x78 each */
 uint8_t rrx[10][0x100];    /* +0x10f0 unused since b010: host: per-member TCP receive buffers */
 uint8_t crx[0x500];        /* +0x1af0 unused since b010: client: TCP receive buffer */
 uint32_t lob[16];          /* +0x1ff0 v5.03 lobby scene levels (net_init_levels / stage_tick): [0] NetInit level steps,
                               [1] title levels unwanted (title-screen / sky-desert-teaser want entries removed),
                               [2] boot level list 0x1020810b count (-1 = symbol not found), [3..10] first 8 boot list
                               sids, [11] bit i = boot list entry i still in the level want list (at NetInit),
                               [12] stage want entries made visible (flags byte +0xe |= 3), [13] stage want flags byte
                               (0xff = not in the want list), [14] stage unwants at MP leave (PS3 f_28cb80),
                               [15] title-screen level state | sky-desert-teaser state << 8 (0xff = no slot) */
 uint32_t lob2[16];         /* +0x2030 v5.05 PS3 NetInit/NetShutdown boot list: [0] boot levels unwanted at NetInit,
                               [1] boot levels wanted again at LAN end, [2] mode bits (bit0 keep the boot levels wanted,
                               bit1 also unwant the actor package proto-sp like PS3 f_2901e0; default 0), [3] proto-sp
                               entries removed, [4] boot list unwanted this session (1/0) */
 uint32_t oob[16];          /* +0x2070 v5.07 out-of-bounds grid (PS3 VIS_CHEAT reader, vis_oob_tick): [0] checks, [1] grid
                               pointer low32 (0 = no VIS_CHEAT logged in), [2] last count of kill corners (8 = all), [3] timers
                               armed, [4] gate refusals (map without killvis sid / no map), [5..7] last test point x/y/z (float
                               bits), [8] skipped for a character state (0xb713a9fd/0x50b12ba3/0xc388fdab), [9] grid kills,
                               [10] last map killvis sid, [11] killvis sid kept at match start (U3MP_KILLVIS, 1/0), [12] all-ready
                               fade frames (f_2fd79c false or mgr+0x31e clear), [13..15] U3MP_OOB_TEST kill cell x/y/z (int, found
                               once per grid; 0x80000000 in [13] = grid has no kill voxel) */
 uint32_t oob2[16];         /* +0x20b0 v5.08: [0] grid low32 the U3MP_OOB_TEST cell was found in, [1] test-mode ticks */
 uint32_t fcam[16];         /* +0x20f0 v5.09 follow camera (PS3 f_3638c8, follow_update): [0] per-screen damage-fx updates
                               (vt+0x28 with 1.0), [1] last fx flag, [2] aims at a NetCharacter (0x685b80 = f_29a710 true),
                               [3] aims at a Player (screen camera locator), [4] aims skipped (target without character /
                               0x685b80 false / no camera manager), [5] skipped: debug camera byte 0x17d7b10 set, [6] skipped:
                               follow camera is not CameraControlFixed, [7] last fov (float bits), [8] other target types */
 uint32_t sw[32];           /* +0x2130 v5.09 MP sweep (item 8): [0] PAGE_PAUSE_MULTIPLAYER info source calls (enum 0xc2 =
                               PS3 0xc3 f_32f970), [1] map image answers, [2] map name texts, [3] game type texts,
                               [4] co-op difficulty texts, [5] no current map, [6] last-game title texts (enum 0x6e = PS3 f_32cf4c),
                               [7] last-game title without a netgame, [16..20] v5.10 match_stage_cleanup (see there) */
 uint64_t nbase;            /* +0x21b0 v5.13 image base for the script natives below (set by kind 44) */
 struct { uint64_t fn,cname; uint32_t csid,pad0; uint64_t sname; uint32_t ssid,pad1; uint64_t next; }
  nrec[2];                  /* +0x21b8 v5.13 script native records (PS4 static-ctor list 0x1b3b4b0 layout, 0x30 each) */
 uint32_t nat[8];           /* +0x2218 v5.13: [0] natives linked (kind 44 calls), [1] is-camera-underwater? calls,
                               [2] last result, [3] player-disable-zipline calls, [4] last player index, [5] events queued */
 uint32_t cd[8];            /* +0x2238 v5.13 Start Match countdown: [0] start presses, [1] popup start clock, [2] popup text,
                               [3] party session locked, [4] popups shown, [5] popup failed -> direct start, v5.14: [6] last
                               failed check (2 max, 3 min, 4 team; 0 passed), [7] size | type<<8 | min<<16 | max<<24 */
 char ptxt[2][88];          /* +0x2258 v5.14 PS3 front-end prompt texts ("|S| Options", "|T| Credits") */
 uint32_t pr[8];            /* +0x2308 v5.14 prompt source: [0] text calls, [1] button calls, [2] action calls, [3] PS3 answers,
                               [4] last page id, [5] last idx, v5.15: [6] count calls (kind 48), [7] last count answer */
 uint8_t melee[2][0x220];   /* +0x2328 v5.14 restored Shade melee moves (clones of PS4 0x1b90690 / 0x1b908b0) */
 uint32_t mel[4];           /* +0x2768 v5.14: [0] moves added, [1] list-1 count after, [2] list-6 count after, [3] refused (layout) */
 uint32_t pad2778[2];       /* +0x2778 */
 uint8_t melee16[2][0x220] __attribute__((aligned(16))); /* +0x2780 v5.15: the clones live here. Melee moves must be 16-byte
                               aligned (reset vt+0x48 = 0xb75200 does vmovaps [rdi+0x90]); melee[] above was 8 mod 16 and
                               crashed ResetActors (0xc98a5f -> 0xb7523d). melee[] is now unused. */
 uint32_t kr[16];           /* +0x2bc0 v5.16 kill-reward port (PS3 f_381ae4): [0] calls, [1] processed, [2] stat events,
                               [3] stat ring index, [4] history count, [5] deaths, [6] kills, [7] last flags, [8] last
                               killer id, [9] profile counter adds, [10] last victim id, [11] kill medal checks, [12] medal
                               checks, [13] PvP medal checks, [14] assists, [15] skipped (U3MP_KR=0) */
 uint32_t krs[16];          /* +0x2c00 last 16 stat event ids (ring, index kr[3]&15) */
 uint8_t krdummy[0x130];    /* +0x2c40 default player record (PS3 0x125ed48) for players missing from the table */
 uint32_t krp[8];           /* +0x2d70 v5.17 kill-reward points: [0] player score adds, [1] team score adds, [2] awards,
                               [3] awarded points total, [4] popup requests, [5] last popup value, [6] popups shown */
 uint32_t krb[4];           /* +0x2d90 v5.19 booster rewards: [0] booster queries, [1] ammo given, [2] grenades given,
                               [3] kickback meter adds */
 uint32_t ms[8];            /* +0x2da0 v5.23 mission-complete port (PS3 f_34b91c): [0] completions seen, [1] mission popups,
                               [2] booster level popups, [3] completion bits set, [4] last mission id, [5] cash awarded,
                               [6] skipped (already completed), [7] HUD queue full / text too long */
 uint32_t fe[4];            /* +0x2dc0 v5.25 U3MP_FORCE_END debug: [0] Playing (ns 0x1d) seen at clock, [1] 0 idle / 1 armed /
                               2 fired, [2] EndGame calls, [3] seconds configured */
 uint32_t sg[4];            /* +0x2dd0 v5.26 script-instance teardown 0x1257010 watch: [0] calls, [1] bad counts seen,
                               [2] last count, [3] bad count of the dump below (guarded when U3MP_SCRIPT_GUARD=1) */
 uint64_t sgd[64];          /* +0x2de0 dump of the first bad instance: [0] instance, [1..12] instance +0..+0x60,
                               [13..18] instance +0x640..+0x670, [19] object (+0x20), [20..31] object +0..+0x60,
                               [32] module (object +0x48), [33..46] module +0..+0x70, [47] guard applied, [48..63] spare */
 uint32_t hs[4];            /* +0x2fe0 v5.28 HUD-net slot 3 (spotted image): [0] slot calls, [1] draws, [2] last texture id,
                               [3] last icon index */
 uint32_t sc[8];            /* +0x2ff0 v5.30 solo-start port of the user's RPCS3 patches: [0] solo co-op ticks, [1] min-player
                               start checks skipped (U3MP_SOLO_COOP), [2] custom-game list entry counts preset, [3] co-op
                               level divide-by-zero guard hits (builder stub at 0x661ee5), [4] store-unlock flag 0->1
                               writes (U3MP_UNLOCK_STORE), [5] store flag value seen before the write, [6] debug byte
                               0x17d7a50+0x7d writes, [7] list preset done */
 uint64_t sgo[24];          /* +0x3010 v5.31 first bad teardown: owning script process (instance-0xb0, +0x00..+0xb8) when
                               called from a process dtor, else v5.32 state-script capture (see sg_capture_ss) */
 uint64_t ssb[4];           /* +0x30d0 v5.33 ss-survival group watch (U3MP_SS_WATCH): [0] current module base, [1] first base,
                               [2] base at the first change of group+0, [3] base before the last move */
 uint32_t ssw[16];          /* +0x30f0 [0] ticks with the module present, [1] base changes (incl. the first find), [2] group+0
                               at the first find, [3] group+0 now, [4] changed (1 = changed while watched, 2 = already bad at the first find), [5] old, [6] new, [7] net state at
                               the change, [8] relocate-skip counter (state+0x3db0) at the change, [9] net clock at the change,
                               [10] tick at the change, [11] module moves, [12] relocate-skip counter at the first find,
                               [13] net state at the first find, [14] group+0 right after the last move, [15] verify failures */
 uint32_t ssn[32];          /* +0x3130 group-0x40..+0x40 at the change (32 dwords) */
 uint32_t rb[8];            /* +0x31b0 v5.41 rank badge: [0] lookups [1] misses [2] hits [3] last value [4] party rows [5] profile box ops 4 [6] last name hash [7] lobby profile box retags (low 16) / party op-20 colour answers (high 16) */
 uint32_t r2[4];            /* +0x31d0 v5.43 R2 Change Team: calls, index substitutions, last op, last index */
 uint32_t cai[4];           /* +0x31e0 v5.43 co-op AI kill stats (kr_port): Npc victims, bit-48 skips (low 16) / marked Npcs spawned (high 16), stats emitted, last stat */
 uint32_t adv[8];           /* +0x31f0 v5.45 Advanced Settings (AdvRules: selection+1, respawn, health, weapon mode, flags, gt, weapon-table count, counters) */
 uintptr_t kimp[4];         /* +0x3210 v5.47 cinema kernel imports (U3MP_CINEMA=1 only): sceKernelMkdir, sceKernelGetdirentries (f002, was sceKernelGetdents), sceKernelUnlink, sceKernelStat */
 uint32_t cin[16];          /* +0x3230 v5.47 cinema: [0] init done, [1] prepare calls, [2] skipped (not ready), [3] mkdir results (last), [4] films found,
                               [5] files dropped (bad header), [6] slots freed, [7] last scan fd/err, [8] LIST_CINEMA calls, [9] last selected row */
 uint8_t cinbuf[0x800];     /* +0x3270 v5.47 cinema: getdents buffer */
 uint32_t fsw[4];           /* +0x3a70 v5.47 FUNCTIONS switch word, set by the builder: [0] bit0 U3MP_ADV=0, bit1 U3MP_CINEMA=1, bit2 U3MP_LOBBY_Q11=1,
                               bit3 U3MP_PLAYER_NET_ANIMS=0 (f004) */
 uint32_t nd[40];           /* +0x3a80 f001 net-clock diagnostic (nd_tick): net game process state ring + abort-flag edge snapshot;
                               f002: [32] EstablishConnection Enter kicks, [33] Enter runs, [34] last start time stamped */
 uint32_t dth[64];          /* +0x3b20 f003 NetEventPlayerDeath anim check (death_anim_check, kind 56 at the ctor 0x6ba9d0):
                               [0] ctor calls, [1] anim sid not in the player's tables, [2] last missing sid, [3] character type
                               sid, [4] caller return address - base, [5] net player id, [6] sends skipped (U3MP_DEATH_GUARD),
                               [7] last sid looked up, [8] tables present (bit i), [9] damage type (param+0x1c, from 0x99cce0 only),
                               [10] attacker type sid (+0x30), [11] attacker +0x28, [12] calls from 0x99cce0, [13] found count,
                               [14] last found table index, [15] last found anim index, [16..31] damage info +0x00..+0x3c,
                               [32..39] attacker +0x20..+0x3c, [40..47] each table's anim count,
                               [48..51] the net player's position np+0x00..+0x0c (float bits), [52..63] damage info +0x40..+0x6c */
 uint64_t dthr[2];          /* +0x3c20 r13 (damage info) / r14 (death state) at the 0x99ccdb call, stored by the call-site stub */
 uint32_t pna[8];           /* +0x3c30 f004 Player net anim tables (player_net_anims, kind 57 at 0xbd7764): [0] Player inits in MP, [1] tables
                               found (sum), [2] last init: bit i = table i found, [3] runs skipped (array missing), [4] switch off */
 /* v5.65: one reserved block per parallel FUNCTIONS agent (so their merges never collide). [0..3] = switch words set by the
  * builder (image[rw2+0x3c50/0x4050/0x4450 + 4*i]), [4..255] = that agent's diagnostics. Bigger data: own EXT_BSS statics. */
 uint32_t ea[256];          /* +0x3c50 agent A (emblem / profile / UI items); a022: ea[116] shimmer-B substitutions,
                               ea[117] last substituted B (float bits), written by the asm stub at x-stub 0x14000 */
 uint32_t eb[256];          /* +0x4050 agent B (cinema) */
 uint32_t ec[256];          /* +0x4450 agent C (gameplay functions + remaining shortcuts) */
} ExtState;
_Static_assert(sizeof(ExtState)==0x4850&&offsetof(ExtState,ea)==0x3c50&&offsetof(ExtState,eb)==0x4050&&offsetof(ExtState,ec)==0x4450&&offsetof(ExtState,pna)==0x3c30&&offsetof(ExtState,dth)==0x3b20&&offsetof(ExtState,dthr)==0x3c20&&offsetof(ExtState,nd)==0x3a80&&offsetof(ExtState,fsw)==0x3a70&&offsetof(ExtState,kimp)==0x3210&&offsetof(ExtState,cin)==0x3230&&offsetof(ExtState,adv)==0x31f0&&offsetof(ExtState,cai)==0x31e0&&offsetof(ExtState,r2)==0x31d0&&offsetof(ExtState,rb)==0x31b0&&offsetof(ExtState,ssb)==0x30d0&&offsetof(ExtState,ssw)==0x30f0&&offsetof(ExtState,ssn)==0x3130&&offsetof(ExtState,sgo)==0x3010&&offsetof(ExtState,sc)==0x2ff0&&offsetof(ExtState,hs)==0x2fe0&&offsetof(ExtState,sg)==0x2dd0&&offsetof(ExtState,sgd)==0x2de0&&offsetof(ExtState,fe)==0x2dc0&&offsetof(ExtState,ms)==0x2da0&&offsetof(ExtState,krb)==0x2d90&&offsetof(ExtState,krp)==0x2d70&&offsetof(ExtState,kr)==0x2bc0&&offsetof(ExtState,krs)==0x2c00&&offsetof(ExtState,krdummy)==0x2c40&&offsetof(ExtState,melee16)==0x2780&&offsetof(ExtState,melee)==0x2328&&offsetof(ExtState,mel)==0x2768&&offsetof(ExtState,ptxt)==0x2258&&offsetof(ExtState,pr)==0x2308&&offsetof(ExtState,cd)==0x2238&&offsetof(ExtState,nrec)==0x21b8&&offsetof(ExtState,nat)==0x2218&&offsetof(ExtState,fcam)==0x20f0&&offsetof(ExtState,sw)==0x2130&&offsetof(ExtState,oob)==0x2070&&offsetof(ExtState,oob2)==0x20b0&&offsetof(ExtState,lob)==0x1ff0&&offsetof(ExtState,lob2)==0x2030&&offsetof(ExtState,room)==0xbc0&&offsetof(ExtState,rm)==0xc40&&offsetof(ExtState,crx)==0x1af0&&offsetof(ExtState,taunt)==0xb80&&offsetof(ExtState,net)==0x200&&offsetof(ExtState,lan)==0x280&&offsetof(ExtState,stg)==0xb00,"ext state ABI");
static ExtState X EXT_BSS;
#define fmt_buf (X.fmt)
static volatile uint8_t lnb_elim_tx EXT_BSS,lnb_elim_rx EXT_BSS;   /* x052: PS3 message 0x98 */
static void match_defaults_init(uintptr_t base);   /* agc_port.inc */
/* v7.113: independent C++ rewrites of former PS3 ports (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_match_defaults(uint8_t *mgr);
__attribute__((visibility("hidden"))) uint32_t u3x_anim_tables(uintptr_t base,uint8_t *gen,uint8_t *(*lookup)(uintptr_t,uint32_t,uint32_t));
__attribute__((visibility("hidden"))) int u3x_is_oasis(uint32_t map_id);
__attribute__((visibility("hidden"))) const uint8_t *u3x_pick_playlist(const uint8_t *table,uint32_t picked);
__attribute__((visibility("hidden"))) void u3x_apply_pending_skins(uintptr_t base,uint8_t *list,void (*apply)(void*),void (*after)(uintptr_t,uint8_t*));
/* v7.114: second batch (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_record_defaults(uintptr_t base,uint8_t *rec,uint32_t version,const uint32_t *const *current);   /* r2 S05: base added */
__attribute__((visibility("hidden"))) void u3x_fill_dialog(uint8_t *d,uint32_t body,uint32_t title,uint32_t action,int32_t buttons,uint32_t extra,uint32_t close);
__attribute__((visibility("hidden"))) void u3x_round_clock(const uint8_t *mgr,void **(*lookup)(uint32_t),uint32_t *clock);
__attribute__((visibility("hidden"))) int u3x_spawn_marked(const uint8_t *spawn);
__attribute__((visibility("hidden"))) uint32_t u3x_report_rows(const uint8_t *table);
__attribute__((visibility("hidden"))) const char *u3x_report_reason(const uint8_t *table,uint32_t row);
__attribute__((visibility("hidden"))) uint32_t u3x_lz_decode(const uint8_t *in,uint32_t in_len,uint8_t *out,uint32_t cap);
/* v7.115: third batch (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_page_tab(const uint8_t *table,uint32_t page,uint32_t lan);
__attribute__((visibility("hidden"))) int u3x_new_marker(int32_t *event,uint32_t flags);
__attribute__((visibility("hidden"))) void u3x_custom_side(int32_t *custom,int side,int inplace,const void *shown,uint32_t shown_id,void (*refresh)(int32_t*));
__attribute__((visibility("hidden"))) void u3x_close_popup(uint8_t *menu,void (*sound)(int),void (*note)(void*,int,uint32_t));
__attribute__((visibility("hidden"))) int u3x_take_mission(uint8_t *owner,uint8_t *profile,const uint8_t *set,uint32_t row,uint8_t (*can)(uint8_t*,uint8_t*,int),int (*done)(uint8_t*,uint32_t),int64_t (*clock)(int64_t*));
/* v7.116: fourth batch (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_image_answer(int32_t *ev,void *texture);
__attribute__((visibility("hidden"))) void u3x_rank_icon_name(char *out,uint32_t value,uint32_t prestige_limit);
__attribute__((visibility("hidden"))) int u3x_vote_query(uint32_t query,int closed,int32_t my_vote,int32_t selected,int32_t winner,int32_t *answer);
__attribute__((visibility("hidden"))) uint32_t u3x_weapon_stat_id(uint32_t number,const uint32_t *fixed,const uint8_t *extra,int *missing);
__attribute__((visibility("hidden"))) int u3x_round_mostly_over(int32_t left,int32_t elapsed);
__attribute__((visibility("hidden"))) int u3x_match_nearly_decided(int32_t lead_wins,int32_t rounds,int32_t round);
/* v7.117: fifth batch (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_name_utf8(const uint16_t *in,char *out,uint32_t bytes);
__attribute__((visibility("hidden"))) void u3x_weapon_row_image(int32_t *ev,uint32_t weapon);
__attribute__((visibility("hidden"))) int u3x_preview_mods(uint8_t *const *handle,uint32_t id,uint32_t mask,void (*rebuild)(uint8_t*));
__attribute__((visibility("hidden"))) int u3x_count_quit(uint8_t *record);
__attribute__((visibility("hidden"))) int u3x_party_guest(const uint8_t *party);
__attribute__((visibility("hidden"))) int u3x_lobby_button_shown(int setup_button,int guest);
__attribute__((visibility("hidden"))) uint32_t u3x_lobby_button_label(int setup_button,int guest,int custom_game,uint32_t own_label);
__attribute__((visibility("hidden"))) int u3x_net_level_ready(const uint8_t *level,uint32_t *state);
__attribute__((visibility("hidden"))) void u3x_empty_list_answer(int32_t *ev);
__attribute__((visibility("hidden"))) int u3x_map_name_id(const int32_t *maps,uint32_t map,uint32_t *text_id);
__attribute__((visibility("hidden"))) int u3x_last_game_third(int32_t game_type,uint32_t subtitle,uint32_t difficulty,const uint32_t *difficulty_texts,uint32_t *text_id);
__attribute__((visibility("hidden"))) void u3x_join_dash(char *out,char *end,const char *a,const char *b,const char *c);
__attribute__((visibility("hidden"))) int u3x_page_saves(uint32_t page,uint32_t event);
/* v7.118: the session hello without its start value (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_session_key_parse(const char *text,int length,uint8_t *key);
__attribute__((visibility("hidden"))) uint32_t u3x_session_answer(const uint8_t *key,uint32_t challenge,const uint8_t *player_id);
/* v7.119: sixth batch (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_click_sound(int unlock_status);
__attribute__((visibility("hidden"))) int u3x_booster_already(uint32_t slot_word,uint32_t player_word,uint32_t booster);
__attribute__((visibility("hidden"))) int u3x_mod_id(const uint8_t *mods,uint32_t count,int32_t row,uint32_t *id);
__attribute__((visibility("hidden"))) uint32_t u3x_retag_items(uint8_t *page,uint32_t source,uint32_t tag);
__attribute__((visibility("hidden"))) int u3x_comp_weapon_answer(uint32_t query,uint32_t weapon,int locked,int32_t *answer);
__attribute__((visibility("hidden"))) uint8_t *u3x_find_art_group(const uint8_t *slots,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_is_film_action(uint32_t action);
__attribute__((visibility("hidden"))) uint8_t *u3x_live_object(uint8_t *const *handle,uint32_t id);
__attribute__((visibility("hidden"))) uint32_t u3x_time_ago(uint32_t seconds,uint32_t *text_id);
__attribute__((visibility("hidden"))) int32_t u3x_queue_find(uint8_t *entries,uint32_t *count,uint32_t type,uint32_t *index,int remove);
/* v7.120: seventh batch (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_friend_sort(uint8_t *entries,uint32_t count,uint8_t *spare);
__attribute__((visibility("hidden"))) int32_t u3x_sorted_index(const uint8_t *entries,uint32_t count,uint32_t id);
__attribute__((visibility("hidden"))) uint32_t u3x_bits_get(const uint32_t *words,uint32_t pos,uint32_t n);
__attribute__((visibility("hidden"))) void u3x_bits_put(uint32_t *words,uint32_t pos,uint32_t value,uint32_t n);
__attribute__((visibility("hidden"))) uint8_t *u3x_find_member(uint8_t *session,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_party_players(const uint8_t *session);
/* v7.122: big batch part A (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_pager_answer(int32_t *ev,int32_t *current,int32_t pages);
__attribute__((visibility("hidden"))) void u3x_pager_step(int32_t *current,int32_t pages,int step);
__attribute__((visibility("hidden"))) int32_t u3x_xp_percent(int32_t low,int32_t high,int32_t xp);
__attribute__((visibility("hidden"))) uint32_t u3x_booster_level_icon(uint32_t level);
__attribute__((visibility("hidden"))) uint32_t u3x_booster_level_mark(int level);
__attribute__((visibility("hidden"))) int32_t u3x_vote_winner(const uint8_t *vote);
__attribute__((visibility("hidden"))) uint32_t u3x_playlist_pool(const uint8_t *playlist);
__attribute__((visibility("hidden"))) uint8_t u3x_member_status(int custom_game,int guest_waiting,int host_playing);
__attribute__((visibility("hidden"))) uint8_t u3x_member_start(int at_start,uint64_t followed,uint64_t room);
__attribute__((visibility("hidden"))) const uint8_t *u3x_challenge_entry(const uint8_t *table,int32_t number);
/* v7.123: big batch part B (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_icon_answer(int32_t *ev,int32_t kind,int32_t a,int32_t b,int32_t c,int32_t index);
__attribute__((visibility("hidden"))) uint32_t u3x_unlock_icon(int status);
__attribute__((visibility("hidden"))) const char *u3x_other_member(const uint8_t *session,uint32_t row);
__attribute__((visibility("hidden"))) uint32_t u3x_fnv1a_id(uint32_t id);
__attribute__((visibility("hidden"))) int u3x_module_loaded(const uint8_t *modules,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_waiting_joiner(const uint8_t *net_player);
/* v7.124: big batch part C (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_retag_widget(uint8_t *page,uint32_t widget,uint32_t source,uint32_t tag,uint32_t max_items);
__attribute__((visibility("hidden"))) void u3x_time_limit_text(char *out,char *end,const uint8_t *rule,int32_t count,const char *label);
__attribute__((visibility("hidden"))) int u3x_has_digit(const char *text);
__attribute__((visibility("hidden"))) void u3x_legacy_back_name(char *out,char *end,int32_t legacy);
__attribute__((visibility("hidden"))) void u3x_remove_name(uint8_t *names,uint32_t count,uint32_t index,uint32_t bytes);
__attribute__((visibility("hidden"))) int u3x_key_equal(const uint8_t *a,const uint8_t *b);
__attribute__((visibility("hidden"))) uint32_t u3x_session_members(uint8_t *session,uint8_t **out);
/* v7.125: big batch part D (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_hmac_sha1(const uint8_t *key,uint32_t key_length,const uint8_t *data,uint32_t length,uint8_t *mac);
__attribute__((visibility("hidden"))) void u3x_blowfish(const uint32_t *state,uint8_t *block,int decrypt);
__attribute__((visibility("hidden"))) int u3x_unseal_record(uint8_t *record,const uint32_t *state,const uint8_t *key,uint32_t key_length);
__attribute__((visibility("hidden"))) void u3x_seal_record(uint8_t *record,const uint32_t *state,const uint8_t *key,uint32_t key_length);
/* v7.126: big batch part E (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_frame_seal(uint8_t *out,const uint8_t *data,uint32_t length,uint32_t counter,const uint8_t *key);
__attribute__((visibility("hidden"))) int u3x_frame_open(uint8_t *frame,uint32_t total,uint32_t counter,const uint8_t *key);
__attribute__((visibility("hidden"))) uint32_t u3x_base64(char *out,const uint8_t *data,uint32_t length);
__attribute__((visibility("hidden"))) uint8_t u3x_base64_value(char c);
/* v7.127: big batch part F (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_gt_write(void *s,uint32_t value,int count);
__attribute__((visibility("hidden"))) uint32_t u3x_gt_read(void *s,int count);
__attribute__((visibility("hidden"))) uint32_t u3x_gt_bytes(const void *s);
__attribute__((visibility("hidden"))) int32_t u3x_xp_scale(int32_t xp,int32_t legacy);
__attribute__((visibility("hidden"))) int32_t u3x_level_threshold(const int32_t *table,int32_t count,int32_t level,int32_t legacy);
__attribute__((visibility("hidden"))) int32_t u3x_level_for_xp(const int32_t *table,int32_t count,int32_t xp,int32_t legacy);
/* v7.128: big batch part G (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_strcasecmp(const char *a,const char *b);
__attribute__((visibility("hidden"))) void u3x_strncpy_pad(char *to,const char *from,uint32_t n);
__attribute__((visibility("hidden"))) int u3x_friend_in_game(const uint8_t *entry,const char *title);
__attribute__((visibility("hidden"))) int u3x_same_player(const uint8_t *selected,const uint8_t *id);
__attribute__((visibility("hidden"))) void u3x_vote_open(uint8_t *vote);
__attribute__((visibility("hidden"))) int u3x_stand_in_vote(uint32_t now);
/* v7.129: big batch part H (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_film_entry_copy(uint8_t *to,const uint8_t *from);
__attribute__((visibility("hidden"))) void u3x_sort_films(uint8_t *list,int count,uint8_t *spare);
__attribute__((visibility("hidden"))) void u3x_rfc2822(char *out,const int32_t *local,const int32_t *utc);
/* v7.130: big batch part I (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_server_list(const uint8_t *file,uint32_t size);
__attribute__((visibility("hidden"))) int u3x_server_entry(const uint8_t *file,uint32_t size,uint32_t field,char *host,uint32_t *port);
__attribute__((visibility("hidden"))) void u3x_lan_address(uint32_t *count,uint8_t *records,const char *name,uint32_t ip);
__attribute__((visibility("hidden"))) int u3x_message_swap(uint8_t *message,uint32_t id,uint32_t length);
__attribute__((visibility("hidden"))) uint32_t u3x_message_length(const uint8_t *message,uint32_t have);
/* v7.131: big batch part J (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_net_player_id(const uint8_t *np);
__attribute__((visibility("hidden"))) int u3x_net_player_in_game(const uint8_t *np);
__attribute__((visibility("hidden"))) int u3x_has_tag(const uint8_t *bucket_head,const uint8_t *tags,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_score_member(const uint8_t *scores,uint32_t id);
__attribute__((visibility("hidden"))) uint32_t u3x_weapon_stat_number(const uint32_t *fixed,const uint32_t *extra,uint32_t weapon);
__attribute__((visibility("hidden"))) uint32_t u3x_weapon_for_stat(const uint32_t *fixed,const uint32_t *extra,uint32_t number);
/* v7.132: big batch part K (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int32_t u3x_icon_index(const uint8_t *table,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_fix_hero_look(uint8_t *look);
__attribute__((visibility("hidden"))) uint32_t u3x_rank_word(int32_t level,uint32_t legacy,uint32_t badge_bits);
/* v7.133: big batch part L (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) const char *u3x_nth_name(const char *list,uint32_t index);
__attribute__((visibility("hidden"))) void u3x_image_item(uint32_t *item,void *texture);
/* v7.134: big batch part M (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_invite_rows(const char *text,uint8_t (*rows)[0x30],uint32_t max);
__attribute__((visibility("hidden"))) int u3x_quick_action_add(void *q,uint32_t text,uint32_t action);
__attribute__((visibility("hidden"))) int u3x_quick_action_drop_profiles(void *q);
/* v7.135: big batch part N (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_two_lines(char *out,char *end,const char *first,const char *second);
/* v7.136: big batch part O (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_weapon_mode_119(uint32_t mode);
__attribute__((visibility("hidden"))) void u3x_icon_quad(uint32_t *v,uint32_t x,uint32_t y,uint32_t half,uint32_t alpha,uint32_t depth);
/* v7.138: big batch part P (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_page_in_stack(const uint8_t *menu,uint32_t page);
__attribute__((visibility("hidden"))) int u3x_mm_starting(uint32_t state);
__attribute__((visibility("hidden"))) int u3x_mm_joining(uint32_t state,int background);
/* v7.139: big batch part Q (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_entry_by_address(uint8_t *entries,uint32_t ip,uint32_t port);
__attribute__((visibility("hidden"))) void u3x_clock_reset(uint8_t *clock,uint32_t game_time,int32_t t);
__attribute__((visibility("hidden"))) int u3x_context_push(uint8_t *context,uintptr_t allocator,uintptr_t name);
__attribute__((visibility("hidden"))) void u3x_context_pop(uint8_t *context);
/* v7.140: the call sequences, part 1 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_lan_choice(uintptr_t base,const int32_t *ev,void *s);
__attribute__((visibility("hidden"))) void u3x_lobby_action(uintptr_t base,void *s,uint32_t action);
__attribute__((visibility("hidden"))) int u3x_start_match_catch(uintptr_t base,void *s,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_online_search(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_jip_enter(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_custom_game(uintptr_t base,void *s);
/* v7.141: the call sequences, part 2 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_party_created(uintptr_t base,const int32_t *ev);
__attribute__((visibility("hidden"))) void u3x_invite_click(uintptr_t base,void *s,const int32_t *ev);
__attribute__((visibility("hidden"))) void u3x_invite_tab_widget(uint8_t *tabs,uint32_t n);   /* v7.234 #91 */
__attribute__((visibility("hidden"))) void u3x_friends_row_click(uintptr_t base,void *s,const int32_t *ev);   /* v7.234 #91 */
__attribute__((visibility("hidden"))) void u3x_met_tab_widget(uint8_t *tabs,uint32_t n);   /* players-met */
__attribute__((visibility("hidden"))) int u3x_met_tab_rows(uintptr_t base,int32_t *ev,void *s);   /* players-met */
__attribute__((visibility("hidden"))) int u3x_met_tab_click(uintptr_t base,void *s,const int32_t *ev,uint8_t *target);   /* players-met */
__attribute__((visibility("hidden"))) void u3x_send_join(uintptr_t base,const uint8_t *id,uint64_t party,uintptr_t callback);
__attribute__((visibility("hidden"))) void u3x_join_party(uintptr_t base,void *s,uintptr_t callback);
__attribute__((visibility("hidden"))) void u3x_invite_accept(uintptr_t base,void *s,uintptr_t callback);
/* v7.142: the call sequences, part 3 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_menu_action(uintptr_t base,const int32_t *ev,void *s);
__attribute__((visibility("hidden"))) void u3x_clan_tag_open(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_clan_tag_poll(uintptr_t base,void *s);
/* v7.143: the call sequences, part 4 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_publish(uintptr_t base,void *s,uint8_t *profile);
__attribute__((visibility("hidden"))) int64_t u3x_native_underwater(int32_t argc,uint64_t *argv);
__attribute__((visibility("hidden"))) int64_t u3x_native_disable_zipline(int32_t argc,uint64_t *argv);
__attribute__((visibility("hidden"))) int u3x_m03_players(uintptr_t base,int32_t *event,void *s,const char *selfname);
/* v7.144: part 5 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_death_anim_check(uintptr_t base,void *s,const uint64_t *blk);
__attribute__((visibility("hidden"))) int32_t u3x_add_member(uintptr_t base,uint8_t *session,const void *info,int you,int host);
__attribute__((visibility("hidden"))) int32_t u3x_remove_member(uintptr_t base,uint8_t *session,const char *name);
__attribute__((visibility("hidden"))) int32_t u3x_queue_post(uintptr_t base,const uint8_t *id,uint32_t type,const void *data,uint32_t length);
__attribute__((visibility("hidden"))) int32_t u3x_queue_send(uintptr_t base,const uint8_t *id,uint32_t type,const void *data,uint32_t length);
__attribute__((visibility("hidden"))) uint64_t u3x_network_usec(void);
__attribute__((visibility("hidden"))) void u3x_retag_net_profile(uint8_t *page);
__attribute__((visibility("hidden"))) void u3x_fam_natives_link(uintptr_t base);   /* N18 net-command */
__attribute__((visibility("hidden"))) void u3x_m05_row(uintptr_t base,int32_t *ev,int after);   /* v7.258 fam: LIST_MATCHMAKING row */
__attribute__((visibility("hidden"))) void u3x_mm_focus(uintptr_t base,int32_t *ev,void *s);   /* v7.259 fam: focus keeper on the matchmaking page */
__attribute__((visibility("hidden"))) void u3x_party_tags(uintptr_t base,int32_t *ev);   /* v7.296: clan tags of the other members in the party list */
__attribute__((visibility("hidden"))) void u3x_fam_notice1(uintptr_t base);   /* NP-R6 server notice 1 */
__attribute__((visibility("hidden"))) int u3x_net_profile_source(uintptr_t base,int32_t *ev,void *s);
__attribute__((visibility("hidden"))) int u3x_film_select(uintptr_t base,void *s,int idx);
__attribute__((visibility("hidden"))) int u3x_film_protect(uintptr_t base,void *s,int on);
__attribute__((visibility("hidden"))) void u3x_film_delete(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_film_record_header(uintptr_t base,uint8_t *st);
/* v7.145: part 6 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_hud_spotted(uintptr_t base);
__attribute__((visibility("hidden"))) uint8_t *u3x_screen_menu(uintptr_t base,int32_t screen);
__attribute__((visibility("hidden"))) int u3x_menu_open(const uint8_t *m);
__attribute__((visibility("hidden"))) uint32_t u3x_menu_page(const uint8_t *m);
__attribute__((visibility("hidden"))) int u3x_menu_calls_ok(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_menu_set_state(uintptr_t base,uint8_t *m,uint32_t state);
__attribute__((visibility("hidden"))) void u3x_menu_show(uintptr_t base,uint8_t *m,uint32_t page);
__attribute__((visibility("hidden"))) int u3x_menu_back(uintptr_t base,uint8_t *m,int silent);
__attribute__((visibility("hidden"))) void u3x_menu_close(uintptr_t base,uint8_t *m);
__attribute__((visibility("hidden"))) int u3x_n32_mode(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_n32_records(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_n32_call(uintptr_t base,int32_t *ev,void *s,void (*native)(int32_t*));
__attribute__((visibility("hidden"))) void u3x_n32_retag(uint8_t *page);
__attribute__((visibility("hidden"))) int u3x_n32_source(uintptr_t base,int32_t *ev);
__attribute__((visibility("hidden"))) void u3x_slider_track(uintptr_t base,const uint64_t *r);
/* v7.146: part 7 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_apply_decode(uintptr_t base,const uint64_t *regs);
__attribute__((visibility("hidden"))) void u3x_npc_bits(uintptr_t base,const uint64_t *regs);
__attribute__((visibility("hidden"))) int u3x_blended_locator(uintptr_t base,uint64_t *regs);
__attribute__((visibility("hidden"))) void u3x_wall_emblems(uintptr_t b);
__attribute__((visibility("hidden"))) uint32_t u3x_stream_read(uintptr_t base,uint8_t *bs,uint32_t n);
__attribute__((visibility("hidden"))) void u3x_stream_write(uintptr_t base,uint8_t *bs,uint32_t value,uint32_t n);
__attribute__((visibility("hidden"))) void u3x_bookmark_move(uint8_t *d,const uint8_t *s);
__attribute__((visibility("hidden"))) void u3x_bookmark_create(uintptr_t base,uint8_t *bm,int32_t t);
/* v7.147: part 8 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_anim_commands(uintptr_t base,const uint64_t *regs);
__attribute__((visibility("hidden"))) int u3x_anim_commands_safe(uintptr_t base,const uint64_t *regs);   /* v7.236 C++: G51, then one snapshot alone or the pose anim */
__attribute__((visibility("hidden"))) void u3x_ice_note(uint8_t *g);   /* v7.236 C++: generator ice copy sizes (diagnostic) */
__attribute__((visibility("hidden"))) void u3x_frame_make(uint8_t *bf,const uint8_t *local);
__attribute__((visibility("hidden"))) void u3x_frame_identity(uint8_t *bf);
__attribute__((visibility("hidden"))) void u3x_frame_parent(uintptr_t base,uint8_t *bf);
__attribute__((visibility("hidden"))) void u3x_join_hold(uintptr_t base,const uint8_t *id,const uint8_t *d);
__attribute__((visibility("hidden"))) void u3x_join_reply_tick(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_message_events(uintptr_t base);
/* v7.148: part 9 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_profile_fetch(void *m,uint32_t ip);
__attribute__((visibility("hidden"))) void u3x_session(void *m);
__attribute__((visibility("hidden"))) int u3x_sign_in(void *m);
/* v7.149: part 10 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_film_open(uintptr_t base,void *s,const uint64_t *r);
__attribute__((visibility("hidden"))) int u3x_film_prepare(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_film_delete_hook(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_film_progress_page(uintptr_t base,void *s,const uint64_t *r);
__attribute__((visibility("hidden"))) int u3x_film_toggle_list(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_cinema(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_profile_list_op(uintptr_t base,int32_t *ev,void *s);
__attribute__((visibility("hidden"))) void u3x_lobby_row(uintptr_t base,const int32_t *ev,void *s);
/* v7.150: part 11 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int32_t u3x_sock_error(int32_t r);
__attribute__((visibility("hidden"))) int u3x_sock_open(const void *s);
__attribute__((visibility("hidden"))) void u3x_sock_init(void *s);
__attribute__((visibility("hidden"))) int32_t u3x_sock_close(void *s);
__attribute__((visibility("hidden"))) uint32_t u3x_sock_local_ip(void);
__attribute__((visibility("hidden"))) int32_t u3x_sock_setopt(int fd,int level,int opt,int32_t v);
__attribute__((visibility("hidden"))) int32_t u3x_sock_bind(int fd,uint32_t port);
__attribute__((visibility("hidden"))) void u3x_sock_local(void *s,uint32_t port);
__attribute__((visibility("hidden"))) int32_t u3x_sock_udp(void *s,uint32_t port,int broadcast,int32_t receive_buffer);
__attribute__((visibility("hidden"))) int32_t u3x_sock_listen(void *s,uint32_t port);
__attribute__((visibility("hidden"))) int32_t u3x_sock_connect(void *s,uint32_t ip,uint32_t port,int nodelay,int nonblocking);
__attribute__((visibility("hidden"))) int32_t u3x_sock_send(const void *s,const void *b,uint32_t n,int block);
__attribute__((visibility("hidden"))) int32_t u3x_sock_poll(const void *s);
__attribute__((visibility("hidden"))) int32_t u3x_sock_recv(void *s,void *b,uint32_t n,int block);
__attribute__((visibility("hidden"))) int32_t u3x_sock_accept(const void *s,uint32_t *ip,uint32_t *port);
__attribute__((visibility("hidden"))) void u3x_sock_adopt(void *s,int32_t fd,uint32_t ip,uint32_t port);
__attribute__((visibility("hidden"))) int32_t u3x_sock_recvfrom(const void *s,void *b,uint32_t n,uint32_t *ip,uint32_t *port);
__attribute__((visibility("hidden"))) int32_t u3x_sock_sendto(const void *s,const void *b,uint32_t n,uint32_t ip,uint32_t port);
__attribute__((visibility("hidden"))) void u3x_stream_put(void *w,uint64_t v,int bytes);
__attribute__((visibility("hidden"))) uint64_t u3x_stream_get(void *r,int bytes);
/* v7.151: part 12 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_invite_list(uintptr_t base,int32_t *ev,void *s);
/* v7.152: next batch, part 1 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_spotter(uintptr_t base,void *s,uint8_t *spotter);
__attribute__((visibility("hidden"))) void u3x_spot_clear(uintptr_t base,uint8_t *np);
__attribute__((visibility("hidden"))) uint8_t u3x_spot_flag(uintptr_t base,uint8_t *np);
__attribute__((visibility("hidden"))) void u3x_spot_read(uintptr_t base,uint8_t *np);
/* v7.153: next batch, part 2 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_lan_client_lost(uintptr_t base,const void *view,int kicked);
__attribute__((visibility("hidden"))) uint32_t u3x_lan_client_message(uintptr_t base,const void *view);
__attribute__((visibility("hidden"))) void u3x_lan_client_update(uintptr_t base,const void *view);
__attribute__((visibility("hidden"))) int u3x_coop_mods(uintptr_t base,int32_t *ev,void *s);
__attribute__((visibility("hidden"))) int64_t u3x_native_npc_fight(int32_t argc,uint64_t *argv,void *ctx);
/* v7.154: next batch, part 3 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_marker_ring(uintptr_t b,uint32_t scale,uint32_t p,uint32_t depth,uint32_t x,uint32_t y,const uint8_t *desc,const uint32_t *col);
__attribute__((visibility("hidden"))) int u3x_marker_ring_site(uintptr_t b,const uint64_t *r,int site);
__attribute__((visibility("hidden"))) void u3x_counter_ring(uintptr_t b,uint32_t scale,uint32_t p,uint32_t r1,uint32_t r2,uint32_t depth,uint32_t x,uint32_t y,const uint8_t *desc,const uint32_t *col);
__attribute__((visibility("hidden"))) int u3x_counter_ring_site(uintptr_t b,const uint64_t *r);
/* v7.155: next batch, part 4 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_scene_hunter(uintptr_t base,void *s,const uint8_t *p);
__attribute__((visibility("hidden"))) int u3x_scene_free(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_scene_character(uintptr_t scene);
__attribute__((visibility("hidden"))) int u3x_scene_busy(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_lobby_scene(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_lobby_scene_shutdown(uintptr_t base);
__attribute__((visibility("hidden"))) uint8_t *u3x_entry_by_id(uintptr_t base,int32_t id);
__attribute__((visibility("hidden"))) int32_t u3x_connection_state(uintptr_t base,int32_t id);
__attribute__((visibility("hidden"))) int u3x_session_host(const uint8_t *s);
__attribute__((visibility("hidden"))) void u3x_session_kick(uint8_t *s,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_members_check(uintptr_t base,int arg);
__attribute__((visibility("hidden"))) void u3x_players_check(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_connection_monitor(uintptr_t base,int arg);
/* v7.156: next batch, part 5 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_send_player_state(uintptr_t base,void *s,uint8_t *player,uint32_t mask);
__attribute__((visibility("hidden"))) uint32_t u3x_distance(const uint8_t *a,const uint8_t *b);
__attribute__((visibility("hidden"))) void u3x_replication(uintptr_t base,void *s,uint8_t *np,uint8_t *player);
__attribute__((visibility("hidden"))) void u3x_camera_spawn(uintptr_t base,uint8_t *own,uint64_t type,uint32_t fov,const void *locator,const uint8_t *target);
__attribute__((visibility("hidden"))) void u3x_camera_rerecord(uintptr_t base,uint8_t *own);
__attribute__((visibility("hidden"))) uint64_t u3x_camera_type(uintptr_t base,int fixed);
__attribute__((visibility("hidden"))) void u3x_camera_cinema_set(uint8_t *c,const void *locator);
/* v7.157: next batch, part 6 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_friend_add(uintptr_t base,const uint8_t *id,const uint8_t *presence);
__attribute__((visibility("hidden"))) void u3x_friend_refresh_one(uintptr_t base,uint8_t *e);
__attribute__((visibility("hidden"))) void u3x_friend_refresh(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_friend_list_thread(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_friend_init(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_presence_clear(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_friend_shutdown(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_presence_tick(uintptr_t base,void *s);
/* v7.158: next batch, part 7 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_weapon_definition(uintptr_t base,uint32_t w);
__attribute__((visibility("hidden"))) void u3x_booster_kill(uintptr_t base,void *s,uint8_t *knp,uint32_t flags,uint32_t w);
__attribute__((visibility("hidden"))) void u3x_weapon_boosters(uintptr_t base,void *s,uint8_t *S,uint8_t *knp);
__attribute__((visibility("hidden"))) void u3x_category_medals(uintptr_t base,void *s,uint8_t *S,uint8_t *knp,const uint8_t *info,int team_mode);
__attribute__((visibility("hidden"))) void u3x_three_of_each(uintptr_t base,void *s,uint8_t *S,uint8_t *knp);
/* v7.159: next batch, part 8 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_pinfo_send(uintptr_t base,uint8_t *msg);
__attribute__((visibility("hidden"))) int u3x_pinfo_serial(uintptr_t base,uint64_t *regs,int write);
__attribute__((visibility("hidden"))) void u3x_pinfo_process(uintptr_t base,const uint8_t *msg);
__attribute__((visibility("hidden"))) void u3x_np_taunt_want(uintptr_t base,uint8_t *np);
/* v7.160: next batch, part 9 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_emblem_team_player(uintptr_t b,int32_t team);
__attribute__((visibility("hidden"))) uint8_t *u3x_emblem_object_player(uintptr_t b,const uint8_t *obj);
__attribute__((visibility("hidden"))) int u3x_emblem_tag(uintptr_t b,const uint8_t *spawner,uint32_t sid);
__attribute__((visibility("hidden"))) int u3x_emblem_look(uintptr_t b,const uint64_t *regs);
/* v7.161: next batch, part 10 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) const char *u3x_friend_join(const char *a,const char *b);
__attribute__((visibility("hidden"))) void u3x_friend_party_suffix(uintptr_t base,void *s,char *buf,uint8_t size);
__attribute__((visibility("hidden"))) uint32_t u3x_friend_activity(uint8_t a);
__attribute__((visibility("hidden"))) void u3x_friend_icon(int32_t *ev,int32_t v);
__attribute__((visibility("hidden"))) int32_t u3x_friend_state_icon(uintptr_t base,uint8_t *e);
__attribute__((visibility("hidden"))) uint32_t u3x_page_tab_text(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_friend_list(uintptr_t base,int32_t *ev,void *s);
/* v7.162: next batch, part 11 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_spoiler_entry(uintptr_t base,void *s,int32_t row,int32_t *index);
__attribute__((visibility("hidden"))) int32_t u3x_spoiler_rows(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_spoiler_can_pick(uintptr_t base,void *s,uint8_t *p);
__attribute__((visibility("hidden"))) int u3x_spoiler_list(uintptr_t base,int32_t *ev,void *s);
/* v7.163: next batch, part 12 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_history_thread(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_players_met_add(uintptr_t base,void *s,const uint8_t *names,uint32_t n,int flag);
__attribute__((visibility("hidden"))) void u3x_players_met_fetch(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_match_players(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_recent_match(uintptr_t base,void *s);   /* v7.254 recent (u3x_fixes.cpp "v7.254 recent" block) */
__attribute__((visibility("hidden"))) void u3x_recent_tick(uintptr_t base,void *s);   /* players-met-2: in-match watch, a player new in the match is written too */
__attribute__((visibility("hidden"))) void u3x_lineup_tick(uintptr_t base);   /* lobby-frozen-players: G59 part 4, the line-up characters' idle */
__attribute__((visibility("hidden"))) void u3x_friend_events(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_presence_force(uintptr_t base);   /* v7.279: our presence again */
/* v7.164: next batch, part 13 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_h01_loaded(uintptr_t base,uint32_t sid);
__attribute__((visibility("hidden"))) uint32_t u3x_h01_hash(uintptr_t base,const char *n);
__attribute__((visibility("hidden"))) void u3x_h01_redress(uintptr_t base,uint8_t *cm);
__attribute__((visibility("hidden"))) void u3x_h01_tick(uintptr_t base,uint8_t *cm);
__attribute__((visibility("hidden"))) int u3x_h08_on(void);
__attribute__((visibility("hidden"))) int u3x_h08_handle_ok(const uint8_t *h);
__attribute__((visibility("hidden"))) void u3x_h08_kill(uintptr_t base,uint8_t *h);
__attribute__((visibility("hidden"))) void u3x_h08_one(uintptr_t base,uint8_t *p,int32_t team,uint32_t now,uint32_t *seen);
/* v7.165: next batch, part 14 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_sync_random(uint32_t *state);
__attribute__((visibility("hidden"))) int32_t u3x_net_clock(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_time_synced(uintptr_t base,int32_t offset);
__attribute__((visibility("hidden"))) int u3x_round_start(uintptr_t base,const uint64_t *r);
__attribute__((visibility("hidden"))) void u3x_time_sample(uintptr_t base,int32_t t0,int32_t th);
__attribute__((visibility("hidden"))) int u3x_jip_wait(uintptr_t base,uint64_t room,int start,void (*log)(uintptr_t,const char*));   /* v7.252 */
__attribute__((visibility("hidden"))) int u3x_sync_gate(uintptr_t base,const uint8_t *host_member);   /* v7.252 */
__attribute__((visibility("hidden"))) int u3x_jip2_md_skip(uintptr_t base,uint8_t *leader,uint64_t room);   /* v7.254 jip (A7 R13) */
__attribute__((visibility("hidden"))) int u3x_jip2_info_skip(uintptr_t base,const uint8_t *from);
/* v7.253 start (u3x_fixes.cpp, SPEC-custom-start A5): the PS3 Custom Game start sequence */
__attribute__((visibility("hidden"))) int u3x_start_hook(uintptr_t base,uint64_t *r);   /* kind 244 subs 28 / 29 */
__attribute__((visibility("hidden"))) int u3x_start_on(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_start_park(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_start_member_lobby(uintptr_t base);
__attribute__((visibility("hidden"))) uint64_t u3x_start_room(uintptr_t base,const uint8_t *md,uint64_t mark);
__attribute__((visibility("hidden"))) void u3x_start_joining(uintptr_t base,uint64_t room);
__attribute__((visibility("hidden"))) void u3x_ng_select(uintptr_t base,void *s);   /* v7.252 */
__attribute__((visibility("hidden"))) void u3x_v52_vox(uint32_t code,uint32_t result);   /* v7.252 */
__attribute__((visibility("hidden"))) int u3x_coop_vox(uintptr_t base,void *s,const uint64_t *r,void (*log)(uintptr_t,const char*));   /* v7.253 coop: kind 244 sub 30 */
__attribute__((visibility("hidden"))) void u3x_coop_tick(uintptr_t base,void *s,void (*log)(uintptr_t,const char*));   /* v7.253 coop: R10 */
/* v7.166: next batch, part 15 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_friend_header(uintptr_t base,int32_t *ev,void *s);
/* v7.167: next batch, part 16 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_rank_bits(const uint8_t *rec,uint32_t star_old);
__attribute__((visibility("hidden"))) void u3x_rank_tag(uintptr_t base,void *s,int32_t *ev,uint32_t v);
__attribute__((visibility("hidden"))) void *u3x_rank_back(uintptr_t base,void *s,uint32_t level);
__attribute__((visibility("hidden"))) void u3x_texture_sharp(void *t);
__attribute__((visibility("hidden"))) int u3x_rank_draw(uintptr_t base,void *s,const uint64_t *r);
/* v7.168: next batch, part 17 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_w03_ok(const void *p);
__attribute__((visibility("hidden"))) uint64_t u3x_gradient_texture(uintptr_t b);
__attribute__((visibility("hidden"))) void u3x_box_quad(uintptr_t b,uint64_t dc,uint64_t tex,const uint8_t *it,uint32_t x,uint32_t y,uint32_t argb);
__attribute__((visibility("hidden"))) int u3x_box_item(uintptr_t b,const uint64_t *r);
/* v7.169: next batch, part 18 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_kill_popup(uintptr_t base,void *s,uint8_t *np,uint8_t *attacker,const uint8_t *info,int32_t pts,uint32_t type,uint32_t dbl);
__attribute__((visibility("hidden"))) void u3x_add_score(uintptr_t base,void *s,uint8_t *S,uint8_t *np,int32_t pts);
__attribute__((visibility("hidden"))) void u3x_team_score(uintptr_t base,void *s,uint8_t *S,uint32_t team,int32_t pts);
__attribute__((visibility("hidden"))) void u3x_award(uintptr_t base,void *s,uint8_t *S,uint8_t *np,int32_t pts,uint32_t type,uint32_t flag);
__attribute__((visibility("hidden"))) int u3x_kr_34fc04(uintptr_t base);
__attribute__((visibility("hidden"))) int32_t u3x_kr_dc_int(uintptr_t base,uint32_t off);
__attribute__((visibility("hidden"))) int32_t u3x_kr_37c984(uintptr_t base);
__attribute__((visibility("hidden"))) int32_t u3x_kr_37c914(uintptr_t base);
__attribute__((visibility("hidden"))) int32_t u3x_kr_37c9f4(uintptr_t base);
__attribute__((visibility("hidden"))) int32_t u3x_kill_points(uintptr_t base,uint32_t fn,uint8_t *np);
__attribute__((visibility("hidden"))) int u3x_double_points(uintptr_t base,const uint8_t *np);
__attribute__((visibility("hidden"))) int u3x_kr_30ffa8(uintptr_t base,const uint8_t *np,int b);
__attribute__((visibility("hidden"))) int32_t u3x_ai_kill_points(uintptr_t base,uint32_t w,uint32_t id,uint8_t *knp,int b);
/* v7.170: next batch, part 19 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_entity_tag(const uint8_t *e,uint32_t tag,uint32_t fallback);
__attribute__((visibility("hidden"))) uint32_t u3x_hunter_count(uintptr_t base);
__attribute__((visibility("hidden"))) int32_t u3x_hunter_id(uintptr_t base,uint32_t i);
__attribute__((visibility("hidden"))) uint32_t u3x_hunter_index(uintptr_t base,int32_t id);
__attribute__((visibility("hidden"))) void u3x_send_spoiler(uintptr_t base,uint32_t code);
__attribute__((visibility("hidden"))) int u3x_spawner_occupied(uintptr_t base,void *s,int32_t id);
__attribute__((visibility("hidden"))) void u3x_camera_kill(uint8_t *p);
__attribute__((visibility("hidden"))) uint32_t u3x_pad_pressed(uintptr_t base,int32_t screen);
__attribute__((visibility("hidden"))) int u3x_coop_spectate(uintptr_t base,void *s,uint8_t *p,uint8_t *menu);
/* v7.171: next batch, part 20 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_lan_netinit(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_lan_tick(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_lan_shutdown(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_lan_find_party(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_lan_refresh(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_lan_reattach(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_lan_party_size(uintptr_t base);
__attribute__((visibility("hidden"))) const char *u3x_lan_row_name(uintptr_t base,int row);
__attribute__((visibility("hidden"))) int u3x_lan_rows(uintptr_t base);
/* v7.172: next batch, part 21 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_level_want_entry(uintptr_t base,uint32_t sid);
__attribute__((visibility("hidden"))) uint32_t u3x_level_state(uintptr_t base,void *s,uint32_t sid);
__attribute__((visibility("hidden"))) int u3x_actor_want(uintptr_t base,void *s,const char *name);
__attribute__((visibility("hidden"))) void u3x_title_unwant(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_net_init_levels(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_net_shutdown_levels(uintptr_t base,void *s);
/* v7.173: next batch, part 22 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint64_t u3x_call8(uintptr_t fn,uint32_t f0,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5,uint64_t s0,uint64_t s1);
__attribute__((visibility("hidden"))) uint8_t *u3x_stat_icon(uintptr_t base,void *s,uint32_t stat,uint32_t m);
__attribute__((visibility("hidden"))) uint8_t *u3x_hat_icon(uintptr_t base,void *s,uint8_t *np,int32_t i);
__attribute__((visibility("hidden"))) void u3x_hat_icon_count(uintptr_t base,void *s,const uint64_t *regs);
__attribute__((visibility("hidden"))) void u3x_hat_icon_draw(uintptr_t base,void *s,const uint64_t *regs);
/* v7.174: next batch, part 23 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) const char *u3x_ms_text(uintptr_t base,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_ms_len(const char *a);
__attribute__((visibility("hidden"))) int u3x_ms_hud(uintptr_t base,int user,const char *txt,uint32_t type,int32_t level,const uint32_t *ic);
__attribute__((visibility("hidden"))) void u3x_mission_done(uintptr_t base,const uint8_t *trk,const int32_t *def);
__attribute__((visibility("hidden"))) void u3x_render_defaults(uintptr_t base);
/* v7.175: next batch, part 24 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_float_equal(uint32_t a,uint32_t b);
__attribute__((visibility("hidden"))) uint64_t u3x_call_float_arg(uintptr_t fn,uint32_t f0,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3);
__attribute__((visibility("hidden"))) void u3x_bits_init(void *r,uint8_t *buf,uint32_t nbytes);
__attribute__((visibility("hidden"))) uint32_t u3x_bits_read(void *r,uint32_t n);
__attribute__((visibility("hidden"))) void u3x_bits_frame(uintptr_t base,void *r,uint8_t *f);
__attribute__((visibility("hidden"))) void u3x_bits_vector(uintptr_t base,void *r,uint8_t *v);
__attribute__((visibility("hidden"))) void u3x_frame_fresh(uint8_t *f);
__attribute__((visibility("hidden"))) uint8_t *u3x_art_group_sid(uintptr_t base,uint32_t sid);
__attribute__((visibility("hidden"))) uint8_t *u3x_anim_by_index(uint8_t *g,int32_t i);
__attribute__((visibility("hidden"))) uint8_t *u3x_anim_by_sid(uint8_t *g,uint32_t sid);
__attribute__((visibility("hidden"))) uint8_t *u3x_net_art_group(uintptr_t base,uint32_t row,uint32_t col);
__attribute__((visibility("hidden"))) uint8_t *u3x_stream_record(uintptr_t base,uint32_t id);
__attribute__((visibility("hidden"))) int32_t u3x_generator_skeleton(uint8_t *g);
__attribute__((visibility("hidden"))) int32_t u3x_generator_pick(uintptr_t base,uint8_t *g,uint32_t *blend);
/* v7.176: next batch, part 25 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_party_leader(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_party_lock(uintptr_t base,int v);
__attribute__((visibility("hidden"))) int u3x_split_screen(uintptr_t base);
__attribute__((visibility("hidden"))) uint32_t u3x_popup_id(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_send_player_info(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_page_show(uintptr_t base,void *s,uint32_t page,int a);
__attribute__((visibility("hidden"))) void u3x_page_push(uintptr_t base,void *s,uint32_t page);   /* v7.301 */
__attribute__((visibility("hidden"))) void u3x_jip2_page_close(uintptr_t base);   /* v7.301 */
__attribute__((visibility("hidden"))) void u3x_content_notice(uintptr_t base,void *s,uint32_t pack,uint32_t dc,uint32_t bit,uint32_t txt,int items);
__attribute__((visibility("hidden"))) void u3x_multiplayer_page(uintptr_t base,void *s,int32_t *ev);
/* v7.177: next batch, part 26 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int32_t u3x_cin_icon_index(uintptr_t base,uint32_t id,int which);
__attribute__((visibility("hidden"))) void u3x_cin_image(int32_t *ev,int32_t type,void *ptr,int32_t a4,int32_t a5,int32_t a6,int32_t a7);
__attribute__((visibility("hidden"))) uint8_t *u3x_cin_netgame(void *s,int idx);
__attribute__((visibility("hidden"))) int u3x_cinema_rows(uintptr_t base,int32_t *ev,void *s);
/* v7.178: next batch, part 27 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_online_failed(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_play_online(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_lan_chosen(void);
__attribute__((visibility("hidden"))) int u3x_signin_wait(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_online_netinit(uintptr_t base,void *s);
/* v7.179: next batch, part 28 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_emblem_players(uintptr_t b,void *s);
__attribute__((visibility("hidden"))) void u3x_emblem_editor(uintptr_t b,void *s);
__attribute__((visibility("hidden"))) void u3x_emblem_update(uintptr_t b,void *s);
__attribute__((visibility("hidden"))) void u3x_emblem_sweep(uintptr_t b);
__attribute__((visibility("hidden"))) void u3x_emblem_tick(uintptr_t b,void *s);
__attribute__((visibility("hidden"))) int u3x_emblem_netinit(uintptr_t b,void *s);
__attribute__((visibility("hidden"))) void u3x_emblem_shutdown(uintptr_t b);
/* v7.180: third split, part 1 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int64_t u3x_gt_vcall(void *sub,int slot,void *a,void *b);
__attribute__((visibility("hidden"))) void u3x_gt_header(const uint8_t *sub,void *b,uint32_t flag);
__attribute__((visibility("hidden"))) void u3x_gt_base_write(uintptr_t base,uint8_t *sub,void *b);
__attribute__((visibility("hidden"))) int u3x_gt_base_header(uintptr_t base,uint8_t *sub,void *b);
__attribute__((visibility("hidden"))) int u3x_gt_base_read(uintptr_t base,uint8_t *sub,void *b);
__attribute__((visibility("hidden"))) void u3x_gt_drop_expired(uintptr_t base,uint8_t *sub);
__attribute__((visibility("hidden"))) int u3x_gt_has_data(uintptr_t base,uint8_t *sub);
/* v7.181: third split, part 2 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_late_join_fade(uintptr_t base,void *s,const uint8_t *p);
__attribute__((visibility("hidden"))) void u3x_respawn_tick(uintptr_t base,void *s,uint8_t *p,int idx);
/* v7.182: third split, part 3 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_m04_map(void *s,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_m04_info(void *s,uint8_t *info,uint32_t type,const uint8_t *rec,int32_t n,uint8_t *hi);
__attribute__((visibility("hidden"))) void u3x_m04_refresh(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int32_t u3x_m04_rec(const uint8_t *t,uint32_t k,uint32_t j,uint32_t i);
__attribute__((visibility("hidden"))) uint32_t u3x_m04_cur_type(const uint8_t *t,const uint8_t *ng,int32_t cur);
__attribute__((visibility("hidden"))) uint32_t u3x_m04_cur_map(const uint8_t *t,uint32_t k,int32_t cur);
__attribute__((visibility("hidden"))) void u3x_m04_select_var(uintptr_t base,void *s,int32_t v);
__attribute__((visibility("hidden"))) uint32_t u3x_m04_var_value(uintptr_t base,int solo);
/* ===== r2 prototypes (G41-G52, G61, S06): reimpl2 entries of u3x_fixes.cpp that the C wrappers call ===== */
__attribute__((visibility("hidden"))) uint8_t *u3x_art_group_name(uintptr_t base,const char *name);
__attribute__((visibility("hidden"))) int u3x_cam_fixed(uintptr_t base,void *s,uint8_t *p,int32_t idx);
__attribute__((visibility("hidden"))) void u3x_ci_icon(uint64_t *r,uint32_t *diag);
__attribute__((visibility("hidden"))) void u3x_e01_hud(uintptr_t base,void *s,uint32_t *diag);
__attribute__((visibility("hidden"))) void u3x_grapple_icon(uintptr_t b,const uint8_t *el,const uint8_t *mod,uint32_t x,uint32_t y,uint32_t *diag,void (*seen)(uintptr_t,const uint8_t*,uint32_t,uint64_t),void (*drawn)(uintptr_t,uint32_t,uint32_t));
__attribute__((visibility("hidden"))) int u3x_hero_kind(uintptr_t base,void *s,uint64_t *r,uint32_t *w09,uint32_t *w11);
__attribute__((visibility("hidden"))) void u3x_hud_alias_names(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_hudnet_ring(uintptr_t b,const uint64_t *r,void (*grapple)(uintptr_t,const uint8_t*,const uint8_t*,uint32_t,uint32_t),void (*log)(uintptr_t,const char*));
__attribute__((visibility("hidden"))) int u3x_item_layout(uintptr_t base,void *s,uint64_t *r);
__attribute__((visibility("hidden"))) void u3x_k47_hud(uintptr_t base,void *s,uint32_t *diag);
__attribute__((visibility("hidden"))) int u3x_kr_30feec(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_kr_friendly(uintptr_t base,const uint8_t *a,const uint8_t *b);
__attribute__((visibility("hidden"))) uint8_t *u3x_kr_np_by_id(uintptr_t base,uint32_t id);
__attribute__((visibility("hidden"))) uint8_t *u3x_kr_prec(uint8_t *S,const uint8_t *np);
__attribute__((visibility("hidden"))) void u3x_kr_prof_add(uintptr_t base,const uint8_t *np,uint32_t n,uint32_t amount);
__attribute__((visibility("hidden"))) uint32_t u3x_kr_sid_cat(uintptr_t base,uint32_t h,const char *text);
__attribute__((visibility("hidden"))) void u3x_kr_stat(uintptr_t base,void *s,uint32_t id,uint32_t amount,uint8_t *np);
__attribute__((visibility("hidden"))) int u3x_link_timeout(uintptr_t base,uint8_t *e,int32_t *kick_at);
__attribute__((visibility("hidden"))) void u3x_net_local_players_tick(uintptr_t base,uint8_t *mgr,void *s,int variant);
__attribute__((visibility("hidden"))) void u3x_player_net_fill(uintptr_t base,uint8_t *player);
__attribute__((visibility("hidden"))) void u3x_rank_popup_tick(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_grenade_tri(uintptr_t base);   /* v7.287 r2 S06 4.26 */
__attribute__((visibility("hidden"))) uint32_t u3x_weapon_fixed_id(uintptr_t base,uint32_t index);
__attribute__((visibility("hidden"))) uint32_t u3x_weapon_item(uintptr_t base,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_weapons_fill(uintptr_t base,uint8_t *msg,uint8_t *pl);
__attribute__((visibility("hidden"))) void u3x_x53_levels(uintptr_t base);
/* ===== end of r2 prototypes (G41-G52, G61, S06) ===== */
/* r2 (G53-G60, S07-S09): the reimpl2 entries the C part calls (u3x_fixes.cpp, r2 groups) */
__attribute__((visibility("hidden"))) int u3x_booster_skip(uintptr_t base,void *s,uint64_t *regs);
__attribute__((visibility("hidden"))) void u3x_hat_mods(uintptr_t base,void *s,uint8_t *np);
__attribute__((visibility("hidden"))) void u3x_taunt_want(uintptr_t base,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_taunt_start_record(uintptr_t base,uint8_t *controller);
__attribute__((visibility("hidden"))) void u3x_match_taunt_wants(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_sincos_bind(uintptr_t b);
__attribute__((visibility("hidden"))) uint64_t u3x_emblem_default_record(uintptr_t b);
__attribute__((visibility("hidden"))) void u3x_part_modules_tick(uintptr_t base);
__attribute__((visibility("hidden"))) uint8_t *u3x_player_profile(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_emblem_ready(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_limit_source(uintptr_t base,int32_t *ev,void *s);
__attribute__((visibility("hidden"))) int u3x_players_met_source(uintptr_t base,int32_t *ev,void *s);
__attribute__((visibility("hidden"))) void u3x_melee_restore(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_solo_patch_tick(uintptr_t base,const uint8_t *s,void (*log)(uintptr_t,const char*));
__attribute__((visibility("hidden"))) int u3x_hk21_load(uint64_t *r);
__attribute__((visibility("hidden"))) int u3x_k25_fill(uint64_t *r);
__attribute__((visibility("hidden"))) int u3x_k40_deftex(uint64_t *r);
__attribute__((visibility("hidden"))) void u3x_skin_material_apply(uintptr_t base,uint8_t *o);
__attribute__((visibility("hidden"))) void u3x_stream_assert(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_invite_blob_swap(uint8_t *blob);
__attribute__((visibility("hidden"))) uint32_t u3x_session_member_count(const uint8_t *session);
__attribute__((visibility("hidden"))) uint32_t u3x_menu_user(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_splitscreen_row(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_net_state_set(uintptr_t base,uint32_t state);
__attribute__((visibility("hidden"))) int u3x_net_deadline_due(uintptr_t base);
__attribute__((visibility("hidden"))) uint32_t u3x_kr_statw(uintptr_t base,uint32_t index);
/* r2 private groups (G15, G16, S05, S10): their entries live in the private u3x_private.cpp; the C part calls these */
__attribute__((visibility("hidden"))) int u3x_server_table(const uint8_t *file,uint32_t size,char *hosts,uint32_t *ports,char *invite_host,uint32_t *invite_port);
__attribute__((visibility("hidden"))) int u3x_hello(void *m,uint64_t f,const char *name);
__attribute__((visibility("hidden"))) int u3x_xchg(void *m,uint64_t f,const uint8_t *d,uint32_t n,uint8_t *o,uint32_t cap);
__attribute__((visibility("hidden"))) uint32_t u3h_default_port(int which);
__attribute__((visibility("hidden"))) int u3x_invite_exchange(void *m,const char *host,uint32_t port,const char *line,uint32_t line_length,uint8_t *buf,uint64_t slot,uint32_t sent);
__attribute__((visibility("hidden"))) void u3x_mp_profile_start(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_mp_page_event(uintptr_t base,void *s,const int32_t *ev);
__attribute__((visibility("hidden"))) void u3x_mp_match_saved(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_join_locked(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_join_answer(uintptr_t base,const uint8_t *id,uint64_t party,uint8_t flag);
__attribute__((visibility("hidden"))) uint64_t u3x_join_party_reply(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_join_can_accept(uint8_t *ps,uint32_t state);
__attribute__((visibility("hidden"))) int u3x_join_host_answer(uintptr_t base,const uint8_t *id,const uint8_t *d,int32_t n);
__attribute__((visibility("hidden"))) uint8_t *u3x_jip_slot_player(uintptr_t base,uint32_t handle);
__attribute__((visibility("hidden"))) void u3x_cm_fill(uintptr_t base,const char *name,uint32_t ip,uint32_t port,uint32_t handle);
__attribute__((visibility("hidden"))) void u3x_record_swap(uint8_t *d,const uint8_t *s);
__attribute__((visibility("hidden"))) void u3x_np_message_swap(uint32_t type,uint8_t *d,uint32_t n);
__attribute__((visibility("hidden"))) void u3x_presence_swap(uint8_t *d);
__attribute__((visibility("hidden"))) void u3x_ox_fetch(void *m,uint32_t ip);
__attribute__((visibility("hidden"))) uint32_t u3x_report_line(char *line,const char *me,const char *who,const char *why);
__attribute__((visibility("hidden"))) uint32_t u3x_heartbeat_line(char *line,const char *me,int matchmaking);
__attribute__((visibility("hidden"))) void u3x_svc_rc_tick(void *m,uint32_t matchmaking);   /* v7.254 svc (private C++) */
__attribute__((visibility("hidden"))) int u3x_svc_play_gate(uintptr_t base,void *s);   /* v7.254 svc */
__attribute__((visibility("hidden"))) int32_t u3x_svc_ban_notice(uintptr_t base,int32_t *arg);
__attribute__((visibility("hidden"))) void u3x_svc_report_wait(uintptr_t base);   /* v7.254 svc hooks (builder sub 37) */
__attribute__((visibility("hidden"))) int u3x_svc_hook(uintptr_t base,uint64_t *r);
__attribute__((visibility("hidden"))) uint32_t u3x_lbs_get_line(char *line,uint32_t board,const char *names,uint32_t n);
__attribute__((visibility("hidden"))) uint32_t u3x_lbs_range_line(char *line,uint32_t board,uint32_t first,uint32_t last);
__attribute__((visibility("hidden"))) uint32_t u3x_lbs_update_line(char *line,uint32_t board,const char *name,int64_t score,const uint8_t *blob64);
__attribute__((visibility("hidden"))) int32_t u3x_lbs_exchange(void *m,const char *line,const uint32_t *length,const uint32_t *kind,uint8_t *const *rows,uint8_t *const *blobs,const uint32_t *max,uint32_t *count);
__attribute__((visibility("hidden"))) void u3x_pf_fetch(void *m,uint32_t ip);
__attribute__((visibility("hidden"))) int u3x_key_family_ok(uint32_t key);
__attribute__((visibility("hidden"))) int u3x_key_ok(uintptr_t base,uint32_t key);
__attribute__((visibility("hidden"))) uint32_t u3h_key_family(int which);   /* private: 0 = retail, 1 = beta / demo family (bits 8..31) */
__attribute__((visibility("hidden"))) uint8_t *u3x_fr_pdata(uintptr_t base,uint8_t *e);
/* ===== r2 prototypes (merge-prep p3: G30-G40, S01-S03): the reimpl2 entries the C part calls ===== */
__attribute__((visibility("hidden"))) int u3x_lobby_buttons(uintptr_t base,int32_t *ev,void *s);   /* G31 */
__attribute__((visibility("hidden"))) void u3x_set_icon(uintptr_t base,int32_t *ev,uint32_t id);   /* G31 */
__attribute__((visibility("hidden"))) uint32_t u3x_lobby_menu_rows(uintptr_t base,int online,int coop,uint32_t *out);   /* G31 */
__attribute__((visibility("hidden"))) void u3x_mp_quit(uintptr_t base,void *s);   /* G32 */
__attribute__((visibility("hidden"))) int u3x_prompt_value(uintptr_t base,uint64_t *ev,int kind,void *s);   /* G33 */
__attribute__((visibility("hidden"))) void u3x_report_popup(uintptr_t base,void *s);   /* G34 */
__attribute__((visibility("hidden"))) void u3x_net_shutdown_parts(uintptr_t base,void *s);   /* G39 */
__attribute__((visibility("hidden"))) void u3x_netinit_services(uintptr_t base,void *s);   /* G39 */
__attribute__((visibility("hidden"))) uint8_t *u3x_actor_want_entry(uintptr_t base,uint32_t sid);   /* S02 */
__attribute__((visibility("hidden"))) void u3x_proto_keep(uintptr_t base,void *s);   /* S02 */
__attribute__((visibility("hidden"))) void u3x_proto_drop(uintptr_t base);   /* S02 */
__attribute__((visibility("hidden"))) void u3x_multi_all_actors_keep(uintptr_t base,void *s);   /* S02 */
__attribute__((visibility("hidden"))) void u3x_multi_all_actors_drop(uintptr_t base);   /* S02 */
__attribute__((visibility("hidden"))) void u3x_multi_all_level_keep(uintptr_t base,void *s);   /* S02 */
__attribute__((visibility("hidden"))) void u3x_multi_all_level_drop(uintptr_t base);   /* S02 */
__attribute__((visibility("hidden"))) void u3x_shade_anim_want(uintptr_t base,void *s);   /* S02 */
__attribute__((visibility("hidden"))) void u3x_match_emblem_setup(uintptr_t base,void *s);   /* S02 */
__attribute__((visibility("hidden"))) int u3x_retag_page(uint8_t *page,uint32_t count,int opts);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_retag_party(uint8_t *page);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_retag_lobby_box(uint8_t *page,int off);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_retag_page_source(uint8_t *page);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_retag_treasure_list(uint8_t *page);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_retag_cinema_page(uint8_t *page);   /* S03 */
__attribute__((visibility("hidden"))) int u3x_native_gate_closed(uintptr_t base,int32_t *event);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_ctc_r2(uintptr_t base,void *s,int32_t op,int32_t before);   /* custom-team-change */
__attribute__((visibility("hidden"))) void u3x_ctr_text(uintptr_t base,void *s,const int32_t *event,int ran);   /* custom-team-r2 */
__attribute__((visibility("hidden"))) int u3x_rpm_source(uintptr_t base,int32_t *event,void *s,uint8_t *eu_row);   /* S03 */
__attribute__((visibility("hidden"))) int u3x_k04_blank(uintptr_t base,uint8_t *row);   /* S03 */
__attribute__((visibility("hidden"))) int u3x_register_lobby_click(uintptr_t base);   /* S03 */
__attribute__((visibility("hidden"))) int u3x_stage_unwant(uintptr_t base,uint32_t sid);   /* S03 */
__attribute__((visibility("hidden"))) uint32_t u3x_stage_wont_fit(uintptr_t base,uint8_t *level);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_stage_guard(uintptr_t base,void *s);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_match_stage_cleanup(uintptr_t base,void *s,void *find,void *show);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_e03_side(uintptr_t base,void *s);   /* S03 */
__attribute__((visibility("hidden"))) const char *u3x_lg01_slot0(uintptr_t base,const uint8_t *desc);   /* S03 */
__attribute__((visibility("hidden"))) void u3x_cg_commit_selection(uintptr_t base,void *s);   /* S03 */
__attribute__((visibility("hidden"))) int u3x_latejoin_closed(uintptr_t base,void *s,uint64_t *r);   /* G35 */
__attribute__((visibility("hidden"))) void u3x_elim_wait_set(uintptr_t base);   /* G35 */
__attribute__((visibility("hidden"))) int u3x_elim_round_end_hold(uintptr_t base,uint64_t *r);   /* G35 */
__attribute__((visibility("hidden"))) void u3x_elim_wait_text(uintptr_t base);   /* G35 */
__attribute__((visibility("hidden"))) int u3x_gaps_elim_hold(uintptr_t base,uint64_t *r);   /* v7.254 open O2 */
__attribute__((visibility("hidden"))) void u3x_gaps_elim_text(uintptr_t base);   /* v7.254 open O2 */
__attribute__((visibility("hidden"))) int u3x_m03_startmatch(uintptr_t base,void *s);   /* G36 */
__attribute__((visibility("hidden"))) int u3x_onb_startmatch(uintptr_t base,void *s);   /* G36 */
__attribute__((visibility("hidden"))) int u3x_n04_close(uintptr_t base,void *s);   /* G36 */
__attribute__((visibility("hidden"))) int u3x_onm_players(uintptr_t base,int32_t *ev,void *s,const char *self_name);   /* G36 */
__attribute__((visibility("hidden"))) int u3x_n09_open(uintptr_t base,void *s);   /* G36 */
__attribute__((visibility("hidden"))) int u3x_n27_crush_locked(uintptr_t base);   /* G36 */
__attribute__((visibility("hidden"))) int u3x_n09_tick(uintptr_t base,uint32_t now);   /* G36 */
__attribute__((visibility("hidden"))) void u3x_mm_ev6(uintptr_t base,uint32_t fn,uint32_t page);   /* G36 */
__attribute__((visibility("hidden"))) void u3x_mm_start_tick(uintptr_t base,void *s);   /* G36 */
__attribute__((visibility("hidden"))) uint8_t *u3x_custom_map(uintptr_t base,void *s,int32_t *gametype);   /* G38 */
__attribute__((visibility("hidden"))) int u3x_custom_load_source(uintptr_t base,int32_t *ev,void *s);   /* G38 */
__attribute__((visibility("hidden"))) int u3x_pause_info_source(uintptr_t base,int32_t *ev,void *s);   /* G38 */
__attribute__((visibility("hidden"))) int u3x_last_game_source(uintptr_t base,int32_t *ev,void *s);   /* G38 */
__attribute__((visibility("hidden"))) void u3x_k04_retag(uint8_t *page,uint32_t *counters);   /* G38 */
__attribute__((visibility("hidden"))) int u3x_k_time_source(uintptr_t base,int32_t *ev,void *s,uint32_t *counters);   /* G38 */
__attribute__((visibility("hidden"))) int u3x_eu_source(uintptr_t base,int32_t *ev,void *s);   /* G38 */
__attribute__((visibility("hidden"))) int u3x_m02_catch(uintptr_t base,void *s,uint32_t id);   /* S01 */
__attribute__((visibility("hidden"))) void u3x_m03_tick(uintptr_t base,void *s);   /* S01 */
__attribute__((visibility("hidden"))) void u3x_m05_tick(uintptr_t base,void *s,uint32_t now,uint32_t dt);   /* S01 */
__attribute__((visibility("hidden"))) void u3x_onm_tick(uintptr_t base,void *s);   /* S01 */
__attribute__((visibility("hidden"))) void u3x_onm_fail(uintptr_t base);   /* S01 */
/* ===== end r2 prototypes (p3) ===== */
/* ===== contributor prototypes: the other contributor's u3x_ prototypes go between this line and the end line ===== */
__attribute__((visibility("hidden"))) int u3x_has_eff(uint8_t *c,uint32_t sid);
__attribute__((visibility("hidden"))) uint8_t *u3x_char_np(uintptr_t base,uint8_t *c);
__attribute__((visibility("hidden"))) uint32_t u3x_player_fill(uintptr_t base,void *s,uint8_t *msg,uint8_t *pl);
__attribute__((visibility("hidden"))) void u3x_bsw(uint8_t *bs,uint32_t val,uint32_t n);
__attribute__((visibility("hidden"))) uint32_t u3x_fabs(uint32_t f);
__attribute__((visibility("hidden"))) void u3x_bsw_vec(uint8_t *bs,const uint32_t *v);
__attribute__((visibility("hidden"))) void u3x_bsw_frame(uintptr_t base,uint8_t *bs,uint8_t *f);
__attribute__((visibility("hidden"))) void u3x_q_mul(uint32_t *o,const uint32_t *a,const uint32_t *b);
__attribute__((visibility("hidden"))) void u3x_q_rot(uint32_t *o,const uint32_t *q,const uint32_t *v);
__attribute__((visibility("hidden"))) void u3x_loc_mul(uint32_t *o,const uint32_t *a,const uint32_t *b);
__attribute__((visibility("hidden"))) void u3x_loc_rel(uint32_t *o,const uint32_t *a,const uint32_t *b);
__attribute__((visibility("hidden"))) void u3x_bf_world(uintptr_t base,uint8_t *f,uint32_t *o);
__attribute__((visibility("hidden"))) uint8_t *u3x_bind_root(uintptr_t base,uint8_t *obj);
__attribute__((visibility("hidden"))) uint64_t u3x_ev_query(uintptr_t base,uint32_t sid,uint8_t *obj);
__attribute__((visibility("hidden"))) uint8_t *u3x_np_by_id(uintptr_t base,uint32_t id);
__attribute__((visibility("hidden"))) int32_t u3x_tab_find(uint8_t *t,uint32_t key);
__attribute__((visibility("hidden"))) uint8_t *u3x_art_tab(uint8_t *g);
__attribute__((visibility("hidden"))) uint32_t u3x_sid(uintptr_t base,const char *s);
__attribute__((visibility("hidden"))) int u3x_anim_lookup(uintptr_t base,uint32_t *tab,int32_t *idx,uint32_t id,uint8_t *anim,uint8_t **tabs);
__attribute__((visibility("hidden"))) uint8_t *u3x_stream_root(uintptr_t base,uint8_t *x,uint32_t *phase);
__attribute__((visibility("hidden"))) uint32_t u3x_anim_pack_checked(uintptr_t base,uint8_t *msg,uint8_t *bs,uint8_t *actor,uint8_t **tabs,int32_t p5,int32_t p6,uint8_t **buf);   /* v7.236 C++: a snapshot over 255 bytes is sent empty */
__attribute__((visibility("hidden"))) uint32_t u3x_anim_pack_body(uintptr_t base,uint8_t *msg,uint8_t *bs,uint8_t *actor,uint8_t **tabs,int32_t p5,int32_t p6,uint8_t **buf);
__attribute__((visibility("hidden"))) uint8_t *u3x_s16_char(uintptr_t base,uint8_t *cm);
__attribute__((visibility("hidden"))) int u3x_s17_apply(uintptr_t base,uint8_t *cm,int own_kill);
__attribute__((visibility("hidden"))) int u3x_s16_refresh(uintptr_t base,uint64_t *r);
__attribute__((visibility("hidden"))) int u3x_s17_page(uint32_t pg);
__attribute__((visibility("hidden"))) void u3x_s16_tick(uintptr_t base);
__attribute__((visibility("hidden"))) void *u3x_medal_list(void *s);
__attribute__((visibility("hidden"))) uint8_t *u3x_medal_record(void *s,uint32_t i);
__attribute__((visibility("hidden"))) uint32_t u3x_w04_tab(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_medal_build(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_medals_source(uintptr_t base,int32_t *event,void *s);
__attribute__((visibility("hidden"))) uint64_t u3x_fi_rec_seen(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_fi_refresh(uintptr_t base,void *s,int32_t notify);
__attribute__((visibility("hidden"))) uint32_t u3x_fi_row_why(uintptr_t base,const uint8_t *b,uint64_t now);
__attribute__((visibility("hidden"))) int u3x_fi_is_friend(uintptr_t base,const uint8_t *nm20);
__attribute__((visibility("hidden"))) void u3x_fi_finish(uintptr_t base,void *s,int32_t rows);
__attribute__((visibility("hidden"))) void u3x_fi_delete(uintptr_t base,int32_t i);
__attribute__((visibility("hidden"))) void u3x_fi_delete_done(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_fi_mark_seen(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_fi_tick(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_fi_send(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_retag_mm_vote(uint8_t *page);
__attribute__((visibility("hidden"))) void u3x_retag_load_box(uint8_t *page);   /* v7.276: match loading page start box */
__attribute__((visibility("hidden"))) int u3x_load_box_source(uintptr_t base,int32_t *ev,void *s);   /* v7.276 */
__attribute__((visibility("hidden"))) uint8_t *u3x_mmv_netgame(void *s,int16_t i);
__attribute__((visibility("hidden"))) uint8_t *u3x_mmv_playlist(void *s,uint32_t id);
__attribute__((visibility("hidden"))) const uint8_t *u3x_mmv_rule(void *s,int32_t i);
__attribute__((visibility("hidden"))) int u3x_mmv_coop(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) const char *u3x_mmv_diff(uintptr_t base,void *s,uint32_t n);
__attribute__((visibility("hidden"))) int u3x_mmv_source(uintptr_t base,int32_t *ev,void *s);
__attribute__((visibility("hidden"))) int u3x_popup_timed(uintptr_t base,void *s,uint32_t text,int seconds,uint32_t ok,uint32_t cancel);
__attribute__((visibility("hidden"))) int u3x_start_checks(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_start_game(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_start_prepare(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_start_game_now(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_k29_eok(const void *p);
__attribute__((visibility("hidden"))) int u3x_k23_callees(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_k23_rep(uintptr_t base,uint8_t *pad,uint32_t m);
__attribute__((visibility("hidden"))) void u3x_k23_action(uintptr_t base,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_k23_update(uintptr_t base,uint8_t *el);
__attribute__((visibility("hidden"))) int u3x_k23_hud(uintptr_t base,uint64_t *r);
__attribute__((visibility("hidden"))) uint8_t *u3x_fj_member(uint8_t *ps,const uint8_t *name);
__attribute__((visibility("hidden"))) void u3x_fj_fail(uintptr_t base,void *s,const char *why);
__attribute__((visibility("hidden"))) void u3x_pj_line(uintptr_t base,const char *what);
__attribute__((visibility("hidden"))) void u3x_pj_accept(uintptr_t base,uint64_t id,int flag);
__attribute__((visibility("hidden"))) void u3x_pj_giveup(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_pj_tick(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_fj_cb(uintptr_t base,void *s,int32_t *ev);
__attribute__((visibility("hidden"))) void u3x_onb_member_link(uintptr_t base,uint8_t *ss,const char *name);
__attribute__((visibility("hidden"))) void u3x_onb_peer_begin(uintptr_t base,uint8_t *ss);
__attribute__((visibility("hidden"))) void u3x_onb_info(void *in,const uint8_t *r);
__attribute__((visibility("hidden"))) uint32_t u3x_onb_msg_in(void *be);
__attribute__((visibility("hidden"))) int64_t u3x_onb_s1(void *be);
__attribute__((visibility("hidden"))) int u3x_lso_note(uint32_t type);   /* launcher sign-out (lso), C++ */
__attribute__((visibility("hidden"))) int u3x_lso_active(void);
__attribute__((visibility("hidden"))) int u3x_lso_retry(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_lso_take(const uint8_t *p,uint32_t n);   /* v7.312: the launcher's reason */
__attribute__((visibility("hidden"))) const char *u3x_lso_status(void);
__attribute__((visibility("hidden"))) int64_t u3x_onb_s_nop(void);
__attribute__((visibility("hidden"))) void u3x_onb_vtable(void);
__attribute__((visibility("hidden"))) int u3x_handle_obj_valid(uint8_t *h);
__attribute__((visibility("hidden"))) uint8_t *u3x_handle_obj(uint8_t *h);
__attribute__((visibility("hidden"))) int32_t u3x_net_now(uintptr_t base);
__attribute__((visibility("hidden"))) int32_t u3x_loc_now(uintptr_t base);
__attribute__((visibility("hidden"))) uint8_t *u3x_netgame_cur(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int32_t u3x_netgame_type(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_net_coop_mode(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_net_late_joining(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_np_has_effect(void *s,uint8_t *p,uint32_t h);
__attribute__((visibility("hidden"))) int u3x_np_alive(void *s,uint8_t *p);
__attribute__((visibility("hidden"))) uint8_t *u3x_screen_player(uintptr_t base,uint8_t *p);
__attribute__((visibility("hidden"))) uint32_t u3x_respawn_delay_bits(void *s,uint8_t *p);
__attribute__((visibility("hidden"))) int64_t u3x_f_ticks(uint32_t f,int64_t half);
__attribute__((visibility("hidden"))) int u3x_f_positive(uint32_t f);
__attribute__((visibility("hidden"))) void *u3x_dc_type_object(uintptr_t base,uint32_t key);
__attribute__((visibility("hidden"))) int u3x_default_spawner_exists(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_spawn_locator(uintptr_t base,void *s,uint8_t *p,void *loc,uint32_t spawner,uint32_t index);
__attribute__((visibility("hidden"))) void u3x_spawn_fade(uintptr_t base,void *s,uint8_t *p,int on);
__attribute__((visibility("hidden"))) void u3x_spawn_region_request(uintptr_t base,void *s,uint8_t *p,uint32_t spawner);
__attribute__((visibility("hidden"))) int u3x_spawn_levels_ready(uintptr_t base,void *s,uint32_t spawner);
__attribute__((visibility("hidden"))) uint64_t u3x_k26_call(void *c);
__attribute__((visibility("hidden"))) uint64_t u3x_k26_f2d(uint32_t f);
__attribute__((visibility("hidden"))) uint32_t u3x_k26_fsel(uint32_t a,uint32_t b,uint32_t c);
__attribute__((visibility("hidden"))) uint32_t u3x_k26_rd(const void *p);
__attribute__((visibility("hidden"))) void u3x_k26_c4(uint32_t *o,uint32_t a,uint32_t b,uint32_t c,uint32_t d);
__attribute__((visibility("hidden"))) uint32_t u3x_k26_col(const uint32_t c[4]);
__attribute__((visibility("hidden"))) void u3x_k26_tp(uint32_t *P);
__attribute__((visibility("hidden"))) void u3x_k26_text(uintptr_t b,uint32_t *P,const char *s);
__attribute__((visibility("hidden"))) const char *u3x_k26_str(uintptr_t b,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_k26_sprite(uintptr_t b,uint64_t idq,uint32_t idx,const uint32_t col[4],uint32_t x,uint32_t y,uint32_t w,uint32_t h,uint32_t ctr,uint32_t ha);
__attribute__((visibility("hidden"))) uint64_t u3x_k26_tex(uintptr_t b,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_k26_quad(uintptr_t b,uint64_t dc,uint64_t tex,uint32_t x0,uint32_t y0,uint32_t x1,uint32_t y1,const uint32_t col[4]);
__attribute__((visibility("hidden"))) void u3x_k26_time(uintptr_t b,char *buf,int32_t s);
__attribute__((visibility("hidden"))) int u3x_k26_callees(uintptr_t b);
__attribute__((visibility("hidden"))) int u3x_k26_draw(uintptr_t b,uint8_t *el,uint8_t *rbp);
__attribute__((visibility("hidden"))) uint8_t *u3x_i01_md(uintptr_t base,uint8_t *m);
__attribute__((visibility("hidden"))) int u3x_i01_self(uintptr_t base,uint8_t *m);
__attribute__((visibility("hidden"))) void u3x_i01_rows(uintptr_t base);
__attribute__((visibility("hidden"))) int16_t u3x_i01_ngi_push(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_i01_ngi_pop(uintptr_t base,int16_t keep);
__attribute__((visibility("hidden"))) uint32_t u3x_i01_colour(uintptr_t base,int32_t idx);
__attribute__((visibility("hidden"))) void u3x_i01_row_colour(uintptr_t base,void *s,int32_t *event,uint8_t *m,int guest,uint32_t row);
__attribute__((visibility("hidden"))) int u3x_i01_party(uintptr_t base,int32_t *event,void *s,const char *selfname);
__attribute__((visibility("hidden"))) void u3x_i01_click(uintptr_t base,int32_t *ev);
__attribute__((visibility("hidden"))) int u3x_i01_canfocus(uint8_t *c);
__attribute__((visibility("hidden"))) int u3x_i01_leftctl(uint32_t pid,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_i01_focus(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_i01_user_party(void);
__attribute__((visibility("hidden"))) void u3x_kr_port(uintptr_t base,uint8_t *info,void *s);
__attribute__((visibility("hidden"))) void u3x_invite_notice_tick(uintptr_t base, uint32_t now, int signed_in);
__attribute__((visibility("hidden"))) void u3x_split_lan_netinit(uintptr_t base,void *s);
/* ===== end of contributor prototypes ===== */
/* (keep these three lines unchanged) */
/* (-) */
/* (-) */
/* v7.183: third split, part 4 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_lobby_source(uintptr_t base,int32_t *ev,void *s);
/* v7.184: third split, part 5 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_mp_lan_or_online(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_stage_tick(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_net_shutdown_do(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_net_shutdown_tick(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_leave_mp_yes(uintptr_t base,void *s);
/* v7.185: third split, part 6 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_coop_weapon(void *s,uint32_t i);
__attribute__((visibility("hidden"))) int32_t u3x_coop_weapon_count(void *s);
__attribute__((visibility("hidden"))) uint8_t *u3x_weapon_def(void *s,uint32_t id);
__attribute__((visibility("hidden"))) uint32_t u3x_mod_icon(void *s,uint32_t bit);
__attribute__((visibility("hidden"))) int u3x_unlock_status(uintptr_t base,void *s,uint32_t user,uint32_t id,uint32_t mod);
__attribute__((visibility("hidden"))) void u3x_money_text(uintptr_t base,void *s,int32_t *ev);
__attribute__((visibility("hidden"))) int u3x_coop_weapon_source(uintptr_t base,int32_t *ev,void *s);
/* v7.186: third split, part 7 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_begin_startup(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) void u3x_startup_tick(uintptr_t base,void *s);
/* v7.187: third split, part 8 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_lnb_srv_ctor(void *v);
__attribute__((visibility("hidden"))) int u3x_lnb_srv_running(const void *v);
__attribute__((visibility("hidden"))) uint32_t u3x_lnb_srv_count(const void *v);
__attribute__((visibility("hidden"))) int32_t u3x_lnb_srv_start(void *v,uint64_t arg,uint32_t port,uint32_t maxp);
__attribute__((visibility("hidden"))) void u3x_lnb_srv_stop(void *v);
__attribute__((visibility("hidden"))) void u3x_lnb_srv_update(void *v);
/* v7.188: third split, part 9 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_emb_rec_slot(uintptr_t b,uint32_t sl);
__attribute__((visibility("hidden"))) uint32_t u3x_emb_size(uintptr_t b);
__attribute__((visibility("hidden"))) void u3x_emb_render(uintptr_t b,void *s,uint32_t sl,void *rec,uint32_t size);
__attribute__((visibility("hidden"))) void u3x_emb_pass(uintptr_t b,void *s);
__attribute__((visibility("hidden"))) uint8_t *u3x_emb_np(uintptr_t b,uint32_t i);
__attribute__((visibility("hidden"))) int u3x_emb_valid(const uint8_t *np);
__attribute__((visibility("hidden"))) uint32_t u3x_emb_local(uintptr_t b);
__attribute__((visibility("hidden"))) uint8_t *u3x_emb_prof(uintptr_t b,uint32_t u);
__attribute__((visibility("hidden"))) void u3x_emb_setrec(uintptr_t b,uint8_t *np,int32_t k,uint64_t r);
__attribute__((visibility("hidden"))) void u3x_emb_newrecs(uintptr_t b,uint32_t off,uint32_t size);
/* v7.189: third split, part 10 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_mission_obj(uintptr_t base);
__attribute__((visibility("hidden"))) uint8_t *u3x_mission_profile(uintptr_t base);
__attribute__((visibility("hidden"))) uint8_t *u3x_mission_set(uintptr_t base,void *s,int32_t set);
__attribute__((visibility("hidden"))) int u3x_mission_finished(const uint8_t *pr,uint32_t id);
__attribute__((visibility("hidden"))) int32_t u3x_player_level(uintptr_t base,void *s,uint8_t *pr);
__attribute__((visibility("hidden"))) int32_t u3x_mission_seconds_left(const uint8_t *pr);
__attribute__((visibility("hidden"))) void u3x_x79_num(char *o,int32_t v);
__attribute__((visibility("hidden"))) void u3x_mission_time_text(uintptr_t base,void *s,int32_t t,char *o);
__attribute__((visibility("hidden"))) int u3x_missions_source(uintptr_t base,int32_t *ev,void *s);
/* v7.190: third split, part 11 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_v_error(void *v,int code);
__attribute__((visibility("hidden"))) uint32_t *u3x_v_command(void *v,uint16_t type,uint16_t n);
__attribute__((visibility("hidden"))) void u3x_v_max(void *v,uint32_t i);
__attribute__((visibility("hidden"))) void u3x_v_pose(void *v,uint32_t f,uint8_t *an,uint32_t i);
__attribute__((visibility("hidden"))) void u3x_v_blend_cmd(void *v,uint32_t f,uint32_t a,uint32_t b,uint32_t c,uint32_t m);
__attribute__((visibility("hidden"))) void u3x_v_sub(void *v,uint32_t i);
__attribute__((visibility("hidden"))) void u3x_v_bind(void *v,uint32_t i);
__attribute__((visibility("hidden"))) void u3x_v_copy(void *v,uint32_t a,uint32_t b);
__attribute__((visibility("hidden"))) void u3x_v_ice(void *v,uint16_t type,uint32_t i,uint64_t p1,uint64_t p2,uint64_t p3);
__attribute__((visibility("hidden"))) uint32_t u3x_v_frames(const uint8_t *an);
__attribute__((visibility("hidden"))) void u3x_v_begin(void *v);
__attribute__((visibility("hidden"))) void u3x_v_push(void *v,uint32_t ph,uint8_t *an);
__attribute__((visibility("hidden"))) void u3x_v_sample(void *v,uint32_t ph,uint8_t *an,uint32_t dep);
__attribute__((visibility("hidden"))) void u3x_v_blend(void *v,uint32_t w,uint32_t a,uint32_t b,uint32_t c,uint32_t m);
__attribute__((visibility("hidden"))) void u3x_v_anim(void *v,uint32_t ph,uint8_t *an,uint32_t dep);
__attribute__((visibility("hidden"))) void u3x_v_sub0(void *v,uint32_t x);
__attribute__((visibility("hidden"))) void u3x_v_sub3(void *v,uint32_t dep);
__attribute__((visibility("hidden"))) void u3x_v_sub4(void *v);
__attribute__((visibility("hidden"))) void u3x_v_sub2(void *v);
__attribute__((visibility("hidden"))) void u3x_v_mark(void *v,uint32_t ph,uint8_t *an,uint32_t dep,int32_t p7);
/* v7.191: third split, part 12 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_booster_list(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) uint8_t *u3x_booster_def(uint8_t *l,int32_t i);
__attribute__((visibility("hidden"))) int u3x_booster_unlocked(void *s,uint32_t user,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_boosters_source(uintptr_t base,int32_t *ev,void *s);
/* v7.193: third split, part 13 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_vis_ok(const void *p);
__attribute__((visibility("hidden"))) void u3x_vis_axis(uint32_t p,uint32_t sc,uint32_t o,int64_t out[2]);
__attribute__((visibility("hidden"))) int u3x_vis_cell(const uint8_t *g,const int64_t c[3]);
__attribute__((visibility("hidden"))) int u3x_vis_cheat_corners(uintptr_t base,const uint32_t pos[3]);
__attribute__((visibility("hidden"))) void u3x_vis_test_point(uint8_t *o,uint32_t out[3]);
__attribute__((visibility("hidden"))) int u3x_obj_state_is(uint8_t *o,uint32_t h);
__attribute__((visibility("hidden"))) uint8_t *u3x_map_entry_cur(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_vis_find_kill(const uint8_t *g,int32_t c[3]);
__attribute__((visibility("hidden"))) uint32_t u3x_vis_cell_point(int32_t c,uint32_t sc,uint32_t o);
__attribute__((visibility("hidden"))) int u3x_vis_oob_tick(uintptr_t base,void *s,uint8_t *p,uint8_t *pl,int32_t now,int test);
/* v7.194: third split, part 14 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_pu_lz(const uint8_t *s,uint32_t n,uint8_t *d,uint32_t cap,int32_t *head);
__attribute__((visibility("hidden"))) int u3x_pu_b64(char *o,const uint8_t *p,int n);
__attribute__((visibility("hidden"))) uint32_t u3x_pu_pack(void *m);
__attribute__((visibility("hidden"))) uint32_t u3x_pu_put1(void *m,uint32_t ip,uint32_t bl);
__attribute__((visibility("hidden"))) void u3x_pu_tick(void *m);
__attribute__((visibility("hidden"))) void u3x_pu_queue(const uint8_t *rec);
/* v7.195: third split, part 15 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_bf_handle_valid(uintptr_t base,const uint8_t *bf);
__attribute__((visibility("hidden"))) void u3x_follow_fx(uintptr_t base,void *s,uint8_t *p);
__attribute__((visibility("hidden"))) void u3x_follow_aim(uintptr_t base,void *s,uint8_t *p,uint8_t *q);
__attribute__((visibility("hidden"))) void u3x_follow_update(uintptr_t base,void *s,uint8_t *p);
__attribute__((visibility("hidden"))) void u3x_camera_tick(uintptr_t base,void *s,uint8_t *p,int idx);
/* v7.196: third split, part 16 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) const char *u3x_pkg_taunt_name(uint32_t sid,char out[64]);
__attribute__((visibility("hidden"))) int u3x_pkg_taunt_slot(uint8_t *m,uint32_t *slot,const char *n);
__attribute__((visibility("hidden"))) int u3x_pkg_taunt_tick(uintptr_t base,void *s,uint8_t *m);
__attribute__((visibility("hidden"))) void u3x_loadout_tick(uintptr_t base,void *s);
/* v7.197: fourth split, part 1 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_decode_anim(void *v,uint8_t *bits,uint32_t nbytes,uint32_t flags,uint8_t **tabs,int32_t a4,int32_t a5,int32_t a6,int32_t a7);
/* v7.198: fourth split, part 2 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_adv_defaults(uintptr_t base,void *s,int32_t gt);
__attribute__((visibility("hidden"))) void u3x_adv_subst(char *o,char *end,const char *t,int64_t v);
__attribute__((visibility("hidden"))) void u3x_adv_tick(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_adv_source(uintptr_t base,int32_t *ev,void *s);
/* v7.199: fourth split, part 3 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_ppc_ctiwz(uint32_t f);
__attribute__((visibility("hidden"))) int u3x_hs_text(uintptr_t base,void *s,uint32_t stat,uint32_t m,char *b,uint32_t cap);
__attribute__((visibility("hidden"))) void u3x_hs_save(uintptr_t base,void *s,uint64_t *regs);
__attribute__((visibility("hidden"))) void u3x_hs_meas(uintptr_t base,uint32_t sc,const char *t,uint32_t w,uint32_t h,uint32_t fl,uint32_t *ow,uint32_t *oh);
__attribute__((visibility("hidden"))) void u3x_hs_draw(uintptr_t base,void *s,uint64_t *regs);
/* v7.200: fourth split, part 4 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_rp_hud_flag(uintptr_t base,uint32_t f);
__attribute__((visibility("hidden"))) void u3x_rp_hud_fade(uintptr_t base,uint32_t a,uint32_t b,uint32_t c,uint32_t i,uint8_t by);
__attribute__((visibility("hidden"))) void u3x_rp_hud_weapon(uintptr_t base,const uint8_t *w);
/* v7.201: fourth split, part 5 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_rp_assert(uintptr_t base,uintptr_t a,uintptr_t b,uintptr_t c,uint32_t line);
__attribute__((visibility("hidden"))) uint8_t *u3x_rp_h(const uint8_t *h);
__attribute__((visibility("hidden"))) uint8_t *u3x_rp_cammgr(uintptr_t base);
__attribute__((visibility("hidden"))) uint8_t *u3x_rp_trk(uintptr_t base,uint32_t i);
__attribute__((visibility("hidden"))) int u3x_rp_trk_live(uint8_t *t);
__attribute__((visibility("hidden"))) int u3x_rp_dead(const uint8_t *t);
__attribute__((visibility("hidden"))) uint32_t u3x_rp_trk_id(const uint8_t *tr);
__attribute__((visibility("hidden"))) uint8_t *u3x_rp_trk_by_id(uintptr_t base,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_rp_isa(uintptr_t base,uint8_t *obj,uint32_t hash);
__attribute__((visibility("hidden"))) uint32_t *u3x_rp_pad(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_rp_enter_cross(uintptr_t base);
__attribute__((visibility("hidden"))) int u3x_rp_menu_up(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_rp_send(uintptr_t base,uint32_t msg,uint8_t *target);
__attribute__((visibility("hidden"))) uint8_t *u3x_rp_self(uint8_t *own);
__attribute__((visibility("hidden"))) void u3x_ovr_blend(uintptr_t base,uint32_t t,uint8_t *addr,const void *val,int32_t frames,uint8_t *owner);
__attribute__((visibility("hidden"))) void u3x_ovr_release(uintptr_t base,uint8_t *addr,uint8_t *owner);
__attribute__((visibility("hidden"))) void u3x_ovr_scale(uintptr_t base,uint8_t *addr,const void *val);
__attribute__((visibility("hidden"))) void u3x_ovr_byte(uintptr_t base,uint32_t hash,uint8_t *addr,const uint8_t *val,int32_t frames,int32_t time);
__attribute__((visibility("hidden"))) uint8_t *u3x_rp_rs(uintptr_t base);
/* v7.202: fourth split, part 6 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_sym_table(void *s,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_treasures_source(uintptr_t base,int32_t *ev,void *s);
__attribute__((visibility("hidden"))) int u3x_treasure_items_source(uintptr_t base,int32_t *ev,void *s);
__attribute__((visibility("hidden"))) void u3x_treasure_first_row(void *s);
/* v7.203: fourth split, part 7 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_rp_update(uintptr_t base,uint8_t *st);
/* v7.204: fourth split, part 8 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void u3x_kr_379c18(uintptr_t base,void *s,uint8_t *knp,uint8_t *info);
__attribute__((visibility("hidden"))) void u3x_kr_37952c(uintptr_t base,void *s,uint8_t *S,uint8_t *knp);
__attribute__((visibility("hidden"))) void u3x_kr_3817b8(uintptr_t base,void *s,uint8_t *S,uint8_t *knp,uint8_t *info,int team_mode);
__attribute__((visibility("hidden"))) void u3x_kr_37992c(uintptr_t base,void *s,uint8_t *S,uint8_t *knp,uint8_t *info);
__attribute__((visibility("hidden"))) void u3x_kr_37ab00(uintptr_t base,void *s,uint8_t *S,uint8_t *knp,uint8_t *info);
__attribute__((visibility("hidden"))) void u3x_kr_37a4bc(uintptr_t base,void *s,uint8_t *S,uint8_t *knp);
__attribute__((visibility("hidden"))) void u3x_kr_379ed8(uintptr_t base,void *s,uint8_t *S);
__attribute__((visibility("hidden"))) void u3x_kr_379ff0(uintptr_t base,void *s,uint8_t *S,uint8_t *knp);
__attribute__((visibility("hidden"))) void u3x_kr_379430(uintptr_t base,void *s,uint8_t *S,uint8_t *knp);
__attribute__((visibility("hidden"))) void u3x_kr_3791ec(uintptr_t base,void *s,uint8_t *S,uint8_t *knp,uint8_t *vnp,uint8_t *info);
__attribute__((visibility("hidden"))) int u3x_kr_3590b0(uintptr_t base,uint8_t *np);
__attribute__((visibility("hidden"))) void u3x_kr_37a914(uintptr_t base,void *s,uint8_t *S,uint8_t *knp);
__attribute__((visibility("hidden"))) void u3x_kr_37a16c(uintptr_t base,void *s,uint8_t *S,uint8_t *knp);
__attribute__((visibility("hidden"))) void u3x_kr_37a32c(uintptr_t base,void *s,uint8_t *S,uint8_t *knp,uint8_t *info);
/* v7.205: fourth split, part 9 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_kickback_nth(void *s,int32_t n,int coop);
__attribute__((visibility("hidden"))) int32_t u3x_kickback_count(void *s,int coop);
__attribute__((visibility("hidden"))) void *u3x_unlock_entry(uintptr_t base,void *s,uint32_t id);
__attribute__((visibility("hidden"))) uint8_t *u3x_kickback_by_id(void *s,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_kickback_icons(uintptr_t base,void *s,int32_t *ev,int32_t row,int coop,uint32_t user,uint8_t *pr,int32_t loadout);
__attribute__((visibility("hidden"))) int u3x_kickback_source(uintptr_t base,int32_t *ev,void *s);
/* v7.206: fourth split, part 10 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_lb_off(void);
__attribute__((visibility("hidden"))) void u3x_lb_init(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_lb_submit(uintptr_t base,void *s,uint32_t board,int64_t score,const uint8_t *blob);
__attribute__((visibility("hidden"))) void u3x_lb_tick(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_lb_kind(uintptr_t base,void *s,uint64_t *ev,int kind);
/* v7.207: fourth split, part 11 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int64_t u3x_lnb_s2(void *be);
__attribute__((visibility("hidden"))) int64_t u3x_lnb_s12(void *be,uint8_t *ss,const uint8_t *data,uint32_t len);
__attribute__((visibility("hidden"))) void u3x_lnb_ctor(void *be,void **vt);
__attribute__((visibility("hidden"))) void u3x_lnb_vtable(void **vt,void *slot0);
/* v7.208: fourth split, part 12 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) int u3x_r19_frame(uintptr_t base,void *s);
/* v7.209: fourth split, part 13 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint32_t u3x_sincos119(uint32_t x,uint32_t cosine);
__attribute__((visibility("hidden"))) int64_t u3x_fq32(uint32_t f);
__attribute__((visibility("hidden"))) int32_t u3x_log2q8(uint32_t f);
__attribute__((visibility("hidden"))) uint32_t u3x_h16q16(uint32_t f);
__attribute__((visibility("hidden"))) void u3x_emb_pop(uintptr_t b);
__attribute__((visibility("hidden"))) void u3x_emb_push(uintptr_t b);
__attribute__((visibility("hidden"))) void *u3x_emb_alloc(uintptr_t b,uint64_t n);
__attribute__((visibility("hidden"))) void u3x_emb_free(uintptr_t b,void *p);
__attribute__((visibility("hidden"))) uint8_t *u3x_emb_file(uintptr_t b,const char *name,uint64_t *size);
__attribute__((visibility("hidden"))) uint8_t *u3x_emb_cache(uintptr_t b,const char *name);
__attribute__((visibility("hidden"))) uint8_t *u3x_emb_h(uintptr_t b,void *s,uintptr_t ha);
__attribute__((visibility("hidden"))) void u3x_emb_bind1(uintptr_t b,void *s,uintptr_t ha,uint32_t sid);
__attribute__((visibility("hidden"))) void u3x_emb_dcbind(uintptr_t b,void *s);
__attribute__((visibility("hidden"))) int u3x_emb_isrec(uint64_t p);
__attribute__((visibility("hidden"))) void u3x_emb_release(uintptr_t b,uint64_t *tex,uint64_t *map);
__attribute__((visibility("hidden"))) void u3x_emb_retire(uintptr_t b,uint64_t *tex,uint64_t *map);
__attribute__((visibility("hidden"))) void u3x_emb_retick(uintptr_t b);
__attribute__((visibility("hidden"))) void u3x_emb_rfb(uintptr_t b,void *r);
__attribute__((visibility("hidden"))) void *u3x_emb_ralloc(uint32_t size);
__attribute__((visibility("hidden"))) void u3x_emb_rfree(uintptr_t b,void *r);
__attribute__((visibility("hidden"))) int u3x_emb_texcreate(uintptr_t b,void *r,const uint8_t *pix,uint32_t size);
__attribute__((visibility("hidden"))) void u3x_emb_fb(uintptr_t b);
__attribute__((visibility("hidden"))) int u3x_emb_dds(uintptr_t b,const char *name,void *t);
__attribute__((visibility("hidden"))) void u3x_emb_quad(uint8_t *pix,uint32_t size,const void *t,const uint32_t *uv,const void *mk,const uint32_t *c16);
__attribute__((visibility("hidden"))) void u3x_emb_decal(uint8_t *pix,uint32_t size,const void *t,const uint32_t *q,const uint32_t *c16);
/* v7.210: fourth split, part 14 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) uint8_t *u3x_pm_ngentry(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int32_t u3x_pm_type(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_pm_coop(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_pm_ranked(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_pm_leader_of(uintptr_t base,uintptr_t obj);
__attribute__((visibility("hidden"))) void u3x_pm_party_vcall(uintptr_t base,uint32_t off,int arg,int three);
__attribute__((visibility("hidden"))) void u3x_pm_pg_clear(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_pm_pg_push(uintptr_t base,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_pm_menu_reset(uintptr_t base,uintptr_t menu);
__attribute__((visibility("hidden"))) uint32_t u3x_pm_map(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_pm_map_is(uintptr_t base,void *s,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_pm_challenge(uintptr_t base,void *s,uint32_t u,uint32_t id,int32_t v,int bit);
__attribute__((visibility("hidden"))) int u3x_n13_on(void);
__attribute__((visibility("hidden"))) void u3x_pm119(uintptr_t base,void *s,uint8_t *param);
__attribute__((visibility("hidden"))) void u3x_mm_after_match(uintptr_t base);   /* v7.254 open O7 */
/* v7.211: fourth split, part 15 (u3x_fixes.cpp) */
__attribute__((visibility("hidden"))) void *u3x_onb_obj(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_onb_strcpy(char *d,const char *s,uint32_t n);
__attribute__((visibility("hidden"))) void u3x_onb_note(int slot);
__attribute__((visibility("hidden"))) uint8_t *u3x_onb_by_room(void *be,uint64_t room);
__attribute__((visibility("hidden"))) uint8_t *u3x_onb_by_cookie(void *be,uint32_t c);
__attribute__((visibility("hidden"))) int32_t u3x_onb_send(const void *msg,uint32_t n);
__attribute__((visibility("hidden"))) void u3x_onb_rx(const uint8_t *p,uint32_t n);
__attribute__((visibility("hidden"))) void u3x_onb_ping_restart(void *be);
__attribute__((visibility("hidden"))) int u3x_onb_ping_due(void *be);
__attribute__((visibility("hidden"))) void u3x_onb_wire(uintptr_t base,const char *what,uint8_t *ss,uint64_t room,const char *b,int32_t v);
__attribute__((visibility("hidden"))) void u3x_fl_md(void *lan_be,uint8_t *ps);
/* r2 entries (p1: film block, G03-G14, S04) that the C part calls */
__attribute__((visibility("hidden"))) void u3x_rp_cam_mode12(uintptr_t base,uint8_t *st,uint8_t *own);
__attribute__((visibility("hidden"))) void u3x_rp_cam_target(uintptr_t base,uint8_t *own);
__attribute__((visibility("hidden"))) void u3x_rp_render_vars(uintptr_t base,uint8_t *own);
__attribute__((visibility("hidden"))) int u3x_cin_mkdirs(void *s,const char *path);
__attribute__((visibility("hidden"))) void u3x_cin_stream_init(uintptr_t base,uint8_t *st,const char *data_root);
__attribute__((visibility("hidden"))) void u3x_cin_netinit(uintptr_t base,void *s,const char *data_root);
__attribute__((visibility("hidden"))) void u3x_cin_scan(uintptr_t base,void *s,uint8_t *st);
__attribute__((visibility("hidden"))) void u3x_cin_flags(uint8_t *st);
__attribute__((visibility("hidden"))) void u3x_cin_scan_free(uintptr_t base,void *s,uint8_t *st);
__attribute__((visibility("hidden"))) void u3x_cm_reset_entry(uint8_t *entry);
__attribute__((visibility("hidden"))) void u3x_cm_init_lan(uintptr_t base);
__attribute__((visibility("hidden"))) int32_t u3x_cm_get(uintptr_t base,const char *name);
__attribute__((visibility("hidden"))) int32_t u3x_cm_release(uintptr_t base,int32_t id);
__attribute__((visibility("hidden"))) void u3x_cm_shutdown(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_lnb_rank_stamp(void *be,uint8_t *md,uint32_t len);
__attribute__((visibility("hidden"))) void u3x_lnb_send_join(void *be,void *bind,uint8_t *ss,int host,int32_t *res);
__attribute__((visibility("hidden"))) int64_t u3x_lnb_s0(void *be);
__attribute__((visibility("hidden"))) void *u3x_lan_setup(uintptr_t base,void *s,void **vtable,void *storage,void *slot0);
__attribute__((visibility("hidden"))) void u3x_lnb_note(void *be,int slot);
__attribute__((visibility("hidden"))) int32_t u3x_gt_socket_open(void *sock,uint32_t port);
__attribute__((visibility("hidden"))) int32_t u3x_gt_recvfrom(void *sock,void *buffer,uint32_t size,uint32_t *ip,uint32_t *port);
__attribute__((visibility("hidden"))) int32_t u3x_gt_sendto(void *sock,const void *data,uint32_t size,uint32_t ip,uint32_t port);
__attribute__((visibility("hidden"))) int32_t u3x_gt_open(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_gt_entry_reset(uint8_t *entry);
__attribute__((visibility("hidden"))) void u3x_gt_sync_request(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_gt_pump(uintptr_t base,void (*log)(uintptr_t,const char*));
__attribute__((visibility("hidden"))) void u3x_gt_frame(uintptr_t base,void (*log)(uintptr_t,const char*));
__attribute__((visibility("hidden"))) void u3x_gt_net_time(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_gt_master_channel(uintptr_t base);
__attribute__((visibility("hidden"))) uint8_t *u3x_ec_find_np(uintptr_t base,const uint8_t *member,int32_t idx);
__attribute__((visibility("hidden"))) void u3x_ec_enter(uintptr_t base,uint8_t *st);
__attribute__((visibility("hidden"))) int u3x_film_action(uintptr_t base,const int32_t *event,volatile uint32_t *counters,uint64_t *boxes);
__attribute__((visibility("hidden"))) int u3x_cinema_config_push(uintptr_t base,const uint64_t *r);
/* end of r2 entries (p1) */
/* v7.244: the PS3 room cookies from u3-ps3-values.bin (u3x_fixes.cpp, end of the file) */
__attribute__((visibility("hidden"))) void u3x_pv_load(void *s);
/* v7.245: the peer link for PS3 players on RPCS3 (u3x_fixes.cpp "v7.245 pl2" block, end of the file) */
__attribute__((visibility("hidden"))) void u3x_pl2_load(void *s);
__attribute__((visibility("hidden"))) int32_t u3x_pl2_open(void *sock,uint32_t port);
__attribute__((visibility("hidden"))) uint32_t u3x_pl2_lip(uint32_t lip);
__attribute__((visibility("hidden"))) void u3x_pl2_helper(const uint8_t *body,uint32_t n,const char *me);
__attribute__((visibility("hidden"))) void u3x_pl2_tick(void *sock,const char *me,uint64_t now_us);
__attribute__((visibility("hidden"))) void u3x_pl2_idle(uintptr_t base);
/* v7.253 link: pl01's signaling and game-datagram path (u3x_fixes.cpp "v7.253 link" block) */
__attribute__((visibility("hidden"))) int u3x_link_bind(void *peers,const char *me,void *sock,uint32_t *counters,volatile uint8_t *report_flag,uint32_t peer_size,uint8_t *tx,void *held);
__attribute__((visibility("hidden"))) void u3x_link_md_mark(uint8_t *md);
__attribute__((visibility("hidden"))) void u3x_link_activate(uintptr_t base,uint8_t *e,const char *name);
__attribute__((visibility("hidden"))) void u3x_link_terminate(const char *name);
__attribute__((visibility("hidden"))) void u3x_link_close(void);
__attribute__((visibility("hidden"))) void u3x_link_lookup(void *peer,uint32_t err,uint32_t ip,uint32_t port);
__attribute__((visibility("hidden"))) void u3x_link_sig(uintptr_t base,const uint8_t *d,uint32_t ip,uint32_t port);
__attribute__((visibility("hidden"))) int u3x_link_tick(uintptr_t base,int32_t now,int ready);
__attribute__((visibility("hidden"))) int32_t u3x_link_send(const void *data,uint32_t n,uint32_t ip,uint32_t port);
__attribute__((visibility("hidden"))) int32_t u3x_link_game_in(uintptr_t base,uint8_t *b,int32_t n,uint32_t cap,uint32_t ip,uint32_t port);
__attribute__((visibility("hidden"))) int32_t u3x_link_held(uintptr_t base,uint8_t *b,uint32_t cap,uint32_t *ip,uint32_t *port);
/* v7.253 cg: content gates (u3x_fixes.cpp "v7.253 cg" block, end of the file) */
__attribute__((visibility("hidden"))) void u3x_cg_load(void *s);
__attribute__((visibility("hidden"))) int u3x_cg_vote_ok(uintptr_t base,int32_t net_game);
/* v7.245 xp: PS3 crossplay (u3x_fixes.cpp "v7.245 xp" block, end of the file) */
__attribute__((visibility("hidden"))) uint32_t u3x_xp_out(uint8_t *o,const uint8_t *b,uint32_t n);
__attribute__((visibility("hidden"))) int32_t u3x_xp_in(uint8_t *b,int32_t n,uint32_t cap);
__attribute__((visibility("hidden"))) int u3x_xp_member_tick(uintptr_t base,uint64_t followed,void (*log)(uintptr_t,const char*));
__attribute__((visibility("hidden"))) int u3x_follow_over(uintptr_t base,uint64_t followed,int late_join,void (*log)(uintptr_t,const char*));   /* v7.250 C++: a left match can be followed again */
__attribute__((visibility("hidden"))) int u3x_xp_member_ps3(const uint8_t *member);
__attribute__((visibility("hidden"))) void u3x_xp_ready_note(uintptr_t base,void (*log)(uintptr_t,const char*),uint32_t i,const uint8_t *member);
__attribute__((visibility("hidden"))) void u3x_xp_room_msg(uint8_t *m,uint32_t id);
__attribute__((visibility("hidden"))) int u3x_xp_hook(uintptr_t base,uint64_t *r);
__attribute__((visibility("hidden"))) void u3x_xp_md_out(uint8_t *o,uint32_t id,uint32_t n);
static void repl_loop119(uintptr_t base,ProfileState *s,uint8_t *np,uint8_t *pl);   /* agent C c008, agc_port.inc */
static void emb_tick119(uintptr_t base,ProfileState *s);   /* agent C c011, agc_port.inc: PS3 f_27daa8 + f_64f288 emblem pass */
static int emb_netinit119(uintptr_t base,ProfileState *s);   /* c011: PS3 NetInit f_27d610 + f_27d5b8 */
#define NATIVE_SET_FOCUS 0   /* 0x623660 page SetFocusedControl(page,control) */
#define NATIVE_NMH_REFRESH 1 /* 0x7503c0 NetMenuHost::Refresh (PS3 0x32ada0) */
#define NATIVE_SELECT_NETGAME 2 /* 0x720610 NetGameManager::SetSelectedNetGameIdx (PS3 0x30573c) */
#define NATIVE_NMH_SELECT_TYPE 3 /* 0x750a90 NetMenuHost select game type (PS3 0x32b530) */
#define NATIVE_TEXT_FIND 4 /* 0xf32ae0 text table find(db,id) (PS3 0x799ed8) */
#define NATIVE_DS_GAMETYPE 5 /* 0x752cf0 datasource 0x26 LIST_CUSTUMGAMETYPE (PS3 0x32ed40) */
#define NATIVE_DS_MAP 6 /* 0x753330 datasource 0x27 LIST_CUSTUMMAP (PS3 0x33ca24) */
#define NATIVE_COUNTDOWN_DONE 7 /* 0x66e9b0 match countdown done -> session Create (PS3 0x288d1c) */
#define NATIVE_CREATE_PLAYER 8 /* 0x72eca0 NetGameManager create net player for session member (PS3 0x304948) */
#define NATIVE_FIND_MODULE 9 /* 0x11fd4c0 find loaded DC module holding a symbol (sentinel 0x1b3af40 if none) */
#define NATIVE_EMBLEM_SETUP 10 /* 0x66b1d0 build player emblems from net symbols 0xc7f8567c/0xe2311588/0x3ffae77 */
#define NATIVE_EMBLEM_INIT 11 /* 0x66b510 reset emblem state 0x17c3440 and fill emblem table 0x1b67e60 */
#define NATIVE_MENU_BUTTON 14 /* 0x64ce90 Menu::OnButton(menu 0x17bd080, action id, 0) = PS3 f_265c94 */
#define NATIVE_DS_TAB_PROFILE 15 /* 0x76bbf0 datasource 0xc3 TAB_NET_PROFILE (PS3 0x340290) */
#define NATIVE_DS_EMBLEM_LAYER 16 /* 0x7699e0 datasource 0xb5 NET_EMBLEM_LAYER (PS3 0x3354d8) */
#define NATIVE_DS_EMBLEM_TYPE 17 /* 0x76a580 datasource 0xbe NET_EMBLEM_TYPE (PS3 0x332f64) */
#define NATIVE_EVAL_LAMBDA 18 /* 0x11f2170 script lambda evaluate(lambda,0,0) */
#define NATIVE_MEDAL_EARNED 19 /* 0x5ada60 medal earned count(counts 0x17bb878, record, user) (PS3 f_59874) */
#define NATIVE_VTEX_FIND 20 /* 0x1189430 vtex texture by name(mgr 0x1b31128, name) (PS3 f_920cd0(0x1369000,..)) */
#define NATIVE_PROFILE_RANK 21 /* 0x781ea0 rank of a player profile (used by the profile box 0x761ea0 for its rank badge) */
#define NATIVE_DS_TIME_LIMIT 22 /* 0x753b70 datasource 0x29 custom-game time limit (PS3 0x3310a8) */
#define NATIVE_BOOSTER_LEVEL 23 /* 0x6882b0 booster level(mgr 0x17c3b40,user,def) (PS3 f_29cde8) */
#define NATIVE_UNLOCK_FIND 24 /* 0x7bb470 unlock entry(mgr 0x17f3068,id,0) (PS3 f_38b054) */
#define NATIVE_UNLOCK_IS 25 /* 0x7bba70 unlocked(mgr,user,entry) (PS3 f_38b390) */
#define NATIVE_ITEM_TEXT 26 /* 0x751b30 unlock/price text(id,mod) (PS3 f_32d4d8) */
#define NATIVE_ONLINE_ALLOWED 27 /* 0x7270f0 online features allowed(netgame mgr 0x17cb060) (PS3 f_30b3a4) */
#define NATIVE_SET_LOADOUT 28 /* 0x780220 SetLoadoutData(profile,item,value,loadout) (PS3 f_355e94) */
#define NATIVE_BOOSTER_LIST 29 /* 0x7596a0 build booster list(list,coop) (PS3 f_32cb90) */
#define NATIVE_BOOSTER_FIND 30 /* 0x687d30 booster def by id(mgr,id) (PS3 f_29d33c) */
#define NATIVE_MISSION_NEXT 31 /* 0x775d30 next mission tier(missions 0x17da200+user*0x1018,id) (PS3 f_34b1ac) */
#define NATIVE_UNLOCK_SEEN 32 /* 0x7bda50 mark seen(mgr,user,id,0) (PS3 f_38c9f0) */
#define NATIVE_KICKBACK_LEVEL 33 /* 0x74eba0 kickback level(state,entry) (PS3 f_328ccc) */
#define NATIVE_GET_LOADOUT 34 /* 0x7800d0 GetLoadoutData(profile,item,loadout) (PS3 f_355f5c) */
#define NATIVE_UNLOCK_STATUS 35 /* 0x7bca00 unlock status(mgr,user,entry): 0 owned, 1 buyable (PS3 f_38cde0) */
#define NATIVE_CAN_BUY 36 /* 0x7bd6f0 can buy(mgr,user,id,mod) (PS3 f_38be9c) */
#define NATIVE_UNLOCK_NEW 37 /* 0x7bdc70 any type-6/7 unlock of item available(mgr,user,id) (PS3 f_38ba84) */
#define NATIVE_TEXT_NUM 38 /* 0xf32e00 text with number(db 0x17026b8,buf,size,id,value,0) (PS3 f_79a604) */
#define NATIVE_MISSION_CAN 39 /* 0x771cf0 mission can be taken(missions,mission,0) (PS3 f_34bf40) */
#define NATIVE_NAME_HASH 40 /* 0x10e95b0 64-bit name hash for level requests */
#define NATIVE_LEVEL_REQUEST 41 /* 0x10eb990 request level(world 0x1afcf10, req) (PS3 f_89f0f0) */
#define NATIVE_LEVEL_FIND 42 /* 0x10eb1d0 find level(world, sid) (PS3 f_8a0118); state +0x30 == 8 loaded */
#define NATIVE_DS_PROFILE_BOX 43 /* 0x761ea0 datasource 0x89 profile box */
#define NATIVE_NMH_MAP_INDEX 44 /* 0x7508f0 NetMenuHost selected map index(&0x17d7b30) (PS3 f_32b688) */
#define NATIVE_LEVEL_SHOW 45 /* 0x10f25b0 Level show/hide (level, bool), used by the lobby stage loader 0x743420 */
#define NATIVE_MP_CAMERA 47 /* 0x5b4e60 MenuScene lobby camera at stage menu-spawner-1 (stage name at netgame+0x74b8); orphaned on PS4 (PS3 called it from the frontend loop) */
#define NATIVE_LOADOUT_REQUEST 49 /* 0x996db0 PlayerCustomManager(0x17f9938) add want-load for its package list (+4 sids / +0xcc names, 50 slots) = PS3 f_411200 */
#define NATIVE_ACTOR_FIND 50 /* 0x10eb380 LevelMgr find actor package (mgr, sid); state +0x30 == 8 loaded */
#define NATIVE_TITLE_CAM_EXIT 51 /* 0x575230 title state exit: kills menu-camera-3 */
#define NATIVE_TITLE_CAM_ENTER 52 /* 0x5752a0 title state enter: spawns menu-camera-3 */
#define NATIVE_ACTOR_LOAD 48 /* 0x10ebaa0 LevelMgr want-load actor package (mgr, name, a, b): request flags = b<<1|a<<2|1 (foreground) */
#define NATIVE_MP_SCENE_ENTER 46 /* 0x5b7020 MenuScene(0x17bba90).state=2 + MP loadout packages (0x997230 on 0x17f9938); orphaned on PS4 */
#define NATIVE_LOOKUP_SYMBOL 13 /* 0x11f2e30 ScriptManager LookupSymbolValue(id) */
#define NATIVE_SESSION_RESET 12 /* 0x7a2360 match session Init/Reset (op-done flags +0xa1..+0xf0 = 1, magic 0x1234) */
/* v4.86 local-player respawn machine (PS3 f_363ed4), see respawn_tick */
#define NATIVE_NETPLAYER_SPAWN 53 /* 0x787a00 NetPlayer spawn(p, spawner, force) */
#define NATIVE_SPAWN_LOCATOR 54   /* 0x7838b0 GetSpawnLocator(p, out locator (16-aligned), spawner, index) = PS3 f_35f844 */
#define NATIVE_RESPAWN_DELAY 55   /* 0x786250 respawn delay in seconds (float in xmm0) = PS3 f_35e030 */
#define NATIVE_HAS_EFFECT 56      /* 0x793280 net player has effect(p, hash, out) = PS3 f_35b00c (f_29e4d4 wrapper) */
#define NATIVE_KILL_PROCESS 57    /* 0x11a6250 kill process(obj) = PS3 f_93e704 (f_93f3e4 is the handle-checking wrapper) */
#define NATIVE_SPAWNER_FIND 58    /* 0x10ec0c0 LevelMgr find spawner(0x1afcf10, sid) = PS3 f_8a07b0(0x1346a48, sid) */
#define NATIVE_PENDING_LEVELS 59  /* 0x10ebe40 LevelMgr list wanted levels not loaded/failed(0x1afcf10, {count, names[32]}) = PS3 f_8a30a8 */
#define NATIVE_LEVEL_WANT_AT 60   /* 0x10ef200 LevelMgr want-load levels around a position(0x1afcf10, req) = PS3 f_8a4048 */
#define NATIVE_LEVEL_WANT_WORLD 61 /* 0x10ee3f0 LevelMgr want-load level by name(0x1afcf10, name) = PS3 f_8a3254 */
#define NATIVE_DC_TYPE_ID 62      /* 0x125fdb0 (obj, 0x9f2aeafb, 0xd3b86d60) = PS3 f_9e6c44 */
/* Counters read by run_u3_probe.py at state+1280 (only while magic = 'PROB'). v4.93: the custom-game option
 * probe is gone; the start/create/backend counters, allocator mask and killvis count remain. */
typedef struct { uint32_t magic,runs,nmh_count,selected_netgame,mode,lan,flag65,gt_max,gt_sel,map_max,map_sel,game_array,game_count,name_array,name_count,party;
 char gt0[32],gt1[32],map0[32]; uint32_t time_raw,score_raw,start_calls,create_calls,backend_calls,last_slot,net_state,session_ready,alloc_lo,alloc_hi,net_alias,pad2; uint64_t game_array_ptr; } Probe;
/* agent B b010: the PS3 LAN backend class (vtable 0x10f8018), its room server and LAN discovery are ported in the b010 block
 * (lnb_*); the v4.98 guest LanBackend stubs and room code are gone. These are its entry points for the main-area code. */
static Probe *probe_of(ProfileState *s){return (Probe*)((uint8_t*)s+1280);}
static void lnb_netinit(uintptr_t base,ProfileState *s);
static void lnb_tick(uintptr_t base,ProfileState *s);
static void lnb_find_party(uintptr_t base);
static void lnb_refresh(uintptr_t base);
static void lnb_reattach(uintptr_t base);
static int lnb_party_size(uintptr_t base);
static const char *lnb_row_name(uintptr_t base,int row);
static int lnb_rows(uintptr_t base);
/* agent B b012 transport entry points (called from the b010 block) */
static void gt_entry_reset(uint8_t *e);
static int32_t gt_open(uintptr_t base);
static void gt_close(uintptr_t base);
static void gt_frame(uintptr_t base);
static void gt_net_time_block(uintptr_t base);
static void gt_master_channel(uintptr_t base);
/* agent B b014 online backend entry points */
static void onb_rx(const uint8_t *p,uint32_t n);
static int onb_netinit(uintptr_t base,ProfileState *s);
static void onb_play_online(uintptr_t base,ProfileState *s);
static void onb_lan_chosen(void);
static int onb_signin_wait(uintptr_t base,ProfileState *s);
static int onb_lan_flag(void);
static void *onb_mgr(uintptr_t base);
static const char *onp_id(ProfileState *s);   /* op02 */
static int onp_online(void);   /* op05: 1 while the online profile is the loaded one (overrides off) */
static void pu_queue(const uint8_t *rec);   /* v7.64 pu01: the saved online record for the server */
/* agent B b015 peer addresses */
static void onb_cm_np(uintptr_t base,uint8_t *e,const char *name);
static void onb_peer_addr(uintptr_t base,const uint8_t *p,uint32_t n);
static void onb_probe_tick(uintptr_t base);
static void onb_addr_reset(void);
static void onb_lobby_action(uintptr_t base,ProfileState *s,uint32_t action);   /* agent B b016 */
static int onb_rows_online(void);   /* agent B b044 */
static int onb_offline_ok(void);   /* agent B b044 */
static int onb_shell_route(uintptr_t base);   /* agent B b044 */
static void onb_go_offline(void);   /* agent B b044 */
static int onb_offline_find(uintptr_t base,ProfileState *s);   /* agent B b044 */
static int onb_catch(uintptr_t base,ProfileState *s,uint32_t id);
static int mmv_source(uintptr_t base,int32_t *ev,ProfileState *s);   /* agent B b017 */
__attribute__((section(".text.ext"),noinline)) static int n08_vq(uintptr_t base,int32_t *ev);   /* fixer L n008 (end of the fixer L region) */
__attribute__((section(".text.ext"),noinline)) static void h08_tick(uintptr_t base);   /* fixer H h008 (from fixer L n008) */
__attribute__((section(".text.ext"),noinline)) static void h08_ringcol(uint32_t *col);   /* fixer H h008: HUD ring colour sRGB decode */
__attribute__((section(".text.ext"),noinline)) static int h09_layout(uintptr_t base,ProfileState *s,uint64_t *r);   /* fixer H h009 (kind 245) */
__attribute__((section(".text.ext"),noinline)) static uint32_t h13_mode(void);   /* fixer H h013 */
__attribute__((section(".text.ext"),noinline)) static void h14_size(uint64_t *r);   /* fixer H h014 (kind 246 entry) */
__attribute__((section(".text.ext"),noinline)) static void h11_tag(int32_t *ev);   /* fixer H h011: matchmaking map card */
__attribute__((section(".text.ext"),noinline)) static void h11_card(uint64_t *r);   /* fixer H h011 (kind 246 entry) */
__attribute__((section(".text.ext"),noinline)) static void h11_uv(uint64_t *r);   /* fixer H h011 (kind 230) */
__attribute__((section(".text.ext"),noinline)) static int n06_on(void);   /* fixer L n006 (end of file) */
__attribute__((section(".text.ext"),noinline)) static void n06_mapimg(uintptr_t base,ProfileState *s,int32_t *ev,uint8_t *map);
static int stage_logout_hold(uintptr_t base,ProfileState *s,const char *stage);   /* agent B b018 */
static void e03_side(uintptr_t base,ProfileState *s);   /* agent E e003 */
static void f05_place(uintptr_t base);   /* agent F f005 */
static void k38_keep(uintptr_t base,ProfileState *s);   /* agent B b038 */
static void k38_drop(uintptr_t base);
static void g01_keep(uintptr_t base,ProfileState *s);   /* agent G g001 */
static void g01_drop(uintptr_t base);
static void m01_keep(uintptr_t base,ProfileState *s);   /* agent 1 v7.102: multi-all level (common-multi) */
static void m01_drop(uintptr_t base);
static int k41_film(uintptr_t b,const int32_t *event);   /* agent B b041 */
static void k42_clock(uintptr_t b);   /* agent B b042 */
static void k47_hud(uintptr_t base,ProfileState *s);   /* agent B b047 */
static int e_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r);   /* agent E kinds 220..255 */
static int i_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r);   /* agent I kinds 221..239 */
static int i01_party(uintptr_t base,int32_t *event,ProfileState *s,const char *selfname);   /* agent I i001 */
static int i01_user_party(void);   /* agent I i004 */
static void i05_stats(uintptr_t base,ProfileState *s);   /* agent I i005 */
static void j01_tick(uintptr_t base,ProfileState *s);   /* agent J j001 */
static void rpt_queue(const char *who,const char *why);   /* v7.78 rf13 */
static void party_kick_promote(uintptr_t base,int promote);static void rpt_popup(uintptr_t base,ProfileState *s);static void rpt_pick(uintptr_t base,ProfileState *s,uint32_t k);
static void j09_tick(uintptr_t base);   /* agent J j009 */
static void j12_tick(uintptr_t base);   /* agent J j012 */
static void w01_tick(uintptr_t base);   /* fixer W w001 */
static int w03_box(uintptr_t base,uint64_t *r);   /* fixer W w003 (kind 246) */
static int j09_text(uintptr_t base,uint64_t *r);   /* agent J j009 */
static int j10_sprite(uintptr_t base,uint64_t *r);   /* agent J j010 */
static void j10_menu(uintptr_t base,uint64_t *r);   /* agent J j010 */
static void j11_preview(uintptr_t base,uint32_t mask);   /* agent J j011 */
static int j11_rowimg(int32_t *event,uint32_t wid);   /* agent J j011 */
static void j01_filled(int own);   /* agent J j001 */
static int j02_game(uintptr_t base,ProfileState *s,int16_t *game,uint8_t *st);   /* agent J j002 */
static int j_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r);   /* agent J kinds 223..255 */
static void l01_tick(uintptr_t base,ProfileState *s);   /* agent L l001 */
static void l01_apply(uintptr_t base,ProfileState *s,uint8_t *obj,uint32_t slot);   /* agent L l001 */
static void l01_saving(uint8_t *obj,uint32_t slot,int after);   /* agent L l001 */
static void l01_tag(uintptr_t base,ProfileState *s,int32_t *event,uint32_t v);   /* agent L l001 */
static int l01_draw(uintptr_t base,ProfileState *s,uint64_t *r);   /* agent L l001 */
static int l02_draw(uintptr_t base,uint64_t *r);   /* agent L l002 */
static void l03_item(uintptr_t base,uint64_t *r);   /* agent L l003 */
static int s_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r);   /* agent S (kind 233) */
static void s16_tick(uintptr_t base);   /* agent S s016 */
static void s19_count(int what,uint32_t v);   /* agent S s019 */
static void h04_tick(uintptr_t base);   /* fixer H h004 */
static void h05_playlist_img(uintptr_t base,int32_t *ev,ProfileState *s);   /* fixer H h005 */
static int j03_badge(uintptr_t base,ProfileState *s,uint64_t *r);   /* agent J j003 */
static int j04_cell(uintptr_t base,uint64_t *r);   /* agent J j004 */
static int j06_text(uintptr_t base,uint64_t *r);   /* agent J j005 */
static void j07_rec(uintptr_t base);   /* agent J j006 */
static int j07_start(uintptr_t base,ProfileState *s);   /* agent J j006 */
static void j07_zeroed(void);   /* agent J j007 */
static int j08_text0(uintptr_t base,uint64_t *r);   /* agent J j008 */
static void j05_inc(int i);   /* agent J j002 (item 5), see the j05 header */
static void j05_retag(uint8_t *page);   /* agent J j002 */
static int j05_source(int32_t *event);   /* agent J j002 */
static int i02_bar(uintptr_t base,uint64_t *r);   /* agent I i002 */
static void e01_hud(uintptr_t base,ProfileState *s);   /* agent E e001 */
static int k01_play_online(uintptr_t base,ProfileState *s);   /* agent K k001 */
static uint32_t k01_back_page(void);   /* agent K k001 */
static void onb_fail_dialog(uintptr_t base,ProfileState *s);static uint8_t onp_fail EXT_BSS;   /* op03 */
static void k01_lan(void);   /* agent K k001 */
static void k04_retag(uint8_t *page);   /* agent K k001 */
static int k_time_source(uintptr_t base,int32_t *event,ProfileState *s);   /* agent K k001 */
static int k_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r);   /* agent K kinds 240..255 */
static int m02_catch(uintptr_t base,ProfileState *s,uint32_t id);   /* agent M m002 */
static int m02_lb_local(uintptr_t base,ProfileState *s,uint8_t *m,uint32_t board,int32_t req);   /* agent M m002 */
static int m03_spoof_find(void);   /* agent M m003 */
static int m03_startmatch(uintptr_t base,ProfileState *s);   /* agent M m003 */
static int onb_startmatch(uintptr_t base,ProfileState *s);   /* sw02 */
static void m03_tick(uintptr_t base,ProfileState *s);   /* agent M m003 */
static int m03_players(uintptr_t base,int32_t *event,ProfileState *s,const char *selfname);   /* agent M m003 */
static int onm_players(uintptr_t base,int32_t *event,ProfileState *s,const char *selfname);static void onm_tick(uintptr_t base,ProfileState *s);static void onm_arm(uintptr_t base);   /* sw03 */
static uint8_t *m04_nmh(uintptr_t base);   /* agent M m004 */
static void m04_tick(uintptr_t base);   /* agent M m004 */
static void m04_retag(uint8_t *page);   /* agent M m004 */
static int m04_source(uintptr_t base,int32_t *event,ProfileState *s);   /* agent M m004 */
static int m04_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r);   /* agent M m004 */
static int h20_bind(uintptr_t base,uint64_t *r);   /* fixer H h020 */
static void h21_retag(uint8_t *page);   /* fixer H h021 */
static int h21_source(uintptr_t base,int32_t *event,ProfileState *s);   /* fixer H h021 */
static void h22_tick(uintptr_t base);   /* fixer H h022 */
static void h24_tick(uintptr_t base);   /* fixer H h024 */
static void m05_retag(uint8_t *page);   /* agent M m005 */
static int m05_source(uintptr_t base,int32_t *event,ProfileState *s);   /* agent M m005 */
static int n_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r);   /* fixer L (kind 244) */
static void n21_log(uintptr_t base,uint64_t *r);   /* fixer L n021 */
static void n03_retag(uint8_t *page);   /* fixer L n003 */
static int n03_source(uintptr_t base,int32_t *event,ProfileState *s);   /* fixer L n003 */
static void n32_retag(uint8_t *page);   /* fixer L n032 */
static int n32_source(uintptr_t base,int32_t *event,ProfileState *s);   /* fixer L n032 */
__attribute__((visibility("hidden"))) int u3x_ring_draw(uintptr_t base,const uint64_t *r);   /* v7.218 C++ ring tint */
__attribute__((visibility("hidden"))) int u3x_ring_reg(uintptr_t base,const uint64_t *r);
__attribute__((visibility("hidden"))) void u3x_ring_tick(uintptr_t base,void (*log)(uintptr_t,const char*));
__attribute__((visibility("hidden"))) int u3x_npc_spawn_event(uintptr_t base,const uint64_t *r);   /* v7.225 C++ NPC spawn events */
__attribute__((visibility("hidden"))) int u3x_hs_process(uintptr_t base,uint64_t *r);   /* v7.253 hs: Process of StartConnection / ConnectionDone (kind 244 subs 26 / 27) */
__attribute__((visibility("hidden"))) int u3x_hs_may_mark(uintptr_t base,const uint8_t *np);   /* v7.253 hs: 0 = the handshake marks this record (SPEC-handshake R4 / R8) */
__attribute__((visibility("hidden"))) int32_t u3x_ng_follow_sel(uintptr_t base,void (*log)(uintptr_t,const char*),void *s,int32_t host_sel,uint32_t name,uint32_t hash);   /* v7.227 C++ net game by name */
__attribute__((visibility("hidden"))) void u3x_ng_put_hash(uint8_t *md,uint32_t name);   /* v7.228 #82 C++ */
__attribute__((visibility("hidden"))) uint32_t u3x_ng_host_name(const uint8_t *md);   /* v7.232 #92 C++ */
__attribute__((visibility("hidden"))) void u3x_ng_match_log(uintptr_t base,void *s);   /* v7.232 #92 C++ */
__attribute__((visibility("hidden"))) uint32_t u3x_ng_host_hash(const uint8_t *md);
__attribute__((visibility("hidden"))) void u3x_jip_order_host(uintptr_t base);   /* v7.235 #90 C++ */
__attribute__((visibility("hidden"))) void u3x_jip_order_joiner(uintptr_t base);
__attribute__((visibility("hidden"))) void u3x_jip_plays(uintptr_t base,int tell_host);
__attribute__((visibility("hidden"))) uint8_t u3x_jip_md_bit(void);
__attribute__((visibility("hidden"))) void u3x_jip_heard(const uint8_t *id);
__attribute__((visibility("hidden"))) void u3x_ofetch_tick(uintptr_t base);   /* v7.228 #84 C++ */
__attribute__((visibility("hidden"))) int u3x_ofetch_card(uint8_t *view,const char *name,uint32_t *shown);
__attribute__((section(".text.ext"),noinline)) static void n10_tick(uintptr_t base);   /* fixer L n010 (end of the fixer L region) */
__attribute__((section(".text.ext"),noinline)) static void n22_tick(uintptr_t base);   /* fixer L n022 (end of the file) */
__attribute__((section(".text.ext"),noinline)) static void pl_hidden_guard(uintptr_t base,ProfileState *s);   /* v7.103 (end of the file) */
__attribute__((section(".text.ext"),noinline)) static void n24_tick(uintptr_t base);   /* fixer L n024 (end of the file) */
__attribute__((section(".text.ext"),noinline)) static void n09_reset(uintptr_t base);
static void retag_mm_vote(uint8_t *page);
typedef struct {
 int32_t user;uint32_t type;uint64_t languages;uint32_t enter_label,input_method;
 void *filter;uint32_t option,max_length;uint16_t *buffer;
 float x,y;uint32_t halign,valign;const uint16_t *placeholder,*title;int8_t reserved[16];
} ImeParam;
_Static_assert(offsetof(ProfileState,text)==88,"state ABI");
_Static_assert(offsetof(ProfileState,show_page)==648,"startup binding ABI");
_Static_assert(offsetof(ProfileState,natives)==768,"native table ABI");
_Static_assert(offsetof(ImeParam,buffer)==40,"IME ABI");
_Static_assert(sizeof(ProfileFile)==528,"profile storage ABI");
static const char path[]=PLAT_DATA_DIR "/u3-lan-profiles.v1";
static const char temporary[]=PLAT_DATA_DIR "/u3-lan-profiles.v1.tmp";
static const uint16_t prompt[]={ 'L','A','N',' ','P','r','o','f','i','l','e',' ','N','a','m','e',0 };
static void clear(void *p,size_t n){uint8_t *b=(uint8_t*)p;while(n--)*b++=0;}
static void copy(void *d,const void *s,size_t n){uint8_t *a=(uint8_t*)d;const uint8_t*b=(const uint8_t*)s;while(n--)*a++=*b++;}
int u3_profiles_valid(const ProfileFile *p){
 if(p->magic!=MAGIC||p->version!=VERSION||p->count>LIMIT||p->selected>p->count)return 0;
 for(uint32_t i=0;i<p->count;i++){
  if(!p->names[i][0])return 0;
  unsigned n=0;while(n<NAME_BYTES&&p->names[i][n])n++;
  if(n==NAME_BYTES)return 0;
 }
 return 1;
}
/* Same forbidden LAN name characters normalized by the PS3 acceptance path.
 * UTF-16 input is limited to 15 code units by the actual IME provider.
 */
__attribute__((visibility("hidden"))) int u3x_name_utf8(const uint16_t *in,char *out,uint32_t bytes);
int u3_profile_name(const uint16_t *in,char out[NAME_BYTES]){
 return u3x_name_utf8(in,out,NAME_BYTES);   /* v7.117 C++ */
}
/* ---- the saved multiplayer profile ----
 * Each profile object (0x7b00 bytes) holds the profile record three times, 0x2828 bytes each: live at +0x248, online copy
 * +0x2a70, LAN copy +0x5298. Saving copies the live record to the LAN copy and writes that to a file; loading goes the other
 * way. A record has all it needs in itself: version 0x56 at +0, data +8 to +0x2808. PS4 kept PS3's size and offsets, so it is
 * stored in one piece. PS3 seals it with a cipher; a LAN profile on PC has a plain header with an FNV-1a check number instead.
 * One file per LAN profile slot; co-op has its own (0x17d6065). */
#define MP_MAGIC 0x504d3355u        /* "U3MP" */
#define MP_FILE_VERSION 1u
#define MP_RECORD_BYTES 0x2828u     /* PS3 f_355820 / PS4 0x77eed0 record size */
#define MP_RECORD_VERSION 0x56u     /* the game takes no other version */
typedef struct { uint32_t magic,version,size,checksum; char name[NAME_BYTES]; } MpFileHeader;
_Static_assert(sizeof(MpFileHeader)==80,"MP file header ABI");
uint32_t u3_mp_checksum(const char name[NAME_BYTES],const uint8_t *record){
 uint32_t h=0x811c9dc5u;
 for(unsigned i=0;i<NAME_BYTES;i++){h^=(uint8_t)name[i];h*=0x01000193u;}
 for(unsigned i=0;i<MP_RECORD_BYTES;i++){h^=record[i];h*=0x01000193u;}
 return h;
}
void u3_mp_seal(MpFileHeader *h,const char *name,const uint8_t *record){
 clear(h,sizeof(*h));h->magic=MP_MAGIC;h->version=MP_FILE_VERSION;h->size=MP_RECORD_BYTES;
 for(unsigned i=0;i<NAME_BYTES-1&&name[i];i++)h->name[i]=name[i];
 h->checksum=u3_mp_checksum(h->name,record);
}
int u3_mp_valid(const MpFileHeader *h,const char *name,const uint8_t *record){
 if(h->magic!=MP_MAGIC||h->version!=MP_FILE_VERSION||h->size!=MP_RECORD_BYTES)return 0;
 for(unsigned i=0;i<NAME_BYTES;i++){char c=name[i];if(h->name[i]!=c)return 0;if(!c)break;}
 if(*(const uint32_t*)record!=MP_RECORD_VERSION)return 0;
 return h->checksum==u3_mp_checksum(h->name,record);
}
/* "/data/u3-lan-mp-<slot>.v1" or "/data/u3-lan-mp-coop-<slot>.v1" (+ ".tmp"), slot 1..LIMIT. */
unsigned u3_mp_path(char out[PLAT_PATH(40)],uint32_t slot,int coop,int tmp){
 static const char head[]=PLAT_DATA_DIR "/u3-lan-mp-",co[]="coop-",tail[]=".v1",tm[]=".tmp";unsigned n=0;
 for(unsigned i=0;head[i];i++)out[n++]=head[i];
 if(coop)for(unsigned i=0;co[i];i++)out[n++]=co[i];
 out[n++]=(char)('0'+(slot%10));
 for(unsigned i=0;tail[i];i++)out[n++]=tail[i];
 if(tmp)for(unsigned i=0;tm[i];i++)out[n++]=tm[i];
 out[n]=0;return n;
}
#ifndef U3_PROFILE_TEST
static void load(ProfileState *s){
 if(s->initialized)return;
 clear(&s->profiles,sizeof(s->profiles));s->profiles.magic=MAGIC;s->profiles.version=VERSION;
 int64_t fd=plat_open(s,path,0,0);
 if(fd>=0){
  ProfileFile file;int64_t n=plat_read(s,(int)fd,&file,sizeof(file));
  plat_close(s,(int)fd);
  if(n==(int64_t)sizeof(file)&&u3_profiles_valid(&file))copy(&s->profiles,&file,sizeof(file));
  else s->error=1;
 }
 s->initialized=1;
}
static int save(ProfileState *s,const ProfileFile *p){
 int64_t fd=plat_open(s,temporary,0x601,0600);
 if(fd<0)return 0;
 size_t written=0;
 while(written<sizeof(*p)){
  int64_t n=plat_write(s,(int)fd,(const uint8_t*)p+written,sizeof(*p)-written);
  if(n<=0||n>(int64_t)(sizeof(*p)-written)){plat_close(s,(int)fd);return 0;}
  written+=(size_t)n;
 }
 if(plat_close(s,(int)fd)<0)return 0;
 if(plat_rename(s,temporary,path)==0)return 1;
 /* Rename onto the store can fail while a sync client holds it (Windows); write it in place. */
 fd=plat_open(s,path,0x601,0600);
 if(fd<0)return 0;
 written=0;
 while(written<sizeof(*p)){
  int64_t n=plat_write(s,(int)fd,(const uint8_t*)p+written,sizeof(*p)-written);
  if(n<=0||n>(int64_t)(sizeof(*p)-written))break;
  written+=(size_t)n;
 }
 plat_close(s,(int)fd);
 return written==sizeof(*p);
}

/* Retag the stripped lobby datasources (b3 LIST_MAIN_MENU, ad LIST_PLAYERS) on PAGE_MULTIPLAYER
 * and PAGE_LOBBY to the cf handler hook with a LAN tag in the unused parameter. */
static int retag_page(uint8_t *page,uint32_t count,int opts){return u3x_retag_page(page,count,opts);}   /* v7.213 C++ (S03) */
static void retag_party(uint8_t *page){u3x_retag_party(page);}   /* v7.213 C++ (S03) */
static void retag_lobby_box(uint8_t *page,int off){u3x_retag_lobby_box(page,off);}   /* v7.213 C++ (S03) */
/* ===== agent A a004: page-level datasources of PAGE_BOOSTERS / PAGE_NET_TREASURES =====
 * A page has its own source descriptor at page+0x48 (+0xc type 21 at page+0x54, +0x10 enum at +0x58, +0x14 at +0x5c,
 * +0x1c param at +0x64), dispatched by 0x763f40 like a widget's (item+0x24): enum +0x10, desc+0x14 -> event[0x24]
 * (PS3 event+120 = [0x1e]), desc+0x18 -> event[0x25], table param -> event[0x12], descriptor -> event+0x98.
 * PS3 1.19 menu.bin: PAGE_BOOSTERS page source = enum 0x44 (f_3466a8, the LIST_BOOSTERS source) with +0x14 = 0x89e96364;
 * PAGE_NET_TREASURES page source = enum 0xd9 (f_34d698, the LIST_TREASURE_SETS source) with +0x14 = 1. PS4 menu.bin keeps
 * them as enum 0x43 / 0xd4, both RET stubs (0x7597f0 / 0x759b90); their lists are already answered by boosters_source
 * (tag 0x4c414e43) and treasures_source (0x4c414ed4), so the page sources get the same tag (+0x14 stays, it is the
 * page-level marker those sources test). U3MP_PAGE_SOURCES=0 (ea[0] bit3) leaves them native. */
static void retag_net_profile(uint8_t *page);
static void retag_records(uint8_t *page);   /* agent A a009 */
static void retag_dead_buttons(uint8_t *page);   /* agent A a011 */
static int dead_button_source(int32_t *event);   /* agent A a011 */
static uint8_t *lg_profile(uintptr_t base,uint32_t user);
static uint8_t *lg_rec(uintptr_t base,ProfileState *s,uint8_t *p);
static void show_dialog(uintptr_t base,ProfileState*s,uint32_t body,uint32_t title,uint32_t action,int32_t buttons,uint32_t a6,uint32_t a7);
static void mp_quit119(uintptr_t base,ProfileState *s);
static void pagemp119(uintptr_t base,ProfileState *s,int32_t *ev);   /* agent A a012 */
static void lb_tick119(uintptr_t base,ProfileState *s);   /* agent A a013 */
static int lb_kind(uintptr_t base,ProfileState *s,uint64_t *ev,int kind);   /* agent A a013 */
static int native_gate_closed(uintptr_t base,int32_t *event);   /* agent A a016: t001 gate, used by profile_box_source */
static void fr_tick(uintptr_t base,ProfileState *s);   /* agent A a018 */
static void fr_match_players(uintptr_t base,ProfileState *s);   /* agent A a018 */
static int fr_kind(uintptr_t base,ProfileState *s,uint64_t *ev);   /* agent A a018 */
static int fr_catch(uintptr_t base,ProfileState *s,uint32_t a,uintptr_t report_cb);   /* agent A a018 */
static void retag_friends(uint8_t *page);   /* agent A a018 */
static void retag_comp_weapon(uint8_t *page);   /* agent A a021 */
static int fr_sources(uintptr_t base,int32_t *event,ProfileState *s);   /* agent A a018 */
static uint32_t fr_lb_names(uintptr_t base,char *out,uint32_t max);   /* agent A a018 */
static int fi_kind(uintptr_t base,ProfileState *s,uint32_t sub,int32_t *ev);   /* agent A a020 */
static int fi_list_source(uintptr_t base,int32_t *ev,ProfileState *s);   /* agent A a020 */
static void mq_events(uintptr_t base);   /* agent A a020 */
static void fi_tick(uintptr_t base,ProfileState *s);   /* agent A a020 */
static void fj_reply_tick(uintptr_t base);static void so_game_tick(uintptr_t base);static int so_take_rebuild(void);   /* v7.60 so01 */
#define JPX __attribute__((section(".text.ext"),noinline,minsize))   /* v7.104 jip: size first */
static void pj_tick(uintptr_t base);   /* v7.109 pj */
static void fj_dir_tick(uintptr_t base,ProfileState *s);static void fw_line(const char *a,uint32_t hex,int dig,const char *b,int32_t v);static const char *fw_sess(uintptr_t base,uint8_t *ss);static void ng_hex(char *b,int *n,uint32_t v,int dig);   /* v7.109 join */
static void fj_watch(uintptr_t base,ProfileState *s);static void jip_tick(uintptr_t base);static void ng_stamp(uintptr_t base,ProfileState *s,uint8_t *md);   /* v7.104 jip */
static void so_note(const char *a,const char *nm,int32_t v,const char *b);   /* v7.67 rf02 */
static void so_inv_diag(uintptr_t base,uint32_t rows,uint32_t kept,uint32_t w1,uint32_t w2,uint32_t w3,uint32_t nf,uint32_t bad,const uint8_t *first,uint32_t fw);   /* v7.61 so02 */
static void fi_netinit(uintptr_t base,ProfileState *s);   /* agent A a020 */
static void fr_close_popup(uintptr_t base);   /* agent A a020 */
static void retag_page_source(uint8_t *page){u3x_retag_page_source(page);}   /* v7.213 C++ (S03) */
static void retag_treasure_list(uint8_t *page){u3x_retag_treasure_list(page);}   /* v7.213 C++ (S03) */
static void retag_cinema_page(uint8_t *page){u3x_retag_cinema_page(page);}   /* v7.213 C++ (S03) */
static uint8_t *cin_st(uintptr_t base);
static int cinema_hidden_source(uintptr_t base,int32_t *event){
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source)return 0;uint32_t t=*(uint32_t*)(source+0x1c);
 if(t!=0x4c414e3cu&&t!=0x4c414e3du&&t!=0x4c414e3fu)return 0;
 if(native_gate_closed(base,event))return 1;   /* b009: native enums 0x3c / 0x3d / 0x3f are gated (t001 rule) */
 if(t!=0x4c414e3cu){if(event[0]==8)event[1]=cin_st(base)[0x1dc0+(t==0x4c414e3du?0:2)];return 1;}   /* x038: Protect / Unprotect */
 if(event[0]==8)event[1]=0;else if(event[0]==1)*(const char**)((uint8_t*)event+0x40)="";
 return 1;}
static int prepare_lobby_menu(int32_t *header,int keep_box){
 /* v5.49 (ASSETS batch42d): PS3 1.19 appends PAGE_CUSTOMRULES2 0xd7a415a2 as page 150. The native page array (menu+0x390,
  * 0x500 bytes cleared at 0x6496d4) holds 160 entries, so accept 149..160 pages and walk all of them. With the 149-page
  * batch31 menu this is the old behaviour. */
 uint32_t np=*(uint32_t*)header;if(np<149||np>160)return 0;
 uint8_t *pages=*(uint8_t**)((uint8_t*)header+8);if(!pages)return 0;
 int ok=0;
 for(unsigned i=0;i<np;i++){
  uint8_t *page=pages+i*0x80;uint32_t id=*(uint32_t*)(page+8);
  if(id==0x53cbb5f2){ok=retag_page(page,4,0);retag_lobby_box(page,keep_box&1);}
  else if(id==0xb99a3235)retag_page(page,9,keep_box);
  else if(id==0x735c4dbe)retag_page(page,1,0); /* PAGE_MULTIPLAYER_CINEMA_LIST */
  else if(id==0xca9509a0u)retag_cinema_page(page);   /* agent B b002: PAGE_CINEMA, hidden MPEG / Protect / Unprotect */
  else retag_party(page);
  retag_page_source(page);   /* agent A a004 */
  retag_treasure_list(page);   /* x063 */
  retag_net_profile(page);   /* agent A a007 */
  retag_records(page);   /* agent A a009 */
  retag_dead_buttons(page);   /* agent A a011 */
  retag_friends(page);   /* agent A a018 */
  retag_mm_vote(page);   /* agent B b017: LIST_MATCHMAKING_VOTE (PS4 0x50 stub) */
  u3x_retag_load_box(page);   /* v7.276 C++: the match loading page start box (own load %) */
  m05_retag(page);   /* agent M m005: matchmaking-page natives with the tab lookup */
  n03_retag(page);   /* fixer L n003: PAGE_FRIENDS TAB_FRIENDS (tab lookup with the LAN byte as online in offline mode) */
  n32_retag(page);   /* fixer L n032: PAGE_PLAYER_PROFILE tab bar + body (tab lookup with the LAN byte as online) */
  retag_comp_weapon(page);   /* agent A a021 */
  j05_retag(page);   /* agent J j002: Display > Uncharted TV hidden */
  k04_retag(page);   /* agent K k001: PAGE_CUSTOMRULES Friendly Fire style, Time Limit source */
  m04_retag(page);   /* agent M m004: PAGE_PLAYLISTS list (online semantics in offline mode) */
  h21_retag(page);   /* fixer H h021: PAGE_OPTIONS Credits hidden in MP (PS3 1.19 has no Credits button) */
 }
 return ok;
}
static int register_lobby_click(uintptr_t base){return u3x_register_lobby_click(base);}   /* v7.213 C++ (S03) */
static uint32_t active_page(uintptr_t base){
 if(!base)return 0;
 uint8_t *menu=(uint8_t*)(base+0x17bd080);uint32_t ui=*(uint32_t*)(menu+8);
 if(ui==7||ui==8)return 0;
 uint32_t depth=*(uint32_t*)(menu+0xdb0);if(depth>=160)return 0;
 uint8_t *page=*(uint8_t**)(menu+0x8b0+(size_t)depth*8);
 return page?*(uint32_t*)(page+0x10):0;
}
static uint8_t *active_page_object(uintptr_t base){
 uint8_t *menu=(uint8_t*)(base+0x17bd080);
 uint32_t depth=*(uint32_t*)(menu+0xdb0);if(depth>=160)return 0;
 return *(uint8_t**)(menu+0x8b0+(size_t)depth*8);
}
/* The lobby page activates (0x623520) while LIST_MAIN_MENU still reports no
 * focusable rows, so native focus falls through to LIST_PLAYERS. Once the
 * page is active and the main list can take focus, move focus there once
 * per visit through the native page focus setter 0x623660. */

/* v5.03 the scene behind the lobby.
 * The game's level manager decides every frame which levels are visible: it goes by its list of wanted levels (count at
 * 0x1afcf38, entries from 0x1afcf40, 0x18 bytes each: u64 name hash, u32 sid, u16 type, u8 flags at +0xe with bit 0 =
 * visible, u64) and unloads what is no longer in it. Showing or hiding a level any other way lasts one frame. So this code
 * only adds entries to that list and takes them out:
 *  - when multiplayer starts, the two levels of the title scene (title-screen, sky-desert-teaser) leave the list, so the
 *    title picture goes away;
 *  - the lobby's stage (sid and hash at NetGameManager+0x74b8) is wanted visible;
 *  - when multiplayer ends, the stage leaves the list and the title screen asks for its own levels again.
 * The other levels of the game's start list stay wanted: PS4's multiplayer may need some of them (PS4 has no multi-all).
 * X.lob keeps that list for a later comparison. The stage brings its own sky, so no sky level is asked for. */
static uint32_t crc_sid(const char *p);
static int stage_ptr_ok(const void *p);
static int stage_unwant(uintptr_t base,uint32_t sid);
static uint8_t *level_want_entry(uintptr_t base,uint32_t sid){
 return u3x_level_want_entry(base,sid);}   /* v7.172 C++ */
/* title scene out of the want list (PS3 NetInit; same removal as the title exit 0x575410). Safe to repeat. */
static void title_unwant(uintptr_t base,ProfileState *s){
 u3x_title_unwant(base,s);}   /* v7.172 C++ */
/* called at the NetInit point (startup_tick phase 1, where 0x17d5c60/0x17d5c61 are raised) */
EXT static void net_init_levels(uintptr_t base,ProfileState *s){
 u3x_net_init_levels(base,s);}   /* v7.172 C++ */
/* PS3 NetShutdown f_28cb80: want the boot list again as boot does (PS4 0x56c5e5: {hash, sid, u16 4, flags 3}).
 * The title task wants its own two levels again once 0x17d5c61 is clear. */
static void net_shutdown_levels(uintptr_t base,ProfileState *s){
 u3x_net_shutdown_levels(base,s);}   /* v7.172 C++ */
/* v5.10 EXT: lobby stages of OTHER maps out of a running match. A map's lobby stage is its own "-stage" BG level
 * (first sub-level in its net-map level list), so in a match only the played map's stage belongs. The helper wants a
 * stage itself (default san-upper-multi-stage when 0x743420 named none, then forced visible with flags 3), and
 * 0x743420 only drops the old stage when it switches (mode 1/2) or on its mode-3 hide path, which the LAN match start
 * does not reliably reach (its 0x72b570 calls pass esi=0 on one path). Result: e.g. City of Brass buildings standing
 * in the middle of Gompa. In a match: every map entry's stage sid (0xdec97a4, stride 0x98, +0x88) that is wanted and is
 * not the current netgame's map stage (netgames 0x3b9a067d[mgr+0x661c] +4 = map id, matched on entry +0) is hidden and
 * unwanted; the stage name at mgr+0x74b8 is left so the lobby re-wants it after the match.
 * Counters sw[16] checks, [17] stages unwanted, [18] current map stage sid, [19] last unwanted sid, [20] no netgame/map. */
static uint8_t *netgame_cur(uintptr_t base,ProfileState *s);
EXT static void match_stage_cleanup(uintptr_t base,ProfileState *s,void *(*find)(uintptr_t,uint32_t),void (*showl)(void*,int)){u3x_match_stage_cleanup(base,s,(void*)find,(void*)showl);}   /* v7.213 C++ (S03) */
/* v5.60 NetShutdown point. PS3 leaves multiplayer through NetShutdown f_28cb80, which clears the net game's LAN flag and
 * multiplayer-active byte (PS3 0x122d654/0x122d655 = PS4 0x17d5c60/0x17d5c61), unwants the lobby stage and wants the boot
 * level list again; the title task (0x575690) then wants its own scene (title-screen + sky-desert-teaser) again because
 * MP is no longer active. The helper raises both flags at its NetInit point (startup_tick) but never cleared them, so
 * after backing out of the lobby the front end kept the MP stage and the lobby camera (the title showed the rooftop
 * instead of the desert). Leaving MP for a front-end page that lies before NetInit (root tiles 0xd45dfcca, title
 * 0x37656388, MP choice 0x1e66a744, co-op choice 0xb0e67b0e) now clears both flags as f_28cb80 does; stage_tick's
 * shutdown branch (called here: the kind-3 page tick does not run on these pages) does the level step, and picking a LAN profile again runs NetInit again.
 * Not during the NetInit work itself or in a match. U3MP_NET_SHUTDOWN=0 (state+0x20c0 bit8) leaves the flags set. */
EXT static void stage_tick(uintptr_t base,ProfileState *s);
EXT static void net_shutdown_do(uintptr_t base,ProfileState *s);
static void net_shutdown_tick(uintptr_t base,ProfileState *s){
 u3x_net_shutdown_tick(base,s);}   /* v7.184 C++ */
/* t003 (test agent): the body of the NetShutdown point (f_280f68 as ported), shared by net_shutdown_tick and leave_mp_yes. */
EXT static void net_shutdown_do(uintptr_t base,ProfileState *s){
 u3x_net_shutdown_do(base,s);}   /* v7.184 C++ */
/* ===== t003: "Leave Multiplayer?" Yes (action 0xafb7834c) =====
 * "Yes" has to end multiplayer first and then show the main menu page (0x37656388). PS4 kept only the page change, and the
 * lobby page refuses to go while multiplayer is on (byte 0x17d5c61), so the player stayed in the lobby (v5.73, v5.74). The
 * value stub of kind 130 at PS4 0x66e520 ends multiplayer (net_shutdown_do) before the game's own page change runs.
 * It does nothing while multiplayer is starting or in a match. U3MP_NET_SHUTDOWN=0 keeps the flags, U3MP_LEAVE_MP=0 at
 * build time leaves the game's code alone. Counters: leave_mp_counts in u3x_fixes.cpp. */
/* sw02 (scratch/session-wire): MP active on the LAN backend (net +4) or the online backend (b014): PS3 runs the lobby in both */
EXT static int mp_lan_or_online(uintptr_t base){return u3x_mp_lan_or_online(base);}   /* v7.184 C++ */
EXT static int leave_mp_yes(uintptr_t base,ProfileState *s){
 return u3x_leave_mp_yes(base,s);}   /* v7.184 C++ */
/* The lobby stage (map list 0xdec97a4 entry +0x80, normally switched by PS4 0x743420). When no native path has named
 * one, want the retail City of Brass stage the way 0x743420 wants the current stage. State word at s+0x3e10. */
EXT static void stage_tick(uintptr_t base,ProfileState *s){
 u3x_stage_tick(base,s);}   /* v7.184 C++ */
/* v4.69 loadout streaming. PS3 called f_411444 (PlayerCustomManager update) from the frontend loop
 * every frame: it copies each local player's wanted kit models (2 players x 11 slots, PS4 names at
 * mgr+0xe00+p*0x58) into the package list (+4 sids, +0xcc names, 50 x 64 bytes) and asks the level
 * manager for them (f_411200 = PS4 0x996db0, AddActorWantLoad, deduplicated). PS4 lost the copy, so
 * NetCharacter::Init (0x690100) found its kit actors unloaded and asserted. Debug words at s+0x3e40:
 * [0] ticks, [1] list changes, [2] requests, [3] used slots, [4..14] player-0 slot sids. */
static uint32_t crc_sid(const char *p){uint32_t c=0;for(;*p;p++){c^=(uint32_t)(uint8_t)*p<<24;for(int b=0;b<8;b++)c=(c&0x80000000u)?(c<<1)^0x04C11DB7u:(c<<1);}return c;}
__attribute__((unused)) static void player_handle_tick(uintptr_t base,ProfileState *s){
 /* v4.83 test: the engine's per-screen player handle (0x1bb9500, stride 0x10; read by ~900 sites incl.
  * the camera code) is only set by SpawnPlayer. In a match the local character is a NetCharacter
  * created by the net player update; point screen 0 at it (net player 0 character handle +0x10/+0x18). */
 {uint64_t *ph=(uint64_t*)(base+0x1bb9500);uint64_t ch=*(uint64_t*)(base+0x17cb400);uint32_t cid=*(uint32_t*)(base+0x17cb408);
  if(ch&&cid&&*(uint64_t*)ch&&*(uint32_t*)(*(uint8_t**)ch+0x7c)==cid&&*(uint64_t*)(*(uint8_t**)ch+0x520)&&(ph[0]!=ch||*(uint32_t*)(base+0x1bb9508)!=cid)){
   uint32_t *cnt=(uint32_t*)((uint8_t*)s+0x2760);
   if(!ph[0]||!*(uint64_t*)ph[0]||*(uint32_t*)(*(uint8_t**)ph[0]+0x7c)!=*(uint32_t*)(base+0x1bb9508)){ph[0]=ch;*(uint32_t*)(base+0x1bb9508)=cid;cnt[0]++;}
   else cnt[1]++;}}
}
/* v4.95 the animations of the later taunts.
 * The taunt table (net.bin 0xb2b6e512: count, entries; 12 bytes each, +0 = the sid of the animation "multi-celebrate-<name>")
 * has 44 rows. The first 14 taunts are in anim-proto-multiplayer, which the lobby loads anyway. Every later one is in an
 * actor package of its own name, and nothing on PS4 asks for those packages. So the taunt counts as a part of the player's
 * look: its package joins the lobby's package list (0x17f9938: sids at +4, names at +0xcc, 50 slots) next to the kit models
 * and stays loaded in the match. Playing it needs no more: the taunt's id is in the profile (+0x784, profiles 0x7b00 apart).
 * Limits: only the taunts of this PC's own profiles are asked for here. The players' packages of kinds 103 and 104 are in
 * agc_port.inc; the taunt page needs nothing here since then. */
/* v7.196 C++: the taunt packages and the lobby's package list are u3x_taunt_* / u3x_loadout_tick in u3x_fixes.cpp */
static uint32_t crc_sid(const char *p);
EXT static void loadout_tick(uintptr_t base,ProfileState *s){u3x_loadout_tick(base,s);}
static uint8_t *player_profile(uintptr_t base);static uint8_t *sym_table(ProfileState *s,uint32_t id);static int mp_publish(uintptr_t base,ProfileState *s,uint8_t *obj);
EXT static void x72_set(ProfileState *s);
/* x071 (user request): every treasure owned, multiplayer money topped up to $100,000,000. Applied whenever the record is loaded. */
EXT static void x71_grant(uintptr_t base,ProfileState *s){
 uint8_t *pr=player_profile(base);x72_set(s);if(onp_online())return;   /* op05: the server profile's treasures and money */
 if(!pr||!*(uint8_t*)(base+0x17d5c61)||*(uint32_t*)(pr+0x248)!=0x56)return;
 uint8_t *t=sym_table(s,0xb114fe00);if(!t)return;
 uint32_t n=*(uint32_t*)t,ch=0;if(n>0x400)n=0x400;
 for(uint32_t i=0;i<n;i++)if(!pr[0xacc+i]){pr[0xacc+i]=1;ch=1;}
 if(*(uint32_t*)(pr+0x74c)<50000000u){*(uint32_t*)(pr+0x74c)=100000000u;ch=1;}
 if(ch)mp_publish(base,s,pr);}
EXT static void lobby_focus(uintptr_t base,ProfileState *s){
 x71_grant(base,s);
 if(s->focus_busy)return;
 uint8_t *page=active_page_object(base);
 uint32_t ui=*(uint32_t*)(base+0x17bd080+8);
 uint64_t *fl=(uint64_t*)((uint8_t*)s+0x2400); /* lobby focus log: [0] frames on page, [1] changes, [2] last id, [3] guard moves, [4] redirects, [6..21] ring {frame<<32|id} */
 if(!page||*(uint32_t*)(page+0x10)!=0x53cbb5f2){s->focus_done=0;fl[0]=0;return;}
 fl[0]++;
 fl[5]=(fl[5]&0xffffffffull)|((uint64_t)*(uint32_t*)(base+0x17bd080+0x14fc)<<32); /* popup page last opened by 0x6528d0 */
 {uint32_t n=*(uint32_t*)(page+0xac);uint8_t **controls=*(uint8_t***)(page+0xb0);uint32_t fid=0xffffffffu;
  for(uint32_t i=0;controls&&i<n&&i<64;i++){uint8_t *c=controls[i];if(c&&*(uint8_t*)(c+8))fid=*(uint32_t*)(c+0x10);}
  if(fid!=(uint32_t)fl[2]){fl[2]=fid;fl[6+(fl[1]%16)]=(fl[0]<<32)|fid;fl[1]++;}}
 /* Left from the party box (layout column 2) goes to the nearest focusable control in another
  * column (0x623730), and the profile box (column 0, id 0x649e809a, focusable whenever it has a
  * title, 0x5d9010) is nearer than LIST_MAIN_MENU: it took focus and Right went straight back to the
  * party (v4.45/v4.46). Whenever the profile box holds focus, hand it to LIST_MAIN_MENU. */
 if(s->focus_done&&*(uint8_t*)(page+8)&&s->natives[NATIVE_SET_FOCUS]){
  uint32_t n=*(uint32_t*)(page+0xac);uint8_t **controls=*(uint8_t***)(page+0xb0);
  uint8_t *mainc=0,*focused=0;
  for(uint32_t i=0;controls&&i<n&&i<64;i++){uint8_t *c=controls[i];if(!c)continue;
   if(*(uint32_t*)(c+0x10)==0xf75ffe57)mainc=c;if(*(uint8_t*)(c+8))focused=c;}
  /* The party box picks up focus by itself right after the page opens (seen in v4.46/v4.47 logs:
   * LIST_MAIN_MENU focused at first, the party ~1 s later). Keep LIST_MAIN_MENU focused for the first
   * 120 frames of each visit; after that only the player's Right moves into the party. */
  int guard=fl[0]<120&&focused&&*(uint32_t*)(focused+0x10)==0x3406420cu&&!i01_user_party();   /* i004: not after d-pad Right */
  if(mainc&&focused&&focused!=mainc&&(guard||*(uint32_t*)(focused+0x10)!=0x3406420cu)){ /* anything but the menu or the party */
   s->focus_busy=1;((void(*)(void*,void*))s->natives[NATIVE_SET_FOCUS])(page,mainc);s->focus_moves++;s->focus_busy=0;
   if(guard)fl[3]++;else fl[4]++;}
 }
 if(s->focus_done)return;
 s->focus_tries++;
 if(ui==7||ui==8){s->focus_fail=1;return;}
 if(!*(uint8_t*)(page+8)){s->focus_fail=2;return;}
 if(!s->natives[NATIVE_SET_FOCUS]){s->focus_fail=3;return;}
 uint32_t n=*(uint32_t*)(page+0xac);uint8_t **controls=*(uint8_t***)(page+0xb0);
 if(!controls||n>64){s->focus_fail=4;return;}
 uint8_t *main=0,*focused=0;
 for(uint32_t i=0;i<n;i++){uint8_t *c=controls[i];if(!c)continue;
  if(*(uint32_t*)(c+0x10)==0xf75ffe57)main=c;
  if(*(uint8_t*)(c+8))focused=c;}
 if(!main){s->focus_fail=5;return;}
 if(focused==main){s->focus_done=1;s->focus_fail=0;return;}
 s->focus_busy=1;
 int (*can_focus)(void*)=*(int(**)(void*))(*(uint8_t**)main+0x40);
 int ok=can_focus(main)&255;
 if(ok){((void(*)(void*,void*))s->natives[NATIVE_SET_FOCUS])(page,main);s->focus_moves++;s->focus_done=1;s->focus_fail=0;}
 else s->focus_fail=6;
 s->focus_busy=0;
}
/* PS3 f_799f8c: localized text by id, falling back to the table's untranslated string. */
static const char *text(uintptr_t base,ProfileState*s,uint32_t id){
 if(!s->natives[NATIVE_TEXT_FIND])return "";
 void *db=(void*)(base+0x17026b8);
 const char *t=((const char*(*)(void*,uint32_t))s->natives[NATIVE_TEXT_FIND])(db,id);
 if(!t)t=*(const char**)((uint8_t*)db+0x10);
 return t?t:"";
}
static int lobby_buttons(uintptr_t base,int32_t *event,ProfileState *s){return u3x_lobby_buttons(base,event,s);}   /* v7.213 C++ (G31) */

/* v5.13 PS3 f_26a08c ShowPopup(menu, text, seconds, ok cb, cancel cb, 0, 0) on PS4: the generic popup page
 * 0x453470dd still exists (built by the Menu ctor 0x64bd46, popup data object at menu+0x14f0: +8 text id,
 * +0x10 start, +0x14 expiry in Clock 0x17b4a90+0x114 units, 300/s = PS3 f_24d890). Menu::Update 0x6560c7 closes it
 * when the clock passes +0x14 and calls OnButton(menu+0x1544 = PS3 menu+3412); Back sends 0x128aa55b ->
 * OnButton(menu+0x1548 = PS3 menu+3416). OnButton's default path 0x6502b1 runs the named callbacks (menu+0x155c). */
static uint32_t pt_state[5] EXT_BSS;   /* v7.83 rf18: live, ok0, bk0, ok, seen */
#define pt_live pt_state[0]
#define pt_ok0 pt_state[1]
#define pt_bk0 pt_state[2]
#define pt_ok pt_state[3]
#define pt_seen pt_state[4]
/* The host's "Start Match" button of a custom game (0x70e80076; PS4's own handler is empty).
 * v5.13: closes the party while the countdown runs (only its host does that; party session 0x17dc298), clears the "countdown
 * cancelled" byte (menu+0x269a) and shows "Starting in [A]..." (text 0x73a73dd8) for 5 s. The popup's answers are the game's
 * own actions: 0xe2707dbe (time is up: make the session) and 0xbf6ce4d5 (cancelled: open the party again, close the popup).
 * The checks before the countdown are described below. U3MP_NO_COUNTDOWN=1 (RS2 mode bit 6, 0x40) starts at once. */
static void start_prepare(uintptr_t base,ProfileState *s);
/* v5.14 what a custom game must have before its countdown may start. The party is the LAN room: this PC and the room's
 * active members. The first check that fails tells the player why:
 *  - too many members for the game type: dialog 0x4a936499 (OK = action 0x13cabc15);
 *  - too few members: dialog 0x4a93e6b9 (no language file has this text; the import adds an English line);
 *  - a team game (net game type 10) with everybody on one team, or nobody on any: dialog 0x101c7f10 (action 0x5350146e).
 *    A member's team (1 to 4) is byte +9 of the member data.
 * Map packs need no check: the import brings every map.
 * U3MP_SOLO_START (RS2 bit 0x80, on by default) lets a host who is alone pass the last two.
 * Diagnostics: cd[6] = the check that failed (2, 3 or 4; 0 = none), bits 8..15 members counted for the team check, bits
 * 16..31 members per team (4 bits each, teams 1 to 4); cd[7] = members | type << 8 | minimum << 16 | maximum << 24. */
static int32_t netgame_type(uintptr_t base,ProfileState *s);
static void show_dialog(uintptr_t base,ProfileState*s,uint32_t body,uint32_t title,uint32_t action,int32_t buttons,uint32_t a6,uint32_t a7);
/* b010: party size = PS3 f_3757c8 on the party session (lnb_party_size; was the v4.98 room's member count) */
static int lan_party_size(uintptr_t base){return lnb_party_size(base);}
static int start_checks(uintptr_t base,ProfileState *s){
 return u3x_start_checks(base,s);}   /* v7.212 C++ */
static uint32_t cg_t0 EXT_BSS;   /* v7.82 rf17: engine clock of the last Custom Game start press (0 = not watching) */
static void so_note(const char *a,const char *nm,int32_t v,const char *b);
EXT static void cg_log(const char *a,int32_t v){static const char p[]="custom game: ";char t[120];int n=0;for(const char *q=p;*q;)t[n++]=*q++;for(const char *q=a;*q&&n<118;)t[n++]=*q++;t[n]=0;so_note(t,0,v,0);}
EXT static void cg_commit_selection(uintptr_t base,ProfileState *s){u3x_cg_commit_selection(base,s);}   /* v7.213 C++ (S03) */
static void start_game(uintptr_t base,ProfileState *s){
 u3x_start_game(base,s);}   /* v7.212 C++ */
/* v7.83 rf18: once the timed popup has been up and is gone (its OK or Back has run), the menu's popup callbacks go back to
 * what they were, so no later popup can run the countdown completion again */
EXT static void pt_tick(uintptr_t base){
 if(!pt_live)return;
 uint8_t *m=(uint8_t*)(base+0x17bd080u);uint8_t *p=*(uint8_t**)(m+0x898);
 int up=p&&*(uint32_t*)(p+0x10)==0x453470ddu;
 if(up){pt_seen=1;return;}
 if(!pt_seen)return;
 if(*(uint32_t*)(m+0x1544)==pt_ok)*(uint32_t*)(m+0x1544)=pt_ok0;
 *(uint32_t*)(m+0x1548)=pt_bk0;pt_live=0;
 static const char t_r[]="countdown popup closed: its OK / Back callbacks cleared again";cg_log(t_r,-1);}
static void start_prepare(uintptr_t base,ProfileState *s){
 u3x_start_prepare(base,s);}   /* v7.212 C++ */
/* LIST_MAIN_MENU (PS4 source 0xb3 = PS3 0xb4, f_334ee8; PS4 0x76c4b0 is a RET stub). Rows are
 * {text id, icon id, action id}. LAN lobby uses PS3 table 0x11bf908 (6 rows; the 4-row table
 * 0x11bf8d8 applies when PS3 net-game+0x3fd is set - PS4 offset not identified yet). */
typedef struct { uint32_t text,icon,action; } LobbyRow;
/* v7.132 C++: the rows of the LAN, LAN co-op and online menus are one list in u3x_lobby_rows (co-op: no Find a Party,
 * no Cinema; online: Find Game and Community instead, no Store) */
static LobbyRow lobby_buf[8] EXT_BSS;
static int lan_coop(uintptr_t base){return *(uint8_t*)(base+0x17d6065)!=0;}
static const LobbyRow *lobby_rows(uintptr_t base,uint32_t *n){
 *n=u3x_lobby_menu_rows(base,onb_rows_online(),lan_coop(base),&lobby_buf[0].text);return lobby_buf;}   /* v7.213 C++ (G31) */
/* PS3 f_97202c(out,id,1) inlined on PS4 (see 0x7521a0 op 4): texture index of an icon id in the
 * UI texture table *(0x1b24bc8)+0x28 {u16 count at +2, 40-byte entries at +8, id at +8}. */
static int32_t icon_index(uintptr_t base,uint32_t id){
 uint8_t *ui=*(uint8_t**)(base+0x1b24bc8);if(!ui)return -1;
 return u3x_icon_index(*(uint8_t**)(ui+0x28),id);   /* v7.132 C++ */
}
static void set_icon(uintptr_t base,int32_t *event,uint32_t id){u3x_set_icon(base,event,id);}   /* v7.213 C++ (G31) */
static void emblem_probe(uintptr_t base,ProfileState *s);
static void set_text(int32_t *event,const char *t);
static void mission_take(uintptr_t base,ProfileState *s);
static void clan_tag_poll(uintptr_t base,ProfileState *s);
static int mp_publish(uintptr_t base,ProfileState *s,uint8_t *obj);
static uint8_t *mp_obj(uintptr_t base,uint32_t user);
static uint8_t *player_profile(uintptr_t base);
static char *fmt_append(char *o,char *end,const char *t);
static void rank_icon_as_texture(uintptr_t base,ProfileState *s,int32_t *event);
/* HUD material names: the PS4 hud.pak names its materials "dir/file:variant", the PS3 one
 * "dir/file/variant". The multiplayer code (inherited from PS3) searches the hud material table
 * (UI+0x20, entries 0x28 bytes, sid at +8; filled when the hud level logs in) for the PS3 sids, e.g.
 * 0x62ea60 looks for store/purchased 0xc1df5e2e, so those icons came out blank. Rewriting hud.pak
 * broke boot (v4.47/v4.50 NEXT), so rename the entries in memory instead, once multiplayer starts. */
EXT static void hud_alias_names(uintptr_t base,ProfileState *s){u3x_hud_alias_names(base,(void*)s);}   /* r2 S06 */
/* ===== a001: the "!" on the Profile row =====
 * The Profile row of the multiplayer menu (action 0xc4acc827) shows "!" while the profile holds something the player has not
 * looked at yet. The unlock manager keeps that as one word of flags per user: 0x17f3068 + 0x118 + 4 * user. The user is 1
 * when menu byte 0x17bde75 is set, else the number at 0x17bf714.
 * The answer has to be PS4's own "picture of type 0x2f" form, because PS4's event holds a 64-bit texture field at [4..5]:
 * [2] = 0x2f, [4..8] = 0, [9] = -1, [10] = 0, [11] = -1, [12] = 1.0f.
 * Switch U3MP_PROFILE_NEW=0 (ea[0] bit 0). Diagnostics: ea[4] answers, ea[5] last flags word, ea[6] last user, ea[7] asks. */
static int profile_new_marker(uintptr_t base,int32_t *event){
 if(X.ea[0]&1)return 0;
 X.ea[7]++;
 uint32_t user=*(uint8_t*)(base+0x17bde75)?1u:*(uint32_t*)(base+0x17bf714);
 if(user>3)return 0;   /* helper safety bound only (PS3 indexes without a check); never hit with a valid menu user */
 uint32_t flags=*(uint32_t*)(base+0x17f3068+0x118+4*user);
 X.ea[5]=flags;X.ea[6]=user;
 if(!u3x_new_marker(event,flags))return 0;   /* v7.115 C++ */
 X.ea[4]++;
 return 1;
}
EXT static int lobby_source(uintptr_t base,int32_t *event,ProfileState *s){
 int r=u3x_lobby_source(base,event,s);if(r){u3x_mm_focus(base,event,(void*)s);u3x_party_tags(base,event);}   /* v7.259: the focus keeper on the matchmaking page; v7.296: clan tags in the party list */
 return r;}   /* v7.183 C++ */
static int show(uintptr_t base,ProfileState*s,uint32_t page,int silent){
 return ((int(*)(void*,uint32_t,int,int))s->show_page)((void*)(base+0x17bd080),page,0,silent)&255;
}
/* PS3 f_26a364 Menu::ShowDialog. Its struct (PS3 *(menu+0xcac)) is *(menu+0x1438) on PS4 with every
 * field 4 bytes further (PS4 inlines it, e.g. 0x64c685), then the dialog page 0x719e9fec. */
static void show_dialog(uintptr_t base,ProfileState*s,uint32_t body,uint32_t title,uint32_t action,int32_t buttons,uint32_t a6,uint32_t a7){
 uint8_t *d=*(uint8_t**)(base+0x17bd080+0x1438);if(!d||!s->show_page)return;
 u3x_fill_dialog(d,body,title,action,buttons,a6,a7);   /* v7.114 C++ */
 show(base,s,0x719e9fec,0);
}
/* LIST_CINEMA, PS3 1.19 f_33955c [1.10 f_32f1a8]. With the cinema port on (default; U3MP_CINEMA=0 disables) cinema_rows (agent B
 * block) answers it from the scanned film list. The fallback below (port off) is the PS3 source with a film count of 0. */
static int cinema_rows(uintptr_t base,int32_t *event,ProfileState *s);
static int cinema_source(uintptr_t base,int32_t *event,ProfileState *s){
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source||*(uint32_t*)(source+0x1c)!=0x4c414e39)return 0;
 if(native_gate_closed(base,event))return 1;   /* b009: native enum 0x39 (LIST_CINEMA) is gated (t001 rule) */
 if(cinema_rows(base,event,s))return 1;   /* v5.47 U3MP_CINEMA=1: the scanned films */
 if(event[0]==1)*(const char**)((uint8_t*)event+0x40)=text(base,s,0xe626e948u); /* PS3 op1: flag 0x11bf4b4 (initially 1, local films) set -> 0xe626e948; clear (online files) -> 0xdc27f8a0 */
 else u3x_empty_list_answer(event);   /* v7.117 C++ */
 return 1;
}
/* TAB_NET_PROFILE runs its own PS4 source 0x76bbf0. On PAGE_LOADOUTS it answers image slot
 * 0x35587809 (default-loadout mark) with texture 0xc1df5e2e looked up in the UI texture table
 * *(0x1b24bc8)+0x20. That table belongs to the PS3 multi-menu level, which PS4 lacks, so the index
 * is -1; drawing that image goes through the list's image path (0x609ff0 -> text Draw 0xf1b7d0),
 * which asserts on a null window context and crashes. A texture that is not loaded cannot be
 * drawn, so drop image results with no texture until the multi-menu assets are ported. */
static int tab_source(uintptr_t base,int32_t *event,ProfileState *s){
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source||*(uint32_t*)(source+0x1c)!=0x4c414ec3)return 0;
 if(native_gate_closed(base,event))return 1;   /* agent A a017: native enum 0xc3 is gated by PS4 0x76403e..0x76405f (t001 rule) */
 void (*native)(int32_t*)=(void(*)(int32_t*))s->natives[NATIVE_DS_TAB_PROFILE];
 if(!native)return 1;
 native(event);
 if(event[0]==4&&event[2]==3&&event[9]<0){event[2]=0;uint32_t *dg=(uint32_t*)((uint8_t*)s+0x2300);dg[12]++;}
 (void)base;return 1;
}
/* Profile box (enum 0x89, PS4 source 0x761ea0) took focus. v4.45 answered op 21 = 0, which its
 * control class ignores (see below), so Left from the party still went to it. Page navigation
 * (0x623730) moves Left/Right to the nearest focusable control (by y) in another layout column:
 * on PAGE_MULTIPLAYER the party box is column 2, LIST_MAIN_MENU and the profile box column 0, so
 * Left from the party landed on the profile box and Right went straight back (stuck in the party).
 * Run the native source and answer op 21 with 0, as a display-only box. */
/* v5.41 rank badge. Icon answers of type 0x29 (rank value = rank index | prestige << 16 | flag << 31, PS3 f_253b5c /
 * PS4 0x781ea0) never reach the rank art on PS4: the file trace shows no "ranks/" open from any menu, while the overlay
 * holds vtex1 ranks/<n>.dds. The rank image is named the way the HUD names it (PS4 0xc230d4 = PS3 f_64dfbc): prestige 1..3
 * -> "ranks/prestige-<rank+1>", else "ranks/<rank+1>", looked up in vtex dict 0x1b31128 (0x1189430). Answer it as a
 * texture icon (type 2), as the map card does. U3MP_RANK_TEX=0 (RS2 bit 0x1000000) keeps type 0x29. rb[0..6] counters (rw2+0x31b0). */
/* agent A a009: Legacy 4/5. ExtState ea[1] bit0 (U3MP_LEGACY119=0) turns every a009 part off. */
#define LG_OFF (X.ea[1]&1u)
static int lg_profile_box(uintptr_t base,ProfileState *s,int32_t *event);
EXT static void rank_icon_as_texture(uintptr_t base,ProfileState *s,int32_t *event){
 if(event[2]!=0x29||(*(uint32_t*)((uint8_t*)s+0x3d78)&0x1000000))return;
 void *(*vtex)(uintptr_t,const char*)=(void*(*)(uintptr_t,const char*))s->natives[NATIVE_VTEX_FIND];if(!vtex)return;
 uint32_t v=(uint32_t)event[6];   /* agent L l001: 1.19 decoder f_259104 (bit 30 = paw); same as 0x7fff while bit 30 is 0 */
 char name[40];
 /* agent A a009: PS3 1.19 draws the prestige rank art for legacy 1..5 (menu 0x2635f4 / HUD 0x660880: legacy-1 <= 4,
  * 1.10 f_259384 / f_64dfbc: <= 2). */
 u3x_rank_icon_name(name,v,LG_OFF?4u:6u);   /* v7.116 C++ */
 X.rb[0]++;{uint32_t h=0;for(char *q=name;*q;q++)h=h*31+(uint8_t)*q;X.rb[6]=h;}void *t=vtex(base+0x1b31128,name);
 if(!t){X.rb[1]++;return;}
 u3x_image_answer(event,t);X.rb[2]++;X.rb[3]=v;   /* v7.116 C++ */
 l01_tag(base,s,event,v);}   /* agent L l001: layered badge (back / star / paw) */
EXT static int profile_box_source(uintptr_t base,int32_t *event,ProfileState *s){
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source||*(uint32_t*)(source+0x1c)!=0x4c414e89)return 0;
 if(native_gate_closed(base,event))return 1;   /* agent A a016: native enum 0x89 is gated by PS4 0x76403e..0x76405f (t001 rule) */
 void (*native)(int32_t*)=(void(*)(int32_t*))s->natives[NATIVE_DS_PROFILE_BOX];
 if(event[0]==21){event[1]=0;return 1;}
 /* Its control class (vtable 0x16796a0) decides focus with 0x5d9010: focusable when the source's
  * title (operation 1, adapter +0x30) is a non-empty string. The native source has no title; answer
  * an empty one so the box can't take focus. */
 if(event[0]==1){set_text(event,"");return 1;}
 if(lg_profile_box(base,s,event))return 1;   /* agent A a009: 1.19 legacy-scaled XP bars / texts */
 if(native)native(event);
 if(event[0]==4){X.rb[5]++;rank_icon_as_texture(base,s,event);}   /* v5.41 */
 return 1;
}
/* Emblem part tables: ids at 0x1b67e6c + k*0x18 (filled by 0x66b510), resolved by 0x66bc30
 * through FindModule(id,1) (0x11fd4c0), which also requires the owning module's condition
 * lambda (module+0x50 -> +0x20) to pass. The tables live in dc1/ps4/net.bin. 0x66bc30 does not
 * check the result, and on PAGE_EMBLEM it came back empty and crashed (null +0x48).
 * DIAGNOSTIC at state+0x2400 (u64): [0]=probes, then per table k (6 words from [1+k*6]):
 * id, find1, find0, module+0x48(data), module+0x50(info), info+0x20(lambda); [19]=lambda result,
 * [20]=flag *(0x1b3aec0)+0x3a04. Pointers are stored relative to base when inside the image. */
static int emblem_ready(uintptr_t base,ProfileState *s){return u3x_emblem_ready(base,s);}   /* r2 S07 C++ */
/* True when a DC module holding the symbol is loaded. LookupSymbolValue (0x11f2e30) and the native
 * list builders assert on a missing symbol; the net symbols only exist once multi-menu is loaded,
 * and datasources receive events while the menus are built at boot (v4.40 crashed in 0x7596a0). */
static int sym_ready(uintptr_t base,ProfileState *s,uint32_t id){
 void *(*find)(uint32_t,int)=(void*(*)(uint32_t,int))s->natives[NATIVE_FIND_MODULE];
 if(!find)return 0;void *m=find(id,1);return m&&m!=(void*)(base+0x1b3af40);}
static void emblem_probe(uintptr_t base,ProfileState *s){
 uint64_t *dg=(uint64_t*)((uint8_t*)s+0x2400);
 if(!*(uint8_t*)(base+0x17d5c61))return;   /* only after NetInit */
 if(dg[0]++%30)return;
 void *(*find)(uint32_t,int)=(void*(*)(uint32_t,int))s->natives[NATIVE_FIND_MODULE];
 if(!find)return;
 emblem_ready(base,s);
 uintptr_t lambda=0;
 for(int k=0;k<3;k++){uint64_t *e=dg+1+k*6;uint32_t id=*(uint32_t*)(base+0x1b67e6c+k*0x18);
  e[0]=id;e[1]=e[2]=e[3]=e[4]=e[5]=0;if(!id)continue;
  uintptr_t f1=(uintptr_t)find(id,1),f0=(uintptr_t)find(id,0);
  e[1]=f1-base;e[2]=f0-base;
  if(f0!=base+0x1b3af40){uint8_t *m=(uint8_t*)f0;e[3]=*(uint64_t*)(m+0x48);uintptr_t info=*(uintptr_t*)(m+0x50);e[4]=info;
   if(info){e[5]=*(uint64_t*)(info+0x20);if(!lambda)lambda=(uintptr_t)e[5];}}
 }
 int (*eval)(uintptr_t,int,int)=(int(*)(uintptr_t,int,int))s->natives[NATIVE_EVAL_LAMBDA];
 dg[19]=(lambda&&eval)?(uint64_t)(uint32_t)eval(lambda,0,0):0xeeeeu;
 uint8_t *sm=*(uint8_t**)(base+0x1b3aec0);dg[20]=sm?sm[0x3a04]:0xffu;
}
/* NET_EMBLEM_LAYER / NET_EMBLEM_TYPE run their PS4 sources only while the emblem tables resolve. */
EXT static int emblem_source(uintptr_t base,int32_t *event,ProfileState *s){
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source)return 0;
 uint32_t tag=*(uint32_t*)(source+0x1c);
 if(tag!=0x4c414eb5&&tag!=0x4c414ebe)return 0;
 if(native_gate_closed(base,event))return 1;   /* agent A a017: native enum 0xb5 / 0xbe is gated by PS4 0x76403e..0x76405f (t001 rule) */
 void (*native)(int32_t*)=(void(*)(int32_t*))s->natives[tag==0x4c414eb5?NATIVE_DS_EMBLEM_LAYER:NATIVE_DS_EMBLEM_TYPE];
 if(native&&emblem_ready(base,s)){native(event);return 1;}
 uint64_t *dg=(uint64_t*)((uint8_t*)s+0x2400);dg[21]++;
 /* Empty list, answered like LIST_CINEMA with no films (v4.33 answered only op 6 and the list
  * kept re-querying, freezing the menu). */
 switch(event[0]){
  case 5:case 7:case 21:event[1]=0;break;
  case 6:event[1]=-1;break;
  case 11:event[14]=0;break;
  case 1:case 2:*(const char**)((uint8_t*)event+0x40)="";break;
 }
 return 1;
}
/* ---- shared helpers for ported PS3 list sources ---- */
/* Minimal sprintf for PS3 f_24a90c-style formats: %d %i %u %s %%. */
static char *fmt_append(char *o,char *end,const char *t){while(*t&&o<end)*o++=*t++;return o;}
static char *fmt_int(char *o,char *end,int64_t v,int commas){
 char tmp[24];int n=0;uint64_t u=v<0?(uint64_t)(-v):(uint64_t)v;
 do{if(commas&&n&&(n%4)==3)tmp[n++]=',';tmp[n++]=(char)('0'+u%10);u/=10;}while(u&&n<22);
 if(v<0&&o<end)*o++='-';
 while(n&&o<end)*o++=tmp[--n];return o;}
/* v4.93: the buffer was state+0x2a00 = MedalList+0x200 (count/selected/tab/built), so every 'earned' row text
 * clobbered the medal list. Now in the ext data segment. */
EXT static const char *fmt(ProfileState *s,const char *f,int64_t a0,const char *s0,const char *s1,const char *s2){
 char *o=fmt_buf,*end=o+255;const char *ss[3]={s0,s1,s2};int si=0;(void)s;
 for(;*f&&o<end;f++){
  if(*f!='%'){*o++=*f;continue;}
  f++;while(*f>='0'&&*f<='9')f++;
  if(*f=='d'||*f=='i'||*f=='u')o=fmt_int(o,end,a0,0);
  else if(*f=='s')o=fmt_append(o,end,(si<3&&ss[si])?ss[si++]:"");
  else if(*f=='%')*o++='%';
  else if(!*f)break;
 }
 *o=0;return fmt_buf;}
static void set_text(int32_t *event,const char *t){*(const char**)((uint8_t*)event+0x40)=t;}
/* PS3 f_341cbc: id of the current tab of the active page, from the tab table 0xf1514340
 * (PS4 entries 0x20 bytes: page, LAN flag, ..., tabs at +0x10 (12-byte entries), current at +0x18). */
static uint32_t current_tab(uintptr_t base,ProfileState *s){
 uint32_t page=active_page(base);if(!page||!s->lookup)return 0;
 void **sym=((void**(*)(uint32_t))s->lookup)(0xf1514340);if(!sym||!*sym)return 0;
 return u3x_page_tab((const uint8_t*)*sym,page,*(uint8_t*)(base+0x17d5c60));}   /* v7.115 C++ */

/* LIST_BOOSTERS on PAGE_MULTIPLAYER_MEDALS: PS4 0xd3 is a stub (0x759b70); PS3 f_347618.
 * Medal records: symbol 0x980d6543 {count, records}; PS3 records are 0x40 bytes, PS4 0x48 (the
 * PS3 +0x18 field is a pointer, so PS3 fields after it move by 4: PS3 +0x1c value -> PS4 +0x20).
 * The visible list (PS3 0x1233000: u16 ids, count at +0x200, selection 0x1232a8c) is kept at
 * state+0x2800 and rebuilt for the tab's mask (PS3 f_32d1cc: (mask & flags) == mask). */
typedef struct { uint16_t ids[256]; uint16_t count,pad; uint32_t selected,tab,built; } MedalList;
static MedalList *medal_list(ProfileState *s){return (MedalList*)u3x_medal_list(s);}   /* v7.212 C++ */
static uint8_t *medal_record(ProfileState *s,uint32_t i){
 return u3x_medal_record(s,i);}   /* v7.212 C++ */
/* w004 (switch rw2+0x405f bit 3, U3MP_MEDALS119=0 = off):
 * (a) The Medals panel was empty for a few frames when it opened. While PAGE_MULTIPLAYER_MEDALS fades in, the Profile page is
 *     still the active one, and its tab says nothing about medals. The list is only on the Medals page, so its tab is now read
 *     from that page's entry in 0xf1514340.
 * (b) The numbers were one too high ("1 / 67" for 1 / 66; Objective 47 for 46, Hunter 35 for 34). The imported medals.bin has
 *     PS4's old Treasure Pickup record (name 0xa8e90238, flags 0x17) and at its end the one of 1.19 (name 0x9befafde, flags
 *     0x1f). The list shows the record of 1.19 in the place of the old one and skips it at the end, so the lists are those of
 *     1.19 (66 / 46 / 43 / 34). */
EXT static uint32_t w04_tab(uintptr_t base,ProfileState *s){
 return u3x_w04_tab(base,s);}   /* v7.212 C++ */
EXT static void medal_build(uintptr_t base,ProfileState *s){
 u3x_medal_build(base,s);}   /* v7.212 C++ */
EXT static int medals_source(uintptr_t base,int32_t *event,ProfileState *s){
 return u3x_medals_source(base,event,s);}   /* v7.212 C++ */

/* Custom game Time Limit (datasource 0x29, PS4 0x753b70 = PS3 0x3310a8). Both builds format the
 * value with the rule's text (rules table 0xf985c7b6, 0x58-byte entries: base +0x1c, max +0x20,
 * step +0x24, texts +0x28/+0x2c). The PS3 text was "[A] minutes"; the PS4 text table changed those
 * entries to a bare "minutes", so the number disappears. Run the PS4 source, then put the value in
 * front when the text carries no digit. */
EXT static int time_limit_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_limit_source(base,event,s);}   /* r2 S07 C++ */
/* LIST_BOOSTERS on PAGE_BOOSTERS (competitive slots 1/2 and the co-op slot): PS4 0x43 is a stub
 * (0x7597f0); PS3 f_33b574. Current slot = 0x17d9990 (PS3 0x1232a88), loadout = 0x17d9988 (PS3
 * 0x1232a80, 4 = co-op). The per-slot lists (PS3 0x1232be0 + slot*0x108, filled by f_32cb90 =
 * PS4 0x7596a0, PS4 size 0x210: slot byte at +0, def pointers from +8, count at +0x208) and the
 * per-user selection (PS3 0x1232bd0) have no PS4 storage, so they live at state+0x3000.
 * PS4 booster def (0x38 bytes): +4 id, +8 name, +0xc slot, +0x10 tier count, +0x18 tiers, +0x20 cost, +0x28 icon,
 * +0x30 loadout flags. agent A a021: a tier is 0x10 bytes on PS4 ({u32 text, u32 n, ptr}, the pointer 8-aligned; PS3 0xc
 * {text, n, ptr}), read from the installed net.bin booster table 0x916e03b0 (58 entries; retail PS4 net.bin has the same
 * records). The level 2/3 texts were read at +0xc / +0x18 (the pointer's high half / the next tier's pointer) and came out
 * "UNTRANSLATED STRING!!!".
 * Icons (UI texture table, from PS3 net.pak) are not set yet. */
typedef struct { uint8_t lists[4][0x210]; int32_t selected[4]; uint32_t built; } BoosterState;
static BoosterState *booster_state(ProfileState *s){return (BoosterState*)((uint8_t*)s+0x3000);}
static uint8_t *booster_list(uintptr_t base,ProfileState *s){return u3x_booster_list(base,s);}   /* v7.191 C++ */
/* ===== a006: the pictures of the booster rows, and the row sizes of three lists =====
 * A booster row shows its own picture with its level at slot 0xf5a294f3 (level at least 0; without a usable picture the
 * "none" picture 0xd8b04236), and at slot 0 one sign, the first that fits:
 *   the booster is the one in this loadout slot   check mark 0x08208d0a
 *   new for the player                            "!" (type 47)
 *   by its unlock status                          1: 0xc2bb8920, 2: 0x83817313, 3: 0x7bebc95f
 * Fields on PS4: definition +0x28 = picture, +0x20 = price. PS3's extra test for its free-to-play edition is left out: that
 * edition does not exist here, and the status gives the same picture.
 * Row sizes (event words 0x1f and 0x20): boosters and medal kickbacks 128 x 128, co-op weapons 256 x 128.
 * Ids that the UI table does not have are skipped (set_icon_safe).
 * Switch U3MP_BOOSTER_ICONS=0 (ea[0] bit 5). Diagnostics: ea[20] row icons, ea[21] checks, ea[22] "!", ea[23] status. */
static void set_icon_safe(uintptr_t base,int32_t *event,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_booster_icons(uintptr_t base,void *s,int32_t *ev,uint8_t *list,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *profile);
EXT static void booster_icons(uintptr_t base,ProfileState *s,int32_t *event,uint8_t *l,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *pr){
 u3x_booster_icons(base,s,event,l,slot,user,loadout,pr);}   /* r2 G23 */
/* ===== a007: the "Hat Stats" row of the profile page =====
 * PS4's Customisation tab (0xb102e089) kept ten rows. This adds "Hat Stats" (text 0x2e153e84, action 0x7fd0a9df) as row 10:
 * it shows "On" (0xd1831446) when its word in the record is 0, else "Off" (0x32066ec9), and pressing it switches the word.
 * The word is at profile +0x215c; only the helper reads it. Leaving the page saves it (mp_page_event).
 * a008 (the owner's decision, not as on PS3): there is no "DLC" row (0x9811415d, action 0x47ab5a77). The list always has 11
 * rows, and the DLC word (profile +0xac8, which PS4's map and playlist code reads) is kept "On" (force_dlc_on).
 * Rows 0 to 9 and all other questions go to the game's own list.
 * Switch U3MP_PROFILE_ROWS=0 (ea[0] bit 6). Diagnostics: ea[24] retags, ea[25] asks for the added row, ea[26] toggles. */
static void retag_net_profile(uint8_t *page){
 u3x_retag_net_profile(page);}   /* v7.144 C++ */
/* ===== t001: lists of the helper stay quiet until the menu is ready =====
 * The game asks a list only while its menu-ready byte (0x17d5c58 + 9) is set and answers with an empty text before that.
 * Three kinds of list are always asked: 0x63, 0xcf and 0xe1. A list that the helper took over has kind 0xcf, so it is asked
 * too early, and the game's own lists behind it (0xc6 and 0xc7) then read the menu's page stack while it is still empty and
 * crash at boot (v5.70). So the helper makes the same test before it passes a question on.
 * t001_gate: [0] questions answered with the empty text, [1] the last question's number. */
EXT static int native_gate_closed(uintptr_t base,int32_t *event){return u3x_native_gate_closed(base,event);}   /* v7.213 C++ (S03) */
EXT static int netprofile_source(uintptr_t base,int32_t *event,ProfileState *s){
 return u3x_net_profile_source(base,event,s);}   /* v7.144 C++ */
static int k46_op4(uintptr_t base,ProfileState *s,int32_t *event,uint8_t *l,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *pr);   /* agent B b046 */
static int k46_draw(uintptr_t b,uint64_t *r);   /* agent B b046 */
static void k49_booster(uintptr_t base,ProfileState *s,uint8_t *l,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *pr,int32_t row);   /* agent B b049 */
static void k49_kickback(uintptr_t base,ProfileState *s,uint32_t user,int coop,int32_t row);   /* agent B b049 */
static void k49_coopmod(uintptr_t base,ProfileState *s,uint32_t user,uint32_t wid,uint8_t *mods,uint32_t n,int32_t row);   /* agent B b049 */
EXT static int boosters_source(uintptr_t base,int32_t *event,ProfileState *s){
 return u3x_boosters_source(base,event,s);}   /* a004 / a021, v7.191 C++ */

/* ===== a021: the weapon page's stats bars =====
 * The panel next to the weapon list draws its bars (Accuracy, Rate of Fire ...) for the weapon the list names, and PS4's list
 * never names one, so they stayed empty. The answer (question 11) for the row under the cursor: asked with 0x1720a1ed the id
 * of its weapon, asked with 0xa1443de7 whether the weapon is still locked; asked at [0x13], answered at [14].
 * The row's weapon: byte index table 0x1b6a630 (count at 0x1b6a6b0) into the list 0xe77d8fba (byte 0x17d9994 set) or
 * 0xa94f33c0, entries from +8, 0x28 apart.
 * The list gets kind 0xcf with tag 0x4c414ea2; all its other questions go to the game's own list (behind the t001 test).
 * The co-op weapon list has no such panel. Switch U3MP_WEAPON_OP11=0 (ea[1] bit 6). Diagnostics: ea[114] answers, ea[115]
 * retags. */
static uint8_t *sym_table(ProfileState *s,uint32_t id);
EXT static void retag_comp_weapon(uint8_t *page){
 if(X.ea[1]&0x40u)return;
 if(*(uint32_t*)(page+8)!=0x6d627b29u)return;   /* PAGE_COMP_WEAPON */
 X.ea[115]+=u3x_retag_items(page,0xa2,0x4c414ea2u);}   /* v7.119 C++ */
__attribute__((visibility("hidden"))) int u3x_comp_weapon_source(uintptr_t base,int32_t *ev,void *s);
EXT static int comp_weapon_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_comp_weapon_source(base,event,s);}   /* r2 G23 */
/* PS3 f_79a604(textdb,buf,size,id,value,0) = PS4 0xf32e00: a text entry with its number filled in. */
static void text_num(uintptr_t base,ProfileState *s,char *buf,uint32_t size,uint32_t id,int32_t v){
 void (*tn)(uintptr_t,char*,uint32_t,uint32_t,int64_t,int64_t)=(void(*)(uintptr_t,char*,uint32_t,uint32_t,int64_t,int64_t))s->natives[NATIVE_TEXT_NUM];
 buf[0]=0;if(tn)tn(base+0x17026b8,buf,size,id,v,0);}
/* LIST_MEDAL_STREAKS (Medal Kickback) on PAGE_MEDAL_STREAKS: PS4 0x44 is a stub (0x7667e0); PS3
 * f_331e6c. Row 0 is "None", row n is the n-th kickback whose flags match the loadout (flag 2 in
 * the co-op loadout 4, else 1). Kickback table: symbol 0xd9f6ada2 {count, entries}; PS3 entries
 * 0x1c bytes, PS4 0x28 (+0 id, +4 name, +8 medal cost, +0xc tier count, +0x18 tiers, +0x20 flags;
 * tiers 0x18 bytes, stride from PS4 0x74fc10: +0 icon id, +4 description, +8 duration float). Selection = 0x17d998c (PS3 0x1232a84),
 * set by the PS4 loadout screen. Equipped kickback = loadout item 7. */
/* ===== a005: the pictures of the medal kickback rows =====
 * A row shows the picture of its kickback at the player's level at slot 0xf5a294f3 (the first row and an empty one "None",
 * 0x19d9ea44; a picture the UI does not have 0x91fb026b), and at slot 0 one sign, the first that fits:
 *   the kickback the loadout uses (loadout item 7)   check mark 0x08208d0a
 *   new for the player                               "!" (type 47)
 *   by its unlock status                             1: 0xc2bb8920, 2: 0x83817313, 3: 0x7bebc95f
 * Fields on PS4: the levels' pictures start at entry +0x18, 0x18 apart.
 * Two things are safer than in the game: ids the UI table does not have are skipped (they crash the text drawing, see
 * set_icon_safe), and a level below 0 counts as 0.
 * Switch U3MP_KICKBACK_ICONS=0 (ea[0] bit 4). Diagnostics: ea[16] row icons, ea[17] checks, ea[18] "!", ea[19] status icons. */
static void set_icon_safe(uintptr_t base,int32_t *event,uint32_t id);
EXT static int kickback_source(uintptr_t base,int32_t *event,ProfileState *s){
 return u3x_kickback_source(base,event,s);}   /* a005, v7.205 C++ */

/* Icon fill that skips ids missing from the UI material table (the net level is not loaded on
 * PS4 yet; a type-3 image with index -1 crashes the text draw, see the TAB passthrough). */
static void set_icon_safe(uintptr_t base,int32_t *event,uint32_t id){if(icon_index(base,id)>=0)set_icon(base,event,id);}
static void set_lock_overlay(int32_t *event){
 event[2]=0x2f;event[3]=0;event[4]=0;event[5]=0;event[6]=0;event[7]=-1;event[8]=0;event[9]=-1;event[10]=0;event[11]=-1;event[12]=0x3f800000;}
/* Co-op weapon table: symbol 0x556e3fb5 {count, entries}; PS3 entries 0xc {id, mods*, nmods},
 * PS4 0x18 {+0 id, +8 mods*, +0x10 nmods} (0x767a60/0x5b3e40). Mod entries 0x14 bytes, +0 mod bit.
 * Weapon defs: hashed symbol 0x61d589d9 {u32 n, u32 keys*, defs**}, def +4 name (PS3 f_6ce8b4,
 * inlined on PS4 in 0x767a60). */
static uint8_t *coop_weapon(ProfileState *s,uint32_t idx){
 return u3x_coop_weapon(s,idx);}   /* v7.185 C++ */
static int32_t coop_weapon_count(ProfileState *s){
 return u3x_coop_weapon_count(s);}   /* v7.185 C++ */
static uint8_t *weapon_def(ProfileState *s,uint32_t id){
 return u3x_weapon_def(s,id);}   /* v7.185 C++ */
/* Mod bit -> icon id via symbol 0x36a4c63b (PS3 f_6cdd7c, PS4 0x7680f0 op 4). */
static uint32_t mod_icon(ProfileState *s,uint32_t bit){
 return u3x_mod_icon(s,bit);}   /* v7.185 C++ */
static int unlock_status(uintptr_t base,ProfileState *s,uint32_t user,uint32_t id,uint32_t mod){
 return u3x_unlock_status(base,s,user,id,mod);}   /* v7.185 C++ */
EXT static void money_text(uintptr_t base,ProfileState *s,int32_t *event){
 u3x_money_text(base,s,event);}   /* v7.185 C++ */
/* LIST_COOP_WEAPON (0xa6, PS4 stub; PS3 f_338ab8): pick the co-op weapon, stored in 0x17d9998
 * (PS3 0x1232aa0), then refresh the 3D preview and open the co-op weapon mods page. */
EXT static int coop_weapon_source(uintptr_t base,int32_t *event,ProfileState *s){
 return u3x_coop_weapon_source(base,event,s);}   /* v7.185 C++ */
/* LIST_COOP_WEAPON_MODS (0xa7): the mods of the picked co-op weapon, on and off. The mods of a weapon are bits in the profile
 * byte +0x1534+weapon; the picked weapon is at 0x1b6ae68. Nothing is bought here. */
EXT static int coop_mods_source(uintptr_t base,int32_t *event,ProfileState *s){
 return u3x_coop_mods(base,event,s);}   /* v7.153 C++ */

/* LIST_MISSIONS (0xd9, PS4 stub; PS3 f_346e4c). Missions object 0x17da200 + user*0x1018 (PS3
 * 0x1233980 + user*0xa14), user 0x17c23a0 (as PS4 OnButton 0x64fa08): +0x1004 user, +0x100c set,
 * +0x1010 selected row. Mission sets: symbol 0x4360c988 (PS4 cache 0x1b6d360, see 0x772950),
 * {count, sets}, sets 0x20 bytes {+0 id, +8 count, +0x18 missions}; missions 0x4c bytes (same on
 * both): +0 id, +4 name, +8 description, +0x10 kind, +0x14 target, +0x18 games, +0x20 level,
 * +0x24 reward, +0x44 cost. Profile: active mission +0x1864, its start time +0x1868, progress
 * +0xf4c, completed bits +0xecc (PS3 data +0x161c/+0x1620/+0xd04/+0xc84). */
#define MISSION_SET(s) (*(int32_t*)((uint8_t*)(s)+0x3904)) /* PS3 0x123384c */
static uint8_t *mission_obj(uintptr_t base){return u3x_mission_obj(base);}   /* v7.189 C++ */
static uint8_t *mission_profile(uintptr_t base){return u3x_mission_profile(base);}
static uint8_t *mission_set(uintptr_t base,ProfileState *s,int32_t set){return u3x_mission_set(base,s,set);}
static int32_t mission_seconds_left(uint8_t *pr){return u3x_mission_seconds_left(pr);}
static int mission_done(uint8_t *pr,uint32_t id){return u3x_mission_finished(pr,id);}
EXT static int missions_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_missions_source(base,event,s);}   /* x039, v7.189 C++ */
/* The treasure sets and the treasures of one set (PAGE_NET_TREASURE_SETS 0xda577fac, treasure list page 0xecfa738a); PS4's
 * own list (0xd4) is empty.
 * Sets: symbol 0xf1f296cb, a count and 0xc-byte entries: +0 id, +4 name, +8 group. Treasures: symbol 0xb114fe00, 0x68-byte
 * entries on PS4: +0 name, +0x10 id, +0x14 description, +0x28 set. The player owns treasure n when profile byte
 * +0xacc + n is set. The lists' own buffers are at state+0x3a00.
 * Not there: the line with a set's reward (0xe353b9c3) and the line with map and mode. */
/* v7.202 C++: the treasure lists are u3x_treasures_source / u3x_treasure_items_source (state +0x3a00) */
static uint8_t *sym_table(ProfileState *s,uint32_t id){return u3x_sym_table(s,id);}
EXT static int treasures_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_treasures_source(base,event,s);}
EXT static int treasure_items_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_treasure_items_source(base,event,s);}
static uint8_t *custom_map(uintptr_t base,ProfileState *s,int32_t *gametype){return u3x_custom_map(base,s,gametype);}   /* v7.213 C++ (G38) */
EXT static int custom_load_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_custom_load_source(base,event,s);}   /* v7.213 C++ (G38) */
/* v5.43 PAGE_LOBBY widget 8 (enum 0x30, "|R2| Change Team" under the party box; PS3 f_337a58, PS4 0x754d30, which is complete
 * native code). PS3 takes the game from the NetMenuHost's current entry (f_32b000(host)). PS4 instead looks the entry up by
 * the selected net game's type, reading the net game index from 0x17cb060+0x661c. That index is not set in the LAN lobby
 * (same cause as the v5.39 card difficulty), so the native falls back to host entry 0, whose team count (0xf985c7b6
 * +0xc) is < 2, and draws nothing. Run the native with the custom game's selection (0x17d167c, see custom_map) as the net game
 * index for the duration of the call, only while that index is unset. U3MP_R2_TEAM=0 (RS2 0x4000000) leaves the widget native.
 * Counters at rw2+0x31d0 X.r2: [0] calls, [1] calls with the index substituted, [2] last op, [3] last index used. */
EXT static int r2_team_source(uintptr_t base,int32_t *event,ProfileState *s){
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source||*(uint32_t*)(source+0x1c)!=0x4c414e30)return 0;
 if(native_gate_closed(base,event))return 1;   /* agent A a017: native enum 0x30 is gated by PS4 0x76403e..0x76405f (t001 rule) */
 /* v5.46: the retagged widget is asked before MP data exists (front end, 11.8 s after boot): the native then refreshes the
  * empty NetMenuHost (0x7503c0), whose net game table lookup (0x3b9a067d) is still null -> fault at 0x7503fb. Run the native only
  * in custom-game mode (0x17d603c == 2) with the net game table loaded; otherwise answer what the native answers outside
  * that mode (value 0, empty text) without touching the NetMenuHost. X.r2[1] high half counts these early calls. */
 if(*(uint32_t*)(base+0x17d603c)!=2||!sym_table(s,0x3b9a067d)){event[1]=0;set_text(event,"");X.r2[1]+=0x10000;u3x_ctr_text(base,s,event,0);return 1;}   /* custom-team-r2 */
 int16_t *ngi=(int16_t*)(base+0x17cb060+0x661c);int16_t keep=*ngi,sel=*(int16_t*)(base+0x17d167c);
 int sub=keep<0&&sel>=0;X.r2[0]++;X.r2[2]=(uint32_t)event[0];
 if(sub){*ngi=sel;X.r2[1]++;}X.r2[3]=(uint32_t)(int32_t)*ngi;
 {uint8_t *pf=*(uint8_t**)(base+0x17dd610u);int32_t op=event[0],before=pf?*(int32_t*)(pf+0x77c):0;   /* custom-team-change: the choice before */
 ((void(*)(int32_t*))(base+0x754d30u))(event);
 u3x_ctc_r2(base,s,op,before);u3x_ctr_text(base,s,event,1);}   /* custom-team-change / custom-team-r2: boot.log lines when the choice, its state or the label text changes */
 if(sub)*ngi=keep;
 (void)s;return 1;}
/* OnButton 0xea1f40c5 (take the selected mission): PS3 Menu::OnButton -> f_34d328, then save.
 * PS4 still shows that dialog (0x64d57b) but dropped the handler. Not ported: the notification,
 * the start time (+0x1868, only used by timed missions) and the cost (PS3 f_5b764). */
EXT static void mission_take(uintptr_t base,ProfileState *s){
 uint8_t *mo=mission_obj(base),*pr=mission_profile(base);if(!pr)return;
 uint8_t *set=mission_set(base,s,*(int32_t*)(mo+0x100c));if(!set)return;
 if(!u3x_take_mission(mo,pr,set,*(uint32_t*)(mo+0x1010),(uint8_t(*)(uint8_t*,uint8_t*,int))s->natives[NATIVE_MISSION_CAN],mission_done,(int64_t(*)(int64_t*))*(uintptr_t*)&X.eb[4]))return;   /* v7.115 C++ */
 mp_publish(base,s,mp_obj(base,*(uint32_t*)(base+0x17c23a0)&3));}  /* PS3 OnButton 0xea1f40c5: f_34d328 ok -> f_35847c */

/* Clan Tag (LIST_PROFILE row action 0xb69ea58b -> click registration 0x672c50, a RET stub on PS4).
 * PS3 f_288828 opens the system keyboard titled with text 0x639e0fa8 and stores the result in the
 * player profile (PS3 profile+0x878; the PS4 LIST_PROFILE source reads it as 4 chars at
 * profile+0xac0, profile = *(0x17dd610) + user*0x7b00, user = 0x17bf714 or 1 if 0x17bde75). The
 * PS4 system keyboard is the IME dialog the LAN profile name already uses; phase 3 marks the clan
 * tag dialog, polled from the party box every frame. */
static uint8_t *player_profile(uintptr_t base){return u3x_player_profile(base);}   /* r2 S07 C++ */
EXT static void clan_tag_open(uintptr_t base,ProfileState *s){
 u3x_clan_tag_open(base,s);}   /* v7.142 C++ */
EXT static void clan_tag_poll(uintptr_t base,ProfileState *s){
 u3x_clan_tag_poll(base,s);}   /* v7.142 C++ */
/* ===== a002: "Delete Profile" on the LAN profile page =====
 * The page offers "Delete Profile" (action 0x6d6ad418) only while a profile is selected; the game reads that from the word
 * at 0x1b6a400 (the row number; 0 = none). The helper's profile list replaced the list that wrote it, so it writes the word
 * itself.
 * Pressing the button asks "Are you sure you want to delete the selected profile?" (0x1e01f666, Yes = action 0xda18d7d3,
 * No = action 0xf99fbf09). Yes deletes the profile and clears the word.
 * The profiles are the helper's own files: the names in /data/u3-lan-profiles.v1, the progress of each in
 * /data/u3-lan-mp[-coop]-<slot>.v1, sealed with its name. Deleting takes the name out, moves the files of the later slots
 * down by one and empties the one left over (an empty file reads as a new profile; only the cinema build can remove a file).
 * Switch U3MP_LAN_DELETE=0 (ea[0] bit 1). Diagnostics: ea[8] dialogs shown, ea[9] deletes, ea[10] last deleted index + 1. */
static void ol_profile_deleted(ProfileState *s,uint32_t idx,uint32_t count);   /* agent B b006 */
static void ol_tick(uintptr_t base,ProfileState *s);   /* agent B b006: community server transport, per-frame (kind 16) */
__attribute__((visibility("hidden"))) void u3x_lan_delete_profile(uintptr_t base,void *s,uint32_t action);
EXT static void lan_delete_profile(uintptr_t base,ProfileState *s,uint32_t action){u3x_lan_delete_profile(base,s,action);}   /* r2 G28 */
/* PS4 0x672450, the catch-all of the menu's click registrations (id 0, called by Menu::OnButton
 * 0x64ce90 for every action), is a RET stub; PS3 f_28dbf8 handles these actions there. Only the
 * in-menu, non-online cases are ported. event[0] = action id. */
/* ===== a010: the quit count =====
 * A player who leaves through the multiplayer page while a match is on gets one more quit in the record: the in-match flag
 * (profile byte +0x7a0; set at match start, cleared at a normal end) is cleared, the quit counts go up by one, the profile
 * is saved and the other PCs get the new player info (both local users).
 * Switch U3MP_A010=0 (ea[1] bit 1): no quit count. Diagnostics: ea[37] quits counted. (v7.256: the answer of the Message of
 * the Day is gone with the whole Message of the Day, owner 2026-11-24.) */
EXT static void mp_quit119(uintptr_t base,ProfileState *s){u3x_mp_quit(base,s);}   /* v7.213 C++ (G32) */
__attribute__((section(".text.ext"),noinline)) static int rpm_catch(uintptr_t base,ProfileState *s,uint32_t id);
__attribute__((visibility("hidden"))) void u3x_vc_action(uintptr_t base,const int32_t *ev);__attribute__((visibility("hidden"))) void u3x_vc_frame(uintptr_t base,void *s,void (*log)(uintptr_t,const char*));__attribute__((visibility("hidden"))) void u3x_vc_party_image(uintptr_t base,int32_t *ev);   /* v7.228 #81 voice chat (C++); v7.233 the speaker picture */
__attribute__((visibility("hidden"))) void u3x_split_guest_badge(uintptr_t base,int32_t *ev,void *s);   /* splitscreen 2026-12-10: the guest row's rank badge (u3x_fixes.cpp) */
EXT static void catch_all(uintptr_t base,int32_t *event,ProfileState *s){
 u3x_vc_action(base,event);u3x_menu_action(base,event,s);}   /* v7.142 C++; v7.228 #81: voice rows (Mute / Unmute) */
/* PS3 0x28dbf8 case 0xcd127c29 (Splitscreen): with no second user available (splitscreen manager
 * 0x125ef1c +0x24 clear) and splitscreen not active (f_383ff8), it shows dialog 0x7c31f4d0 with
 * title 0xc6467f2d. PS4 has no splitscreen manager or second-user selection ("Select Second User"
 * is absent), so that is the branch a single-user PS4 build takes. Issue 31: the PS4 build keeps the
 * second-user record (0x17f2f98) and its splitscreen code; with the runtime's second player pad
 * connected the row signs a second local player in (or out), see u3x_splitscreen_row. */
static void splitscreen(uintptr_t base,ProfileState*s){u3x_splitscreen_row(base,s);}   /* r2 S09 C++; issue 31: second player joins/leaves */
/* PS3 0x28dbf8 case 0x7d593924: mode 2 (custom game), refresh NetMenuHost, select net game 0
 * with mode 0xc, select the first game type and open PAGE_LOBBY. The party broadcast (message
 * 0x110 to party members) is skipped: a LAN host starts alone. */
EXT static void custom_game(uintptr_t base,ProfileState*s){
 u3x_custom_game(base,s);}   /* v7.140 C++ */
/* ---- MP profile persistence: runtime side (see MP_MAGIC above) ----
 * PS4 profile object (0x7b00, *(0x17dd610) + user*0x7b00; PS3 0x7980 at *(0x1248638)): offsets
 * are PS3 + 0x180 past the record start, checked against PS4 0x77ee10 / 0x77ee70 / 0x77eed0 /
 * 0x780cc0 / 0x7800d0. Only the 0x2828 record at +0x248 is stored; everything else in the object
 * is runtime state and is never written or read: +0x000..+0x247 (object header, grew by 0x180 on
 * PS4: 64-bit fields), +0x2a70 online copy and +0x5298 LAN copy (scratch the publish refills from
 * the live record), +0x7ac0 player name, +0x7ae4 publish state, +0x7ae8 load state, +0x7af0 publish
 * thread handle (PS3 +0x7970), +0x7af8 pending-publish flag, +0x7afc slave/user byte, +0x7afd
 * publish-suppress flag. */
#define MP_OBJ_STRIDE 0x7b00u
#define MP_LIVE 0x248u          /* PS3 +0xc8 */
#define MP_LAN_COPY 0x5298u     /* PS3 +0x5118 */
#define MP_PUBLISH_STATE 0x7ae4u /* PS3 +0x7964: 1 busy, 0 ok, 2 failed */
#define MP_LOAD_STATE 0x7ae8u   /* PS3 +0x7968: 3 = loaded (the inline lazy default and every save test it) */
#define MP_THREAD 0x7af0u       /* PS3 +0x7970 */
#define MP_SLAVE 0x7afcu        /* PS3 +0x797c (also the unlock-manager user of this object) */
#define MP_SUPPRESS 0x7afdu     /* PS3 +0x797d, set by f_355640 = PS4 0x77ee70 */
#define MP_SAVE_COUNT (MP_LIVE+0x674u) /* PS3 obj+0x73c, incremented by every publish */
/* Native PS4 counterparts, called at base+address after an original-bytes check (the natives
 * table is full: 64 slots, 53..62 taken, Probe sits right after it at state+1280). */
#define MP_FN_RESET 0x780cc0u    /* f_3587e4(obj, apply): all three records to defaults, states 0 */
#define MP_FN_SLAVE 0x77ee70u    /* f_355640(obj, isSlave, suppress) */
#define MP_FN_VALIDATE 0x77fb80u /* f_356198(obj): loadout check; empty/locked items -> defaults, weapons via 0x7bebb0 */
#define MP_FN_NOTIFY 0x7bd0b0u   /* f_38c280(unlock mgr 0x17f3068, user) */
typedef struct { uint32_t starts,load_ok,load_missing,load_bad,saves,save_ok,save_fail,refused;
 uint32_t last_slot,last_error,page_saves,match_saves,last_count,last_page,last_event,bound_slot; } MpProbe;
static MpProbe *mp_probe(ProfileState *s){return (MpProbe*)((uint8_t*)s+0x2f00);}   /* state+0x2f00..+0x2f40 */
static int mp_code_is(uintptr_t base,uint32_t off,const char *hex12){
 const uint8_t *c=(const uint8_t*)(base+off);
 for(unsigned i=0;i<12;i++){unsigned hi=hex12[2*i],lo=hex12[2*i+1];
  unsigned v=((hi<='9'?hi-'0':hi-'a'+10)<<4)|(lo<='9'?lo-'0':lo-'a'+10);if(c[i]!=v)return 0;}
 return 1;
}
static int mp_natives_ok(uintptr_t base){
 return mp_code_is(base,MP_FN_RESET,"554889e54156534189f64889")&&mp_code_is(base,MP_FN_SLAVE,"554889e54156534189d64889")
  &&mp_code_is(base,MP_FN_VALIDATE,"554889e54157415641554154")&&mp_code_is(base,MP_FN_NOTIFY,"554889e54157415641554154");
}
static uint8_t *mp_obj(uintptr_t base,uint32_t user){
 uint8_t *a=*(uint8_t**)(base+0x17dd610);return a&&user<4?a+(size_t)user*MP_OBJ_STRIDE:0;
}
static int mp_write_all(ProfileState *s,int fd,const uint8_t *p,size_t n){
 while(n){int64_t w=plat_write(s,fd,p,n);if(w<=0||(uint64_t)w>n)return 0;p+=w;n-=(size_t)w;}
 return 1;
}
static int mp_read_all(ProfileState *s,int fd,uint8_t *p,size_t n){
 while(n){int64_t r=plat_read(s,fd,p,n);if(r<=0||(uint64_t)r>n)return 0;p+=r;n-=(size_t)r;}
 return 1;
}
/* ===== online-profile op01 (scratch/online-profile): the online identity and the server's profile ===== */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
typedef struct { const char *name; const uint8_t *rec; volatile uint32_t *state; } OnpSrc;
static OnpSrc onp_src EXT_BSS;    /* filled by the community sign-in thread: account name, big-endian record, 0 none 1 ready 2 no profile 3 failed */
static uint8_t onp_on EXT_BSS;    /* 1 while the online backend's profile is the loaded one: online slot file + account name in the seal */
static uint32_t onp_eb2_saved EXT_BSS;   /* op05: l001 switch bits 16..19 as built (+0x100 = saved) */
EXT static int onp_online(void){return onp_on;}
/* op05/op06: online the profile is shown as the server holds it for rank, XP, cash, treasures, co-op star and paw (l001 parts 17..19
 * off: L01_ON reads the byte at run time); unlock-all (bit16 + the store bool) stays on everywhere (user decision 2026-11-02). */
EXT static void onp_overrides(uintptr_t base){
 if(!(onp_eb2_saved&0x100u))onp_eb2_saved=0x100u|((X.eb[2]>>16)&0xfu);
 if(onp_on){X.eb[2]|=0xeu<<16;X.ec[116]=1;}   /* op06: bits 17..19 only; bit16 (unlock all) and the store bool stay on */
 else{X.eb[2]=(X.eb[2]&~(0xeu<<16))|((onp_eb2_saved&0xeu)<<16);X.ec[116]=0;}}
/* u32 fields of the 0x2828 record (scratch/online-profile/u32_fields.json: PS3 f_3627bc reads, PS4 profile-object DWORD reads,
 * the 5 x 12-word loadout table from +8 (16 name bytes then 8 words), +0xf8 selected loadout, the stat block 0x4f0..0x67c,
 * op05: medal counts +0xfc..+0x2ff (u16 pairs per word, PS4 0x5ada60) and the owned-item bits +0x11c8..+0x124f (PS4 0x7bba70)).
 * Everything else is copied as bytes (clan tag +0x878, loadout names, medal counts, row masks). op04 */
EXT static void onp_be2le(uint8_t *d,const uint8_t *s){u3x_record_swap(d,s);}   /* r2 S05 C++ (private) */
/* PS3 f_7a593c: ND's LZ stream -> record; the decoded size, 0 on a bad stream */
EXT __attribute__((unused)) static uint32_t onp_lz(const uint8_t *s,uint32_t n,uint8_t *d,uint32_t cap){
 return u3x_lz_decode(s,n,d,cap);}   /* v7.114 C++ */
/* "/data/u3-lan-mp-online-<account>.v1" (+ ".tmp"): one file per account for competitive and co-op, as the server key
 * profile.86 is one per online id; the name matches the runner's u3-lan-mp*.v1 glob so it survives between launches (op02) */
static void onp_path(char out[PLAT_PATH(48)],int tmp){static const char p[]=PLAT_DATA_DIR "/u3-lan-mp-online",tl[]=".v1",tm[]=".tmp";unsigned n=0;for(unsigned i=0;p[i];i++)out[n++]=p[i];
 if(onp_src.name&&onp_src.name[0]){out[n++]='-';for(unsigned i=0;i<16&&onp_src.name[i];i++){char c=onp_src.name[i];out[n++]=((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='-'||c=='_')?c:'_';}}
 for(unsigned i=0;tl[i];i++)out[n++]=tl[i];if(tmp)for(unsigned i=0;tm[i];i++)out[n++]=tm[i];out[n]=0;}
static const char *onp_hname(ProfileState *s,uint32_t slot){return (onp_on&&onp_src.name&&onp_src.name[0])?onp_src.name:s->profiles.names[slot-1];}
/* the one identity of the lobby: the account name on the online path, the chosen LAN profile name otherwise (op02) */
static const char *onp_id(ProfileState *s){
 if(!onb_lan_flag()&&onp_src.name&&onp_src.name[0])return onp_src.name;
 return (s->profiles.selected&&s->profiles.selected<=s->profiles.count)?s->profiles.names[s->profiles.selected-1]:"Player";}
/* the online id into the game's local player name (net +0x3b8), after the LAN profile name was put there */
EXT static void onp_name_apply(uintptr_t base){
 if(onb_lan_flag()||!onp_src.name||!onp_src.name[0])return;
 char *dst=(char*)(base+0x17d6010);unsigned n=0;for(;n<16&&onp_src.name[n];n++)dst[n]=onp_src.name[n];dst[n]=0;X.ec[100]++;}
#pragma clang section text="" rodata=""
/* PS3 f_3571c8: open/write/close of the sealed LAN copy. Temporary file + rename, then the same
 * in-place fallback as the name store (a sync client can hold the target on Windows). */
EXT static int mp_write(uintptr_t base,ProfileState *s,uint32_t slot,const uint8_t *record){
 char path_[PLAT_PATH(48)],tmp_[PLAT_PATH(48)];int coop=*(uint8_t*)(base+0x17d6065)!=0;
 if(onp_on){onp_path(path_,0);onp_path(tmp_,1);}else{u3_mp_path(path_,slot,coop,0);u3_mp_path(tmp_,slot,coop,1);}   /* op01 */
 MpFileHeader h;u3_mp_seal(&h,onp_hname(s,slot),record);
 for(int attempt=0;attempt<2;attempt++){
  const char *target=attempt?path_:tmp_;
  int64_t fd=plat_open(s,target,0x601,0600);
  if(fd<0)continue;
  int ok=mp_write_all(s,(int)fd,(const uint8_t*)&h,sizeof(h))&&mp_write_all(s,(int)fd,record,MP_RECORD_BYTES);
  if(plat_close(s,(int)fd)<0)ok=0;
  if(!ok)continue;
  if(attempt||plat_rename(s,tmp_,path_)==0)return 1;
 }
 return 0;
}
/* PS3 f_35750c: read the slot file into the LAN copy and check it. 1 valid, 0 missing, -1 bad. */
EXT static int mp_read(uintptr_t base,ProfileState *s,uint32_t slot,uint8_t *record){
 char path_[PLAT_PATH(48)];if(onp_on)onp_path(path_,0);else u3_mp_path(path_,slot,*(uint8_t*)(base+0x17d6065)!=0,0);   /* op01 */
 int64_t fd=plat_open(s,path_,0,0);
 if(fd<0)return 0;
 MpFileHeader h;int ok=mp_read_all(s,(int)fd,(uint8_t*)&h,sizeof(h))&&mp_read_all(s,(int)fd,record,MP_RECORD_BYTES);
 plat_close(s,(int)fd);
 return ok&&u3_mp_valid(&h,onp_hname(s,slot),record)?1:-1;
}
/* PS3 f_35847c (NetPlayerData publish), LAN branch, written synchronously. */
EXT static int mp_publish(uintptr_t base,ProfileState *s,uint8_t *obj){
 return u3x_publish(base,s,obj);}   /* v7.143 C++ */
/* LAN start: both profiles are reset to the game's defaults, then the chosen profile's file is read. A valid file becomes
 * the live record; without one the defaults stay (with the default weapons, PS4 0x7bebb0). Either way the profile counts as
 * loaded (load state 3), and at the end its loadouts and unlocks are checked. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* the online path's profile into the LAN copy: 1 = the record the server returned (cached in the slot file); anything else
 * (404, no answer, bad body, no sign-in) sets onp_fail and the startup stops (op03: PS3 f_2966f0 0x297a08, error 0x211932d3) */
/* v7.60 so01: PS3 f_3626a8 (record defaults, the version-mismatch / no-profile case of f_365178) = PS4 inline 0x77d5f6..0x77d682
 * on profile +0x248: version 0x56, the rest zero, +0x504 from the 0xc27df04c entry (0x11f2bf0), seven default ids, +0x1628 0.5f */
static uint8_t onp_new EXT_BSS;
EXT static void onp_defaults(uintptr_t base,uint8_t *r){
 clear(r,MP_RECORD_BYTES);   /* v7.114 C++ */
 u3x_record_defaults(base,r,MP_RECORD_VERSION,(const uint32_t*const*)((uint32_t**(*)(uint32_t))(base+0x11f2bf0u))(0xc27df04cu));}
/* v7.64 pu01: the server's record as it came (big-endian, unsealed), once per run, before anything is saved back */
static uint8_t pu_backed EXT_BSS;
EXT static void pu_backup(ProfileState *s,const uint8_t *be){
 if(pu_backed||!onp_src.name||!onp_src.name[0])return;pu_backed=1;
 static const char p[]=PLAT_DATA_DIR "/u3-lan-mp-online-",tl[]="-server-backup.v1";char path_[PLAT_PATH(64)];unsigned n=0;
 for(unsigned i=0;p[i];i++)path_[n++]=p[i];
 for(unsigned i=0;i<16&&onp_src.name[i];i++){char c=onp_src.name[i];path_[n++]=((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='-'||c=='_')?c:'_';}
 for(unsigned i=0;tl[i];i++)path_[n++]=tl[i];path_[n]=0;
 int64_t fd=plat_open(s,path_,0x601,0600);if(fd<0)return;
 mp_write_all(s,(int)fd,be,MP_RECORD_BYTES);plat_close(s,(int)fd);}
EXT static int onp_load(uintptr_t base,ProfileState *s,uint32_t slot,uint8_t *rec){
 uint32_t st=onp_src.state?*onp_src.state:0;X.ec[101]=st;
 if(st==1&&onp_src.rec){pu_backup(s,onp_src.rec);onp_be2le(rec,onp_src.rec);X.ec[102]++;mp_write(base,s,slot,rec);return 1;}   /* the server's copy; the online slot file keeps it */
 if(st==2){onp_defaults(base,rec);if(!onp_new)onp_new=1;return 1;}   /* v7.60 so01: no profile yet (404 or empty 200 three times, or version / seal refused; v7.252): defaults, load state 3, as PS3 0x365084 */
 onp_fail=1;X.ec[115]++;return 0;}
#pragma clang section text="" rodata=""
/* ===== end op01 glue ===== */
EXT static void mp_profile_start(uintptr_t base,ProfileState *s){u3x_mp_profile_start(base,s);}   /* r2 S05 C++ (private) */
/* Saves the profile when the player leaves a page that can change it, which PS4 no longer does. ev = {event, page id}:
 * events 2 to 4 of PAGE_NET_PROFILE 0xe0c0028b, PAGE_MULTIPLAYER_CUSTOMIZE_CHARACTER 0xe13ed766 and PAGE_MISSIONS
 * 0xdfdb36fa; events 3 and 4 of PAGE_COMP_WEAPON_MODS 0x35957e36 and PAGE_COOP_WEAPON_MODS 0xba7ae3b4.
 * Nothing is saved while multiplayer is off or while the word at 0x17d1868 is 2. */
EXT static void mp_page_event(uintptr_t base,ProfileState *s,const int32_t *ev){u3x_mp_page_event(base,s,ev);}   /* r2 S05 C++ (private) */
/* PS3 f_282fa4 ("Save Game Stats", enter of the post-match state; PS4 0x67cb40, vtable 0x167e570
 * slot 3): publish profile 0, then profile 1 when loaded (mp_publish refuses unloaded ones). */
EXT static void mp_match_saved(uintptr_t base,ProfileState *s){u3x_mp_match_saved(base,s);}   /* r2 S05 C++ (private) */
static void k43_step(uintptr_t b,uint32_t v);   /* agent B b043 */
static int k43_gate(uintptr_t b,ProfileState *s);   /* agent B b043 */
static void begin_startup(uintptr_t base,ProfileState*s){
 u3x_begin_startup(base,s);}   /* v7.186 C++ */
static void cin_netinit(uintptr_t base,ProfileState *s);
EXT static void startup_tick(uintptr_t base,ProfileState*s){
 u3x_startup_tick(base,s);}   /* v7.186 C++ */

static void finish(ProfileState *s){
 if(s->phase!=1)return;
 int status=((int(*)(void))s->status)();
 if(status!=2)return;
 uint32_t result=1;
 int r=((int(*)(uint32_t*))s->result)(&result);
 ((int(*)(void))s->term)();s->phase=0;
 if(r<0||result)return;
 ProfileFile next;copy(&next,&s->profiles,sizeof(next));
 char name[NAME_BYTES];if(!u3_profile_name(s->text,name)){s->error=2;return;}
 uint32_t index=0;
 for(;index<next.count;index++){
  unsigned j=0;while(j<NAME_BYTES&&name[j]==next.names[index][j]&&name[j])j++;
  if(j<NAME_BYTES&&name[j]==next.names[index][j])break;
 }
 if(index==next.count){if(next.count>=LIMIT){s->error=3;return;}copy(next.names[next.count++],name,NAME_BYTES);}
 next.selected=index+1;
 int saved=save(s,&next);   /* a store that cannot be written must not block the lobby */
 copy(&s->profiles,&next,sizeof(next));s->error=saved?0:4;s->phase=2;s->startup_phase=0;
}
/* v4.86 the return of a dead local player. PS4 has no code left for it, so nobody came back after dying.
 * It runs once a frame for both local players, from two hooks: kind 18 during the match (PS4 0x72628e; also while the match
 * loads) and kind 17 between rounds and after the match (0x722e7f; there a player who is leaving, +0x5e4, is skipped).
 * What the player sees: after dying the picture fades out, the levels around the next place are loaded, the player stands
 * there and the picture fades in again. A dead body goes 0.5 s before the respawn time is over.
 * A new player needs a request to appear that is newer than the death. The steps are in +0x7c0: 0 ask for the levels around
 * the place, 1 wait for them, 2 put the player there.
 * Fields of the net player: +0x10 / +0x18 handle of the character, +0x1e8 screen, +0x21c team, +0x39c time of death, +0x3a0
 * time of the last appearance, +0x3a8 time of the request, +0x3b4 the place, +0x420 request open, +0x424 the place's number,
 * +0x60 / +0x61, +0x5f9, +0x770, +0x7c0 step, +0x7c4. Net time: 0x17b4ca4.
 * Fade: event 0xa1a13050 {F32 fade, I32 screen} to the net game process (handle 0x1b3ee38); it keeps the value at
 * +0x19c + screen * 4.
 * Not there: the time-played statistic and "respawn at a place" (+0x60), which nothing in the game asks for.
 * State at s+0x3d40: [0] u8 "appear now", read by the stub at 0x787b73, then u32 words.
 * Second block at s+0x3d78 (RS2): [0] mode bits (bit 0, on by default: only this code makes players appear, the host's
 * answer 0x787a00 just stores the request, U3MP_PS3_SPAWN=0 clears it; bit 1: no fades; bit 2, debug: the player always
 * counts as out of bounds), [1] players put there by the host's answer, [2] runs of kind 18, [3] fades sent, [4] last fade
 * (screen << 31 | value bits >> 1), [5] levels still loading, [6] missing levels not waited for (level state 0xc), [7] no
 * place found (the game's own code would stop there), [8] result of the last step 2, [9] players put there by step 2,
 * [10] out-of-bounds kills, [11] fixed cameras, [12] follow cameras. */
#define RS(s) ((uint32_t*)((uint8_t*)(s)+0x3d40))
#define RS2(s) ((uint32_t*)((uint8_t*)(s)+0x3d78))
static int handle_obj_valid(uint8_t *h){return u3x_handle_obj_valid(h);}   /* v7.212 C++ */
static uint8_t *handle_obj(uint8_t *h){return u3x_handle_obj(h);}   /* v7.212 C++ */
static int32_t net_now(uintptr_t base){return u3x_net_now(base);}   /* v7.212 C++ */
static int32_t loc_now(uintptr_t base){return u3x_loc_now(base);}   /* v7.212 C++ */
static uint8_t *netgame_cur(uintptr_t base,ProfileState *s){return u3x_netgame_cur(base,(void*)s);}   /* v7.212 C++ */
static int32_t netgame_type(uintptr_t base,ProfileState *s){return u3x_netgame_type(base,(void*)s);}   /* v7.212 C++ */
static int net_coop_mode(uintptr_t base,ProfileState *s){return u3x_net_coop_mode(base,(void*)s);}   /* v7.212 C++ */
static int net_late_joining(uintptr_t base){return u3x_net_late_joining(base);}   /* v7.212 C++ */
static int np_has_effect(ProfileState *s,uint8_t *p,uint32_t h){return u3x_np_has_effect((void*)s,p,h);}   /* v7.212 C++ */
static int np_alive(ProfileState *s,uint8_t *p){return u3x_np_alive((void*)s,p);}   /* v7.212 C++ */
static uint8_t *screen_player(uintptr_t base,uint8_t *p){return u3x_screen_player(base,p);}   /* v7.212 C++ */
static uint32_t respawn_delay_bits(ProfileState *s,uint8_t *p){return u3x_respawn_delay_bits((void*)s,p);}   /* v7.212 C++ */
static int64_t f_ticks(uint32_t f,int64_t half){return u3x_f_ticks(f,half);}   /* v7.212 C++ */
static int f_positive(uint32_t f){return u3x_f_positive(f);}   /* v7.212 C++ */
static void *dc_type_object(uintptr_t base,uint32_t key){return u3x_dc_type_object(base,key);}   /* v7.212 C++ */
static int default_spawner_exists(uintptr_t base,ProfileState *s){return u3x_default_spawner_exists(base,(void*)s);}   /* v7.212 C++ */
static int spawn_locator(uintptr_t base,ProfileState *s,uint8_t *p,void *loc,uint32_t spawner,uint32_t index){return u3x_spawn_locator(base,(void*)s,p,loc,spawner,index);}   /* v7.212 C++ */
static void spawn_fade(uintptr_t base,ProfileState *s,uint8_t *p,int on){u3x_spawn_fade(base,(void*)s,p,on);}   /* v7.212 C++ */
static void spawn_region_request(uintptr_t base,ProfileState *s,uint8_t *p,uint32_t spawner){u3x_spawn_region_request(base,(void*)s,p,spawner);}   /* v7.212 C++ */
static int spawn_levels_ready(uintptr_t base,ProfileState *s,uint32_t spawner){return u3x_spawn_levels_ready(base,(void*)s,spawner);}   /* v7.212 C++ */
/* ---- v5.07: leaving the map ----
 * A map's killvis level holds one item (type 0x4d3bdd98) with a grid of small boxes; a player in a marked box is outside the
 * map. PS4 still registers the item (0x1b3ae78 = its data) but never looks at it, and its own maps have it empty. The import
 * writes it in this form: {u32 type; i32 min/max x,y,z; u8 axis[3]; f32 scale[3]; type 2 also f32 origin[3]}, then from H
 * (0x40 for type 2, 0x30 for type 1) {u32 n; ptr rows[n] at +8}, u32 number of slices, ptr slices[] at H+0x10 {u16 n; u16
 * entry[n]}. A box is found with (place - origin) * scale; a place outside min and max is not judged. An entry is {repeat <<
 * 14 | row}; a row is packed: its first byte is the value, then come run lengths, and the value changes after each run unless
 * its length is 255. A box whose value is not 0 is outside the map. The eight boxes around a place are looked at. */
static uint8_t *map_entry_cur(uintptr_t base,ProfileState *s){return u3x_map_entry_cur(base,s);}   /* v7.193 C++: the grid reader is u3x_vis_* */
EXT static int vis_oob_tick(uintptr_t base,ProfileState *s,uint8_t *p,uint8_t *pl,int32_t now,int test){return u3x_vis_oob_tick(base,s,p,pl,now,test);}
/* c002: what a player sees who joins a match late and has not appeared yet: black, as value 1. In Elimination (net game type
 * 10) nobody comes back during a round, so there the picture opens (0) for such a player (+0x5fa set) once the round is 5 s
 * old: 1500 ticks of 300 a second, from the time at *(0x17c3580)+0xc and the round's start at mgr+0x66e8.
 * Returns the fade value. U3MP_ELIM119=0 (ec[0] bit 1): always black. */
EXT static int late_join_fade119(uintptr_t base,ProfileState *s,uint8_t *p){
 return u3x_late_join_fade(base,s,p);}   /* v7.181 C++ */
/* f_363ed4 from its start to LAB_003649e0 (the camera half follows in camera_tick). Control flow as PS3:
 * every exit of the respawn/alive part except the two early returns reaches the camera half. */
static void camera_tick(uintptr_t base,ProfileState *s,uint8_t *p,int idx);
/* The cameras of a dead local player outside co-op: a fixed camera at one of the map's camera places, or one that follows
 * another player.
 * PS4: the camera places are at mgr+0x6820 (count mgr+0x6a20), found with 0x73a4e0; the camera manager of a screen is at
 * 0x1d52b80 + screen * 0x10; 0x101b530 makes a camera of type 0x1ae95e0. Fields of the net player: +0x378, +0x37c, +0x380,
 * +0x381, +0x384, +0x388, +0x390 and +0x7a0. */
static uint8_t *cam_mgr(uintptr_t base,int32_t screen){return handle_obj((uint8_t*)(base+0x1d52b80)+(int64_t)screen*0x10);}
/* PS3 f_360c28(p, idx): fixed camera at camera locator idx (coop team-1 spawner branch not ported) */
EXT static int cam_fixed(uintptr_t base,ProfileState *s,uint8_t *p,int32_t idx){return u3x_cam_fixed(base,(void*)s,p,idx);}   /* r2 G42 */
static uint8_t *np_at(uintptr_t base,int i){return *(uint8_t*)(base+0x17d5c61)?(uint8_t*)(base+0x17cb060+0x390+i*0x9c0):0;}
/* ---- v4.93 co-op: menus, watching the others after a death, picking a class ----
 * One menu object per screen: screen 0 = *(0x16e3188) (= 0x17bd080), screen 1 = 0x17bfa10. State +8 / +0xc, open popup +0x898,
 * pages on the stack +0xdb0 (the stack itself +0x8b0, u64), +0xdb4 / +0xdb8, user +0x2694. */
#define PAGE_SPOILER_SELECT 0xd3a938b7u
static uint8_t *screen_menu(uintptr_t base,int32_t screen){return u3x_screen_menu(base,screen);}   /* v7.145 C++ */
static int menu_open(uint8_t *m){return u3x_menu_open(m);}   /* v7.145 C++ */
static uint32_t menu_page(uint8_t *m){   /* v7.145 C++ */
 return u3x_menu_page(m);}
static int menu_natives_ok(uintptr_t base){
 return u3x_menu_calls_ok(base);}   /* v7.145 C++ */
/* PS3 f_269b28(menu, state), inlined on PS4 (0x6494dc..0x649525): event 0xf23970(&ev,0,0), notify 0x6534e0(m,&ev,3),
 * state, +0xdb4 = 0, +0xdb8 = 1.0, notify 0x6534e0(m,&ev,0). */
EXT static void menu_set_state(uintptr_t base,uint8_t *m,uint32_t state){
 u3x_menu_set_state(base,m,state);}   /* v7.145 C++ */
/* opens a page, also when the menu is off: the menu is started first (0x64c0a0), then the page is shown (0x651940), state 0xc */
EXT static void menu_show(uintptr_t base,uint8_t *m,uint32_t page){
 u3x_menu_show(base,m,page);}   /* v7.145 C++ */
/* PS3 f_26ad98(menu, silent): back to the previous page, or close a root menu (state 5). */
EXT static int menu_back(uintptr_t base,uint8_t *m,int silent){
 return u3x_menu_back(base,m,silent);}   /* v7.145 C++ */
/* PS3 f_26a844(menu): close (state 5) unless idle/closing. */
EXT static void menu_close(uintptr_t base,uint8_t *m){
 u3x_menu_close(base,m);}   /* v7.145 C++ */
/* "LAN" on the multiplayer choice page (action 0x73273bc7, context 0) and "Splitscreen" on the co-op choice page (action
 * 0xb7314286, context 1) open the page with the LAN profiles; PS4's own handler is empty. ev = {u32 action, u32, u64
 * context}. The byte 0x17d6065 remembers whether co-op was picked.
 * PC has no second user to choose, so nothing asks for one; there is no check for free space and no music change. The
 * page's names come from the helper's own profile list. */
EXT static void lan_choice(uintptr_t base,int32_t *ev,ProfileState *s){
 u3x_lan_choice(base,ev,s);}   /* v7.140 C++ */
/* hunter AI list (PS3 netgame mgr +0x20 {i32 id, handle} x +0x198; PS4 mgr+0x18 entries 0x18 {handle ptr, handle id,
 * u32 id at +0x10}, count mgr+0x318: the PS4 0x5f sender 0x6bd2f0 and the inlined f_35fb10 at 0x788d9c read it so) */
static uint32_t hunter_count(uintptr_t base){return u3x_hunter_count(base);}   /* v7.170 C++ */
static int32_t hunter_id(uintptr_t base,uint32_t i){return u3x_hunter_id(base,i);}
static uint32_t hunter_index(uintptr_t base,int32_t id){return u3x_hunter_index(base,id);}
/* PS3 f_358c3c player code: id&0xfff (+0x800 for a bot with an id) + screen*0x1000 (PS4 0x733dbb..0x733ddf) */
static uint32_t np_code(uint8_t *q){uint32_t id=*(uint32_t*)(q+0x1e4)&0xfffu;if(q[0x1ec]&&id)id+=0x800;return id+(uint32_t)*(int32_t*)(q+0x1e8)*0x1000u;}
/* Tells the host the picked class: event 0x5e {code, class (+0x608), AI id (+0x600), chosen (+0x5fd)}, and this machine takes
 * it over too. PS4 still receives it (0x6d2e80 reads +0x14 / +0x18 / +0x1c / +0x20; 0x28 bytes, vtable 0x16d3770) but never
 * sends it. The event's memory is taken as for event 0x5f (0x6bd2f0), and 0x733d90 sends it to the host. */
EXT static void net_send_spoiler(uintptr_t base,uint32_t code){
 u3x_send_spoiler(base,code);}   /* v7.170 C++ */
/* PS3 f_302084(mgr, spawner): 1 when a living character stands within 1.0 of the spawner. The character registry it
 * walks (PS3 0x11fbd38) has no mapped PS4 counterpart: only the spawner lookup is kept (0 without one, as PS3). */
static int spawner_occupied(uintptr_t base,ProfileState *s,int32_t id){
 return u3x_spawner_occupied(base,s,id);}   /* v7.170 C++ */
static void cam_kill(uint8_t *p){u3x_camera_kill(p);}   /* v7.170 C++ */
/* PS3 pad of a screen: 0x11cfcbc + screen*0x1b4, pressed bits +0x94. PS4 (menu input 0x658050): *(0x16e2fa0) + 0x7e0
 * (screen 0) / +0x9b8 (screen 1), +0x94; bits remapped: PS3 4/8 (left/right, menu codes 3/4 via +0x9c) = PS4 0x80/0x20. */
static uint32_t pad_pressed(uintptr_t base,int32_t screen){
 return u3x_pad_pressed(base,screen);}   /* v7.170 C++ */
#define PAD_RIGHT 0x20u   /* PS3 8 */
#define PAD_LEFT 0x80u    /* PS3 4 */
/* f_363ed4, LAB_003649e0 block for a co-op team-1 (hunter) player who has not spawned or died over 5 s ago, while the
 * round runs (PS3 0x1229890 = PS4 mgr+0x6808 == 2, set by the round start 0x73b00f) with hunter AIs listed: watch the
 * selected AI (+0x600) through f_360c28, cycle it with left/right while PAGE_SPOILER_SELECT is open, open that page
 * once until a class is picked (+0x60c, set by LIST_SPOILER_CLASS), then ask the host for the AI (0x5e, once: +0x5fd).
 * Returns 1 when PS3 skipped the normal death cameras. */
EXT static int cam_fixed(uintptr_t base,ProfileState *s,uint8_t *p,int32_t idx);
EXT static int coop_spectate(uintptr_t base,ProfileState *s,uint8_t *p,uint8_t *menu){
 return u3x_coop_spectate(base,s,p,menu);}   /* v7.170 C++ */
/* LIST_SPOILER_CLASS on PAGE_SPOILER_SELECT (item 0xa8bb029b, enum 0xbf; PS3 f_338f2c, enum 0xc0). PS4 0x76b0f0 kept only
 * the new title operation (kickback points text); the list itself was stripped. Classes: symbol 0x2b6127a0 {count,
 * entries of 0x28: +0 id, +4 text, +0x18 portrait, +0x1c kickback level} (PS3 0x1c: +0x10/+0x14), allowed ids: the current
 * round entry (PS3 f_30e6a0 = PS4 0x723060, entries 0x78) +0x40 {count, ids*} (PS3 +0x3c; checked in net.bin: PS3 round
 * +0x3c 0x58ae8 -> 4 ids, PS4 +0x40 0x482a8 -> the same 4 ids). Kickback points of the user: PS3 0x12306ac+u*0x20 = PS4
 * 0x17d79f0+u*0x30 (as 0x76b0f0 reads it). */
static uint8_t *spoiler_entry(uintptr_t base,ProfileState *s,int32_t row,int32_t *index){
 return u3x_spoiler_entry(base,s,row,index);}   /* v7.162 C++ */
static int32_t spoiler_rows(uintptr_t base){
 return u3x_spoiler_rows(base);}   /* v7.162 C++ */
/* PS3 f_35eaf8: a hunter may pick a class when dead past the respawn delay with no request pending */
static int spoiler_can_pick(uintptr_t base,ProfileState *s,uint8_t *p){
 return u3x_spoiler_can_pick(base,s,p);}   /* v7.162 C++ */
EXT static int spoiler_source(uintptr_t base,int32_t *event,ProfileState *s){
 return u3x_spoiler_list(base,event,s);}   /* v7.162 C++ */
/* The camera of a dead player who watches somebody else (+0x381 set).
 * Who can be watched: living players of the own team; everybody in Elimination (net game type 10), with mgr+0x34e set and for
 * a co-op hunter. When that player dies or leaves, the camera goes on to the next one, or back to the fixed camera (+0x378)
 * when there is none. +0x37c is the watched player's number.
 * v5.09 also does two things each frame:
 *  - the blood picture of the dead player's screen (table 0x16fd020) keeps running with full health, so it fades away;
 *  - the camera is aimed again at the place and view angle that the watched character gives (0x685b80 for a net character,
 *    the screen's camera place at camera manager +0x4c0 / +0x4d0 for a local one; 75 degrees when it gives none). It is
 *    stored in the camera itself (+0x270 / +0x280 place, +0x294 angle, parent at +0x230). Not done while the debug camera is
 *    on (byte 0x17d7b10).
 * Not there: a reset of the screen's picture settings that PS4 does not have. */
#define CAM_FIXED_TYPE 0x1ae95e0u
static int bf_handle_valid(uintptr_t base,const uint8_t *bf){return u3x_bf_handle_valid(base,bf);}   /* v7.195 C++ */
EXT static void camera_tick(uintptr_t base,ProfileState *s,uint8_t *p,int idx){u3x_camera_tick(base,s,p,idx);}   /* v7.195 C++: u3x_camera_tick, u3x_follow_* */
/* c001: why the helper does not draw the multiplayer HUD's texts itself. PS4's HUD code skips its text drawing (it depends
 * on a render option at 0x18c6280 that is always 1), but the letters stay in the seven font buffers and PS4's own HUD job
 * (0xc1a680) draws them at its end. An own draw call adds nothing and stopped the game when it was tried (v4.93, kind 19). */
/* libSceNet imports (builder NET_IMPORTS -> ExtState.net). The LAN room discovery, room protocol and Find a Party list that
 * used them since v4.93 / v4.98 are the PS3 1.19 LAN backend port now (agent B b010 block, lnb_*). */
#define NETF_SOCKET 0
#define NETF_CLOSE 1
#define NETF_BIND 2
#define NETF_SENDTO 3
#define NETF_RECVFROM 4
#define NETF_SETSOCKOPT 5
#define NETF_CTL_INFO 6
typedef struct { uint8_t len,family; uint16_t port; uint32_t addr; uint16_t vport; uint8_t zero[6]; } SceSockaddrIn;
static uint16_t be16(uint16_t v){return (uint16_t)((v>>8)|(v<<8));}
static uint32_t parse_ipv4(const char *t){uint32_t ip=0;for(int k=0;k<4;k++){uint32_t v=0;int d=0;while(*t>='0'&&*t<='9'){v=v*10+(uint32_t)(*t++-'0');d++;}if(!d||v>255)return 0;ip|=v<<(k*8);if(k<3){if(*t!='.')return 0;t++;}}return ip;}
/* ---- v4.95 lobby stage guard ----
 * Keeps the lobby alive when its stage cannot be loaded: a file is missing or wrong, it needs more memory pages than are
 * free, or it is not there after 20 s. Then the stage is hidden and no longer wanted, every map entry that names it gets the
 * stage of the shipped game (san-upper-multi-stage), and the lobby changes to that one. The converted PS3 stages are 6 to
 * 32 MB, the shipped one is 9 MB. PS3 needs no guard: all its stages fit.
 * What the guard reads:
 *  - the stage's name in the map entry: +0x80 of the entries of 0xdec97a4 (0x98 apart, sid at +0x88), the current one at
 *    NetGameManager+0x74b8;
 *  - the level's state at level+0x30: 8 loaded, 0xc failed; its packages at +0x80 (count +0x78), each with a status at +0x20
 *    (0xc = in use), its header at +0x238 (version 0xa79) and its page count at +0x248;
 *  - the pages for loading (heap object 0x16e7bb8: +0x28 all, +0x38 used, +0xf4 most ever used): 132 pages of 2 MB. The game
 *    normally waits until ten more than needed are free, but not when nothing is about to be unloaded, and an empty heap then
 *    stops the game ("Out of memory", int 0x41).
 * The lobby's camera looks at the stage only once it is loaded. */
#define STAGE_FALLBACK_SID 0x703ab0f4u
/* plausible heap/data pointer: canonical user address, 8-byte aligned (the guard never follows anything else) */
static int stage_ptr_ok(const void *p){uintptr_t v=(uintptr_t)p;return v>=0x10000u&&v<(1ull<<47)&&!(v&7);}
static int stage_unwant(uintptr_t base,uint32_t sid){return u3x_stage_unwant(base,sid);}   /* v7.213 C++ (S03) */
EXT static void stage_guard(uintptr_t base,ProfileState *s){u3x_stage_guard(base,s);}   /* v7.213 C++ (S03) */
#define NETF_CONNECT 7
#define NETF_LISTEN 8
#define NETF_ACCEPT 9
#define NETF_SEND 10
#define NETF_RECV 11
static int room_soft(int32_t r){uint32_t e=(uint32_t)r&0xff;return r>=0||e==35||e==36||e==37||e==57;}   /* EAGAIN EINPROGRESS EALREADY ENOTCONN */
EXT static int last_game_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_last_game_source(base,event,s);}   /* v7.213 C++ (G38) */
EXT static int pause_info_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_pause_info_source(base,event,s);}   /* v7.213 C++ (G38) */
/* variant 17: PS3 f_31ad5c (PS4 0x722e00), skips a leaving player (+0x51c = PS4 +0x5e4);
 * variant 18: PS3 f_31b458 (PS4 net task 0x7230f0), no leaving check. */
EXT static void net_local_players_tick(uintptr_t base,uint8_t *mgr,ProfileState *s,int variant){u3x_net_local_players_tick(base,mgr,(void*)s,variant);}   /* r2 S06 */
/* v5.13 two script functions that maps call and PS4 does not offer any more (used by ss-grave-events and
 * ss-old-quater-events):
 *  - is-camera-underwater? (screen): PS4 still has the code at 0x1221430, only its registration is gone;
 *  - player-disable-zipline (player): the player cannot take a zipline for a moment. It uses the setting byte at
 *    0x17fad00 + player * 0x20 + 0xf that the player code reads, and sends the setting's event 0x4d95edb1 (priority 101) after
 *    taking back a waiting one (0x309861e2). */
/* PS4 0x12284e0(edi ev, rsi target, rdx &value, ecx 1, r8 compare fn, r9 set fn, [rsp] 0, xmm0 blend 1.0f). The helper is
 * built -mno-sse, so the float goes through inline asm (movd from a GPR) together with the 16-aligned stack argument. */
__attribute__((used,noinline)) EXT static int64_t nat_cam_underwater(int32_t argc,uint64_t *argv,void *ctx){
 (void)ctx;return u3x_native_underwater(argc,argv);}   /* v7.143 C++ */
__attribute__((used,noinline)) EXT static int64_t nat_disable_zipline(int32_t argc,uint64_t *argv,void *ctx){
 (void)ctx;return u3x_native_disable_zipline(argc,argv);}   /* v7.143 C++ */
static const char nat_n0[]="DcIsCameraUnderwaterP",nat_s0[]="is-camera-underwater?",
 nat_n1[]="DcPlayerDisableZipline",nat_s1[]="player-disable-zipline";
/* v5.14 the Shade's melee hit that throws the hero back. PS4 left these two moves out of its melee tables, so the Shade
 * could not use them. A move is a 0x220-byte object; the tables are at 0x1b92780 + list * 0x800 with their counts at
 * 0x1b99780 + list * 4. The Shade's pair has the same timing as the armoured enemy's (0x1b90690 in list 1, 0x1b908b0 in
 * list 6), so the helper copies those two, changes the ids (0x4b5f37f8, 0xfc353425) and the names of the animations
 * ("sha-melee-shade-attack-knock-back-a-hero-enter" and "...-hero") in both places of the object (names +0xf8 / +0x100 and
 * +0x1d8 / +0x1e0, ids +0x108 / +0x10c and +0x1e8 / +0x1ec), and adds them to the lists 1 and 6. */
EXT static void melee_restore(uintptr_t base){u3x_melee_restore(base);}   /* r2 S08 C++ */
/* kind 44: ScriptManager::Init 0x11f9d70 at 0x11faa96, right before it counts/copies the native list at 0x1b3b4b0
 * (it keeps only +0 fn and +0x20 sid, sorted by sid). Push both records once. */
/* x047: the damage of a hand-to-hand fight with an enemy, which PS4's script function 0x799a20 leaves out. Used: 0x6ae7a0,
 * 0x55cb20, 0x6e1de9; the enemy's vtable +0x5e0, [npc+0x310] vtable +0x78, dead: vtable +0x3a8, +0x70a bit 0. */
__attribute__((used,noinline)) EXT static int64_t nat_apply_npc_fight(int32_t argc,uint64_t *argv,void *ctx){
 return u3x_native_npc_fight(argc,argv,ctx);}   /* v7.153 C++ */
EXT static void sr_log(uintptr_t b,const char *n,uint32_t i,int32_t c,uint64_t *v,int64_t r,int find);
#define SR(N,I,FN,F) __attribute__((used,noinline)) EXT static int64_t sr_##N(int32_t c,uint64_t *v,void *x){uintptr_t b=X.nbase;int64_t r=((int64_t(*)(int32_t,uint64_t*,void*))(b+FN##u))(c,v,x);sr_log(b,#N,I,c,v,r,F);return r;}
#define SRL(N,REC) {void *fa;__asm__ volatile("leaq sr_" #N "(%%rip),%0":"=r"(fa));*(uint64_t*)(base+REC##u)=(uint64_t)fa;}
SR(BattleSelect,0,0xc68080,2) SR(Schema,1,0xc69080,2) SR(CSpawnNpc,2,0x40c2c0,2) SR(CSpawnNpcS,3,0x40c5d0,2)
SR(SpawnEntity,4,0x11d4170,1) SR(SpawnEntityAt,5,0x11d4310,1) SR(WaitSpawnEntity,6,0x11d43c0,1) SR(WaitSpawnEntityAt,7,0x11d4450,1)
SR(NetSpawnEntity,8,0x797440,1) SR(NetSpawnEntityAt,9,0x797510,1) SR(ObjectInRegion,10,0x11dde70,0) SR(ObjectSpawned,11,0x11d2ac0,0)
SR(GroupSpawnedCount,12,0x1080a30,0) SR(NetActiveCount,13,0x79b990,0) SR(NetIsHost,14,0x796b80,0) SR(NetAllInRegion,15,0x7976f0,0)
EXT static void g6_link(uintptr_t base);   /* coop-visual-v7106 grab g006: logging wrappers of the ss-npc-grapple natives */
EXT static void natives_link(uintptr_t base){
 u3x_fam_natives_link(base);   /* v7.254 fam (N18): the net-command native */
 X.nbase=base;X.nat[0]++;
 melee_restore(base);g6_link(base);   /* grab g006 */
 SRL(BattleSelect,0x1bbe508) SRL(Schema,0x1bbe538) SRL(CSpawnNpc,0x1b56460) SRL(CSpawnNpcS,0x1b56490)
 SRL(SpawnEntity,0x1da2bc0) SRL(SpawnEntityAt,0x1da2c20) SRL(WaitSpawnEntity,0x1da2c50) SRL(WaitSpawnEntityAt,0x1da2c80)
 SRL(NetSpawnEntity,0x1b7ddf0) SRL(NetSpawnEntityAt,0x1b7de20) SRL(ObjectInRegion,0x1da38e0) SRL(ObjectSpawned,0x1da29b0)
 SRL(GroupSpawnedCount,0x1d5a820) SRL(NetActiveCount,0x1b7e510) SRL(NetIsHost,0x1b7db50) SRL(NetAllInRegion,0x1b7de80)
 {void *fa;__asm__ volatile("leaq nat_apply_npc_fight(%%rip),%0":"=r"(fa));*(uint64_t*)(base+0x1b7e270u)=(uint64_t)fa;}   /* x047: record of DcNetApplyNpcFightDamage */
 uint64_t *head=(uint64_t*)(base+0x1b3b4b0u);
 for(uint64_t *r=(uint64_t*)*head;r;r=(uint64_t*)r[5])if(r==(uint64_t*)&X.nrec[0]||r==(uint64_t*)&X.nrec[1])return;
 void *f0,*f1;__asm__ volatile("leaq nat_cam_underwater(%%rip),%0":"=r"(f0));__asm__ volatile("leaq nat_disable_zipline(%%rip),%0":"=r"(f1));
 X.nrec[0].fn=(uint64_t)f0;X.nrec[0].cname=(uint64_t)nat_n0;X.nrec[0].csid=0x33d6f457u;X.nrec[0].sname=(uint64_t)nat_s0;X.nrec[0].ssid=0x33d6f457u;
 X.nrec[1].fn=(uint64_t)f1;X.nrec[1].cname=(uint64_t)nat_n1;X.nrec[1].csid=0x6eb961e5u;X.nrec[1].sname=(uint64_t)nat_s1;X.nrec[1].ssid=0x6eb961e5u;
 X.nrec[1].next=*head;X.nrec[0].next=(uint64_t)&X.nrec[1];*head=(uint64_t)&X.nrec[0];
}
__attribute__((section(".text.ext"),noinline)) static void rp_tick(uintptr_t base,ProfileState *s);   /* x005 */
__attribute__((section(".text.ext"),noinline)) static int rp_from_launcher(void);   /* v7.59 lh01 */
static int prompt_value(uintptr_t base,uint64_t *ev,int kind,ProfileState *s){return u3x_prompt_value(base,ev,kind,s);}   /* v7.213 C++ (G33) */
__attribute__((section(".text.ext"),noinline)) static void mm_start_tick(uintptr_t base,ProfileState *s);
__attribute__((section(".text.ext"),noinline)) static void emb_wall119(uintptr_t base);   /* wall emblems, agc_port.inc */
#pragma clang section text=".text.ext"
#include "kr_port.inc"
#include "agc_port.inc"   /* agent C (kinds 100..109) */
/* ===== t009: the progress ring around a marker in the world =====
 * A marker with a progress (entry +0x44, 0 to 1; the Plunder idol has one from the start) gets a ring that fills up. PS4 has a
 * stop instruction in both places that should draw it (0xc2a21a, 0xc2a2ed), so such a marker stopped the game (v5.78, v5.85).
 * What the ring looks like: radius 24 to 33 times the scale (1.75 times the marker's), from a quarter turn on as far round as
 * the progress says, in the marker's colour (entry +0x30, red in the highest byte), faded with the screen (0x16eafe0). Its
 * texture is read in a circle of radius 0.45 around the middle. It has 10 to 30 pieces per unit of scale, more with more
 * progress. The own team's markers are drawn at depth 0.0, the others at 1.0.
 * PS4: marker entries of 0x60 bytes in the list at HUD+0x1a90, the ring's picture at HUD+0x5d0 (0x68951e57), its material from
 * 0x11b89b0, drawing with 0xe42310 (4 points of 0x40 bytes, depth at +0x100).
 * At the hooks rbp is the frame of 0xc28ce0: list [rbp-0x180], entry offset [rbp-0x1c0], place on the screen [rbp-0x1a0],
 * scale [rbp-0x254]. The stubs hand over {r12, r15, rbp}: the list is r12 at the first and r15 at the second place.
 * U3MP_HUD_RING119=0 builds without the stubs. Diagnostics t009d: [0] calls at the first place, [1] at the second, [2] rings
 * drawn, [3] no material, [4] last colour, [5] last progress bits, [6] last piece count, [7] refused (bad pointer or count),
 * [8] last scale bits. */
static uint32_t t009d[16] EXT_BSS;
EXT static void t9_ring(uintptr_t b,uint32_t s,uint32_t p,uint32_t depth,uint32_t x,uint32_t y,const uint8_t *desc,const uint32_t col[4]){
 u3x_marker_ring(b,s,p,depth,x,y,desc,col);}   /* v7.154 C++ */
EXT static int t009_ring_site(uintptr_t b,uint64_t *r,int site){   /* r = {r12, r15, rbp} from the x-stub (kinds 200 / 201) */
 return u3x_marker_ring_site(b,r,site);}   /* v7.154 C++ */
/* ===== end TEST t009 ===== */
/* v5.28: the "spotted" sign in the HUD. A player who is marked by an enemy (net player +0x9b1, set at 0x78ee2d) sees a picture
 * that says so; PS4 (0xc3b770) only checks for it and draws nothing. The element comes from the HUD settings (0x9353ed16 +0x78
 * -> +0x158): picture +4 (table *(0x1b24bc8)+0x20), place +0x1c, size +0x14, direction +0x28, turning +0x24, colour +0x30;
 * drawn with 0x11b8dd0. PS3 can also tint it; PS4 has nothing for that, so it has the element's colour. */
static void hud_spotted_draw(uintptr_t base,ProfileState *s){
 (void)s;u3x_hud_spotted(base);}   /* v7.145 C++ */
/* v5.26 watches the end of script instances (PS4 0x1257010, rdi = instance). Co-op modes stopped there because the count of
 * wait-list entries (instance+0x644, lists at +0x658 and +0x668) was garbage. v5.31 found the reason: the memory of the
 * script process (0x738 bytes, instance at +0xb0) already belonged to something else when the process ended.
 * This is a value stub (rdi = instance, [10] = return address). It only reads: an instance is bad when the count is above
 * 0x10000, or when the count is not 0 and a list pointer is not sane. Of bad ones it keeps sg[1] their number, sgd[0..46] the
 * first one's bytes, sgd[48..55] the last four {instance, return address} and sgo[0..23] the first one's process (+0x00 to
 * +0xb8).
 * U3MP_SCRIPT_GUARD=1 (RS2 bit 0x40000) skips the end of a bad instance (counted in sgd[47]). */
static int sg_ptr(uint64_t p){return p>0x100000&&p<0x7fffffffffffull&&!(p&7);}
/* v5.32: v5.34 showed the bad instance is the stack instance of the state-script "on" runner 0x1240590 (= PS3 f_9d9xxx
 * caller; ctor 0x1255e20 at rbp-0x6b0, run 0x12564b0, teardown 0x12407f1). 0x12564b0 stores the track group's int16 track
 * count (group +0) into instance+0x644 BEFORE its 64-track limit check ("Too many tracks"), as PS3 does (lhz 0(r25) ->
 * +1080, then cmplwi 64), so a track group pointer that does not point at a track group (count 0x8a24) reaches the
 * teardown with a garbage count on PS3 too: bad data, not a code difference. Capture which group/script it is:
 * sgo[0..3] return chain above 0x1240590 (rbp walk), [4] track group (instance+0x60), [5..7] group +0..+0x10,
 * [8..12] group name (group +0x10, 40 chars), [13] runner rdi (rbp-0x680), [14..19] its +0..+0x28, [20..23] instance
 * +0x620..+0x638. */
static int sg_near(uint64_t a,uint64_t b){return a>b?a-b<0x4000000u:b-a<0x4000000u;}
static void sg_capture_ss(uintptr_t base,uint8_t *in,uint64_t *regs){
 (void)base;uint64_t fp=regs[9];
 for(int i=0;i<4;i++){if(!sg_ptr(fp)||!sg_near(fp,(uint64_t)in))break;X.sgo[i]=*(uint64_t*)(fp+8);fp=*(uint64_t*)fp;}
 uint64_t tg=*(uint64_t*)(in+0x60);X.sgo[4]=tg;
 if(sg_ptr(tg)){for(int i=0;i<3;i++)X.sgo[5+i]=*(uint64_t*)(tg+i*8);
  uint64_t nm=*(uint64_t*)(tg+0x10);
  if(nm>0x100000&&nm<0x7fffffffffffull&&(nm>tg?nm-tg:tg-nm)<0x10000000u){   /* same region as the group only */char *d=(char*)&X.sgo[8];const char *q=(const char*)nm;
   for(int i=0;i<39;i++){char c=q[i];if(!c||c<0x20||c>0x7e)break;d[i]=c;}}}
 uint64_t f0=regs[9];
 if(sg_ptr(f0)&&sg_near(f0,(uint64_t)in)){uint64_t r15=*(uint64_t*)(f0-0x680);X.sgo[13]=r15;
  if(sg_ptr(r15))for(int i=0;i<6;i++)X.sgo[14+i]=*(uint64_t*)(r15+i*8);}
 for(int i=0;i<4;i++)X.sgo[20+i]=*(uint64_t*)(in+0x620+i*8);
}
static int script_teardown_watch(uintptr_t base,ProfileState *s,uint64_t *regs){
 (void)base;X.sg[0]++;
 uint8_t *in=(uint8_t*)regs[4];uint64_t ret=regs[10];
 if(!sg_ptr((uint64_t)in))return 0;
 if(in[0x640]&1)return 0;
 uint32_t n=*(uint32_t*)(in+0x644);X.sg[2]=n;
 int bad=n>0x10000u;
 if(!bad&&n){uint64_t a=*(uint64_t*)(in+0x658),b=*(uint64_t*)(in+0x668);if((a&&!sg_ptr(a))||(b&&!sg_ptr(b)))bad=1;}
 if(!bad)return 0;
 uint32_t k=X.sg[1]++&3;X.sgd[48+k*2]=(uint64_t)in;X.sgd[49+k*2]=ret;
 if(!X.sg[3]){X.sg[3]=n?n:1;X.sgd[0]=(uint64_t)in;
  for(int i=0;i<12;i++)X.sgd[1+i]=*(uint64_t*)(in+i*8);
  for(int i=0;i<6;i++)X.sgd[13+i]=*(uint64_t*)(in+0x640+i*8);
  uint64_t ob=*(uint64_t*)(in+0x20);X.sgd[19]=ob;
  if(sg_ptr(ob)){for(int i=0;i<12;i++)X.sgd[20+i]=*(uint64_t*)(ob+i*8);
   uint64_t md=*(uint64_t*)(ob+0x48);X.sgd[32]=md;
   if(sg_ptr(md))for(int i=0;i<14;i++)X.sgd[33+i]=*(uint64_t*)(md+i*8);}
  if(ret==base+0x125840fu||ret==base+0x125843fu){uint8_t *pr=in-0xb0;for(int i=0;i<24;i++)X.sgo[i]=*(uint64_t*)(pr+i*8);}
  else sg_capture_ss(base,in,regs);}
 if(*(uint32_t*)((uint8_t*)s+0x3d78)&0x40000){X.sgd[47]++;return 1;}
 return 0;
}
/* v5.28 PS3 f_312264 (match init) sets DAT_013b9d8d when the current map is one of the three Oasis entries (0xdeac0df3,
 * 0x82fb8e9e, 0x421d5e2c); the water-splash spawner f_a00098 (= PS4 0x128b860) then swaps two splash effects. PS4 kept the
 * spawner but not the flag or the swap. Flag byte at state+0x3db8 (RS2[16] low byte), refreshed every frame from the
 * current netgame's map entry; the builder's stub at 0x128be4b does the swap and counts it at state+0x3dbc (RS2[17]). */
static void oasis_tick(uintptr_t base,ProfileState *s){
 uint8_t *f=(uint8_t*)s+0x3db8;
 if(!*(uint8_t*)(base+0x17d5c61)){*f=0;return;}
 uint8_t *me=map_entry_cur(base,s);uint32_t id=me?*(uint32_t*)me:0;
 *f=(uint8_t)u3x_is_oasis(id);}   /* v7.113 C++ */
/* v5.30 the options for playing co-op alone, every frame (kind 16).
 * U3MP_SOLO_COOP (RS2 bit 0x80000): the custom game's lists count one entry from the start, so a player who is alone can
 * start one: the count byte of the 11 entries (table 0x17d7b30, 0x488 apart in the helper's table since v7.286, count at +8)
 * is set to 1 once, before the game builds the table. It also keeps the game's debug option 0x17d7a50+0x7d on, which shows
 * nothing on PS4. U3MP_SOLO_COOP_NOMAP=1 (RS2 bit 0x200000) leaves the lists and the stubs for the map number alone.
 * U3MP_UNLOCK_STORE (RS2 bit 0x100000): every item of the store and the loadouts counts as unlocked (byte 0x17b2a94). */
EXT static void ol01_print(uintptr_t base,const char *line);
static void solo_patch_tick(uintptr_t base,ProfileState *s){u3x_solo_patch_tick(base,(const uint8_t*)s,ol01_print);}   /* r2 S08 C++ */
/* v5.33 diagnostic U3MP_SS_WATCH=1 (RS2 bit 0x800000): v5.35 found the "on (update)" track group of state script
 * ss-survival-display (module ss-survival, file offset 0x660: s16 count 1, tracks +0xb10, name +0x83c2; the file on the PC
 * is correct) reading 0x0c8b8a24 at runtime -> something writes into the module after load. Each frame: find the module
 * through symbol ss-survival-display (sid 0x08374cea, file offset 0x190; base = value - 0x190, checked against the group's
 * relocated tracks/name pointers), snapshot group+0, record the first change (old/new, net state,
 * relocate-skip counter, net clock, tick, 32 dwords around the group) and every module move (base change). */
static void ss_watch_tick(uintptr_t base,ProfileState *s){
 if(!(*(uint32_t*)((uint8_t*)s+0x3d78)&0x800000))return;
 void **(*lookup)(uint32_t)=(void**(*)(uint32_t))s->lookup;if(!lookup)return;
 void **h=lookup(0x08374ceau);uint64_t v=h?(uint64_t)*h:0;
 if(!sg_ptr(v)||v<0x190){return;}
 uint8_t *mb=(uint8_t*)(v-0x190);
 if(*(uint64_t*)(mb+0x668)!=(uint64_t)mb+0xb10||*(uint64_t*)(mb+0x670)!=(uint64_t)mb+0x83c2){X.ssw[15]++;return;}
 uint32_t g=*(uint32_t*)(mb+0x660),ns=*(uint32_t*)(base+0x1b68810),rs=RS2(s)[14];
 X.ssw[0]++;
 if(X.ssb[0]!=(uint64_t)mb){
  if(!X.ssb[0]){X.ssb[1]=(uint64_t)mb;X.ssw[2]=g;X.ssw[12]=rs;X.ssw[13]=ns;
   if(g!=0x00010001u&&!X.ssw[4]){X.ssw[4]=2;X.ssw[5]=0x00010001u;X.ssw[6]=g;X.ssw[7]=ns;X.ssw[8]=rs;X.ssw[9]=(uint32_t)net_now(base);   /* already bad when first found */
    X.ssw[10]=0;X.ssb[2]=(uint64_t)mb;for(int i=0;i<32;i++)X.ssn[i]=*(uint32_t*)(mb+0x620+i*4);}}
  else{X.ssw[11]++;X.ssb[3]=X.ssb[0];X.ssw[14]=g;}
  X.ssb[0]=(uint64_t)mb;X.ssw[1]++;X.ssw[3]=g;return;}
 if(g!=X.ssw[3]){
  if(!X.ssw[4]){X.ssw[4]=1;X.ssw[5]=X.ssw[3];X.ssw[6]=g;X.ssw[7]=ns;X.ssw[8]=rs;X.ssw[9]=(uint32_t)net_now(base);X.ssw[10]=X.ssw[0];
   X.ssb[2]=(uint64_t)mb;for(int i=0;i<32;i++)X.ssn[i]=*(uint32_t*)(mb+0x620+i*4);}
  X.ssw[3]=g;}
}
/* v5.25 debug U3MP_FORCE_END=<seconds> (RS2[15], state+0x3db4; 0 = off): N seconds after this PC (as host) enters the
 * Playing net state 0x1d, end the match through the normal game-over path: 0x6ab5d0(reason 4, &game clock) is what the
 * match net task 0x7230f0 calls when the last round is over (0x7256c3); it builds net message type 6 (vtable 0x16d4ce0),
 * sends it to every member and runs it locally (0x6fcd80: mgr+0x680c reason, +0x6814 clock, event 0xbcc3b05b to the
 * net game process -> process +0x1ae -> Playing update GoTo +0x1e8 round results -> post-match). Fires once per match. */
/* s004 diagnostic (state+0x2040..+0x20bf): how the net state 0x1b68810 changes, and what the game's "ready to leave" test
 * sees at each change to 0x26 (the match is being left).
 * sd[0] changes, sd[1] last state, sd[2..9] ring {new | old << 8 | (net time & 0xffff) << 16}, sd[10..21] at the last change
 * to 0x26: abort 0x16e7170 | 0x17c3868 << 8 | net error 0x17d5c80 << 16 | multiplayer on << 24, own net player (mgr+0x380)
 * low 32 bits, its +0x5e4 | +0xe1 << 8, *(0x17c3580)+0xc, clock 0x17b4ba4, net time 0x17b4ca4, the state before, session
 * 0x17d6438 low 32 bits, 0x17d7704, 0x17d7708, 0x17dd848, mgr+0x31e. */
static void sd_tick(uintptr_t base,ProfileState *s){
 uint32_t *sd=(uint32_t*)((uint8_t*)s+0x2040);uint32_t ns=*(uint32_t*)(base+0x1b68810);
 if(ns==sd[1])return;
 uint32_t c7=*(uint32_t*)(base+0x17b4ca4);
 sd[2+(sd[0]&7)]=(ns&0xff)|(sd[1]&0xff)<<8|(c7&0xffff)<<16;sd[0]++;
 if(ns==0x26){uint8_t *np=*(uint8_t**)(base+0x17cb060+0x380);uint8_t *clk=*(uint8_t**)(base+0x17c3580);
  sd[10]=*(uint8_t*)(base+0x16e7170)|(uint32_t)*(uint8_t*)(base+0x17c3868)<<8|(uint32_t)*(uint8_t*)(base+0x17d5c80)<<16|(uint32_t)*(uint8_t*)(base+0x17d5c61)<<24;
  sd[11]=(uint32_t)(uintptr_t)np;sd[12]=np?(np[0x5e4]|(uint32_t)np[0xe1]<<8):0xffffffffu;
  sd[13]=clk?*(uint32_t*)(clk+0xc):0;sd[14]=*(uint32_t*)(base+0x17b4ba4);sd[15]=c7;sd[16]=sd[1];
  sd[17]=*(uint32_t*)(base+0x17d6438);sd[18]=*(uint32_t*)(base+0x17d7704);sd[19]=*(uint32_t*)(base+0x17d7708);
  sd[20]=*(uint32_t*)(base+0x17dd848);sd[21]=*(uint8_t*)(base+0x17cb060+0x31e);}
 sd[1]=ns;}
/* f001 diagnostic (reads only), ExtState.nd at rw2+0x3a80 (32 u32): which step the net game process is in (Active,
 * EstablishConnection, LoadLevels, WaitReady, Playing ... Leave). The process is behind the handle 0x1b3ee38 (valid when
 * process+0x7c is the handle's id); *(process+0x80)+8 is its step, one of the 0x20-byte entries from 0x1b688d8 (name at +8).
 * nd[0] changes of (step, net state), nd[1] last key, nd[2..17] ring of 8 x {step-0x1b68800 << 16 | net state, clock},
 * nd[18..30] taken when the abort flag 0x16e7170 goes from 0 to 1 (its value at boot does not count): [18] clock, [19] key,
 * [20] process+0x1ad | session+0x1338 << 8 | +0x1339 << 16 | 0x17c3868 << 24, [21] process+0x1b0 (start time), [22] net time,
 * [23] mgr+0x680c, [24] mgr+0x6808, [25..28] own net player +0x39c/+0x3a0/+0x3a8/+0x21c, [29] 0x17d6060, [30] previous key;
 * nd[31] times the flag was raised (bit 31 seen, bit 30 armed). */
static void nd_tick(uintptr_t base){
 uint32_t *nd=X.nd;uint8_t *P=0;
 {uint8_t **hp=*(uint8_t***)(base+0x1b3ee38);uint32_t id=*(uint32_t*)(base+0x1b3ee40);
  if(hp&&id&&*hp&&*(uint32_t*)(*hp+0x7c)==id)P=*hp;}
 uint32_t desc=0;
 if(P){uint8_t *sm=*(uint8_t**)(P+0x80);if(sm)desc=(uint32_t)(*(uintptr_t*)(sm+8)-(base+0x1b68800));}
 uint32_t ns=*(uint32_t*)(base+0x1b68810),key=(desc&0xffff)<<16|(ns&0xffff),c3=*(uint32_t*)(base+0x17b4ba4);
 uint32_t prev=nd[1];
 if(key!=prev){nd[2+(nd[0]&7)*2]=key;nd[3+(nd[0]&7)*2]=c3;nd[0]++;nd[1]=key;}
 uint8_t ab=*(uint8_t*)(base+0x16e7170);
 if(ab&&(nd[31]&0xc0000000u)==0x40000000u){
  uint8_t *se=(uint8_t*)(base+0x17d6420),*mg=(uint8_t*)(base+0x17cb060),*np=*(uint8_t**)(mg+0x380);uint8_t *clk=*(uint8_t**)(base+0x17c3580);
  nd[18]=c3;nd[19]=key;nd[20]=(P?P[0x1ad]:0xff)|(uint32_t)se[0x1338]<<8|(uint32_t)se[0x1339]<<16|(uint32_t)*(uint8_t*)(base+0x17c3868)<<24;
  nd[21]=P?*(uint32_t*)(P+0x1b0):0;nd[22]=clk?*(uint32_t*)(clk+0xc):0;nd[23]=*(uint32_t*)(mg+0x680c);nd[24]=*(uint32_t*)(mg+0x6808);
  if(np){nd[25]=*(uint32_t*)(np+0x39c);nd[26]=*(uint32_t*)(np+0x3a0);nd[27]=*(uint32_t*)(np+0x3a8);nd[28]=*(uint32_t*)(np+0x21c);}
  nd[29]=*(uint32_t*)(base+0x17d6060);nd[30]=prev;nd[31]=(nd[31]+1)|0x80000000u;}
 else if(!ab)nd[31]=(nd[31]&0x3fffffffu)|0x40000000u;   /* armed once the flag has been seen clear (it boots as 1) */
}
/* ===== f002 the start of "connecting to the match" =====
 * PS4 has nothing in the start of this step (descriptor 0x1b688f8, 0x67fe20), so its start time stayed 0 and its own 30 s
 * limit was over at once: the match was left three ticks after it began (abort 1, net state 0x30, 0x26, 0x13). The helper
 * fills it in. What it does for the players:
 *  - the 30 s count from now: start time at state+0x1c from the net time *(0x17c3580)+0xc; the settings count as not sent
 *    (state+0x18 = 0), and player states that still wait to be sent are dropped (0x74b290);
 *  - everybody in the match session (0x17d6420: ten members of 0x120 bytes from +0x680, valid at +0x25) counts as not ready
 *    yet: their net players' byte +0x5ee is 0. A net player belongs to a member when +0x5b8 is the member's key; its second
 *    local player has +0x1e8 = 1;
 *  - in a custom game (0x17d603c is 2) a party member without a net player leaves the party (0x17dc298), and a net player whom
 *    no session member stands for leaves the session (by the id at +0x5b0).
 * A member without a net player and a session without a connection are skipped. There is no case for a session that does not
 * exist: a host who is alone on LAN always has one. */
static uint8_t *ec_find_np(uintptr_t base,const uint8_t *member,int32_t idx){return u3x_ec_find_np(base,member,idx);}   /* r2 G12 */
static uint32_t ec_members(uint8_t *S,uint8_t **out){   /* f_380fc8(S, out, 0) */
 return u3x_session_members(S,out);}   /* v7.124 C++ */
EXT static void ec_enter(uintptr_t base,uint8_t *st){u3x_ec_enter(base,st);}   /* r2 G12 */
/* f003: NetEventPlayerDeath ctor (PS4 0x6ba9d0 = PS3 1.10 f_2d0aa8 / f_2d088c; args rdi = anim data, esi = death anim sid,
 * edx = net player id). It finds the net player whose id matches, takes its character (handle np+0x10/+0x18) and binary-searches
 * the sid in the character's 8 anim tables: Player (type 0xa5a63e9b) -> table array at char+0x1c20 (PS3 char+0x137c),
 * NetCharacter 0xf2c86c22 -> char+0x468 (PS3 char+0x330); table -> +0x30 -> +0x10 = {u32 count, entries (16 bytes, sid at +0)}.
 * Not found leaves m_animIndex = -1, and both PS3 (tw 31 after f_2d088c, 1.10 0x2d0be8) and PS4 (int 0x41 at 0x6bad48/0x6badd8)
 * trap. So PS3 never reaches this with a missing anim: on PS3 the anim is in the player's tables. Missing on PS4 = missing anim
 * data, not missing code. This check replays the lookup read-only, records it, and with U3MP_DEATH_GUARD (default on, a stopgap
 * until the anim is supplied) skips only the send that would trap. Returns 1 = skip the ctor. */
EXT static int death_anim_check(uintptr_t base,ProfileState *s,uint64_t *blk){
 return u3x_death_anim_check(base,s,blk);}   /* v7.144 C++ */
/* f004: finds the art group with this name in the loaded packages: level manager *(0x1b24b80+0x38), 0x15e places of 0x2c0
 * bytes from +0x38, loaded at +0x20, package at +0x18; in a package a hash table (count +0x2c, entries +0x30 {u32 sid, u64
 * item}) that starts at sid % count. sid = (*0x1702720)(0, name, 1). An entry without an item counts as not found, and the
 * search goes on in the next place. */
static uint8_t *find_art_group(uintptr_t base,const char *name){return u3x_art_group_name(base,name);}   /* r2 G61 */
/* f004: the animations of dying players. The game looks them up in eight tables per player (Player+0x1c20, 0x40 bytes), and
 * PS4 leaves all eight empty, so no death animation was found; that was the crash in the co-op desert map (0x74803757 is in
 * "proto"). The hook (0xbd7764) runs right after PS4 clears the tables, while multiplayer is on, and fills them for "proto",
 * "anim-proto-multiplayer", "anim-soldier-mp" and "anim-proto-shield"; the other four stay empty.
 * U3MP_PLAYER_NET_ANIMS=0 (fsw bit 3) keeps them empty. */
EXT static void player_net_anims(uintptr_t base,uint8_t *pl){u3x_player_net_fill(base,pl);}   /* r2 G61 */
static void force_end_tick(uintptr_t base,ProfileState *s){
 uint32_t sec=RS2(s)[15];X.fe[3]=sec;if(!sec)return;
 uint32_t ns=*(uint32_t*)(base+0x1b68810),now=*(uint32_t*)(base+0x17b4a90u+0x114);
 /* v5.36b: co-op Adventure cycles Playing 0x1d <-> 0x1e (all players dead / respawn wait) every few seconds; keep the timer
  * running through 0x1e and only re-arm outside the match (lobby / loading / post-match). */
 if(ns!=0x1d&&ns!=0x1e){X.fe[0]=0;X.fe[1]=0;return;}
 if(!X.fe[1]){if(ns!=0x1d)return;X.fe[1]=1;X.fe[0]=now;return;}
 if(X.fe[1]!=1||now-X.fe[0]<sec*300u)return;
 uint8_t *ps=(uint8_t*)(base+0x17d6420u);
 if(*(uint64_t*)(ps+0x18)&&*(uint32_t*)(ps+0x12e4)!=*(uint32_t*)(ps+0x12e8))return;   /* host only */
 uint8_t *clk=*(uint8_t**)(base+0x17c3580u);if(!clk)return;
 int32_t t=*(int32_t*)(clk+0xc);X.fe[1]=2;X.fe[2]++;
 ((void(*)(int32_t,int32_t*))(base+0x6ab5d0u))(4,&t);
}
#pragma clang section text=""
/* ===== v5.45 Advanced Settings of a custom game: the button and its page =====
 * PS4 has no lists for them. The import's menu file gives the widgets kind 0xcf and the helper's tag 0x4c414f00 | row:
 * 0x4c414f38 the button on the lobby page, 0x4c414fe7..0x4c414fef the rows of PAGE_CUSTOMRULES2:
 *   0xe7 Respawn Time, 0xe8 Buddy Spawning, 0xe9 Health Multiplier, 0xea Sprinting, 0xec Weapon Mode,
 *   0xed Medal Kickbacks, 0xee Grenade Rethrowing, 0xef Boosters.
 * PS4's game manager has no room for the values, so X.adv holds them. PS3 programs keep and send them in the custom game's
 * block at +0x5544: +0x5550 f32 respawn time, +0x5554 f32 health, +0x5558 u32 weapon mode, +0x555e bit 1 buddy, bit 0 sprint,
 * +0x555f bit 7 kickbacks, bit 6 rethrow, bit 5 boosters.
 * Defaults, set again whenever another custom game is picked (0x17d167c changes): the respawn time of the game's record
 * (+0x20), health 1.0, weapon mode 0, all five switches on.
 * Who sees what: only the party's leader can change them (a LAN host is his own leader), and the button is only there for the
 * leader and outside co-op. Outside custom games the button and the first and third row are empty. Rows without a meaning are
 * hidden: respawn time in type 10, buddy spawning in 10 and 14, kickbacks and boosters in 19.
 * U3MP_ADV=0 (rw2+0x3a70 bit 0) answers none of them. Counters X.adv[7]: calls (low 16 bits), changes (high 16). */
typedef struct { uint32_t sel1; uint32_t respawn,health,weapon; uint8_t f1,f2,pad[2]; uint32_t gt,count,stats; } AdvRules;   /* stats = X.adv[7] */
_Static_assert(sizeof(AdvRules)==32,"adv");
static AdvRules *adv(void){return (AdvRules*)X.adv;}
static void adv_defaults(uintptr_t base,ProfileState *s,int32_t gt){u3x_adv_defaults(base,s,gt);}   /* v7.198 C++ */
/* v5.47 stage 2: 1.19 runs the custom-block init (f_31103c) whenever a net game is selected, not only when the Advanced
 * Settings page asks; re-apply the defaults on a selection change every frame in custom-game mode, so the game-side readers
 * (builder sites 0x742550 respawn time, 0x69220b health multiplier) never see another selection's values. */
/* ===== v7.102 co-op adventure: start at a later stage (debug), and a log of the stages =====
 * The stage of a co-op adventure is at NetGameManager +0x66f8. The match starts with that stage, and after a finished one the
 * host starts the next.
 * U3MP_COOP_START_STAGE=<n> (X.coop[24] = n + 1, set by the builder; 0 = off): start with stage n. While a co-op adventure
 * (net game type 11) is picked and no match runs, the helper keeps n in +0x66f8 and in the game's own start-stage option
 * (0x17d7a50+0xcc, -1 = off), which the host's match settings carry to the others. An n that the adventure does not have is
 * ignored.
 * Log (on; U3MP_COOP_STAGE_LOG=0 clears X.coop[25] bit 0): one boot.log line per change of the stage, the net state 0x1b68810
 * or the match state 0x17d1868. X.coop[25] bit 1 (U3MP_COOP_HEARTBEAT=1, also on with a start stage) adds an "alive" line
 * every 10 s of a match, so the last line before a hang shows when the game stopped. At most 300 lines per run.
 * U3MP_COOP_NETGAME=<i> (X.coop[25] bits 16..31 = i + 1; 0 = off): in the co-op custom game lobby the selection 0x17d167c
 * stays on net game i (Syria = 168 in the net.bin of recipe 1.14).
 * Diagnostics: X.coop[26] start stages written (+0x10000 per selection written), [27] last stage, [28] stage changes, [29] net
 * state | match state << 16, [30] lines printed, [31] engine clock (300 a second) of the last line. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static void ol01_cat(char *b,int *n,const char *t);static void ol01_dec(char *b,int *n,uint32_t v);static void ol01_print(uintptr_t base,const char *line);
EXT static void cs_hex(char *b,int *n,uint32_t v){
 if(*n>108)return;b[(*n)++]='0';b[(*n)++]='x';for(int k=28;k>=0;k-=4){uint32_t x=(v>>k)&15u;b[(*n)++]=(char)(x<10?'0'+x:'a'+x-10);}}
EXT static void cs_line(uintptr_t base,const char *why,uint8_t *e,int32_t stage,uint32_t ns,uint32_t ms){
 static const char t_p[]="U3MP co-op: ",t_st[]=": stage ",t_of[]="/",t_sc[]=" script ",t_ns[]=", net state ",t_ms[]=", match ",
  t_lv[]=", lives ",t_t[]=", t ",t_h[]=" host",t_g[]=" guest",t_neg[]="-";
 if(X.coop[30]>=300)return;
 uint8_t *mgr=(uint8_t*)(base+0x17cb060u),*sl=*(uint8_t**)(e+0x48),*st=sl?*(uint8_t**)(sl+0x10):0;uint32_t cnt=sl?*(uint32_t*)(sl+8):0;
 uint8_t *ps=(uint8_t*)(base+0x17d6420u);int host=!*(uint64_t*)(ps+0x18)||*(uint32_t*)(ps+0x12e4)==*(uint32_t*)(ps+0x12e8);
 uint32_t now=*(volatile uint32_t*)(base+0x17b4a90u+0x114);
 char b[128];int n=0;ol01_cat(b,&n,t_p);ol01_cat(b,&n,why);ol01_cat(b,&n,t_st);
 if(stage<0)ol01_cat(b,&n,t_neg);else ol01_dec(b,&n,(uint32_t)stage);ol01_cat(b,&n,t_of);ol01_dec(b,&n,cnt);
 ol01_cat(b,&n,t_sc);cs_hex(b,&n,(st&&stage>=0&&(uint32_t)stage<cnt)?*(uint32_t*)(st+(size_t)stage*0x78+0x28):0u);
 ol01_cat(b,&n,t_ns);cs_hex(b,&n,ns);ol01_cat(b,&n,t_ms);ol01_dec(b,&n,ms);
 ol01_cat(b,&n,t_lv);ol01_dec(b,&n,*(uint32_t*)(mgr+0x6aa8));ol01_cat(b,&n,t_t);ol01_dec(b,&n,now/300u);ol01_cat(b,&n,host?t_h:t_g);
 b[n<127?n:127]=0;ol01_print(base,b);X.coop[30]++;X.coop[31]=now;}
EXT static void cs_tick(uintptr_t base,ProfileState *s){
 static const char w_set[]="start stage set (U3MP_COOP_START_STAGE)",w_chg[]="stage changed",w_st[]="state changed",w_hb[]="alive";
 if(!*(volatile uint8_t*)(base+0x17d5c61u))return;                        /* MP active */
 u3x_coop_tick(base,s,ol01_print);                                          /* v7.253 coop: R10 late joiner's co-op index */
 {uint32_t ng=X.coop[25]>>16;int16_t *sel=(int16_t*)(base+0x17d167cu);   /* U3MP_COOP_NETGAME: the co-op Custom Game lobby's choice */
  if(ng&&*(uint32_t*)(base+0x17d603cu)==2&&*(uint8_t*)(base+0x17d6065u)&&*(volatile uint32_t*)(base+0x17d1868u)!=2&&*sel!=(int16_t)(ng-1)){
   static const char t_ng[]="U3MP co-op: Custom Game lobby selection set to net game (U3MP_COOP_NETGAME) ";
   *sel=(int16_t)(ng-1);X.coop[26]+=0x10000u;
   if(!(X.coop[25]&1)&&X.coop[30]<300){char b[128];int n=0;ol01_cat(b,&n,t_ng);ol01_dec(b,&n,ng-1);b[n]=0;ol01_print(base,b);X.coop[30]++;}}}
 uint8_t *e=netgame_cur(base,s);if(!e||*(int32_t*)(e+0xc)!=11)return;     /* co-op adventure netgames only */
 uint8_t *mgr=(uint8_t*)(base+0x17cb060u),*sl=*(uint8_t**)(e+0x48);uint32_t cnt=sl?*(uint32_t*)(sl+8):0;
 uint32_t ns=*(volatile uint32_t*)(base+0x1b68810u),ms=*(volatile uint32_t*)(base+0x17d1868u);
 int playing=ns==0x1d||ns==0x1e;
 int32_t stage=*(volatile int32_t*)(mgr+0x66f8);
 uint32_t want=X.coop[24],quiet=X.coop[25]&1;
 if(want&&want-1<cnt&&ms!=2&&!playing){
  *(int32_t*)(base+0x17d7a50u+0xcc)=(int32_t)(want-1);
  if(stage!=(int32_t)(want-1)){*(int32_t*)(mgr+0x66f8)=(int32_t)(want-1);stage=(int32_t)(want-1);X.coop[26]++;X.coop[27]=(uint32_t)stage;
   if(!quiet)cs_line(base,w_set,e,stage,ns,ms);}}
 uint32_t key=(ns&0xffffu)|ms<<16;
 if((uint32_t)stage!=X.coop[27]){X.coop[27]=(uint32_t)stage;X.coop[28]++;if(!quiet)cs_line(base,w_chg,e,stage,ns,ms);}
 else if(key!=X.coop[29]){if(!quiet)cs_line(base,w_st,e,stage,ns,ms);}
 else if(!quiet&&playing&&((X.coop[25]&2)||want)&&*(volatile uint32_t*)(base+0x17b4a90u+0x114)-X.coop[31]>=3000u)cs_line(base,w_hb,e,stage,ns,ms);
 X.coop[29]=key;}
#pragma clang section text="" rodata=""
/* ===== end v7.102 agent 3 ===== */
EXT static void adv_tick(uintptr_t base,ProfileState *s){
 u3x_adv_tick(base,s);}   /* v7.198 C++ */
EXT static int adv_source(uintptr_t base,int32_t *event,ProfileState *s){
 return u3x_adv_source(base,event,s);}   /* v7.198 C++ */
/* ===== a012: the multiplayer lobby page (PAGE_MULTIPLAYER 0x53cbb5f2) =====
 * PS4's handler for this page is empty (0x66e560), so the helper answers its events (kind 6): what the lobby shows when it
 * opens, what Back does (the question "Leave Multiplayer?"), messages about a lost connection or a full or closed party, the
 * player info sent to the others, and new content.
 * Where PS4 keeps things: menu 0x17bd080, its dialog at +0x1438, its popup page at +0x898; event +0x10 = "handled"; net state
 * 0x17d5c58: +8 LAN, +9 multiplayer on, +0x28 error, +0x3e8 / +0x3e9, mode 0x17d603c; split screen is on when 0x17d7b06 is set
 * or 0x17f2fc0 is 3; busy byte 0x1b68a48; party session 0x17dc298 (its leader: no room, or the own id is the host's);
 * content flags 0x17c3a40[pack].
 * What needs the online services goes through the table ona_*; without them its stand-ins answer "no service": party messages
 * (0x110), notices of the server (net +0x410: texts of table 0xffac56f2, PAGE_MULTIPLAYER_BAN), and whether chat is allowed
 * (+0x3e9).
 * Not there: a second user signing in, the Facebook reward, the missions notice, the challenge statistics, and the automatic
 * start for developers.
 * Switch U3MP_PAGEMP=0 (ea[1] bit 3): off (the quit count a010 still runs). Diagnostics ea[40..45]. */
typedef struct { uint32_t init;
 int (*party_send)(uintptr_t base,uint32_t msg,const void *data,uint32_t len);
 int32_t (*server_notice)(uintptr_t base,int32_t *arg);       /* -1: none */
 int (*chat_restricted)(uintptr_t base);
 /* v2 (a013, ONLINE-IFACE-A.md section 2/3): leaderboards and the friends-board name lists */
 int32_t (*lb_get)(uintptr_t base,uint32_t board,const char *names,uint32_t n,uint8_t *rows,uint8_t *blobs,uint32_t max);
 int32_t (*lb_range)(uintptr_t base,uint32_t board,uint32_t first,uint32_t last,uint8_t *rows,uint8_t *blobs,uint32_t max);
 int32_t (*lb_update)(uintptr_t base,uint32_t board,const char *name,int64_t score,const uint8_t *blob64);
 int32_t (*lb_poll)(uintptr_t base,int32_t ticket);   /* -2 pending, -1 failed/offline, else rows */
 uint32_t (*session_names)(uintptr_t base,char *out,uint32_t max);
 uint32_t (*friend_names)(uintptr_t base,char *out,uint32_t max);
 /* v3 (a018, ONLINE-IFACE-A.md section 4): sceNpBasic friend list / presence / players history, report-server.
  * npid = 0x24 bytes (the name, NUL padded); pres = 0x190 bytes: title[0x80], status[0x80], data[0x80], u64 size, u32 state
  * (0 offline, 1 in context = in this game, 2 out of context), u32 pad (= PS4 NetFriends entry +0x28). */
 int32_t (*fr_count)(uintptr_t base);                                         /* GetFriendListEntryCount: -1 not signed in */
 int32_t (*fr_get)(uintptr_t base,uint32_t i,uint8_t *npid,uint8_t *pres);   /* GetFriendPresenceByIndex: 0 / -1 */
 int32_t (*fr_presence)(uintptr_t base,const uint8_t *npid,uint8_t *pres);   /* GetFriendPresenceByNpId: 0 / -1 */
 int32_t (*fr_event)(uintptr_t base,uint8_t *npid);                          /* next friend event: 0 offline, 1 presence, -1 none */
 int32_t (*presence_set)(uintptr_t base,const uint8_t *pres,uint32_t options);/* SetPresenceDetails (options 3): 0 / <0 */
 int32_t (*fr_add)(uintptr_t base,const uint8_t *npid,const char *msg);      /* AddFriend (request; mutual = friends) */
 int32_t (*pm_add)(uintptr_t base,const uint8_t *npid,const char *desc);     /* AddPlayersHistory */
 int32_t (*pm_count)(uintptr_t base);                                         /* GetPlayersHistoryEntryCount(1) */
 int32_t (*pm_get)(uintptr_t base,uint32_t i,uint8_t *npid);                 /* GetPlayersHistoryEntry(1, i) */
 int32_t (*report)(uintptr_t base,const char *line);                          /* one "report %s %s %s\n" line to report-server */
 /* v4 (a020, ONLINE-IFACE-A.md section 5): NP Basic messages between profiles, Naughty Dog's invite-server */
 int32_t (*msg_send)(uintptr_t base,const uint8_t *npid,uint32_t type,const void *data,uint32_t len);   /* SendMessage {u32 type, data}: 0 / -1 */
 int32_t (*msg_event)(uintptr_t base,uint8_t *npid,uint32_t *type,uint8_t *data,uint32_t max);         /* next received message: length, -1 none */
 int32_t (*inv_send)(uintptr_t base,const uint8_t *target,const uint8_t *blob48);                      /* "invite-send %s %s": 0 / -1 */
 int32_t (*inv_list)(uintptr_t base,const uint8_t *me,uint8_t *blobs,uint32_t max);                    /* "invite-list %s": ticket (lb_poll -> rows) / -1 */
 int32_t (*inv_delete)(uintptr_t base,const uint8_t *me,const uint8_t *blob48);                        /* "invite-delete %s %s": ticket (inv_poll >= 0 done) / -1 */
 int32_t (*inv_poll)(uintptr_t base,int32_t ticket);   /* v7.60 so01: an inv_list / inv_delete ticket: -2 pending, -1 failed, else rows (list) / 0 (delete) */
} OnlineIfaceA;
#define ONA_V2
#define ONA_V3
#define ONA_V4
static OnlineIfaceA ona EXT_BSS;
EXT static int ona_stub_party_send(uintptr_t base,uint32_t msg,const void *data,uint32_t len){(void)base;(void)msg;(void)data;(void)len;return 0;}
EXT static int32_t ona_stub_server_notice(uintptr_t base,int32_t *arg){(void)base;if(arg)*arg=0;return -1;}
EXT static int ona_stub_chat_restricted(uintptr_t base){return *(uint8_t*)(base+0x17d5c58u+0x3e9);}
EXT static int32_t ona_stub_lb_get(uintptr_t base,uint32_t board,const char *names,uint32_t n,uint8_t *rows,uint8_t *blobs,uint32_t max){
 (void)base;(void)board;(void)names;(void)n;(void)rows;(void)blobs;(void)max;return -1;}   /* PS3: no connection */
EXT static int32_t ona_stub_lb_range(uintptr_t base,uint32_t board,uint32_t first,uint32_t last,uint8_t *rows,uint8_t *blobs,uint32_t max){
 (void)base;(void)board;(void)first;(void)last;(void)rows;(void)blobs;(void)max;return -1;}
EXT static int32_t ona_stub_lb_update(uintptr_t base,uint32_t board,const char *name,int64_t score,const uint8_t *blob64){
 (void)base;(void)board;(void)name;(void)score;(void)blob64;return -1;}
EXT static int32_t ona_stub_lb_poll(uintptr_t base,int32_t ticket){(void)base;(void)ticket;return -1;}
EXT static uint32_t ona_stub_names(uintptr_t base,char *out,uint32_t max){(void)base;(void)out;(void)max;return 0;}
/* v3 offline stubs (agent A a018): PS3 not signed in to PSN: sceNp calls fail, the friend list and history are empty */
EXT static int32_t ona_stub_fr_count(uintptr_t base){(void)base;return -1;}
EXT static int32_t ona_stub_fr_get(uintptr_t base,uint32_t i,uint8_t *npid,uint8_t *pres){(void)base;(void)i;(void)npid;(void)pres;return -1;}
EXT static int32_t ona_stub_fr_presence(uintptr_t base,const uint8_t *npid,uint8_t *pres){(void)base;(void)npid;(void)pres;return -1;}
EXT static int32_t ona_stub_fr_event(uintptr_t base,uint8_t *npid){(void)base;(void)npid;return -1;}
EXT static int32_t ona_stub_presence_set(uintptr_t base,const uint8_t *pres,uint32_t options){(void)base;(void)pres;(void)options;return -1;}
EXT static int32_t ona_stub_fr_add(uintptr_t base,const uint8_t *npid,const char *msg){(void)base;(void)npid;(void)msg;return -1;}
EXT static int32_t ona_stub_pm_add(uintptr_t base,const uint8_t *npid,const char *desc){(void)base;(void)npid;(void)desc;return -1;}
EXT static int32_t ona_stub_pm_count(uintptr_t base){(void)base;return -1;}
EXT static int32_t ona_stub_pm_get(uintptr_t base,uint32_t i,uint8_t *npid){(void)base;(void)i;(void)npid;return -1;}
EXT static int32_t ona_stub_report(uintptr_t base,const char *line){(void)base;(void)line;return -1;}
/* v4 offline stubs (agent A a020): not signed in: messages fail, no invite-server */
EXT static int32_t ona_stub_msg_send(uintptr_t base,const uint8_t *npid,uint32_t type,const void *data,uint32_t len){(void)base;(void)npid;(void)type;(void)data;(void)len;return -1;}
EXT static int32_t ona_stub_msg_event(uintptr_t base,uint8_t *npid,uint32_t *type,uint8_t *data,uint32_t max){(void)base;(void)npid;(void)type;(void)data;(void)max;return -1;}
EXT static int32_t ona_stub_inv_send(uintptr_t base,const uint8_t *target,const uint8_t *blob48){(void)base;(void)target;(void)blob48;return -1;}
EXT static int32_t ona_stub_inv_list(uintptr_t base,const uint8_t *me,uint8_t *blobs,uint32_t max){(void)base;(void)me;(void)blobs;(void)max;return -1;}
EXT static int32_t ona_stub_inv_delete(uintptr_t base,const uint8_t *me,const uint8_t *blob48){(void)base;(void)me;(void)blob48;return -1;}
EXT static int32_t ona_stub_inv_poll(uintptr_t base,int32_t ticket){(void)base;(void)ticket;return -1;}
EXT static OnlineIfaceA *ona_get(void){
 if(!ona.init){ona.party_send=ona_stub_party_send;ona.server_notice=ona_stub_server_notice;ona.chat_restricted=ona_stub_chat_restricted;
  ona.lb_get=ona_stub_lb_get;ona.lb_range=ona_stub_lb_range;ona.lb_update=ona_stub_lb_update;ona.lb_poll=ona_stub_lb_poll;
  ona.session_names=ona_stub_names;ona.friend_names=ona_stub_names;
  ona.fr_count=ona_stub_fr_count;ona.fr_get=ona_stub_fr_get;ona.fr_presence=ona_stub_fr_presence;ona.fr_event=ona_stub_fr_event;
  ona.presence_set=ona_stub_presence_set;ona.fr_add=ona_stub_fr_add;ona.pm_add=ona_stub_pm_add;ona.pm_count=ona_stub_pm_count;
  ona.pm_get=ona_stub_pm_get;ona.report=ona_stub_report;
  ona.msg_send=ona_stub_msg_send;ona.msg_event=ona_stub_msg_event;ona.inv_send=ona_stub_inv_send;ona.inv_list=ona_stub_inv_list;ona.inv_delete=ona_stub_inv_delete;ona.inv_poll=ona_stub_inv_poll;ona.init=1;}
 return &ona;}
EXT static int pm_splitscreen(uintptr_t base){return u3x_split_screen(base);}   /* v7.176 C++ */
EXT static uint32_t pm_popup(uintptr_t base){return u3x_popup_id(base);}   /* v7.176 C++ */
EXT static void pm_pinfo(uintptr_t base){u3x_send_player_info(base);}   /* v7.176 C++ */
EXT static void pm_show(uintptr_t base,ProfileState *s,uint32_t page,int a){
 u3x_page_show(base,s,page,a);}   /* v7.176 C++ */
/* one content notice (1.19 0x2990bc.. / 0x299308.. / 0x299554..): pack flag, DC table, record +0x1ad0 bit, grant, HUD line, save */
EXT static void pm_notice(uintptr_t base,ProfileState *s,uint32_t pack,uint32_t dc,uint32_t bit,uint32_t txt,int items){
 u3x_content_notice(base,s,pack,dc,bit,txt,items);}   /* v7.176 C++ */
EXT static void pagemp119(uintptr_t base,ProfileState *s,int32_t *ev){
 u3x_multiplayer_page(base,s,ev);}   /* v7.176 C++ */
/* ===== a013: the leaderboards =====
 * The leaderboard list of PS4 stays empty: its page, its list and its four boards are there, but nothing asks a server for
 * rows or sends the player's own results. This part does both through the online services' table (lb_get, lb_range, lb_update,
 * lb_poll): a question is sent, and the per-frame tick picks up the answer. Without the services the page says that it cannot
 * connect.
 * PS4's manager is at 0x17d6230: +0 own name (0x24), +0x24 friends rows, +0x28 rows, +0x30 extra data, +0x38 names, +0x40 and
 * +0x48 the rows and data being filled, +0x50 flag, +0x58 busy, +0x60 board, +0x64 page asked for, +0x68, +0x70 row count,
 * +0x74 page, +0x78 reset, +0x7c board number, +0x80 friends only, +0x81 refresh. The results waiting to be sent are the
 * helper's own, because PS4 made that area smaller; so are the buffers (102 names).
 * Boards, in ea[200..211] as {board, columns, title}: 0x514 Competitive Kills, 0x515 Money, 0x516 Competitive Wins, 0x517
 * Co-op. PS4's own page turns through them and names them. a015 (the owner's decision): no tournament boards.
 * Boards above 0x513 change every week, by 4 times the week number of entry 0x8466d21a; while the net.bin has no such entry
 * the week is 0.
 * Switch U3MP_LB119=0 (ea[1] bit 4): no leaderboards, and PS4's own code after a match. Diagnostics ea[48..56]. */
typedef struct { char name[0x5c]; uint32_t rank; uint8_t pad0[0x10]; int64_t score; uint8_t pad1[8]; } LbRowA;   /* 0x80 */
#define LB_TAB 200
#define LBM(b) ((uint8_t*)((b)+0x17d6230u))
static uint8_t lb_rows[11*0x80] EXT_BSS,lb_blobs[11*0x40] EXT_BSS,lb_names[102*0x24] EXT_BSS,lb_trows[102*0x80] EXT_BSS,
 lb_tblobs[102*0x40] EXT_BSS;
/* v7.206 C++: the manager's init, query, submit, worker steps and the widget tail are u3x_lb_* in u3x_fixes.cpp (the
 * buffers above stay here while m02_lb_local uses them) */
EXT static int lb_off(void){return u3x_lb_off();}
EXT static int lb_submit(uintptr_t base,ProfileState *s,uint32_t board,int64_t score,const uint8_t *blob){return u3x_lb_submit(base,s,board,score,blob);}
EXT static void lb_tick119(uintptr_t base,ProfileState *s){u3x_lb_tick(base,s);}
static void pm119(uintptr_t base,ProfileState *s,uint8_t *param);
EXT static int lb_kind(uintptr_t base,ProfileState *s,uint64_t *ev,int kind){return u3x_lb_kind(base,s,ev,kind);}
/* ===== a013: what a match leaves in the players' records =====
 * Replaces PS4's own step after a match (0x678b00, kind 67), which follows older rules. For each local player: the in-match
 * flag goes, results, streaks, statistics and the weekly counts go into the record (weekly: rec+0x1f24, +0x1f28, +0x1f2c,
 * +0x1f30, +0x1f34), money and level are worked out, the profile is saved and the leaderboards get the results. A match that
 * a party gave up counts too. The map 0x5242014b is left out of some counts.
 * Where PS4 keeps what this reads: game manager 0x17cb060: +0x370 + 8 * user the local players, +0x380 the host, +0x390 +
 * 0x9c0 * i player i, +0x34d / +0x34e, +0x6808 / +0x680c mode, +0x6a48, +0x661c net game (record in 0x3b9a067d, 0xd0 apart,
 * type +0xc, +0xb8); a player's +0xe1 and +0x21c team. Statistics 0x17dd778 (count +8, keys +0x50ec, 0xa4 apart, blocks
 * +0x60d4, 0x130 apart), teams 0x17e338c (0x130 apart), weapon statistics 0x17d3630, sessions 0x17d6420 (match) and
 * 0x17dc298 (party, +0x1334 = leave), net state 0x1b68810 and its clock 0x1b68814, abort flag 0x16e7170, recorded flag
 * 0x1b68a18 + 4 * user.
 * Co-op is net game type 4, 8, 9, 11, 13, 16, 17 or 18.
 * Not there: the challenge statistics (their table 0xb630d01c is not in the PS4 data; ea[57] counts the asks) and, a015, the
 * tournaments (the owner's decision): every player counts as "not in a tournament". Diagnostics ea[59..61]. */
#define PMR(u) lg_rec(base,s,lg_profile(base,(u)))
/* v7.210 C++: the post-match handler and its helpers are u3x_pm_* in u3x_fixes.cpp */
EXT static void pm_add(uintptr_t base,ProfileState *s,uint32_t u,uint32_t off,int32_t v){uint8_t *r=PMR(u);*(int32_t*)(r+off)+=v;}
EXT static uint8_t *pm_ngentry(uintptr_t base,ProfileState *s){return u3x_pm_ngentry(base,s);}
EXT static int32_t pm_type(uintptr_t base,ProfileState *s){return u3x_pm_type(base,s);}   /* f_30e004 */
EXT static int pm_coop(uintptr_t base,ProfileState *s){return u3x_pm_coop(base,s);}   /* f_310c68 */
EXT static int pm_ranked(uintptr_t base,ProfileState *s){return u3x_pm_ranked(base,s);}   /* f_315240 */
#define n13_mm X.ea[94]   /* the flag lives in ExtState (no BSS symbol moves) */
EXT static void pm119(uintptr_t base,ProfileState *s,uint8_t *param){u3x_pm119(base,s,param);u3x_mm_after_match(base);}   /* v7.254 open O7: matchmaking stays in the room */
/* ===== a018: friends =====
 * The friends page of PS4 is there, but nothing fills it. This part keeps the friends list, what each friend is playing, the
 * players met in matches, the header of the friend's page, and tells the friends what this player is doing. Everything comes
 * from the online services' table; without them the player counts as not signed in.
 * The list is PS4's own object 0x17caeb0, which PS4's pages read: +0 count, +4 room for, +8 entries, +0x10 players met
 * (count), +0x14 room for, +0x18 their entries (0x28 bytes, the name first), +0x20 "players met changed", +0x21 own name
 * (0x24), +0x48 / +0x50 two blocks of 0x1b4, +0x60 what was told last (0x60), +0xc0 when to tell again, +0xc8 busy (every
 * reader tests it), +0xd0 / +0xe0 the same for the players met, +0xe8 / +0xec / +0xf0 new players (room, count, 16 names).
 * A friend's entry has 0x240 bytes: +0 flag, +1 name, +0x28 details: title +0, status +0x80, data +0x100, its length +0x180
 * (u64), state (entry +0x1b0). PS4's pages take state 1 as "in this game", so FR_IN = 1, FR_OUT = 2 (another game; the
 * servers do not report it) and FR_OFF = 0; the list shows them in this order (fr_rank).
 * A list is fetched within one helper tick; the busy word is set meanwhile, as the readers expect.
 * Not there: online names and pictures, and Facebook (the owner's decision); its fields stay 0.
 * Switch U3MP_FRIENDS119=0 (ea[1] bit 5). Diagnostics ea[64..95]. */
#define NFB(b) ((uint8_t*)((b)+0x17caeb0u))
#define FE_SZ 0x240u
#define FR_OFF 0
#define FR_IN 1
#define FR_OUT 2
/* v7.61 so02: f_3255b4(net) = net+0xc -> PS4 0x17d5c68. PS3 1.19 NetInit 0x297060..0x2970a0 sets it to DC net.bin 0x6f1c3f87 (0x64
 * in patch 18) OR the title's net-version family (u3h_key_family: retail, or beta / demo for the titles of f_449a8); PS4 never stores to it (0 from .bss), so the helper
 * keeps PS3's value there. fr_key_v: the beta form, taken over from a U3 friend's presence (RPCN thread). */
#define SO_NET_KEY (u3h_key_family(0) | 0x74u)   /* v7.66 rf01: the community game data's net.bin version (RPCS3 1.19 sends 0x74), retail family */
#define SO_NET_KEY_DEV (u3h_key_family(1) | 0x74u)
static volatile uint32_t fr_key_v EXT_BSS;
EXT static uint32_t fr_key(uintptr_t b){uint32_t k=__atomic_load_n(&fr_key_v,__ATOMIC_RELAXED);if(!k)k=SO_NET_KEY;
 uint32_t *p=(uint32_t*)(b+0x17d5c58u+0x10);if(*p!=k)*p=k;return k;}
EXT static int fr_key_ok(uintptr_t b,uint32_t k){return u3x_key_ok(b,k);}   /* r2 S10 C++ (private) */
#define FR_KEY(b) fr_key(b)
#define FR_CLOCK(b) (*(int32_t*)((b)+0x17b4a90u+0x114))  /* PS3 0x11dfdb0+0xf8 (300/s; the 0x122c240 copy = PS4 0x1b68814) */
static uint8_t nf_ent[100*0x240] EXT_BSS;    /* f_3000f0: heap 0x1b, 100 x 0x2f0 */
static uint8_t nf_pmv[50*0x28] EXT_BSS;      /* 50 x 0x28 */
static uint8_t nf_newv[0x10*0x24] EXT_BSS;   /* 0x10 x 0x24 */
static uint8_t nf_blk[2][0x1b8] EXT_BSS;     /* the two 0x1b4 blocks (+0x1b0 = 0) */
static uint8_t nf_pmtarget[0x24] EXT_BSS;    /* PS3 0x122c6b8 (players-met NpId for Add Friend); PS4 dropped it */
static char fr_buf[4][0x100] EXT_BSS;        /* f_24e748 / f_24e7c4 rotating result buffers */
static uint32_t fr_bufi EXT_BSS;
static const char fr_title[]="Uncharted 3: Drake's Deception\xe2\x84\xa2";   /* PS3 0x11e4480, built at 0x42e34 from 0xda1e18 */
EXT static int fr_off(void){return (X.ea[1]&0x20u)!=0;}
EXT static int fr_strcmp(uintptr_t base,const void *a,const void *b){return ((int(*)(const void*,const void*))(base+0x139c710u))(a,b);}   /* PS4 libc strcmp (PS3 f_d78720; sceNpUtilCmpNpId on the NpId) */
EXT static int fr_strcasecmp(const char *a,const char *b){return u3x_strcasecmp(a,b);}   /* v7.128 C++ */
EXT static uint8_t *fr_ent(uintptr_t base,uint32_t i){return *(uint8_t**)(NFB(base)+8)+(size_t)i*FE_SZ;}
EXT static uint8_t *fr_pdata(uintptr_t base,uint8_t *e){return u3x_fr_pdata(base,e);}   /* f_2ff268; r2 S10 C++ (private) */
EXT static int fr_in_title(uint8_t *e){return u3x_friend_in_game(e,fr_title);}   /* v7.128 C++ */
/* r2 G18 (u3x_fixes.cpp r2 groups): the friend list functions below forward to the C++ part */
__attribute__((visibility("hidden"))) int u3x_friend_in_session(uintptr_t base,const uint8_t *e);
__attribute__((visibility("hidden"))) uint8_t *u3x_friend_find(uintptr_t base,const void *id);
__attribute__((visibility("hidden"))) void u3x_friend_click(uintptr_t base,const int32_t *ev);
__attribute__((visibility("hidden"))) void u3x_met_click(uintptr_t base,const int32_t *ev,uint8_t *target);
__attribute__((visibility("hidden"))) void u3x_wait_popup(uintptr_t base,uint32_t text_id,uintptr_t callback);
__attribute__((visibility("hidden"))) int32_t u3x_match_time_left(uintptr_t base,void *s);
__attribute__((visibility("hidden"))) int u3x_match_end_time(uintptr_t base,void *s,int64_t *out);
EXT static int fr_in_session(uintptr_t base,uint8_t *e){return u3x_friend_in_session(base,e);}   /* r2 G18 */
EXT static uint8_t *fr_find(uintptr_t base,const void *npid){return u3x_friend_find(base,npid);}   /* r2 G18 */
static uint8_t fr_tmp[0x240] EXT_BSS;
/* v7.120 C++: in this game > online > offline, then name ignoring case (u3x_friend_sort) */
EXT static void fr_sort(uint8_t *v,int64_t n){u3x_friend_sort(v,(uint32_t)n,fr_tmp);}
/* f_2ff548(nf, userinfo, presence): an NpId already listed is flagged for a presence refresh; a new one is appended */
EXT static void fr_add(uintptr_t base,const uint8_t *npid,const uint8_t *pres){
 u3x_friend_add(base,npid,pres);}   /* v7.157 C++ */
/* f_2ff4b0: clear the details, GetFriendPresenceByNpId into them, flag 0 */
EXT static void fr_refresh_one(uintptr_t base,uint8_t *e){
 u3x_friend_refresh_one(base,e);}   /* v7.157 C++ */
/* f_300e74: refresh the flagged entries, sort; the Facebook half needs f_93a5e0 (FB signed in), never true here */
EXT static void fr_refresh(uintptr_t base){
 u3x_friend_refresh(base);}   /* v7.157 C++ */
/* f_2fffd0 (list thread): only while the list is empty: GetFriendListEntryCount (capped at max), then
 * GetFriendPresenceByIndex(i) -> f_2ff548 for each; thread field 0 */
EXT static void fr_list_thread(uintptr_t base){
 u3x_friend_list_thread(base);}   /* v7.157 C++ */
/* f_2ff3a4: clear the published data and publish the title-only presence (SetPresenceDetails(details, 3)) */
EXT static void fr_presence_clear(uintptr_t base,ProfileState *s){
 u3x_presence_clear(base,s);}   /* v7.157 C++ */
/* time left in the match in clock units */
/* Tells the online service what this player is doing (0x60 bytes): online only (net +8 == 0), looked at every 1500 of the
 * clock, sent (SetPresenceDetails(details, 3)) only when something changed; after a failure again after 3000. PS4 removed the
 * calls, so the helper's tick makes them. */
JPX static void fr_presence_tick(uintptr_t base,ProfileState *s){
 u3x_presence_tick(base,s);}   /* v7.157 C++ (the match end time stays in C: x87 float) */
/* f_3011a8(nf, names, n, flag): flag 0 = players-met list (skip friends and NpIds already listed); flag 1 = new players
 * from a match (skip friends and NpIds already in the players-met list; up to 0x10), then the add-history thread */
EXT static void fr_pm_add(uintptr_t base,ProfileState *s,const uint8_t *names,uint32_t n,int flag);
EXT static void fr_pm_hist_thread(uintptr_t base,ProfileState *s){   /* f_300c5c: AddPlayersHistory(name, title) for each new non-friend */
 u3x_history_thread(base,s);}   /* v7.163 C++ */
EXT static void fr_pm_add(uintptr_t base,ProfileState *s,const uint8_t *names,uint32_t n,int flag){
 u3x_players_met_add(base,s,names,n,flag);}   /* v7.163 C++ */
/* At the start of an online match the names of the other players (0 to 9, net player +0x5b8; not the local ones) go into the
 * "players met" list. Called from the helper's match setup (kind 10). */
EXT static void fr_match_players(uintptr_t base,ProfileState *s){
 u3x_recent_match(base,s);   /* v7.254 recent: the remote players to u3-recent-players.txt (launcher "Recently played") */
 u3x_match_players(base,s);}   /* v7.163 C++ */
/* friends who go offline (0) or change what they do (1) */
EXT static void fr_events(uintptr_t base){
 u3x_friend_events(base);}   /* v7.163 C++ */
EXT static void fr_fb_tab(ProfileState *s);
/* v7.279: the friend list changed (FriendNew / FriendLost, RPCN thread so_notify): our presence goes out again */
static volatile uint8_t so_pres_force EXT_BSS;
EXT static void fr_tick(uintptr_t base,ProfileState *s){
 if(fr_off())return;uint8_t *nf=NFB(base);if(!*(uint8_t**)(nf+8))return;
 if(*(uint64_t*)(nf+0xc8))fr_list_thread(base);
 fr_events(base);
 mq_events(base);   /* agent A a020: GetEvent type 2 -> f_35a308 */
 if(so_pres_force){so_pres_force=0;u3x_presence_force(base);}   /* v7.279 */
 fr_presence_tick(base,s);
 fr_fb_tab(s);
 fi_tick(base,s);   /* agent A a020: invite requests, NetUpdate message 0x11d */
 fj_reply_tick(base);so_game_tick(base);fj_watch(base,s);jip_tick(base);fj_dir_tick(base,s);pj_tick(base);}   /* v7.60 so01: the inviter's 0x10c reply, invite-server results; v7.104 jip */
/* ---- quick actions (PS3 f_264aa8 / f_26e0a0 = PS4 struct {arg, page, count, (text, action) x 8} -> 0x6528d0(menu, qa, 1)) ---- */
typedef struct {uint32_t arg,page;int32_t n;uint32_t p[16];} FrQa;
EXT static void fr_qa_push(uintptr_t base,FrQa *q){
 /* user decision: View Profile (sceNpProfileCallGui, the PSN system profile; actions 0x3fe6f70e friends / 0xe1810202 players
  * met) has no counterpart, so it is taken out of the list the way a011 hides dead options */
 X.ea[77]+=(uint32_t)u3x_quick_action_drop_profiles(q);   /* v7.134 C++ */
 if(!q->n)return;   /* f_26e0a0(menu, qa, 1) returns on an empty list */
 ((void(*)(void*,void*,int))(base+0x6528d0u))((void*)(base+0x17bd080u),q,1);}
/* LIST_PSN_FRIENDS row click 0x7e4e92d5: u3x_friends_row_click (v7.234 #91; a friend, or an invite on the Invites tab) */
/* LIST_PLAYERSMET row click 0x369314b2: the players-met id for Add Friend goes to nf_pmtarget */
EXT static void fr_pm_click(uintptr_t base,int32_t *ev){u3x_met_click(base,ev,nf_pmtarget);}   /* r2 G18 */
/* ShowWaitPopup(menu, text, callback) */
EXT static void fr_wait_popup(uintptr_t base,uint32_t text_id,uintptr_t cb){u3x_wait_popup(base,text_id,cb);}   /* r2 G18 */
/* Report Player (f_2902e8 case 0x0ecbd5bd, the report-server REPORT line): removed in pl01 (no server answers it) */
/* Add Friend (catch-all case 0x20d51153, 0x29128c): sceNpBasicAddFriend(players-met NpId 0x122c6b8, text 0x2de07d54, -1).
 * PS3 then raises the "system GUI open" byte 0x12fd684 (the PSN dialog); the community server has no dialog, nothing to wait for. */
EXT static void fr_add_friend(uintptr_t base,ProfileState *s){
 if(ona_get()->fr_add(base,nf_pmtarget,text(base,s,0x2de07d54u))<0)X.ea[84]++;else X.ea[83]++;}
/* catch-all actions (PS3 1.19 f_2902e8): returns 1 when handled. View Profile (0x3fe6f70e / 0xe1810202) is never offered. */
EXT static int fr_catch(uintptr_t base,ProfileState *s,uint32_t a,uintptr_t report_cb){
 if(fr_off())return 0;
 if(a==0x20d51153u){fr_add_friend(base,s);return 1;}
 (void)report_cb;return 0;}
/* ---- datasources ---- */
EXT static const char *fr_sprintf2(const char *a,const char *b){   /* f_24e748("%s%s", a, b) */
 return u3x_friend_join(a,b);}   /* v7.161 C++ */
EXT static void fr_party_suffix(uintptr_t base,ProfileState *s,char *buf,uint8_t size){   /* " - " + "[A] players in party" (f_7ab93c), size > 1 */
 u3x_friend_party_suffix(base,s,buf,size);}   /* v7.161 C++ */
EXT static uint32_t fr_activity_text(uint8_t a){return u3x_friend_activity(a);}   /* v7.161 C++ */
EXT static void fr_icon22(int32_t *ev,int32_t v){   /* type 0x22, PS3 [2..10] -> PS4 [2],[4..12] */
 u3x_friend_icon(ev,v);}   /* v7.161 C++ */
EXT static int32_t fr_state_icon(uintptr_t base,uint8_t *e){return u3x_friend_state_icon(base,e);}   /* v7.161 C++ */
/* the current tab of the top page: f_34e7ec (DC 0xf1514340 row for (page, LAN byte) -> tabs[cur].text) */
EXT static uint32_t fr_tab(uintptr_t base,ProfileState *s){
 return u3x_page_tab_text(base,s);}   /* v7.161 C++ */
/* LIST_PSN_FRIENDS (0xae, PS4 RET 0x76c4d0): PS3 1.19 f_350724 */
EXT static int fr_list_source(uintptr_t base,int32_t *ev,ProfileState *s){
 return u3x_friend_list(base,ev,s);}   /* v7.161 C++ */
/* LIST_FACEBOOK (0xaf, PS4 0x76c4e0): hidden (user decision: no Facebook); op 8 = 0, op 1 = "" */
EXT static int fr_fb_source(uintptr_t base,int32_t *ev){
 uint8_t *src=*(uint8_t**)((uint8_t*)ev+0x98);if(!src||*(uint32_t*)(src+0x1c)!=0x4c414eafu)return 0;
 if(native_gate_closed(base,ev))return 1;
 if(ev[0]==8)ev[1]=0;else if(ev[0]==1)set_text(ev,"");else if(ev[0]==6)ev[1]=-1;
 return 1;}
/* LIST_PLAYERSMET (0x15, PS4 0x75e2e0 = f_351954 without op 9): op 9 -> f_2ff6ec, the rest native */
EXT static int fr_pm_source(uintptr_t base,int32_t *ev,ProfileState *s){return u3x_players_met_source(base,ev,s);}   /* r2 S07 C++ */
/* PAGE_FRIENDACTIONS header (0x13, PS4 RET 0x75e150): PS3 1.19 f_3491e4, for the selected NpId 0x122c68c = 0x17c3871 */
static uint8_t fr_zero_rule[0x58] EXT_BSS;   /* f_303f18's zeroed fallback entry */
EXT static int fr_header_source(uintptr_t base,int32_t *ev,ProfileState *s){
 return u3x_friend_header(base,ev,s);}   /* v7.166 C++ */
/* the Facebook tab of PAGE_FRIENDS (user decision): DC 0xf1514340 row (0xc8d836e4, online) lists Friends, |FB| Friends
 * (0xb1bd6793, LIST_FACEBOOK 0xa94357b7), Invites, Players Met; the row loses its FB entry (PS4 rows 0x20: page, LAN, count,
 * tabs*, current; tabs 0xc each). Applied whenever the net module is loaded (the DC is reloaded with it). */
EXT static void fr_fb_tab(ProfileState *s){
 uint8_t *t=sym_table(s,0xf1514340u);if(!t)return;uint8_t *r=*(uint8_t**)(t+8);
 for(uint32_t i=0;i<*(uint32_t*)t;i++){uint8_t *x=r+(size_t)i*0x20;if(*(uint32_t*)x!=0xc8d836e4u||*(uint32_t*)(x+4)!=0)continue;
  uint32_t n=*(uint32_t*)(x+8);uint8_t *tb=*(uint8_t**)(x+0x10);if(!tb)continue;
  u3x_invite_tab_widget(tb,n);   /* v7.234 #91: the Invites tab shows the Friends list control */
  u3x_met_tab_widget(tb,n);   /* players-met: so does the Players Met tab */
  for(uint32_t k=0;k<n;k++)if(*(uint32_t*)(tb+k*0xc)==0xb1bd6793u){
   for(uint32_t j=k;j+1<n;j++)copy(tb+j*0xc,tb+(j+1)*0xc,0xc);
   *(uint32_t*)(x+8)=n-1;if(*(uint32_t*)(x+0x18)>=n-1)*(uint32_t*)(x+0x18)=0;X.ea[87]++;break;}}}
/* helper kind 68 (x-stub thunks, ev[3] = sub id on entry): 1 = LIST_PSN_FRIENDS click 0x671f60, 2 = players-met click
 * 0x671580, 3 = the report popup's page handler (f_280e38) */
EXT static int fr_kind(uintptr_t base,ProfileState *s,uint64_t *ev){
 uint32_t sub=(uint32_t)ev[3];ev[3]=0;
 if(sub==1){if(u3x_met_tab_click(base,s,(int32_t*)ev[0],nf_pmtarget))return 1;   /* players-met: Players Met tab rows */
  u3x_friends_row_click(base,s,(int32_t*)ev[0]);return 1;}   /* v7.234 #91: invite rows on the Invites tab */
 if(sub==2){fr_pm_click(base,(int32_t*)ev[0]);return 1;}
 if(sub==3)return 1;   /* pl01: the report popup is gone */
 if(sub>=4&&sub<=9)return fi_kind(base,s,sub,(int32_t*)ev[0]);   /* agent A a020 */
 (void)s;return 1;}
/* PAGE_FRIENDS / PAGE_FRIENDACTIONS widgets -> helper sources (type 21, enum 0xcf, tag 0x4c414eNN; native enum NN) */
EXT static void retag_friends(uint8_t *page){
 if(fr_off())return;uint32_t pid=*(uint32_t*)(page+8);
 if(pid!=0xc8d836e4u&&pid!=0xecc3219du)return;
 uint8_t *col=*(uint8_t**)(page+0x48);if(!col)return;uint32_t n=*(uint32_t*)col;uint8_t *it0=*(uint8_t**)(col+8);if(!it0||n>64)return;
 for(uint32_t j=0;j<n;j++){uint8_t *it=it0+j*0x68;uint32_t id=*(uint32_t*)(it+8),en=*(uint32_t*)(it+0x34);
  if(*(uint32_t*)(it+0x30)!=21||*(uint32_t*)(it+0x40)!=0)continue;
  if((pid==0xc8d836e4u&&((id==0x7e4e92d5u&&en==0xae)||(id==0xa94357b7u&&en==0xaf)||(id==0x369314b2u&&en==0x15)||(id==0x6ca335e2u&&en==0xb2)))||
     (pid==0xecc3219du&&id==0&&en==0x13)){*(uint32_t*)(it+0x34)=0xcf;*(uint32_t*)(it+0x40)=0x4c414e00u|en;X.ea[89]++;}}}
EXT static int fr_sources(uintptr_t base,int32_t *event,ProfileState *s){
 if(u3x_met_tab_rows(base,event,s))return 1;   /* players-met: the Friends list control on the Players Met tab */
 if(fr_list_source(base,event,s))return 1;
 if(fr_fb_source(base,event))return 1;
 if(fr_pm_source(base,event,s))return 1;
 if(fr_header_source(base,event,s))return 1;
 if(fi_list_source(base,event,s))return 1;   /* agent A a020 */
 return 0;}
/* f_329058 0x3290e4..0x329264: the NetFriends entries' NpIds (+1) while the list thread is idle, at most 101 */
__attribute__((visibility("hidden"))) uint32_t u3x_lb_friend_ids(uintptr_t base,char *out,uint32_t max);
EXT static uint32_t fr_lb_names(uintptr_t base,char *out,uint32_t max){return u3x_lb_friend_ids(base,out,max);}   /* r2 G29 */
/* ===== a020: party invitations and joining a party =====
 * Fills in what PS4's pages no longer do: receive and send the short messages between players, show, accept and delete
 * invitations (LIST_INVITES 0xb2 and the actions 0x6ca335e2 pick, 0xd79bd5ed accept, 0x39764828 delete), "Join Party"
 * (0x0ace8463) with its "Joining Party..." popup, and "Invite to Party" (0x45a9c65b), which first makes a party
 * ("Creating Party...") and then sends the invitation. A message of type 0x11d tells a player to look for new invitations.
 * Messages go through msg_send and msg_event, invitations through inv_*.
 * PS4's message queue: count 0x1b6d3c0, 64 entries of 0x40 bytes at 0x1b6d3d0: name +0, sender +0x24, type +0x28, data
 * +0x30, length +0x38. PS4's list of invitations at 0x17d6088: count +0, not seen +4, rows from +8 (0x28 bytes: key +0, party
 * +8, name +0x10), busy +0x198. Its rows have no room for the time an invitation was sent; fi_time and fi_blob hold that.
 * The party session is 0x17dc298: room +0x18, join done / result / joined +0xb8 / +0xbc / +0xc0, in a party +0xc8, members of
 * 0x120 bytes from +0x680 (name +0, valid +0x25, number +0x28, id +0x2c, connection +0x34), own and host's id +0x12e4 /
 * +0x12e8, +0x1338, +0x1340, +0x1374.
 * U3MP_FRIENDS119=0 (ea[1] bit 5) turns these off too. Diagnostics ea[97..127]. */
#define PS_(b) ((uint8_t*)((b)+0x17dc298u))
#define MQN(b) (*(uint32_t*)((b)+0x1b6d3c0u))
#define MQE(b,i) ((uint8_t*)((b)+0x1b6d3d0u)+(size_t)(i)*0x40)
#define FIO(b) ((uint8_t*)((b)+0x17d5c58u+0x430))
typedef struct {
 uint64_t time[10];                       /* 1.19 row +0x28 (send time, microseconds) */
 uint8_t blob[10][0x30];                  /* the 1.19 rows as invite-list returned them */
 uint8_t newrows[12][0x30];               /* invite-list result buffer */
 int32_t sel;                             /* PS3 0x122cf7c (invite selected by the click) / 0x1243aa0 (list selection) */
 int32_t lsel;
 int32_t ticket,dticket;                  /* pending invite-list / invite-delete */
 int32_t notify,oldn,del;
 uint64_t prev,seen;
} FiState;
static FiState fi_state EXT_BSS;
#define fi_time fi_state.time
#define fi_blob fi_state.blob
#define fi_new fi_state.newrows
#define fi_sel fi_state.sel
#define fi_lsel fi_state.lsel
#define fi_ticket fi_state.ticket
#define fi_dticket fi_state.dticket
#define fi_notify fi_state.notify
#define fi_oldn fi_state.oldn
#define fi_del fi_state.del
#define fi_prev fi_state.prev
#define fi_seen fi_state.seen
/* f_9497c0: sceNpManagerGetNetworkTime (NID 0xbdc07fd5) + the frame clock = microseconds since 0001-01-01 (RPCN get_psn_timestamp:
 * Unix + 62135596800 s). v7.61 so02: was Unix microseconds, which PS3's 24 h test (0x325fc8) reads as 2006054656 s old. */
EXT static uint64_t fr_usec(void){return u3x_network_usec();}   /* v7.144 C++ */
/* f_35a308(npid, type, data, len): append (no duplicate test), at most 64; data copied into heap 0x14 as NpPostMessage
 * 0x7767c0 does (0xd9eae0(len, {0x14}, 8)), so PS4's readers free it as usual */
EXT static int32_t mq_post_np(uintptr_t base,const uint8_t *npid,uint32_t type,const void *data,uint32_t len){
 return u3x_queue_post(base,npid,type,data,len);}   /* v7.144 C++ */
/* f_35a044(type, &index, remove): the first entry of that type; remove = drop it (the data is not freed, as PS3) */
EXT static int32_t mq_find(uintptr_t base,uint32_t type,uint32_t *idx,int remove){
 return u3x_queue_find(MQE(base,0),&MQN(base),type,idx,remove);}   /* v7.119 C++ */
EXT static int32_t mq_get_np(uintptr_t base,uint32_t idx,uint8_t *npid,void *data,uint32_t *len){   /* f_35a734 = PS4 0x776530 */
 return ((int32_t(*)(uint32_t,uint8_t*,void*,uint32_t*))(base+0x776530u))(idx,npid,data,len);}
EXT static int32_t mq_send(uintptr_t base,const uint8_t *npid,uint32_t type,const void *data,uint32_t len){   /* f_35a16c */
 return u3x_queue_send(base,npid,type,data,len);}   /* v7.144 C++ */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static const char js_j[]="join: asked ",js_jy[]=" (0x10b), party id known",js_jn[]=" (0x10b), no party id",
 js_c[]="join: ",js_c2[]=" party locked (presence): not asked",
 js_oa[]="join: no answer in 20 s (PS3 timeout)",
 js_ob[]="join: host link not up in 20 s (PS3 timeout)",
 js_a[]="join: answer from ",js_ay[]=": accepted",js_an[]=": refused",
 js_h[]="join: host link state ",
 js_l[]="join: in the party lobby",
 js_fr[]="join: failed (refused)",js_fp[]="join: failed (room join / host link)";
/* v7.104: the host answers every request to join (0x10b {u64 party, u8 flag}) with 0x10c {party id or 0, flag}.
 * In a party (a room is there) the answer comes at once with its id, in any state but 1, 2, 5 and 7; in those the request
 * waits, for 5 s at most, and is then refused. Without a party one is made for the request, and the answer comes when it is
 * up; in matchmaking it is refused. PS3 looks at "party locked" only on the side of the player who joins; the host looks here
 * too, so an outdated state of the friend still gives "Unable to join party" at once. A request is never held for the length
 * of a match. */
JPX static int fj_locked(uintptr_t base){return u3x_join_locked(base);}   /* r2 S05 C++ (private) */
JPX static void fj_answer(uintptr_t base,const uint8_t *id,uint64_t party,uint8_t flag){u3x_join_answer(base,id,party,flag);}   /* r2 S05 C++ (private) */
JPX static uint64_t fj_party_reply(uintptr_t base){return u3x_join_party_reply(base);}   /* r2 S05 C++ (private) */
JPX static int fj_can_accept(uint8_t *ps,uint32_t st){return u3x_join_can_accept(ps,st);}   /* r2 S05 C++ (private) */
JPX static void fj_note(const char *a,const uint8_t *id,const char *b,int32_t v){   /* "U3MP online: <a><name><b><v>" */
 char t[160];int n=0;ol01_cat(t,&n,a);if(id)for(int k=0;k<16&&id[k]&&n<150;k++)t[n++]=(char)id[k];if(b)ol01_cat(t,&n,b);if(v>=0)ol01_dec(t,&n,(uint32_t)v);t[n]=0;so_note(t,0,-1,0);}
/* v7.109 join: state shared by the join code */
typedef struct { uint8_t flags,ok; int16_t sel; uint32_t name; uint64_t room; } FjInfo;   /* 0x1f0 from the host: flags 1 playing as match host (Custom Game), 2 late join allowed, 4 in somebody's match */
typedef struct {
 int32_t timeout; uint8_t joined,wait,lastc,try_,seen; int32_t wait_t,tj,dir_t;
 uint8_t from[0x14]; FjInfo hi; struct { uint64_t id; int32_t t; uint8_t ph,drop; } pj;
} JoinState;
static JoinState JS EXT_BSS;
#define fj_timeout JS.timeout
#define fj_joined JS.joined
#define fj_wait JS.wait
#define fj_lastc JS.lastc
#define fj_wait_t JS.wait_t
#define fj_try JS.try_
#define fj_seen JS.seen
#define fj_tj JS.tj
#define fj_dir_t JS.dir_t
#define fj_from JS.from
#define fj_hi JS.hi
#define pj_v JS.pj
static uint8_t fj_req_pc EXT_BSS,jl_name[0x10] EXT_BSS;
JPX static uint32_t fj_ng_name(uintptr_t base,int32_t sel){   /* net.bin entry +0 at that index (DC 0x3b9a067d through PS4 0x11f2bf0); 0 = none */
 void **h=((void**(*)(uint32_t))(base+0x11f2bf0u))(0x3b9a067du);uint8_t *t=h?(uint8_t*)*h:0;if(!t||sel<0||sel>=*(int32_t*)t)return 0;
 uint8_t *e=*(uint8_t**)(t+8);return e?*(uint32_t*)(e+(size_t)sel*0xd0):0;}
/* 0x1f0 to a PC joiner (its 0x10b had the marker), before the 0x10c: what the host is doing and where */
JPX static void fj_info_send(uintptr_t base,const uint8_t *id){
 static const char t_i[]="join info (0x1f0) to ",t_f[]=": playing/late join allowed/in a match, bits ";
 uint8_t r[0x18];clear(r,0x18);uint8_t *ms=(uint8_t*)(base+0x17d6420u);uint32_t ns=*(uint32_t*)(base+0x1b68810u);
 int mh=*(uint64_t*)(ms+0x18)&&*(uint32_t*)(ms+0x12e4)==*(uint32_t*)(ms+0x12e8);
 r[0]=0x4a;r[1]=1;
 if(mh&&ns==0x1du&&*(uint32_t*)(base+0x17d603cu)==2u&&!n13_mm){r[2]|=1;if(((int(*)(void*))(base+0x746790u))((void*)(base+0x17cb060u))&0xff)r[2]|=2;}
 else if(*(uint64_t*)(ms+0x18)&&ns==0x1du)r[2]|=4;
 *(int16_t*)(r+4)=*(int16_t*)(base+0x17cb060u+0x661c);
 *(uint64_t*)(r+8)=*(uint64_t*)(ms+0x18);*(uint32_t*)(r+0x10)=fj_ng_name(base,*(int16_t*)(r+4));*(uint32_t*)(r+0x14)=(uint32_t)*(uint64_t*)(PS_(base)+0x18);
 mq_send(base,id,0x1f0u,r,0x18);fj_note(t_i,id,t_f,(int32_t)r[2]);}
JPX static int fj_host_answer(uintptr_t base,const uint8_t *id,const uint8_t *d,int32_t n){return u3x_join_host_answer(base,id,d,n);}   /* r2 S05 C++ (private) */
/* 0x1f0 (join info) and 0x1f1 (late joiner loaded) are the helper's own: taken here, never queued for the game */
JPX static int fj_msg_in(uintptr_t base,const uint8_t *id,uint32_t ty,const uint8_t *d,int32_t n){
 static const char t_i[]="join info (0x1f0) from ",t_f[]=": playing/late join allowed/in a match, bits ",t_l[]="late joiner loaded (0x1f1): ";
 (void)base;
 if(ty==0x1f0u){if(n>=0x18&&d[0]==0x4a){fj_hi.flags=d[2];fj_hi.sel=*(const int16_t*)(d+4);fj_hi.room=*(const uint64_t*)(d+8);fj_hi.name=*(const uint32_t*)(d+0x10);fj_hi.ok=1;fj_note(t_i,id,t_f,(int32_t)d[2]);}return 1;}
 if(ty==0x1f1u&&n>=1&&d[0]==1){u3x_jip_heard(id);return 1;}   /* v7.235 #90: 0x1f1 with the byte 1 = the late joiner plays */
 if(ty==0x1f1u){copy(jl_name,id,0x10);fj_note(t_l,id,0,-1);return 1;}
 return 0;}
#pragma clang section text="" rodata=""
/* GetEvent type 2 (f_295480 0x2955ac): f_35a308 for each received message */
EXT static void mq_events(uintptr_t base){
 u3x_message_events(base);}   /* v7.147 C++ */
/* v7.60 so01: PS3 1.19 f_360d70 state 0 keeps a join request's sender (+0x1758 flag, +0x1759 NpId = PS4 +0x1348 / +0x1349) and,
 * once the new party is up (state 2, f_37f248 == 3, 0x3611d4..0x361208), sends it 0x10c {party id +0x10, 0} and goes to state 6.
 * PS4 0x77d3f1..0x77d403 clears the flag and goes to state 6 without the send: the helper sends it when it sees that step. */
static uint8_t fj_req[0x24] EXT_BSS,fj_req_on EXT_BSS;
EXT static void fj_reply_tick(uintptr_t base){
 u3x_join_reply_tick(base);}   /* v7.147 C++ */
/* ---- invites manager ---- */
EXT static uint64_t fi_rec_seen(uintptr_t base,ProfileState *s){
 return u3x_fi_rec_seen(base,s);}   /* v7.212 C++ */
/* f_325c1c(obj, notify), request part: previous newest, counts cleared, busy, "invite-list <own name 0x17d6010>" */
EXT static void fi_finish(uintptr_t base,ProfileState *s,int32_t rows);
EXT static void fi_refresh(uintptr_t base,ProfileState *s,int notify){
 u3x_fi_refresh(base,s,notify);}   /* v7.212 C++ */
/* f_325c1c, reply part: rows with our session key and less than 86400 s old, at most 10; "You received an invite from [TEXT]"
 * for rows newer than the previous newest (unless this is the NetInit refresh of an empty list); unseen = rows newer than
 * record +0x1610 */
/* v7.61 so02: why a row is dropped: 0 kept, 1 key (f_325c1c 0x325fc0), 2 a day or older (0x325ffc), 3 the inviter is us */
EXT static uint32_t fi_row_why(uintptr_t base,const uint8_t *b,uint64_t now){
 return u3x_fi_row_why(base,b,now);}   /* v7.212 C++ */
EXT static int fi_is_friend(uintptr_t base,const uint8_t *nm20){
 return u3x_fi_is_friend(base,nm20);}   /* v7.212 C++ */
JPX static void fi_finish(uintptr_t base,ProfileState *s,int32_t rows){
 u3x_fi_finish(base,s,rows);}   /* v7.212 C++ */
/* f_32632c(obj, i): "invite-delete <own name> <base64 of row i>"; on success the row is removed; count 0 -> unseen 0 */
EXT static void fi_delete(uintptr_t base,int32_t i){
 u3x_fi_delete(base,i);}   /* v7.212 C++ */
EXT static void fi_delete_done(uintptr_t base){
 u3x_fi_delete_done(base);}   /* v7.212 C++ */
/* f_326204 (LIST_INVITES, every call): when idle and not empty, record +0x1610 = newest send time, unseen 0, publish */
EXT static void fi_mark_seen(uintptr_t base,ProfileState *s){
 u3x_fi_mark_seen(base,s);}   /* v7.212 C++ */
EXT static void fi_tick(uintptr_t base,ProfileState *s){
 u3x_fi_tick(base,s);}   /* v7.212 C++ */
/* f_294888: the invite blob {session key, party id (if in a party), own NpId 0x14, send time us} -> "invite-send <target>
 * <base64>", then message 0x11d to the target */
EXT static void fi_send(uintptr_t base){
 u3x_fi_send(base);}   /* v7.212 C++ */
/* ---- popups (f_26e3a4 with a page handler; f_26eecc = PS4 0x652200) ---- */
EXT static void fj_send_join(uintptr_t base,const uint8_t *npid,uint64_t party,uintptr_t cb){   /* 0x10b {party id, 0} + "Joining Party..." */
 u3x_send_join(base,npid,party,cb);}   /* v7.141 C++ */
/* Join Party 0x0ace8463: PS3 1.19 f_288414 */
EXT static void fj_join(uintptr_t base,ProfileState *s,uintptr_t cb){
 u3x_join_party(base,s,cb);}   /* v7.141 C++ */
/* "Joining Party...": waits up to 20 s for the answer 0x10c {party id, flag}. A party leader tells his members (0x116 {id}),
 * then the party is joined. Once the room is joined and the connection to its host is up, the lobby opens (PAGE_MULTIPLAYER,
 * then PAGE_LOBBY); if not: "Unable to join party". After the 20 s it goes back. */
static int32_t gt_conn_state(uintptr_t base,int32_t id);   /* agent B: f_39f0c4 */
static uint8_t *gt_entry_by_id(uintptr_t base,int32_t id);   /* agent B: f_39ebb8 */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* v7.109, after the 0x10c: leave the own party, join the room, then wait until the room is joined, its leader is found and the
 * connection to him is up; then the lobby opens. "Unable to join party" when joining or the connection fails or there is no
 * leader; back after 20 s. The connection is the peer link (gt_conn_state: 2 while it is up, else -1 = keep waiting), which
 * only comes up when both sides start it, so when the host also got this player as a member (306). So the room is checked by
 * name: the friend who answered must be in it; if not, the id did not lead to his party, and there is one more try with a new
 * one. */
JPX static uint8_t *fj_member(uint8_t *ps,const uint8_t *name){
 return u3x_fj_member(ps,name);}   /* v7.212 C++ */
JPX static void fj_fail(uintptr_t base,ProfileState *s,const char *why){
 u3x_fj_fail(base,s,why);}   /* v7.212 C++ */
JPX static void pj_line(uintptr_t base,const char *what){
 u3x_pj_line(base,what);}   /* v7.212 C++ */
/* the 0x10c step (PS3 0x28c9c8..0x28c9e4): f_35fcc8, flag +0x1784 -> +0x1374, f_360d70 */
JPX static void pj_accept(uintptr_t base,uint64_t id,int flag){
 u3x_pj_accept(base,id,flag);}   /* v7.212 C++ */
JPX static void pj_giveup(uintptr_t base){
 u3x_pj_giveup(base);}   /* v7.212 C++ */
JPX static void pj_tick(uintptr_t base){
 u3x_pj_tick(base);}   /* v7.212 C++ */
JPX static void fj_cb(uintptr_t base,ProfileState *s,int32_t *ev){
 u3x_fj_cb(base,s,ev);}   /* v7.212 C++ */
#pragma clang section text="" rodata=""
/* the "Creating Party..." handler, PS3 1.19 f_294a34 (PS4 0x671810 without f_294888): once in a party, send the invite and
 * go back */
EXT static void fj_create_cb(uintptr_t base,int32_t *ev){
 u3x_party_created(base,ev);}   /* v7.141 C++ */
/* invite click 0x6ca335e2, PS3 1.19 f_288c58 */
EXT static void fi_click(uintptr_t base,ProfileState *s,int32_t *ev){
 u3x_invite_click(base,s,ev);}   /* v7.141 C++ */
/* accepts an invite (0xd79bd5ed): while the menu mode is not 0 the lobby is shown; else the friend who sent it gets the
 * request to join (0x10b {party id}), the join popup opens, and the invite is deleted */
EXT static void fi_accept(uintptr_t base,ProfileState *s,uintptr_t cb){
 u3x_invite_accept(base,s,cb);}   /* v7.141 C++ */
/* LIST_INVITES (0xb2, PS4 RET 0x76c660): PS3 1.19 f_34fec0 */
EXT static const char *fi_ago(uintptr_t base,ProfileState *s,uint32_t sec){   /* f_3339d8 */
 uint32_t id,v=u3x_time_ago(sec,&id);   /* v7.119 C++ */
 char *o=fr_buf[fr_bufi++&3];text_num(base,s,o,0x40,id,(int32_t)v);return o;}
JPX static int fi_list_source(uintptr_t base,int32_t *ev,ProfileState *s){
 return u3x_invite_list(base,ev,s);}   /* v7.151 C++ */
/* online NetInit 0x297b0c..0x297b24: f_325c1c(obj, 1) when not LAN */
EXT static void fi_netinit(uintptr_t base,ProfileState *s){if(fr_off()||*(uint8_t*)(base+0x17d5c60u))return;fi_ticket=-1;fi_dticket=-1;fi_refresh(base,s,1);}
/* f_26968c ClosePopup, inlined on PS4 (0x64c604..0x64c666): sound 0xd, popup vt+0x30(0), 0x6531f0(menu, 3, popup id), top page
 * vt+0x30(1), +0x8a0 = popup, +0x898 = 0 */
EXT static void fr_close_popup(uintptr_t base){
 u3x_close_popup((uint8_t*)(base+0x17bd080u),(void(*)(int))(base+0x651fa0u),(void(*)(void*,int,uint32_t))(base+0x6531f0u));}   /* v7.115 C++ */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* v7.104 jip: the joiner never waits for ever. PS3's 20 s timeout lives in the popup handler (fj_cb, event 6); if that handler
 * does not run, the request is still marked 25 s later: close the wait popup ourselves and show PS3's "Unable to join party". */
JPX static void fj_watch(uintptr_t base,ProfileState *s){
 if(!fj_wait||FR_CLOCK(base)-fj_wait_t<25*300)return;
 fj_wait=0;pj_giveup(base);static const char t_w[]="join: popup up 25 s: closed",
  t_g[]="join: not in the party 25 s on";
 uint8_t *m=(uint8_t*)(base+0x17bd080u);uint8_t *p=*(uint8_t**)(m+0x898);
 if(p&&*(uint32_t*)(p+0x10)==0x471007a1u){fr_close_popup(base);show_dialog(base,s,0x4d972420u,0xc6467f2du,0xa8cda6e0u,0,0,0xe1e040aau);so_note(t_w,0,-1,0);}
 else so_note(t_g,0,-1,0);}
#pragma clang section text="" rodata=""
/* helper kind 68 subs added by a020 (fr_kind): 4 invite click 0x6716d0, 5 accept 0x6716b0, 6 delete 0x6716c0, 7 Join Party
 * 0x671960, 8 the "Joining Party..." handler (address in ea[126]), 9 the "Creating Party..." handler (0x671810) */
EXT static int fi_kind(uintptr_t base,ProfileState *s,uint32_t sub,int32_t *ev){
 uintptr_t jcb=X.ea[126]?base+X.ea[126]:0;
 if(sub==4){fi_click(base,s,ev);return 1;}
 if(sub==5){if(jcb)fi_accept(base,s,jcb);return 1;}
 if(sub==6){uint8_t *o=FIO(base);o[0x198]=1;fi_delete(base,fi_sel);return 1;}   /* f_281bb0: busy, delete thread f_2845d8 */
 if(sub==7){if(jcb)fj_join(base,s,jcb);return 1;}
 if(sub==8){fj_cb(base,s,ev);return 1;}
 if(sub==9){fj_create_cb(base,ev);return 1;}
 return 0;}
/* ===== agent A a011 (user decision): no dead options visible =====
 * Services the user did not pick for the community server (Uncharted TV / YouTube, Facebook/Twitter, PSN Store / upgrades)
 * must not show entries. PS3 1.19 has these as static buttons (menu.bin type 0, no datasource; their clicks go to the
 * catch-all, which on PS4 is the helper's catch_all with no case for them, so they did nothing). Hidden the way b002 hides
 * PAGE_CINEMA buttons and PS3/PS4 hide Upload on LAN: the widget gets a datasource (type 21, enum 0xcf, tag 0x4c414dNN) whose
 * op 8 (enabled/visible) answers 0 and op 1 (title) "". Widgets:
 *  PAGE_MENU_COMMUNITY 0xdb53e8ff: BUTTON_UNCHARTEDTV 0x54058421 (-> PAGE_UNCHARTEDTV, LIST_YOUTUBE_SEARCH), BUTTON_YOUTUBE
 *    0xfb7036ce (-> PAGE_YOUTUBE_SEARCH), BUTTON_TUTORIAL 0x6acfc28e (-> PAGE_TUTORIAL_VIDEOS, LIST_YOUTUBE_SEARCH);
 *  PAGE_VIDEO_SHARE 0x2251163b: BUTTON_VIDEO_SHARE_YOUTUBE 0x34b73934, BUTTON_VIDEO_SHARE_FACEBOOK 0xab040bc9.
 * Not needed: the Store / Upgrade / Online Pass pages and PAGE_FACEBOOK_POST have no entry button in the PS4 menu (PS4 menu.bin
 * has no BUTTON_PURCHASE_STORE / upgrade buttons; PAGE_FACEBOOK_POST and PAGE_ONLINEPASS are only opened by the online flow,
 * catch-all 0x1ac78758 / f_28f800, not reachable in LAN). LIST_FACEBOOK on PAGE_FRIENDS goes with the friends release.
 * Switch U3MP_HIDE_DEAD=0 (ea[1] bit2). Diagnostics: ea[38] widgets retagged, ea[39] op 8 answers. */
EXT static void retag_dead_buttons(uint8_t *page){   /* v7.104 jip: region B */
 if(X.ea[1]&4u)return;
 uint32_t pid=*(uint32_t*)(page+8);
 static const uint32_t w[5][3]={{0xdb53e8ffu,0x54058421u,1},{0xdb53e8ffu,0xfb7036ceu,2},{0xdb53e8ffu,0x6acfc28eu,3},
  {0x2251163bu,0x34b73934u,4},{0x2251163bu,0xab040bc9u,5}};
 if(pid!=0xdb53e8ffu&&pid!=0x2251163bu)return;
 uint8_t *col=*(uint8_t**)(page+0x48);if(!col)return;uint32_t n=*(uint32_t*)col;uint8_t *items=*(uint8_t**)(col+8);
 if(!items||n>64)return;
 for(uint32_t j=0;j<n;j++){uint8_t *it=items+j*0x68;uint32_t id=*(uint32_t*)(it+8);
  for(int k=0;k<5;k++)if(w[k][0]==pid&&w[k][1]==id&&*(uint32_t*)(it+0x30)==0){
   *(uint32_t*)(it+0x30)=21;*(uint32_t*)(it+0x34)=0xcf;*(uint32_t*)(it+0x40)=0x4c414d00u|w[k][2];X.ea[38]++;}}}
EXT static int dead_button_source(int32_t *event){   /* v7.104 jip: region B */
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source)return 0;uint32_t tg=*(uint32_t*)(source+0x1c);
 if((tg>>8)!=0x4c414du||(tg&255)<1||(tg&255)>5)return 0;
 if(event[0]==8){event[1]=0;X.ea[39]++;}else if(event[0]==1)*(const char**)((uint8_t*)event+0x40)="";
 return 1;}
/* ===== a009: Legacy 4 and 5 =====
 * PS4 knows three Legacies, PS3 1.19 has five, and in the last two the player needs more XP for every level: 2.5 times as much
 * in Legacy 4, 5 times in Legacy 5. The profile's Legacy is at +0x1860. What the helper changes on PS4:
 *   XP needed for a level                 lg_thresh (PS4 has it in many places)
 *   level for an amount of XP             lg_from_xp (the calls of 0x6625a0)
 *   the player's level                    lg_cur_level (0x662760)
 *   tier, XP gate, rank value             kinds 62, 63 and 64 (0x662950, 0x662ba0, 0x781ea0)
 *   may take a Legacy, taking it          byte patches 0x781e7e, 0x781512, 0x64e5f7
 *   rank pictures in the HUD and menus    byte patch 0xc230fb, rank_icon_as_texture (up to 5)
 *   XP given in a match                   0x7abe1e, 0x7abe36
 *   the bar after a match                 0x618d13, 0x6188df, 0x617ff7
 *   the profile box                       lg_profile_box (0x761ea0)
 *   the Legacy row of the records page    records_source
 * The XP gate takes the unscaled number. Bit 30 of the rank value (the developers' paw picture) is always 0.
 * Two lists that no menu uses stay as they are (0x6d and 0x4c).
 * Diagnostics: ea[28] asks for the player's level, ea[29] level from XP, ea[30] answers in Legacy 4 or 5, ea[31] last Legacy
 * seen, ea[32] profile box, ea[33] Legacy pictures of the records page, ea[34] asks of the bar after a match, ea[35] rank
 * values. */
static uint8_t *lg_profile(uintptr_t base,uint32_t user){uint8_t *a=*(uint8_t**)(base+0x17dd610);return a?a+(size_t)user*0x7b00u:0;}
/* r2 G22 (u3x_fixes.cpp r2 groups): the record getter, the XP levels (legacy scaled), the kinds 60..65, the profile box and
 * LIST_RECORDS are C++; these C names forward to them. */
__attribute__((visibility("hidden"))) uint8_t *u3x_lg_rec(uintptr_t base,void *s,uint8_t *p);
__attribute__((visibility("hidden"))) int32_t u3x_lg_thresh(void *s,int32_t level,int32_t legacy);
__attribute__((visibility("hidden"))) int u3x_legacy_kind(uintptr_t base,void *s,uint64_t *ev,int kind);
__attribute__((visibility("hidden"))) int u3x_lg_profile_box(uintptr_t base,void *s,int32_t *event);
__attribute__((visibility("hidden"))) int u3x_records_source(uintptr_t base,int32_t *event,void *s);
EXT static uint8_t *lg_rec(uintptr_t base,ProfileState *s,uint8_t *p){return u3x_lg_rec(base,s,p);}   /* r2 G22 */
static int32_t lg_scale(int32_t v,int32_t legacy){   /* (int)((float)v * f), f = 2.5 at legacy 4, 5.0 at legacy 5 */
 if(legacy==4||legacy==5)X.ea[30]++;
 return u3x_xp_scale(v,legacy);}   /* v7.127 C++ */
static int32_t lg_thresh(ProfileState *s,int32_t lvl,int32_t legacy){return u3x_lg_thresh(s,lvl,legacy);}   /* r2 G22 */
EXT static int legacy_kind(uintptr_t base,ProfileState *s,uint64_t *ev,int kind){return u3x_legacy_kind(base,s,ev,kind);}   /* r2 G22 */
EXT static int lg_profile_box(uintptr_t base,ProfileState *s,int32_t *event){return u3x_lg_profile_box(base,s,event);}   /* r2 G22 */
/* The Legacy row of the records page (PAGE_NET_PROFILE widget 0x2027d9a3, action 0xa0bacf62): PS4 has pictures for the
 * Legacies 1 to 3 only. This shows "ranks/prestige-back-<n>" for 1 to 5, and nothing when there is no such picture. While
 * the row is new for the player it shows the game's own sign instead (type 48 with the Legacy, "!" without one).
 * The list gets kind 0xcf with tag 0x4c414ec7; everything else goes to the game's own list. Rows on PS4: three on LAN
 * (0x13a65f0), five online (0x13a6620), with the action at +8 and the mask for "new" at +12; the flags of what is new are at
 * 0x17f3068 + 0x118 + 4 * user. */
static void retag_records(uint8_t *page){
 if(X.ea[1]&1u)return;
 if(*(uint32_t*)(page+8)!=0xe0c0028bu)return;
 u3x_retag_widget(page,0x2027d9a3u,0xc7,0x4c414ec7u,64);}   /* v7.124 C++ */
EXT static int records_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_records_source(base,event,s);}   /* r2 G22 */
/* ===== Cinema: the films, their list, watching and deleting them, the progress page and the start of a recording =====
 * PS4 objects: the film being recorded 0x17c3ba8, the film being played 0x17c5cf8. Fields: +8..+0x18 file state, +0xa0
 * version, +0xb9 the films' folder, +0x140 the film's header (0x1c78 bytes), +0x1dc0..+0x1dc7 which buttons the cinema page
 * offers, +0x1dc8 "cinema%d/%s/", +0x1e48 the picked film, +0x1e4c and +0x1e50 count and list of films, +0x1e58 and +0x1e60 a
 * second count and list, +0x1e8c, +0x1fc8, +0x1fc9.
 * An entry of the list (0x1e90 bytes): +0 date as text, +0x100 file name, +0x200 u8, +0x208 s64 time, +0x210 u32 size, +0x214
 * u32 mode, +0x218 the film's header.
 * The header has PS4's form, format 14 (net game at +8, user +0x40, title +0x60, map and title text +0x160), because PS4's own
 * recorder and player read and write it. PS3 1.19 films have format 23, with one word more at +4 and a longer block of
 * rules, so the two do not mix; folder names and versions use 14.
 * System calls: only what the game imports anyway (ExtState.kimp: Mkdir, Getdirentries, Unlink, Stat; eb[4..9]: time,
 * localtime, gmtime). */
#define CIN_W 0x17c3ba8u
#define CIN_R 0x17c5cf8u
#define CIN_E 0x1e90u
static char cin_txt[0x200] EXT_BSS;   /* PS3 f_24e7c4 static text buffer (1.19 0x12266f0, 0x200 bytes) */
static char cin_tmp[0x100] EXT_BSS;
static int cin_on(ProfileState *s){(void)s;return (X.fsw[0]&2)&&X.kimp[0]&&X.kimp[1]&&X.kimp[2]&&X.kimp[3];}
#define CIN_LIST_OFF 0x60000u   /* v5.68: = EXT_DATA_SIZE (build_u3_pool_blob.py); the film lists sit right after the ext data segment */
/* t002: the two film bit-stream buffers (PS3 1.19: 2 x 0x20000 from heap 27 in the NetInit worker, see b009 in cin_netinit). On PS4
 * heap 0x14 is only the alias of the wrapped malloc heap (343040 bytes in all), and taking 256 KB of it at NetInit made the next
 * NetInit allocation fail (v5.72t2: "Allocation failed: 149976 bytes ... Wrapped Malloc [F:47952 T:343040]", fault 0x12e79c4).
 * They sit in the builder's data segment after the film lists (U3MP_CINEMA=1: EXT_SEG = EXT_DATA_SIZE + 0x4d000 + 0x40000). */
#define CIN_BUF_OFF (CIN_LIST_OFF+0x4d000u)
static uint8_t *cin_st(uintptr_t base){return (uint8_t*)(base+CIN_W);}
#define CIN_SEL(st) (*(int32_t*)((st)+0x1e48))
#define CIN_CNT(st) (*(int32_t*)((st)+0x1e4c))
#define CIN_LA(st) (*(uint8_t**)((st)+0x1e50))
#define CIN_LOCAL(base) (*(uint8_t*)((base)+0x16e7168))   /* PS3 1.19 0x11cfc20 [1.10 0x11bf4b4]: 1 = local films (PS4 0x664a64) */
#define CIN_TIME() (((int64_t(*)(int64_t*))*(uintptr_t*)&X.eb[4])(0))
typedef struct{int sec,min,hour,mday,mon,year,wday,yday,isdst;}CinTm;
/* t005 (test agent): the PC port does not implement localtime (efhK-YSUYYQ#libSceLibcInternal): the first film-list scan stopped
 * the game ("STOP: first unsupported PS4 import ... index 536", caller cin_scan+0x265, v5.76 on opening Cinema after a recorded
 * match). Calendar fields are computed here from the time_t instead (days-from-civil inverse, proleptic Gregorian), for both
 * localtime and gmtime: the port exposes no time zone, so local time = UTC and the RFC 2822 offset is +0000. The imports stay in
 * the table (unused). */
static CinTm cin_tm[2] EXT_BSS;
EXT static CinTm *cin_civil(int64_t t,CinTm *o){
 int64_t d=t/86400,r=t%86400;if(r<0){r+=86400;d--;}
 o->hour=(int)(r/3600);o->min=(int)(r%3600/60);o->sec=(int)(r%60);o->isdst=0;
 o->wday=(int)(((d%7)+11)%7);   /* 1970-01-01 was a Thursday (4) */
 int64_t z=d+719468,era=(z>=0?z:z-146096)/146097,doe=z-era*146097,yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
 int64_t y=yoe+era*400,doy=doe-(365*yoe+yoe/4-yoe/100),mp=(5*doy+2)/153,dd=doy-(153*mp+2)/5+1,m=mp<10?mp+3:mp-9;if(m<=2)y++;
 o->mday=(int)dd;o->mon=(int)(m-1);o->year=(int)(y-1900);
 static const int cum[12]={0,31,59,90,120,151,181,212,243,273,304,334};
 int leap=(y%4==0&&y%100!=0)||y%400==0;o->yday=cum[m-1]+(int)dd-1+(leap&&m>2);
 return o;}
static CinTm *cin_localtime(const int64_t *t){return cin_civil(*t,&cin_tm[0]);}
static char *cin_cat(char *o,char *end,const char *t){while(*t&&o<end)*o++=*t++;*o=0;return o;}
static char *cin_num(char *o,char *end,int64_t v,int width){   /* %0*d */
 char t[24];int n=0;uint64_t u=v<0?(uint64_t)-v:(uint64_t)v;do{t[n++]=(char)('0'+u%10);u/=10;}while(u&&n<22);
 if(v<0&&o<end)*o++='-';while(n<width&&n<22)t[n++]='0';while(n&&o<end)*o++=t[--n];*o=0;return o;}
static char *cin_path(char *o,int n,const char *dir,const char *name){   /* "%s/%s" (1.19 0xda1c98) */
 char *e=o+n-1;char *p=cin_cat(o,e,dir);p=cin_cat(p,e,"/");cin_cat(p,e,name);return o;}
EXT static void cin_netinit(uintptr_t base,ProfileState *s){u3x_cin_netinit(base,s,PLAT_DATA_DIR);}   /* r2 G05 */
/* "Refresh Cinema files": reads the folder and the header (0x1c78 bytes) of every film. A film whose header cannot be read,
 * has another version or belongs to other net settings (unless the debug byte 0x17d7a50+0xb9 is set) is deleted. At most 20
 * films, newest first, their number at +0x1e4c. 1.19 also compares a version of its data, which PS4's header has no place for. */
static void cin_scan(uintptr_t base,ProfileState *s,uint8_t *st){u3x_cin_scan(base,s,st);}   /* r2 G05 */
static void cin_flags(uint8_t *st){u3x_cin_flags(st);}   /* r2 G05 */
/* Picks a film: its header goes into the stream (+0x140), then the first 0x100 bytes, which begin with the u32 format and the
 * u32 number of the net game. That net game is picked (0x720610(mgr, number, 0, 0xc)), and the buttons are set. Returns 0 or
 * -1. */
static int cin_select(uintptr_t base,ProfileState *s,int idx){
 return u3x_film_select(base,s,idx);}   /* v7.144 C++ */
/* x038: 1.19 f_2b7570(stream, on), the Protect (1) / Unprotect (0) buttons: file mode, list entry +0x214, button flags. */
static int cin_protect(uintptr_t base,ProfileState *s,int on){
 return u3x_film_protect(base,s,on);}   /* v7.144 C++ */
/* 1.19 f_2b959c [1.10 f_2b2174]: delete the selected film, step the selection back, rescan, flags. */
static void cin_delete(uintptr_t base,ProfileState *s){
 u3x_film_delete(base,s);}   /* v7.144 C++ */
/* The header of a new film, in PS4's form; PS4's own recorder leaves it empty: +0 format (from +0xa0), +4 online or LAN, +8
 * the net game (u16 of 0x17cb060+0x661c), +0x20 the time now, +0x28..+0x3f the custom game's rules (24 bytes of
 * 0x17cb060+0x6a38; playing the film puts them back), +0x1dc = 2 while 0x17d5c58+0x40 is not 0. */
static void cin_record_header(uintptr_t base,uint8_t *st){
 u3x_film_record_header(base,st);}   /* v7.144 C++ */
/* kind 70: value stub at 0x6a2760, which opens a film's file (rdi stream, esi mode, rdx param). Before a recording the films
 * are counted and a free place is found; with fewer than 20 the header is made. With 20 PS4 gives up (-1), else it opens the
 * file. Returns 0 = run the original. */
EXT static int cin_open_hook(uintptr_t base,ProfileState *s,uint64_t *r){
 return u3x_film_open(base,s,r);}   /* v7.149 C++ */
/* kind 54: value stub at 0x67f240 (WaitReady recording start; builds the film title, then 0x6a2110 = 1.19 f_2b7ee4).
 * PS3 always records here. KEEP (safety switch): the recording is skipped when the port is off (U3MP_CINEMA=0) or the film
 * directory cannot be opened, because a failed film open leaves PS4's writer in a state the retail build never reaches
 * (the reason for the original RET at 0x67f240). */
EXT static int cinema_prepare(uintptr_t base,ProfileState *s){
 return u3x_film_prepare(base,s);}   /* v7.149 C++ */
/* kind 71: value stub at the question whether to delete a film (0x664ba0, button 0x7bb3c875). PS4 only kept the dialog for "no
 * films left" (0x2760b1fd); the film is deleted here first. Returns 0 = run PS4's part. */
EXT static int cin_delete_hook(uintptr_t base,ProfileState *s){return u3x_film_delete_hook(base,s);}   /* v7.149 C++ */
/* kind 72: value stub at 0x6648a0, the pages PAGE_PROGRESS 0x1d84d11e and PAGE_PROGRESS_CANCEL 0x354224e7. Event 6: once the
 * work is done, the target page opens (0 = back); without films the dialog 0x2760b1fd (own films) or 0x5d425a5b (online list,
 * which then goes back to the own films). Events 2 to 4: buttons. eb[22] done, eb[23] target page. */
EXT static int cin_progress_page(uintptr_t base,ProfileState *s,uint64_t *r){
 return u3x_film_progress_page(base,s,r);}   /* v7.149 C++ */
/* the work behind "Refresh Cinema files": 0 = read this PC's films, 1 = the online list, which is asked for only outside LAN
 * play (0x17d5c60), so never in LAN play. PS3 does it in a thread after PAGE_PROGRESS is shown; here it is done at once at
 * that point. */
/* starts that work for the film list (PAGE_MULTIPLAYER_CINEMA_LIST) and for the button 0xfb637366 (own films / online list,
 * then back) */
/* kind 73: value stub at PS4 0x665400 (RET), button 0xfb637366 = 1.19 f_274204: flag ^= 1, worker(old flag), target 0. */
EXT static int cin_toggle_list(uintptr_t base,ProfileState *s){
 return u3x_film_toggle_list(base,s);}   /* v7.149 C++ */
/* UI image table lookup, PS3 f_9939ac(out,id,which) [1.10 f_97202c]: which 0 = table UI+0x18 (PS4 UI+0x20), 1 = UI+0x1c (+0x28). */
static int32_t cin_icon_index(uintptr_t base,uint32_t id,int which){
 return u3x_cin_icon_index(base,id,which);}   /* v7.177 C++ */
/* image answer, PS3 param[2..10] -> PS4 event[2], [4..5] (pointer), [6..12] */
static void cin_img(int32_t *ev,int32_t type,void *ptr,int32_t a4,int32_t a5,int32_t a6,int32_t a7){
 u3x_cin_image(ev,type,ptr,a4,a5,a6,a7);}   /* v7.177 C++ */
/* net game record by index (1.19 f_309904; PS4 inline: symbol 0x3b9a067d {count, records 0xd0}) */
static uint8_t *cin_netgame(ProfileState *s,int idx){return u3x_cin_netgame(s,idx);}   /* v7.177 C++ */
/* LIST_CINEMA, PS3 1.19 f_33955c [1.10 f_32f1a8] (PS4 enum 0x39 stub 0x755850, retagged 0x4c414e39). */
static int cinema_rows(uintptr_t base,int32_t *event,ProfileState *s){
 return u3x_cinema_rows(base,event,s);}   /* v7.177 C++ (the MB text stays in C: x87 float) */
/* ===== b003: playing a film =====
 * PS4 has no code left that moves a film forward (0x667410 is empty), so this value stub (kind 74) does it: the controls, the
 * speed, pause, the bookmarks and the HUD of a film. The game's own code still starts, rewinds and ends films.
 * The helper is built without SSE: the numbers are worked out on the x87 and rounded to float when stored, so the last
 * digit can differ. Functions with float parameters or results must be inlined, as there are no registers to pass them. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define RPI static inline __attribute__((always_inline))
/* PS4 calls with float arguments (the helper is -mno-sse): r[0] fn, r[1..6] rdi..r9, r[7..10] xmm0..3 (float bits),
 * r[11..12] stack args; returns rax, xmm0 result bits -> r[13]. */
__asm__(".section .text.ext,\"ax\",@progbits\n\t.p2align 4\n"
 "rp_fcall:\n\tpush %rbp\n\tmov %rsp,%rbp\n\tpush %rbx\n\tpush %r12\n\tmov %rdi,%rbx\n\tand $-16,%rsp\n\tsub $16,%rsp\n"
 "\tmov 88(%rbx),%rax\n\tmov %rax,(%rsp)\n\tmov 96(%rbx),%rax\n\tmov %rax,8(%rsp)\n"
 "\tmovd 56(%rbx),%xmm0\n\tmovd 64(%rbx),%xmm1\n\tmovd 72(%rbx),%xmm2\n\tmovd 80(%rbx),%xmm3\n"
 "\tmov 8(%rbx),%rdi\n\tmov 16(%rbx),%rsi\n\tmov 24(%rbx),%rdx\n\tmov 32(%rbx),%rcx\n\tmov 40(%rbx),%r8\n\tmov 48(%rbx),%r9\n"
 "\tmov $4,%eax\n\tcall *(%rbx)\n\tmovd %xmm0,104(%rbx)\n\tlea -16(%rbp),%rsp\n\tpop %r12\n\tpop %rbx\n\tpop %rbp\n\tret\n\t.text\n");
uint64_t rp_fcall(uint64_t *r);
RPI uint32_t fbits(float f){union{float f;uint32_t u;}x;x.f=f;return x.u;}
RPI float bitsf(uint32_t u){union{float f;uint32_t u;}x;x.u=u;return x.f;}
/* float constants are loaded from immediates (x87 flds of a stack word) so nothing lands in the main-area .rodata.cst4 */
RPI float kf(uint32_t u){float r;__asm__("flds %1":"=t"(r):"m"(u));return r;}
/* v7.201 C++: these accessors, the message send and the script overrides are u3x_rp_* / u3x_ovr_* in u3x_fixes.cpp
 * (the float helpers above and rp_fcall stay here) */
static uint8_t *rp_cammgr(uintptr_t base){return u3x_rp_cammgr(base);}
static uint32_t rp_trk_id(const uint8_t *tr){return u3x_rp_trk_id(tr);}
/* ---- bound frames: PS3 {7fcccccc x2, u32 rb, u32 id, parent loc (pos,quat), local loc} 0x50 -> PS4 {7fcccccc x2, u64 rb,
 * u32 id, pad, parent pos +0x20, quat +0x30, local pos +0x40, quat +0x50} 0x60 (controller ctor 0x7a37c0) ---- */
typedef struct{float v[8];}RpLoc;   /* pos xyzw, quat xyzw */
/* The cameras of the film player, PS4's fields. All: target +0xb0 / +0xb8, flags byte +0xc8, screen +0xe4. Cinema and Follow:
 * +0x50, +0x1a8, three vectors +0x1ac / +0x1b8 / +0x1c4, +0x1d0, +0x1d4, place +0x1e0, +0x210 / +0x214 / +0x218, byte +0x224.
 * Fixed: place +0x1b0, field of view +0x210. Functions: setter 0x1010a00, end 0x1010680, start of Follow 0x4c4810 and Fixed
 * 0x4c9100, Cinema per frame 0x4c6ce0. */
/* the screenshot button of the film player (asked for at +0x1b2, step at +0x1b4). PS4 has nothing that takes or saves such a
 * picture, so the steps go through as they do on PS3 when saving is not possible, and the film goes on. */
/* v7.203 C++: the screenshot request, the clock set and the pad rumble off are part of u3x_rp_update */
/* RePlaying::Update of 1.19. Returns 1: the value stub then returns, and PS4's base update (0x125c770) has been called from
 * here. */
static int rp_update(uintptr_t base,uint8_t *st){
 return u3x_rp_update(base,st);}   /* v7.203 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b003 ===== */
/* ===== agent B b006: community server transport (ONLINE-PROTOCOL.md v1) and the ONLINE-IFACE-A v1 backend =====
 * Helper adaptation (no PS3 counterpart: it replaces the retired NP / live-data services). Sockets: only the libSceNet
 * functions the retail image already imports (X.net[NETF_*], builder NET_IMPORTS); non-blocking (SO_NBIO 0x1200,
 * MSG_DONTWAIT 0x80), driven from the per-frame tick (kind 16), so no menu-thread call blocks.
 * Files, next to the LAN profile store and the per-slot MP files (same open/write/close/rename functions, temp + rename
 * with the in-place fallback of mp_write):
 *   /data/u3-online.cfg       the server address "a.b.c.d:port" (text; first address on the first line, '#' starts a
 *                             comment). Missing or empty = offline (default): nothing connects.
 *   /data/u3-online-<n>.v1    per profile slot n: magic 'U3OL', version 1, server "a.b.c.d:port" and profile name the token
 *                             belongs to, the 32-hex token, player id, checksum. Never inside the existing save formats.
 *                             Moved / truncated with the slot's other files by the LAN profile delete (a002).
 * Sign-in: HELLO with the selected profile's name and its token (empty the first time: the server creates the profile and
 * returns the token once, which is saved at once). Name taken / bad name / banned: no retry until the profile or the
 * server changes. Other failures: retry after 30 s. Diagnostics eb[48..63]. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* ===== LAN x001: the platform backend (PLAN.md part A). PC: the Winsock shims for the port's sceNet stubs, the PEB walk,
 * SChannel, VirtualAlloc/CreateThread/Sleep/GetSystemTime and the x035 text box, all in plat_pc.inc; PS4: plat_ps4.inc.
 * Game logic below calls plat_* only (plat.h). Diagnostics X.room[0..7] are unchanged: peek rw2+0xbc0. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#ifdef U3_PLAT_PS4
#include "plat_ps4.inc"
#else
#include "plat_pc.inc"
#endif
#pragma clang section text="" rodata=""
/* ===== end LAN x001 ===== */
#define NETF_CONNECT_ 7
#define NETF_SEND_ 10
#define NETF_RECV_ 11
#define OL_MAGIC 0x4c4f3355u            /* 'U3OL' */
#define OL_VERSION 1u
#define OL_BUILD 6u                     /* reported in HELLO (agent B release) */
#define OL_TICKS_S 300                  /* clock 3 ticks per second (b012: loc_now) */
typedef struct { uint32_t magic,version; char server[24]; char name[NAME_BYTES]; char token[36]; uint32_t player,sum; } OnlineFile;
/* b008 (ONLINE-IFACE-A v2 §2.3): the sign-in name is the game's local player name buffer net +0x3b8 = PS4 0x17d6010 (PS3
 * 0x123f330, the NP online id; the helper copies the selected LAN profile name there at its NetInit point). The leaderboard
 * widget's "this is me" highlight (PS4 0x63b2a0) compares rows with it. Empty = not signed in yet. */
#define OL_PNAME(base) ((const char*)((base)+0x17d6010u))
typedef struct {
 uint32_t st;            /* 0 idle/offline, 1 connecting, 2 signed in, 3 refused (no retry), 4 waiting to retry */
 int32_t fd;
 uint32_t ip,port,slot,seq,hello_seq,player,flags,party,cfg_read,cfg_ok;
 int32_t t_start,t_ping,t_retry;
 char server[24];        /* "a.b.c.d:port" as configured */
 char name[NAME_BYTES];
 char token[36];
 int32_t notice_kind,notice_arg;uint32_t notice_ready;
 uint32_t pcount;char pnames[10][0x24];   /* b008: party members (PUSH_PARTY_MEMBERS) for session_names */
 struct{uint32_t used,nopoll,gen,type,left,rows,max;int32_t result;uint8_t *rowbuf,*blobs;}tk[8];   /* b008: leaderboard tickets */
 struct{uint32_t seq,tk;}wait[32];
 uint32_t rx_len,tx_len;
 uint8_t rx[0x1000],tx[0x1000];
} OnlineState;
static OnlineState OL EXT_BSS;
static const char ol_cfg_path[]=PLAT_DATA_DIR "/u3-online.cfg",ol_sockname[]="u3mp-online";
static void ol_path(char out[PLAT_PATH(40)],uint32_t slot,int tmp){
 static const char head[]=PLAT_DATA_DIR "/u3-online-",tail[]=".v1",tm[]=".tmp";unsigned n=0;
 for(unsigned i=0;head[i];i++)out[n++]=head[i];
 out[n++]=(char)('0'+(slot%10));
 for(unsigned i=0;tail[i];i++)out[n++]=tail[i];
 if(tmp)for(unsigned i=0;tm[i];i++)out[n++]=tm[i];
 out[n]=0;}
static uint32_t ol_sum(const OnlineFile *f){const uint8_t *p=(const uint8_t*)f;uint32_t h=0x811c9dc5u;
 for(size_t i=0;i<offsetof(OnlineFile,sum);i++){h^=p[i];h*=0x01000193u;}return h;}
static int ol_streq(const char *a,const char *b,unsigned n){for(unsigned i=0;i<n;i++){if(a[i]!=b[i])return 0;if(!a[i])return 1;}return 1;}
static void ol_strcpy(char *d,const char *s,unsigned n){unsigned i=0;for(;i+1<n&&s[i];i++)d[i]=s[i];for(;i<n;i++)d[i]=0;}
/* "a.b.c.d:port" from the first non-comment text of the config file */
static int ol_read_cfg(ProfileState *s){
 char t[96];clear(t,sizeof(t));OL.cfg_ok=0;OL.server[0]=0;
 int64_t fd=plat_open(s,ol_cfg_path,0,0);
 if(fd<0)return 0;
 int64_t n=plat_read(s,(int)fd,t,sizeof(t)-1);plat_close(s,(int)fd);
 if(n<=0)return 0;
 const char *p=t;
 for(;;){while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n')p++;
  if(*p=='#'){while(*p&&*p!='\n')p++;continue;}break;}
 const char *q=p;uint32_t ip=parse_ipv4(q);if(!ip)return 0;
 while((*q>='0'&&*q<='9')||*q=='.')q++;
 if(*q!=':')return 0;q++;uint32_t port=0;int d=0;while(*q>='0'&&*q<='9'&&d<6){port=port*10+(uint32_t)(*q++-'0');d++;}
 if(!d||!port||port>65535)return 0;
 unsigned len=(unsigned)(q-p);if(len>=sizeof(OL.server))return 0;
 for(unsigned i=0;i<len;i++)OL.server[i]=p[i];OL.server[len]=0;
 OL.ip=ip;OL.port=port;OL.cfg_ok=1;return 1;}
static int ol_load_token(ProfileState *s,uint32_t slot){
 char p[PLAT_PATH(40)];ol_path(p,slot,0);OL.token[0]=0;OL.player=0;
 int64_t fd=plat_open(s,p,0,0);if(fd<0)return 0;
 OnlineFile f;clear(&f,sizeof(f));int ok=mp_read_all(s,(int)fd,(uint8_t*)&f,sizeof(f));plat_close(s,(int)fd);
 if(!ok||f.magic!=OL_MAGIC||f.version!=OL_VERSION||f.sum!=ol_sum(&f))return 0;
 if(!ol_streq(f.server,OL.server,sizeof(f.server))||!ol_streq(f.name,OL.name,NAME_BYTES))return 0;   /* another server / name */
 ol_strcpy(OL.token,f.token,sizeof(OL.token));OL.player=f.player;return 1;}
static int ol_save_token(ProfileState *s){
 OnlineFile f;clear(&f,sizeof(f));f.magic=OL_MAGIC;f.version=OL_VERSION;
 ol_strcpy(f.server,OL.server,sizeof(f.server));ol_strcpy(f.name,OL.name,NAME_BYTES);ol_strcpy(f.token,OL.token,sizeof(f.token));
 f.player=OL.player;f.sum=ol_sum(&f);
 char path_[PLAT_PATH(40)],tmp_[PLAT_PATH(40)];ol_path(path_,OL.slot,0);ol_path(tmp_,OL.slot,1);
 for(int attempt=0;attempt<2;attempt++){   /* temp + rename, then in place (as mp_write) */
  const char *target=attempt?path_:tmp_;
  int64_t fd=plat_open(s,target,0x601,0600);
  if(fd<0)continue;
  int ok=mp_write_all(s,(int)fd,(const uint8_t*)&f,sizeof(f));
  if(plat_close(s,(int)fd)<0)ok=0;
  if(!ok)continue;
  if(attempt||plat_rename(s,tmp_,path_)==0){X.eb[52]++;return 1;}}
 return 0;}
/* the LAN profile delete moves the slot files after idx down by one and truncates the freed one (a002 lan_delete_profile) */
EXT static void ol_profile_deleted(ProfileState *s,uint32_t idx,uint32_t count){
 for(uint32_t slot=idx+1;slot<=count;slot++){char a[PLAT_PATH(40)],b[PLAT_PATH(40)];ol_path(a,slot+1,0);ol_path(b,slot,0);
  int64_t fd=plat_open(s,b,0x601,0600);if(fd>=0)plat_close(s,(int)fd);
  plat_rename(s,a,b);}
 {char p[PLAT_PATH(40)];ol_path(p,count+1,0);int64_t fd=plat_open(s,p,0x601,0600);if(fd>=0)plat_close(s,(int)fd);}
 OL.slot=0;}   /* re-evaluate the selected profile at the next tick */
/* ---- framing (16-byte header, little endian) ---- */
static uint8_t *ol_begin(uint32_t type,uint32_t *seq_out){
 if(OL.tx_len+16>sizeof(OL.tx))return 0;
 uint8_t *h=OL.tx+OL.tx_len;uint32_t seq=++OL.seq;if(!seq)seq=++OL.seq;
 h[0]='U';h[1]='3';h[2]='M';h[3]='P';*(uint16_t*)(h+4)=1;*(uint16_t*)(h+6)=(uint16_t)type;*(uint32_t*)(h+8)=seq;*(uint32_t*)(h+12)=0;
 if(seq_out)*seq_out=seq;return h+16;}
static int ol_end(uint8_t *start,uint8_t *end){
 uint32_t n=(uint32_t)(end-start);if(OL.tx_len+16+n>sizeof(OL.tx))return 0;
 *(uint32_t*)(start-4)=n;OL.tx_len+=16+n;return 1;}
static uint8_t *ol_str8(uint8_t *p,const char *s,unsigned max){unsigned n=0;while(n<max&&n<255&&s[n])n++;*p++=(uint8_t)n;for(unsigned i=0;i<n;i++)*p++=(uint8_t)s[i];return p;}
static void ol_close(uint32_t st){
 if(OL.fd>0&&X.net[NETF_CLOSE])((int32_t(*)(int))X.net[NETF_CLOSE])(OL.fd);
 OL.fd=0;OL.rx_len=OL.tx_len=0;OL.party=0;OL.pcount=0;OL.st=st;
 for(int i=0;i<8;i++)if(OL.tk[i].used&&OL.tk[i].left){OL.tk[i].left=0;OL.tk[i].result=-1;if(OL.tk[i].nopoll)OL.tk[i].used=0;}   /* b008: no connection = PS3's "could not connect" */
 for(int i=0;i<32;i++)OL.wait[i].seq=0;}
static void ol_backend_off(void);
static void ol_fail(uintptr_t base,uint32_t why){X.eb[50]=why;ol_close(4);OL.t_retry=loc_now(base)+30*OL_TICKS_S;ol_backend_off();}
static int ol_connect(uintptr_t base){
 plat_net_pick();
 if(!X.net[NETF_SOCKET]||!X.net[NETF_CONNECT_]||!X.net[NETF_SEND_]||!X.net[NETF_RECV_])return 0;
 int32_t fd=((int32_t(*)(const char*,int,int,int))X.net[NETF_SOCKET])(ol_sockname,2,1,0);
 if(fd<0){X.eb[51]=(uint32_t)fd;return 0;}
 int one=1;((int32_t(*)(int,int,int,const void*,uint32_t))X.net[NETF_SETSOCKOPT])(fd,0xffff,0x1200,&one,4);
 SceSockaddrIn a;clear(&a,sizeof(a));a.len=16;a.family=2;a.port=be16((uint16_t)OL.port);a.addr=OL.ip;
 int32_t r=((int32_t(*)(int,const void*,uint32_t))X.net[NETF_CONNECT_])(fd,&a,16);
 if(!room_soft(r)&&((uint32_t)r&0xff)!=56){X.eb[51]=(uint32_t)r;((int32_t(*)(int))X.net[NETF_CLOSE])(fd);return 0;}
 OL.fd=fd;OL.st=1;OL.t_start=loc_now(base);OL.rx_len=OL.tx_len=0;
 uint8_t *p=ol_begin(0x0001,&OL.hello_seq),*b=p;   /* HELLO: features, build, name, token */
 *(uint32_t*)p=0;*(uint32_t*)(p+4)=OL_BUILD;p+=8;p=ol_str8(p,OL.name,NAME_BYTES);p=ol_str8(p,OL.token,32);ol_end(b,p);
 X.eb[49]++;return 1;}
/* ---- ONLINE-IFACE-A v1 backend ---- */
EXT static int ol_party_send(uintptr_t base,uint32_t msg,const void *data,uint32_t len){(void)base;
 if(OL.st!=2||!OL.party||len>0x800)return 0;
 uint8_t *p=ol_begin(0x0313,0),*b=p;if(!p)return 0;
 *(uint32_t*)p=msg;*(uint16_t*)(p+4)=(uint16_t)len;p+=6;for(uint32_t i=0;i<len;i++)*p++=((const uint8_t*)data)[i];
 ol_end(b,p);X.eb[55]++;return 0;}
EXT static int32_t ol_server_notice(uintptr_t base,int32_t *arg){(void)base;
 if(!OL.notice_ready){if(arg)*arg=0;return -1;}
 OL.notice_ready=0;if(arg)*arg=OL.notice_arg;return OL.notice_kind;}
EXT static int ol_chat_restricted(uintptr_t base){return (OL.st==2&&(OL.flags&1))||*(uint8_t*)(base+0x17d5c58u+0x3e9);}
static void ol_backend_v2(OnlineIfaceA *o);
static void ol_backend_on(void){OnlineIfaceA *o=ona_get();o->party_send=ol_party_send;o->server_notice=ol_server_notice;o->chat_restricted=ol_chat_restricted;ol_backend_v2(o);}
static void ol_backend_off(void){OnlineIfaceA *o=ona_get();o->party_send=ona_stub_party_send;o->chat_restricted=ona_stub_chat_restricted;
 if(!OL.notice_ready)o->server_notice=ona_stub_server_notice;}   /* a notice already received is still handed over */
/* ---- b008: ONLINE-IFACE-A v2 leaderboards (§2.2) over LB_GET / LB_RANGE / LB_UPDATE (ONLINE-PROTOCOL §5) ----
 * Tickets: non-blocking like the rest of the interface. PS3 sent leaderboard-get in commands of 16 names (f_328ae8); the same
 * 16-name chunks are sent here, each its own request, and the ticket completes when every chunk has answered. A failed or
 * lost connection completes pending tickets with -1 (PS3: a query that cannot connect has no effect). */
typedef struct { char name[0x5c]; uint32_t rank; uint8_t pad0[0x10]; int64_t score; uint8_t pad1[8]; } LbRow;   /* 0x80, the PS3 row */
static int32_t ol_tk_new(uint32_t type,uint8_t *rows,uint8_t *blobs,uint32_t max,uint32_t nopoll){
 for(int i=0;i<8;i++)if(!OL.tk[i].used){OL.tk[i].used=1;OL.tk[i].gen=(OL.tk[i].gen+1)&0xffffffu;OL.tk[i].type=type;OL.tk[i].rows=0;
  OL.tk[i].max=max;OL.tk[i].rowbuf=rows;OL.tk[i].blobs=blobs;OL.tk[i].nopoll=nopoll;OL.tk[i].left=0;OL.tk[i].result=-2;
  return (int32_t)((OL.tk[i].gen<<3)|(uint32_t)i);}
 return -1;}
static int ol_tk_wait(int32_t t,uint32_t seq){
 for(int i=0;i<32;i++)if(!OL.wait[i].seq){OL.wait[i].seq=seq;OL.wait[i].tk=(uint32_t)t&7u;OL.tk[(uint32_t)t&7u].left++;return 1;}
 return 0;}
static void ol_tk_abort(int32_t t){uint32_t i=(uint32_t)t&7u;OL.tk[i].used=0;for(int k=0;k<32;k++)if(OL.wait[k].seq&&OL.wait[k].tk==i)OL.wait[k].seq=0;}
EXT static int32_t ol_lb_get(uintptr_t base,uint32_t board,const char *names,uint32_t n,uint8_t *rows,uint8_t *blobs,uint32_t max){(void)base;
 if(OL.st!=2)return -1;
 int32_t t=ol_tk_new(0x0101,rows,blobs,max,0);if(t<0)return -1;
 for(uint32_t i=0;i<n||(i==0&&n==0);i+=16){
  uint32_t seq;uint8_t *p=ol_begin(0x0101,&seq),*b=p;if(!p){ol_tk_abort(t);return -1;}
  uint32_t c=n-i<16?n-i:16;*(uint32_t*)p=board;p[4]=(uint8_t)c;p+=5;
  for(uint32_t j=0;j<c;j++)p=ol_str8(p,names+(i+j)*0x24,0x23);
  if(!ol_end(b,p)||!ol_tk_wait(t,seq)){ol_tk_abort(t);return -1;}
  if(n==0)break;}
 X.eb[59]++;return t;}
EXT static int32_t ol_lb_range(uintptr_t base,uint32_t board,uint32_t first,uint32_t last,uint8_t *rows,uint8_t *blobs,uint32_t max){(void)base;
 if(OL.st!=2)return -1;
 int32_t t=ol_tk_new(0x0102,rows,blobs,max,0);if(t<0)return -1;
 if(last>first+49)last=first+49;
 uint32_t seq;uint8_t *p=ol_begin(0x0102,&seq),*b=p;if(!p){ol_tk_abort(t);return -1;}
 *(uint32_t*)p=board;*(uint32_t*)(p+4)=first;*(uint32_t*)(p+8)=last;
 if(!ol_end(b,p+12)||!ol_tk_wait(t,seq)){ol_tk_abort(t);return -1;}
 X.eb[60]++;return t;}
EXT static int32_t ol_lb_update(uintptr_t base,uint32_t board,const char *name,int64_t score,const uint8_t *blob64){(void)base;(void)name;   /* the server uses the signed-in name (= net +0x3b8) */
 if(OL.st!=2)return -1;
 int32_t t=ol_tk_new(0x0103,0,0,0,1);if(t<0)return -1;
 uint32_t seq;uint8_t *p=ol_begin(0x0103,&seq),*b=p;if(!p){ol_tk_abort(t);return -1;}
 *(uint32_t*)p=board;*(int64_t*)(p+4)=score;*(uint16_t*)(p+12)=64;for(int i=0;i<64;i++)p[14+i]=blob64?blob64[i]:0;
 if(!ol_end(b,p+78)||!ol_tk_wait(t,seq)){ol_tk_abort(t);return -1;}
 X.eb[61]++;return t;}
EXT static int32_t ol_lb_poll(uintptr_t base,int32_t t){(void)base;
 if(t<0)return -1;uint32_t i=(uint32_t)t&7u;
 if(!OL.tk[i].used||OL.tk[i].gen!=((uint32_t)t>>3))return -1;
 if(OL.tk[i].left)return -2;
 int32_t r=OL.tk[i].result;OL.tk[i].used=0;return r;}
EXT static uint32_t ol_session_names(uintptr_t base,char *out,uint32_t max){(void)base;
 uint32_t c=OL.st==2?OL.pcount:0;if(c>max)c=max;
 for(uint32_t i=0;i<c;i++)for(uint32_t j=0;j<0x24;j++)out[i*0x24+j]=OL.pnames[i][j];
 return c;}
EXT static uint32_t ol_friend_names(uintptr_t base,char *out,uint32_t max){(void)base;(void)out;(void)max;return 0;}   /* friends service: later (ONLINE-IFACE-A v3) */
/* the v2 calls stay installed after a disconnect: offline they answer like A's stubs (-1 / 0) */
static void ol_backend_v2(OnlineIfaceA *o){(void)o;
#ifdef ONA_V2   /* ONLINE-IFACE-A v2 fields (agent A a013: define ONA_V2 next to the struct) */
 o->lb_get=ol_lb_get;o->lb_range=ol_lb_range;o->lb_update=ol_lb_update;o->lb_poll=ol_lb_poll;o->session_names=ol_session_names;o->friend_names=ol_friend_names;
#endif
}
/* a reply for a waiting ticket: rows {u32 rank0, str8 name, i64 score, blob16 stats} */
static int ol_lb_reply(uint32_t type,uint32_t seq,const uint8_t *p,uint32_t n){
 int w=-1;for(int i=0;i<32;i++)if(OL.wait[i].seq==seq&&seq){w=i;break;}
 if(w<0)return 0;
 uint32_t ti=OL.wait[w].tk;OL.wait[w].seq=0;
 if(!OL.tk[ti].used)return 1;
 if(OL.tk[ti].left)OL.tk[ti].left--;
 if(type==0x80ff){OL.tk[ti].result=-1;OL.tk[ti].rows=0;}
 else if(type==0x8103){if(OL.tk[ti].result==-2)OL.tk[ti].result=0;}
 else{uint32_t k=4,cnt=0;
  if(type==0x8102)k+=4;
  if(k<n){cnt=p[k++];}
  for(uint32_t i=0;i<cnt;i++){
   if(k+5>n)break;uint32_t rank=*(const uint32_t*)(p+k);uint32_t l=p[k+4];if(k+5+l+8+2>n)break;
   const uint8_t *nm=p+k+5;int64_t score=*(const int64_t*)(p+k+5+l);uint32_t bl=*(const uint16_t*)(p+k+5+l+8);
   const uint8_t *blob=p+k+5+l+10;if(k+5+l+10+bl>n)break;k+=5+l+10+bl;
   uint32_t r=OL.tk[ti].rows;if(r>=OL.tk[ti].max||!OL.tk[ti].rowbuf)continue;
   LbRow *row=(LbRow*)(OL.tk[ti].rowbuf+(size_t)r*sizeof(LbRow));clear(row,sizeof(*row));
   uint32_t m=l<0x5b?l:0x5b;for(uint32_t j=0;j<m;j++)row->name[j]=(char)nm[j];
   row->rank=rank;row->score=score;
   if(OL.tk[ti].blobs){uint8_t *d=OL.tk[ti].blobs+(size_t)r*0x40;for(uint32_t j=0;j<0x40;j++)d[j]=j<bl?blob[j]:0;}
   OL.tk[ti].rows=r+1;}
  if(OL.tk[ti].result!=-1)OL.tk[ti].result=(int32_t)OL.tk[ti].rows;}
 if(!OL.tk[ti].left&&OL.tk[ti].nopoll)OL.tk[ti].used=0;
 X.eb[62]++;return 1;}
/* ---- received messages ---- */
static void ol_message(uintptr_t base,ProfileState *s,uint32_t type,uint32_t seq,const uint8_t *p,uint32_t n){
 X.eb[54]++;
 if(type==0x8001&&n>=6){                              /* WELCOME: status, player, name, token, time, flags, server name */
  uint32_t status=*(const uint16_t*)p,player=*(const uint32_t*)(p+2),k=6;
  if(k>=n)return;uint32_t nl=p[k++];k+=nl;if(k>=n)return;uint32_t tl=p[k++];
  if(k+tl+8>n)return;
  if(status==1&&tl==32){for(uint32_t i=0;i<32;i++)OL.token[i]=(char)p[k+i];OL.token[32]=0;}
  k+=tl;OL.flags=*(const uint32_t*)(p+k+4);OL.player=player;OL.st=2;
  if(status==1)ol_save_token(s);
  OL.t_ping=loc_now(base);ol_backend_on();X.eb[53]++;return;}
 if(type==0x80ff&&n>=4){                              /* ERROR */
  uint32_t code=*(const uint16_t*)p;X.eb[56]=code|(uint32_t)*(const uint16_t*)(p+2)<<16;
  if(seq==OL.hello_seq&&(code==3||code==4||code==5)){ol_close(3);ol_backend_off();return;}   /* bad name / taken / banned */
  if(seq==OL.hello_seq||code==1||code==12)ol_fail(base,0x100+code);
  return;}
 if(type==0xc002&&n>=8){OL.notice_kind=*(const int32_t*)p;OL.notice_arg=*(const int32_t*)(p+4);OL.notice_ready=1;   /* PUSH_NOTICE */
  ona_get()->server_notice=ol_server_notice;X.eb[57]++;return;}
 if(type==0xc001){ol_close(3);ol_backend_off();return;}   /* PUSH_KICK: signed in elsewhere */
 if(type==0xc311&&n>=9){OL.party=*(const uint32_t*)p;uint32_t c=p[8],k=9;OL.pcount=0;   /* PUSH_PARTY_MEMBERS: party, leader, count x {id, name} */
  for(uint32_t i=0;i<c&&k+5<=n;i++){uint32_t l=p[k+4];if(k+5+l>n)break;
   if(OL.pcount<10){char *d=OL.pnames[OL.pcount++];uint32_t m=l<0x23?l:0x23;for(uint32_t j=0;j<0x24;j++)d[j]=j<m?(char)p[k+5+j]:0;}
   k+=5+l;}
  return;}
 if(type==0x8101||type==0x8102||type==0x8103||type==0x80ff){if(ol_lb_reply(type,seq,p,n))return;}
 if(type==0xc310){X.eb[58]++;return;}                  /* PUSH_PARTY_MSG: no game-side receiver in ONLINE-IFACE-A v1 */
 if((type&0xff00)==0xc400){onb_rx(p,n);return;}       /* b014: matchmaking messages (ONLINE-IFACE-C) */
 if(type==0xc501){onb_peer_addr(base,p,n);return;}     /* b015: PUSH_PEER_ADDR */
 (void)base;}
/* per-frame (kind 16) */
EXT static void ol_tick(uintptr_t base,ProfileState *s){
 int32_t now=loc_now(base);X.eb[48]=OL.st;
 if(!OL.cfg_read){OL.cfg_read=1;ol_read_cfg(s);}
 if(!OL.cfg_ok){if(OL.st)ol_close(0);return;}
 uint32_t slot=(s->profiles.selected&&s->profiles.selected<=s->profiles.count)?s->profiles.selected:0;
 if(slot!=OL.slot||(slot&&!ol_streq(OL.name,OL_PNAME(base),0x24))){   /* profile or player name changed */
  if(OL.st)ol_close(0);ol_backend_off();OL.slot=slot;
  if(slot){ol_strcpy(OL.name,OL_PNAME(base),0x24);ol_load_token(s,slot);}}
 if(!slot||!OL.name[0])return;
 if(OL.st==3)return;
 if(OL.st==0||(OL.st==4&&now-OL.t_retry>=0)){if(!ol_connect(base)){OL.st=4;OL.t_retry=now+30*OL_TICKS_S;}return;}
 if(OL.st!=1&&OL.st!=2)return;
 if(OL.st==1&&now-OL.t_start>10*OL_TICKS_S){ol_fail(base,1);return;}   /* connect / sign-in timeout */
 if(OL.st==2&&now-OL.t_ping>30*OL_TICKS_S){OL.t_ping=now;uint8_t *p=ol_begin(0x0002,0),*b=p;if(p){*(uint32_t*)p=(uint32_t)now;ol_end(b,p+4);}}
 if(OL.tx_len){int32_t r=((int32_t(*)(int,const void*,uint32_t,int))X.net[NETF_SEND_])(OL.fd,OL.tx,OL.tx_len,0);
  if(r>0){uint32_t k=(uint32_t)r;for(uint32_t i=k;i<OL.tx_len;i++)OL.tx[i-k]=OL.tx[i];OL.tx_len-=k;}
  else if(!room_soft(r)){ol_fail(base,2);return;}}
 for(int round=0;round<4;round++){
  if(OL.rx_len>=sizeof(OL.rx)){ol_fail(base,3);return;}
  int32_t r=((int32_t(*)(int,void*,uint32_t,int))X.net[NETF_RECV_])(OL.fd,OL.rx+OL.rx_len,sizeof(OL.rx)-OL.rx_len,0x80);
  if(r==0||(r<0&&!room_soft(r))){ol_fail(base,4);return;}
  if(r<0)break;
  OL.rx_len+=(uint32_t)r;
  while(OL.rx_len>=16){
   const uint8_t *h=OL.rx;uint32_t n=*(const uint32_t*)(h+12);
   if(h[0]!='U'||h[1]!='3'||h[2]!='M'||h[3]!='P'||*(const uint16_t*)(h+4)!=1||n>sizeof(OL.rx)-16){ol_fail(base,5);return;}
   if(OL.rx_len<16+n)break;
   ol_message(base,s,*(const uint16_t*)(h+6),*(const uint32_t*)(h+8),h+16,n);
   if(!OL.fd)return;
   uint32_t used=16+n;for(uint32_t i=used;i<OL.rx_len;i++)OL.rx[i-used]=OL.rx[i];OL.rx_len-=used;}}}
#pragma clang section text="" rodata=""
/* ===== end agent B b006 ===== */
/* ===== b010: multiplayer on the local network: rooms, finding them, members and connections =====
 * PS4 has the pages for LAN games and all the calls into a "LAN backend", but not the backend. This is one, with everything
 * behind it: a room server on the host's PC, finding rooms, joining and leaving, the member lists and the connections'
 * entries. PCs and PS3s find each other with it.
 * Slots of the backend, as PS4 calls them (8 bytes each):
 *    0 start              discovery socket, UDP 9012 (0x2334), broadcast
 *    1 every frame        answers "who has a room?" (0xc8) with 0xc9, collects 0xc9 for Find a Party, runs the rooms
 *    2 stop               closes the sockets
 *    3 use a session      session +8 = the backend, at most four sessions
 *    4 make a room        room server on TCP 0x2333 (party) or 0x2332 (match); this PC joins it too; waits up to 3 s
 *    5 search             empties the room list and asks the whole network
 *    6 join               room id = address << 32 | port << 16 | n; sends 0xcf, waits up to 3 s
 *    7 leave              closes the connection and the own room server, no room, no members
 *    9 kick               0xd1 to the room server
 *   12 member data        session +0x12f0 (at most 0x40 bytes, length at +0x12f4), 0xcd to the room
 *   8, 10, 13, 15, 16     return 0
 * Fields of a session: +8 backend, +0x18 room, +0xa1 / +0xa4 made, result, +0xb8 / +0xbc / +0xc0 join done, result, joined,
 * +0x20c room for, +0x12e0 next number, +0x12e4 / +0x12e8 own and host's id, +0x12f0 / +0x12f4 own data, and from +0x680 the
 * members, 0x120 bytes each: name +0, valid +0x25, number +0x28, id +0x2c, NAT +0x30, connection +0x34, data length +0x3c,
 * data +0x40.
 * Connections (0x17f31b0): 32 entries of 0x220 bytes from +8: id +0, active +4, name +7, address +0x2c, port +0x30, handle
 * +0x34, users +0x38, packet object +0x40; blocked players +0x4408 / +0x440c; names and their LAN addresses +0x488c /
 * +0x4890; own name +0x4d90; "this is a LAN game" +0x4db4, which PS4 reads in 13 places.
 * When it runs: lnb_netinit when multiplayer starts, lnb_tick every frame while it is on, lnb_shutdown when it ends (leaves
 * both sessions, closes everything).
 * Wire: discovery is a stream of bits, highest first, in big-endian bytes, the same as on PS3. The room messages over TCP are
 * plain structures; their offsets are below.
 * What is special on PS4 and PC:
 *  - the game imports no poll(): a one-byte MSG_PEEK read tells whether a socket has something, and listening sockets do not
 *    block; it imports no getsockname: the own address is the one of the network setting;
 *  - the 10 s limits for sending and receiving are set in microseconds, and a failure there does not matter;
 *  - unknown discovery bytes are dropped, member data longer than 0x40 bytes gives -1, and a second connection from the same
 *    address and port is closed;
 *  - the backend is one fixed object (b011), because the game's memory for it is too small.
 * U3MP_LAN_SOLO (on; =0 sets eb[0] bit 1) lets a host play alone on one PC even without a network: multiplayer starts when
 * UDP 9012 cannot be opened, a room is made without a room server, slot 11 makes the net players of the members and slot 14
 * starts the loading (+0x1338) for the host.
 * Diagnostics eb[64..95]: [64] backend address low, [65] starts, [66] result of the start, [67] slot calls, [68] last slot,
 *   [69] rooms asked for, [70] result, [71] joins, [72] result, [73] searches sent, [74] 0xc8 answered,
 *   [75] 0xc9 rooms added, [76] room server accepts, [77] server messages, [78] client messages, [79] last client message id,
 *   [80] members added, [81] removed, [82] rooms made without a server, [83] dropped discovery packets, [84] frames, [85]
 *   party updates, [86] connection entries made, [87] LAN addresses stored, [88] kicks sent, [89] member data sent,
 *   [90] ends, [91] last socket error, [92] last send result when making a room, [93] players made by slot 11, [94] last
 *   search (net clock). eb[10..11]: sceKernelUsleep (builder import). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define LNB_SOLO(s) (!(X.eb[0]&2))
#define LNB_LOOPBACK 0x0100007fu                    /* 127.0.0.1 as stored in a sockaddr (PS3 compares 0x7f000001) */
#define LNB_SESS_MATCH(base) ((uint8_t*)((base)+0x17d6420u))
#define LNB_SESS_PARTY(base) ((uint8_t*)((base)+0x17dc298u))
#define LNB_CM(base) ((uint8_t*)((base)+0x17f31b0u))
#define LNB_NAME(base) ((const char*)((base)+0x17d6010u))   /* net +0x3b8 (PS3 net +0x3a8 = 0x123f330) */
typedef struct { int32_t fd; uint32_t ip,port; } LnbSock;  /* PS3 socket object (0x60): +0 fd, +4 ip, +8 port */
typedef struct {                                   /* PS3 room server client slot (0x8e0) */
 char name[0x24]; uint32_t id,nat,pad2c,pad30,len; uint8_t data[0x40];
 uint8_t active,joined,host,pad7b; LnbSock sock; uint32_t rxlen; uint8_t rx[0x800];
} LnbClient;
typedef struct {                                   /* PS3 room server (f_945e70) */
 uint32_t counter,maxp; uint64_t arg,room; LnbSock listen; uint32_t state; int32_t kicked[16]; LnbClient c[16];
} LnbServer;
typedef struct { uint8_t *session; LnbServer srv; LnbSock cli; uint32_t rxlen; uint8_t rx[0x800]; } LnbBind;  /* 0x9730 */
typedef struct {
 void **vt;                /* +0 */
 char name[0x24];          /* +8 (PS3 +4) */
 uint8_t pad2c[0x24];
 int32_t nrooms; uint32_t pad54;   /* +0x50: Find a Party list, read by PS4 source 0xd0 (0x76f2a0) */
 uint8_t rooms[20][0x38];  /* +0x58: {u64 room id, u32 ip, u16 port, u16 members, u16 capacity, name[0x24] at +0x12} */
 LnbBind b[4];             /* PS3 +0x4b0 */
 uint32_t uport; LnbSock udp;   /* PS3 +0x26178 / +0x2617c (own address = udp.ip, PS3 +0x26180) */
 uintptr_t base; ProfileState *state;   /* PS4 helper extras */
} LanBe;
_Static_assert(offsetof(LanBe,nrooms)==0x50&&offsetof(LanBe,rooms)==0x58,"Find a Party layout (PS4 0x76f2a0)");
typedef struct { const char *name; uint32_t id,nat,len; const uint8_t *data; uint32_t has_data; } LnbInfo;  /* f_380960 info */
static void *lnb_vt[32] EXT_BSS;
static LanBe lnb_object EXT_BSS;                    /* b011: the class object (PS3 allocates it at NetInit) */
static uint8_t lnb_udpbuf[0x1000] EXT_BSS;
static int64_t lnb_call(void *obj,int slot){return ((int64_t(*)(void*))(*(uintptr_t**)obj)[slot])(obj);}
static int64_t lnb_call2(void *obj,int slot,void *a){return ((int64_t(*)(void*,void*))(*(uintptr_t**)obj)[slot])(obj,a);}
static uint32_t lnb_bswap(uint32_t v){return v>>24|(v>>8&0xff00u)|(v<<8&0xff0000u)|v<<24;}
static int lnb_strcmp(const char *a,const char *b){for(int i=0;i<0x24;i++){if(a[i]!=b[i])return 1;if(!a[i])return 0;}return 0;}  /* d78720 on 0x24-byte names */
static void lnb_usleep(uint32_t us){uintptr_t f=*(uintptr_t*)&X.eb[10];if(f)((int(*)(uint32_t))f)(us);}   /* sys_timer_usleep (sc 141) */
/* ---- socket class (v7.150 C++: u3x_sock_*) ---- */
static int32_t lnb_errno(int32_t r){return u3x_sock_error(r);}
static int lnb_isopen(const LnbSock *s){return u3x_sock_open(s);}                         /* f_949f64 */
static void lnb_sinit(LnbSock *s){u3x_sock_init(s);}                                       /* f_949f3c */
static uint32_t lnb_netctl_ip(void){return u3x_sock_local_ip();}
static int32_t lnb_setopt(int fd,int level,int opt,int32_t v){return u3x_sock_setopt(fd,level,opt,v);}
static void lnb_local(LnbSock *s,uint32_t port){u3x_sock_local(s,port);}                   /* f_94ae2c */
static int32_t lnb_listen(LnbSock *s,uint32_t port){return u3x_sock_listen(s,port);}       /* f_94b11c */
static int32_t lnb_connect(LnbSock *s,uint32_t ip,uint32_t port,int nodelay,int nbio){return u3x_sock_connect(s,ip,port,nodelay,nbio);}   /* f_94a834 */
static int32_t lnb_send(LnbSock *s,const void *b,uint32_t n,int block){return u3x_sock_send(s,b,n,block);}   /* f_94a1c8 */
static int32_t lnb_recvfrom(LnbSock *s,void *b,uint32_t n,uint32_t *ip,uint32_t *port){return u3x_sock_recvfrom(s,b,n,ip,port);}   /* f_94a2f8 */
static int32_t lnb_sendto(LnbSock *s,const void *b,uint32_t n,uint32_t ip,uint32_t port){return u3x_sock_sendto(s,b,n,ip,port);}   /* f_94a39c */
/* ---- the bytes of the network messages ---- Every field begins at a full byte, the most significant byte first; a message
 * never grows past its limit. */
typedef struct { uint8_t *p; uint32_t pos,max; } LnbBits;
static void lnb_bput(LnbBits *w,uint64_t v,int bytes){u3x_stream_put(w,v,bytes);}   /* v7.150 C++ */
static uint64_t lnb_bget(LnbBits *r,int bytes){return u3x_stream_get(r,bytes);}   /* v7.150 C++ */
/* pl01 (scratch/peer-link): the direct peer link (UDP 3658, the account server's signaling) installs these while an account is
 * signed in; without that block (the shared copy) they stay 0 and the game sockets work as before. */
static int32_t (*pl_send_fn)(const void*,uint32_t,uint32_t,uint32_t) EXT_BSS;
static int32_t (*pl_recv_fn)(uintptr_t,void*,uint32_t,uint32_t*,uint32_t*) EXT_BSS;
static void (*pl_np_fn)(uintptr_t,uint8_t*,const char*) EXT_BSS;
static void (*pl_drop_fn)(const char*) EXT_BSS;
static void (*pl_open_fn)(uintptr_t) EXT_BSS;
static void (*pl_close_fn)(void) EXT_BSS;
/* ---- connection manager (PS4 0x17f31b0) ---- */
static uint8_t *lnb_cm_entry(uintptr_t base,int i){return LNB_CM(base)+8+(size_t)i*0x220;}
static void lnb_cm_init_lan(uintptr_t base){u3x_cm_init_lan(base);}   /* r2 G07 */
static void lnb_cm_lanaddr(uintptr_t base,const char *name,uint32_t ip){                   /* f_39ed40 */
 uint8_t *m=LNB_CM(base);X.eb[87]++;
 u3x_lan_address((uint32_t*)(m+0x488c),m+0x4890,name,ip);}   /* v7.130 C++ */
static void lnb_cm_shutdown(uintptr_t base){u3x_cm_shutdown(base);}   /* r2 G07 */
/* ---- session members on PS4 ---- */
static uint8_t *lnb_member(uint8_t *ss,int i){return ss+0x680+(size_t)i*0x120;}
static uint8_t *lnb_find_member(uint8_t *ss,uint32_t id){                                  /* f_37f058 */
 return u3x_find_member(ss,id);}   /* v7.120 C++ */
static int lnb_party_count(uint8_t *ss){                                                    /* f_3757c8 / the f_380960 count */
 return u3x_party_players(ss);}   /* v7.120 C++ */
static int32_t lnb_add_member(uintptr_t base,uint8_t *ss,const LnbInfo *in,int you,int host){   /* f_380960 */
 return u3x_add_member(base,ss,in,you,host);}   /* v7.144 C++ */
static int32_t lnb_remove_member(uintptr_t base,uint8_t *ss,const char *name){              /* f_38155c */
 return u3x_remove_member(base,ss,name);}   /* v7.144 C++ */
static void lnb_clear_members(uintptr_t base,uint8_t *ss){((int64_t(*)(void*))(base+0x7a25f0u))(ss);}   /* f_381670 */
/* ---- room server (PS3 f_945e70 .. f_9477a8; v7.187 C++: u3x_lnb_srv_*, with its room counter and join reply buffer) ---- */
_Static_assert(sizeof(LnbClient)==0x88c&&offsetof(LnbClient,sock)==0x7c&&offsetof(LnbClient,rx)==0x8c&&sizeof(LnbServer)==0x8928&&offsetof(LnbServer,kicked)==0x28&&offsetof(LnbServer,c)==0x68,"room server as u3x_fixes.cpp uses it");
static void lnb_srv_ctor(LnbServer *v){u3x_lnb_srv_ctor(v);}
static int lnb_srv_running(const LnbServer *v){return u3x_lnb_srv_running(v);}
static uint32_t lnb_srv_count(const LnbServer *v){return u3x_lnb_srv_count(v);}
static int32_t lnb_srv_start(LnbServer *v,uint64_t arg,uint32_t port,uint32_t maxp){return u3x_lnb_srv_start(v,arg,port,maxp);}
static void lnb_srv_update(LnbServer *v){u3x_lnb_srv_update(v);}
/* ---- client side (slot 1 f_38199c, per binding) ---- */
typedef struct { uint8_t *session; void *socket; uint32_t *received; uint8_t *buffer; } LnbCliView;   /* v7.153: what u3x_lan_client_* read of a bind */
#define LNB_CLI_VIEW(b) {(b)->session,&(b)->cli,&(b)->rxlen,(b)->rx}
static void lnb_cli_lost(uintptr_t base,LnbBind *b,int kicked){   /* disconnect: vt[5] (+0x14), kicked also vt[6] (+0x18) */
 LnbCliView v=LNB_CLI_VIEW(b);u3x_lan_client_lost(base,&v,kicked);}   /* v7.153 C++ */
static void lnb_rec_info(LnbInfo *in,const uint8_t *r){in->name=(const char*)r;in->id=*(const uint16_t*)(r+0x28);in->nat=r[0x2a];
 in->len=r[0x2b];in->data=r+0x2e;in->has_data=1;}
static uint8_t lnb_adv_rx EXT_BSS;static uint8_t lnb_adv_last[0x10] EXT_BSS;static uint32_t lnb_adv_t EXT_BSS;   /* x048 */
static uint32_t lnb_cli_msg(uintptr_t base,LnbBind *b){
 LnbCliView v=LNB_CLI_VIEW(b);return u3x_lan_client_message(base,&v);}   /* v7.153 C++ */
static void lnb_cli_update(uintptr_t base,LnbBind *b){
 LnbCliView v=LNB_CLI_VIEW(b);u3x_lan_client_update(base,&v);}   /* v7.153 C++ */
/* ---- the class ---- */
static LanBe *lnb_obj(uintptr_t base){LanBe *be=*(LanBe**)(base+0x17dd758u);return (be&&be->vt==lnb_vt)?be:0;}
static int lnb_bind_of(LanBe *be,uint8_t *ss){for(int i=0;i<4;i++)if(be->b[i].session==ss)return i;return -1;}
/* x010: party members follow the host into the match. Run v6.67: the host created the match room, nobody told the guest (it stayed on
 * Custom Game), and the host's connection monitor kicked the silent member 14 s later (kick chain ends in gt_monitor via slot 9). The host
 * publishes the room id in its party member data (+0x34, unused); a guest that sees a new id does what the join button 0x6a6830 does. */
static uint64_t lnb_match_room EXT_BSS,lnb_followed EXT_BSS;EXT static void gt_sync_reset(void);static uint8_t lnb_resync_on EXT_BSS,lnb_resync_done EXT_BSS;static uint8_t lnb_guest_wait EXT_BSS,lnb_host_playing EXT_BSS;static uint32_t lnb_guest_saved EXT_BSS;static uint8_t lnb_guest_mode EXT_BSS,lnb_sent_mode EXT_BSS;static uint8_t lnb_at_start EXT_BSS,lnb_host_hold EXT_BSS;static uint32_t lnb_hold_t EXT_BSS;static uint64_t lnb_hold_room EXT_BSS;
static uint8_t lnb_target[0x38] EXT_BSS;
static ProfileState *fl_state EXT_BSS;   /* v7.87 rf21: the profile state for the online stamp */
EXT __attribute__((used)) static int64_t lnb_s12(LanBe *be,uint8_t *ss,const uint8_t *data,uint32_t len);
static void lnb_rank_stamp(LanBe *be,uint8_t *md,uint32_t len){u3x_lnb_rank_stamp(be,md,len);}   /* r2 G07 */
static void lnb_send_join(LanBe *be,LnbBind *b,uint8_t *ss,int host,int32_t *res){u3x_lnb_send_join(be,b,ss,host,res);}   /* r2 G07 */
EXT __attribute__((used)) static int64_t lnb_s0(LanBe *be){return u3x_lnb_s0(be);}   /* r2 G07: slot 0, its address goes to the table fill */
static void start_prepare(uintptr_t base,ProfileState *s);
static int16_t lnb_sent_sel EXT_BSS;static uint8_t lnb_sel_valid EXT_BSS;
static void lnb_np_ready(uintptr_t base){   /* x014: remote players pass the 0x2c test (+0x5ee, +0x365) */
 uint8_t *mgr=(uint8_t*)(base+0x17cb060u);
 for(int i=0;i<10;i++){uint8_t *np=mgr+0x390+(size_t)i*0x9c0;if(!np[0xe1]||np==*(uint8_t**)(mgr+0x370)||np==*(uint8_t**)(mgr+0x378))continue;
  if(!u3x_hs_may_mark(base,np))continue;   /* v7.253 hs: capable peers get connected only from the handshake, on the owner */
  np[0x5ee]=1;np[0x365]=1;}}
#define UB_BIAS 0x3f80u   /* S# word 2 lod_bias, s5.8: -0.5 */
static uint32_t ub_t[16][4] EXT_BSS __attribute__((aligned(16)));static uint64_t ub_a[16] EXT_BSS;
static volatile uint32_t ub_d[4] EXT_BSS __attribute__((used));   /* [0] table binds, [1] handle binds, [2] handles not in the manager, [3] last S# word 2 seen */
EXT static int ub_ui(uintptr_t base,uint64_t *r){   /* pixel stage bind 0xe8fbd0 <- 0xe90150 <- End_Actual 0xe41a60 */
 if(!*(volatile uint8_t*)(base+0x17d5c61u))return 0;
 uint8_t *fp=(uint8_t*)r[14];if(!stage_ptr_ok(fp)||*(uint64_t*)(fp+8)!=(uint64_t)base+0xe901c1u)return 0;
 uint8_t *up=*(uint8_t**)fp;return stage_ptr_ok(up)&&*(uint64_t*)(up+8)==(uint64_t)base+0xe41d59u;}
EXT static uint32_t ub_fill(uintptr_t base){   /* manager 0x1a39530: +0x2530 handle table, +0x2538 count (at most 16, assert 0xeac92b) */
 uint8_t *m=(uint8_t*)(base+0x1a39530u);uint32_t n=*(uint32_t*)(m+0x2538);uint64_t *h=*(uint64_t**)(m+0x2530);
 if(!n||n>16||!stage_ptr_ok(h))return 0;
 for(uint32_t i=0;i<n;i++){uint32_t *s=(uint32_t*)h[i];if(!stage_ptr_ok(s))return 0;
  ub_t[i][0]=s[0];ub_t[i][1]=s[1];ub_t[i][2]=(s[2]&0xfff00000u)|UB_BIAS;ub_t[i][3]=s[3];ub_d[3]=s[2];}
 return n;}
EXT static void ub_tab(uintptr_t base,uint64_t *r){   /* kind 254, 0xe9001c: mov rdx,[r12+0x25e0] */
 r[11]=*(uint64_t*)((uint8_t*)r[3]+0x25e0);
 if(!ub_ui(base,r)||!ub_fill(base))return;
 r[11]=(uint64_t)(uintptr_t)ub_t;ub_d[0]++;}
EXT static void ub_hand(uintptr_t base,uint64_t *r){   /* kind 255, 0xe90072: mov rcx,[rbx+8] (mov rdi,r15 replayed) */
 uint8_t *b=(uint8_t*)r[4];uint64_t *h=*(uint64_t**)(b+8);r[12]=(uint64_t)(uintptr_t)h;
 if(!ub_ui(base,r))return;
 uint32_t c=*(uint32_t*)(b+0x14),n=ub_fill(base);if(!c||c>16||!n||!stage_ptr_ok(h))return;
 uint64_t *t=*(uint64_t**)((uint8_t*)(base+0x1a39530u)+0x2530);
 for(uint32_t i=0;i<c;i++){uint32_t k=0;ub_a[i]=h[i];while(k<n&&t[k]!=h[i])k++;if(k<n)ub_a[i]=(uint64_t)(uintptr_t)ub_t[k];else ub_d[2]++;}
 r[12]=(uint64_t)(uintptr_t)ub_a;ub_d[1]++;}
/* v7.36 ci01: co-op buddy marker icon. PS3 1.19 HudNet marker draw (0x67381c: switch on marker +0x50) draws, inside the ring
 * (marker +0xb4 sprite, PS4 +0xb8 at 0xc31076), a type icon: type 2 (a grappled buddy) = HudNet +0xf7c/+0xf80, the
 * coop-icons/grapple pair (name table 0x11529b0, entry 8); type 5 = +0xfdc (up-pulse) or +0xfd0 (buddy-alert) by np +0xaee;
 * type 1 = +0xfa0 / +0xfac by np +0xaec; 3 / 4 / 6 = marked-man and stealth icons. PS4 (HudNet +0x140): the icon init 0xc2aa00
 * still resolves coop-icons/grapple into HudNet +0x10bc / +0x10c4 (0xc2b075), but the marker draw 0xc30e33 folds types 1 / 2 / 5
 * into one icon, HudNet +0x10e0 (loads at 0xc30f79 and 0xc31010, drawn twice 0xc31004 / 0xc31067), so a grappled buddy shows the
 * ring without the grapple icon. Kind 219 replaces both loads (rbx = HudNet, r12 = marker): rsi / edx = the +0x10bc pair when
 * the marker is type 2 and the pair resolved (index != -1), else PS4's +0x10e0 pair. Diagnostics ci_d (peek ci=): [0] loads,
 * [1] grapple icon used, [2] type 2 with an unresolved grapple icon. */
static uint32_t ci_d[4] EXT_BSS;
EXT static void ci_icon(uintptr_t base,uint64_t *r){(void)base;u3x_ci_icon(r,ci_d);}   /* r2 S06: kind 219, 0xc30f79 / 0xc31010 */
static uint8_t mm_bg EXT_BSS,mm_quiet EXT_BSS;
EXT static void mm_site(uintptr_t base,uint64_t *r){   /* x105: kind 251: ShowPage calls in the native states, quiet while customising */
 if(mm_quiet)return;
 ((void(*)(uint64_t,uint32_t,uint32_t,uint32_t))(base+0x651940u))(r[9],(uint32_t)r[10],(uint32_t)r[11],(uint32_t)r[12]);}
#define EU_DL 0xc1400000u   /* -12.0 */
#define EU_DR 0x41466666u   /* +12.4 */
EXT static void eu_arrow(uintptr_t base,uint64_t *r,uint32_t dx){   /* x106: kinds 252/253 replace lea r8,[rbp-0x140]: arrows centred between box edge and page */
 static uint32_t q[2][4] EXT_BSS;uint32_t *src=(uint32_t*)((uint8_t*)r[14]-0x140);
 if(active_page(base)!=0xda1f28d9u){r[8]=(uint64_t)(uintptr_t)src;return;}
 uint32_t *d=q[dx==EU_DR];d[0]=f_add(src[0],dx);d[1]=src[1];d[2]=src[2];d[3]=src[3];r[8]=(uint64_t)(uintptr_t)d;}
/* v7.104 jip: net game guard. The host stamps a 12-bit hash of its selected net game's name id (DC 0x3b9a067d, entries 0xd0,
 * +0 name id) into its member data (v7.228: u3x_ng_put_hash, +0x2e and +0x32 bit 6; before, the rank word's bits 16..27 with
 * +0x32 bit 3). A follower compares it with its own entry at the host's index (+0x30) before it joins the match room: a different
 * net.bin order would load another mode and map. A PS3 / RPCS3 host or an older helper carries none: no check. */
static uint64_t ng_bad_room EXT_BSS;static uint8_t fl_jip EXT_BSS,jip_on EXT_BSS,jip_loaded EXT_BSS;   /* v7.107 jip2: jip_loaded */
static uint32_t jip_why[12] EXT_BSS;static uint32_t jip_ns EXT_BSS,jip_st[12] EXT_BSS;
JPX static uint32_t ng_name_at(ProfileState *s,int32_t sel,int *ok){
 *ok=0;uint8_t *t=s?sym_table(s,0x3b9a067du):0;if(!t||sel<0||sel>=*(int32_t*)t)return 0;
 uint8_t *e=*(uint8_t**)(t+8);if(!e)return 0;*ok=1;return *(uint32_t*)(e+(size_t)sel*0xd0);}
JPX static uint32_t ng_h12(uint32_t v){return (v^(v>>12)^(v>>24))&0xfffu;}
JPX static void ng_stamp(uintptr_t base,ProfileState *s,uint8_t *md){
 if(jip_loaded)md[0x32]|=0x10;   /* v7.107 jip2: late joiner loaded (0x33) */
 md[0x32]|=u3x_jip_md_bit();   /* v7.235 #90: late joiner in Playing (bit 7) */
 {uint8_t *ms=LNB_SESS_MATCH(base);   /* v7.109 join: PS4 0x746790 (game type 18, rules, late join closed 0x7462b0) */
  if(*(uint32_t*)(base+0x1b68810u)==0x1du&&*(uint64_t*)(ms+0x18)&&*(uint32_t*)(ms+0x12e4)==*(uint32_t*)(ms+0x12e8)&&
     !(((int(*)(void*))(base+0x746790u))((void*)(base+0x17cb060u))&0xff))md[0x32]|=0x20;}
 int ok;uint32_t nm=ng_name_at(s,*(int16_t*)(base+0x17d167cu),&ok);if(ok)u3x_ng_put_hash(md,nm);   /* v7.228 #82: no longer in the rank word */
 u3x_link_md_mark(md);}   /* v7.253 link: the link v2 capability bit (SPEC-link gate G) */
JPX static void ng_hex(char *b,int *n,uint32_t v,int dig){static const char hx[]="0123456789abcdef";b[(*n)++]='0';b[(*n)++]='x';for(int k=dig-1;k>=0;k--)b[(*n)++]=hx[(v>>(4*k))&15];}
/* the follower's decision for the host's room (lnb_follow_tick, before 304 RoomJoin): 0 = do not follow */
JPX static int fl_decide(LanBe *be,uintptr_t base,ProfileState *s,uint8_t *m,uint64_t room){
 if(room==ng_bad_room)return 0;
 uint32_t hh=u3x_ng_host_hash(m+0x40);   /* v7.228 #82 */
 if(hh<0x1000u){int16_t sel=*(int16_t*)(m+0x40+0x30);int ok;uint32_t nm=ng_name_at(s,sel,&ok);
  int32_t li=u3x_ng_follow_sel(base,ol01_print,s,sel,(fj_hi.ok&&fj_hi.room==room)?fj_hi.name:u3x_ng_host_name(m+0x40),hh);   /* v7.227: by name, our order; v7.232 #92: whole name */
  if(li>=0)*(int16_t*)(base+0x17d167cu)=(int16_t)li;
  if(li<0){
   static const char t_a[]="custom game: host's net game (hash ",t_b[]=") differs from ours at index ",t_c[]=" (",t_d[]=" hash ",t_e[]="): not loading (update the import)";
   char b[200];int n=0;ol01_cat(b,&n,t_a);ng_hex(b,&n,hh,3);ol01_cat(b,&n,t_b);ol01_dec(b,&n,(uint32_t)(uint16_t)sel);
   for(const char *q=t_c;*q;)b[n++]=*q++;ng_hex(b,&n,nm,8);for(const char *q=t_d;*q;)b[n++]=*q++;ng_hex(b,&n,ok?ng_h12(nm):0,3);for(const char *q=t_e;*q&&n<198;)b[n++]=*q++;b[n]=0;
   so_note(b,0,-1,0);ng_bad_room=room;
   show_dialog(base,s,0x4d972420u,0xc6467f2du,0xa8cda6e0u,0,0,0xe1e040aau);   /* PS3's "Unable to join party" */
   LNB_SESS_PARTY(base)[0x1334]=1;   /* party leave request: PS4 0x77dc39 state 6 -> leave (vt+0x38), state 7 */
   return 0;}}
 if((m[0x40+0x32]&4)&&(m[0x40+0x32]&0x20)){static uint8_t once EXT_BSS;   /* v7.109 join */
  if(once!=((uint8_t)room|1)){once=(uint8_t)room|1;static const char t_n[]="join in progress: the host's match takes no late joiner now (game type, rules or too late): staying in the party";so_note(t_n,0,-1,0);}
  return 0;}
 fl_jip=(!be&&((m[0x40+0x32]&4)||(fj_hi.ok&&fj_hi.room==room&&(fj_hi.flags&1))))?1:0;   /* host plays (net state 0x1d, x022): join in progress; v7.300: or its 0x1f0 for this room said so (a party made for this join can carry the mark one block late) */
 if(fl_jip&&u3x_jip2_md_skip(base,m,room)){fl_jip=0;return 0;}   /* v7.254 jip (R13): a JIP v2 leader is joined in its match only by a 0x11b */
 if(fl_jip){static const char t_j[]="join in progress: host playing, joining its room";so_note(t_j,0,-1,0);}
 return 1;}
/* A guest enters a custom game that is already running, once he is in its room and has the host's settings. PS4 kept the steps
 * after this one (net states 0x31 to 0x33) and the host's side. This marks the player as joining late, starts loading the
 * match, allows 30 s (net +0x2c = clock + 9000), shows the waiting page (0x69e10dad) and goes to net state 0x31.
 * v7.252: it waits for the host's settings and player list first (u3x_jip_wait). The net game is found by its name from the
 * member data, as in a normal start. */
JPX static void jip_enter(uintptr_t base){
 u3x_jip_enter(base);}   /* v7.140 C++ */
static void fl_md(LanBe *be,uint8_t *ps);   /* v7.107 jip2 */
/* v7.107 jip2: the late-join slot's net player, as Callback_LateJoin_Host 0x74b6a0 finds it */
JPX static uint8_t *jip_slot_np(uintptr_t base,uint32_t h){return u3x_jip_slot_player(base,h);}   /* r2 S05 C++ (private) */
JPX static uint8_t *jip_party_md(uintptr_t base,const uint8_t *np){   /* the party member with the player's NpId (np+0x5b8): its member data */
 uint8_t *ps=LNB_SESS_PARTY(base);if(!*(uint64_t*)(ps+0x18))return 0;
 for(int i=0;i<10;i++){uint8_t *m=ps+0x680+i*0x120;if(!m[0x25]||*(uint32_t*)(m+0x3c)!=0x40)continue;
  int k=0;while(k<16&&m[k]==np[0x5b8+k]&&m[k])k++;if(k==16||(m[k]==0&&np[0x5b8+k]==0))return m+0x40;}
 return 0;}
/* host: slots in status 1 wait for PS3's ready (+0x5ee / +0x365); status 2 for the joiner's wait state (+0x5ed). One line per
 * change of the reason: 1 no player for the handle, 2 player gone (+0x5e4), 3 joiner not loaded yet, 4 rules say no late join
 * (0x746790), 5 marked ready, 6 waiting for the joiner's wait state */
static uint32_t jip_gone[12] EXT_BSS;   /* v7.109 join: clock at which a slot's member was first missing from the match room */
JPX static void jip_host(uintptr_t base){
 static const char t_w[]="late join slot ",t_r[][60]={""," : no net player for the handle"," : its player left (+0x5e4)",
  " : waiting for the joiner to load (0x33)"," : the game type refuses late join (0x746790)"," : joiner loaded, marked ready (+0x5ee/+0x365)",
  " : synced, waiting for the joiner's wait state"," : its member left the match room: net player dropped",
  " : waiting for the handshake (ConnectionDone)"};   /* v7.253 hs */
 const uint32_t *st=(const uint32_t*)(base+0x1b69530u),*hd=(const uint32_t*)(base+0x1b69560u);
 uint8_t *ms=LNB_SESS_MATCH(base);uint32_t now=*(uint32_t*)(base+0x17b4a90u+0x114);
 int mh=*(uint64_t*)(ms+0x18)&&*(uint32_t*)(ms+0x12e4)==*(uint32_t*)(ms+0x12e8);
 for(int i=0;i<12;i++){uint32_t why=0;
  if(st[i]==1u||st[i]==2u){uint8_t *np=jip_slot_np(base,hd[i]);
   if(np&&!np[0x5e4]&&mh){int in=0;   /* C: the member is gone (308) but its late-join player stayed: the monitor kicked it for ever */
    for(int q=0;q<10&&!in;q++){uint8_t *m=lnb_member(ms,q);if(!m[0x25])continue;int k=0;while(k<16&&m[k]==np[0x5b8+k]&&m[k])k++;if(k==16||m[k]==np[0x5b8+k])in=1;}
    if(in)jip_gone[i]=0;else if(!jip_gone[i])jip_gone[i]=now|1u;else if(now-jip_gone[i]>3*300){np[0x5e4]=1;jip_gone[i]=0;why=7;}}
   if(why){}
   else if(!np)why=1;else if(np[0x5e4])why=2;
   else if(st[i]==2u)why=np[0x5ed]?0:6;
   else if(np[0x5ee]&&np[0x365])why=((int(*)(void*))(base+0x746790u))((void*)(base+0x17cb060u))&0xff?0:4;
   else if(!u3x_hs_may_mark(base,np))why=8;   /* v7.253 hs (R7): a capable joiner is marked by the handshake, not by 0x1f1 / bit 4 */
   else{uint8_t *md=jip_party_md(base,np);int k=0;while(k<16&&jl_name[k]==np[0x5b8+k]&&jl_name[k])k++;
    if((md&&(md[0x32]&0x10))||(jl_name[0]&&(k==16||jl_name[k]==np[0x5b8+k]))){np[0x5ee]=1;np[0x365]=1;jl_name[0]=0;why=5;}   /* PS3 f_288a34: player +1126 */
    else why=3;}}
  else jip_gone[i]=0;
  if(why!=jip_why[i]){jip_why[i]=why;if(why){char b[128];int n=0;ol01_cat(b,&n,t_w);ol01_dec(b,&n,(uint32_t)i);ol01_cat(b,&n,t_r[why]);b[n]=0;so_note(b,0,-1,0);}}}}
/* v7.108 follow: helpers for the room / link diagnostics */
static uint32_t fw_wait_t EXT_BSS,fw_cnt[4] EXT_BSS;static uint8_t fw_wait_on EXT_BSS,fw_last EXT_BSS,fw_seen EXT_BSS;
JPX static uint32_t fw_game_ra(uintptr_t base,uintptr_t ra,uintptr_t fp){   /* first return address in the game text, image-relative; 0 = none */
 for(int d=0;d<10;d++){uintptr_t r=ra-base;if(ra>base&&r>=0x400000u&&r<0x1450000u)return (uint32_t)r;
  if(!fp||(fp&7))break;uintptr_t nf=*(uintptr_t*)fp;ra=((uintptr_t*)fp)[1];if(nf<=fp||nf-fp>0x100000u)break;fp=nf;}
 return 0;}
JPX static void fw_line(const char *a,uint32_t hex,int dig,const char *b,int32_t v){   /* "U3MP online: custom game: <a>0x<hex><b><v>" */
 static const char p[]="custom game: ";char t[180];int n=0;ol01_cat(t,&n,p);ol01_cat(t,&n,a);if(dig)ng_hex(t,&n,hex,dig);if(b)ol01_cat(t,&n,b);if(v>=0)ol01_dec(t,&n,(uint32_t)v);t[n]=0;so_note(t,0,-1,0);}
JPX static const char *fw_sess(uintptr_t base,uint8_t *ss){static const char m[]="match",p[]="party",o[]="other";return ss==LNB_SESS_MATCH(base)?m:ss==LNB_SESS_PARTY(base)?p:o;}
/* the match host's member and the state of our link to it (gt_conn_state: 2 = peer link active, -1 = none) */
JPX static int32_t fw_host_link(uintptr_t base){
 uint8_t *ms=LNB_SESS_MATCH(base);if(!*(uint64_t*)(ms+0x18))return -2;
 uint8_t *h=lnb_find_member(ms,*(uint32_t*)(ms+0x12e8));if(!h)return -3;
 return gt_conn_state(base,*(int32_t*)(h+0x34));}
/* follower at 0x12 (online): 1 = go on (link up, or 20 s passed), 0 = wait */
JPX static int fw_link_gate(uintptr_t base){
 static const char t_w[]="following member: waiting for the peer link to the match host before loading (state ",t_c[]=")",
  t_u[]="following member: peer link to the match host up after (s) ",t_t[]="following member: no peer link to the match host after 20 s, leaving its match room (state ";
 int32_t c=fw_host_link(base);uint32_t now=*(uint32_t*)(base+0x17b4a90u+0x114);
 if(c==2){if(fw_seen!=2){fw_line(t_u,0,0,0,(int32_t)(fw_wait_on?(now-fw_wait_t)/300:0));fw_seen=2;}fw_wait_on=0;return 1;}
 fw_seen=1;if(!fw_wait_on){fw_wait_on=1;fw_wait_t=now;fw_last=0xee;}
 if(now-fw_wait_t>20*300){fw_line(t_t,(uint32_t)c,8,t_c,-1);fw_wait_on=0;   /* v7.110 link: Leave (slot 7); fw_abort follows */
  {uint8_t *ms=LNB_SESS_MATCH(base),*be=*(uint8_t**)(ms+8);if(be&&*(uintptr_t**)be)((int64_t(*)(void*,void*))(*(uintptr_t**)be)[7])(be,ms);}
  return 0;}
 if((uint8_t)c!=fw_last){fw_last=(uint8_t)c;fw_line(t_w,(uint32_t)c,8,t_c,-1);}
 return 0;}
/* v7.305: the service answered the follow's Join with another room (it hands back the player's own old room, alone, when
 * the asked room is gone or the room id was 0), or this PC owns the match room: there is no host to wait for, so the
 * room is left at once (fw_abort follows) instead of after the gate's 20 s. 1 = left. */
JPX static int fw_wrong_room(uintptr_t base){
 static const char t_r[]="following member: the server put us in a room that is not the host's (alone, or another room 0x",
  t_r2[]="), leaving it now instead of waiting 20 s";
 uint8_t *ms=LNB_SESS_MATCH(base);uint64_t room=*(uint64_t*)(ms+0x18);
 if(!room||(room==lnb_followed&&(!*(uint32_t*)(ms+0x12e4)||*(uint32_t*)(ms+0x12e8)!=*(uint32_t*)(ms+0x12e4))))return 0;
 fw_line(t_r,(uint32_t)room,8,t_r2,-1);fw_wait_on=0;fw_seen=1;
 uint8_t *be=*(uint8_t**)(ms+8);if(be&&*(uintptr_t**)be)((int64_t(*)(void*,void*))(*(uintptr_t**)be)[7])(be,ms);
 return 1;}
/* v7.110 link: a follower that was in the host's match room at 0x12 and is not any more (left by the gate, kicked 312, room
 * destroyed 313): idle lobby again. Before, 0x12 went on to 0x11 and the follower started a match of its own. */
JPX static void fw_abort(uintptr_t base){
 static const char t_a[]="following member: not in the host's match room any more (no peer link, or kicked): back to the party lobby";
 fw_line(t_a,0,0,0,-1);fw_seen=0;fw_wait_on=0;fl_jip=0;
 *(uint32_t*)(base+0x1b68810u)=0;*(uint32_t*)(base+0x1b68814u)=*(uint32_t*)(base+0x17b4a90u+0x114);
 u3x_jip2_page_close(base);}   /* v7.301: the wait popup closed, then PAGE_MULTIPLAYER_JOINING left by back (was: one back, which with the popup up closed only the popup, and nothing on a page alone in the stack) */
/* the connection monitor's member drops (counters set right after its gt_kick calls, region A) */
JPX static void fw_monitor_log(void){
 static const char t_m[]="host connection monitor: member dropped, its connection entry is gone or flagged (f_286a7c), total ",
  t_p[]="host connection monitor: player link timed out (20 s, f_287238), kicks ",t_g[]="connection monitor: the main player's link failed (+0x5e4), total ",
  t_f[]="connection monitor: player link flagged lost (guest side), total ";
 static const uint8_t ix[4]={121,124,122,125};const char *tx[4]={t_m,t_p,t_g,t_f};
 for(int i=0;i<4;i++){uint32_t v=X.eb[ix[i]];if(v!=fw_cnt[i]){fw_cnt[i]=v;if(v>3&&v%1800u)continue;fw_line(tx[i],0,0,0,(int32_t)v);}}}   /* v7.109: 1, 2, 3, then every 1800th */
/* v7.109 join: in the friend's party, the friend plays a Custom Game (0x1f0 bit 0) and the member-data follow has not started
 * 3 s after the party join: follow from the join info, the same steps as lnb_follow_tick's follow (state 0xb -> 0xf -> 0x12,
 * then the link gate and the late-join entry). */
JPX static void fj_dir_tick(uintptr_t base,ProfileState *s){
 static const char t_n[]="join in progress: the friend's match takes no late joiner now (0x1f0): staying in its party",
  t_g[]="join in progress: following from the join info (member data did not start it), joining the match room (304)";
 if(!fj_dir_t)return;
 uint8_t *ps=LNB_SESS_PARTY(base);int32_t now=*(int32_t*)(base+0x17b4a90u+0x114);
 if(!*(uint64_t*)(ps+0x18)||!fj_hi.room||lnb_followed==fj_hi.room||fj_hi.room==ng_bad_room||jip_on){fj_dir_t=0;return;}
 if(now-fj_dir_t<3*300)return;
 if(u3x_jip2_info_skip(base,fj_from)){fj_dir_t=0;return;}   /* v7.254 jip (R13): a JIP v2 leader: only a 0x11b starts a late join */
 if(!(fj_hi.flags&2)){fj_dir_t=0;so_note(t_n,0,-1,0);return;}
 if(*(uint32_t*)(base+0x1b68810u)!=0u||!s)return;   /* only from the idle lobby */
 fj_dir_t=0;
 {int32_t li=u3x_ng_follow_sel(base,ol01_print,s,fj_hi.sel,fj_hi.name,~0u);   /* the net game guard of fl_decide, from the info; v7.227: by name, our order */
  if(li<0){static const char t_a[]="custom game: host's net game not in ours (update the import)";
   so_note(t_a,0,-1,0);ng_bad_room=fj_hi.room;show_dialog(base,s,0x4d972420u,0xc6467f2du,0xa8cda6e0u,0,0,0xe1e040aau);ps[0x1334]=1;return;}
  fj_hi.sel=(int16_t)li;}
 {uint32_t *mode=(uint32_t*)(base+0x17d603cu);if(*mode!=2){lnb_guest_saved=*mode;lnb_guest_mode=1;*mode=2;}}   /* x019 */
 *(int16_t*)(base+0x17d167cu)=fj_hi.sel;   /* x013: the host's net game */
 lnb_followed=fj_hi.room;lnb_at_start=0;lnb_guest_wait=0;lnb_resync_done=0;fl_jip=1;mm_bg=0;
 cg_t0=(uint32_t)now;if(!cg_t0)cg_t0=1;so_note(t_g,0,-1,0);
 start_prepare(base,s);
 clear(lnb_target,sizeof(lnb_target));*(uint64_t*)lnb_target=fj_hi.room;copy(lnb_target+8,fj_from,0x14);
 uint8_t *net=(uint8_t*)(base+0x17d5c58u);copy(net+0x78,lnb_target,0x2c);
 *(uintptr_t*)(base+0x1b69050u)=(uintptr_t)lnb_target;*(int32_t*)(base+0x17d6420u+0x1334)=-1;
 *(uint32_t*)(base+0x1b68810u)=0xb;*(uint32_t*)(base+0x1b68814u)=(uint32_t)now;
 u3x_page_push(base,s,0x1af4bdd2u);}   /* PAGE_MULTIPLAYER_JOINING; v7.301: pushed over the current page, not alone */
/* both PCs: g_lateJoinStatus (0x1b69530, 12 slots: host per joiner 1 -> 2 -> 0; joiner slot 0 = 6) and the late joiner's net states */
JPX static void jip_tick(uintptr_t base){
 static const char t_s[]="late join slot ",t_s2[]=" status ",t_s3[]=" -> ",t_n[]="late joiner: net state 0x",
  t_d[]="late joiner: playing",t_x[]="late joiner: left at net state 0x";
 const uint32_t *st=(const uint32_t*)(base+0x1b69530u);
 for(int i=0;i<12;i++)if(st[i]!=jip_st[i]){char b[128];int n=0;ol01_cat(b,&n,t_s);ol01_dec(b,&n,(uint32_t)i);ol01_cat(b,&n,t_s2);ol01_dec(b,&n,jip_st[i]);
  ol01_cat(b,&n,t_s3);ol01_dec(b,&n,st[i]);b[n]=0;so_note(b,0,-1,0);jip_st[i]=st[i];}
 jip_host(base);   /* v7.107 jip2 */
 fw_monitor_log();   /* v7.108 follow */
 u3x_jip_order_host(base);u3x_jip_order_joiner(base);   /* v7.235 #90: PS3's late-join order */
 if(!jip_on){jip_loaded=0;return;}
 uint32_t ns=*(uint32_t*)(base+0x1b68810u);if(ns==jip_ns)return;jip_ns=ns;
 if(ns==0x33&&!jip_loaded){static const char t_l[]="late joiner: loaded, telling the host (member data +0x32 bit 4)";   /* v7.107 jip2 */
  jip_loaded=1;so_note(t_l,0,-1,0);uint8_t *ps=LNB_SESS_PARTY(base);if(*(uint64_t*)(ps+0x18))fl_md(0,ps);
  }   /* v7.252: the 0x1f1 goes out right after the room join (u3x_jip_wait), never after loading */
 if(ns==0x1d){so_note(t_d,0,-1,0);jip_on=0;jip_loaded=0;u3x_jip_plays(base,fj_hi.ok);return;}   /* v7.235 #90 */
 int still=(ns>=0x31&&ns<=0x33)||(ns>=0x2c&&ns<=0x30)||ns==0x1b||ns==0x1c;
 char b[128];int n=0;ol01_cat(b,&n,still?t_n:t_x);n-=2;ng_hex(b,&n,ns,2);
 if(!still){static const char t_p[]=" (NGM +0x370 ",t_y[]="yes",t_o[]="no",t_h[]=", +0x380 ",t_e[]=")";   /* v7.107 jip2 */
  uint8_t *mg=(uint8_t*)(base+0x17cb060u);ol01_cat(b,&n,t_p);ol01_cat(b,&n,*(uint8_t**)(mg+0x370)?t_y:t_o);ol01_cat(b,&n,t_h);
  ol01_cat(b,&n,*(uint8_t**)(mg+0x380)?t_y:t_o);ol01_cat(b,&n,t_e);}
 b[n]=0;so_note(b,0,-1,0);
 if(!still){jip_on=0;jip_loaded=0;}}
static void fl_md(LanBe *be,uint8_t *ps);   /* v7.87 rf21 */
EXT static void lnb_follow_tick(LanBe *be,uintptr_t base,ProfileState *s){   /* v7.87 rf21: be 0 = online; v7.104 jip: EXT (region A room) */
uint8_t *ps=LNB_SESS_PARTY(base);
 /* x025 (removed, see x028 in scratch/coop-voice2): per player of the first two: pos np+0..8, +0x18 handle id, +0x430 life, +0x5ed, +0x5f9, +0xe1, +0x5e4, object +0x790, object +0x7c, 0x1e4; [254] local np */
 {uint8_t *mg=(uint8_t*)(base+0x17cb060u);/* x025 removed (x028, scratch/coop-voice2) */
  for(int i=0;i<2;i++){uint8_t *np=mg+0x390+(size_t)i*0x9c0;uint32_t *o=&X.ec[216+i*6];o[0]=*(uint32_t*)(np+0x39c);o[1]=*(uint32_t*)(np+0x3a0);o[2]=*(uint32_t*)(np+0x3a8);o[3]=*(uint32_t*)(np+0x7c0);o[4]=np[0x770]|(uint32_t)np[0x420]<<8|(uint32_t)np[0x430]<<16;o[5]=*(uint32_t*)(np+0x3b4);}   /* x027 diagnostic: respawn fields */
  X.ec[254]=(uint32_t)(uintptr_t)*(uint8_t**)(mg+0x370);}
 if(lnb_guest_mode&&!*(uint64_t*)(ps+0x18)){*(uint32_t*)(base+0x17d603cu)=lnb_guest_saved;lnb_guest_mode=0;}   /* x019 */
 if(lnb_adv_rx&&!*(uint64_t*)(ps+0x18)&&active_page(base)==0x53cbb5f2u){lnb_adv_rx=0;adv()->sel1=0;}   /* x048: left the party, drop the host's rules */
 if(!be&&u3x_xp_member_tick(base,lnb_followed,ol01_print)&&lnb_followed){fw_abort(base);return;}   /* v7.245 xp: a PS3 leader's party messages, its room mark; 0x10e {0} leaves */
 if(!s||!*(uint64_t*)(ps+0x18))return;
 uint32_t host=*(uint32_t*)(ps+0x12e8);
 if(*(uint32_t*)(ps+0x12e4)==host){int16_t sel=*(int16_t*)(base+0x17d167cu);   /* x013: resend when the host changes map or mode */
  uint8_t cm=*(uint32_t*)(base+0x17d603cu)==2;if((!lnb_sel_valid||sel!=lnb_sent_sel||cm!=lnb_sent_mode)&&*(uint32_t*)(ps+0x12f0)==0x40){lnb_sent_mode=cm;lnb_sent_sel=sel;lnb_sel_valid=1;fl_md(be,ps);X.room[27]++;}
  {AdvRules *a=adv();int bi=(be?lnb_bind_of(be,ps):-1);   /* x048: on change, and periodically for late joiners */
   if(cm&&bi>=0&&a->sel1==(uint32_t)(sel+1)&&!(X.fsw[0]&1)){
    uint8_t o[0x20];clear(o,0x20);*(uint32_t*)o=0xd2;*(uint64_t*)(o+8)=*(uint64_t*)(ps+0x18);
    *(uint32_t*)(o+0x10)=a->respawn;*(uint32_t*)(o+0x14)=a->health;*(uint32_t*)(o+0x18)=a->weapon;o[0x1c]=a->f1;o[0x1d]=a->f2;*(int16_t*)(o+0x1e)=sel;
    int ch=0;for(int q=0;q<0x10;q++)if(lnb_adv_last[q]!=o[0x10+q]){lnb_adv_last[q]=o[0x10+q];ch=1;}
    if(ch||((++lnb_adv_t&63)==0))lnb_send(&be->b[bi].cli,o,0x20,1);}}
  if(lnb_elim_tx){int bi=(be?lnb_bind_of(be,ps):-1);lnb_elim_tx=0;if(bi>=0){uint8_t o[0x10];clear(o,0x10);*(uint32_t*)o=0xd3;*(uint64_t*)(o+8)=*(uint64_t*)(ps+0x18);lnb_send(&be->b[bi].cli,o,0x10,1);}}   /* x052 */
  /* x016: 0x28 -> 0x11 is unconditional and 0x11 creates the players once, so a guest that joins the match room after it is left out and the
   * host starts alone. Park the host in the idle state 0x12 until the party is in the room (at most 10 s). */
  {int pk=u3x_start_park(base);if(pk>0)return;   /* v7.253 start (A5 R3 / R9): PS3's 0xb and SERVER_LOBBY waits, straggler kick; -1 = v7.252 path */
  if(pk<0){uint32_t ns=*(uint32_t*)(base+0x1b68810u),now=*(uint32_t*)(base+0x17b4a90u+0x114);
   if(ns==0x28||ns==0x11||(ns==0x12&&lnb_host_hold)){uint8_t *ms=LNB_SESS_MATCH(base);int np=0,nm=0;
    for(int i=0;i<10;i++){if(lnb_member(ps,i)[0x25])np++;if(lnb_member(ms,i)[0x25])nm++;}
    if(!lnb_host_hold&&nm<np&&lnb_match_room&&lnb_hold_room!=lnb_match_room&&!*(uintptr_t*)(base+0x17cb060u+0x380)){lnb_host_hold=1;lnb_hold_t=now;*(uint32_t*)(base+0x1b68810u)=0x12;X.room[24]++;return;}
    if(lnb_host_hold&&ns==0x12&&(nm>=np||now-lnb_hold_t>3000)){*(uint32_t*)(base+0x1b68810u)=0x11;*(uint32_t*)(base+0x1b68814u)=now;lnb_host_hold=0;lnb_hold_room=lnb_match_room;X.room[16]=(uint32_t)(nm|np<<8);X.room[17]++;return;}
    if(lnb_host_hold)return;}}}
  /* x014: PS3's ready event (f_2d0024 -> f_288a34, player +1126) is gone from PS4, so host state 0x2c would wait for ever. Once every guest
   * says it is at the start, mark the remote players ready: 0x2c then sends the player list event (0x6b16b0) that creates the guest's players. */
  if(*(uint32_t*)(base+0x1b68810u)==0x2c&&lnb_match_room&&!u3x_start_on(base)){int all=1;   /* v7.253 start (A5 R4): on the PS3 path 0x2c waits for the real flags */
   static uint32_t t2c EXT_BSS;uint32_t nw=*(uint32_t*)(base+0x17b4a90u+0x114);if(!t2c)t2c=nw?nw:1;   /* v7.87 rf21 */
   for(int i=0;i<10;i++){uint8_t *m=lnb_member(ps,i);if(m[0x25]&&*(uint32_t*)(m+0x2c)!=host&&m[0x40+0x33]!=((uint8_t)lnb_match_room|1)){
     if(!be){uint8_t *ms2=LNB_SESS_MATCH(base);int in=0;for(int q=0;q<10;q++){uint8_t *mm=lnb_member(ms2,q);if(mm[0x25]&&!lnb_strcmp((const char*)mm,(const char*)m))in=1;}if(!in)continue;
      if(u3x_xp_member_ps3(m)){u3x_xp_ready_note(base,ol01_print,(uint32_t)i,m);continue;}}   /* v7.245 xp: a PS3 member sets no helper mark (its ReadyToStart event is the game's) */
     all=0;}}
   if(!be&&!all&&nw-t2c>3000){all=1;static const char t_o[]="host at 0x2c: a party member never said it was at the start; going on after 10 s";cg_log(t_o,-1);}
   if(all)t2c=0;
   if(all){lnb_np_ready(base);X.room[30]++;}}
  {uint8_t pl=*(uint32_t*)(base+0x1b68810u)==0x1d;if(pl!=lnb_host_playing&&*(uint32_t*)(ps+0x12f0)==0x40){lnb_host_playing=pl;fl_md(be,ps);X.room[18]++;}}   /* x022 */
  /* x015: 0x2d clears the start-load flag +0x1338 and the settings event 0x71c780 that raises it again is sent by the host only before 0x2d (v7.252: PS4 does send it, from 0x2c and EstablishConnection; only the match leader may, SPEC-rules-and-looks), so a guest's 0x30
   * would wait for ever. The host says through member data +0x33 that it has reached 0x30. */
  {int at=*(uint32_t*)(base+0x1b68810u)==0x30&&!u3x_start_on(base);if(at){lnb_np_ready(base);   /* v7.253 start (A5 R5 / R7): no marks, no start byte on the PS3 path */
    /* x021: the start time 0x6ab290 must reach a guest after it entered its wait state, whose Enter 0x67ce50 clears +0x1ad and reports +0x5ed.
     * Pass the host's WaitReady 0x67ee80 only then; the guest says so through member data +0x32 bit 1. */
    uint8_t *mg=(uint8_t*)(base+0x17cb060u);
    (void)mg;}   /* x017: EstablishConnection's Enter clears +0x5ee and its Update aborts after 30 s without it; 0x2f already synced the load */
   if(at!=lnb_at_start&&*(uint32_t*)(ps+0x12f0)==0x40){lnb_at_start=(uint8_t)at;fl_md(be,ps);X.room[23]++;}}
  return;}
 /* x013: PS4 has no guest branch after the join (0x12 is never left: PS3's start message and the settings event 0x71c780 are gone) [v7.252: wrong about the settings event: PS4 still sends it from the leader; non-leaders are kept from sending it], so a
  * followed guest takes the host's own path to load the map, but only after the host's player list event (0x712010) has made its players:
  * without them 0x6a7bf0 reads a null host player (x014). */
 if(u3x_follow_over(base,lnb_followed,jip_on,be?0:ol01_print)){lnb_followed=0;fl_jip=0;}   /* v7.250 C++: a left match can be followed again */
 if(lnb_followed&&*(uint32_t*)(base+0x1b68810u)==0x2c&&!u3x_start_on(base))lnb_np_ready(base);
 /* x028 (resync once the host plays) removed in v7.252: no clock step during play (SPEC-remote-timing 3.1); the guest syncs again at the ready gate instead (u3x_sync_gate) */
 if(lnb_followed&&*(uint32_t*)(base+0x1b68810u)==0x30){uint8_t *ms=LNB_SESS_MATCH(base);
  if(u3x_start_on(base))return;   /* v7.253 start (A5 R5 / R7 / R8): the member leaves 0x30 on the owner's settings event #2 only */
  lnb_np_ready(base);   /* x015, x017 */
  {uint8_t *self=*(uint8_t**)(base+0x17cb060u+0x370);if(!lnb_guest_wait&&self&&self[0x5ed]){lnb_guest_wait=1;fl_md(be,ps);X.room[19]++;}}   /* x021 */
  for(int i=0;i<10;i++){uint8_t *m=lnb_member(ps,i);if(!m[0x25]||*(uint32_t*)(m+0x2c)!=host)continue;
   if(m[0x40+0x33]==((uint8_t)lnb_followed|1)&&!ms[0x1338]&&u3x_sync_gate(base,m)){ms[0x1338]=1;X.room[22]++;}   /* v7.252: held until the guest synced after the host zeroed its net time */
   }
  return;}
 if(*(uint32_t*)(base+0x1b68810u)!=0x12)fw_seen=0;   /* v7.110 link */
 if(!be&&fw_seen&&lnb_followed&&!*(uint64_t*)(LNB_SESS_MATCH(base)+0x18)){fw_abort(base);return;}
 if(!be&&lnb_followed&&*(uint32_t*)(base+0x1b68810u)==0x12&&fw_wrong_room(base))return;   /* v7.305 */
 if(fl_jip&&!be&&lnb_followed&&*(uint32_t*)(base+0x1b68810u)==0x12&&u3x_jip_wait(base,lnb_followed,0,ol01_print)>=0)return;   /* v7.252: the late join waits for the host LoadLevel */
 if(!be&&lnb_followed&&*(uint32_t*)(base+0x1b68810u)==0x12&&*(uint64_t*)(LNB_SESS_MATCH(base)+0x18)&&!fw_link_gate(base))return;   /* v7.108 follow */
 if(fl_jip&&!be&&lnb_followed&&*(uint32_t*)(base+0x1b68810u)==0x12&&*(uint64_t*)(LNB_SESS_MATCH(base)+0x18)){u3x_jip_wait(base,lnb_followed,1,ol01_print);return;}   /* v7.104 jip; v7.252: PS3 order (info + 0x1f1 now, the late join after the LoadLevel) */
 if(lnb_followed&&*(uint32_t*)(base+0x1b68810u)==0x12){
  if(!be&&u3x_start_member_lobby(base))return;   /* v7.253 start (A5 R1): a member stays a guest; the owner's settings event #1 moves it to 0x2d */
  if(!lnb_at_start){lnb_at_start=1;fl_md(be,ps);X.room[31]++;}
  if(be&&!*(uintptr_t*)(base+0x17cb060u+0x380))return;   /* v7.87 rf21: online slot 11 makes the players at 0x11 */
  if(!be){static const char t_g[]="following member: in the host's room, starting (0x12 -> 0x11)";cg_log(t_g,-1);u3x_ng_match_log(base,s);}   /* v7.232 #92 */
  uint8_t *ms=LNB_SESS_MATCH(base);ms[0x1338]=1;u3x_ng_select(base,s);   /* v7.252: the game selection (record defaults), not a bare index write */
 
  *(uint32_t*)(base+0x1b68810u)=0x11;*(uint32_t*)(base+0x1b68814u)=*(uint32_t*)(base+0x17b4a90u+0x114);X.room[28]++;return;}
 for(int i=0;i<10;i++){uint8_t *m=lnb_member(ps,i);if(!m[0x25]||*(uint32_t*)(m+0x2c)!=host||*(uint32_t*)(m+0x3c)!=0x40)continue;
  if(m[0x40+0x32]&1){int32_t li=u3x_ng_follow_sel(base,0,s,*(int16_t*)(m+0x40+0x30),u3x_ng_host_name(m+0x40),u3x_ng_host_hash(m+0x40));   /* x013; v7.227: by name; v7.228: hash; v7.232 #92: whole name */
   if(li>=0&&*(int16_t*)(base+0x17d167cu)!=(int16_t)li){*(int16_t*)(base+0x17d167cu)=(int16_t)li;X.room[29]++;}}   /* v7.232 #92: never the host's index for a net game we lack (fl_decide refuses it) */
  /* x019: the party list's colours (op 20) and the map card need custom-game mode 2, which only the host's menu sets */
  {uint32_t *mode=(uint32_t*)(base+0x17d603cu);if(m[0x40+0x32]&1){if(*mode!=2){lnb_guest_saved=*mode;lnb_guest_mode=1;*mode=2;}}else if(lnb_guest_mode){*mode=lnb_guest_saved;lnb_guest_mode=0;}}
  uint64_t room=*(uint64_t*)(m+0x40+0x34);X.room[25]=(uint32_t)room;
  if(!be)room=u3x_start_room(base,m+0x40,room);   /* v7.253 start (A5 R9): after the leader's 0x102 the room comes with its 0x10e {1} */
  if(!room||room==lnb_followed)return;
  uint32_t pg=active_page(base);int bg=0;
  if(pg!=0xb99a3235u&&pg!=0x53cbb5f2u){   /* x096: join under the open page, as PS3 runs states page-independently */
   uint8_t *mm=(uint8_t*)(base+0x17bd080u);int32_t dp=*(int32_t*)(mm+0xdb0);int inlobby=0;
   for(int q=0;q<=dp&&q<160;q++){uint8_t *sp=*(uint8_t**)(mm+0x8b0+(int64_t)q*8);
    if(sp&&(*(uint32_t*)(sp+0x10)==0xb99a3235u||*(uint32_t*)(sp+0x10)==0x53cbb5f2u))inlobby=1;}
   if(!pg||!inlobby||*(uint32_t*)(base+0x17d1868u)==2)return;
   bg=1;}
  mm_bg=(uint8_t)bg;
  if(!fl_decide(be,base,s,m,room))return;   /* v7.104 jip: net game guard, join in progress */
  lnb_followed=room;lnb_at_start=0;lnb_guest_wait=0;lnb_resync_done=0;X.room[26]++;
  if(!be)u3x_start_joining(base,room);   /* v7.253 start (A5 R9) */
  if(!be){static const char t_f[]="following member: the host's match room seen in its member data, joining (304), in background ";cg_log(t_f,bg);
   cg_t0=*(uint32_t*)(base+0x17b4a90u+0x114);if(!cg_t0)cg_t0=1;}   /* v7.87 rf21 */
  start_prepare(base,s);
  clear(lnb_target,sizeof(lnb_target));*(uint64_t*)lnb_target=room;copy(lnb_target+8,m,0x24);
  uint8_t *net=(uint8_t*)(base+0x17d5c58u);copy(net+0x78,lnb_target,0x2c);
  *(uintptr_t*)(base+0x1b69050u)=(uintptr_t)lnb_target;*(int32_t*)(base+0x17d6420u+0x1334)=-1;
  /* JOINING handler 0x6a6900: state 0xb calls the backend Join (+0x30) with net +0x78, then 0xf waits for the result. 0x13 is not a join state. */
  *(uint32_t*)(base+0x1b68810u)=0xb;*(uint32_t*)(base+0x1b68814u)=*(uint32_t*)(base+0x17b4a90u+0x114);
  if(!bg)u3x_page_push(base,s,0x1af4bdd2u);   /* PAGE_MULTIPLAYER_JOINING; v7.301: pushed over the current page, not alone */
  return;}}
/* v7.207 C++: the class slots 1..14, the solo room, the constructor and the vtable fill are u3x_lnb_* in u3x_fixes.cpp
 * (slot 0, Open, stays here; the vtable points straight at the C++ slots) */
EXT __attribute__((used)) static int64_t lnb_s2(LanBe *be){return u3x_lnb_s2(be);}   /* f_3818d0 Shutdown */
EXT __attribute__((used)) static int64_t lnb_s12(LanBe *be,uint8_t *ss,const uint8_t *data,uint32_t len){return u3x_lnb_s12(be,ss,data,len);}   /* f_3827ec MemberData */
/* PS3 NetInit worker, LAN branch (1.19 0x2971f8..0x297440), at the helper's NetInit point (after its Session Init of
 * g_matchSession, which is PS3's f_37ef48(<PS3 match session>)). */
EXT static void lnb_netinit(uintptr_t base,ProfileState *s){
 u3x_split_lan_netinit(base,s);}
/* The LAN pieces of PS3 NetUpdate f_292b98, from the per-frame tick like PS3's frame loop (0x3ffa0, net +5 set). */
EXT static void lnb_tick(uintptr_t base,ProfileState *s){
 u3x_lan_tick(base,s);}   /* v7.171 C++ */
/* Find a Party (PS3 catch-all 0x2902e8 case 0x52f3d9f6, 0x290af4): LAN object vt+0x14 Search (and the NP one, absent), then
 * PAGE_LAN_PARTIES. The PS3 LAN parties page code that searched again is not in either binary; U3MP_LAN_REFRESH (default on,
 * =0 sets eb[0] bit2) searches again every 5 s while that page is shown (PS3's only Search timer, f_298e5c 0x299d48, is 5 s). */
EXT static void lnb_find_party(uintptr_t base){u3x_lan_find_party(base);}   /* v7.171 C++ */
EXT static void lnb_refresh(uintptr_t base){
 u3x_lan_refresh(base);}   /* v7.171 C++ */
/* After the per-Start-Game Session Init (start_prepare, U3MP_START_RESET) cleared g_matchSession +8: the backend again, as
 * f_37efe0 left it at NetInit (the binding still names the session). */
EXT static void lnb_reattach(uintptr_t base){u3x_lan_reattach(base);}   /* v7.171 C++ */
/* Party size f_3757c8 (1.10; 1.19 inline in f_292e3c) on the party session 0x17dc298. */
EXT static int lnb_party_size(uintptr_t base){return u3x_lan_party_size(base);}   /* v7.171 C++ */
/* LIST_PLAYERS rows after the local one: the party session's other members (interim view, was the v4.98 room). */
EXT static const char *lnb_row_name(uintptr_t base,int row){return u3x_lan_row_name(base,row);}   /* v7.171 C++ */
EXT static int lnb_rows(uintptr_t base){return u3x_lan_rows(base);}   /* v7.171 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b010 ===== */
/* ===== b012: the packets of a match, and the net time all players share =====
 * PS4 can fill and read the packets of a match but has nothing that sends, receives or repeats them. This does.
 * Sockets: UDP 3233 for the match (multiplayer does not start without it: error 0xa0f86214), and UDP 3232, whose packets are
 * read and dropped. Both close when multiplayer ends.
 * A packet starts with its kind: 0 match data, 2 "what time is it?", 3 the answer, 4 ping, 5 its answer.
 * Every connection: data every 0.05 s when there is something to send, at the latest after 2 s; a ping every 10 s; unreliable
 * events that are too old are dropped.
 * Match data starts with a flag, an 11-bit number, the 10-bit number last received and 32 bits for the ones before it. From
 * that each side learns which of its packets arrived (at most 31 are on the way) and what has to be sent again.
 * Fields of a connection's packet object: +8 number sent, +0xc received, +0x14 the 32 bits, +0x18 last confirmed, +0x1c words
 * per number, +0xa0 tag, +0xa4 / +0xa8 time of the last send / receive, +0xac / +0xb0 lost / confirmed, +0xb4 / +0xb8 bytes
 * out / in, +0x100 / +0x108 list of sent packets (+0 tag, +4 number, +8 next, +0x10 events), event queues +0x110
 * (reliable), +0x120 (unreliable), +0x138 (received), +0x164 time for the next empty packet. Its functions on PS4: vtable
 * 0x16d2e90 (new record, read, write, confirmed, lost).
 * Net time: a guest asks the host for the time until it has 8 answers; the four quickest give the difference between the two
 * clocks. It starts again with every search and every join (kinds 75 and 76).
 * Each frame the net clock (*0x17c3580) moves on by the frame's time in 1/300 s, times the speed of a film (0x16e716c); only
 * whole steps count, the rest waits in 0x17c3574. It stands still while 0x17c3571 is set (0x17c3572 stops it from the next
 * frame on). The clock's own rate (+4) is set to 0, so the engine does not move it a second time; that 0 counts as rate 1.0.
 * U3MP_NET_CLOCK=0 uses the helper's own clock. U3MP_NET_TIME=0 (eb[0] bit 3) lets the clock run free and asks nobody.
 * Not here: voice (the packet says "no voice"), checks of the online link, and the game's tests with artificial packet loss.
 * Both ends run this code; the bits are PS4's own stream (u32 words, highest bit first, whole words). All buffers are fixed.
 * Diagnostics eb[96..127]: [96] sockets open (bit 0 3233, bit 1 3232), [97] last open error, [98] packets in, [99] packets
 *   out, [100] data packets in, [101] data packets out, [102] game reads (new data), [103] records confirmed, [104] records
 *   lost, [105] pings sent, [106] answers, [107] time questions answered, [108] time samples, [109] net times found, [110]
 *   last difference, [111] dropped packets (no entry or bad kind), [112] 3232 packets dropped, [113] frames, [114] net-time
 *   frames, [115] net times started again, [116] old events dropped, [117] last receive size, [118] window full, [119] bytes
 *   out. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define GT_NOW_TICKS(base) (*(int32_t*)(*(uint8_t**)((base)+0x1b24b98u)+0x114))   /* PS3 *(0x12fd4c8)+0xf8 = 0x11dfea8 */
#define GT_FREE(base,p) ((void(*)(void*,const char*,int,const char*))((base)+0xda0dc0u))((p),gt_unknown,0,gt_unknown)
typedef struct { uint32_t *w; uint32_t pos,max,x,pad; } GtBits;           /* PS4 bit stream (0x18) */
typedef struct { int32_t fd; uint32_t open,bytes_out,bytes_in; } GtSock;  /* PS3 game socket (0x122b7ac): fd +0, NP flag +4 */
typedef struct { float ping_at,data_at,keep_at; int32_t rtt; } GtTimers;  /* PS3 entry +0x170 / +0x17c / +0x178 / +0x174 */
typedef struct { int32_t a,b,half,delta; } GtSample;                       /* PS3 0x122c1b0 + i*16 */
static GtSock gt_sock[2] EXT_BSS;
static GtTimers gt_tm[32] EXT_BSS;
/* v7.90 rf24: what the net code is doing (read by the freeze watch on the RPCN thread) */
static volatile uint32_t bc_frames EXT_BSS,bc_where EXT_BSS,bc_type EXT_BSS,bc_ns EXT_BSS,bc_reads EXT_BSS;
static GtSample gt_smp[8] EXT_BSS;
static int32_t gt_nsmp EXT_BSS;            /* PS3 0x122c230 */
static float gt_next_req EXT_BSS;          /* PS3 0x122c234 */
static uint32_t gt_rng EXT_BSS;
static const char gt_unknown[]="UNKNOWN";
RPI float gt_now_s(uintptr_t base){return (float)GT_NOW_TICKS(base)*kf(0x3b5a740eu);}   /* ticks x 1/300 */
static int32_t gt_open1(GtSock *g,uint32_t port){return u3x_gt_socket_open(g,port);}   /* r2 G11 */
static int32_t gt_recvfrom(GtSock *g,void *b,uint32_t n,uint32_t *ip,uint32_t *port){return u3x_gt_recvfrom(g,b,n,ip,port);}   /* r2 G11 */
static int32_t gt_sendto(GtSock *g,const void *b,uint32_t n,uint32_t ip,uint32_t port){return u3x_gt_sendto(g,b,n,ip,port);}   /* r2 G11 */
static void gt_close1(GtSock *g){if(g->fd>0&&X.net[NETF_CLOSE])((int32_t(*)(int))X.net[NETF_CLOSE])(g->fd);g->fd=0;g->open=0;}
EXT static int32_t gt_open(uintptr_t base){return u3x_gt_open(base);}   /* r2 G11 */
EXT static void gt_close(uintptr_t base){(void)base;if(pl_close_fn)pl_close_fn();gt_close1(&gt_sock[0]);gt_close1(&gt_sock[1]);X.eb[96]=0;}   /* pl01 */
static void gt_entry_reset(uint8_t *e){u3x_gt_entry_reset(e);}   /* r2 G11 */
/* f_280d28: time sync restarts (next request 0, no samples). */
EXT static void gt_sync_reset(void){gt_next_req=0;gt_nsmp=0;X.eb[115]++;}
/* ---- connection base on the PS4 sub-object (entry +0x40) ---- */
static int64_t gt_vt(void *sub,int slot,void *a,void *b){return u3x_gt_vcall(sub,slot,a,b);}   /* v7.180 C++ */
RPI void gt_stamp(uintptr_t base,uint8_t *sub,int off){*(float*)(sub+off)=gt_now_s(base);}
static void gt_header(uint8_t *sub,GtBits *b,uint32_t flag){                                    /* f_947ca4 */
 u3x_gt_header(sub,b,flag);}   /* v7.180 C++ */
static int gt_base_header(uintptr_t base,uint8_t *sub,GtBits *b){                                 /* f_947a14 */
 return u3x_gt_base_header(base,sub,b);}   /* v7.180 C++ */
static int32_t gt_net_time(uintptr_t base){return u3x_net_clock(base);}   /* v7.165 C++ */
static int32_t rs_host_t EXT_BSS,rs_used EXT_BSS;static uint8_t rs_pend EXT_BSS;   /* v7.91 rf25 */
/* v7.91 rf25: kind 236, value stub at 0x6d85b4 (round start event Execute 0x6d8480 -> call 0x739070(mgr, round, &start, 0));
 * r = saved registers [r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax]: rdx = &start (net ticks of the host). Always 0 (the call runs). */
EXT static int gt_round_start(uintptr_t base,uint64_t *r){
 return u3x_round_start(base,r);}   /* v7.165 C++ */
RPI void gt_sync_request(uintptr_t base){u3x_gt_sync_request(base);}   /* r2 G11 */
/* v7.112 (C++): event diagnostic, u3x_fixes.cpp */
__attribute__((visibility("hidden"))) void u3x_ev_scan(uintptr_t b,uint32_t peer,int32_t id,const uint8_t *sub,uint32_t queue,uint32_t frame,void (*log)(uintptr_t,const char*));
/* ===== RPCN x005: front-end L2 "RPCN" settings (DNS, account) and server check =====
 * Stock U3 1.19 on RPCS3 reaches its custom services by DNS: u3.final.prod.s3.amazonaws.com resolves to the community server,
 * which serves TCP 6300 / 6301 / 6303 and HTTP. This step stores the settings and proves the first two links from inside the game;
 * the RPCN ticket and the 6300 client come next. Settings: /data/u3-rpcn.cfg, plain text "key=value" lines, never in shared files.
 * Driven from prompt_value kind 48 (drawn every frame on the front-end prompt pages). L2 = pad bit 0x100.
 * Diagnostics X.room[]: [8] check state, [9] resolved IPv4, [10] L2 presses, [11] last pad word, [12] last socket result. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
enum{RP_DNS,RP_ID,RP_PASS,RP_TOKEN,RP_FIELDS};
static char rp_val[RP_FIELDS][72] EXT_BSS;
static uint16_t rp_buf[64] EXT_BSS,rp_title[48] EXT_BSS;
static char rp_ptxt[64] EXT_BSS;
static uint32_t rp_loaded EXT_BSS,rp_field EXT_BSS,rp_st EXT_BSS;
static uint32_t rp_try EXT_BSS;   /* v7.73 rf08: DNS query tries of the running check */
static void so_note(const char *a,const char *nm,int32_t v,const char *b);
static int32_t rp_fd EXT_BSS,rp_deadline EXT_BSS;
static const char rp_path[]=PLAT_DATA_DIR "/u3-rpcn.cfg",rp_host[]="u3.final.prod.s3.amazonaws.com";
/* v7.118: the session hello's 16-byte start value is in no release. The launcher reads it from the player's own PS3 1.19
 * EBOOT.elf and writes it (32 hex digits) to /data/u3-session.key; rp_load reads that file once. */
static const char sk_path[]=PLAT_DATA_DIR "/u3-session.key";
static uint8_t sm_keyb[16] EXT_BSS,sm_keyok EXT_BSS;
/* v7.244: the import's PS3-only values (u3mp/patcher/importer/ps3values.cpp; the launcher copies the file to /data), read by
 * u3h_ps3_values_read ("values of the PS3 game" at the end of this file) */
static const char pv_path[]=PLAT_DATA_DIR "/u3-ps3-values.bin";
__attribute__((visibility("hidden"))) int64_t u3h_ps3_values_read(void *s_,const uint8_t **data);

static int rp_len(const char *t){int n=0;while(t[n])n++;return n;}
static int rp_starts(const char *t,const char *k){while(*k)if(*t++!=*k++)return 0;return 1;}
static void rp_set(int f,const char *t,int n){if(n>70)n=70;for(int i=0;i<n;i++)rp_val[f][i]=t[i];rp_val[f][n]=0;}
static const char *rp_key(int f){return f==RP_DNS?"dns=":f==RP_ID?"id=":f==RP_PASS?"pass=":"token=";}
/* ===== v7.59 lh01: sign-in settings from the launcher =====
 * The launcher (private online module, u3_online.dll u3o_handoff_encode) puts this launch's settings in the environment variable
 * U3MP_HANDOFF; plat_handoff reads it once and removes it from the process environment. Format:
 *   "1" HEX(key[16]) HEX(c[n]); plain = dns \n id \n pass \n token \n FNV1A32(those bytes) as 4 bytes LE; c[i] = plain[i] ^ k[i],
 *   s = FNV1A32(key), per byte s = s*1664525+1013904223, k[i] = (s>>24) ^ key[i&15]. pass is RPCS3's derived form (64 hex digits).
 * Accepted (rp_launcher 1): they replace u3-rpcn.cfg's dns (when given), id, pass and token for this run and are never written
 * (rp_save does nothing while rp_launcher is set); the L2 RPCN prompt and page are off. rp_lh_state: 0 none, 1 used, 2 unreadable. */
static uint8_t rp_launcher EXT_BSS,rp_lh_state EXT_BSS,rp_lh_logged EXT_BSS,rp_lh_dup EXT_BSS;
static uint16_t rc_rport EXT_BSS;static char rc_rkey[33] EXT_BSS;static volatile uint8_t rc_plain EXT_BSS,rc_rdead EXT_BSS,rc_rvia EXT_BSS;   /* v7.89 rf23 */
static int rc_is_derived(const char *p);
static int rp_hex(char c){return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:-1;}
static void rp_relay(void){   /* v7.89 rf23: U3MP_RELAY = "port:key" (read and removed once, with or without U3MP_HANDOFF) */
 static char r[64] EXT_BSS;int k=plat_relay(r,sizeof(r));
 if(k>=34&&k<=38){uint32_t port=0;int i=0;while(i<k&&i<5&&r[i]>='0'&&r[i]<='9')port=port*10u+(uint32_t)(r[i++]-'0');
  int ok=i>0&&r[i]==':'&&port>0&&port<65536u&&k-i-1==32;
  for(int j=0;ok&&j<32;j++)if(rp_hex(r[i+1+j])<0)ok=0;
  if(ok){for(int j=0;j<32;j++)rc_rkey[j]=r[i+1+j];rc_rkey[32]=0;rc_rport=(uint16_t)port;}}
 clear(r,sizeof(r));}
static void rp_handoff(void){
 rp_relay();
 static char v[520] EXT_BSS;static uint8_t p[256] EXT_BSS;uint8_t key[16];int fs[4],fl[4];
 int n=plat_handoff(v,sizeof(v));if(n<=0){clear(v,sizeof(v));return;}
 rp_lh_state=2;
 int ok=v[0]=='1'&&((n-1)&1)==0;int m=ok?(n-1)/2-16:0;if(m<8||m>(int)sizeof(p))ok=0;   /* m: plain bytes with the check */
 for(int i=0;ok&&i<16+m;i++){int hi=rp_hex(v[1+2*i]),lo=rp_hex(v[2+2*i]);if(hi<0||lo<0){ok=0;break;}uint8_t b=(uint8_t)(hi<<4|lo);if(i<16)key[i]=b;else p[i-16]=b;}
 if(ok){uint32_t s=2166136261u;for(int i=0;i<16;i++)s=(s^key[i])*16777619u;
  for(int i=0;i<m;i++){s=s*1664525u+1013904223u;p[i]^=(uint8_t)(s>>24)^key[i&15];}
  uint32_t h=2166136261u;for(int i=0;i<m-4;i++)h=(h^p[i])*16777619u;
  if(h!=((uint32_t)p[m-4]|(uint32_t)p[m-3]<<8|(uint32_t)p[m-2]<<16|(uint32_t)p[m-1]<<24))ok=0;}
 if(ok){int nf=0,st=0;
  for(int i=0;i<m-4&&ok;i++){if(p[i]=='\n'){if(nf<4){fs[nf]=st;fl[nf]=i-st;}nf++;st=i+1;}else if(p[i]<0x20||p[i]>=0x7f)ok=0;}
  if(nf!=4||st!=m-4)ok=0;}
 if(ok&&(fl[0]>15||fl[1]<1||fl[1]>16||fl[2]!=64||fl[3]>64))ok=0;
 if(ok){char d[72];for(int i=0;i<64;i++)d[i]=(char)p[fs[2]+i];d[64]=0;ok=rc_is_derived(d);clear(d,sizeof(d));}
 if(ok){if(fl[0])rp_set(RP_DNS,(const char*)p+fs[0],fl[0]);
  rp_set(RP_ID,(const char*)p+fs[1],fl[1]);rp_set(RP_PASS,(const char*)p+fs[2],fl[2]);rp_set(RP_TOKEN,(const char*)p+fs[3],fl[3]);
  rp_launcher=1;rp_lh_state=1;}
 clear(v,sizeof(v));clear(p,sizeof(p));clear(key,sizeof(key));}
EXT static int rp_from_launcher(void){return rp_launcher;}
/* ===== end v7.59 lh01 (the guards are marked lh01 below) ===== */
static void rp_load(ProfileState *s){
 rp_loaded=1;X.ec[64]=0;   /* v7.57: no raw login mode */
 {char k[40];clear(k,sizeof(k));int64_t kf=plat_open(s,sk_path,0,0);   /* v7.118 */
  if(kf>=0){int64_t kn=plat_read(s,(int)kf,k,sizeof(k)-1);plat_close(s,(int)kf);sm_keyok=(uint8_t)u3x_session_key_parse(k,(int)kn,sm_keyb);}
  clear(k,sizeof(k));}
 u3x_pv_load(s);   /* v7.244: the PS3 room cookies (u3-ps3-values.bin) */
 u3x_pl2_load(s);   /* v7.245: the same-PC test address (u3-p2p-bind.txt) */
 u3x_cg_load(s);   /* v7.253 cg: content gates (u3-ps3-values.bin kinds 10..12, u3-net18-server.txt) */
 static char t[320] EXT_BSS;clear(t,sizeof(t));
 int64_t fd=plat_open(s,rp_path,0,0);if(fd<0)return;
 int64_t n=plat_read(s,(int)fd,t,sizeof(t)-1);plat_close(s,(int)fd);if(n<=0)return;
 const char *p=t;
 while(*p){const char *e=p;while(*e&&*e!='\n'&&*e!='\r')e++;
  /* v7.57: a "login=" line (v7.39's login=raw) is ignored: always the native PS3 1.19 sequence (X.ec[64] stays 0) */
  if(rp_starts(p,"session="))X.ec[96]=rp_starts(p+8,"frames")?1u:0u;   /* sw01 */
  if(rp_starts(p,"upnp="))X.ec[97]=rp_starts(p+5,"1")?1u:p[5]==48?2u:0u;   /* pl01 */
  for(int f=0;f<RP_FIELDS;f++){const char *k=rp_key(f);if(rp_starts(p,k)){int kl=rp_len(k);rp_set(f,p+kl,(int)(e-p)-kl);}}
  p=e;while(*p=='\n'||*p=='\r')p++;}}
static void rp_save(ProfileState *s){
 if(rp_launcher)return;   /* v7.59 lh01: the launcher's settings (password, token) are never written; u3-rpcn.cfg keeps its own */
 static char t[352] EXT_BSS;int n=0;
 for(int f=0;f<RP_FIELDS;f++){const char *k=rp_key(f);while(*k)t[n++]=*k++;for(const char *v=rp_val[f];*v;)t[n++]=*v++;t[n++]='\n';}
 if(X.ec[96]){const char *k="session=frames\n";while(*k)t[n++]=*k++;}   /* sw01 */
 if(X.ec[97]){const char *k="upnp=1\n";while(*k)t[n++]=*k++;if(X.ec[97]==2u)t[n-2]=48;}   /* pl01 */
 int64_t fd=plat_open(s,rp_path,0x601,0600);if(fd<0){s->error=4;return;}
 plat_write(s,(int)fd,t,(uint64_t)n);plat_close(s,(int)fd);}
static void rp_ime(ProfileState *s){
 static const char *const titles_unused=0;(void)titles_unused;
 const char *t=rp_field==RP_DNS?"RPCN: server DNS (IPv4)":rp_field==RP_ID?"RPCN: account name":rp_field==RP_PASS?"RPCN: password (blank keeps current)":"RPCN: token (blank if none)";
 int i=0;for(;t[i]&&i<47;i++)rp_title[i]=(uint8_t)t[i];rp_title[i]=0;
 clear(rp_buf,sizeof(rp_buf));
 if(rp_field!=RP_PASS)for(i=0;rp_val[rp_field][i]&&i<63;i++)rp_buf[i]=(uint8_t)rp_val[rp_field][i];
 ImeParam param;clear(&param,sizeof(param));param.user=1;param.max_length=rp_field==RP_DNS?15:63;param.buffer=rp_buf;param.title=rp_title;
 if(((int(*)(const ImeParam*,const void*))s->init)(&param,0)<0){s->error=6;s->phase=0;return;}
 s->phase=9;}
/* ===== RPCN x033: account sign-in, friends and ticket =====
 * RPCN (github.com/RipleyTom/rpcn, protocol 34): TLS on TCP 31313, packets {u8 type, u16 cmd, u32 size incl. header, u64 id} little endian. On connect the server sends one
 * ServerInfo packet. Login (cmd 0) = id, password, token as C strings; the reply carries online name, avatar, user id and the friends. RequestTicket (cmd 28) = service id,
 * {u32 cookie size, cookie}; the reply is {u32 size, ticket}. RPCN's certificate is self-signed, so it is not validated (as RPCS3).
 * TLS, sockets, threads and memory go through plat_* (plat.h). v7.55: the TLS client is BearSSL on both targets (plat_tls.inc: TLS 1.2,
 * ECDHE P-256, AES-GCM / ChaCha20-Poly1305, the server certificate decoded but not validated, as the SChannel path did before).
 * The password stays in memory and in /data/u3-rpcn.cfg; nothing here logs it or the ticket.
 * Diagnostics X.room[13] state, [14] TLS: 0 ok, 0x1000|BearSSL error (bearssl_ssl.h BR_ERR_*), or the socket error; [15] ticket size. */
#define RC_NAME 0x24
#define RC_MAXF 64
#define NL_N18 0xa0000   /* net18.bin is ~0x87000 bytes */
#define PL_MAX 12
enum{PL_FREE,PL_LOOKUP,PL_LOOKUP_SENT,PL_LOOKUP_FAIL,PL_ADDR,PL_CONNECT,PL_ACTIVE,PL_LOST,PL_CLOSING,PL_NOADDR,PL_IDLE};   /* v7.253 link: = lnk:: states (C++), PL_IDLE = known, not activated; PL_LOST unused */
typedef struct { uint8_t kind; char name[0x24]; } SoEv;                  /* v7.60 so01: 1 presence / online, 0 offline */
typedef struct { char from[0x24]; uint32_t len; uint8_t d[0x200]; } SoMsg;   /* MessageDetails.data: u32 BE type + PS3 fields */
typedef struct { uint16_t cmd,n; uint8_t d[0x3e0]; } SoTx;
typedef struct { volatile uint32_t st; uint32_t kind,ln,rows,local,max; int32_t res,rn; uint8_t r0; char to[0x24]; uint8_t blob[0x30]; uint8_t *out; char line[0xa0]; uint8_t row[12][0x30]; } SoIv;   /* v7.61: rn / r0 = reply length (or -1 / -2) and first byte */   /* st 0 free, 1 queued, 2 running, 3 done */
typedef struct { char name[0x24]; volatile int32_t st; uint32_t ip,port,lerr,lraw,tries,fail,src; int32_t t0,t_rx,t_send,t_retry; uint64_t cstamp,pstamp; uint32_t rtt,tx,rx,txg,rxg; uint8_t cmds[8]; uint32_t ip0,port0,cand,att; int32_t t_first,t_act; uint8_t rpcs3;
 uint8_t v2,peer_act,helper,ack_due,ping_out,cn_n,said; int32_t t_ack,t_ping,t_cn; uint64_t astamp,aecho,cn_last; uint32_t gip,gport; } PlPeer;   /* v7.245: rpcs3 = a PS3 player on RPCS3; v7.253 link: the rest (= lnk::Peer, u3x_fixes.cpp; size checked at u3x_link_bind) */
typedef struct {
 PlatTls tls;   /* the TLS client's state (plat_tls.inc: BearSSL engine + I/O buffer), first so the rest keeps its order */
 uint8_t pkt[0x10000];uint8_t wbuf[0x4400];
 uint8_t ticket[0x1000];uint32_t ticket_len;
 char me[RC_NAME];
 char fr[RC_MAXF][RC_NAME];uint8_t on[RC_MAXF];volatile int32_t nfr;
 /* nl01 */
 uint8_t n18[NL_N18];uint32_t n18_len;volatile uint32_t n18_state;   /* 0 not read, 1 table parsed, 2 no file / no table */
 char srv_host[3][64];uint32_t srv_port[3];                          /* 0 ticket-server, 1 report-server, 2 session */
 uint8_t hello_rx[8],tk_rx[16];char ban_rx[0x100];uint32_t ban_len;
 char rep[0x1000];uint32_t rep_len;volatile uint8_t rep_dirty;
 /* op01: the online profile GET */
 uint8_t pf_rx[0x3000];uint32_t pf_rx_len;uint8_t pf_rec[MP_RECORD_BYTES];volatile uint32_t pf_state;uint32_t pf_http,pf_body,pf_dec;
 uint8_t pu_rec[MP_RECORD_BYTES],pu_work[MP_RECORD_BYTES],pu_be[MP_RECORD_BYTES],pu_chk[MP_RECORD_BYTES],pu_out[0x2000];   /* v7.64 pu01 */
 int32_t pu_head[4096];uint8_t pu_req[640];volatile uint32_t pu_seq,pu_busy;uint32_t pu_done,pu_seen,pu_quiet;
 volatile uint32_t pu_ok,pu_fail,pu_skip,pu_http,pu_len;char pu_last[200];   /* v7.68 rf03: the line got longer */
 uint8_t ox_rec[MP_RECORD_BYTES],ox_keep[MP_RECORD_BYTES];   /* v7.78 rf13: other players' profiles (v7.228: ox_obj gone) */
 uint8_t lbs_mem[4*2112] __attribute__((aligned(8)));   /* v7.81 rf16: leaderboard requests (LbsReq x 4) */
 uint8_t sm_rx[0x400];uint32_t sm_rxlen;uint8_t sm_sh[16];   /* sm01: 302 reply; sm_rx = drain buffer while nothing is attached (sw01) */
 /* sw01 (scratch/session-wire): the live session socket, owned by the game thread while sm_state == 1 */
 plat_sock sm_fd;volatile int32_t sm_state;uint32_t sm_ip,sm_port;int32_t sm_retry_at,sm_next_ping,sm_rep_at;uintptr_t sm_base;
 uint32_t sm_tries,sm_lost,sm_hs,sm_err,sm_errw,sm_unk_id,sm_unk_len,sm_unk_n,sm_rooms,sm_drop,sm_unsol,sm_txb,sm_rxb,sm_upd,sm_full,rep_login_len;
 uint16_t sm_txc[32],sm_rxc[32];uint8_t sm_unk[16];volatile uint8_t sm_attached,sm_dirty;
 uint8_t sm_tx[0x800];uint32_t sm_txlen;
 /* pl01 (scratch/peer-link) */
 PlPeer pl[PL_MAX];volatile uint32_t pl_pend;uint32_t pl_pend_n;uint64_t uid;uint32_t rpcn_ip,pub_ip,pub_port,lip,pl_lport;volatile uint8_t pub_ok;
 uint32_t probe_tx,probe_rx;int32_t probe_at,pl_rep_at,pl_now;uint32_t pl_rxc,pl_txc,pl_drop,pl_lookups,pl_lookups_ok,pl_sig_in,pl_sig_bad;
 uint8_t pl_tx[0x2408];char pl_rep[0x1000];uint8_t pl_held[8*0x510] __attribute__((aligned(8)));   /* v7.253 link: the C++ send buffer, the datagrams kept for the pump */
 uint32_t pl_rep_len;volatile uint8_t pl_rep_dirty,pl_dirty;
 volatile uint32_t up_st,up_http,up_err;uint32_t up_said,pl_want_up;uint32_t up_ip,up_port;char up_path[0x100],up_ctl[0x100];uint8_t up_buf[0xc000];
 /* v7.60 so01 (all heap, nothing in region C) */
 char iv_host[64];uint32_t iv_port;                                       /* invite-server (net18 table +0x40); empty = DNS address, 6300 */
 volatile uint32_t fr_seq;uint8_t fr_pres[RC_MAXF][0x190];                /* friends' presence, PS4 0x190 layout; seqlock (odd = writing) */
 SoEv ev[32];volatile uint32_t ev_h,ev_t;volatile uint8_t so_rebuild;    /* friend events: RPCN thread -> game thread */
 SoMsg msg[16];volatile uint32_t msg_h,msg_t;                             /* NP messages of U3 (MessageReceived) */
 SoTx tx[8];volatile uint32_t tx_h,tx_t,tx_lock;                         /* commands the RPCN thread sends for the game */
 SoIv iv[4];volatile uint32_t iv_thr,iv_state;                            /* invite-server requests; state 0 not used, 1 reachable, 2 not */
 uint8_t ivl[10][0x30];uint32_t ivl_n;                                    /* invites that came inside an 0x11d message (game thread) */
 volatile uint32_t so_c[24];char so_last[2][128];                         /* counters (SC_*), the last boot.log lines */
 char lg[16][200];volatile uint32_t lg_h,lg_t,lg_lock;char lg_last[8][200];uint32_t fr_ph[RC_MAXF];   /* v7.61 so02: boot.log lines (any thread -> so_log) */
 volatile uint32_t up_ext;   /* v7.287: the external UDP port the UPnP mapping got (pl_lport, or 3659 when the router refused 3658) */
 uint32_t pmp_st,pmp_ext,pmp_code,pmp_tries,pmp_strict,pmp_hinted;int32_t pmp_at;uint64_t pmp_sock;   /* v7.297: the gateway's port mapping (NAT-PMP), game thread only */
} RcMem;
static void so_fr_store(RcMem *m,int i,const char *name,int on,const uint8_t *com,const char *ti,const char *st,const uint8_t *data,uint32_t dl);
static int so_tx_drain(RcMem *m);static void so_notify(RcMem *m,uint32_t type,uint32_t sz);static void so_reply(RcMem *m,uint32_t c,uint32_t sz);
enum{RC_IDLE,RC_CONNECT,RC_TLS,RC_LOGIN,RC_TICKET,RC_READY,RC_E_NOTLS,RC_E_DNS,RC_E_CONN,RC_E_TLS,RC_E_LOST,RC_E_LOGIN,RC_E_NAME,RC_E_PASS,RC_E_TOKEN,RC_E_DUP,RC_E_TICKET};
static volatile int32_t rc_state EXT_BSS,rc_running EXT_BSS;
static RcMem *rc_m EXT_BSS;
static plat_sock rc_fd EXT_BSS;
static char rc_host[]="np.rpcs3.net";
static uint8_t rc_started EXT_BSS,rc_want EXT_BSS;static void rc_derive(const char *pw,char *out);static int rc_is_derived(const char *p);static volatile uint8_t rc_dirty EXT_BSS;
static uint32_t rc_le32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
/* next packet into m->pkt: returns its type (-1 lost), *cmd, *size */
static int rc_rd(RcMem *m,uint8_t *o,uint32_t n){   /* v7.89 rf23: plain on the launcher's relay */
 if(!rc_plain)return plat_tls_read(&m->tls,rc_fd,o,n);
 while(n){int k=plat_sock_recv(rc_fd,o,(int)(n>0x10000u?0x10000u:n),0);if(k<=0)return 0;o+=k;n-=(uint32_t)k;}
 return 1;}
static int rc_wr(RcMem *m,const uint8_t *p,uint32_t n){
 if(!rc_plain)return plat_tls_write(&m->tls,rc_fd,m->wbuf,sizeof(m->wbuf),p,n);
 while(n){int k=plat_sock_send(rc_fd,p,(int)n,0);if(k<=0)return 0;p+=k;n-=(uint32_t)k;}
 return 1;}
static int rc_packet(RcMem *m,uint32_t *cmd,uint32_t *size){
 uint8_t *p=m->pkt;if(!rc_rd(m,p,15))return -1;
 uint32_t sz=rc_le32(p+3);if(sz<15||sz>sizeof(m->pkt))return -1;if(!rc_rd(m,p+15,sz-15))return -1;
 *cmd=(uint32_t)p[1]|(uint32_t)p[2]<<8;*size=sz;return p[0];}
static int rc_request(RcMem *m,uint32_t cmd,const uint8_t *data,uint32_t n){
 static uint64_t id EXT_BSS;static uint8_t o[0x400] EXT_BSS;if(n+15>sizeof(o))return 0;id++;
 o[0]=0;o[1]=(uint8_t)cmd;o[2]=(uint8_t)(cmd>>8);uint32_t sz=n+15;for(int i=0;i<4;i++)o[3+i]=(uint8_t)(sz>>(i*8));for(int i=0;i<8;i++)o[7+i]=(uint8_t)(id>>(i*8));
 for(uint32_t i=0;i<n;i++)o[15+i]=data[i];return rc_wr(m,o,sz);}
/* v7.324: a notification that comes while a reply is awaited (the launcher replays its friend news right after the Login
 * reply, while the ticket is asked) goes into the friend list as in the idle loop; dropping it kept a friend who had gone
 * offline "in lobby" until the next change */
static int rc_wait_reply(RcMem *m,uint32_t want,uint32_t *size){uint32_t c;for(;;){int t=rc_packet(m,&c,size);if(t<0)return 0;if(t==1&&c==want)return 1;if(t==2)so_notify(m,c,*size);}}
/* Login reply: u8 error, online name, avatar url, u64 user id, friends {u32 n, {name, u8 online, comid[12], title, status, comment, {u32 n, data}}}, then three name lists */
static void rc_parse_login(RcMem *m,uint32_t sz){
 const uint8_t *p=m->pkt+16,*e=m->pkt+sz;int32_t nf=0;
 for(int s=0;s<2;s++){while(p<e&&*p)p++;p++;}
 if(p+8<=e)copy(&m->uid,p,8);   /* pl01: the user id the address probe carries */
 p+=8;if(p+4>e)return;uint32_t n=rc_le32(p);p+=4;
 for(uint32_t i=0;i<n&&p<e;i++){
  const char *nm=(const char*)p;while(p<e&&*p)p++;p++;if(p>=e)break;uint8_t on=*p++;const uint8_t *com=p;p+=12;
  const char *str[3];for(int s=0;s<3;s++){str[s]=(const char*)p;while(p<e&&*p)p++;p++;}
  if(p+4>e)break;uint32_t dl=rc_le32(p);const uint8_t *dd=p+4;p+=4+dl;if(p>e)break;
  if(nf<RC_MAXF){so_fr_store(m,nf,nm,on,com,str[0],str[1],dd,dl);nf++;}}   /* v7.60 so01: comid and presence kept (RPCS3 rpcn_client::login) */
 m->nfr=nf;
 for(int l=0;l<2&&p+4<=e;l++){uint32_t c=rc_le32(p);p+=4;for(uint32_t k=0;k<c&&p<e;k++){while(p<e&&*p)p++;p++;}if(l==1)m->so_c[9]=c;}}   /* requests sent, received (SC_FRQ_RX) */
/* ===== native-login nl01 (scratch/native-login): the PS3 1.19 ticket-server step, byte for byte =====
 * PS4 stripped NetInit's whole online worker (no sceNpManager*, no "ticket-server", no net18.bin in the PS4 ELF), so the helper is
 * that worker. PS3 f_2966f0 0x296df4..0x296ef0 with f_94aad8: the server list is net18.bin's DC table 0x1d38f2f9 (+0x7c
 * ticket-server, +0x78 report-server, +0x5c session, each a list of {host, port}); f_94aad8 connects, sends an 88-byte hello
 * {u8 0x11, u8 0, u16 0, u32 random, u8[16] (uninitialised on PS3), char name[64]} and takes 8 bytes {u8 0x22, u8[3], u32 id};
 * then NetInit sends {u16 BE size, ticket} (f_94b488) and any reply (f_94b3f8, <= 16 bytes) is success; close. Then
 * (0x297b34..0x297cf4) the same hello to "report-server" and the line "is-banned <online id>\n", reply '+...'; not fatal there.
 * Table: /data/net18.bin (RPCS3 keeps it in the game's USRDIR after the 1.19 download; local only). Without it: the DNS
 * address, 6300 for both hello services and 6303 for the session, which is what the cached table lists anyway.
 * Switch: cfg line "login=raw" = the v7.39 path (ticket only, no hello, 16 bytes required); X.ec[64].
 * Diagnostics X.ec[64..95]: [64] mode, [65] stage (1 wait DNS/table, 3 connect, 4 hello sent, 5 hello reply, 6 ticket sent,
 *   7 ticket reply, 8..11 report-server connect/hello/query/reply, 100 done), [66] result (1 OK, 2 no DNS, 3 connect, 4 hello
 *   send, 5 hello reply, 6 ticket send, 7 ticket reply), [67] last winsock error, [68] table (1 file, 2 default), [69] net18.bin
 *   bytes, [70] ticket-server ip, [71] port, [72] hello bytes sent, [73] hello reply bytes, [74] reply bytes 0..3, [75] reply id,
 *   [76] ticket message bytes, [77] ticket reply bytes, [78] reply bytes 0..3, [79] report-server (1 no connect, 2 hello refused,
 *   3 query sent, 4 reply), [80] its reply bytes, [81] its first byte, [82] service id that passed (1 EU, 2 US), [83] attempts,
 *   [84] ticket bytes, [85] session port. Report: /data/u3-native-login.txt (written by rp_tick when the thread is done). */
static uint32_t nl_be32(const uint8_t *p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
/* DC00 (PS3, big endian): +0x14 symbol count, symbols at +0x18 {sid, type, offset}; offsets are file offsets */
EXT static int nl_table(RcMem *m){return u3x_server_table(m->n18,m->n18_len,&m->srv_host[0][0],m->srv_port,m->iv_host,&m->iv_port);}   /* r2 G15 C++ (private) */
/* game thread (rp_tick): read /data/net18.bin once the RPCN memory exists; the thread waits for n18_state */
EXT static void nl_prepare(ProfileState *s){
 RcMem *m=rc_m;if(!m||m->n18_state)return;
 uint32_t got=0;
 int64_t fd=plat_open(s,PLAT_DATA_DIR "/net18.bin",0,0);
 if(fd>=0){for(;;){int64_t r=plat_read(s,(int)fd,m->n18+got,(uint64_t)(NL_N18-got));if(r<=0)break;got+=(uint32_t)r;if(got>=NL_N18)break;}
  plat_close(s,(int)fd);}
 m->n18_len=got;X.ec[69]=got;
 __atomic_store_n(&m->n18_state,(got&&got<NL_N18&&nl_table(m))?1u:2u,__ATOMIC_RELEASE);}   /* the table fields are written before the state */
EXT static int nl_sendall(plat_sock f,const uint8_t *p,int n){while(n>0){int r=plat_sock_send(f,p,n,0);if(r<=0){X.ec[67]=(uint32_t)plat_sock_err();return 0;}p+=r;n-=r;}return 1;}
EXT static plat_sock nl_connect(uint32_t ip,uint32_t port){
 plat_sock f=plat_sock_open(2,1,0);if(f==PLAT_BADSOCK){X.ec[67]=(uint32_t)plat_sock_err();return f;}
 plat_sock_timeout(f,PLAT_SO_RCVTIMEO,6000);plat_sock_timeout(f,PLAT_SO_SNDTIMEO,6000);
 if(plat_sock_connect(f,ip,be16((uint16_t)port))<0){X.ec[67]=(uint32_t)plat_sock_err();plat_sock_close(f);return PLAT_BADSOCK;}
 return f;}
/* f_94aad8's hello: 1 = answered 0x22, 0 = no / other answer, -1 = not sent */
static uint32_t nl_hr EXT_BSS;   /* v7.71 rf06: our hello value (the reply frame's counter) */
static uint32_t nl_rep_ip EXT_BSS,nl_rep_port EXT_BSS;   /* v7.78 rf13: report-server of the last sign-in */
static int rc_srv_ok(void);
static uint8_t nl_tk_ok EXT_BSS;   /* v7.71 rf06: 1 = the ticket-server's framed reply checked out, 2 = an unframed / bad reply */
/* v7.71 rf06: one framed request on a socket after nl_hello: d/n out; the reply's data into o (max cap); its length or -1 */
EXT static int nl_xchg(RcMem *m,plat_sock f,const uint8_t *d,uint32_t n,uint8_t *o,uint32_t cap){return u3x_xchg(m,f,d,n,o,cap);}   /* r2 G15 C++ (private) */
EXT static int nl_hello(RcMem *m,plat_sock f,const char *name){return u3x_hello(m,f,name);}   /* r2 G15 C++ (private) */
/* ===== session-mgr sm01 (scratch/session-mgr): PS3 1.19 f_3831dc Init on the +0x5c table port (6303) ===== */
/* sm01 hash begin */
/* v7.118 C++: u3x_session_answer; the start value is sm_keyb (read from the player's own file) */
/* sm01 hash end */
EXT static void sm_be32(uint8_t *p,uint32_t v){p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
EXT static int sm_recv(RcMem *m,plat_sock f,uint8_t *b,int want,int all){   /* bytes read; all = keep reading until want */
 int got=0;while(got<want){int k=plat_sock_recv(f,b+got,want-got,0);if(k<=0){if(k<0)X.ec[95]=(uint32_t)plat_sock_err();break;}got+=k;if(!all)break;}
 return got;}
/* ===== session-wire sw01 (scratch/session-wire): the socket stays open, as PS3's session manager object keeps it =====
 * PS3 f_3831dc Init returns right after ClientHello2; f_3845b8 Update polls the socket every frame, pings 325 every 30 s and
 * parses the room messages. Here: handshake on a thread (this function; the RPCN login thread first, sm_thread for a
 * reconnect), then non-blocking and handed to the game thread through sm_state (1 = live). The game thread does every
 * send / receive without blocking (smn_*, from the per-frame tick and onb_s1); a reconnect is bounded: 5 tries 10 s apart. */
#define SMN_ON 1
EXT static void sm_session(RcMem *m){
 u3x_session(m);}   /* v7.148 C++ */
PLAT_THREAD_ATTR static PLAT_THREAD_RET sm_thread(void *arg){sm_session((RcMem*)arg);return 0;}
/* Wire format: every u16 / u32 / u64 field big-endian (PS3 sth / stw / std), strings and byte arrays untouched. Per id:
 * id-300, header length, record offset, record length, (offset, width) pairs ended by 0xff, record pairs ended by 0xff.
 * Offsets: onb_s4..onb_s16 / onb_msg_in, checked against PS3 1.19 f_3836c0 (303), f_3842b0 (304), f_385394 (309) and the
 * Update parser 0x384704..0x385258 (scratch/session-mgr/sm_119.dis); the unread parts of 305 (+28..160) and of the 56-byte
 * search record stay as they come. */
/* v7.130 C++: the message table and the swaps are u3x_message_swap / u3x_message_length */
static const char smn_names[]="ClientHello|ServerHello|RoomCreate|RoomJoin|RoomJoined|MemberJoined|RoomLeave|RoomLeft|RoomSearch|RoomSearchResult|Kickout|Kickedout|RoomDestroyed|MemberSetData|MemberUpdatedData|Promote|OwnerChanged|SetAttrFlags|UpdatedAttrFlags|SetRoomFlags|UpdatedRoomFlags|HostRank|SetRoomName|UpdatedRoomName|Ping|ClientHello2|";
EXT static uint32_t smn_swap(uint8_t *m,uint32_t len){uint32_t id=nl_be32(m);u3x_message_swap(m,id,len);return id;}   /* returns the id read before the swap */
EXT static uint32_t smn_swap_out(uint8_t *m,uint32_t id,uint32_t len){return (uint32_t)u3x_message_swap(m,id,len);}   /* little-endian message: id given */
EXT static uint32_t smn_len(const uint8_t *m,uint32_t n){return u3x_message_length(m,n);}   /* bytes needed; 0 = unknown id */
/* 1 live, 2 lost / handshake running (reconnect), 0 none (never, given up, or cfg session=frames) */
EXT static int smn_up(void){RcMem *m=rc_m;if(!m||X.ec[96])return 0;int32_t st=__atomic_load_n(&m->sm_state,__ATOMIC_ACQUIRE);return st==1?1:(st==2||st==3)?2:0;}
static void smn_lost(RcMem *m,uint32_t where){
 m->sm_state=2;plat_sock_close(m->sm_fd);m->sm_fd=0;m->sm_txlen=0;m->sm_lost++;X.ec[94]=m->sm_lost;m->sm_errw=where;m->sm_retry_at=0;m->sm_dirty=1;}
static int smn_flush(RcMem *m){
 while(m->sm_txlen){int r=plat_sock_send(m->sm_fd,m->sm_tx,(int)m->sm_txlen,0);
  if(r>0){uint32_t k=(uint32_t)r;m->sm_txb+=k;for(uint32_t i=k;i<m->sm_txlen;i++)m->sm_tx[i-k]=m->sm_tx[i];m->sm_txlen-=k;continue;}
  int e=r<0?plat_sock_err():0;if(e==PLAT_EWOULDBLOCK)return 0;m->sm_err=(uint32_t)e;smn_lost(m,1);return -1;}
 return 0;}
EXT static int smn_send(const void *msg,uint32_t n){   /* little-endian message as onb_* builds it; -1 = not sent */
 RcMem *m=rc_m;if(smn_up()!=1){if(m){m->sm_drop++;m->sm_dirty=1;}return -1;}
 if(m->sm_txlen+n>sizeof(m->sm_tx)){m->sm_full++;m->sm_dirty=1;return -1;}
 uint32_t id=*(const uint32_t*)msg;uint8_t *o=m->sm_tx+m->sm_txlen;copy(o,msg,n);u3x_xp_md_out(o,id,n);smn_swap_out(o,id,n);m->sm_txlen+=n;   /* v7.245 xp: our 314 in PS3 order in a session with a PS3 member */
 if(id>=301&&id<=326)m->sm_txc[id-300]++;m->sm_dirty=1;if(id!=325)m->sm_rep_at=0;
 return smn_flush(m)<0?-1:(int)n;}
EXT static int smn_pull(uint8_t *rx,uint32_t *len,uint32_t cap){   /* append what the socket has; -1 = not live (reconnect running) */
 RcMem *m=rc_m;if(smn_up()!=1)return -1;m->sm_upd++;m->sm_dirty=1;
 if(smn_flush(m)<0)return -1;
 for(int k=0;k<8&&*len<cap;k++){int r=plat_sock_recv(m->sm_fd,rx+*len,(int)(cap-*len),0);
  if(r>0){*len+=(uint32_t)r;m->sm_rxb+=(uint32_t)r;m->sm_dirty=1;continue;}
  if(r==0){smn_lost(m,3);return -1;}
  int e=plat_sock_err();if(e==PLAT_EWOULDBLOCK)break;m->sm_err=(uint32_t)e;smn_lost(m,2);return -1;}
 return 0;}
EXT static void smn_got(const uint8_t *m,uint32_t id){RcMem *r=rc_m;if(!r)return;if(id>=301&&id<=326)r->sm_rxc[id-300]++;if(id==310)r->sm_rooms=*(const uint32_t*)(m+12);r->sm_dirty=1;r->sm_rep_at=0;}
EXT static void smn_unknown(const uint8_t *m,uint32_t n){RcMem *r=rc_m;if(!r)return;r->sm_unk_n++;r->sm_unk_id=nl_be32(m);r->sm_unk_len=n;copy(r->sm_unk,m,n>16?16:n);r->sm_dirty=1;}
EXT static void smn_attach(int on){RcMem *m=rc_m;if(m){m->sm_attached=(uint8_t)on;m->sm_dirty=1;}}
/* ===== end sm01 / sw01 socket ===== */
/* op01: PS3 f_364f38 = GET http://u3.final.prod.s3.amazonaws.com/profiles/<online id>/profile.86 (the address the community DNS
 * answered for that host, port 80), body = ND LZ stream of the big-endian record. X.ec[105] stage (1 no address, 2 connect,
 * 3 connect failed, 4 request not sent, 5 bad body, 6 decoded, 7 sent and no reply, 8 unseal/MAC failed, 9 out-of-range field), [106] reply bytes, [107] HTTP status, [108] body bytes,
 * [109] decoded bytes, [110..113] XP, XP2, cash, legacy of the record (big-endian read), [114] chunked reply. */
/* ===== op04: PS3 f_9480b4 unseal (Blowfish-ECB with the EBOOT key, HMAC-SHA1 with the EBOOT key over 0x2804 bytes) ===== */
#pragma clang section text="" rodata=""
/* v7.97 rf31: the PS3 1.19 EBOOT values, filled on the player's PC (u3mp/patcher/eboot_keys.py); empty in every release */
typedef struct{char magic[16];uint32_t bf[1042];char hk[65];char ak[21];char sk[41];}EbootKeys;
static const EbootKeys ekeys={
 {'U','3','M','P','-','E','B','O','O','T','-','K','E','Y','S','1'},{0},{0},{0},{0}};
/* read through an opaque pointer: the block is all zeros at compile time and filled afterwards, so the compiler must not
 * fold its contents into the code */
static inline __attribute__((always_inline)) const EbootKeys *ek(void){const EbootKeys *p=&ekeys;__asm__("":"+r"(p));return p;}
#define bf_tab (ek()->bf)
#define pf_hkey (ek()->hk)
#define pu_ak (ek()->ak)
#define pu_sk (ek()->sk)
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* v7.125 C++: Blowfish, SHA-1 and HMAC-SHA1 (standard algorithms) and the record seal are u3x_blowfish, u3x_hmac_sha1,
 * u3x_unseal_record and u3x_seal_record; the state and keys come from the player's own EBOOT (the key block above) */
EXT static void hmac_sha1(const uint8_t *key,uint32_t kl,const uint8_t *p,uint32_t n,uint8_t *out){u3x_hmac_sha1(key,kl,p,n,out);}
/* record +8..+0x2820 (0x2818 bytes): decrypt, then the MAC at +0x280c must match the HMAC of +8..+0x280c. 1 OK, 0 refused. */
EXT static int pf_unseal(uint8_t *rec){return u3x_unseal_record(rec,bf_tab,(const uint8_t*)pf_hkey,(uint32_t)(sizeof(pf_hkey)-1));}
/* ===== end op04 unseal ===== */
/* ===== v7.78 rf13: other players' profiles (ox) and Report Player (rpt), RPCN thread side ===== */
static volatile uint32_t ox_state EXT_BSS;static char ox_name[20] EXT_BSS;
/* ox_state: 0 idle, 0x10 asked, 0x11 running, 1 got it, 2 no profile (404), 3 failed. v7.228: asked and taken only by the
 * Statistics card's fetch (u3x_ofetch_tick, C++), which is the game-thread side of the slot. */
EXT static void ox_fetch1(RcMem *m,uint32_t ip){u3x_ox_fetch(m,ip);}   /* r2 S05 C++ (private) */
EXT static void ox_tick(RcMem *m){
 if(__atomic_load_n(&ox_state,__ATOMIC_ACQUIRE)!=0x10u)return;
 if(rc_srv_ok()!=1||!X.room[9]){ox_state=3u;return;}
 ox_state=0x11u;ox_fetch1(m,X.room[9]);
 uint32_t st=ox_state;if(st==0x11u)ox_state=st=3u;
 static const char t_a[]="profile of ",t_ok[]=": downloaded",t_nf[]=": none on the server",t_f[]=": download failed";
 so_note(t_a,ox_name,-1,st==1u?t_ok:st==2u?t_nf:t_f);}
static char rpt_line[160] EXT_BSS;static volatile uint32_t rpt_pend EXT_BSS;static char rpt_who[20] EXT_BSS;
EXT static void rpt_queue(const char *who,const char *why){
 if(__atomic_load_n(&rpt_pend,__ATOMIC_ACQUIRE)||!who||!who[0]||!why)return;
 RcMem *m=rc_m;if(!m||!m->me[0])return;
 int k=0;for(;who[k]&&k<16;k++)rpt_who[k]=who[k];rpt_who[k]=0;
 uint32_t n=u3x_report_line(rpt_line,(const char*)m->me,who,why);rpt_line[n]=0;   /* r2 S05 C++ (private) */
 __atomic_store_n(&rpt_pend,n,__ATOMIC_RELEASE);}
static volatile uint32_t hb_mm EXT_BSS;   /* v7.80 rf15 */
/* v7.254 svc: the heartbeat (now with the PS3 timing and fields), location and clan-tag filter requests the game thread
 * posts are run here (C++ "v7.254 svc private"; SPEC-services R1 / R2 / R10) */
EXT static void hb_tick(RcMem *m){
 if(rc_srv_ok()!=1||!nl_rep_ip||!m->me[0])return;
 u3x_svc_rc_tick(m,__atomic_load_n(&hb_mm,__ATOMIC_ACQUIRE));}
/* ---- v7.81 rf16: leaderboard-server ---- */
static uint32_t iv_b64(char *o,const uint8_t *s,uint32_t n);
typedef struct{volatile uint32_t st;uint32_t kind,ln,max,rows;int32_t result;uint8_t *rowbuf,*blobs;char line[2048];}LbsReq;
#define lbs ((LbsReq*)rc_m->lbs_mem)   /* in the RPCN block (plat_alloc) */
EXT static int32_t lbs_new(uint32_t kind,uint8_t *rows,uint8_t *blobs,uint32_t max){
 if(!rc_m)return -1;for(int i=0;i<4;i++)if(!__atomic_load_n(&lbs[i].st,__ATOMIC_ACQUIRE)){LbsReq *q=&lbs[i];q->kind=kind;q->rowbuf=rows;q->blobs=blobs;q->max=max;q->rows=0;q->result=-2;q->ln=0;return i;}
 return -1;}
EXT static int32_t lbs_go(int i){__atomic_store_n(&lbs[i].st,1u,__ATOMIC_RELEASE);return 0x6200+i;}
EXT static int32_t lbs_get(uintptr_t base,uint32_t board,const char *names,uint32_t n,uint8_t *rows,uint8_t *blobs,uint32_t max){(void)base;
 if(rc_srv_ok()!=1)return -1;int i=lbs_new(1,rows,blobs,max);if(i<0)return -1;LbsReq *q=&lbs[i];
 q->ln=u3x_lbs_get_line(q->line,board,names,n);return lbs_go(i);}   /* r2 S05 C++ (private) */
EXT static int32_t lbs_range(uintptr_t base,uint32_t board,uint32_t first,uint32_t last,uint8_t *rows,uint8_t *blobs,uint32_t max){(void)base;
 if(rc_srv_ok()!=1)return -1;int i=lbs_new(2,rows,blobs,max);if(i<0)return -1;LbsReq *q=&lbs[i];
 q->ln=u3x_lbs_range_line(q->line,board,first,last);return lbs_go(i);}   /* r2 S05 C++ (private) */
EXT static int32_t lbs_update(uintptr_t base,uint32_t board,const char *name,int64_t score,const uint8_t *blob64){(void)base;
 if(rc_srv_ok()!=1||!name||!name[0])return -1;int i=lbs_new(3,0,0,0);if(i<0)return -1;LbsReq *q=&lbs[i];
 q->ln=u3x_lbs_update_line(q->line,board,name,score,blob64);return lbs_go(i);}   /* r2 S05 C++ (private) */
EXT static int32_t lbs_poll(uintptr_t base,int32_t t){(void)base;
 if(t<0x6200||t>=0x6204||!rc_m)return -1;LbsReq *q=&lbs[t-0x6200];uint32_t st=__atomic_load_n(&q->st,__ATOMIC_ACQUIRE);
 if(st==1u||st==2u)return -2;if(st!=3u)return -1;int32_t r=q->result;__atomic_store_n(&q->st,0u,__ATOMIC_RELEASE);return r;}
EXT static void lbs_tick(RcMem *m){
 for(int i=0;i<4;i++){LbsReq *q=&lbs[i];if(__atomic_load_n(&q->st,__ATOMIC_ACQUIRE)!=1u)continue;
  __atomic_store_n(&q->st,2u,__ATOMIC_RELEASE);
  int32_t res=u3x_lbs_exchange(m,q->line,&q->ln,&q->kind,&q->rowbuf,&q->blobs,&q->max,&q->rows);   /* r2 S05 C++ (private) */
  q->result=res;
  {static uint32_t nlog EXT_BSS;if(nlog<6){nlog++;static const char t_g[]="leaderboard request ",t_k[]=" (1 get, 2 range, 3 score): result ";
    char kd[4]={(char)('0'+q->kind),0,0,0};so_note(t_g,kd,(int32_t)(res<0?0:res),res<0?" (failed)":t_k+0);}}
  __atomic_store_n(&q->st,3u,__ATOMIC_RELEASE);}}
EXT static void rpt_tick(RcMem *m){
 uint32_t n=__atomic_load_n(&rpt_pend,__ATOMIC_ACQUIRE);if(!n)return;
 static const char t_a[]="report of ",t_ok[]=": sent, the report-server answered '",t_q[]="'",t_f[]=": the report-server could not be reached";
 uint8_t rp[16];clear(rp,sizeof(rp));int got=-1;
 if(nl_rep_ip){plat_sock f=nl_connect(nl_rep_ip,nl_rep_port);
  if(f!=PLAT_BADSOCK){if(nl_hello(m,f,"report-server")>0)got=nl_xchg(m,f,(const uint8_t*)rpt_line,n,rp,15);plat_sock_close(f);}}
 if(got>0){char c[2]={(char)((rp[0]>32&&rp[0]<127)?rp[0]:'?'),0};so_note(t_a,rpt_who,-1,t_ok);so_note(0,c,-1,t_q);}else so_note(t_a,rpt_who,-1,t_f);
 __atomic_store_n(&rpt_pend,0u,__ATOMIC_RELEASE);}
/* ===== end v7.78 rf13 (RPCN side) ===== */
/* v7.60 so01: PS3 f_365178 0x364fe4..0x365060: no profile (404) is asked again, 3 tries 100 ms apart */
static void pf_note(RcMem *m,const char *why);   /* v7.88 rf22 */
EXT static void pf_fetch(RcMem *m,uint32_t ip){u3x_pf_fetch(m,ip);}   /* r2 S05 C++ (private) */
/* ===== v7.64 pu01: profile PUT (PS3 f_364a80) ===== */
/* v7.194 C++: the upload (ND LZ packer, seal round trip, signed PUT, the queue) is u3x_pu_* in u3x_fixes.cpp */
static char pu_why[48] EXT_BSS;   /* v7.68 rf03: what the server said about the last PUT */
EXT static void pu_tick(RcMem *m){u3x_pu_tick(m);}
EXT static void pu_queue(const uint8_t *rec){u3x_pu_queue(rec);}   /* game thread (mp_publish) */
/* ===== end pu01 ===== */
/* v7.75 rf10: the server name from the configured DNS on this thread (host sockets): 5 tries of 3 s. 0 = no address */
EXT static uint32_t nl_dns(void){
 uint32_t dns=parse_ipv4(rp_val[RP_DNS]);if(!dns)return 0;
 static const char t_a[]="server address lookup (sign-in): no answer, asking again (try ",t_b[]=" of 5)",t_ok[]="server address lookup (sign-in): answered on try ",
  t_f[]="server address lookup (sign-in): no answer after 5 tries";
 for(int k=0;k<5;k++){
  if(k)so_note(t_a,0,k+1,t_b);
  plat_sock f=plat_sock_open(2,2,0);if(f==PLAT_BADSOCK)return 0;plat_sock_timeout(f,PLAT_SO_RCVTIMEO,3000);
  uint8_t q[80];int n=0;clear(q,sizeof(q));q[0]=0x55;q[1]=0x33;q[2]=1;q[5]=1;n=12;
  const char *h=rp_host;while(*h){int l=0;while(h[l]&&h[l]!='.')l++;q[n++]=(uint8_t)l;for(int i=0;i<l;i++)q[n++]=(uint8_t)h[i];h+=l;if(*h)h++;}
  q[n++]=0;q[n++]=0;q[n++]=1;q[n++]=0;q[n++]=1;
  if(plat_sock_sendto(f,q,n,dns,be16(53))<0){plat_sock_close(f);continue;}
  uint8_t d[512];int got=plat_sock_recvfrom(f,d,sizeof(d));plat_sock_close(f);
  if(got<12||d[0]!=0x55||d[1]!=0x33||(d[3]&15))continue;
  uint32_t an=(uint32_t)d[6]<<8|d[7];int o=12;while(o<got&&d[o])o+=d[o]+1;o+=5;uint32_t ip=0;
  for(uint32_t r=0;r<an&&o+12<=got;r++){if(d[o]&0xc0)o+=2;else{while(o<got&&d[o])o+=d[o]+1;o++;}
   uint32_t ty=(uint32_t)d[o]<<8|d[o+1],l=(uint32_t)d[o+8]<<8|d[o+9];o+=10;if(ty==1&&l==4&&o+4<=got){copy(&ip,d+o,4);break;}o+=(int)l;}
  if(ip){so_note(t_ok,0,k+1,0);return ip;}}
 so_note(t_f,0,-1,0);return 0;}
EXT static int nl_login(RcMem *m){
 return u3x_sign_in(m);}   /* v7.148 C++ */
/* report text (built on the thread, written by rp_tick): numbers, reply bytes and lengths only */
EXT static void nl_cat(RcMem *m,const char *t){while(*t&&m->rep_len<sizeof(m->rep)-1)m->rep[m->rep_len++]=*t++;}
EXT static void nl_dec(RcMem *m,uint32_t v){char d[12];int n=0;do{d[n++]=(char)('0'+v%10);v/=10;}while(v);while(n&&m->rep_len<sizeof(m->rep)-1)m->rep[m->rep_len++]=d[--n];}
EXT static void nl_hexb(RcMem *m,const uint8_t *p,uint32_t n){static const char hx[]="0123456789abcdef";for(uint32_t i=0;i<n&&m->rep_len<sizeof(m->rep)-3;i++){m->rep[m->rep_len++]=hx[p[i]>>4];m->rep[m->rep_len++]=hx[p[i]&15];m->rep[m->rep_len++]=' ';}}
EXT static void nl_ip(RcMem *m,uint32_t ip){for(int k=0;k<4;k++){nl_dec(m,(ip>>(8*k))&0xff);if(k<3)nl_cat(m,".");}}
EXT static void sm_hex32(RcMem *m,uint32_t v){nl_cat(m,"0x");for(int k=7;k>=0;k--){char s[2]={"0123456789abcdef"[(v>>(4*k))&15],0};nl_cat(m,s);}}   /* sm01 */
EXT static void nl_report(RcMem *m){
 m->rep_len=0;
 nl_cat(m,"u3 native login nl01: mode=");nl_cat(m,X.ec[64]?"raw (v7.39 path)":"native (PS3 1.19 sequence)");nl_cat(m," attempt=");nl_dec(m,X.ec[83]);
 nl_cat(m,"\nresult=");nl_dec(m,X.ec[66]);nl_cat(m,X.ec[66]==1?" OK":X.ec[66]==2?" no DNS / port check":X.ec[66]==3?" ticket-server connect failed":X.ec[66]==4?" hello not sent":X.ec[66]==5?" hello not answered with 0x22":X.ec[66]==6?" ticket not sent":X.ec[66]==7?" no reply to the ticket":X.ec[66]==8?" no u3-session.key (start the game from the launcher)":X.ec[64]?" (raw path: see RPCN status)":" not run");
 nl_cat(m," stage=");nl_dec(m,X.ec[65]);nl_cat(m," winsock=");nl_dec(m,X.ec[67]);
 nl_cat(m,"\ntable=");nl_cat(m,X.ec[68]==1?PLAT_DATA_DIR "/net18.bin":"default (DNS address, 6300/6303)");nl_cat(m," net18 bytes=");nl_dec(m,X.ec[69]);
 nl_cat(m," ticket-server=(masked):");nl_dec(m,X.ec[71]);nl_cat(m," session port=");nl_dec(m,X.ec[85]);
 nl_cat(m,"\nhello: sent ");nl_dec(m,X.ec[72]);nl_cat(m," bytes (0x11 ticket-server), reply ");nl_dec(m,X.ec[73]);nl_cat(m," bytes: ");nl_hexb(m,m->hello_rx,X.ec[73]>8?8:X.ec[73]);
 nl_cat(m,"\nticket: sent ");nl_dec(m,X.ec[76]);nl_cat(m," bytes (u16 BE size + ticket of ");nl_dec(m,X.ec[84]);nl_cat(m," bytes), reply ");nl_dec(m,X.ec[77]);nl_cat(m," bytes: ");nl_hexb(m,m->tk_rx,X.ec[77]>16?16:X.ec[77]);
 nl_cat(m,"\nreport-server: state ");nl_dec(m,X.ec[79]);nl_cat(m,X.ec[79]==0?" (not tried)":X.ec[79]==1?" (no connect)":X.ec[79]==2?" (hello refused)":X.ec[79]==3?" (is-banned sent, no reply)":" (reply)");
 if(m->ban_len){nl_cat(m," \"");for(uint32_t i=0;i<m->ban_len&&i<80;i++){char c=m->ban_rx[i];char s[2]={(c>=0x20&&c<0x7f)?c:'.',0};nl_cat(m,s);}nl_cat(m,"\"");}
 nl_cat(m,"\nservice id passed=");nl_dec(m,X.ec[82]);nl_cat(m," (1 EP9000-BCES01176_00, 2 UP9000-BCUS98233_00, 0 none)");
 nl_cat(m,"\nprofile GET (PS3 f_364f38, profiles/<id>/profile.86): state ");nl_dec(m,m->pf_state);nl_cat(m,m->pf_state==1?" record":m->pf_state==2?" no profile (defaults)":m->pf_state==3?" failed":" not run");
 nl_cat(m," stage=");nl_dec(m,X.ec[105]);nl_cat(m," http=");nl_dec(m,m->pf_http);nl_cat(m," reply=");nl_dec(m,X.ec[106]);nl_cat(m," body=");nl_dec(m,m->pf_body);nl_cat(m," decoded=");nl_dec(m,m->pf_dec);
 if(m->pf_state==1){nl_cat(m," xp=");nl_dec(m,X.ec[110]);nl_cat(m,"/");nl_dec(m,X.ec[111]);nl_cat(m," cash=");nl_dec(m,X.ec[112]);nl_cat(m," legacy=");nl_dec(m,X.ec[113]);}
 nl_cat(m," id=");nl_cat(m,m->me);nl_cat(m,"\n");   /* op01 */
 /* sm01 */
 nl_cat(m,"session manager (port ");nl_dec(m,X.ec[85]);nl_cat(m,"): stage ");nl_dec(m,X.ec[86]);nl_cat(m," result ");nl_dec(m,X.ec[87]);
 nl_cat(m,X.ec[87]==1?" OK (302 seen, 326 sent)":X.ec[87]==2?" connect failed":X.ec[87]==3?" hello 301 not sent":X.ec[87]==4?" no 16-byte reply to 301":X.ec[87]==5?" reply is not 302":X.ec[87]==7?" no u3-session.key (start the game from the launcher)":X.ec[87]==6?" hello2 326 not sent":" not run");
 nl_cat(m," winsock=");nl_dec(m,X.ec[95]);
 nl_cat(m,"\nhello 301: 48 bytes (id, 0, name as SceNpId), reply ");nl_dec(m,X.ec[88]);nl_cat(m," bytes: ");nl_hexb(m,m->sm_sh,X.ec[88]>16?16:X.ec[88]);
 nl_cat(m," id=");nl_dec(m,X.ec[89]);nl_cat(m," challenge=");sm_hex32(m,X.ec[90]);
 nl_cat(m,"\nhello2 326: sum=");sm_hex32(m,X.ec[91]);
 nl_cat(m,"; the socket stays open (non-blocking, ping 325 every 30 s from the tick); handshakes=");nl_dec(m,X.ec[92]);nl_cat(m," reconnect tries=");nl_dec(m,X.ec[93]);nl_cat(m," lost=");nl_dec(m,X.ec[94]);
 nl_cat(m,"\n");
 m->rep_login_len=m->rep_len;m->sm_dirty=1;m->rep_dirty=1;}
/* sw01: the live-session section, rebuilt after the login lines at most every 5 s (game thread, only while the login thread is done) */
EXT static void smn_catname(RcMem *m,uint32_t i){const char *p=smn_names;for(uint32_t k=1;k<i&&*p;p++)if(*p=='|')k++;char s[2]={0,0};for(;*p&&*p!='|';p++){s[0]=*p;nl_cat(m,s);}}
EXT static void smn_report(RcMem *m){
 if(!m->rep_login_len)return;
 m->rep_len=m->rep_login_len;int32_t st=m->sm_state;
 nl_cat(m,"session wire sw01: state ");nl_dec(m,(uint32_t)st);nl_cat(m,st==1?" live":st==2?" lost":st==3?" handshake":st==4?" given up (5 tries)":" none");
 if(X.ec[96])nl_cat(m," [cfg session=frames: community frames forced]");
 nl_cat(m," attached=");nl_dec(m,m->sm_attached);nl_cat(m," handshakes=");nl_dec(m,m->sm_hs);nl_cat(m," lost=");nl_dec(m,m->sm_lost);nl_cat(m," tries=");nl_dec(m,m->sm_tries);
 nl_cat(m,"\nbytes tx=");nl_dec(m,m->sm_txb);nl_cat(m," rx=");nl_dec(m,m->sm_rxb);nl_cat(m," updates=");nl_dec(m,m->sm_upd);nl_cat(m," tx pending=");nl_dec(m,m->sm_txlen);
 nl_cat(m," dropped sends=");nl_dec(m,m->sm_drop);nl_cat(m," tx full=");nl_dec(m,m->sm_full);nl_cat(m," bytes before Init=");nl_dec(m,m->sm_unsol);
 nl_cat(m,"\nlast error: winsock ");nl_dec(m,m->sm_err);nl_cat(m," at ");nl_cat(m,m->sm_errw==1?"send":m->sm_errw==2?"recv":m->sm_errw==3?"closed by the server":"-");
 nl_cat(m,"\nsent:");for(uint32_t i=1;i<27;i++)if(m->sm_txc[i]){nl_cat(m," ");nl_dec(m,300+i);nl_cat(m," ");smn_catname(m,i);nl_cat(m,"=");nl_dec(m,m->sm_txc[i]);}
 nl_cat(m,"\nreceived:");for(uint32_t i=1;i<27;i++)if(m->sm_rxc[i]){nl_cat(m," ");nl_dec(m,300+i);nl_cat(m," ");smn_catname(m,i);nl_cat(m,"=");nl_dec(m,m->sm_rxc[i]);}
 if(m->sm_base){uintptr_t b=m->sm_base;uint8_t *ms=LNB_SESS_MATCH(b);uint32_t c=0;for(int i=0;i<10;i++)if(lnb_member(ms,i)[0x25])c++;   /* sw06 */
  nl_cat(m,"\nstart: net state ");nl_dec(m,*(uint32_t*)(b+0x1b68810u));nl_cat(m," net+408=");nl_dec(m,*(uint32_t*)(b+0x17d5c58u+0x408));
  nl_cat(m," levels=");nl_dec(m,((int(*)(uintptr_t,int))(b+0x10ee0e0u))(b+0x1afcf10u,1)&255);nl_cat(m," abort=");nl_dec(m,*(uint8_t*)(b+0x16e7170u));
  nl_cat(m," netgame=");nl_dec(m,(uint32_t)*(int16_t*)(b+0x17cb060u+0x661c));nl_cat(m," room=");nl_dec(m,*(uint64_t*)(ms+0x18)!=0);nl_cat(m," members=");nl_dec(m,c);
  nl_cat(m," created=");nl_dec(m,ms[0xa1]);nl_cat(m," status=");nl_dec(m,*(uint32_t*)(b+0x17d5c58u+0x40));}
 nl_cat(m,"\nrooms in the last search=");nl_dec(m,m->sm_rooms);
 nl_cat(m," unknown ids=");nl_dec(m,m->sm_unk_n);if(m->sm_unk_n){nl_cat(m," last id=");nl_dec(m,m->sm_unk_id);nl_cat(m," len=");nl_dec(m,m->sm_unk_len);nl_cat(m," bytes: ");nl_hexb(m,m->sm_unk,m->sm_unk_len>16?16:m->sm_unk_len);}
 nl_cat(m,"\n");m->rep_dirty=1;}
/* per-frame (kind 16): ping, pending sends, the drain while nothing is attached, the bounded reconnect, the report */
EXT static void smn_tick(uintptr_t base){
 RcMem *m=rc_m;if(!m)return;int32_t now=loc_now(base);int32_t st=__atomic_load_n(&m->sm_state,__ATOMIC_ACQUIRE);m->sm_base=base;
 if(st==1&&!X.ec[96]){
  /* v7.317: the first ping 30 s after the handshake, as PS3 does (RPCS3 capture); some servers reset a session that
   * pings right after 326 */
  if(!m->sm_next_ping){m->sm_next_ping=now+30*OL_TICKS_S;if(!m->sm_next_ping)m->sm_next_ping=1;smn_flush(m);}
  else if(now-m->sm_next_ping>=0){uint32_t p=325;smn_send(&p,4);m->sm_next_ping=now+30*OL_TICKS_S;if(!m->sm_next_ping)m->sm_next_ping=1;}
  else smn_flush(m);
  if(!m->sm_attached&&m->sm_state==1){int r=plat_sock_recv(m->sm_fd,m->sm_rx,(int)sizeof(m->sm_rx),0);   /* PS3 has no socket before NetInit: count what comes */
   if(r>0){m->sm_unsol+=(uint32_t)r;m->sm_rxb+=(uint32_t)r;if(r>=4){uint32_t id=nl_be32(m->sm_rx);if(id>=301&&id<=326)m->sm_rxc[id-300]++;}m->sm_dirty=1;}
   else if(r==0)smn_lost(m,3);else{int e=plat_sock_err();if(e!=PLAT_EWOULDBLOCK){m->sm_err=(uint32_t)e;smn_lost(m,2);}}}}
 else if(st==2&&m->sm_ip){
  if(!m->sm_retry_at){m->sm_retry_at=now+10*OL_TICKS_S;if(!m->sm_retry_at)m->sm_retry_at=1;}
  else if(now-m->sm_retry_at>=0){
   if(m->sm_tries>=5){m->sm_state=4;m->sm_dirty=1;}
   else{m->sm_tries++;X.ec[93]++;m->sm_retry_at=0;m->sm_state=3;
    if(plat_thread(&sm_thread,m,0x40000)<0)m->sm_state=2;}}}
 if((m->sm_dirty||m->sm_attached)&&(rc_state==RC_READY||!rc_running)&&now-m->sm_rep_at>=0){m->sm_dirty=0;m->sm_rep_at=now+5*OL_TICKS_S;smn_report(m);}}
EXT static void pl_flush(ProfileState *s);
EXT static void nl_flush(ProfileState *s){
 pl_flush(s);   /* pl01: /data/u3-peer-link.txt */
 RcMem *m=rc_m;if(!m||!m->rep_dirty)return;m->rep_dirty=0;
 int64_t fd=plat_open(s,PLAT_DATA_DIR "/u3-native-login.txt",0x601,0600);if(fd<0)return;
 plat_write(s,(int)fd,m->rep,(uint64_t)m->rep_len);plat_close(s,(int)fd);}
EXT static const char *nl_fail_text(void){
 uint32_t r=X.ec[66];
 return r==2?"srv: no DNS":r==3?"srv: can't connect":r==4?"srv: hello not sent":r==5?"srv: hello refused":r==6?"srv: ticket not sent":r==7?"srv: ticket refused":"srv: failed";}
/* ===== end nl01 ===== */
/* ===== pl01 (scratch/peer-link): the direct peer link = PS3 1.19's NP signaling (f_39fc5c NP branch, its callback f_39f900, the
 * UDPP2P socket f_9492d4 on 3658) done RPCN's way, as RPCS3 does it (rpcn_client.cpp, signaling_handler.cpp, nt_p2p_port):
 *   - UDP 3658 (3659 if taken) opened by the online NetInit (pl_open from onb_netinit, after the 3233 socket). Every datagram
 *     carries RPCS3's 3-byte header {u16 LE virtual port, u8 flags}: vport 0 = server / signaling (flags 1 = signaling),
 *     vport 3233 = a b012 game packet. While the socket is open, gt_sendto / gt_pump go through it (pl_send / pl_recv), so
 *     the game traffic uses the NAT mapping the probe and the handshake opened.
 *   - address probe (RPCS3's 13-byte "ping" from the P2P port): {u8 1, u64 LE user id, u8[4] local IPv4} to the RPCN server's
 *     UDP 3657, every 5 s until the 9-byte answer {0,0,0, u8[4] public IPv4, u16 BE public port}, then every 20 s (keeps the
 *     mapping and RPCN's record alive). RequestSignalingInfos (cmd 27, npid C string) then returns that record for a player:
 *     {u8 error, u8[4] IPv4, u16 LE port} (RPCN hands out the local address when both sit behind the same public one).
 *   - signaling packets (72 bytes after the header): {'SIGN', u32 version 3, u64 sender stamp, u64 receiver stamp, u32
 *     command, u8[4] address, u16 port, SceNpId 36 (handle 16 + term + 3, opt 8, reserved 8), 2 pad}. Commands 0 ping, 1 pong,
 *     2 connect, 3 connect_ack, 4 confirm, 5 finished, 6 finished_ack. Both sides send connect every 0.5 s for 10 s; connect ->
 *     connect_ack (sender stamp echoed); connect_ack with our stamp -> confirm, ACTIVE, round trip; confirm -> ACTIVE; ACTIVE:
 *     ping every second, 10 s of silence = lost; finished -> finished_ack, closed. A packet's source replaces the stored
 *     address (the NAT's mapping is what counts), so the game packets' source lookup (gt_entry_by_addr) keeps matching.
 *   - the connection-manager entry (PS3's signaling callback): once ACTIVE the entries of that name get ip / port / handle 1,
 *     so b012's pump sends to them; lost / finished clears the handle. gt_conn_state reports 2 (f_d95734 ACTIVE).
 *   - lookups run on the RPCN thread: after the login it stays in pl_rc_idle (250 ms peeks, one queued cmd 27 at a time).
 *     A refused lookup (the other player has not probed yet / is offline) is retried every 3 s, ten times.
 *   - UPnP (cfg line "upnp=1"): a native thread does SSDP M-SEARCH, GETs the gateway description, POSTs AddPortMapping UDP
 *     3658 -> this PC (lease 0). v7.287: when the router refuses it with error 718 (ConflictInMappingEntry: external 3658
 *     already goes to another device on this LAN), it asks once more for external 3659 -> this PC's 3658. Joiners send
 *     CONNECT to the host's public address at 3658 and at 3659, and the replies leave through the same router entry, so
 *     the link works without touching the other device's mapping (never deleted or overwritten). Same-PC mode (local
 *     3659) asks for 3659 only. Best effort, result reported only (with the external port that got mapped).
 * Report /data/u3-peer-link.txt (every 2 s while something changes, written by nl_flush's frame): addresses masked ("set" /
 * "lan" / "none"), never a ticket or a password. Buffers live in RcMem (VirtualAlloc). Timers: engine clock 3 (loc_now).
 * v7.245 (C++ "v7.245 pl2" block of u3x_fixes.cpp): PS3 players on RPCS3. The link also runs while the game socket pump
 * does not (rc_auto_tick -> u3x_pl2_idle), RPCN's notification 12 is answered with INFO, RPCS3's INFO updates a known
 * player's address, RPCS3 players get RPCS3's 6-byte game header {u16 dst, u16 src, u16 flags} (PCs keep the 3-byte one),
 * and /data/u3-p2p-bind.txt (one IPv4 address, PC same-PC tests only) binds 3658 to that address.
 * v7.253 link (SPEC-link): the signaling state machine (RPCS3's timers and states, the 60-s dead rule, the PS3 handler's
 * connection-record updates) and the game-datagram forms (vport 1 for PS3 players and link v2 helpers) are C++, the
 * "v7.253 link" block of u3x_fixes.cpp; the points above about connect / ping / lost timings describe v7.252. The RPCN
 * address ping now goes every 5 s for the whole session (500 ms retries until answered). */
#define PLX __attribute__((section(".text.ext"),noinline,minsize))   /* size first: ext code room */
#define PLA __attribute__((section(".text.pl01a"),noinline,minsize))   /* v7.245: region A (region B, .text.ext, is full): code off the hot path */
static GtSock pl_sock EXT_BSS;
static uint8_t pl_on EXT_BSS;
#define PL_UPNP_AUTO 1   /* v7.110 link: 0 = UPnP only with cfg upnp=1, as before */
static void pl_say(uintptr_t base,RcMem *m,PlPeer *p,int kind);   /* v7.110 link: boot.log (after so_lput) */
enum{PMP_OFF,PMP_ASK,PMP_MAPPED,PMP_SILENT,PMP_REFUSED};   /* v7.297: RcMem.pmp_st (the gateway's port mapping, after pl_say) */
static void pl_pmp_open(RcMem *m);static void pl_pmp_tick(RcMem *m,int32_t now);static void pl_pmp_close(RcMem *m);static void pl_pmp_hint(RcMem *m);
PLAT_THREAD_ATTR static PLAT_THREAD_RET pl_upnp_thread(void *arg);
RPI uint64_t pl_us(uintptr_t base){return (uint64_t)(uint32_t)loc_now(base)*3333u;}
/* v7.253 link: the signaling state machine and the game datagrams are C++ (u3x_fixes.cpp "v7.253 link" block); here the
 * socket, the RPCN address ping, the report and the calls into it */
/* per frame (from pl_recv, once per clock tick): the address probe, the records' timers (C++), the INFO bursts, the report */
static void st_line(uintptr_t base,RcMem *m,int32_t now);   /* v7.90 rf24 */
PLX static void pl_tick(uintptr_t base,RcMem *m){
 int32_t now=loc_now(base);if(now==m->pl_now)return;m->pl_now=now;
 int ready=rc_state==RC_READY&&rc_running;
 pl_pmp_tick(m,now);   /* v7.297: the gateway's port mapping first: the probe below waits for its answer */
 if(m->uid&&m->rpcn_ip&&m->pmp_st!=PMP_ASK&&(!m->probe_at||now-m->probe_at>=0)){
  m->probe_at=now+OL_TICKS_S/2;if(!m->probe_at)m->probe_at=1;   /* v7.253 link: again in 500 ms until answered (pl_recv: then 5 s), as RPCS3 */
  uint8_t q[16];clear(q,16);q[0]=1;copy(q+1,&m->uid,8);copy(q+9,&m->lip,4);
  if(gt_sendto(&pl_sock,q,13,m->rpcn_ip,3657)>0){m->probe_tx++;m->pl_dirty=1;}}
 if(PL_UPNP_AUTO&&m->pl_want_up&&X.ec[97]!=2u&&!m->up_st&&plat_thread_ready()){m->up_st=1;if(plat_thread(&pl_upnp_thread,m,0x40000)<0)m->up_st=9;}
 {uint32_t u=m->up_st;if(u>=5u&&u!=m->up_said){m->up_said=u;pl_say(base,m,0,5);}}
 if(u3x_link_tick(base,now,ready))m->pl_want_up=1;   /* v7.253 link */
 st_line(base,m,now);   /* v7.90 rf24 */
 u3x_pl2_tick(&pl_sock,m->me,pl_us(base));   /* v7.245: INFO to the players RPCN said just looked us up */
 if(m->pl_dirty&&now-m->pl_rep_at>=0){m->pl_dirty=0;m->pl_rep_at=now+2*OL_TICKS_S;if(!m->pl_rep_at)m->pl_rep_at=1;m->pl_rep_dirty=1;}}
/* ---- the hooks (installed by pl_install while an account is signed in) ---- */
PLX __attribute__((used)) static int32_t pl_send(const void *b,uint32_t n,uint32_t ip,uint32_t port){
 if(!pl_on||!rc_m)return -2;return u3x_link_send(b,n,ip,port);}   /* v7.253 link */
PLX __attribute__((used)) static int32_t pl_recv(uintptr_t base,void *buf,uint32_t cap,uint32_t *ip,uint32_t *port){
 RcMem *m=rc_m;if(!pl_on||!m)return -2;
 pl_tick(base,m);uint8_t *b=(uint8_t*)buf;
 {int32_t k=u3x_link_held(base,b,cap,ip,port);if(k>0)return k;}   /* v7.253 link: kept while the pump was off */
 for(int g=0;g<64;g++){
  int32_t n=gt_recvfrom(&pl_sock,b,cap,ip,port);if(n<1)return -1;
  if(n<3){m->pl_drop++;continue;}
  if(b[0]==0&&b[1]==0){
   if(b[2]==1&&n==75)u3x_link_sig(base,b+3,*ip,*port);   /* v7.253 link */
   else if(n==9&&*ip==m->rpcn_ip){m->pub_ip=*(uint32_t*)(b+3);m->pub_port=be16(*(uint16_t*)(b+7));m->pub_ok=1;m->probe_rx++;m->pl_dirty=1;
    m->probe_at=m->pl_now+5*OL_TICKS_S;if(!m->probe_at)m->probe_at=1;}   /* v7.253 link: the next ping in 5 s */
   else m->pl_drop++;
   continue;}
  int32_t r=u3x_link_game_in(base,b,n,cap,*ip,*port);if(r>0)return r;}   /* v7.253 link: 0 kept for the pump, -1 dropped */
 return -1;}
PLX __attribute__((used)) static void pl_np(uintptr_t base,uint8_t *e,const char *name){   /* f_39fc5c NP branch: ActivateConnection(name) */
 if(!rc_m||!pl_on){*(uint32_t*)(e+0x2c)=0;*(uint16_t*)(e+0x30)=0;*(uint32_t*)(e+0x34)=0;return;}
 u3x_link_activate(base,e,name);}   /* v7.253 link */
PLX __attribute__((used)) static void pl_drop(const char *name){if(rc_m)u3x_link_terminate(name);}   /* f_39f24c: TerminateConnection (v7.253 link) */
PLAT_THREAD_ATTR static PLAT_THREAD_RET pl_upnp_thread(void *arg);
PLX __attribute__((used)) static void pl_open(uintptr_t base){
 RcMem *m=rc_m;if(!m||pl_sock.open)return;
 int32_t r=u3x_pl2_open(&pl_sock,3658);if(r<0){gt_close1(&pl_sock);r=u3x_pl2_open(&pl_sock,3659);m->pl_lport=r<0?0:3659;}else m->pl_lport=3658;   /* v7.245: on the test address when set */
 if(r<0){static const char t_s[]="peer link: no UDP socket (3658 and 3659 are both in use on this PC): no link to other players";
  gt_close1(&pl_sock);pl_on=0;m->pl_dirty=1;m->pl_rep_dirty=1;so_note(t_s,0,-1,0);return;}
 if(m->pl_lport==3659){static const char t_9[]="peer link: UDP 3658 is in use on this PC, the link uses 3659: a same-LAN RPCS3 cannot reach us";so_note(t_9,0,-1,0);}   /* v7.253 link R4 */
 for(int i=0;i<PL_MAX;i++)m->pl[i].st=PL_FREE;
 m->pl_pend=0;m->lip=u3x_pl2_lip(lnb_netctl_ip());m->probe_at=0;m->pub_ok=0;m->pl_now=0;m->pl_rep_at=0;pl_on=1;m->pl_dirty=1;
 m->pl_want_up=0;pl_pmp_open(m);   /* v7.297: the gateway is asked before the first RPCN probe */
 u3x_link_bind(m->pl,m->me,&pl_sock,&m->pl_rxc,&m->pl_dirty,(uint32_t)sizeof(PlPeer),m->pl_tx,m->pl_held);   /* v7.253 link */
 if(X.ec[97]==1u&&!m->up_st&&plat_thread_ready()){m->up_st=1;if(plat_thread(&pl_upnp_thread,m,0x40000)<0)m->up_st=9;}
 (void)base;}
PLX __attribute__((used)) static void pl_close(void){
 RcMem *m=rc_m;if(!pl_on||!m)return;
 u3x_link_close();   /* v7.253 link: FINISHED to pending / active links, records free */
 pl_pmp_close(m);   /* v7.297 */
 gt_close1(&pl_sock);pl_on=0;m->pub_ok=0;m->pl_dirty=1;m->pl_rep_dirty=1;}
#define PL_SET(v,f) do{void *fp;__asm__ volatile("leaq " #f "(%%rip),%0":"=r"(fp));*(void**)&(v)=fp;}while(0)
PLX static void pl_install(void){PL_SET(pl_send_fn,pl_send);PL_SET(pl_recv_fn,pl_recv);PL_SET(pl_np_fn,pl_np);PL_SET(pl_drop_fn,pl_drop);PL_SET(pl_open_fn,pl_open);PL_SET(pl_close_fn,pl_close);}
/* ---- the RPCN thread's idle loop: lookups (cmd 27) for queued peers, replies parsed, notifications dropped ---- */
PLX static void pl_rc_reply(RcMem *m,uint32_t sz){
 if(!m->pl_pend||m->pl_pend>PL_MAX)return;PlPeer *p=&m->pl[m->pl_pend-1];
 if(__atomic_load_n(&p->st,__ATOMIC_ACQUIRE)!=PL_LOOKUP_SENT)return;
 uint8_t err=m->pkt[15];uint32_t n=sz-16,ip=0,port=0;const uint8_t *d=m->pkt+16;p->lerr=err;p->lraw=n;
 if(!err){
  if(n==6){ip=*(const uint32_t*)d;port=*(const uint16_t*)(d+4);}
  else if(n>=8&&rc_le32(d)==n-4){   /* the handoff's length-prefixed form: {1: bytes ip} {2: {1: varint port}} */
   const uint8_t *q=d+4,*e=d+n;
   while(q<e){uint32_t tag=*q++;if(q>=e)break;uint32_t l=*q++;if(q+l>e)break;
    if(tag==10&&l==4)copy(&ip,q,4);
    else if(tag==18&&l>=2&&q[0]==8){uint32_t v=0,sh=0;for(uint32_t i=1;i<l&&sh<28;i++){v|=(uint32_t)(q[i]&127)<<sh;sh+=7;if(!(q[i]&128))break;}port=v;}
    q+=l;}}}
 u3x_link_lookup(p,err,ip,port);   /* v7.253 link: an error (NotFound) = pending without CONNECT; 0.0.0.0 = pending until the peer's packet */
 m->pl_dirty=1;}
static void srv_retry_tick(RcMem *m);   /* v7.75 rf10 */
static void srv_again_tick(RcMem *m);   /* v7.316 */
static void pf_retry_tick(RcMem *m);   /* v7.88 rf22 */
static void fz_tick(RcMem *m);   /* v7.90 rf24 */
PLX static void pl_rc_idle(RcMem *m){
 int32_t to;
 for(;;){
  if(__atomic_load_n(&rc_want,__ATOMIC_ACQUIRE))return;   /* v7.58 rc02: a restart was asked (rc_fd may already be closed) */
  if(!so_tx_drain(m))return;   /* v7.60 so01: AddFriend / SendMessage / SetPresence the game thread queued */
  pu_tick(m);   /* v7.64 pu01: the saved online profile to the server */
  srv_retry_tick(m);   /* v7.75 rf10 */
  srv_again_tick(m);   /* v7.316 */
  pf_retry_tick(m);   /* v7.88 rf22 */
  fz_tick(m);   /* v7.90 rf24 */
  ox_tick(m);rpt_tick(m);hb_tick(m);lbs_tick(m);   /* v7.78 rf13; v7.80 heartbeat; v7.81 leaderboards */
  if(!m->pl_pend){for(int i=0;i<PL_MAX;i++){PlPeer *p=&m->pl[i];if(__atomic_load_n(&p->st,__ATOMIC_ACQUIRE)!=PL_LOOKUP)continue;
    uint8_t q[0x28];uint32_t n=0;for(;n<0x23&&p->name[n];n++)q[n]=(uint8_t)p->name[n];q[n++]=0;
    if(!rc_request(m,27,q,n))return;
    m->pl_pend=(uint32_t)i+1;m->pl_pend_n=0;m->pl_lookups++;__atomic_store_n(&p->st,PL_LOOKUP_SENT,__ATOMIC_RELEASE);break;}}
  if(!plat_tls_pending(&m->tls)){
   uint8_t b;to=250;plat_sock_timeout(rc_fd,PLAT_SO_RCVTIMEO,to);int r=plat_sock_recv(rc_fd,&b,1,2);   /* MSG_PEEK */
   if(r==0)return;
   if(r<0){if(plat_sock_err()!=PLAT_ETIMEDOUT)return;
    if(m->pl_pend&&++m->pl_pend_n>=60){PlPeer *p=&m->pl[m->pl_pend-1];p->lerr=0xfe;__atomic_store_n(&p->st,PL_LOOKUP_FAIL,__ATOMIC_RELEASE);m->pl_pend=0;}   /* 15 s without the reply */
    continue;}}
  to=15000;plat_sock_timeout(rc_fd,PLAT_SO_RCVTIMEO,to);
  uint32_t c,sz;int t=rc_packet(m,&c,&sz);if(t<0)return;
  if(t==1&&c==27){pl_rc_reply(m,sz);m->pl_pend=0;}
  else if(t==2)so_notify(m,c,sz);   /* v7.60 so01: notifications into the friend list and the rings */
  else if(t==1)so_reply(m,c,sz);}}
/* ---- report ---- */
PLA static void pl_cat(RcMem *m,const char *t){while(*t&&m->pl_rep_len<sizeof(m->pl_rep)-1)m->pl_rep[m->pl_rep_len++]=*t++;}
PLA static void pl_dec(RcMem *m,uint32_t v){char d[12];int n=0;do{d[n++]=(char)('0'+v%10);v/=10;}while(v);while(n&&m->pl_rep_len<sizeof(m->pl_rep)-1)m->pl_rep[m->pl_rep_len++]=d[--n];}
PLA static const char *pl_scope(uint32_t ip){   /* masked: private range or not */
 if(!ip)return "none";uint8_t a=(uint8_t)ip,b=(uint8_t)(ip>>8);
 if(a==10||a==127||(a==192&&b==168)||(a==172&&(b&0xf0)==16)||(a==169&&b==254))return "lan";return "set";}
PLA static void pl_report(RcMem *m){
 m->pl_rep_len=0;
 pl_cat(m,"peer-link pl01: socket ");pl_cat(m,pl_on?"open port ":"closed port ");pl_dec(m,m->pl_lport);pl_cat(m," local address ");pl_cat(m,pl_scope(m->lip));
 pl_cat(m,"\nrpcn: ");pl_cat(m,rc_state==RC_READY&&rc_running?"ready":"down");pl_cat(m," user id ");pl_cat(m,m->uid?"set":"none");
 pl_cat(m,"\npublic address: ");if(m->pub_ok){pl_cat(m,pl_scope(m->pub_ip));pl_cat(m," port ");pl_cat(m,m->pub_port==m->pl_lport?"same":m->pmp_st==PMP_MAPPED&&m->pub_port==m->pmp_ext?"gateway-mapped":"mapped");}else pl_cat(m,"not yet");
 pl_cat(m," (probe sent ");pl_dec(m,m->probe_tx);pl_cat(m," answered ");pl_dec(m,m->probe_rx);pl_cat(m,")");
 pl_cat(m,"\nupnp: ");uint32_t u=m->up_st;
 pl_cat(m,X.ec[97]==2u?"off (cfg upnp=0)":u==0?"not started":u==1||u==2?"searching":u==3?"reading the gateway":u==4?"mapping":u==5?"mapped UDP ":
  u==9?"no thread":u==10?"no socket":u==11?"no gateway answered (SSDP)":u==12?"bad location":u==13?"description not read":u==14?"no WAN connection service":
  u==15?"no control URL":u==16?"no answer to AddPortMapping":"refused");
 if(u==5)pl_dec(m,m->up_ext);if(u>=16){pl_cat(m," http ");pl_dec(m,m->up_http);pl_cat(m," error ");pl_dec(m,m->up_err);}
 {uint32_t g=m->pmp_st;pl_cat(m,"\nnat-pmp: ");pl_cat(m,g==PMP_ASK?"asking":g==PMP_MAPPED?"mapped UDP ":g==PMP_SILENT?"no gateway answered":g==PMP_REFUSED?"refused, code ":"not asked");   /* v7.297 */
  if(g==PMP_MAPPED){pl_dec(m,m->pmp_ext);pl_cat(m," for local ");pl_dec(m,m->pl_lport);}else if(g==PMP_REFUSED)pl_dec(m,m->pmp_code);}
 if(m->pmp_strict)pl_cat(m,"\nnat: strict (another public port per destination)");   /* v7.298 */
 pl_cat(m,"\ncounters: sig in ");pl_dec(m,m->pl_sig_in);pl_cat(m," bad ");pl_dec(m,m->pl_sig_bad);pl_cat(m," game in ");pl_dec(m,m->pl_rxc);pl_cat(m," out ");pl_dec(m,m->pl_txc);
 pl_cat(m," dropped ");pl_dec(m,m->pl_drop);pl_cat(m," lookups ");pl_dec(m,m->pl_lookups);pl_cat(m,"/");pl_dec(m,m->pl_lookups_ok);
 pl_cat(m,"\npeers:\n");
 for(int i=0;i<PL_MAX;i++){PlPeer *p=&m->pl[i];int32_t st=p->st;if(st==PL_FREE)continue;
  pl_cat(m," ");pl_cat(m,p->name);pl_cat(m,": ");
  pl_cat(m,st==PL_LOOKUP||st==PL_LOOKUP_SENT?"looking up":st==PL_LOOKUP_FAIL?"lookup refused, retrying":st==PL_ADDR||st==PL_CONNECT?"connecting":
   st==PL_ACTIVE?"ACTIVE":st==PL_IDLE?"known, not activated":st==PL_CLOSING?"closing":"pending, no address");   /* v7.253 link */
  if(p->rpcs3)pl_cat(m," (PS3)");else if(p->v2)pl_cat(m," (link v2)");if(p->peer_act)pl_cat(m," peer activated");
  pl_cat(m," | lookup ");if(p->lraw||p->lerr){pl_cat(m,p->lerr?"error ":"ok len ");pl_dec(m,p->lerr?p->lerr:p->lraw);}else pl_cat(m,"-");
  pl_cat(m," tries ");pl_dec(m,p->tries);pl_cat(m," | address ");pl_cat(m,pl_scope(p->ip));if(p->src)pl_cat(m," (from its packet)");
  pl_cat(m," | sig sent ");pl_dec(m,p->tx);pl_cat(m," got ");pl_dec(m,p->rx);pl_cat(m," [");for(int k=0;k<7;k++){pl_dec(m,p->cmds[k]);pl_cat(m,k<6?" ":"]");}
  pl_cat(m," rtt ");pl_dec(m,(p->rtt+500)/1000);pl_cat(m," ms | game bytes out ");pl_dec(m,p->txg);pl_cat(m," in ");pl_dec(m,p->rxg);
  if(p->fail){pl_cat(m," | ");pl_cat(m,"the account server has no address for this player (not signed in there, or its probe never arrived)");}   /* v7.253 link: dead links are freed */
  pl_cat(m,"\n");}
 if(m->pl_lookups&&!m->pub_ok)pl_cat(m,"note: no public address yet, the other side cannot find us (UDP 3657 to the account server blocked?)\n");
 m->pl_rep_dirty=0;}
PLX static void pl_flush(ProfileState *s){
 RcMem *m=rc_m;if(!m||!m->pl_rep_dirty)return;pl_report(m);
 int64_t fd=plat_open(s,PLAT_DATA_DIR "/u3-peer-link.txt",0x601,0600);if(fd<0)return;
 plat_write(s,(int)fd,m->pl_rep,(uint64_t)m->pl_rep_len);plat_close(s,(int)fd);}
/* ---- UPnP (native thread, winsock): SSDP, description, AddPortMapping ---- */
PLA static int pl_up_find(const uint8_t *h,int n,const char *k,int from){
 int kl=rp_len(k);for(int i=from;i+kl<=n;i++){int j=0;for(;j<kl;j++){char a=(char)h[i+j],b=k[j];if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;if(a!=b)break;}if(j==kl)return i;}return -1;}
PLA static char *pl_udec(char *o,char *end,uint32_t v){char d[12];int n=0;do{d[n++]=(char)('0'+v%10);v/=10;}while(v);while(n&&o<end)*o++=d[--n];return o;}
PLA static char *pl_uip(char *o,char *end,uint32_t ip){for(int k=0;k<4;k++){o=pl_udec(o,end,(ip>>(8*k))&0xff);if(k<3&&o<end)*o++='.';}return o;}
PLA static int pl_up_url(const char *u,uint32_t *ip,uint32_t *port,char *path){   /* http://a.b.c.d[:port]/path */
 if(!rp_starts(u,"http://"))return 0;u+=7;char h[64];int n=0;while(*u&&*u!=':'&&*u!='/'&&n<63)h[n++]=*u++;h[n]=0;
 *ip=parse_ipv4(h);if(!*ip)return 0;*port=80;
 if(*u==':'){u++;uint32_t v=0;while(*u>='0'&&*u<='9')v=v*10+(uint32_t)(*u++-'0');*port=v;}
 n=0;while(*u&&*u!='\r'&&*u!='\n'&&*u!=' '&&*u!='<'&&*u!='"'&&n<0xfe)path[n++]=*u++;path[n]=0;if(!n){path[0]='/';path[1]=0;}
 return *port>0&&*port<0x10000;}
PLA static int pl_up_http(RcMem *m,uint32_t ip,uint32_t port,const char *req,int rl){   /* connect, send, read everything into up_buf */
 plat_sock f=plat_sock_open(2,1,0);if(f==PLAT_BADSOCK)return -1;int32_t to=5000;plat_sock_timeout(f,PLAT_SO_RCVTIMEO,to);plat_sock_timeout(f,PLAT_SO_SNDTIMEO,to);
 int n=-1;
 if(plat_sock_connect(f,ip,be16((uint16_t)port))>=0&&plat_sock_send(f,req,rl,0)==rl){n=0;for(;;){int r=plat_sock_recv(f,m->up_buf+n,(int)sizeof(m->up_buf)-1-n,0);if(r<=0)break;n+=r;if(n>=(int)sizeof(m->up_buf)-1)break;}}
 plat_sock_close(f);if(n>=0)m->up_buf[n]=0;return n;}
PLAT_THREAD_ATTR PLA static PLAT_THREAD_RET pl_upnp_thread(void *arg){
 RcMem *m=(RcMem*)arg;m->up_st=2;
 plat_sock u=plat_sock_open(2,2,17);if(u==PLAT_BADSOCK){m->up_st=10;return 0;}
 int32_t to=3000;plat_sock_timeout(u,PLAT_SO_RCVTIMEO,to);
 static const char ms[]="M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n\r\n";
 int got=-1;
 for(int t=0;t<2&&got<0;t++){plat_sock_sendto(u,ms,(int)sizeof(ms)-1,0xfaffffefu,be16(1900));
  for(int k=0;k<4;k++){int r=plat_sock_recvfrom(u,m->up_buf,(int)sizeof(m->up_buf)-1);if(r<=0)break;m->up_buf[r]=0;if(pl_up_find(m->up_buf,r,"location:",0)>=0){got=r;break;}}}
 plat_sock_close(u);if(got<0){m->up_st=11;return 0;}
 int i=pl_up_find(m->up_buf,got,"location:",0)+9;while(m->up_buf[i]==' ')i++;
 if(!pl_up_url((const char*)m->up_buf+i,&m->up_ip,&m->up_port,m->up_path)){m->up_st=12;return 0;}
 m->up_st=3;
 char req[0x600],*o=req,*end=req+sizeof(req)-1;
 o=fmt_append(o,end,"GET ");o=fmt_append(o,end,m->up_path);o=fmt_append(o,end," HTTP/1.1\r\nHost: ");o=pl_uip(o,end,m->up_ip);if(o<end)*o++=':';o=pl_udec(o,end,m->up_port);
 o=fmt_append(o,end,"\r\nConnection: close\r\n\r\n");
 int n=pl_up_http(m,m->up_ip,m->up_port,req,(int)(o-req));if(n<=0){m->up_st=13;return 0;}
 const char *svc="WANIPConnection:1";int s=pl_up_find(m->up_buf,n,svc,0);if(s<0){svc="WANPPPConnection:1";s=pl_up_find(m->up_buf,n,svc,0);}
 if(s<0){m->up_st=14;return 0;}
 int c=pl_up_find(m->up_buf,n,"<controlURL>",s);if(c<0){m->up_st=15;return 0;}c+=12;
 {int k=0;while(k<0xfe&&m->up_buf[c+k]&&m->up_buf[c+k]!='<')k++;copy(m->up_ctl,m->up_buf+c,(size_t)k);m->up_ctl[k]=0;}
 uint32_t cip=m->up_ip,cport=m->up_port;char path[0x100];
 if(rp_starts(m->up_ctl,"http://")){if(!pl_up_url(m->up_ctl,&cip,&cport,path)){m->up_st=15;return 0;}}else{int k=0;for(;k<0xfe&&m->up_ctl[k];k++)path[k]=m->up_ctl[k];path[k]=0;}
 m->up_st=4;
 /* external port: the local one; v7.287: on error 718 (external 3658 taken by another device) once more with 3659 */
 for(uint32_t ext=m->pl_lport;;ext=3659){
  char body[0x300],*b=body,*be=body+sizeof(body)-1;
  b=fmt_append(b,be,"<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:AddPortMapping xmlns:u=\"urn:schemas-upnp-org:service:");
  b=fmt_append(b,be,svc);b=fmt_append(b,be,"\"><NewRemoteHost></NewRemoteHost><NewExternalPort>");b=pl_udec(b,be,ext);
  b=fmt_append(b,be,"</NewExternalPort><NewProtocol>UDP</NewProtocol><NewInternalPort>");b=pl_udec(b,be,m->pl_lport);
  b=fmt_append(b,be,"</NewInternalPort><NewInternalClient>");b=pl_uip(b,be,m->lip);
  b=fmt_append(b,be,"</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>U3MP</NewPortMappingDescription><NewLeaseDuration>0</NewLeaseDuration></u:AddPortMapping></s:Body></s:Envelope>");
  o=req;o=fmt_append(o,end,"POST ");o=fmt_append(o,end,path);o=fmt_append(o,end," HTTP/1.1\r\nHost: ");o=pl_uip(o,end,cip);if(o<end)*o++=':';o=pl_udec(o,end,cport);
  o=fmt_append(o,end,"\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"urn:schemas-upnp-org:service:");o=fmt_append(o,end,svc);o=fmt_append(o,end,"#AddPortMapping\"\r\nConnection: close\r\nContent-Length: ");
  o=pl_udec(o,end,(uint32_t)(b-body));o=fmt_append(o,end,"\r\n\r\n");
  for(char *q=body;q<b&&o<end;q++)*o++=*q;
  n=pl_up_http(m,cip,cport,req,(int)(o-req));if(n<=0){m->up_st=16;break;}
  int h=pl_up_find(m->up_buf,n,"HTTP/1.",0);uint32_t code=0;if(h>=0)for(int k=h+9;k<n&&m->up_buf[k]>='0'&&m->up_buf[k]<='9';k++)code=code*10+(uint32_t)(m->up_buf[k]-'0');m->up_http=code;
  int ec=pl_up_find(m->up_buf,n,"<errorCode>",0);uint32_t e=0;if(ec>=0)for(int k=ec+11;k<n&&m->up_buf[k]>='0'&&m->up_buf[k]<='9';k++)e=e*10+(uint32_t)(m->up_buf[k]-'0');m->up_err=e;
  if(code==200){m->up_ext=ext;m->up_st=5;break;}
  if(e==718&&ext==3658&&m->pl_lport==3658)continue;
  m->up_st=17;break;}
 m->pl_dirty=1;return 0;}
/* ===== end pl01 ===== */
/* ===== v7.60 so01: RPCN notifications, NP Basic messages, presence, Add Friend, Naughty Dog's invite-server =====
 * See edits_v760_social.py for the PS3 1.19 / RPCS3 references. Threads: the RPCN thread (pl_rc_idle) parses notifications and
 * drains the send queue; the game thread (OnlineIfaceA calls, so_game_tick) queues and drains the rings; the invite worker
 * (iv_thread, started on first use) talks to the invite-server. Nothing here logs an address, a ticket or a credential. */
static const char SO_COMID[13]="NPWR01216_00";   /* PS3 1.19 f_32579c: retail 0x11cfdb1 (NPWR00795 0x11cfedd: beta / demo title ids, f_449a8) */
enum{SC_INV_TX,SC_INV_SRV,SC_INV_MSG,SC_INV_RX,SC_INV_ROWS,SC_MSG_TX,SC_MSG_ERR,SC_MSG_RX,SC_MSG_OTHER,SC_FRQ_RX,SC_FRQ_TX,SC_FRQ_ERR,SC_PRES_TX,SC_PRES_RX,
 SC_MSG_NOTIF,SC_LIST_SRV};   /* v7.61 so02: MessageReceived notifications seen, rows of the last invite-list that came from the invite-server */
PLX static int so_memcmp(const void *a,const void *b,uint32_t n){const uint8_t *x=(const uint8_t*)a,*y=(const uint8_t*)b;for(uint32_t i=0;i<n;i++)if(x[i]!=y[i])return 1;return 0;}
PLX static uint32_t so_slen(const char *s,uint32_t max){uint32_t n=0;while(n<max&&s[n])n++;return n;}
/* ---- v7.61 so02: boot.log lines. Any thread builds a line and queues it (so_lput); so_log (game thread) prints them. A category
 * line is queued only when it differs from the last one of that category (each category has one writer thread). Texts are arrays
 * (.rodata.ext); online ids only, never an address, ticket or credential. ---- */
enum{LG_INVLIST,LG_INVSEND,LG_MSGIN,LG_MSGOUT,LG_MSGDROP,LG_MSGERR,LG_PRESTX,LG_KEY};
static const char so_pfx[]="U3MP online: ",so_q[]="?",so_cp[]=")",so_num[]=" (#";
PLX static void so_c_(char *b,int *n,const char *t){while(*t&&*n<196)b[(*n)++]=*t++;}
PLX static void so_cn(char *b,int *n,const char *t,int max){if(!t)t=so_q;for(int i=0;i<max&&t[i]&&*n<196;i++){char c=t[i];b[(*n)++]=(c<32||c>126)?'?':c;}}
PLX static void so_cd(char *b,int *n,uint32_t v){char d[12];int k=0;do{d[k++]=(char)('0'+v%10);v/=10;}while(v);while(k&&*n<196)b[(*n)++]=d[--k];}
PLX static void so_cx(char *b,int *n,uint32_t v){if(*n>186)return;b[(*n)++]='0';b[(*n)++]='x';for(int s=28;s>=0;s-=4){uint32_t x=(v>>s)&15u;b[(*n)++]=(char)(x<10?'0'+x:'a'+x-10);}}
PLX static void so_lput(RcMem *m,int cat,const char *b,int n){
 if(!m)return;char t[200];if(n>199)n=199;copy(t,b,(uint32_t)n);t[n]=0;
 if(cat>=0){if(!so_memcmp(m->lg_last[cat],t,(uint32_t)n+1))return;copy(m->lg_last[cat],t,(uint32_t)n+1);}
 int got=0;for(int k=0;k<100000&&!got;k++)got=!__atomic_exchange_n(&m->lg_lock,1u,__ATOMIC_ACQUIRE);if(!got)return;
 uint32_t h=m->lg_h;if(h-__atomic_load_n(&m->lg_t,__ATOMIC_ACQUIRE)<16u){copy(m->lg[h&15u],t,(uint32_t)n+1);__atomic_store_n(&m->lg_h,h+1,__ATOMIC_RELEASE);}
 __atomic_store_n(&m->lg_lock,0u,__ATOMIC_RELEASE);}
/* a friend's presence as stored (RPCN thread): state, data, key, PS3 f_300538 fields, and what LIST_PSN_FRIENDS (f_350724) shows */
PLX static void so_pres_diag(RcMem *m,int i,int on,const uint8_t *com,const uint8_t *data,uint32_t dl){
 static const char t_fr[]="friend ",t_off[]=": offline",t_np[]=": online, no presence yet",t_ot[]=": online in another title (",
  t_in[]=": in U3, presence ",t_by[]=" bytes",t_key[]=", key ",t_ok[]=" ok",t_bad[]=" wrong, want ",t_act[]=", activity ",
  t_pty[]=", party ",t_cl[]=", closed ",t_md[]=", mode ",t_row[]="; row: ",t_camp[]="Campaign",t_onl[]="Online",
  t_use[]=" sends net key ",t_use2[]=": using it";
 if(i<0||i>=RC_MAXF)return;int in=on&&com&&!so_memcmp(com,SO_COMID,9);
 char b[200];int n=0;so_c_(b,&n,so_pfx);so_c_(b,&n,t_fr);so_cn(b,&n,m->fr[i],16);
 if(!on)so_c_(b,&n,t_off);
 else if(!com)so_c_(b,&n,t_np);
 else if(!in){so_c_(b,&n,t_ot);so_cn(b,&n,(const char*)com,9);so_c_(b,&n,so_cp);so_c_(b,&n,t_row);so_c_(b,&n,t_onl);}
 else{int ok=0;uint32_t k=0;so_c_(b,&n,t_in);so_cd(b,&n,dl);so_c_(b,&n,t_by);
  if(data&&dl>=9){k=nl_be32(data);ok=dl==0x60&&u3x_key_family_ok(k);so_c_(b,&n,t_key);so_cx(b,&n,k);
   if(ok)so_c_(b,&n,t_ok);else{uint32_t w=__atomic_load_n(&fr_key_v,__ATOMIC_RELAXED);so_c_(b,&n,t_bad);so_cx(b,&n,w?w:SO_NET_KEY);}
   so_c_(b,&n,t_act);so_cd(b,&n,data[4]);so_c_(b,&n,t_pty);so_cd(b,&n,data[5]);so_c_(b,&n,t_cl);so_cd(b,&n,data[7]);so_c_(b,&n,t_md);so_cd(b,&n,data[8]);}
  so_c_(b,&n,t_row);if(ok&&data[4]<4)so_c_(b,&n,t_act+2),so_cd(b,&n,data[4]);else so_c_(b,&n,t_camp);
  if(ok&&k!=(__atomic_load_n(&fr_key_v,__ATOMIC_RELAXED)?__atomic_load_n(&fr_key_v,__ATOMIC_RELAXED):SO_NET_KEY)){__atomic_store_n(&fr_key_v,k,__ATOMIC_RELAXED);   /* v7.66 rf01: a U3 friend's net version */
   char c[200];int cn=0;so_c_(c,&cn,so_pfx);so_c_(c,&cn,t_fr);so_cn(c,&cn,m->fr[i],16);so_c_(c,&cn,t_use);so_cx(c,&cn,k);so_c_(c,&cn,t_use2);so_lput(m,LG_KEY,c,cn);}}
 uint32_t h=2166136261u;for(int k=0;k<n;k++)h=(h^(uint8_t)b[k])*16777619u;
 if(m->fr_ph[i]==h)return;m->fr_ph[i]=h;so_lput(m,-1,b,n);}
/* a MessageReceived we did not take (RPCN thread); why: 1 unreadable, 2 another game's id, 3 mainType not GENERAL, 4 no data, 5 full */
PLX static void so_mdrop(RcMem *m,const char *from,int why,const uint8_t *com,uint32_t v){
 static const char t_m[]="message from ",t_d[]=" dropped: ",t_1[]="unreadable",t_2[]="another game's id ",t_3[]="mainType ",
  t_3b[]=" (only GENERAL 1 is a game message)",t_4[]="no game data (",t_4b[]=" bytes)",t_5[]="queue full";
 uint32_t c=++m->so_c[SC_MSG_OTHER];
 char b[200];int n=0;so_c_(b,&n,so_pfx);so_c_(b,&n,t_m);so_cn(b,&n,from,16);so_c_(b,&n,t_d);
 if(why==1)so_c_(b,&n,t_1);
 else if(why==2){so_c_(b,&n,t_2);so_cn(b,&n,(const char*)com,(int)(v<12?v:12));}
 else if(why==3){so_c_(b,&n,t_3);so_cd(b,&n,v);so_c_(b,&n,t_3b);}
 else if(why==4){so_c_(b,&n,t_4);so_cd(b,&n,v);so_c_(b,&n,t_4b);}
 else so_c_(b,&n,t_5);
 so_c_(b,&n,so_num);so_cd(b,&n,c);so_c_(b,&n,so_cp);so_lput(m,LG_MSGDROP,b,n);}
/* "message in / out 0x... from / to <id> (#n)" */
PLX static void so_mline(RcMem *m,int out,uint32_t type,const char *who,uint32_t c,int fail){
 static const char t_in[]="message in ",t_out[]="message out ",t_from[]=" from ",t_to[]=" to ",t_f1[]=": not sent, not signed in",
  t_f2[]=": not sent, send queue full";
 char b[200];int n=0;so_c_(b,&n,so_pfx);so_c_(b,&n,out?t_out:t_in);so_cx(b,&n,type);so_c_(b,&n,out?t_to:t_from);so_cn(b,&n,who,16);
 if(fail)so_c_(b,&n,fail==1?t_f1:t_f2);else{so_c_(b,&n,so_num);so_cd(b,&n,c);so_c_(b,&n,so_cp);}
 so_lput(m,out?LG_MSGOUT:LG_MSGIN,b,n);}
/* PS3 big-endian fields <-> PS4 little-endian; each swap is its own inverse */
PLX static void so_blob_swap(uint8_t *b){u3x_invite_blob_swap(b);}   /* r2 S09 C++ */   /* f_294888: {u32 key, pad, u64 party, NpId 0x14, pad, u64 time us} */
PLX static void so_msg_swap(uint32_t type,uint8_t *d,uint32_t n){u3x_np_message_swap(type,d,n);}   /* r2 S05 C++ (private) */
PLX static void so_pres_swap(uint8_t *d){u3x_presence_swap(d);}   /* f_300538; r2 S05 C++ (private) */
/* ---- protobuf (np2_structs.proto) ---- */
PLX static uint8_t *so_pv(uint8_t *o,uint64_t v){while(v>=0x80){*o++=(uint8_t)(v|0x80);v>>=7;}*o++=(uint8_t)v;return o;}
PLX static uint8_t *so_pb(uint8_t *o,uint32_t f,const void *p,uint32_t n){o=so_pv(o,(uint64_t)f<<3|2);o=so_pv(o,n);copy(o,p,n);return o+n;}
PLX static int so_pr(const uint8_t **p,const uint8_t *e,uint64_t *v){uint64_t x=0;for(int s=0;*p<e&&s<64;s+=7){uint8_t b=*(*p)++;x|=(uint64_t)(b&127)<<s;if(!(b&128)){*v=x;return 1;}}return 0;}
PLX static int so_pnext(const uint8_t **p,const uint8_t *e,uint32_t *f,uint64_t *v,const uint8_t **d){   /* *d set for length-delimited fields */
 uint64_t k;*d=0;*v=0;if(*p>=e||!so_pr(p,e,&k))return 0;*f=(uint32_t)(k>>3);uint32_t wt=(uint32_t)k&7u;
 if(wt==0)return so_pr(p,e,v);
 if(wt==2){if(!so_pr(p,e,v)||*v>(uint64_t)(e-*p))return 0;*d=*p;*p+=*v;return 1;}
 if(wt==1||wt==5){uint32_t w=wt==1?8u:4u;if((uint64_t)(e-*p)<w)return 0;*p+=w;return 1;}
 return 0;}
/* SendMessage (29) data: u32 LE size, SendMessageRequest{1 message, 2 npid}, message = MessageDetails{1 "NPWR01216_00",
 * 3 mainType {} (GENERAL 0), 4 subType {} (0), 8 data}: rpcn_client::send_message for _sceNpBasicSendMessage (msgId 0 left out) */
PLX static uint32_t so_msg_build(uint8_t *out,const char *to,uint32_t type,const uint8_t *data,uint32_t len){
 uint8_t raw[0x200],md[0x240];if(len>0x1fc||(len&&!data))return 0;
 raw[0]=(uint8_t)(type>>24);raw[1]=(uint8_t)(type>>16);raw[2]=(uint8_t)(type>>8);raw[3]=(uint8_t)type;if(len)copy(raw+4,data,len);so_msg_swap(type,raw+4,len);
 uint8_t *o=so_pb(md,1,SO_COMID,12);*o++=0x1a;*o++=2;*o++=0x08;*o++=1;*o++=0x22;*o++=0;o=so_pb(o,8,raw,len+4);   /* v7.66 rf01: mainType GENERAL = 1 */
 uint8_t *q=so_pb(out+4,1,md,(uint32_t)(o-md));q=so_pb(q,2,to,so_slen(to,16));
 uint32_t n=(uint32_t)(q-out-4);out[0]=(uint8_t)n;out[1]=(uint8_t)(n>>8);out[2]=(uint8_t)(n>>16);out[3]=(uint8_t)(n>>24);return n+4;}
/* SetPresence (51) data: comid (12), u32 LE size, SetPresenceRequest{1 title, 2 status, 4 data} (rpcn_client::send_presence);
 * det = the game's 0x190 details: title +0, status +0x80, data +0x100 (f_300538's 0x60 bytes, little-endian here), u64 size +0x180 */
PLX static uint32_t so_pres_build(uint8_t *out,const uint8_t *det){
 uint8_t d[0x80];uint64_t dl=*(const uint64_t*)(det+0x180);if(dl>0x80)dl=0x80;copy(d,det+0x100,(uint32_t)dl);if(dl==0x60)so_pres_swap(d);
 copy(out,SO_COMID,12);uint8_t *q=out+16;uint32_t tl=so_slen((const char*)det,0x7f),sl=so_slen((const char*)det+0x80,0x7f);
 if(tl)q=so_pb(q,1,det,tl);if(sl)q=so_pb(q,2,det+0x80,sl);if(dl)q=so_pb(q,4,d,(uint32_t)dl);
 uint32_t n=(uint32_t)(q-out-16);out[12]=(uint8_t)n;out[13]=(uint8_t)(n>>8);out[14]=(uint8_t)(n>>16);out[15]=(uint8_t)(n>>24);return n+16;}
/* ---- friend list (RPCN thread writes, game thread reads through rc_fr_pres's seqlock) ---- */
PLX static void so_fr_store(RcMem *m,int i,const char *name,int on,const uint8_t *com,const char *ti,const char *st,const uint8_t *data,uint32_t dl){
 uint8_t *pr=m->fr_pres[i];
 __atomic_fetch_add(&m->fr_seq,1u,__ATOMIC_ACQ_REL);
 if(name){clear(m->fr[i],RC_NAME);copy(m->fr[i],name,so_slen(name,RC_NAME-1));}
 m->on[i]=(uint8_t)(on!=0);clear(pr,0x190);
 if(on){int in=com&&!so_memcmp(com,SO_COMID,9);   /* RPCS3 get_friend_presence_*: same_context = comid == the game's */
  if(ti)copy(pr,ti,so_slen(ti,0x7f));if(st)copy(pr+0x80,st,so_slen(st,0x7f));
  if(in&&data&&dl&&dl<=0x80){copy(pr+0x100,data,dl);if(dl==0x60)so_pres_swap(pr+0x100);*(uint64_t*)(pr+0x180)=dl;}
  *(uint32_t*)(pr+0x188)=in?1u:2u;}
 __atomic_fetch_add(&m->fr_seq,1u,__ATOMIC_ACQ_REL);
 so_pres_diag(m,i,on,com,data,dl);}   /* v7.61 so02 */
PLX static void so_fr_drop(RcMem *m,int i){
 __atomic_fetch_add(&m->fr_seq,1u,__ATOMIC_ACQ_REL);
 int n=m->nfr;for(int k=i;k+1<n;k++){copy(m->fr[k],m->fr[k+1],RC_NAME);m->on[k]=m->on[k+1];copy(m->fr_pres[k],m->fr_pres[k+1],0x190);}
 m->nfr=n-1;__atomic_fetch_add(&m->fr_seq,1u,__ATOMIC_ACQ_REL);}
PLX static int so_fr_find(RcMem *m,const char *n){for(int i=0;i<m->nfr;i++)if(!lnb_strcmp(m->fr[i],n))return i;return -1;}
PLX static void so_ev_push(RcMem *m,uint8_t kind,const char *name){
 uint32_t h=m->ev_h;if(h-__atomic_load_n(&m->ev_t,__ATOMIC_ACQUIRE)>=32u)return;
 SoEv *e=&m->ev[h&31u];e->kind=kind;clear(e->name,0x24);copy(e->name,name,so_slen(name,0x23));__atomic_store_n(&m->ev_h,h+1,__ATOMIC_RELEASE);}
PLX static const char *so_str(const uint8_t **p,const uint8_t *e){const char *s=(const char*)*p;while(*p<e&&**p)(*p)++;if(*p>=e)return 0;(*p)++;return s;}
/* MessageReceived (10): sender, NUL, u32 LE size, MessageDetails (rpcn_client::handle_message); kept: U3's id, mainType GENERAL */
PLX static void so_on_message(RcMem *m,const uint8_t *p,const uint8_t *e){   /* v7.61 so02: every drop says why in boot.log */
 const char *from=so_str(&p,e);if(!from||e-p<4){so_mdrop(m,from,1,0,0);return;}uint32_t sz=rc_le32(p);p+=4;if(sz>(uint32_t)(e-p)){so_mdrop(m,from,1,0,0);return;}
 const uint8_t *q=p,*qe=p+sz,*com=0,*dat=0;uint64_t cl=0,dl=0;uint32_t mt=0;
 while(q<qe){uint32_t f;uint64_t v;const uint8_t *d;if(!so_pnext(&q,qe,&f,&v,&d)){so_mdrop(m,from,1,0,0);return;}
  if(f==1&&d){com=d;cl=v;}else if(f==8&&d){dat=d;dl=v;}
  else if(f==3&&d){const uint8_t *r=d,*re=d+v;uint32_t g;uint64_t x;const uint8_t *dd;while(r<re&&so_pnext(&r,re,&g,&x,&dd))if(g==1&&!dd)mt=(uint32_t)x;}}
 if(!com||cl<8||so_memcmp(com,SO_COMID,8)){so_mdrop(m,from,2,com,(uint32_t)cl);return;}   /* np_handler: strncmp(commId, context, 8) */
 if(mt>1u){so_mdrop(m,from,3,0,mt);return;}   /* v7.66 rf01: GENERAL is 1 (RPCS3); 0 = helpers v7.60..v7.65 */
 if(!dat||dl<4||dl>0x200){so_mdrop(m,from,4,0,(uint32_t)dl);return;}
 uint32_t h=m->msg_h;if(h-__atomic_load_n(&m->msg_t,__ATOMIC_ACQUIRE)>=16u){so_mdrop(m,from,5,0,0);return;}
 SoMsg *x=&m->msg[h&15u];clear(x->from,0x24);copy(x->from,from,so_slen(from,0x23));x->len=(uint32_t)dl;copy(x->d,dat,(uint32_t)dl);
 __atomic_store_n(&m->msg_h,h+1,__ATOMIC_RELEASE);uint32_t c=++m->so_c[SC_MSG_RX];so_mline(m,0,nl_be32(dat),from,c,0);}
/* notifications (rpcn_client::handle_friend_notification): 5 FriendQuery {name}, 6 FriendNew {u8 online, name}, 7 FriendLost
 * {name}, 8 FriendStatus {u8 online, u64 time, name}, 10 MessageReceived, 11 FriendPresenceChanged {name, comid[12], title, status,
 * comment, u32 size, data} */
/* v7.279: "<name> is online" / "<name> is now your friend" at the top right of the game window (the runtime's toast) */
PLX static void so_toast(const char *name,int added){static const char t_on[]=" is online",t_new[]=" is now your friend";
 char b[200];int n=0;so_c_(b,&n,name);so_c_(b,&n,added?t_new:t_on);b[n]=0;u3h_toast(b);}
PLX static void so_notify(RcMem *m,uint32_t type,uint32_t sz){
 const uint8_t *p=m->pkt+15,*e=m->pkt+sz;const char *nm;int i;
 if(type==0x7f01&&sz>15)u3x_lso_take(p,sz-15);   /* v7.312: its reason (the notice's text) */
 if(u3x_lso_note(type))return;   /* lso: the launcher signed out (its relay's own notification) */
 if(type==12){u3x_pl2_helper(p,(uint32_t)(e-p),m->me);return;}   /* v7.245: SignalingHelper, someone looked us up */
 if(type==5){if(so_str(&p,e))m->so_c[SC_FRQ_RX]++;return;}
 if(type==6){if(p>=e)return;uint8_t on=*p++;if(!(nm=so_str(&p,e)))return;i=so_fr_find(m,nm);
  if(i<0)so_toast(nm,1);   /* v7.279 */
  if(i<0&&m->nfr<RC_MAXF){i=m->nfr;so_fr_store(m,i,nm,on,0,0,0,0,0);m->nfr=i+1;}else if(i>=0)so_fr_store(m,i,0,on,0,0,0,0,0);
  m->so_rebuild=1;so_pres_force=1;return;}
 if(type==7){if(!(nm=so_str(&p,e)))return;i=so_fr_find(m,nm);if(i>=0)so_fr_drop(m,i);m->so_rebuild=1;so_pres_force=1;return;}
 if(type==8){if(e-p<9)return;uint8_t on=*p;p+=9;if(!(nm=so_str(&p,e)))return;i=so_fr_find(m,nm);if(i<0)return;
  if(on&&!m->on[i]&&rc_state==RC_READY)so_toast(nm,0);   /* v7.279: a friend came online (v7.324: not for the news replayed at sign-in) */
  so_fr_store(m,i,0,on,0,0,0,0,0);so_ev_push(m,on?1:0,nm);return;}   /* RPCS3: presence cleared on a status change */
 if(type==11){if(!(nm=so_str(&p,e))||e-p<12)return;const uint8_t *com=p;p+=12;
  const char *ti=so_str(&p,e),*st=ti?so_str(&p,e):0;if(!st||!so_str(&p,e)||e-p<4)return;uint32_t dl=rc_le32(p);p+=4;if(dl>(uint32_t)(e-p))return;
  i=so_fr_find(m,nm);if(i<0)return;so_fr_store(m,i,0,1,com,ti,st,p,dl);m->so_c[SC_PRES_RX]++;so_ev_push(m,1,nm);return;}
 if(type==10){m->so_c[SC_MSG_NOTIF]++;so_on_message(m,p,e);}}   /* v7.61 so02: counted, so "received 0" tells whether RPCN delivered any */
PLX static void so_reply(RcMem *m,uint32_t c,uint32_t sz){uint8_t er=sz>15?m->pkt[15]:0xffu;   /* error 28 = AlreadyFriend */
 if(c==29&&er)m->so_c[SC_MSG_ERR]++;else if(c==8&&er&&er!=28u)m->so_c[SC_FRQ_ERR]++;
 if(er&&(c==29||c==51||(c==8&&er!=28u))){   /* v7.61 so02: RPCN's ErrorType (rpcn_client error_to_explanation) */
  static const char t_r[]="RPCN refused ",t_29[]="SendMessage",t_51[]="SetPresence",t_8[]="AddFriend",t_e[]=" (error ";
  static uint32_t cnt EXT_BSS;char b[200];int n=0;so_c_(b,&n,so_pfx);so_c_(b,&n,t_r);so_c_(b,&n,c==29?t_29:c==51?t_51:t_8);so_c_(b,&n,t_e);so_cd(b,&n,er);
  so_c_(b,&n,so_cp);so_c_(b,&n,so_num);so_cd(b,&n,++cnt);so_c_(b,&n,so_cp);so_lput(m,LG_MSGERR,b,n);}}
/* ---- send queue: game thread (and nothing else) -> RPCN thread ---- */
PLX static int so_tx_push(RcMem *m,uint32_t cmd,const uint8_t *d,uint32_t n){
 if(n>sizeof(m->tx[0].d))return 0;
 int got=0;for(int k=0;k<100000&&!got;k++)got=!__atomic_exchange_n(&m->tx_lock,1u,__ATOMIC_ACQUIRE);if(!got)return 0;
 uint32_t h=m->tx_h;int ok=h-__atomic_load_n(&m->tx_t,__ATOMIC_ACQUIRE)<8u;
 if(ok){SoTx *t=&m->tx[h&7u];t->cmd=(uint16_t)cmd;t->n=(uint16_t)n;copy(t->d,d,n);__atomic_store_n(&m->tx_h,h+1,__ATOMIC_RELEASE);}
 __atomic_store_n(&m->tx_lock,0u,__ATOMIC_RELEASE);return ok;}
PLX static int so_tx_drain(RcMem *m){
 for(;;){uint32_t t=m->tx_t;if(t==__atomic_load_n(&m->tx_h,__ATOMIC_ACQUIRE))return 1;SoTx *x=&m->tx[t&7u];
  int ok=rc_request(m,x->cmd,x->d,x->n);__atomic_store_n(&m->tx_t,t+1,__ATOMIC_RELEASE);if(!ok)return 0;}}
PLX static int so_up(void){return rc_m&&rc_state==RC_READY&&rc_running;}
/* ---- OnlineIfaceA (game thread) ---- */
PLX static int32_t so_msg_send(uintptr_t base,const uint8_t *npid,uint32_t type,const void *data,uint32_t len){(void)base;
 RcMem *m=rc_m;if(!npid||!npid[0])return -1;if(!so_up()){if(m)so_mline(m,1,type,(const char*)npid,0,1);return -1;}   /* v7.61 so02: lines */
 uint8_t b[0x300];uint32_t n=so_msg_build(b,(const char*)npid,type,(const uint8_t*)data,len);
 if(!n||!so_tx_push(m,29,b,n)){m->so_c[SC_MSG_ERR]++;so_mline(m,1,type,(const char*)npid,0,2);return -1;}
 uint32_t c=++m->so_c[SC_MSG_TX];so_mline(m,1,type,(const char*)npid,c,0);return 0;}
PLX static void so_ivl_add(RcMem *m,const uint8_t *b){   /* an invite blob (little-endian) that came inside an 0x11d message */
 for(uint32_t k=0;k<m->ivl_n;k++)if(!so_memcmp(m->ivl[k],b,0x30))return;
 if(m->ivl_n>=10){for(uint32_t k=0;k+1<10;k++)copy(m->ivl[k],m->ivl[k+1],0x30);m->ivl_n=9;}
 copy(m->ivl[m->ivl_n++],b,0x30);}
PLX static int so_ivl_del(RcMem *m,const uint8_t *b){
 for(uint32_t k=0;k<m->ivl_n;k++)if(!so_memcmp(m->ivl[k],b,0x30)){for(uint32_t j=k;j+1<m->ivl_n;j++)copy(m->ivl[j],m->ivl[j+1],0x30);m->ivl_n--;return 1;}
 return 0;}
PLX static int32_t so_msg_event(uintptr_t base,uint8_t *npid,uint32_t *type,uint8_t *data,uint32_t max){(void)base;
 RcMem *m=rc_m;if(!m)return -1;
 uint32_t t=m->msg_t;if(t==__atomic_load_n(&m->msg_h,__ATOMIC_ACQUIRE))return -1;
 SoMsg *x=&m->msg[t&15u];uint32_t ty=nl_be32(x->d),n=x->len-4;uint8_t d[0x200];copy(d,x->d+4,n);so_msg_swap(ty,d,n);
 clear(npid,0x24);copy(npid,x->from,0x23);__atomic_store_n(&m->msg_t,t+1,__ATOMIC_RELEASE);
 if(ty==0x11du){m->so_c[SC_INV_RX]++;if(n==0x30)so_ivl_add(m,d);n=0;}   /* the poke as PS3 sends it (no data); a carried blob joins the list */
 if(n>max)n=max;copy(data,d,n);*type=ty;return (int32_t)n;}
PLX static int32_t so_fr_add(uintptr_t base,const uint8_t *npid,const char *msg){(void)base;(void)msg;   /* AddFriend (8): name; RPCN has no request text */
 RcMem *m=rc_m;if(!so_up()||!npid||!npid[0])return -1;
 uint8_t q[0x18];uint32_t n=so_slen((const char*)npid,16);copy(q,npid,n);q[n++]=0;
 if(!so_tx_push(m,8,q,n)){m->so_c[SC_FRQ_ERR]++;return -1;}m->so_c[SC_FRQ_TX]++;return 0;}
PLX static int32_t so_presence_set(uintptr_t base,const uint8_t *pres,uint32_t options){(void)base;(void)options;
 static const char t_s[]="presence sent: ",t_t[]="title only",t_k[]="key ",t_a[]=", activity ",t_p[]=", party ",t_c[]=", closed ",
  t_md[]=", mode ",t_n[]="presence not sent (not signed in)",t_q[]="presence not sent (send queue full)";
 RcMem *m=rc_m;char l[200];int ln=0;so_c_(l,&ln,so_pfx);
 if(!so_up()||!pres){if(m&&pres){so_c_(l,&ln,t_n);so_lput(m,LG_PRESTX,l,ln);}return -1;}
 uint8_t b[0x200];uint32_t n=so_pres_build(b,pres);
 if(!so_tx_push(m,51,b,n)){so_c_(l,&ln,t_q);so_lput(m,LG_PRESTX,l,ln);return -1;}m->so_c[SC_PRES_TX]++;
 const uint8_t *d=pres+0x100;so_c_(l,&ln,t_s);   /* v7.61 so02: what the friends get (the 0x60 bytes are little-endian here) */
 if(*(const uint64_t*)(pres+0x180)!=0x60)so_c_(l,&ln,t_t);
 else{so_c_(l,&ln,t_k);so_cx(l,&ln,*(const uint32_t*)d);so_c_(l,&ln,t_a);so_cd(l,&ln,d[4]);so_c_(l,&ln,t_p);so_cd(l,&ln,d[5]);
  so_c_(l,&ln,t_c);so_cd(l,&ln,d[7]);so_c_(l,&ln,t_md);so_cd(l,&ln,d[8]);}
 so_lput(m,LG_PRESTX,l,ln);return 0;}
PLX static int32_t so_fr_event(uintptr_t base,uint8_t *npid){(void)base;
 RcMem *m=rc_m;if(!m)return -1;uint32_t t=m->ev_t;if(t==__atomic_load_n(&m->ev_h,__ATOMIC_ACQUIRE))return -1;
 SoEv *e=&m->ev[t&31u];int32_t k=e->kind;clear(npid,0x24);copy(npid,e->name,0x23);__atomic_store_n(&m->ev_t,t+1,__ATOMIC_RELEASE);return k;}
EXT static int so_take_rebuild(void){RcMem *m=rc_m;if(!m||!m->so_rebuild)return 0;m->so_rebuild=0;return 1;}
/* ---- invite-server: PS3 f_94aad8 hello, f_949f88 / f_94a4b0 frames ---- */
/* v7.126 C++: the invite-server frames (u3x_frame_seal / u3x_frame_open, keyed with the player's session value) and base64 */
PLX static uint32_t iv_b64(char *o,const uint8_t *s,uint32_t n){return u3x_base64(o,s,n);}
/* f_325c1c 0x325dec..0x326044: strtok on "\n"; a line counts when it starts with '+', the row is the base64 after the first space
 * (stops at '=' or the end, skips \r); a '+' line without a space ends the parse. Rows big-endian, as sent. */
PLX static uint32_t iv_parse(char *t,uint8_t (*row)[0x30],uint32_t max){
 return u3x_invite_rows(t,row,max);}   /* v7.134 C++ */
/* one exchange: connect, hello "invite-server", one line, one reply frame. Reply length; -1 no connection / hello refused,
 * -2 hello answered but no valid reply. buf holds the reply at +0x14 (>= 0x840 bytes). */
PLX static int iv_exchange(RcMem *m,SoIv *q,uint8_t *buf){return u3x_invite_exchange(m,m->iv_host,m->iv_port,q->line,q->ln,buf,(uint64_t)(uintptr_t)q,m->so_c[SC_INV_TX]);}   /* r2 G16 C++ */
/* v7.69 rf04: "invite-list for <id>: <outcome>" (invite-server thread) */
PLX static void iv_list_line(RcMem *m,int n,const uint8_t *r,uint32_t rows){
 static const char t_a[]="invite-server answer to invite-list for ",t_x[]=": no connection",t_v[]=": no valid reply",t_b[]=": ",
  t_by[]=" bytes, ",t_pl[]=" '+' lines, ",t_rw[]=" rows, starts with '";
 char b[200];int k=0;so_c_(b,&k,so_pfx);so_c_(b,&k,t_a);so_cn(b,&k,(const char*)m->me,16);
 if(n==-1)so_c_(b,&k,t_x);else if(n<0)so_c_(b,&k,t_v);
 else{uint32_t pl=0;for(int i=0;i<n;i++)if(r[i]=='+'&&(i==0||r[i-1]=='\n'))pl++;
  so_c_(b,&k,t_b);so_cd(b,&k,(uint32_t)n);so_c_(b,&k,t_by);so_cd(b,&k,pl);so_c_(b,&k,t_pl);so_cd(b,&k,rows);so_c_(b,&k,t_rw);
  for(int i=0;i<n&&i<12&&r[i]!='\n'&&r[i]!=' ';i++){char c=(char)r[i];b[k++]=(c>32&&c<127)?c:'?';}
  if(k<199)b[k++]='\'';}
 so_lput(m,-1,b,k);}
PLAT_THREAD_ATTR __attribute__((minsize)) static PLAT_THREAD_RET iv_thread(void *arg){
 RcMem *m=(RcMem*)arg;uint8_t buf[0x840];
 for(;;){int any=0;
  for(int i=0;i<4;i++){SoIv *q=&m->iv[i];uint32_t one=1;
   if(!__atomic_compare_exchange_n(&q->st,&one,2u,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))continue;any=1;
   int n=iv_exchange(m,q,buf);q->rows=0;q->rn=n;q->r0=n>0?buf[0x14]:0;   /* v7.61 so02: for boot.log */
   if(n==-1){q->res=-1;m->iv_state=2;if(q->kind==2)iv_list_line(m,-1,buf,0);}   /* v7.69 rf04 */
   else{m->iv_state=1;q->res=0;if(n>=0&&q->kind==2){buf[0x14+n]=0;q->rows=iv_parse((char*)buf+0x14,q->row,12);}
    if(q->kind==2)iv_list_line(m,n,buf+0x14,q->rows);   /* v7.69 rf04 */
    if(q->kind==1&&(n<1||buf[0x14]!='+'))q->res=-2;}   /* an invite-send the server did not confirm with a '+' frame: the blob also goes in the poke */
   __atomic_store_n(&q->st,3u,__ATOMIC_RELEASE);}
  if(!any)plat_sleep_ms(50);}
 return 0;}
/* a request slot (game thread): kind 1 send, 2 list, 3 delete; blob little-endian (sent big-endian). done = no server step */
PLX static int so_iv_new(RcMem *m,uint32_t kind,const char *who,const uint8_t *blob,int done){
 for(int i=0;i<4;i++){SoIv *q=&m->iv[i];if(__atomic_load_n(&q->st,__ATOMIC_ACQUIRE))continue;
  q->kind=kind;q->rows=0;q->res=0;q->local=0;q->out=0;q->max=0;clear(q->to,0x24);copy(q->to,who,so_slen(who,16));
  if(blob)copy(q->blob,blob,0x30);
  if(done){__atomic_store_n(&q->st,3u,__ATOMIC_RELEASE);return i;}
  static const char k1[]="invite-send ",k2[]="invite-list ",k3[]="invite-delete ";   /* 0xdb6ef0 / 0xdb9748 / 0xdb9758 */
  char *o=q->line;const char *v=kind==1?k1:kind==2?k2:k3;
  while(*v)*o++=*v++;uint32_t an=so_slen(who,16);copy(o,who,an);o+=an;
  if(blob){uint8_t w[0x30];copy(w,blob,0x30);so_blob_swap(w);*o++=' ';o+=iv_b64(o,w,0x30);}
  *o++='\n';q->ln=(uint32_t)(o-q->line);
  if(!__atomic_load_n(&m->iv_thr,__ATOMIC_ACQUIRE)){if(!plat_thread_ready()||plat_thread(&iv_thread,m,0x20000)<0)return -1;m->iv_thr=1;}
  __atomic_store_n(&q->st,1u,__ATOMIC_RELEASE);return i;}
 return -1;}
/* v7.61 so02: "invite to <id> (key ...): <outcome>"; how: 0 stored ('+'), 1 not reachable earlier, 2 no connection, 3 no valid reply,
 * 4 a reply without '+' (first byte r0) */
PLX static void so_iv_line(RcMem *m,const char *to,const uint8_t *blob,int how,uint8_t r0){
 static const char t_i[]="invite to ",t_k[]=" (key ",t_0[]="): stored on the invite-server",t_1[]="): invite-server unreachable earlier",
  t_2[]="): invite-server not reachable",t_3[]="): invite-server gave no valid reply",t_4[]="): invite-server answered without '+' (first byte ",
  t_m[]=", sent inside an RPCN message";
 char b[200];int n=0;so_c_(b,&n,so_pfx);so_c_(b,&n,t_i);so_cn(b,&n,to,16);so_c_(b,&n,t_k);so_cx(b,&n,*(const uint32_t*)blob);
 so_c_(b,&n,how==0?t_0:how==1?t_1:how==2?t_2:how==3?t_3:t_4);if(how==4){so_cx(b,&n,r0);so_c_(b,&n,so_cp);}
 if(how)so_c_(b,&n,t_m);so_lput(m,LG_INVSEND,b,n);}
PLX static int32_t so_inv_fallback(RcMem *m,const uint8_t *target,const uint8_t *blob){   /* the blob inside an 0x11d message */
 if(so_msg_send(0,target,0x11du,blob,0x30)<0)return -1;m->so_c[SC_INV_MSG]++;return 0;}
PLX static int32_t so_inv_send(uintptr_t base,const uint8_t *target,const uint8_t *blob48){(void)base;
 RcMem *m=rc_m;if(!so_up()||!target||!target[0]||!blob48)return -1;m->so_c[SC_INV_TX]++;
 if(so_iv_new(m,1,(const char*)target,blob48,0)>=0)return 0;   /* v7.64 iv02: every request tries the invite-server */
 so_iv_line(m,(const char*)target,blob48,1,0);   /* v7.61 so02 */
 return so_inv_fallback(m,target,blob48);}
PLX static int32_t so_inv_list(uintptr_t base,const uint8_t *me,uint8_t *blobs,uint32_t max){(void)base;
 RcMem *m=rc_m;if(!m||!blobs||!me)return -1;
 int i=so_up()?so_iv_new(m,2,(const char*)me,0,0):-1;   /* v7.64 iv02 */
 if(i<0)i=so_iv_new(m,2,(const char*)me,0,1);if(i<0)return -1;
 m->iv[i].out=blobs;m->iv[i].max=max;return 0x5100+i;}
PLX static int32_t so_inv_delete(uintptr_t base,const uint8_t *me,const uint8_t *blob48){(void)base;
 RcMem *m=rc_m;if(!m||!me||!blob48)return -1;int local=so_ivl_del(m,blob48);
 int i=so_up()?so_iv_new(m,3,(const char*)me,blob48,0):-1;   /* v7.64 iv02 */
 if(i<0)i=so_iv_new(m,3,(const char*)me,blob48,1);if(i<0)return -1;
 m->iv[i].local=(uint32_t)local;if(!so_up())m->iv[i].res=local?0:-1;return 0x5100+i;}
PLX static int32_t so_inv_poll(uintptr_t base,int32_t t){(void)base;
 RcMem *m=rc_m;if(!m||t<0x5100||t>=0x5104)return -1;SoIv *q=&m->iv[t-0x5100];uint32_t st=__atomic_load_n(&q->st,__ATOMIC_ACQUIRE);
 if(st==1||st==2)return -2;if(st!=3||q->kind==1)return -1;int32_t r;
 if(q->kind==2){uint32_t c=0;
  for(uint32_t k=0;k<q->rows&&c<q->max;k++){uint8_t *o=q->out+(size_t)c*0x30;copy(o,q->row[k],0x30);so_blob_swap(o);c++;}
  for(uint32_t k=0;k<m->ivl_n&&c<q->max;k++){int dup=0;for(uint32_t j=0;j<c;j++)if(!so_memcmp(q->out+(size_t)j*0x30,m->ivl[k],0x30))dup=1;
   if(!dup){copy(q->out+(size_t)c*0x30,m->ivl[k],0x30);c++;}}
  m->so_c[SC_INV_ROWS]=c;m->so_c[SC_LIST_SRV]=q->rows;r=(int32_t)c;}
 else r=(q->res>=0||q->local)?0:-1;
 __atomic_store_n(&q->st,0u,__ATOMIC_RELEASE);return r;}
/* every frame (fr_tick): an invite-send the server did not take goes inside an 0x11d message */
EXT static void so_game_tick(uintptr_t base){u3x_invite_notice_tick(base, static_cast<uint32_t>(FR_CLOCK(base)), so_up());}
/* v7.61 so02: "invite list: R rows (S from the invite-server), kept K; dropped: own id a, key b (got .., want ..), a day old c;
 * kept but not a friend d; first dropped: <id> (<why>)" */
PLX static void so_inv_diag(uintptr_t base,uint32_t rows,uint32_t kept,uint32_t w1,uint32_t w2,uint32_t w3,uint32_t nf,uint32_t bad,const uint8_t *first,uint32_t fw){
 static const char t_l[]="invite list: ",t_r[]=" rows (",t_s[]=" from the server), kept ",t_d[]="; dropped: own id ",t_k[]=", key ",
  t_g[]=" (got ",t_w[]=", want ",t_a[]=", a day old ",t_nf[]="; kept but not a friend ",t_f[]="; first dropped: ",t_wk[]=" (key)",t_wa[]=" (age)",
  t_wo[]=" (own id)";
 RcMem *m=rc_m;if(!m)return;
 char b[200];int n=0;so_c_(b,&n,so_pfx);so_c_(b,&n,t_l);so_cd(b,&n,rows);so_c_(b,&n,t_r);so_cd(b,&n,m->so_c[SC_LIST_SRV]);so_c_(b,&n,t_s);
 so_cd(b,&n,kept);so_c_(b,&n,t_d);so_cd(b,&n,w3);so_c_(b,&n,t_k);so_cd(b,&n,w1);
 if(w1){so_c_(b,&n,t_g);so_cx(b,&n,bad);so_c_(b,&n,t_w);so_cx(b,&n,fr_key(base));so_c_(b,&n,so_cp);}
 so_c_(b,&n,t_a);so_cd(b,&n,w2);so_c_(b,&n,t_nf);so_cd(b,&n,nf);
 if(first){char nm[0x15];copy(nm,first+0x10,0x14);nm[0x14]=0;so_c_(b,&n,t_f);so_cn(b,&n,nm,0x14);so_c_(b,&n,fw==1?t_wk:fw==2?t_wa:t_wo);}
 so_lput(m,LG_INVLIST,b,n);}
/* v7.67 rf02: "U3MP online: <a><id><v><b>" (id and v optional: nm 0, v < 0) */
PLX static void so_note(const char *a,const char *nm,int32_t v,const char *b){
 RcMem *m=rc_m;if(!m)return;char t[200];int n=0;so_c_(t,&n,so_pfx);if(a)so_c_(t,&n,a);if(nm)so_cn(t,&n,nm,20);if(v>=0)so_cd(t,&n,(uint32_t)v);if(b)so_c_(t,&n,b);
 so_lput(m,-1,t,n);}
PLX static void so_install(OnlineIfaceA *o){
 o->presence_set=so_presence_set;o->fr_add=so_fr_add;o->fr_event=so_fr_event;o->msg_send=so_msg_send;o->msg_event=so_msg_event;
 o->inv_send=so_inv_send;o->inv_list=so_inv_list;o->inv_delete=so_inv_delete;o->inv_poll=so_inv_poll;
 o->lb_get=lbs_get;o->lb_range=lbs_range;o->lb_update=lbs_update;o->lb_poll=lbs_poll;}   /* v7.81 rf16: the community leaderboard-server */
/* ===== end so01 ===== */
static volatile uint8_t rc_srv EXT_BSS;
static volatile uint8_t srv_again EXT_BSS;   /* v7.316: the server sign-in again for Play Online: 1 asked, 2 running */
EXT static int rc_srv_ok(void){return rc_srv;}   /* v7.78 rf13 */
/* v7.58 rc02 (see edits_v758_reconnect_ws_exports.py): rc_relogin = this sign-in is RPCN-only (the server login, profile and
 * session of the last full sign-in are kept); rc_auto = 1 asked by the thread after a drop, 2 waiting until rc_auto_at;
 * rc_auto_n automatic sign-ins so far (5 at most, reset after 2 min signed in); rc_ok_sum = settings of the last good server
 * login (FNV-1a over the RPCN fields, no copy of them). */
static volatile uint8_t rc_relogin EXT_BSS,rc_auto EXT_BSS,rc_auto_n EXT_BSS;
static volatile uint32_t rc_ok_sum EXT_BSS;static int32_t rc_auto_at EXT_BSS,rc_ready_t0 EXT_BSS;
static uint32_t rc_cfg_sum(void){uint32_t h=2166136261u;for(int f=0;f<RP_FIELDS;f++){for(const char *v=rp_val[f];*v;v++)h=(h^(uint8_t)*v)*16777619u;h=(h^0xffu)*16777619u;}return h|1u;}
__attribute__((unused)) static int rc_srv_login(RcMem *m){   /* v7.39 raw path: no longer called (v7.57) */
 for(int w=0;w<80&&rp_st!=10&&rp_st!=0;w++){if(rp_st>=11)return 0;plat_sleep_ms(100);}
 if(!X.room[9]||rp_st!=10)return 0;
 plat_sock f=plat_sock_open(2,1,0);if(f==PLAT_BADSOCK)return 0;
 int32_t to=6000;plat_sock_timeout(f,PLAT_SO_RCVTIMEO,to);plat_sock_timeout(f,PLAT_SO_SNDTIMEO,to);
 int ok=0;
 if(plat_sock_connect(f,X.room[9],be16(6300))>=0){
  uint32_t tl=m->ticket_len;uint8_t *o=m->wbuf;o[0]=(uint8_t)(tl>>8);o[1]=(uint8_t)tl;for(uint32_t i=0;i<tl;i++)o[2+i]=m->ticket[i];
  if(plat_sock_send(f,o,(int)tl+2,0)==(int)tl+2){uint8_t r[16];int got=0;while(got<16){int k=plat_sock_recv(f,r+got,16-got,0);if(k<=0)break;got+=k;}X.room[12]=(uint32_t)got;ok=got==16;}}
 plat_sock_close(f);return ok;}
/* v7.75 rf10: a server sign-in that failed is tried again while RPCN stays up (RPCN thread, ~250 ms passes) */
static uint8_t srv_try EXT_BSS;static uint32_t srv_wait EXT_BSS;
EXT static int srv_retry_pending(void){return rc_srv==2&&rc_m&&rc_m->ticket_len&&srv_try<8&&rc_state==RC_READY;}   /* v7.77 rf12 */
static volatile uint32_t pf_want EXT_BSS;static uint32_t pf_tries EXT_BSS,pf_wait EXT_BSS;   /* v7.88 rf22 */
PLX static void pf_note(RcMem *m,const char *why){
 uint32_t st=__atomic_load_n(&m->pf_state,__ATOMIC_ACQUIRE);
 static const char t_p[]="profile download ",t_ok[]=": record received, HTTP ",t_n[]=": no profile yet (new account), HTTP ",
  t_f[]=": FAILED, HTTP ",t_x[]=" (0 = no connection or no reply)";
 char a[96];int n=0;for(const char *q=t_p;*q;)a[n++]=*q++;for(const char *q=why;*q&&n<60;)a[n++]=*q++;
 for(const char *q=st==1u?t_ok:st==2u?t_n:t_f;*q&&n<94;)a[n++]=*q++;a[n]=0;
 so_note(a,0,(int32_t)m->pf_http,st==3u?t_x:0);
 if(st>=2u){static const char t_s[]="  ... profile download step (7 HTTP 404 or sent, 8 seal refused, 10 empty reply, 11 version; v7.252) ";so_note(t_s,0,(int32_t)X.ec[105],0);}}
/* v7.110 link: the NAT type the session server lists for a member (party room, then match room); 255 = not a member */
PLX static uint32_t pl_nat(uintptr_t base,const char *name){
 for(int s=0;s<2;s++){uint8_t *ss=s?LNB_SESS_MATCH(base):LNB_SESS_PARTY(base);if(!*(uint64_t*)(ss+0x18))continue;
  for(int i=0;i<10;i++){uint8_t *mb=lnb_member(ss,i);if(mb[0x25]&&!lnb_strcmp((const char*)mb,name))return *(uint32_t*)(mb+0x30)&0xffu;}}
 return 255u;}
/* v7.110 link: one boot.log line per event of a link, never an address. kind 1 up, 2 no answer to connect (10 s; v7.253: the
 * CONNECT goes on), 3 dead (v7.253: 60 s without signaling, fail 2, or the peer's FINISHED, fail 3; records freed), was: lost
 * after it was up, 4 no address from the account server, 5 (p = 0) the UPnP result. */
PLX static void pl_say(uintptr_t base,RcMem *m,PlPeer *p,int kind){
 static const char t_a[]="peer link to ",t_u1[]=": up after (s) ",t_tr[]=", try ",t_rt[]=", round trip ms ",t_tx[]=", sent ",t_rx[]=" got ",
  t_op[]=", it answers from another port than the account server gave",t_oa[]=", it answers from another address than the account server gave",
  t_fp[]=", address taken from its own packets",
  t_no[]=": not up yet (CONNECT goes on until 60 s of silence), try ",t_s[]=" (",t_ad[]=" s): address ",t_k[]="known",t_u[]="unknown, lookup error ",t_sn[]=", same network",
  t_nat[]=", NAT type ours ",t_its[]=" its ",t_pub[]=", our public address ",t_pk[]="known, port kept",t_pc[]="known, port changed",t_pm[]="known, the gateway-mapped port",t_pn[]="unknown",
  t_un[]=", UPnP ",t_u0[]="not tried",t_ur[]="running",t_u5[]="mapped",t_uf[]="failed at step ",t_uo[]="off",
  t_l3[]=": dead after (s) ",t_w2[]=", 60 s without signaling: connection records freed (as PS3)",t_w3[]=", closed by the other side (FINISHED): connection records freed",t_gb[]=", game bytes out ",t_gi[]=" in ",
  t_na[]=": the account server has no address for this player (not signed in there, or its probe never arrived), lookup error ",
  t_p5[]="peer link: UPnP port mapping ",t_ok[]="made, UDP ",t_ht[]=", http ",t_er[]=", error ";
 char l[200];int n=0;int32_t now=loc_now(base);uint32_t u=m->up_st;
 so_c_(l,&n,so_pfx);
 if(kind==5){so_c_(l,&n,t_p5);if(u==5u){so_c_(l,&n,t_ok);so_cd(l,&n,m->up_ext);}else{so_c_(l,&n,t_uf);so_cd(l,&n,u);so_c_(l,&n,t_ht);so_cd(l,&n,m->up_http);so_c_(l,&n,t_er);so_cd(l,&n,m->up_err);}
  so_lput(m,-1,l,n);return;}
 uint32_t sec=p->t_first?(uint32_t)(now-p->t_first)/OL_TICKS_S:0;
 so_c_(l,&n,t_a);so_cn(l,&n,p->name,16);
 if(kind==1){so_c_(l,&n,t_u1);so_cd(l,&n,sec);so_c_(l,&n,t_tr);so_cd(l,&n,p->att+1);so_c_(l,&n,t_rt);so_cd(l,&n,(p->rtt+500)/1000);
  so_c_(l,&n,t_tx);so_cd(l,&n,p->tx);so_c_(l,&n,t_rx);so_cd(l,&n,p->rx);
  if(!p->ip0)so_c_(l,&n,t_fp);else if(p->ip!=p->ip0)so_c_(l,&n,t_oa);else if(p->port!=p->port0)so_c_(l,&n,t_op);}
 else if(kind==2){uint8_t a=(uint8_t)p->ip0,b=(uint8_t)(p->ip0>>8);
  so_c_(l,&n,t_no);so_cd(l,&n,p->att);so_c_(l,&n,t_s);so_cd(l,&n,sec);so_c_(l,&n,t_ad);
  if(p->ip0||p->ip)so_c_(l,&n,t_k);else{so_c_(l,&n,t_u);so_cd(l,&n,p->lerr);}
  if(p->ip0&&(a==10||(a==192&&b==168)||(a==172&&(b&0xf0)==16)||(a==169&&b==254)))so_c_(l,&n,t_sn);
  so_c_(l,&n,t_nat);so_cd(l,&n,pl_nat(base,m->me));so_c_(l,&n,t_its);so_cd(l,&n,pl_nat(base,p->name));
  so_c_(l,&n,t_pub);so_c_(l,&n,!m->pub_ok?t_pn:m->pub_port==m->pl_lport?t_pk:m->pmp_st==PMP_MAPPED&&m->pub_port==m->pmp_ext?t_pm:t_pc);   /* v7.297 */
  so_c_(l,&n,t_un);if(X.ec[97]==2u)so_c_(l,&n,t_uo);else if(!u)so_c_(l,&n,t_u0);else if(u<5u)so_c_(l,&n,t_ur);else if(u==5u)so_c_(l,&n,t_u5);else{so_c_(l,&n,t_uf);so_cd(l,&n,u);}
  so_c_(l,&n,t_tx);so_cd(l,&n,p->tx);so_c_(l,&n,t_rx);so_cd(l,&n,p->rx);}
 else if(kind==3){so_c_(l,&n,t_l3);so_cd(l,&n,p->t_act?(uint32_t)(now-p->t_act)/OL_TICKS_S:0);so_c_(l,&n,p->fail==3?t_w3:t_w2);
  so_c_(l,&n,t_gb);so_cd(l,&n,p->txg);so_c_(l,&n,t_gi);so_cd(l,&n,p->rxg);}
 else{so_c_(l,&n,t_na);so_cd(l,&n,p->lerr);}
 so_lput(m,-1,l,n);if(kind==3&&!p->rx&&!p->rxg)pl_pmp_hint(m);}   /* v7.297: after a link that died without one packet back */
/* ---- v7.297: a port mapping from the gateway on the internet route (NAT-PMP, RFC 6886) ----
 * Why: behind a VPN (or any NAT that gives one socket a different public port for every destination) the port RPCN records
 * for us (the one its probe arrived from) is good for RPCN only. Another player's CONNECT to it is dropped and ours leaves
 * from yet another port, so no link comes up unless the other side has an open port. UPnP does not help there: it maps on
 * the home router, which the VPN bypasses. A gateway that maps ports on request (a VPN's port forwarding, some routers)
 * keeps ONE public port for a mapped local port, for every destination, and lets everyone in.
 * What: at pl_open the gateway is asked for UDP <link port>: the address this PC uses towards the internet with its last
 * number set to 1, UDP 5351; 4 requests 250 ms apart, lifetime 120 s. The RPCN probe waits for the answer, because a mapping
 * does not change a flow the gateway already knows. Mapped: asked again at half the lifetime the gateway gave (it ends by
 * itself after the game closed). v7.298: RPCN still seeing another port than the mapped one (and than the local one) means
 * the gateway gives every destination its own outgoing port (strict NAT, measured on a VPN with port forwarding): the
 * mapping then opens the way in only, no player is told that port, and nothing here can change it. That is said once in
 * the log and in the report; the link stays on its port (v7.297 moved it to 3660 and back, which changed nothing).
 * No answer or a refusal: everything as before. cfg upnp=0 turns this off too. Game thread only;
 * never logs an address. */
PLA static void pl_pmp_line(RcMem *m,int kind,uint32_t a,uint32_t b){
 char l[200];int n=0;so_c_(l,&n,so_pfx);
 if(kind==0){so_c_(l,&n,"peer link: port mapping from the gateway (NAT-PMP) made, public UDP ");so_cd(l,&n,a);so_c_(l,&n," for local UDP ");so_cd(l,&n,b);}
 else if(kind==1){so_c_(l,&n,"peer link: the gateway refused a port mapping (NAT-PMP), code ");so_cd(l,&n,a);}
 else if(kind==2)so_c_(l,&n,"peer link: strict NAT: every destination sees another public port of this PC: players cannot reach it. VPN: set NAT type to moderate (port forwarding off) or keep the game out of it");
 else so_c_(l,&n,"peer link: nothing came back; maybe a VPN or strict NAT here (public port differs from the local one). VPN: set NAT type to moderate (port forwarding off) or keep the game out of it");
 so_lput(m,-1,l,n);}
PLA static void pl_pmp_send(RcMem *m){   /* map UDP <link port>, the public port wanted: the one we have, else the same number */
 uint32_t in=m->pl_lport,ex=m->pmp_ext?m->pmp_ext:in;
 uint8_t q[12]={0,1,0,0,(uint8_t)(in>>8),(uint8_t)in,(uint8_t)(ex>>8),(uint8_t)ex,0,0,0,120};
 plat_sock_send(m->pmp_sock,q,12,0);}
PLA static void pl_pmp_open(RcMem *m){
 m->pmp_st=PMP_OFF;m->pmp_ext=0;m->pmp_code=0;m->pmp_tries=0;m->pmp_at=0;m->pmp_hinted=0;m->pmp_strict=0;
 if(m->pl_lport!=3658u||!plat_sock_ready()||X.ec[97]==2u)return;   /* not in the same-PC test mode, not when 3658 was taken */
 plat_sock r=plat_sock_open(2,2,17);if(r==PLAT_BADSOCK)return;
 uint32_t src=0;if(plat_sock_connect(r,m->rpcn_ip?m->rpcn_ip:0x01010101u,be16(9))>=0)src=plat_sock_local(r);   /* a UDP connect sends nothing */
 plat_sock_close(r);
 uint8_t a=(uint8_t)src,b=(uint8_t)(src>>8);   /* a public address has no gateway to ask; x.x.x.1 is the gateway itself */
 if(!(a==10||(a==192&&b==168)||(a==172&&(b&0xf0)==16)||(a==100&&(b&0xc0)==64))||(src>>24)==1u)return;
 plat_sock s=plat_sock_open(2,2,17);if(s==PLAT_BADSOCK)return;
 if(plat_sock_connect(s,(src&0x00ffffffu)|0x01000000u,be16(5351))<0){plat_sock_close(s);return;}
 plat_sock_nonblock(s,1);m->pmp_sock=s;m->pmp_st=PMP_ASK;}
PLA static void pl_pmp_close(RcMem *m){if(m->pmp_st==PMP_ASK||m->pmp_st==PMP_MAPPED)plat_sock_close(m->pmp_sock);m->pmp_st=PMP_OFF;m->pmp_ext=0;}
PLA static void pl_pmp_hint(RcMem *m){   /* a link died without one packet back: say once why that is likely here */
 if(m->pmp_hinted||m->pmp_strict||!m->pub_ok||m->pub_port==m->pl_lport||(m->pmp_st==PMP_MAPPED&&m->pub_port==m->pmp_ext))return;
 m->pmp_hinted=1;pl_pmp_line(m,3,0,0);}
PLA static void pl_pmp_tick(RcMem *m,int32_t now){
 uint32_t st=m->pmp_st;if(st!=PMP_ASK&&st!=PMP_MAPPED)return;
 uint8_t p[16];
 for(int g=0;g<4;g++){
  if(plat_sock_recv(m->pmp_sock,p,16,0)<16)break;
  if(p[0]||p[1]!=129||(((uint32_t)p[8]<<8)|p[9])!=m->pl_lport)continue;
  uint32_t code=((uint32_t)p[2]<<8)|p[3],ext=((uint32_t)p[10]<<8)|p[11],life=((uint32_t)p[12]<<24)|((uint32_t)p[13]<<16)|((uint32_t)p[14]<<8)|p[15];
  if(code||!ext||!life){if(st!=PMP_ASK)continue;   /* a refused renewal: asked again in 30 s */
   m->pmp_code=code;m->pmp_st=PMP_REFUSED;plat_sock_close(m->pmp_sock);pl_pmp_line(m,1,code,0);m->pl_dirty=1;return;}
  uint32_t half=life/2;if(half>300u)half=300u;if(!half)half=1;
  m->pmp_at=now+(int32_t)(half*OL_TICKS_S);if(!m->pmp_at)m->pmp_at=1;
  if(st!=PMP_MAPPED||ext!=m->pmp_ext){m->pmp_ext=ext;m->pmp_st=st=PMP_MAPPED;pl_pmp_line(m,0,ext,m->pl_lport);m->pl_dirty=1;}}
 if(st==PMP_MAPPED&&m->pub_ok&&m->pub_port!=m->pmp_ext&&m->pub_port!=m->pl_lport&&!m->pmp_strict){   /* v7.298: another outgoing port per destination */
  m->pmp_strict=1;pl_pmp_line(m,2,0,0);m->pl_dirty=1;}
 if(m->pmp_at&&now-m->pmp_at<0)return;
 if(st==PMP_ASK&&m->pmp_tries>=4u){m->pmp_st=PMP_SILENT;plat_sock_close(m->pmp_sock);m->pl_dirty=1;return;}
 m->pmp_tries++;pl_pmp_send(m);
 m->pmp_at=now+(int32_t)(st==PMP_ASK?OL_TICKS_S/4:30*OL_TICKS_S);if(!m->pmp_at)m->pmp_at=1;}
/* v7.110 link: f_947d28(sub, 20.0) of the connection monitor's player loop (0x287200), plus: a player that timed out is
 * reported once, again only every 10 s (PS3 repeats the kick every frame until the server has removed the member) */
static int32_t gt_kick_at[32] EXT_BSS;
JPX static int gt_link_timeout(uintptr_t base,uint8_t *e){return u3x_link_timeout(base,e,gt_kick_at);}   /* r2 S06 */
PLX static void st_line(uintptr_t base,RcMem *m,int32_t now){
 static int32_t st_at EXT_BSS;static uint32_t st_rx EXT_BSS,st_tx EXT_BSS;   /* v7.90 rf24: the match line */
  if(!st_at)st_at=now+30*OL_TICKS_S;
  else if(now-st_at>=0){st_at=now+30*OL_TICKS_S;uint32_t rx=m->pl_rxc-st_rx,tx=m->pl_txc-st_tx;st_rx=m->pl_rxc;st_tx=m->pl_txc;
   for(int i=0;i<PL_MAX;i++){PlPeer *p=&m->pl[i];if(p->st!=PL_ACTIVE)continue;
    int32_t g=-1;for(int k=0;k<32;k++){uint8_t *e=lnb_cm_entry(base,k);if(e[4]&&!lnb_strcmp((const char*)(e+7),p->name)){g=gt_tm[k].rtt*2;break;}}
    static const char t_a[]="match link to ",t_b[]=": round trip ms (peer link) ",t_c[]=", (game layer) ",t_d[]=", game packets in/s ",
     t_e[]=", out/s ",t_f[]=", net clock offset ",t_g[]=", clock samples ",t_m[]="-";
    char l[200];int ln=0;so_c_(l,&ln,so_pfx);so_c_(l,&ln,t_a);so_cn(l,&ln,p->name,16);so_c_(l,&ln,t_b);so_cd(l,&ln,(p->rtt+500)/1000);
    so_c_(l,&ln,t_c);if(g>=0)so_cd(l,&ln,(uint32_t)g);else so_c_(l,&ln,t_m);so_c_(l,&ln,t_d);so_cd(l,&ln,rx/30);so_c_(l,&ln,t_e);so_cd(l,&ln,tx/30);
    so_c_(l,&ln,t_f);if((int32_t)X.eb[110]<0){so_c_(l,&ln,t_m);so_cd(l,&ln,(uint32_t)-(int32_t)X.eb[110]);}else so_cd(l,&ln,X.eb[110]);
    so_c_(l,&ln,t_g);so_cd(l,&ln,(uint32_t)gt_nsmp);so_lput(m,-1,l,ln);}}
}
static uint32_t fz_last EXT_BSS,fz_same EXT_BSS,fz_said EXT_BSS;
PLX static void fz_cat(char *t,uint32_t *n,const char *s){while(*s&&*n<500)t[(*n)++]=*s++;}
PLX static void fz_dec(char *t,uint32_t *n,uint32_t v){char d[12];int k=0;do{d[k++]=(char)('0'+v%10);v/=10;}while(v);while(k&&*n<500)t[(*n)++]=d[--k];}
PLX static void fz_tick(RcMem *m){   /* v7.90 rf24: called every <= 250 ms; 40 calls (about 10 s) without a game frame = frozen */
 (void)m;uint32_t f=bc_frames;
 if(f!=fz_last){fz_last=f;fz_same=0;fz_said=0;return;}
 if(!f||fz_said||++fz_same<40)return;
 fz_said=1;char t[512];uint32_t n=0;
 static const char s1[]="U3MP freeze note: no game frame for 10 s. net state ",s2[]="; net code step ",
  s3[]=" (0 not in the packet code, 2 in the packet pump after a packet, 3 applying a game packet events)",s4[]="; last packet type ",
  s5[]="; game packets applied ",s6[]="; packets in ",s7[]="; last server message ",s8[]="; frames seen ",s9[]={13,10,0};
 fz_cat(t,&n,s1);fz_dec(t,&n,bc_ns);fz_cat(t,&n,s2);fz_dec(t,&n,bc_where);fz_cat(t,&n,s3);
 fz_cat(t,&n,s4);fz_dec(t,&n,bc_type);fz_cat(t,&n,s5);fz_dec(t,&n,bc_reads);
 fz_cat(t,&n,s6);fz_dec(t,&n,X.eb[98]);fz_cat(t,&n,s7);fz_dec(t,&n,X.eb[136]);
 fz_cat(t,&n,s8);fz_dec(t,&n,f);fz_cat(t,&n,s9);
 static const char path[]="analysis/big3-ps4_Shipping/u3mp-freeze.txt";
 plat_diag_append(path,t,n);
 static const char t_f[]="freeze note written (analysis/big3-ps4_Shipping/u3mp-freeze.txt)";so_note(t_f,0,-1,0);}
PLX static void pf_retry_tick(RcMem *m){
 uint32_t st=__atomic_load_n(&m->pf_state,__ATOMIC_ACQUIRE);
 if(st!=3u){if(st==1u||st==2u)pf_tries=0;return;}
 if(rc_srv!=1||!m->me[0]||!X.room[9])return;
 uint32_t w=__atomic_exchange_n(&pf_want,0u,__ATOMIC_ACQ_REL);
 if(!w)return;   /* v7.252: no timed retries (PS3: a failed download is loaded again only when Play Online is pressed again) */
 pf_wait=0;pf_tries++;
 pf_fetch(m,X.room[9]);
 static const char t_r[]="retry";pf_note(m,t_r);}
PLX static void srv_retry_tick(RcMem *m){
 if(rc_srv!=2||!m->ticket_len||srv_try>=8)return;
 if(++srv_wait<60)return;srv_wait=0;srv_try++;
 static const char t_a[]="server sign-in failed earlier: trying again (try ",t_b[]=" of 8)",t_ok[]="server sign-in worked on try ",t_no[]="server sign-in failed again on try ";
 so_note(t_a,0,(int32_t)srv_try,t_b);
 if(rp_st>=11)rp_st=1;
 int done=nl_login(m);
 if(done){rc_srv=1;rc_ok_sum=rc_cfg_sum();so_note(t_ok,0,(int32_t)srv_try,0);srv_try=0;}
 else so_note(t_no,0,(int32_t)srv_try,0);
 nl_report(m);}
/* v7.316: the server sign-in again when the player picks Play Online, before the game's live data is downloaded, as
 * PS3 1.19's NetInit does it there (ticket, net18.bin, ticket-server, then the downloads): a community server may serve
 * its live data only for a few minutes to an address whose ticket its ticket-server took. The ticket of the sign-in is
 * used again. A failure goes to the retries above; the download runs either way. */
PLX static void srv_again_tick(RcMem *m){
 if(__atomic_load_n(&srv_again,__ATOMIC_ACQUIRE)!=1)return;
 __atomic_store_n(&srv_again,2,__ATOMIC_RELEASE);
 if(rc_srv==1&&m->ticket_len){
  static const char t_ok[]="server sign-in again for Play Online: done",t_no[]="server sign-in again for Play Online: failed";
  if(rp_st>=11)rp_st=1;
  int done=nl_login(m);
  if(done){rc_ok_sum=rc_cfg_sum();so_note(t_ok,0,-1,0);}
  else{rc_srv=2;srv_try=0;srv_wait=0;so_note(t_no,0,-1,0);}
  nl_report(m);}
 __atomic_store_n(&srv_again,0,__ATOMIC_RELEASE);}
PLAT_THREAD_ATTR static PLAT_THREAD_RET rc_thread(void *arg){
 RcMem *m=(RcMem*)arg;int32_t res=RC_E_LOST;uint32_t rip=0;int rl=rc_relogin,ready=0;   /* v7.58 rc02: rl = RPCN-only sign-in */
 rc_state=RC_CONNECT;m->nfr=0;plat_tls_reset(&m->tls);
 if(!rl){m->ticket_len=0;X.ec[65]=0;X.ec[66]=0;X.ec[82]=0;m->pf_state=0;}   /* nl01, op01 (rc02: kept on an RPCN-only sign-in) */
 if(plat_resolve(rc_host,&rip)<0){res=RC_E_DNS;X.room[14]=(uint32_t)plat_sock_err();goto out;}
 m->rpcn_ip=rip;   /* pl01: the address probe's destination (UDP 3657) */
 rc_plain=0;rc_rvia=0;
 if(rc_rport&&!rc_rdead){plat_sock f=plat_sock_open(2,1,0);   /* v7.89 rf23: the launcher's session (127.0.0.1) */
  if(f!=PLAT_BADSOCK&&plat_sock_connect(f,0x0100007fu,be16(rc_rport))>=0){rc_fd=f;rc_rvia=1;}
  else{if(f!=PLAT_BADSOCK)plat_sock_close(f);if(u3x_lso_active()){res=RC_E_CONN;goto out;}rc_rdead=1;   /* lso: signed out in the launcher: no sign-in of our own */
   static const char t_g[]="RPCN: the launcher's session is not there (launcher closed?): signing in directly";so_note(t_g,0,-1,0);}}
 if(rc_rvia){rc_plain=1;rc_state=RC_TLS;plat_sock_timeout(rc_fd,PLAT_SO_RCVTIMEO,30000);plat_sock_timeout(rc_fd,PLAT_SO_SNDTIMEO,10000);
  if(!rc_wr(m,(const uint8_t*)rc_rkey,32)){res=RC_E_CONN;goto out;}}
 else{
 {plat_sock f=plat_sock_open(2,1,0);if(f==PLAT_BADSOCK){res=RC_E_CONN;goto out;}rc_fd=f;
  if(plat_sock_connect(f,rip,be16(31313))<0){X.room[14]=(uint32_t)plat_sock_err();res=RC_E_CONN;goto out;}}
 rc_state=RC_TLS;if(!plat_tls_handshake(&m->tls,rc_fd,rc_host)){res=RC_E_TLS;goto out;}}
 {uint32_t c,sz;int t=rc_packet(m,&c,&sz);if(t!=3){if(t==2){if(c==0x7f01)u3x_lso_take(m->pkt+15,sz-15);u3x_lso_note(c);}res=RC_E_LOST;goto out;}}   /* ServerInfo (lso: or the launcher's "signed out") */
 rc_state=RC_LOGIN;
 if(!rc_is_derived(rp_val[RP_PASS])){char d[72];rc_derive(rp_val[RP_PASS],d);rp_set(RP_PASS,d,64);clear(d,sizeof(d));rc_dirty=1;}   /* x034 */
 {uint8_t q[200];uint32_t n=0;for(int f=RP_ID;f<=RP_TOKEN;f++){const char *v=rp_val[f];while(*v&&n<190)q[n++]=(uint8_t)*v++;q[n++]=0;}
  int ok=rc_request(m,0,q,n);clear(q,sizeof(q));if(!ok)goto out;}
 {uint32_t sz;if(!rc_wait_reply(m,0,&sz)||sz<16)goto out;
  uint8_t er=m->pkt[15];X.room[14]=er;
  if(er){res=er==6?RC_E_DUP:er==7?RC_E_NAME:er==8?RC_E_PASS:er==9?RC_E_TOKEN:RC_E_LOGIN;goto out;}
  int k=0;for(;k<RC_NAME-1&&rp_val[RP_ID][k];k++)m->me[k]=rp_val[RP_ID][k];m->me[k]=0;rc_parse_login(m,sz);
  if(rc_rvia){static const char t_v[]="RPCN: signed in through the launcher's session (no second sign-in)";so_note(t_v,0,-1,0);}
  onp_src.rec=m->pf_rec;onp_src.state=&m->pf_state;__atomic_store_n(&onp_src.name,(const char*)m->me,__ATOMIC_RELEASE);}   /* op01 */
 rc_state=RC_TICKET;
 /* x036: PS3 1.19 NetInit f_2966f0: ticket from NP, then ticket-server: {u16 BE size, ticket}, 16 bytes back (0x296e78..0x296ec4; the reply is only checked, the connection closes).
  * The service id is the one this region's 1.19 asks for; the EU one first (the server's build is EU), then the US one if the server says no. */
 if(!rl){rc_srv=0;srv_try=0;srv_wait=0;   /* rc02: an RPCN-only sign-in keeps the server login, the profile and the session; v7.75 rf10 */
 {int done=0;
  for(int v=0;v<2&&!done;v++){
   uint8_t q[32];uint32_t n=0;const char *sv=v?"UP9000-BCUS98233_00":"EP9000-BCES01176_00";while(*sv)q[n++]=(uint8_t)*sv++;q[n++]=0;q[n++]=0;q[n++]=0;q[n++]=0;q[n++]=0;
   uint32_t sz;if(!rc_request(m,28,q,n)||!rc_wait_reply(m,28,&sz))goto out;X.room[14]=m->pkt[15];if(sz<20||m->pkt[15]){res=RC_E_TICKET;goto out;}
   uint32_t tl=rc_le32(m->pkt+16);if(tl>sizeof(m->ticket)||tl+20>sz){res=RC_E_TICKET;goto out;}for(uint32_t i=0;i<tl;i++)m->ticket[i]=m->pkt[20+i];m->ticket_len=tl;X.room[15]=tl;
   done=nl_login(m);if(done)X.ec[82]=(uint32_t)v+1;}   /* nl01: PS3's hello + ticket (v7.57: the v7.39 raw send is gone) */
  rc_srv=done?1:2;nl_report(m);if(done)rc_ok_sum=rc_cfg_sum();}}
 if(__atomic_load_n(&rc_want,__ATOMIC_ACQUIRE)){   /* rc02: Connect pressed during the ticket step: same settings = this sign-in is it */
  if(rc_srv==1&&rc_ok_sum==rc_cfg_sum())__atomic_store_n(&rc_want,0,__ATOMIC_RELEASE);else goto out;}
 rc_state=RC_READY;ready=1;u3x_lso_note(~0u);   /* lso: signed in again */
 /* stay connected: friends, presence, messages (v7.60 so01) and signaling lookups (pl01) */
 pl_rc_idle(m);
 res=RC_E_LOST;
out:
 {plat_sock f=__atomic_exchange_n(&rc_fd,(plat_sock)0,__ATOMIC_ACQ_REL);if(f)plat_sock_close(f);}   /* rc02: closed once (rc_restart may have taken it) */
 plat_tls_close(&m->tls);rc_plain=0;
 if(rc_rvia&&ready){static const char t_d[]="RPCN: the launcher's session link closed; signing in again";so_note(t_d,0,-1,0);}
 if(ready&&res==RC_E_LOST&&rc_srv==1&&!__atomic_load_n(&rc_want,__ATOMIC_ACQUIRE)&&!u3x_lso_active())rc_auto=1;   /* rc02: dropped after the sign-in, not asked: sign in again */
 if(res==RC_E_DUP&&rp_launcher&&rp_lh_dup<3&&!__atomic_load_n(&rc_want,__ATOMIC_ACQUIRE)){rp_lh_dup++;rc_auto=1;}   /* v7.59 lh01: the launcher's sign-out may still be on its way */
 if((res==RC_E_DNS||res==RC_E_CONN)&&!__atomic_load_n(&rc_want,__ATOMIC_ACQUIRE)&&!u3x_lso_active())rc_auto=1;   /* v7.305: a failed name lookup or connect (Wi-Fi waking up, a DNS hiccup) is tried again after 3, 8, 13 ... s, at most 5 times, as a drop is */
 m->nfr=0;rc_state=res;X.room[13]=(uint32_t)res;rc_running=0;return 0;}
/* friends for PS3's NetFriends port (ONLINE-IFACE-A v3) */
EXT static int32_t rc_fr_count(uintptr_t base){(void)base;return rc_state==RC_READY&&rc_m?rc_m->nfr:-1;}
static void rc_fr_pres(uint8_t *pres,int i){if(!pres)return;RcMem *m=rc_m;   /* v7.60 so01: the stored presence (state 1 in U3, 2 elsewhere, 0 offline) */
 for(int t=0;t<16;t++){uint32_t q=__atomic_load_n(&m->fr_seq,__ATOMIC_ACQUIRE);if(q&1u)continue;
  copy(pres,m->fr_pres[i],0x190);__atomic_thread_fence(__ATOMIC_ACQUIRE);if(__atomic_load_n(&m->fr_seq,__ATOMIC_ACQUIRE)==q)return;}
 clear(pres,0x190);*(uint32_t*)(pres+0x188)=m->on[i]?2:0;}
EXT static int32_t rc_fr_get(uintptr_t base,uint32_t i,uint8_t *npid,uint8_t *pres){(void)base;if(rc_state!=RC_READY||!rc_m||i>=(uint32_t)rc_m->nfr)return -1;
 if(npid){clear(npid,RC_NAME);for(int k=0;k<RC_NAME-1&&rc_m->fr[i][k];k++)npid[k]=(uint8_t)rc_m->fr[i][k];}rc_fr_pres(pres,(int)i);return 0;}
EXT static int32_t rc_fr_presence(uintptr_t base,const uint8_t *npid,uint8_t *pres){(void)base;if(rc_state!=RC_READY||!rc_m)return -1;
 for(int i=0;i<rc_m->nfr;i++){int k=0;while(k<RC_NAME-1&&rc_m->fr[i][k]&&(uint8_t)rc_m->fr[i][k]==npid[k])k++;if(k<RC_NAME&&(uint8_t)rc_m->fr[i][k]==npid[k]){rc_fr_pres(pres,i);return 0;}}
 return -1;}
EXT static void rc_tick(void){
 if(rc_running)return;
 if(!rc_want&&rc_started)return;
 if(!rp_val[RP_ID][0]||!rp_val[RP_PASS][0]){rc_want=0;return;}
 rc_want=0;rc_started=1;
 rc_relogin=(uint8_t)(rc_m&&rc_srv==1&&X.ec[87]==1&&(rc_m->pf_state==1||rc_m->pf_state==2)&&rc_ok_sum==rc_cfg_sum()&&(rc_m->sm_state==1||rc_m->sm_state==2||rc_m->sm_state==3));   /* v7.58 rc02 */
 plat_net_pick();
 if(!plat_sock_ready()||!plat_sys_bind()){rc_state=RC_E_NOTLS;return;}
 if(!rc_m){rc_m=(RcMem*)plat_alloc(sizeof(RcMem));if(!rc_m){rc_state=RC_E_NOTLS;return;}}
 OnlineIfaceA *o=ona_get();o->fr_count=rc_fr_count;o->fr_get=rc_fr_get;o->fr_presence=rc_fr_presence;
 so_install(o);   /* v7.60 so01 */
 pl_install();   /* pl01 */
 rc_running=1;
 if(plat_thread(&rc_thread,rc_m,0x100000)<0){rc_running=0;rc_state=RC_E_NOTLS;}}
/* v7.58 rc02: every frame (r19_frame): the automatic sign-in after a drop, and a pending Connect from any page */
EXT static void rc_auto_tick(uintptr_t base){
 if(base){bc_frames++;bc_where=0;bc_ns=*(uint32_t*)(base+0x1b68810u);}   /* v7.90 rf24: the game thread is alive */
 if(!rc_started||!base)return;
 u3x_pl2_idle(base);   /* v7.245: the peer link also while the game socket pump does not run (menus, party) */
 int32_t now=loc_now(base);
 if(rc_state==RC_READY&&rc_running){if(!rc_ready_t0)rc_ready_t0=now|1;else if(rc_auto_n&&now-rc_ready_t0>=120*OL_TICKS_S)rc_auto_n=0;}else rc_ready_t0=0;
 if(rc_running)return;
 if(rc_want){rc_auto=0;rc_tick();return;}
 if(u3x_lso_retry(base)){rc_auto=0;rc_want=1;rc_tick();return;}   /* lso: signed out in the launcher: a new link every 10 s */
 if(!rc_auto)return;
 if(rc_auto==1){if(rc_auto_n>=5){rc_auto=0;return;}rc_auto_at=now+(3+5*(int32_t)rc_auto_n)*OL_TICKS_S;rc_auto=2;return;}
 if(now-rc_auto_at<0)return;
 rc_auto=0;rc_auto_n++;rc_want=1;rc_tick();}
/* rc02: Play Online waits while the sign-in or a session handshake runs, and while the profile GET of a running sign-in is not done */
EXT static int rc_signing_in(void){
 RcMem *m=rc_m;if(m&&!X.ec[96]){int32_t st=__atomic_load_n(&m->sm_state,__ATOMIC_ACQUIRE);if(st==2||st==3)return 1;}
 if(!rc_running&&rc_auto&&(rc_state==RC_E_DNS||rc_state==RC_E_CONN))return 1;   /* v7.305: a retry of a failed lookup / connect is on its way: Play Online waits for it */
 return rc_running&&!rc_relogin&&rc_state>=RC_CONNECT&&rc_state<=RC_TICKET;}
EXT static int onp_pending(void){RcMem *m=rc_m;return m&&rc_running&&!rc_relogin&&__atomic_load_n(&m->pf_state,__ATOMIC_ACQUIRE)==0u;}
/* ----- x034: RPCN never sees the typed password: RPCS3's derive_password = PBKDF2-HMAC-SHA3-256 (200000 rounds, fixed salt), 32 bytes as upper-case hex. A 64-digit hex value is taken
 * as already derived, so RPCS3's stored value also works. The cfg keeps only the derived form. ----- */
static const uint64_t rc_krc[24]={0x0000000000000001ull,0x0000000000008082ull,0x800000000000808aull,0x8000000080008000ull,0x000000000000808bull,0x0000000080000001ull,0x8000000080008081ull,0x8000000000008009ull,
 0x000000000000008aull,0x0000000000000088ull,0x0000000080008009ull,0x000000008000000aull,0x000000008000808bull,0x800000000000008bull,0x8000000000008089ull,0x8000000000008003ull,
 0x8000000000008002ull,0x8000000000000080ull,0x000000000000800aull,0x800000008000000aull,0x8000000080008081ull,0x8000000000008080ull,0x0000000080000001ull,0x8000000080008008ull};
static const uint8_t rc_krot[24]={1,3,6,10,15,21,28,36,45,55,2,14,27,41,56,8,25,43,62,18,39,61,20,44};
static const uint8_t rc_kpil[24]={10,7,11,17,18,3,5,16,8,21,24,4,15,23,19,13,12,2,20,14,22,9,6,1};
static void rc_keccak(uint64_t *s){
 for(int r=0;r<24;r++){uint64_t b[5];
  for(int i=0;i<5;i++)b[i]=s[i]^s[i+5]^s[i+10]^s[i+15]^s[i+20];
  for(int i=0;i<5;i++){uint64_t t=b[(i+4)%5]^((b[(i+1)%5]<<1)|(b[(i+1)%5]>>63));for(int j=0;j<25;j+=5)s[j+i]^=t;}
  uint64_t t=s[1];for(int i=0;i<24;i++){int j=rc_kpil[i];uint64_t c=s[j];int n=rc_krot[i];s[j]=(t<<n)|(t>>(64-n));t=c;}
  for(int j=0;j<25;j+=5){for(int i=0;i<5;i++)b[i]=s[j+i];for(int i=0;i<5;i++)s[j+i]^=(~b[(i+1)%5])&b[(i+2)%5];}
  s[0]^=rc_krc[r];}}
#define RC_RATE 136
static void rc_absorb(uint64_t *s,const uint8_t *p,uint32_t n,uint32_t *at){uint8_t *b=(uint8_t*)s;for(uint32_t i=0;i<n;i++){b[*at]^=p[i];if(++*at==RC_RATE){rc_keccak(s);*at=0;}}}
static void rc_final(uint64_t *s,uint32_t at,uint8_t *o){uint8_t *b=(uint8_t*)s;b[at]^=6;b[RC_RATE-1]^=0x80;rc_keccak(s);for(int i=0;i<32;i++)o[i]=b[i];}
static void rc_derive(const char *pw,char *out){
 static const char salt[]="No matter where you go, everybody's connected.";
 uint8_t key[RC_RATE];clear(key,sizeof(key));uint32_t pl=(uint32_t)rp_len(pw);
 if(pl>RC_RATE){uint64_t k[25];clear(k,sizeof(k));uint32_t at=0;rc_absorb(k,(const uint8_t*)pw,pl,&at);rc_final(k,at,key);}else for(uint32_t i=0;i<pl;i++)key[i]=(uint8_t)pw[i];
 uint64_t si[25],so[25];clear(si,sizeof(si));clear(so,sizeof(so));uint8_t *a=(uint8_t*)si,*c=(uint8_t*)so;
 for(int i=0;i<RC_RATE;i++){a[i]=key[i]^0x36;c[i]=key[i]^0x5c;}rc_keccak(si);rc_keccak(so);
 uint8_t u[32],t[32];uint64_t st[25];uint32_t at=0;
 for(int i=0;i<25;i++)st[i]=si[i];rc_absorb(st,(const uint8_t*)salt,(uint32_t)rp_len(salt),&at);{uint8_t one[4]={0,0,0,1};rc_absorb(st,one,4,&at);}rc_final(st,at,u);
 for(int i=0;i<25;i++)st[i]=so[i];at=0;rc_absorb(st,u,32,&at);rc_final(st,at,u);
 for(int i=0;i<32;i++)t[i]=u[i];
 for(uint32_t r=1;r<200000u;r++){
  for(int i=0;i<25;i++)st[i]=si[i];at=0;rc_absorb(st,u,32,&at);rc_final(st,at,u);
  for(int i=0;i<25;i++)st[i]=so[i];at=0;rc_absorb(st,u,32,&at);rc_final(st,at,u);
  for(int i=0;i<32;i++)t[i]^=u[i];}
 static const char hex[]="0123456789ABCDEF";for(int i=0;i<32;i++){out[i*2]=hex[t[i]>>4];out[i*2+1]=hex[t[i]&15];}out[64]=0;
 clear(key,sizeof(key));clear(si,sizeof(si));clear(so,sizeof(so));}
static int rc_is_derived(const char *p){int n=0;for(;p[n];n++){char c=p[n];if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f')))return 0;}return n==64;}

/* ----- x035: L2 opens one native box (plat_textbox_open: a Windows window on PC, nothing on a console) with the field, so a value can be pasted
 * (the game's text input has no clipboard). The box's thread only hands the text to rp_tick through rc_ui_val / rc_ui_res. ----- */
static volatile int32_t rc_ui_on EXT_BSS;
static char rc_ui_val[RP_FIELDS][72] EXT_BSS;
static volatile uint8_t rc_ui_res EXT_BSS;static volatile int32_t rc_ui_field EXT_BSS;
static int rc_ui_open(void){
 if(rp_launcher)return 0;   /* v7.59 lh01 */
 if(rc_ui_on)return 1;int f=(int)rc_ui_field;
 const char *lab=f==RP_DNS?"Server DNS (IPv4):":f==RP_ID?"RPCN account:":f==RP_PASS?"RPCN password:":"RPCN token (blank if none):";
 return plat_textbox_open("RPCN and server",lab,rp_val[f],f==RP_PASS,rc_ui_val[f],sizeof(rc_ui_val[f]),&rc_ui_res,&rc_ui_on);}
/* cancel a connection whose settings changed: closing the socket ends the thread's blocking read */
static void rc_restart(void){rc_want=1;rc_auto=0;   /* v7.58 rc02: not during the ticket step (nl_login does not read rc_fd; the thread checks rc_want after it); closed once */
 if(rc_running&&rc_state!=RC_TICKET){plat_sock f=__atomic_exchange_n(&rc_fd,(plat_sock)0,__ATOMIC_ACQ_REL);if(f)plat_sock_close(f);}}
static uint32_t rp_ipv4(const char *t){return parse_ipv4(t);}
static void rp_close_fd(void){if(rp_fd>0&&X.net[NETF_CLOSE])((int32_t(*)(int))X.net[NETF_CLOSE])(rp_fd);rp_fd=0;}
/* check: 1 send DNS query, 2 wait for the answer, 3 TCP connect 6300; results 10 OK, 11 no DNS reply, 12 name not served, 13 port closed */
static void rp_check_tick(uintptr_t base){
 int32_t now=(int32_t)loc_now(base);
 if(rp_st==1){
  plat_net_pick();uint32_t ip=rp_ipv4(rp_val[RP_DNS]);if(!ip||!X.net[NETF_SOCKET]){rp_st=11;return;}
  int32_t fd=((int32_t(*)(const char*,int,int,int))X.net[NETF_SOCKET])("u3mp-rpcn",2,2,0);if(fd<0){X.room[12]=(uint32_t)fd;rp_st=11;return;}
  rp_fd=fd;lnb_setopt(fd,0xffff,0x1200,1);
  uint8_t q[80];int n=0;clear(q,sizeof(q));q[0]=0x55;q[1]=0x33;q[2]=1;q[5]=1;n=12;
  const char *h=rp_host;while(*h){int l=0;while(h[l]&&h[l]!='.')l++;q[n++]=(uint8_t)l;for(int i=0;i<l;i++)q[n++]=(uint8_t)h[i];h+=l;if(*h)h++;}
  q[n++]=0;q[n++]=0;q[n++]=1;q[n++]=0;q[n++]=1;
  SceSockaddrIn a;clear(&a,sizeof(a));a.len=16;a.family=2;a.port=be16(53);a.addr=ip;
  int32_t r=((int32_t(*)(int,const void*,uint32_t,int,const void*,uint32_t))X.net[NETF_SENDTO])(fd,q,(uint32_t)n,0,&a,16);X.room[12]=(uint32_t)r;
  if(r<0){rp_close_fd();rp_st=11;return;}
  rp_deadline=now+3*OL_TICKS_S;rp_st=2;return;}
 if(rp_st==2){
  static uint8_t d[512] EXT_BSS;SceSockaddrIn a;uint32_t al=16;clear(&a,sizeof(a));
  int32_t n=((int32_t(*)(int,void*,uint32_t,int,void*,uint32_t*))X.net[NETF_RECVFROM])(rp_fd,d,sizeof(d),0,&a,&al);
  if(n<=0){if(now-rp_deadline>0){rp_close_fd();   /* v7.73 rf08: ask again, 5 tries */
    static const char t_a[]="server address lookup: no answer, asking again (try ",t_b[]=" of 5)",t_f[]="server address lookup: no answer after 5 tries";
    if(++rp_try<5){so_note(t_a,0,(int32_t)rp_try+1,t_b);rp_st=1;}else{rp_try=0;so_note(t_f,0,-1,0);rp_st=11;}}return;}
  rp_try=0;
  rp_close_fd();
  if(n<12||d[0]!=0x55||d[1]!=0x33||(d[3]&15)){rp_st=12;return;}
  uint32_t an=(uint32_t)d[6]<<8|d[7];int o=12;while(o<n&&d[o])o+=d[o]+1;o+=5;uint32_t ip=0;
  for(uint32_t k=0;k<an&&o+12<=n;k++){if(d[o]&0xc0)o+=2;else{while(o<n&&d[o])o+=d[o]+1;o++;}
   uint32_t ty=(uint32_t)d[o]<<8|d[o+1],l=(uint32_t)d[o+8]<<8|d[o+9];o+=10;if(ty==1&&l==4&&o+4<=n){copy(&ip,d+o,4);break;}o+=(int)l;}
  X.room[9]=ip;if(!ip){rp_st=12;return;}
  {uint8_t a0=(uint8_t)ip;   /* v7.75 rf10: first octet (the address is kept in network order) */
   static const char t_am[]="server address lookup: the answer looks like Amazon's own address, not the community server (a router, provider or antivirus may be answering DNS questions)";
   if(a0==52||a0==54||a0==3||a0==16)so_note(t_am,0,-1,0);}
  int32_t fd=((int32_t(*)(const char*,int,int,int))X.net[NETF_SOCKET])("u3mp-rpcn",2,1,0);if(fd<0){X.room[12]=(uint32_t)fd;rp_st=13;return;}
  rp_fd=fd;lnb_setopt(fd,0xffff,0x1200,1);rp_deadline=now+4*OL_TICKS_S;rp_st=3;return;}
 if(rp_st==3){
  SceSockaddrIn a;clear(&a,sizeof(a));a.len=16;a.family=2;a.port=be16(6300);a.addr=X.room[9];
  int32_t r=((int32_t(*)(int,const void*,uint32_t))X.net[NETF_CONNECT_])(rp_fd,&a,16);X.room[12]=(uint32_t)r;uint32_t e=(uint32_t)r&0xff;
  if(r>=0||e==56){rp_close_fd();rp_st=10;return;}
  if(!(e==36||e==37||e==35)||now-rp_deadline>0){rp_close_fd();rp_st=13;
   static const char t_cl[]="server address found, but it did not accept a connection (port 6300)";so_note(t_cl,0,-1,0);}}
}
/* ===== RPCN x037: L2 page. PAGE_OPTIONS (0xc7597732) shown as "RPCN": rows DNS, Account, Password, Token, Connect, Status. Only while it is open: the widgets answer these texts (retag in
 * h21_retag, tag 0x4c414830 + row), the title string (text 0x382c5a86) is overwritten in place, and the control ids (control +0x10, what Menu::OnButton 0x64ce90 gets) are 0x52500001 + row, so a
 * click reaches catch_all instead of the sub-pages. All three are put back when another page is on top. A row opens a one-field Windows box (x035) because the game's text input cannot paste. ===== */
#define RPM_ROWS 6
static uint8_t rpm_on EXT_BSS,rpm_patched EXT_BSS;
static uint32_t rpm_wait EXT_BSS,rpm_ids[RPM_ROWS] EXT_BSS,rpm_tgt[RPM_ROWS] EXT_BSS;
static uint8_t *rpm_ctl[RPM_ROWS] EXT_BSS;
static char *rpm_title EXT_BSS;
static char rpm_title_old[8] EXT_BSS;
static char rpm_txt[RPM_ROWS][96] EXT_BSS;
EXT static const char *rp_status(void);
static void rpm_apply(ProfileState *s){
 if(!rc_ui_res)return;rc_ui_res=0;
 int f=(int)rc_ui_field;
 if(f>=0&&f<RP_FIELDS&&(f!=RP_PASS||rc_ui_val[f][0]))rp_set(f,rc_ui_val[f],rp_len(rc_ui_val[f]));
 clear(rc_ui_val,sizeof(rc_ui_val));rp_save(s);}
static void rpm_restore(void){
 if(rpm_patched)for(int i=0;i<RPM_ROWS;i++)if(rpm_ctl[i]){*(uint32_t*)(rpm_ctl[i]+0x10)=rpm_ids[i];uint8_t *it=*(uint8_t**)(rpm_ctl[i]+0x80);if(it)*(uint32_t*)(it+0x50)=rpm_tgt[i];}
 if(rpm_title){for(int i=0;i<8;i++)rpm_title[i]=rpm_title_old[i];rpm_title=0;}
 rpm_patched=0;rpm_on=0;rpm_wait=0;}
EXT static void rpm_open(uintptr_t base,ProfileState *s){
 return;   /* v7.105: no RPCN page in the game (the launcher has it); v7.59 lh01 hid it only with the launcher's sign-in */
 rpm_on=1;rpm_patched=0;rpm_wait=0;
 char *t=(char*)text(base,s,0x382c5a86u);
 if(t&&rp_len(t)>=4){for(int i=0;i<8;i++)rpm_title_old[i]=t[i];t[0]='R';t[1]='P';t[2]='C';t[3]='N';t[4]=0;rpm_title=t;}
 show(base,s,0x52504e01u,0);}
static void rpm_patch(uintptr_t base){if(rpm_on&&!rpm_patched&&active_page(base)==0x52504e01u)rpm_patched=1;}
static void rpm_cat(char *o,const char *a,const char *b){int n=0;for(;*a&&n<94;a++)o[n++]=*a;for(;*b&&n<94;b++)o[n++]=*b;o[n]=0;}
static const char *rpm_row(int k){
 char *o=rpm_txt[k];
 if(k==0)rpm_cat(o,"DNS:  ",rp_val[RP_DNS]);
 else if(k==1)rpm_cat(o,"Account:  ",rp_val[RP_ID]);
 else if(k==2)rpm_cat(o,"Password:  ",rp_val[RP_PASS][0]?"********":"");
 else if(k==3)rpm_cat(o,"Token:  ",rp_val[RP_TOKEN][0]?"********":"none");
 else if(k==4)return "Connect";
 else{const char *t=rp_status();int n=0;
  if(rp_starts(t,"|L2| RPCN: ")||rp_starts(t,"|L2| RPCN (")){t+=11;}else if(rp_starts(t,"|L2| RPCN"))t="not connected";
  rpm_cat(o,"Status:  ",t);while(o[n])n++;if(n&&o[n-1]==')')o[n-1]=0;}
 return o;}
/* ----- BLOCK A: insert immediately BEFORE the comment line "widget source for the six PAGE_OPTIONS buttons" -----
 * PS3 1.19: BUTTON_OPTIONS_EULA 0x7ce251cd (text MENU_TITLE_EULA 0x54b6e963) -> PAGE_EULA 0xda1f28d9; EULA_PICTURES 0x2485c6f, type 0x27,
 * source f_33c1c8 (PS3 enum 0x59 = PS4 0x58, 0x761a60, op 4 image and op 9 input stripped). PS3 builds a URL from net table 0x75e3b9a9 and downloads JPEGs
 * (f_941404); here they are local vtex files eula/p1..p7 (BCES English = 7 pages). PS4 class 0x167a610 draws op 4 and the op 6/7 arrows. */
#define EU_TAG 0x4c414850u
#define EU_PAGES 7
static uint8_t *eu_row EXT_BSS;
EXT static int eu_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_eu_source(base,event,s);}   /* v7.213 C++ (G38) */
EXT static int rpm_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_rpm_source(base,event,s,eu_row);}   /* v7.213 C++ (S03) */
EXT static int rpm_catch(uintptr_t base,ProfileState *s,uint32_t id){(void)base;
 if(id<0x52500001u||id>=0x52500001u+RPM_ROWS)return 0;
 int k=(int)(id-0x52500001u);
 if(k<RP_FIELDS){if(!rc_ui_on){rc_ui_field=k;rc_ui_open();}}
 else if(k==4&&!rp_launcher){rpm_apply(s);rp_save(s);rp_st=1;rc_restart();}   /* v7.59 lh01 */
 return 1;}
static uint32_t rpx_sel EXT_BSS;
EXT static int rpm_catch(uintptr_t base,ProfileState *s,uint32_t id);
/* x075: RPCN rows drawn by the same list widget as Profile: label on the left (sub 0), value on the right in the widget's own colour (sub 1) */
EXT static int rpx_source(uintptr_t base,int32_t *event,ProfileState *s){
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source||*(uint32_t*)(source+0x1c)!=0x4c414840u)return 0;
 int op=event[0];
 if(!rpm_on){if(op==6)event[1]=-1;return 1;}
 rpm_patch(base);rpm_apply(s);if(rc_dirty){rc_dirty=0;rp_save(s);}nl_prepare(s);nl_flush(s);rc_tick();if(rp_st>=1&&rp_st<=3)rp_check_tick(base);   /* nl01 */
 
 switch(op){
  case 1:set_text(event,"");break;
  case 2:{int k=event[1];if(k<0||k>=RPM_ROWS)break;
   if(event[0x15]==0)set_text(event,k==0?"DNS":k==1?"Account":k==2?"Password":k==3?"Token":k==4?"Connect":"Status");
   else{const char *o=rpm_row(k);if(k==4)o="";else{while(*o&&*o!=':')o++;if(*o)o++;while(*o==' ')o++;}set_text(event,o);}
   break;}
  case 0x14:if(event[0x16]==1)event[0xf]=-1;break;
  case 5:event[1]=(int32_t)rpx_sel;break;
  case 6:event[1]=RPM_ROWS-1;break;
  case 8:event[1]=1;break;
  case 10:if(event[1]>=0&&event[1]<RPM_ROWS)rpx_sel=(uint32_t)event[1];break;
  case 0x15:event[1]=(int32_t)(0x52500001u+(uint32_t)event[0x17]);break;
  case 0x16:if(event[0x17]>=0&&event[0x17]<RPM_ROWS)rpm_catch(base,s,0x52500001u+(uint32_t)event[0x17]);break;
 }
 return 1;}
/* ===== v7.57 ol01: RPCN sign-in state changes in boot.log (game printf, PLT 0x139c660 -> GOT 0x16e3358) ===== */
static char ol01_last[128] EXT_BSS;
static uint32_t ol01_n EXT_BSS;
EXT static void ol01_cat(char *b,int *n,const char *t){while(*t&&*n<120)b[(*n)++]=*t++;}
EXT static void ol01_dec(char *b,int *n,uint32_t v){char d[12];int k=0;do{d[k++]=(char)('0'+v%10);v/=10;}while(v);while(k&&*n<120)b[(*n)++]=d[--k];}
EXT static void ol01_print(uintptr_t base,const char *line){
 static const uint8_t plt[6]={0xff,0x25,0xf2,0x6c,0x34,0x00};   /* jmp [rip+0x346cf2] = [0x16e3358] */
 const uint8_t *p=(const uint8_t*)(base+0x139c660u);for(int i=0;i<6;i++)if(p[i]!=plt[i])return;
 if(!*(volatile uintptr_t*)(base+0x16e3358u))return;
 ((int(*)(const char*,...))(base+0x139c660u))("%s\n",line);}
/* v7.61 so02: the lines other threads queued (so_lput) */
EXT static void so_ldrain(uintptr_t base,RcMem *m){
 for(int k=0;k<16;k++){uint32_t t=m->lg_t;if(t==__atomic_load_n(&m->lg_h,__ATOMIC_ACQUIRE))return;
  if(ol01_n<=1200){ol01_n++;ol01_print(base,m->lg[t&15u]);}
  __atomic_store_n(&m->lg_t,t+1,__ATOMIC_RELEASE);}}
/* v7.60 so01: invites / messages / friend requests, one line each, printed when they change; counts and states only */
EXT static void so_log(uintptr_t base){   /* texts as arrays: .rodata.ext (region B); plain literals would go to .rodata.str1.1 in region A */
 static const char t_new[]="U3MP online: no profile on the server yet (new account): default profile, Play Online continues",
  t_inv[]="invites sent ",t_via[]=" via RPCN message), received ",t_lst[]=", listed ",t_ok[]="; invite-server reachable",
  t_bad[]="; invite-server unreachable, using RPCN messages",t_msg[]="messages sent ",t_fail[]=" failed), received ",
  t_frq[]="; friend requests received ",t_snt[]=", sent ",t_ref[]=" refused)",t_nt[]=" of ",t_dr[]=" (dropped ";
 if(onp_new==1){onp_new=2;ol01_print(base,t_new);}
 RcMem *m=rc_m;if(!m)return;volatile uint32_t *c=m->so_c;
 for(int l=0;l<2;l++){char b[128];int n=0;ol01_cat(b,&n,"U3MP online: ");
  if(!l){if(!c[SC_INV_TX]&&!c[SC_INV_RX]&&!c[SC_INV_ROWS]&&!m->iv_state)continue;
   ol01_cat(b,&n,t_inv);ol01_dec(b,&n,c[SC_INV_TX]);ol01_cat(b,&n," (");ol01_dec(b,&n,c[SC_INV_MSG]);ol01_cat(b,&n,t_via);
   ol01_dec(b,&n,c[SC_INV_RX]);ol01_cat(b,&n,t_lst);ol01_dec(b,&n,c[SC_INV_ROWS]);
   if(m->iv_state)ol01_cat(b,&n,m->iv_state==1?t_ok:t_bad);}
  else{if(!c[SC_MSG_TX]&&!c[SC_MSG_RX]&&!c[SC_MSG_ERR]&&!c[SC_FRQ_RX]&&!c[SC_FRQ_TX]&&!c[SC_MSG_NOTIF])continue;
   ol01_cat(b,&n,t_msg);ol01_dec(b,&n,c[SC_MSG_TX]);ol01_cat(b,&n," (");ol01_dec(b,&n,c[SC_MSG_ERR]);ol01_cat(b,&n,t_fail);
   ol01_dec(b,&n,c[SC_MSG_RX]);ol01_cat(b,&n,t_nt);ol01_dec(b,&n,c[SC_MSG_NOTIF]);ol01_cat(b,&n,t_dr);ol01_dec(b,&n,c[SC_MSG_OTHER]);ol01_cat(b,&n,so_cp);   /* v7.61 so02 */
   ol01_cat(b,&n,t_frq);ol01_dec(b,&n,c[SC_FRQ_RX]);ol01_cat(b,&n,t_snt);ol01_dec(b,&n,c[SC_FRQ_TX]);
   if(c[SC_FRQ_ERR]){ol01_cat(b,&n," (");ol01_dec(b,&n,c[SC_FRQ_ERR]);ol01_cat(b,&n,t_ref);}}
  b[n]=0;int same=1;for(int i=0;i<=n;i++)if(m->so_last[l][i]!=b[i]){same=0;break;}
  if(same)continue;for(int i=0;i<=n;i++)m->so_last[l][i]=b[i];
  if(++ol01_n>1200)return;ol01_print(base,b);}
 {static const char p1[]="profile saved to the server ",p2[]=" (failed ",p3[]=", not sent ",p4[]=", last HTTP ",p5[]=", bytes ";   /* v7.64 pu01 */
  if(m->pu_ok||m->pu_fail||m->pu_skip){char b[200];int n=0;ol01_cat(b,&n,"U3MP online: ");ol01_cat(b,&n,p1);ol01_dec(b,&n,m->pu_ok);
   ol01_cat(b,&n,p2);ol01_dec(b,&n,m->pu_fail);ol01_cat(b,&n,p3);ol01_dec(b,&n,m->pu_skip);ol01_cat(b,&n,p4);ol01_dec(b,&n,m->pu_http);
   ol01_cat(b,&n,p5);ol01_dec(b,&n,m->pu_len);
   if(m->pu_fail&&pu_why[0]){static const char p6[]=", server says: ";   /* v7.68 rf03 (ol01_cat stops at 120) */
    for(const char *t=p6;*t&&n<190;)b[n++]=*t++;for(const char *t=pu_why;*t&&n<190;)b[n++]=*t++;}
   if(n<198)b[n++]=')';b[n]=0;
   int same=1;for(int i=0;i<=n;i++)if(m->pu_last[i]!=b[i]){same=0;break;}
   if(!same&&++ol01_n<=1200){for(int i=0;i<=n;i++)m->pu_last[i]=b[i];ol01_print(base,b);}}}
 so_ldrain(base,m);}   /* v7.61 so02 */
EXT static void ol01_tick(uintptr_t base){
 if(!base||!rp_loaded||ol01_n>1200)return;
 so_log(base);   /* v7.60 so01 */
 if(!rp_lh_logged&&*(volatile uintptr_t*)(base+0x16e3358u)){rp_lh_logged=1;   /* v7.59 lh01: once, no values */
  ol01_print(base,rp_lh_state==1?"U3MP online: sign-in settings from the launcher":rp_lh_state==2?"U3MP online: the launcher's sign-in settings could not be read, using u3-rpcn.cfg":"U3MP online: sign-in settings from u3-rpcn.cfg");}
 char b[128];int n=0;int rs=rc_state;uint32_t code=X.room[14];
 ol01_cat(b,&n,"U3MP online: ");
 if(rs==RC_IDLE)ol01_cat(b,&n,(!rp_val[RP_ID][0]||!rp_val[RP_PASS][0])?"no RPCN account set":"not signed in");
 else if(rs==RC_CONNECT)ol01_cat(b,&n,"signing in (connecting)");
 else if(rs==RC_TLS)ol01_cat(b,&n,"signing in (secure link)");
 else if(rs==RC_LOGIN)ol01_cat(b,&n,"signing in (login)");
 else if(rs==RC_TICKET)ol01_cat(b,&n,"signing in (ticket)");
 else if(rs==RC_READY)ol01_cat(b,&n,"signed in");
 else if(rs==RC_E_NOTLS)ol01_cat(b,&n,"not available");
 else if(rs==RC_E_DNS||rs==RC_E_CONN){ol01_cat(b,&n,rs==RC_E_DNS?"no internet":"can't connect");if(code){ol01_cat(b,&n," (winsock error ");ol01_dec(b,&n,code);ol01_cat(b,&n,")");}}
 else if(rs==RC_E_TLS)ol01_cat(b,&n,"secure link failed");
 else if(rs==RC_E_LOST)ol01_cat(b,&n,"disconnected");
 else if(rs==RC_E_LOGIN||rs==RC_E_TICKET){ol01_cat(b,&n,rs==RC_E_LOGIN?"login error (code ":"ticket refused (code ");ol01_dec(b,&n,code);ol01_cat(b,&n,")");}
 else if(rs==RC_E_NAME)ol01_cat(b,&n,"wrong account");
 else if(rs==RC_E_PASS)ol01_cat(b,&n,"wrong password");
 else if(rs==RC_E_TOKEN)ol01_cat(b,&n,"wrong token");
 else if(rs==RC_E_DUP)ol01_cat(b,&n,"already signed in elsewhere");
 else{ol01_cat(b,&n,"state ");ol01_dec(b,&n,(uint32_t)rs);}
 uint8_t sv=rc_srv;
 if(sv==1){
  if(X.ec[96])ol01_cat(b,&n,", srv OK, session off (frames)");
  else if(X.ec[87]==0)ol01_cat(b,&n,", srv OK, session starting");
  else if(X.ec[87]!=1){ol01_cat(b,&n,", srv OK, session failed (step ");ol01_dec(b,&n,X.ec[87]);ol01_cat(b,&n,", winsock error ");ol01_dec(b,&n,X.ec[95]);ol01_cat(b,&n,")");}
  else{int u=smn_up();ol01_cat(b,&n,u==1?", srv OK, session live":u==2?", srv OK, session reconnecting":", srv OK, session lost");}}
 else if(sv==2){ol01_cat(b,&n,", ");ol01_cat(b,&n,nl_fail_text());ol01_cat(b,&n," (stage ");ol01_dec(b,&n,X.ec[65]);ol01_cat(b,&n,", winsock error ");ol01_dec(b,&n,X.ec[67]);ol01_cat(b,&n,")");}
 else if(rp_st==10)ol01_cat(b,&n,", server check OK");
 else if(rp_st==11)ol01_cat(b,&n,", server check: no DNS reply");
 else if(rp_st==12)ol01_cat(b,&n,", server check: name not served");
 else if(rp_st==13)ol01_cat(b,&n,", server check: server closed");
 else if(rp_st>=1&&rp_st<=3)ol01_cat(b,&n,", server check running");
 b[n]=0;
 int same=1;for(int i=0;i<=n;i++)if(ol01_last[i]!=b[i]){same=0;break;}
 if(same)return;
 for(int i=0;i<=n;i++)ol01_last[i]=b[i];
 if(++ol01_n>1200){ol01_print(base,"U3MP online: further changes not logged");return;}
 ol01_print(base,b);}
/* ===== end v7.57 ol01 ===== */
EXT static void rp_tick(uintptr_t base,ProfileState *s){
 if(!rp_loaded){rp_load(s);rp_handoff();rp_st=1;}   /* v7.59 lh01: the launcher's settings over u3-rpcn.cfg's */
 X.room[8]=rp_st;
 if(s->phase==9){
  if(((int(*)(void))s->status)()!=2)return;
  uint32_t result=1;int r=((int(*)(uint32_t*))s->result)(&result);((int(*)(void))s->term)();s->phase=0;
  if(r<0||result){rp_save(s);rp_st=1;rc_restart();return;}                          /* cancelled: keep what was entered so far */
  char t[64];int n=0;for(;n<63&&rp_buf[n];n++){uint16_t c=rp_buf[n];t[n]=(c>=0x20&&c<0x7f)?(char)c:'?';}t[n]=0;
  if(n||rp_field==RP_TOKEN)rp_set((int)rp_field,t,n);
  if(++rp_field<RP_FIELDS){rp_ime(s);return;}
  rp_save(s);rp_st=1;rc_restart();return;}
 if(rc_dirty){rc_dirty=0;rp_save(s);}
 nl_prepare(s);nl_flush(s);   /* nl01 */
 rpm_apply(s);if(rpm_on){if(rpm_patched&&active_page(base)!=0x52504e01u)rpm_restore();else if(!rpm_patched&&++rpm_wait>180)rpm_restore();}
 rc_tick();
 ol01_tick(base);   /* v7.57 ol01 */
 if(rp_st>=1&&rp_st<=3){rp_check_tick(base);return;}
 uint32_t pad=pad_pressed(base,0);X.room[11]=pad;
 if(0&&(pad&0x100u)&&s->phase==0&&!rpm_on&&!rp_launcher&&active_page(base)!=0x52504e01u){X.room[10]++;rpm_open(base,s);}}   /* x037 (v7.59 lh01: not with the launcher's sign-in) */
EXT static const char *rp_status(void){
 int rs=rc_state;const char *e=rs==RC_CONNECT||rs==RC_TLS||rs==RC_LOGIN||rs==RC_TICKET?"signing in":rs==RC_E_NOTLS?"not available":rs==RC_E_DNS?"no internet":rs==RC_E_CONN?"can't connect":rs==RC_E_TLS?"secure link failed":rs==RC_E_LOST?(u3x_lso_active()?u3x_lso_status():"disconnected"):rs==RC_E_LOGIN?"login error":rs==RC_E_NAME?"wrong account":rs==RC_E_PASS?"wrong password":rs==RC_E_TOKEN?"wrong token":rs==RC_E_DUP?"already signed in elsewhere":rs==RC_E_TICKET?"ticket refused":0;
 if(e||(rs==RC_READY&&rc_m)){const char *srv=rc_srv==1?(X.ec[87]!=1?"srv OK, session failed":X.ec[96]?"srv OK, session off (frames)":smn_up()==1?"srv OK, session live":smn_up()==2?"srv OK, session reconnecting":"srv OK, session lost"):rc_srv==2?nl_fail_text():rp_st==10?"server OK":rp_st==11?"no DNS":rp_st==12?"not served":rp_st==13?"server closed":"";int n=0;
  #define RPA(x) for(const char *q=(x);*q&&n<62;q++)rp_ptxt[n++]=*q
  RPA("|L2| RPCN: ");
  if(e){RPA(e);}else{RPA(rc_m->me);RPA(", ");int f=rc_m->nfr;if(f>=10&&n<62)rp_ptxt[n++]=(char)('0'+f/10);if(n<62)rp_ptxt[n++]=(char)('0'+f%10);RPA(" friends");}
  if(*srv){RPA(", ");RPA(srv);}
  #undef RPA
  rp_ptxt[n]=0;return rp_ptxt;}
 const char *t=rp_st==11?"|L2| RPCN (no DNS reply)":rp_st==12?"|L2| RPCN (name not served)":rp_st==13?"|L2| RPCN (server closed)":(rp_st>=1&&rp_st<=3)?"|L2| RPCN (checking)":rp_st==10?"|L2| RPCN (server OK)":"|L2| RPCN";
 int n=0;while(t[n]&&n<63){rp_ptxt[n]=t[n];n++;}rp_ptxt[n]=0;return rp_ptxt;}
#pragma clang section text="" rodata=""
/* ===== end RPCN x005 ===== */
/* ===== b013: who is still there? =====
 * Looks every frame at the connections of the match's players (the net time questions of b012 are sent from here too):
 *  - the host kicks members whose connection is gone or marked as dropped (entry +5), on every second frame;
 *  - a guest whose connection to the host is gone marks the host as leaving (+0x5e4);
 *  - a player who has sent nothing for 20 s is kicked by the host, or marked by a guest (connection entry +6).
 * PS4 fields: game manager 0x17cb060 (local players +0x370 / +0x378, host +0x380, player i +0x390 + 0x9c0 * i); player +0xe1,
 * +0x1e4, +0x1e8, +0x1ec, +0x5b4, +0x5e4; session 0x17d6420 (room +0x18, own / host's id +0x12e4 / +0x12e8, members from
 * +0x680, 0x120 apart: valid +0x25, id +0x2c, connection +0x34); connection entry +5 and +6, its record tag +0x40+0xa0; net
 * 0x17d5c58+0x40; game object *0x1b24b80 +0x3a04.
 * Not there: moving the match to another host, and the voice volume by distance; the game never uses either.
 * Diagnostics eb[120..125]: [120] runs, [121] kicks by the first check, [122] "host has left" marks, [123] last-heard
 * stamps, [124] kicked after 20 s of silence (host), [125] marked after 20 s (guest, entry +6). */
static uint8_t *gt_entry_by_id(uintptr_t base,int32_t id){                                    /* f_39ebb8 (active or not) */
 return u3x_entry_by_id(base,id);}   /* v7.155 C++ */
static int32_t gt_conn_state(uintptr_t base,int32_t id){                                       /* f_39f0c4, LAN branch */
 return u3x_connection_state(base,id);}   /* v7.155 C++ */
static int gt_is_host(uint8_t *S){return u3x_session_host(S);}   /* v7.155 C++ */
static void gt_kick(uint8_t *S,uint32_t id){                                                   /* f_37f4f4(S, id, 0) = slot 9 */
 u3x_session_kick(S,id);}   /* v7.155 C++ */
/* the host drops members whose connection entry is gone or marked (entry +5) */
static void gt_members_check(uintptr_t base,int arg){
 u3x_members_check(base,arg);}   /* v7.155 C++ */
/* notes when each of the players 0 to 9 was last heard and marks those who are gone or silent */
static void gt_players_check(uintptr_t base){
 u3x_players_check(base);}   /* v7.155 C++ */
/* ===== end agent B b013 ===== */
/* once per frame while the net clock runs and multiplayer is on: the LAN connections are looked after (gt_monitor), then
 * packets are read and sent */
EXT static void gt_frame(uintptr_t base){u3x_gt_frame(base,ol01_print);}   /* r2 G11 */
EXT static void gt_net_time_block(uintptr_t base){u3x_gt_net_time(base);}   /* r2 G11 */
EXT static void gt_master_channel(uintptr_t base){u3x_gt_master_channel(base);}   /* r2 G11 */
/* kinds 75 / 76: the two PS3 f_280d28 call sites PS4 lost (value stubs; always 0 = continue). */
EXT static int gt_kind(uintptr_t base,int kind){(void)base;if(kind==75||kind==76)gt_sync_reset();return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent B b012 ===== */
/* ===== b014: multiplayer over the internet: the online backend =====
 * The same slots as the LAN backend (b010), for rooms that live on a server: PS4 has the calls but nothing behind them. The
 * messages go through the signed-in connection to the community server (b006), which leaderboards and friends use too.
 *    0 start              ready when the player is signed in; first ping after 30 s
 *    1 every frame        a ping every 30 s, reads what the server sent; -1 when the connection is lost
 *    2 stop               forgets unread messages; the connection stays for the other services
 *    3 use a session      session +8 = the backend, at most four sessions
 *    4 make a room 303    5 search 309 (answer 310)    6 join 304    7 leave 307
 *    8 session attribute 318 (mask 3), when it changes    9 kick 311    10 make another member the host 316
 *   11 room flags 320; without a room the session's own fields (+0x204, +0xf0)
 *   12 member data 314 (session +0x12f0 / +0x12f4)    13 attribute 318 (value 4 or 0, mask 4)
 *   14 order of the next hosts 322; without a room only session +0xe0 = 1
 *   15 room name from the player's name and a time, 323    16 room name from session +0x20, 323
 * Messages (little endian; sizes in bytes): 301 hello 48, 302 its answer 16, 303 room 232, 304 join 88, 305 joined 160 + 104
 * per member (name[36], u16 id +36, u8 NAT +38, u8 data length +39, data[64] +40), 306 member joined 120, 307 leave 16, 308
 * left 24, 309 search 36, 310 results 16 + 56 each, 311 kick 16, 312 kicked 16, 313 room closed 16, 314 member data 80, 315
 * changed member data 80, 316 new host 16, 317 host changed 16, 318 attribute 16, 319 changed 16, 320 room flags 16, 321
 * changed 16, 322 next hosts 16 + 2 each, 323 room name 144, 324 changed 144, 325 ping 4, 326 second hello 8. A message
 * travels in a frame 0x0400 + (number - 300) to the server and 0xC400 + (number - 300) from it. The hellos are not needed:
 * signing in replaces them.
 * Session fields besides those of b010: +0x14 pool, +0x20 room name (128), +0xb0 / +0xb4 search done, result, +0xc8 / +0xcc
 * leave done, result, +0xe0 order sent, +0xe8 name sent, +0xf0 flags set, +0xf8 game type, +0x204 room flags, +0x218 number of
 * results, +0x220 results (56 bytes each: room +0, host's name +8, +0x2c, +0x34), +0x12ec attribute. The game's functions for
 * news of a room are slots of the session's own table: 1 made, 2 joined, 5 lost, 6 kicked, 7 host changed.
 * Own choices: a request carries the session's number + 1, so that the answer finds its session (answers with an unknown
 * number are dropped); region and languages are 0; the time in a room's name is a tick count, it only has to differ.
 * Diagnostics eb[128..159]: [128] backend address low, [129] starts, [130] result of the start, [131] slot calls, [132] last
 *   slot, [133] messages sent, [134] last sent number, [135] messages received, [136] last received number, [137]
 *   pings, [138] rooms made, [139] joins, [140] searches, [141] leaves, [142] search results, [143] members added, [144]
 *   members removed, [145] kicked or closed, [146] host changes, [147] receive buffer overflows, [148] unknown session
 *   numbers, [149] frames without a sign-in, [150] state of the online start, [151] ticks waited for the sign-in. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
typedef struct {
 void *vt;
 char name[0x24];                 /* PS3 +4: online id (net +0x3a8 = PS4 0x17d6010) */
 uint8_t *bind[4];                /* PS3 +0x50 + 0x8f28 i: the bound sessions */
 float next_ping;                 /* PS3 +0x24cf8 */
 uint32_t rxlen;                  /* PS3 +0x23cf4 */
 uint8_t rx[0x1000];              /* PS3 +0x23cf8 */
 uintptr_t base;
} OnbBe;
static OnbBe onb_object EXT_BSS;
static void *onb_vt[32] EXT_BSS;
static uint8_t onb_msg[0x100] EXT_BSS;
/* v7.211 C++: slots 0 and 2..16 and their helpers are u3x_onb_* in u3x_fixes.cpp; slot 1 (Update) stays here with the
 * session-wire block */
static OnbBe *onb_obj(uintptr_t base){return (OnbBe*)u3x_onb_obj(base);}
static void onb_strcpy(char *d,const char *s,unsigned n){u3x_onb_strcpy(d,s,n);}   /* f_d78874 */
static void onb_note(int slot){u3x_onb_note(slot);}
static uint8_t *onb_by_room(OnbBe *be,uint64_t room){return u3x_onb_by_room(be,room);}
static uint8_t *onb_by_cookie(OnbBe *be,uint32_t c){return u3x_onb_by_cookie(be,c);}
/* sw01 (scratch/session-wire): the messages go over the PS3 session socket (smn_*, local-only block) while it is live; the community
 * frames below stay the fallback. Without that block (the shared copy) these stubs leave the frame path alone. */
#ifndef SMN_ON
#define smn_up() 0
#define smn_send(m,n) (-1)
#define smn_pull(rx,len,cap) (-1)
#define smn_len(m,n) 0u
#define smn_swap(m,n) 0u
#define smn_got(m,id) ((void)0)
#define smn_unknown(m,n) ((void)0)
#define smn_attach(on) ((void)0)
#define SMN_TICK(b,s) ((void)0)
#define rc_signing_in() 0
#define onp_pending() 0
#else
#define SMN_TICK(b,s) do{smn_tick(b);nl_flush(s);}while(0)
#endif
static int onb_send(const void *msg,uint32_t n){return u3x_onb_send(msg,n);}   /* f_94a1c8(conn, msg, n, 1) */
static void onb_rx(const uint8_t *p,uint32_t n){u3x_onb_rx(p,n);}
static uint64_t onb_pj[4] EXT_BSS;   /* v7.109 join: the room each binding's pending Join (304) asked for */
static void onb_wire(uintptr_t base,const char *what,uint8_t *ss,uint64_t room,const char *b,int32_t v){u3x_onb_wire(base,what,ss,room,b,v);}
static void fl_md(LanBe *be,uint8_t *ps){u3x_fl_md(be,ps);}   /* v7.87 rf21: member data to the party on LAN or online */
/* ---- Update: received messages (f_3845bc 0x384704..0x385258) ---- */
/* sw06 (scratch/session-wire): STEP 2 BEGINS HERE. Called once per 305 (room created or joined), before anything else uses the
 * room: ss +0x18 room id, +0x12e4 this member's id, +0x12e8 the host's, members ss +0x680 + 0x120 i (active +0x25, name +0,
 * id +0x2c, nat +0x30, data length +0x3c, data +0x40). PS3 1.19: NP signaling to each member + the room-server objects
 * (table +0x48 / +0x54, ports 6301 / 6302); here: the account server's signaling + direct UDP 3658 (next agent). Empty until then. */
/* v7.110 link: one member of a room (305 list, 306, 317). Its connection entry exists (lnb_add_member -> lnb_cm_get); a
 * member of the MATCH session is "heard now" (the monitor's 20 s, f_287238, start at the match-room join, not at the
 * entry's creation at the party join), and an entry without a link is (re)armed. */
static void onb_member_link(uintptr_t base,uint8_t *ss,const char *name){u3x_onb_member_link(base,ss,name);}   /* v7.212 C++ */
static void onb_peer_begin(uintptr_t base,uint8_t *ss){u3x_onb_peer_begin(base,ss);}   /* v7.212 C++ */
static void onb_info(LnbInfo *in,const uint8_t *r){u3x_onb_info(in,r);}   /* v7.212 C++ */
static uint32_t onb_msg_in(OnbBe *be){return u3x_onb_msg_in(be);}   /* v7.212 C++ */
EXT __attribute__((used)) static int64_t onb_s1(OnbBe *be){return u3x_onb_s1(be);}   /* v7.212 C++ */
EXT __attribute__((used)) static int64_t onb_s_nop(void){return u3x_onb_s_nop();}   /* v7.212 C++ */
/* ---- online NetInit, Play Online, shutdown ---- */
static uint8_t onb_mode EXT_BSS;          /* Play Online chosen (PS3: NetInit's LAN argument 0) */
#define ONB_ON (X.eb[0]&0x10)             /* U3MP_ONLINE_MM=1 */
static void onb_fail_dialog(uintptr_t base,ProfileState *s){u3x_online_failed(base,s);}   /* v7.178 C++ */
/* The "Play Online" buttons (0xed9d8ae1, 0x97beb44e; PS4 callback 0x66e500). Signing in needs the name of a profile, so the
 * button opens the page with the profiles first (0x4608c1ad, the same as for LAN), and multiplayer starts after the choice.
 * Without a server the player gets the message that the online service cannot be reached (0x88a082af), and nothing starts. */
EXT static void onb_play_online(uintptr_t base,ProfileState *s){
 if(u3x_svc_play_gate(base,s))return;   /* v7.254 svc: content rating, ban (SPEC-services R15 / R9) */
 u3x_play_online(base,s);}   /* v7.178 C++ */
EXT static void onb_lan_chosen(void){u3x_lan_chosen();}   /* v7.178 C++ */
/* startup_tick phase 1, before NetInit: the profile name goes to net +0x3b8 (as the LAN path does a little later) and
 * the community sign-in (b006) is awaited, up to 10 s (PS3 f_94a834's send / receive timeouts). PS3 connects in the NetInit
 * worker after the main-thread part and shuts that part down again on failure; waiting first leaves nothing to undo.
 * Returns 1 while waiting, 0 to go on, -1 after a failure (dialog shown, startup stopped). */
EXT static int onb_signin_wait(uintptr_t base,ProfileState *s){
 return u3x_signin_wait(base,s);}   /* v7.178 C++ */
/* PS3 1.19 NetInit worker, online branch 0x2970d4..0x2971f4 and the shared part 0x2972a0..0x297430 with net +4 = 0. */
EXT static int onb_netinit(uintptr_t base,ProfileState *s){
 return u3x_online_netinit(base,s);}   /* v7.178 C++ */
EXT static int onb_lan_flag(void){return !(onb_mode==1&&ONB_ON);}   /* b044: offline mode (2) runs the LAN backend */
static void *onb_mgr(uintptr_t base){return onb_obj(base);}
#pragma clang section text="" rodata=""
/* ===== end agent B b014 ===== */
/* ===== b044: "Play Online" always starts multiplayer first =====
 * The online page once opened empty: in builds without U3MP_ONLINE_MM the button went straight to the lobby page 0x53cbb5f2
 * while multiplayer was still off (0x17d5c61 = 0), and then every list answers with an empty text. So every build has the
 * kind-90 hook, and Play Online always goes: profile page, Connecting page, start, lobby. Calls of the same callback from
 * other pages still go on to the game's old code (onb_shell_route).
 * The offline mode that this part once had (the online lobby on the LAN backend, U3MP_ONLINE_OFFLINE, eb[1] bit 11) is
 * switched off: no lobby without a server (op03). Where it is still tested: Find Game would show the message 0x88a082af, and
 * the other rows would work as on LAN.
 * Diagnostics: eb[150] = 7 when a failed sign-in fell back to offline; k44_d[0] offline entries, [1] offline Find Game
 * refusals, [2] calls handed to the old code (from PAGE_PROFILE). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t k44_d[4] EXT_BSS __attribute__((used));
EXT static int onb_offline_ok(void){return 0;}   /* op03: no lobby without the server (was U3MP_ONLINE_OFFLINE, eb[1] bit11) */
/* The same callback (0x66e500) is the "Multiplayer" button of PAGE_PROFILE 0x82d5c00b / 0x2c3d7d0f, where the shell (0x2051000
 * with arg 0) opens PAGE_MULTIPLAYER_CHOICE: kept. Play Online itself is the call from PAGE_MULTIPLAYER_CHOICE 0x1e66a744
 * (button 0xed9d8ae1, PS3 context 0) or PAGE_COOP_CHOICE 0xb0e67b0e (button 0x97beb44e, context 1; the shell did nothing
 * there), both PS3 f_296628. */
EXT static int onb_shell_route(uintptr_t base){
 uint32_t pg=active_page(base);
 if(pg==0x1e66a744u||pg==0xb0e67b0eu)return 0;
 k44_d[2]++;((int(*)(void))(base+0x2050100u))();return 1;}
EXT static int onb_rows_online(void){return !onb_lan_flag()||onb_mode==2;}
EXT static void onb_go_offline(void){onb_mode=2;k44_d[0]++;}
EXT static int onb_offline_find(uintptr_t base,ProfileState *s){   /* Find Game row (action 0x649e809a) */
 if(onb_mode!=2)return 0;
 if(m03_spoof_find())return 0;   /* agent M m003: U3MP_MM_SPOOF: PS3's Find Game path (PAGE_PLAYLISTS) */
 k44_d[1]++;onb_fail_dialog(base,s);return 1;}
#pragma clang section text="" rodata=""
/* ===== end agent B b044 ===== */
/* ===== agent B b015: peer addresses for online rooms (the connection manager's NP branch) =====
 * PS3 1.19 connected the members of an online room through NP signaling: AddMember f_380960 -> f_39fc5c (connection
 * manager, NP branch when the LAN flag +0x43b4 is 0) activates a signaling connection to the member's NP id; the signaling
 * callback (f_39f900 / 0x3a0240 region) stores the peer's address and the connection handle in the entry, and the game
 * traffic goes through the UDPP2P socket f_9492d4 (port 3658). PS4 / the PC have no NP signaling. The replacement
 * (ONLINE-IFACE-C section 5, ONLINE-PROTOCOL 0x05xx):
 *   - NAT_PROBE: every 20 s while online, the game socket (UDP 3233, b012) sends a 16-byte datagram {'U3NP', u32 version 1,
 *     u32 player id, u32 0} to the community server's address and port (UDP). The server records the address and port it
 *     sees (the NAT mapping) for that player, if it comes from the player's TCP address.
 *   - PUSH_PEER_ADDR 0xC501 {str8 name, u8[4] IPv4 (network order), u16 port}: the server sends each room member the
 *     recorded endpoint of every other member (on join and whenever an endpoint changes).
 *   - The NP branch of f_39fc5c: a new entry takes the endpoint known for the name (ip, port, handle 1 = "signaling
 *     connected"); without one it stays address-less (handle 0) until PUSH_PEER_ADDR arrives, which fills every active
 *     entry of that name (PS3: the signaling event handler). b012's pump sends to entries with a handle and a port, so both
 *     sides start sending as soon as both endpoints are known; the first packets open the NAT mappings (hole punching).
 * Diagnostics eb[160..167]: [160] probes sent, [161] peer addresses received, [162] entries filled, [163] table size,
 *   [164] last peer ip, [165] last peer port. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
typedef struct { char name[0x24]; uint32_t ip,port; } OnbAddr;
static OnbAddr onb_addr[32] EXT_BSS;
static uint32_t onb_naddr EXT_BSS;
static int32_t onb_probe_at EXT_BSS;
static void onb_cm_fill(uint8_t *e,uint32_t ip,uint32_t port){
 *(uint32_t*)(e+0x2c)=ip;*(uint16_t*)(e+0x30)=(uint16_t)port;*(uint32_t*)(e+0x34)=1;X.eb[162]++;}
/* f_39fc5c NP branch (from lnb_cm_get, entry just created, not this PC) */
static void onb_cm_np(uintptr_t base,uint8_t *e,const char *name){
 (void)base;for(uint32_t i=0;i<onb_naddr;i++)if(!lnb_strcmp(onb_addr[i].name,name)){onb_cm_fill(e,onb_addr[i].ip,onb_addr[i].port);return;}
 if(pl_np_fn){pl_np_fn(base,e,name);return;}   /* pl01: sceNpSignalingActivateConnection = lookup + handshake; the entry is filled once active */
 *(uint32_t*)(e+0x2c)=0;*(uint16_t*)(e+0x30)=0;*(uint32_t*)(e+0x34)=0;}
/* PUSH_PEER_ADDR (b006 receive path) */
static void onb_peer_addr(uintptr_t base,const uint8_t *p,uint32_t n){
 if(n<1)return;uint32_t l=p[0];if(1+l+6>n||l>=0x24)return;
 char name[0x24];clear(name,sizeof(name));for(uint32_t i=0;i<l;i++)name[i]=(char)p[1+i];
 uint32_t ip=*(const uint32_t*)(p+1+l),port=*(const uint16_t*)(p+1+l+4);
 X.eb[161]++;X.eb[164]=ip;X.eb[165]=port;
 uint32_t k=0;for(;k<onb_naddr;k++)if(!lnb_strcmp(onb_addr[k].name,name))break;
 if(k==onb_naddr){if(onb_naddr<32)onb_naddr++;else k=31;}
 copy(onb_addr[k].name,name,0x24);onb_addr[k].ip=ip;onb_addr[k].port=port;X.eb[163]=onb_naddr;
 uint8_t *m=LNB_CM(base);if(m[0x4db4])return;
 for(int i=0;i<32;i++){uint8_t *e=lnb_cm_entry(base,i);if(e[4]&&!lnb_strcmp((const char*)(e+7),name))onb_cm_fill(e,ip,port);}}
/* NAT_PROBE, from the per-frame tick while the online object is the manager */
static void onb_probe_tick(uintptr_t base){
 if(!onb_mgr(base)||OL.st!=2||!gt_sock[0].open)return;
 int32_t now=loc_now(base);
 if(onb_probe_at&&now-onb_probe_at<0)return;
 onb_probe_at=now+20*300;if(!onb_probe_at)onb_probe_at=1;
 uint32_t pk[4]={0x504e3355u,1,OL.player,0};                                       /* 'U3NP' */
 if(gt_sendto(&gt_sock[0],pk,16,OL.ip,OL.port)>0)X.eb[160]++;}
static void onb_addr_reset(void){onb_naddr=0;onb_probe_at=0;}
#pragma clang section text="" rodata=""
/* ===== end agent B b015 ===== */
/* ===== b016: what the rows of the online lobby do =====
 * Find Game (0x649e809a) opens the playlists (page 0x0b7714b5) for one user in net game mode 1 (0x17d603c). Community
 * (0x8891e664) opens page 0xdb53e8ff. There is no Store row (the owner's decision, b017).
 * Starting to search (action 0xa0448333) is up to the party's host: the party gets message 0x118 with the match room, the net
 * state 0x1b68810 becomes 20 (its clock 0x1b68814 starts now), and the matchmaking page 0xe35f0f1a opens. Anybody else leaves
 * the party instead and goes back. A match room that is still open is left.
 * Diagnostics eb[168]: last online row action, eb[169]: matchmaking starts. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static void onb_lobby_action(uintptr_t base,ProfileState *s,uint32_t action){
 u3x_lobby_action(base,s,action);}   /* v7.140 C++ */
EXT static int onb_catch(uintptr_t base,ProfileState *s,uint32_t id){
 return u3x_start_match_catch(base,s,id);}   /* v7.140 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b016 ===== */
/* ===== b017: the vote for the next map (matchmaking page 0xe35f0f1a, widget 0xdc6e89d8) =====
 * PS4's own list for it is empty (0x75c890), so the widget gets kind 0xcf with tag 0x4c414e50 and is answered here: the
 * candidates with their map and picture, the game type, in co-op the difficulty (0xc07f185f, 0x461748d6, 0xed7fc910,
 * 0xb0a09a11, 0x36c8ca98), and the votes. It only answers on its tab (0xbd1d2c53) while a vote is on.
 * Answers go to: text through set_text, picture into event [2], [4..12], values into [14]; asked at [0x13], column at [0x15].
 * PS4 data: vote 0x17d7760 (+8 / +0xc candidates, +0x10 / +0x14 counts), its state 0x17d7784, game manager 0x17cb060 (net game
 * s16 +0x661c, difficulty +0x6a48).
 * PS4 tables: net games 0x3b9a067d (0xd0 apart: +4 playlist, +8 name, +0xc type), playlists 0x0dec97a4 (0x98 apart: +0 id, +4
 * name, +8 subtitle), game types 0xf985c7b6 (0x58 apart: +0 name), 0xc1b0be0d for "is this co-op" (0x68 apart: +0 key, co-op
 * at +0x28). PS4's own search in that last table (0x73f7d0) also asks whether the player has unlocked the entry, which is
 * wrong here, so it is not used.
 * Diagnostics: eb[170] widgets retagged, eb[171] asks, eb[172] asks while a vote is on, eb[173] last question. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static void retag_mm_vote(uint8_t *page){
 u3x_retag_mm_vote(page);}   /* v7.212 C++ */
EXT static uint8_t *mmv_playlist(ProfileState *s,uint32_t id){
 return u3x_mmv_playlist(s,id);}   /* v7.212 C++ */
EXT static const uint8_t *mmv_rule(ProfileState *s,int32_t i){
 return u3x_mmv_rule(s,i);}   /* v7.212 C++ */
EXT static int mmv_coop(uintptr_t base,ProfileState *s){
 return u3x_mmv_coop(base,s);}   /* v7.212 C++ */
EXT static const char *mmv_diff(uintptr_t base,ProfileState *s,uint32_t n){
 return u3x_mmv_diff(base,s,n);}   /* v7.212 C++ */
EXT static int mmv_source(uintptr_t base,int32_t *ev,ProfileState *s){
 return u3x_mmv_source(base,ev,s);}   /* v7.212 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b017 ===== */
/* ===== b018: the lobby's stage goes away when a match or a film starts =====
 * The game takes the stage out of its list of wanted levels when a match or a film starts and asks for it again on the way
 * back to the lobby. The helper's stage_tick (it runs with every page that lists players) saw the stage missing and asked for
 * it again at once. So the stage stayed visible in the match, and the next film crashed (0x122551), because its collision
 * data had been used by the match already.
 * Now stage_tick sees that the entry went away while the stage's name stayed the same and leaves the stage alone until the
 * game asks for it again or names another one. In case the game never does after a match: 300 calls after the match,
 * stage_tick asks for the stage itself.
 * Switches: U3MP_STAGE_LOGOUT=0 (eb[0] bit 5) = as before, U3MP_STAGE_LOGOUT_FALLBACK=0 (eb[0] bit 6) = never by itself.
 * Diagnostics: eb[174] times the stage went away, eb[175] back with a new stage name, eb[176] back through the game, eb[177]
 * back by itself after a match, eb[178] stage_tick calls skipped, eb[179] sid of the stage. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static uint32_t b18_on EXT_BSS,b18_sid EXT_BSS,b18_prev EXT_BSS,b18_was2 EXT_BSS,b18_idle EXT_BSS;
EXT static int stage_logout_hold(uintptr_t base,ProfileState *s,const char *stage){   /* 1 = stage_tick returns now */
 (void)s;
 if(X.eb[0]&0x20){b18_on=0;b18_prev=0;return 0;}
 if(*(uint32_t*)(base+0x17d1868)==2){if(b18_on){b18_was2=1;b18_idle=0;}return 0;}   /* in a match: stage_tick's own path */
 if(!stage[0]){b18_on=0;b18_prev=0;return 0;}
 uint32_t sid=crc_sid(stage);
 int present=level_want_entry(base,sid)!=0;
 if(b18_on){
  if(sid!=b18_sid){b18_on=0;X.eb[175]++;}                  /* f_30e43c mode 1/2 named another stage */
  else if(present){b18_on=0;X.eb[176]++;}                  /* a native f_30e43c call wanted it again */
  else if(b18_was2&&!(X.eb[0]&0x40)&&++b18_idle>=300){b18_on=0;X.eb[177]++;}
  else{X.eb[178]++;b18_prev=0;return 1;}
  b18_prev=present?sid:0;return 0;}
 if(!present&&b18_prev==sid){                              /* unwanted under the same name: the mode-3 logout */
  b18_on=1;b18_sid=sid;b18_was2=0;b18_idle=0;X.eb[174]++;X.eb[179]=sid;b18_prev=0;return 1;}
 b18_prev=present?sid:0;
 return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent B b018 ===== */
/* ===== b019: the scoreboard with Select, and the results after a round =====
 * PS4 has no code left that opens or draws these pages during a match. The value stub of kind 77 (0x571235, where the frame
 * draws the menu) works out what each screen shows and draws it before the menu.
 * What the player sees: Select shows and hides the scoreboard (page 0xf650325d); the results and scoreboards of the end of a
 * round or match open and fade by themselves; while one is open the menu behind it can be dimmed.
 * Each screen has an object at 0x17dd670 + screen * 0x74: +0 u8 dead or watching, +4 f32, four pages from +8, 24 bytes each
 * {+0 u8 on, +4 f32 how visible, +8 f32 speed, +12 u8 dims the menu, +16 page, +20 start time}, +0x68 the last game state,
 * +0x6c "show the results" (set by DcNetShowResults and DcNetHideResults). Pages: 0 scoreboard of the Select button, 1 none,
 * 2 results, 3 scoreboard; PS4 leaves number 3 empty (+0x60), so the helper fills it in once (eb[191] counts that).
 * Drawing a page over the game uses PS4's own menu code: the page list menu+0x390 (0xa0 apart, id at +0x10), layout 0x624500,
 * frame and prompts 0x627520, its children with their own draw functions, input 0x658050, and commands of the pad off
 * while a page needs it (0x10dda70). The menu's dimming is menu+0xdd4 / +0xdcc.
 * Other PS4 fields: game manager +0x6808, +0x680c, +0x6810, +0x6a24, +0x6cb0, local players +0x370 + 8 * i, players +0x390 +
 * 0x9c0 * i (dead while the last appearance +0x3a0 is older than the death +0x39c); film being recorded 0x17c5b70; pads
 * *(0x16e2fa0)+0x7e0 + i * 0x1d8 (held +0x94, new +0x9c; Select = 0x100000).
 * Limits: PS4 draws the menu of screen 0 only, so screen 1 is worked out but only counted (eb[186]). The +4 value is not kept,
 * because nothing reads it.
 * b020: all four pages can open; U3MP_RESULTS_SLOT0=1 (eb[0] bit 7) allows only the Select scoreboard (eb[188] counts the
 * others).
 * Switch U3MP_RESULTS=0: no stub, no such pages.
 * Diagnostics: eb[180] hook frames, [181] runs, [182] pages drawn, [183] draws refused (no page, bad pointer or menu open),
 * [184] last page drawn, [185] Select presses, [186] screen-1 draws not drawn, [187] dim requests, [188] pages 1 to 3 held
 * back, [189] checks of PS4's functions failed, [190] last visibility of page 0 as bits. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* v7.208 C++: f_376b14 / f_3768cc and their helpers are u3x_r19_* in u3x_fixes.cpp */
EXT static void ol01_tick(uintptr_t base);
EXT static void rc_auto_tick(uintptr_t base);
EXT static int r19_frame(uintptr_t base,ProfileState *s){return u3x_r19_frame(base,s);}
#pragma clang section text="" rodata=""
/* ===== end agent B b019 ===== */
/* ===== b021: a film can start after a match (crash 0x122551) =====
 * PS4 can load the collision data of a level only once: the loader (0xdfcd0) changes the data in place, marks it as used
 * (header +0x38 bit 0) and gives nothing back the second time. A level that stays loaded while the physics world is built
 * again, as the lobby's stage at the start of a film, then crashed the game.
 * The data are still good, so the stub of kind 78 (at the load call 0x1133c6c) answers with the address the first load gave:
 * the place of the contents that the data's own header names (section entries from +0x40, 0x30 apart, start at +0x14; section
 * number at +0x18, offset at +0x1c). The first load is the game's own.
 * U3MP_HK_REUSE=0 leaves the stub out. eb[192] load calls seen, [193] reuses, [194] reuse refused (header check), [195] last
 * contents offset, [196] low 32 bits of the last reused data's address. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static int hk21_load(uint64_t *r){return u3x_hk21_load(r);}   /* r2 S08 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b021 ===== */
/* ===== b022: the cinema's list of system modules (crash at Start Cinema, memory-ps4.cpp:172) =====
 * The cinema switches to a list of system modules named "multi-player-cinema", and PS4 knows only one list, "single-player",
 * so the game stopped. That one list holds everything the cinema needs on PS4. The helper adds an entry of the cinema's name
 * that points to the same list, so nothing is loaded or unloaded, and leaving the cinema goes back as usual.
 * The table: 0x1809440, ten entries of 0x30 bytes {char name[32], +0x20 module list, +0x28 value}, count 0x1809620. The entry
 * is added once, right before the game looks for it (kind 79 at 0x66699f). Without a "single-player" entry the game's list
 * 0x16fb760 is used; a full table is left alone.
 * U3MP_CINEMA_CONFIG=0 leaves the stub out. eb[197] entries added, [198] refused (table full), [199] cinema starts seen. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static int sk22_push(uintptr_t base,uint64_t *r){return u3x_cinema_config_push(base,r);}   /* r2 S04 */
#pragma clang section text="" rodata=""
/* ===== end agent B b022 ===== */
/* ===== b023: the tab bar while a film plays: its controls =====
 * PS4 has a stop instruction where the bar should be updated and drawn (0xc3534d), so a film stopped the game after about
 * 13 s. Up and down move between the tabs (a held button repeats, nothing moves while cancel is held), and confirm sends the
 * tab's action to the menu. Which tabs there are depends on the film's camera, on pause and on what is loaded; while a
 * screenshot is taken nothing changes. The drawing is b026.
 * The bar is at HUD+0x2408: +0 cursor, +4 smoothed cursor, +8 page to open, 14 entries of 24 bytes from +0xc {+0 page, +4
 * second page, +8 text, +20 id}, +0x15c their number, +0x160 the visible ones (14 x 8), +0x1d0 how many, +0x1d4 how
 * visible, +0x1d8 time.
 * What it reads on PS4: screenshot running 0x1acab60+0x13; width of the picture 0x18c6b34+0x24; game manager
 * 0x17cb060 +0x6cb0 / +0x6cb1; film 0x17c3ba8: camera mode +0x1e68, +0x31c bit 0; pause 0x17c3571 / 0x17c3572; film loaded
 * 0x17c5cf8+8; pad *(0x16e2fa0)+0x7e0: new +0x94, held +0x9c, confirm 0x2000, cancel 0x4000 (exchanged when
 * *(0x1b24b80)+0x39b4 is set), up 0x80, down 0x20.
 * PS4 does not know whether a film has been edited, so that counts as no. A cursor outside the visible tabs is not used
 * (eb[205]).
 * Switches: U3MP_CIN_HUD=0 leaves the stub out (the game stops as before); U3MP_CIN_HUD_SKIP=1 (eb[1] bit 0) shows no bar.
 * Diagnostics eb[200] stub entries, [201] updates run, [202] screenshot skips, [203] draws skipped, [204] tab actions sent,
 * [205] cursor guard, [206] last visible count, [207] checks of PS4's functions failed, [208] last page sent. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* agent B b029: a tab entry is el+0xc + i*0x18 (4-aligned: 0xc3dba0 builds them in place), not an allocation, so the
 * 8-aligned stage_ptr_ok refused every entry (TEST v5.93f: b026 eb221 = 8 per draw, b023 eb205 on confirm). */
EXT static int k29_eok(const void *p){
 return u3x_k29_eok(p);}   /* v7.212 C++ */
EXT static int k23_callees(uintptr_t base){
 return u3x_k23_callees(base);}   /* v7.212 C++ */
EXT static int k23_rep(uintptr_t base,uint8_t *pad,uint32_t m){
 return u3x_k23_rep(base,pad,m);}   /* v7.212 C++ */
EXT static void k23_action(uintptr_t base,uint32_t id){
 u3x_k23_action(base,id);}   /* v7.212 C++ */
EXT static void k23_update(uintptr_t base,uint8_t *el){
 u3x_k23_update(base,el);}   /* v7.212 C++ */
static int k26_draw(uintptr_t b,uint8_t *el,uint8_t *rbp);            /* agent B b026 (below) */
static volatile uint32_t i03_d[8] EXT_BSS __attribute__((used));   /* agent I i003 (header in the agent I region) */
EXT static int k23_hud(uintptr_t base,uint64_t *r){
 return u3x_k23_hud(base,r);}   /* v7.212 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b023 ===== */
/* ===== b024: the ring around the HUD's counter =====
 * PS4 shows the counter ("x3") of some game types but has a stop instruction where its progress ring should be (0xc37a97), so
 * the game stopped there. The ring is the one of t009 (t9_ring), smaller, with radius 30 to 50 at scale 0.475 and depth 0.0;
 * place and colour come from the HUD's settings (0x9353ed16: place +0x120, style +0x128 with its colour at +0x18), the
 * progress from 0x745240 (a float in xmm0, read through k24_f0), the picture from HUD+0x1a90+0x5d0.
 * U3MP_HUD_RING_X=0: stub left out (the game stops as before). eb[210] stub entries, [211] rings drawn, [212] refused (bad
 * pointer or a check of PS4's functions), [213] last progress bits. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static int k24_ringsite(uintptr_t b,uint64_t *r){                /* r = {r15,r14,r13,r12,rbx,...,rax, [14] = rbp} */
 return u3x_counter_ring_site(b,r);}   /* v7.154 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b024 ===== */
/* ===== b025: a broken texture in a UI picture does not stop the game =====
 * The game crashed (0xe66b0d) in Profile > Emblem, also in split-screen co-op. The step that hands a picture's textures to the
 * graphics card reads up to three texture objects, and an object without a type, or without a description at +8, makes it
 * read address 0. This stub (0xe41d19, where the three are complete) clears such an entry to 0; the guard of c014 (0xe66a67)
 * then puts a transparent texture there, so at worst a picture is missing for a frame.
 * It once also filled in the second texture that some icons need. b040 does that now, so this part is gone (v7.314).
 * U3MP_UI_MATDEF=1 builds the stub in; the builder has it on since v7.314.
 * eb[216] arrays seen, [217] entries filled, [218] refused, [219] last material entry (low), [237] entries cleared, [238] the
 * first word of the last one, [239] its [+8] low, [240] slot | shader low byte << 8, [241] / [242] its name (+0x20 / +0x28). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static int k25_fill(uintptr_t b,uint64_t *r){(void)b;return u3x_k25_fill(r);}   /* r2 S08 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b025 ===== */
/* ===== b040: the emblem icons are visible in their list =====
 * All UI pictures of format DXT1, such as the emblem icons in Profile > Emblem, use a material with two textures
 * ("general/hud/ alpha-icon24": the picture and a transparency map). PS4 hands over only the picture, so the icons stayed
 * blank. The material has a default for the second one ("default-trans").
 * Kind 165 at 0x63dcbb, where a picture's two textures are put together: when the material is that one (entry 0xc of the
 * table at UI context +0x68) and the second texture is empty, it gets an object of the helper's own that points to the
 * material's default (type 2, description at +8). One object per material, at most four. The default is entry 1 of the
 * material's first texture list; it is only a description, not an object, so it cannot be used as it is.
 * U3MP_UI_DEFTEX=0 (eb[1] bit 6) leaves the stub out.
 * Diagnostics k40_d[8]: [0] calls, [1] pictures given the default, [2] materials looked up, [3] lookups failed, [4] first word
 * of the last description, [5] last texture width|height, [6] pictures that had a second texture already. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
typedef struct{uint64_t obj,pad;uint8_t loaded,pad2[15];}K40H;
typedef struct{uint32_t tag,pad;uint64_t tsh;}K40W;
EXT static int k40_deftex(uintptr_t b,uint64_t *r){(void)b;return u3x_k40_deftex(r);}   /* r2 S08 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b040 ===== */
/* ===== b026: the tab bar while a film plays: its picture =====
 * Draws the bar that b023 controls (PS4 has a stop instruction there): a panel, the visible tabs with their texts, the current
 * one marked, and on the tabs with a timeline the film's length, the current second, the markers of its clips and the speed.
 * PS4's own functions do the drawing: pictures 0x11b8dd0 (material 0x11b89b0), panels 0x640ac0 and 0x63d6f0, plain and
 * textured rectangles 0xe42310 (4 points of 0x40 bytes: x, y, 0, u, v, 0, 0, 0, colour, 1, 1, 1, 1), texts 0xf1d9f0 with names
 * from 0xf32ae0. The drawing context is the HUD's own, [rbp-0x11f8] of the hook's frame.
 * A text's parameters on PS4: +0 x, +4 y, +8..+0x1c clip, +0x20 / +0x24 scale, +0x28 colour (a<<24 | b<<16 | g<<8 | r),
 * +0x30 font (-1 = the language's own), +0x34 flags (4 = only measure), +0x50 matrix, +0x90 = 1.0, +0x94 / +0x98 width and
 * height.
 * Film data at 0x17c3ba8: length in seconds +0x158, clip +0x1e8c, a clip's markers +0x3cc + clip * 0x2a8 + 8 * n {short kind,
 * int time}, their number +0x3c8 + clip * 0x2a8, name +0x1e6c (PS4 never fills it, so it stays empty); the current second
 * comes from 0x6a2700, the speed from 0x16e716c.
 * Own limits: more than 14 visible tabs, an empty tab, a clip number of 10 or more and more than 64 markers are not drawn.
 * Switch U3MP_CIN_HUD_DRAW=0 (eb[1] bit 1): no picture (eb[203]). Diagnostics eb[220] draws, [221] refused (check of PS4's
 * functions or pointers), [222] last visible count, [223] last current second, [224] last film length, [225] labels, [226]
 * markers, [227] marker guard, [228] speed texts, [229] screenshot skips. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
typedef struct{uint64_t fn,i[6],x[5],s[2],al;}K26C;
EXT static uint64_t k26_call(K26C *c){return u3x_k26_call(c);}   /* v7.212 C++ */
EXT static uint64_t k26_f2d(uint32_t f){return u3x_k26_f2d(f);}   /* v7.212 C++ */
EXT static uint32_t k26_fsel(uint32_t a,uint32_t b,uint32_t c){return u3x_k26_fsel(a,b,c);}   /* v7.212 C++ */
EXT static uint32_t k26_rd(const void *p){return u3x_k26_rd(p);}   /* v7.212 C++ */
EXT static void k26_c4(uint32_t *o,uint32_t a,uint32_t b,uint32_t c,uint32_t d){u3x_k26_c4(o,a,b,c,d);}   /* v7.212 C++ */
EXT static uint32_t k26_col(const uint32_t c[4]){return u3x_k26_col(c);}   /* v7.212 C++ */
EXT static void k26_tp(uint32_t *P){u3x_k26_tp(P);}   /* v7.212 C++ */
EXT static void k26_text(uintptr_t b,uint32_t *P,const char *s){u3x_k26_text(b,P,s);}   /* v7.212 C++ */
EXT static const char *k26_str(uintptr_t b,uint32_t id){return u3x_k26_str(b,id);}   /* v7.212 C++ */
EXT static void k26_sprite(uintptr_t b,uint64_t idq,uint32_t idx,const uint32_t col[4],uint32_t x,uint32_t y,uint32_t w,uint32_t h,uint32_t ctr,uint32_t ha){u3x_k26_sprite(b,idq,idx,col,x,y,w,h,ctr,ha);}   /* v7.212 C++ */
EXT static uint64_t k26_tex(uintptr_t b,uint32_t id){return u3x_k26_tex(b,id);}   /* v7.212 C++ */
EXT static void k26_quad(uintptr_t b,uint64_t dc,uint64_t tex,uint32_t x0,uint32_t y0,uint32_t x1,uint32_t y1,const uint32_t col[4]){u3x_k26_quad(b,dc,tex,x0,y0,x1,y1,col);}   /* v7.212 C++ */
EXT static void k26_time(uintptr_t b,char *buf,int32_t s){u3x_k26_time(b,buf,s);}   /* v7.212 C++ */
EXT static int k26_callees(uintptr_t b){return u3x_k26_callees(b);}   /* v7.212 C++ */
EXT static int k26_draw(uintptr_t b,uint8_t *el,uint8_t *rbp){return u3x_k26_draw(b,el,rbp);}   /* v7.212 C++ */
/* ===== end agent B b026 ===== */
/* ===== b041: the tabs of the film bar do something =====
 * Confirming a tab sends its action to the menu, and the menu hands every action it does not know to one callback, which is
 * empty on PS4 (0x672450; the helper has it as kind 12, catch_all). k41_film passes the 14 actions of the film on to the film
 * player as events: 0x38231b34 0x3cf5deed 0x43348860 0x516bfbb8 0x682c6868 0x806c9824 0x887c7d6e 0x953b8f2a 0x9eb9632d
 * 0xa65c61ba 0xbd8d7974 0xc1f65aeb 0xe8184ce8 0xff502160. While a film plays, the process behind the handle 0x1b3ee38 is the
 * player, and PS4's code for these events is complete (0x667d50). They go out with 0x1197380 and four empty values.
 * Switch U3MP_FILM_EVENTS=0 (eb[1] bit 7): not sent.
 * Diagnostics k41_d[4]: [0] calls of the callback, [1] film events sent, [2] last film id, [3] sent with no process. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t k41_d[4] EXT_BSS __attribute__((used));
static uint64_t k41_box[5][4] EXT_BSS;
EXT static int k41_film(uintptr_t b,const int32_t *event){return u3x_film_action(b,event,k41_d,&k41_box[0][0]);}   /* r2 G04 */
#pragma clang section text="" rodata=""
/* ===== end agent B b041 ===== */
/* ===== b027: other players carry the right weapon (crash 0x69acf1) =====
 * A message about a player's weapons names each one by a number. The helper sends the numbers of PS3 1.19: 0 to 19 from a
 * fixed table, then the entries of 0x9e354807. PS4's reader has a table of only 19, so it took every later weapon for the next
 * one in the list; in a film that could be a weapon without a place on the back, and the game crashed.
 * Kind 163 at 0x69a55e replaces PS4's lookup: the id for the number (wtab119, then the list) goes into a cell, and the game
 * goes on at 0x69a60b with rbx = the cell and r15 = r12. A number beyond the list gives id 0, an empty slot.
 * Switch U3MP_WSTAT119=0: stub left out. eb[232] stub entries, [233] numbers of 19 and more, [234] out of range, [235] last
 * number, [236] last id. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static uint32_t k27_cell EXT_BSS;
EXT static int k27_wstat(uintptr_t b,uint64_t *r){                   /* r = {r15,r14,r13,r12,rbx,r11,...,rax} */
 X.eb[232]++;
 uint32_t i=(uint32_t)r[4];X.eb[235]=i;int miss;   /* v7.116 C++ */
 if(i>=20)X.eb[233]++;
 uint32_t id;if(i<20){id=u3x_weapon_fixed_id(b,i);miss=0;}   /* r2 G48: the 20 fixed numbers from the image (was wtab119) */
 else id=u3x_weapon_stat_id(i,0,((uint8_t*(*)(uint32_t))(b+0x11f2e30u))(0x9e354807u),&miss);
 if(miss)X.eb[234]++;
 if(i==19)X.eb[233]++;
 k27_cell=id;X.eb[236]=id;
 r[4]=(uint64_t)&k27_cell;r[0]=r[3];
 return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent B b027 ===== */
/* ===== agent B b033: user request: no Options / Credits / Title Menu ("switch title") prompts on the campaign page =====
 * The Single Player tile of the front-end chooser (PAGE_ROOTPROFILE 0xd45dfcca) opens the campaign menu PAGE_PROFILE
 * 0x82d5c00b. Its rows (batch31 menu.bin) are the single-player ones: Continue, Chapters, New Game, Load Game, Bonuses.
 * Its prompt bar (page prompt datasource 0x28, helper v5.14 / v5.15) adds |S| Options, |T| Credits and R1 Title Menu,
 * which the user has on the Collection's main menu and on the chooser already. With the trim (default) the prompt count
 * (slot 8 0x6342b0, kind 48) answers -1 on that page: the prompt drawer 0x6286e7 and the prompt input 0x625b9b both
 * stop at a negative count ('js'), so nothing is drawn and no prompt button reacts there; Select / Back are not part of
 * this source and stay. The chooser page keeps all three prompts; MP / co-op pages do not use this source.
 * R1 on the campaign page: the v5.15d stub still routes R1 to the prompt bar there, which now has no prompt, so R1 does
 * nothing, which is what retail did (the focused row swallowed R1 and Bluepoint's Title Menu prompt never fired).
 * Switch U3MP_SP_TAB_TRIM=0 (eb[1] bit2): prompts as before. eb[255] counts trimmed count queries. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static int k33_trim(uintptr_t base,uint64_t *ev){
 if(!base||(X.eb[1]&4))return 0;
 if(active_page(base)!=0x82d5c00bu)return 0;
 ev[8]=0xffffffffffffffffull;X.eb[255]++;return 1;}
#pragma clang section text="" rodata=""
/* ===== end agent B b033 ===== */
/* ===== b032: the progress ring of the HUD's objective pictures =====
 * A picture of kind 1, 2 or 5 that shows a progress gets a ring in the colour of its kind (1 red, 2 light blue, 5 dark blue);
 * below a quarter it flashes white three times a second. PS4 has a stop instruction in its place (0xc31074).
 * The ring is the one of t009 (t9_ring) with radius 40 to 50. Fields of the picture (0xd0 bytes each from HUD+0x950, in use at
 * +0xbe): +8 scale, +0x10 depth, +0x3c visibility, +0x50 state (3 = no ring), +0x54 progress; its place on the screen is
 * [rbp-0x160] at the hook; the ring's texture is at module +0x10ec; time 0x17b4a90+0x94 (300 a second). Other kinds get no
 * ring (counted).
 * Switch U3MP_HUDNET_RING=0: stub left out. eb[250] stub entries, [251] rings, [252] other kinds, [253] refused, [254] last
 * kind. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static void g3_icon(uintptr_t b,const uint8_t *el,const uint8_t *mod,uint32_t x,uint32_t y);   /* agent 3 g003 (mp-visual-fixes issue 3), defined at the end of the file so no EXT_BSS symbol moves */
/* v7.111: helper code in C++ (u3x_fixes.cpp, spliced in at the end of this file by helper-source/tools/u3x_splice) */
__attribute__((visibility("hidden"))) void u3x_mode_icon(uintptr_t b,const uint8_t *el,const uint8_t *mod,uint32_t x,uint32_t y,uint32_t mode,void (*log)(uintptr_t,const char*));
__attribute__((visibility("hidden"))) uint32_t u3x_ring_state(const uint8_t *cmd,const uint32_t *end,uint32_t *vlo,uint32_t *vhi,uint32_t *plo,uint32_t *phi);
EXT static int k32_ring(uintptr_t b,uint64_t *r){return u3x_hudnet_ring(b,r,g3_icon,ol01_print);}   /* r2 G47 */
#pragma clang section text="" rodata=""
/* ===== end agent B b032 ===== */
/* ===== b034: the character in the lobby =====
 * The lobby shows the player's character on the stage. On PS4 the helper put it there once when the lobby opened, so after
 * "Start Game", when the stage changes, it never came back. Now k34_scene looks every frame (from lnb_tick, after the net
 * time), and stage_tick only opens the lobby:
 *  - menu closed, or the first player is not a character of the menu any more: the character and its things go (0x5b7040);
 *  - otherwise the lobby's camera runs (0x5b4e60), and the character is put on the stage (0x5b7020) while none is there. It
 *    waits while a page is about to open during a vote (0x17d7760[1]) or in the co-op adventure. For a co-op player of team 1
 *    it is done only while the own look is not loaded yet (0x996a60);
 *  - during a match the scene is told so (0x5b6e40).
 * Ending multiplayer takes the character away too (k34_shutdown, after the friends).
 * PS4: scene 0x17bba90 (character's handle +0x1460, id +0x1468), menu 0x17bd080 (+8 / +0xc: open), first player 0x1bb9500 (its
 * type at +0x30), look manager 0x17f9938 (+0xf70 = character active, packages from +4, 50 slots), match state 0x17d1868.
 * Switch U3MP_LOBBY_SCENE=0 (eb[1] bit 3): old way (camera from stage_tick, nothing at the end).
 * Diagnostics: eb[152] runs, [153] scene opened, [154] scene left, [155] "in a match" calls, [156] times the character
 * appeared, [157] scene opened during a match, [158] last time it appeared {eb[152] low 16, net state << 16, step << 24},
 * [159] stage sid at that time, [230] current word W (below), [231] left at the end of multiplayer.
 * b036: eb[28] left because the menu is closed, eb[29] because the first player is not the menu's, eb[30] menu {+8 |
 * +0xc << 16}, eb[34] type of the first player (0 = none), eb[31] times the character vanished without that, eb[32] the last
 * of them {net state << 24 | scene state << 16 | step << 8 | busy}, eb[33] its frame (eb[152]), eb[35] busy now.
 * b037: what a character that does not appear waits for: eb[36] first package that is not loaded (0x67adb399 = the animations
 * of multiplayer), eb[37] its state (0xff = no entry) | slot << 8 (0xff = the animations), eb[38] packages missing, eb[39]
 * frames waited, eb[40] longest wait, eb[41] eb[36] at the longest wait. A level is loaded when its state (+0x30) is 8.
 * W = state (bits 0-3) | step (4-7) | character there (8) | +0xf70 (9) | busy (10) | left because of (11-12: 1 menu, 2 player)
 *     | menu+8 (13-17) | menu+0xc (18-19) | event (20-21: 1 appeared, 2 vanished) | LAN (22) | net state (24-31).
 * k34_ring: the last 32 records {eb[152], W}, k34_ri the next slot (& 31). A record is written whenever the character appears
 * or vanishes and when W changes, except for changes of state and step alone while the scene is left, and for all but the
 * first change during a match. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static uint32_t k34_ri EXT_BSS,k34_cid EXT_BSS,k34_was EXT_BSS,k34_key EXT_BSS,k34_m2 EXT_BSS;
EXT static int k34_char(uintptr_t sc){   /* scene character handle {+0x1460 ptr, +0x1468 id} live */
 return u3x_scene_character(sc);}   /* v7.155 C++ */
EXT static int k34_busy(uintptr_t base){   /* the MenuScene update's first test (0x5b75f1): 0x16fd088 object vt+0x38 */
 return u3x_scene_busy(base);}   /* v7.155 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent B b034 ===== */
/* ===== b049: the click sounds of three lists =====
 * Picking a row plays the check sound (0), a row that cannot be picked the refused sound (8). The game's own lists do that;
 * the lists that the helper answers were silent. With 0x651fa0 the game plays a menu sound (at most every 15 ticks):
 *  - boosters, medal kickbacks and co-op weapon mods: 0 when the unlock status is 0 (usable) or 1, otherwise 8;
 *  - the "None" row of the kickbacks: 0;
 *  - the paid booster slot: 0 for a booster that the player owns and has not equipped, otherwise nothing.
 * The helper's other lists (co-op weapons, profile, missions, treasures) are silent on PS3 too. Not there: the dialog of a
 * locked row.
 * Switch U3MP_LIST_SOUNDS=0 (eb[1] bit 14, byte 0x4055 bit 6). Diagnostics k49_d: [0] sound 0 plays, [1] sound 8 plays. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t k49_d[4] EXT_BSS __attribute__((used));
EXT static void k49_snd(uintptr_t base,int n){
 if(X.eb[1]&0x4000)return;
 ((void(*)(int))(base+0x651fa0u))(n);k49_d[n?1:0]++;}
__attribute__((visibility("hidden"))) void u3x_k49_booster(uintptr_t base,void *s,uint8_t *list,uint32_t slot,uint32_t user,int32_t row);
__attribute__((visibility("hidden"))) void u3x_k49_kickback(uintptr_t base,void *s,uint32_t user,int coop,int32_t row);
__attribute__((visibility("hidden"))) void u3x_k49_coopmod(uintptr_t base,void *s,uint32_t user,uint32_t weapon,uint8_t *mods,uint32_t n,int32_t row);
EXT static void k49_booster(uintptr_t base,ProfileState *s,uint8_t *l,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *pr,int32_t row){
 (void)loadout;(void)pr;u3x_k49_booster(base,s,l,slot,user,row);}   /* r2 G23 */
EXT static void k49_kickback(uintptr_t base,ProfileState *s,uint32_t user,int coop,int32_t row){u3x_k49_kickback(base,s,user,coop,row);}   /* r2 G23 */
EXT static void k49_coopmod(uintptr_t base,ProfileState *s,uint32_t user,uint32_t wid,uint8_t *mods,uint32_t n,int32_t row){u3x_k49_coopmod(base,s,user,wid,mods,n,row);}   /* r2 G25 */
#pragma clang section text="" rodata=""
/* ===== end agent B b049 ===== */
/* ===== cs02: co-op cash is shown, not awarded =====
 * A LAN co-op game counts the cash of a match and shows it, but gives nothing to the profile. In show-only mode (multiplayer
 * on, a co-op type, no stop or film flag, pm_ranked() = 0) kind 80 answers 1 only for the four places that show or count it:
 * the HUD's team row (0xc34d06), the cash in the medal popup (0x5ae63a), the cash of a medal (0x7ab924) and of another player
 * (0x7b820f). Everything else (profile, XP, rank, missions, treasures) gets PS4's own answer. The stub at 0x7abc96 lets
 * 0x7abb70 write only the match's numbers, without rank or profile. ec[245] = mode: 0 off, 1 show-only, 2 as in v7.38. */
EXT static int cs_display(uintptr_t base,ProfileState *s){
 if(!base||!s)return 0;
 if(!*(volatile uint8_t*)(base+0x17d5c61u))return 0;                                                    /* MP inactive */
 if(!pm_coop(base,s))return 0;                                                                           /* competitive */
 if(*(volatile uint8_t*)(base+0x16e7170u)||*(volatile uint8_t*)(base+0x17cb060u+0x6a24u))return 0;      /* abort / film: 0 on both */
 return !pm_ranked(base,s);}
EXT static uint32_t cs_mode(uintptr_t base,ProfileState *s){
 uint32_t sw=*(uint32_t*)((uint8_t*)s+0x20c0),m=0;
 if(!(sw&0x400u)&&cs_display(base,s))m=(sw&0x800u)?2u:1u;
 X.ec[245]=m;return m;}
EXT static int cs_ranked(uintptr_t base,ProfileState *s,uint64_t *ev){   /* kind 80 at the 0x7270f0 entry; ev[10] = return address */
 if(!base||!s||!ev)return 0;
 uint32_t m=cs_mode(base,s);if(!m)return 0;
 X.ec[238]++;
 uint32_t ret=(uint32_t)(ev[10]-base),site=0;
 if(m==2u)site=0xffu;                   /* U3MP_COOP_CASH_V738=1: every co-op caller, as v7.38 */
 else if(ret==0xc34d06u)site=1;         /* HudNet::Draw team-list row: draw block +0x24 */
 else if(ret==0x5ae63au)site=2;         /* medal award 0x5ae4e0: cash figure of the medal popup 0x5ae240 */
 else if(ret==0x7ab924u)site=3;         /* 0x7ab700: medal cash x booster -> 0x7abb70 */
 else if(ret==0x7b820fu)site=4;         /* 0x7b7dd0: kind-2 cash to the other player -> 0x7abb70 */
 if(!site)return 0;                      /* profile / XP / rank / missions / treasures / commits: PS4's own answer */
 X.ec[239]++;X.ec[240]=site|ret<<8;ev[8]=1;return 1;}
EXT static void cs_add(uintptr_t base,ProfileState *s,uint64_t *r){   /* kind 81 at 0x7abb70 entry: refresh ec[245], count */
 if(!r)return;if(base&&s)cs_mode(base,s);
 X.ec[241]++;X.ec[242]=(uint32_t)r[11];X.ec[243]+=(uint32_t)r[11];X.ec[244]=((uint32_t)r[10]&0xffffu)|((uint32_t)r[12]&0xffffu)<<16;}
/* ===== b047: the plates behind the score in the HUD =====
 * PS4's HUD settings (symbol 0x9353ed16, the block *(symbol+0x78)) name textures that no PS4 file has, so the team plates, the
 * frame of the round score and the backs of messages were invisible. PS3's textures come with the import. Once the settings
 * are loaded, the helper writes PS3's ids into the first word of the picture descriptions the block points to (slots +0x08 to
 * +0x118; texts start with a float and never match):
 *   0xe76d86bf -> 0x7b529321 general/net/mini-score/default                   (8 places)
 *   0xf3388693 -> 0x88869503 general/net/mini-score/hud-round-score-border   (+0x30)
 *   0xec8a98cf -> 0x5c0709ce general/net/mini-score/hud-round-score-fill     (+0x38)
 *   0xd7ab0bb9 -> 0x4b941e27 general/net/message-back/default                (4 places)
 * v7.287: the same for the statue counter in co-op (an icon and six pips in the Monastery's courtyard):
 *   0x4279976b -> 0xd2c0b545 general/net/hud-indicator/statue (+0x188)
 *   0x8c9eba52 -> 0x1c27987c .../square, a filled pip (+0x190)
 *   0xd32f6eff -> 0x2292866d .../empty-square (+0x198)
 * One text (+0x50) stands 100 further right than on PS3 and stays there.
 * Called every frame while multiplayer is on; a block that is done is left alone.
 * Switch U3MP_HUD_SCORE_TEX=0 (eb[1] bit 13, byte 0x4055 bit 5). Diagnostics k47_d: [0] passes that found the block, [1]
 * descriptions changed, [2] last block address (low). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t k47_d[4] EXT_BSS __attribute__((used));
EXT static void k47_hud(uintptr_t base,ProfileState *s){u3x_k47_hud(base,(void*)s,(uint32_t*)k47_d);}   /* r2 S06 */
#pragma clang section text="" rodata=""
/* ===== end agent B b047 ===== */
/* ===== b046: the coloured disc behind a booster's picture =====
 * The disc shows the booster's level: UI pictures 0x5ec0626a (level 0), 0x5936816c (1) and 0x512da466 (2). PS4's menus do not
 * know that kind of row picture, so the row is answered as a plain picture (type 3) that carries the level in a word it
 * does not use: event[4] = 0x2e4c0000 | level.
 * Kind 168 at the start of the picture drawing (0x641560, slot 0x15700) sees that mark and first draws the disc with the same
 * function and the same place, then the picture itself. The disc is a copy of the picture's data with another picture in it:
 * id +0x14, UI number +0x1c, texture +0x48 (from 0x11b89b0). No disc when it is missing or not loaded.
 * A level below 0 counts as 0, and so does the "none" picture 0xd8b04236. The level pips in the HUD's booster message are
 * PS4's own.
 * Switch U3MP_BOOSTER_RING=0 (eb[1] bit 12, byte 0x4055 bit 4): plain pictures.
 * Diagnostics k46_d: [0] discs drawn, [1] marked answers, [2] disc missing in the UI table, [3] disc not loaded. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t k46_d[4] EXT_BSS __attribute__((used));
__attribute__((visibility("hidden"))) int u3x_k46_op4(uintptr_t base,void *s,int32_t *ev,uint8_t *list,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *profile,uint32_t *counters);
__attribute__((visibility("hidden"))) int u3x_k46_draw(uintptr_t base,const uint64_t *r,uint32_t *counters);
EXT static int k46_op4(uintptr_t base,ProfileState *s,int32_t *event,uint8_t *l,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *pr){
 return u3x_k46_op4(base,s,event,l,slot,user,loadout,pr,(uint32_t*)k46_d);}   /* r2 G23 */
EXT static int k46_draw(uintptr_t b,uint64_t *r){return u3x_k46_draw(b,r,(uint32_t*)k46_d);}   /* r2 G23: kind 168, entry of 0x641560 */
#pragma clang section text="" rodata=""
/* ===== end agent B b046 ===== */
/* ===== b043: the "Connecting" page: its bar and its text =====
 * PS4 has the page (0x9e1863b1) with its bar and text, but nothing tells it how far the start of multiplayer is. The helper
 * writes the step to 0x17d5c58+0x3e0; the bar shows step / 44:
 *    0 the page opens (begin_startup), and again after the wait for the online services (startup_tick, phase 1)
 *    5 before the memory for the network        7 before the LAN or online backend starts
 *   43 before the profile is loaded            44 multiplayer is on
 * The text changes only for the steps 8 to 18, which stand for downloads from the maker's old server. The import brings that
 * content, so those steps, their text and the page that shows such downloads do not appear.
 * The page stays until the level "net" is loaded (state 8). A level that is missing or failed (0xc) does not hold it.
 * Switches: U3MP_CONNECT_STEPS=0 (eb[1] bit 9, byte 0x4055 bit 1): the bar stays empty. U3MP_CONNECT_GATE=0 (eb[1] bit 10,
 * byte 0x4055 bit 2): no waiting for the level.
 * Diagnostics k43_d: [0] steps written, [1] last step, [2] frames held by the level, [3] level state at the last of them
 * (0xff = no level), [4] times the page was let go. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t k43_d[8] EXT_BSS __attribute__((used));
EXT static void k43_step(uintptr_t b,uint32_t v){
 if(!b||(X.eb[1]&0x200))return;
 *(uint32_t*)(b+0x17d5c58u+0x3e0)=v;k43_d[0]++;k43_d[1]=v;}
EXT static int k43_gate(uintptr_t b,ProfileState *s){
 if(!b||(X.eb[1]&0x400))return 0;
 void *(*find)(uintptr_t,uint32_t)=(void*(*)(uintptr_t,uint32_t))s->natives[NATIVE_LEVEL_FIND];
 uint8_t *l=find?(uint8_t*)find(b+0x1afcf10,0x4240ef2eu):0;          /* f_8b9b24(0x1352e20, "net") */
 uint32_t st=0;int ready=u3x_net_level_ready(l,&st);   /* v7.117 C++ */
 if(ready<0){k43_d[3]=0xffu;k43_d[4]++;return 0;}
 if(!ready){k43_d[4]++;return 0;}
 k43_d[2]++;k43_d[3]=st;return 1;}
#pragma clang section text="" rodata=""
/* ===== end agent B b043 ===== */
/* ===== b042 (diagnostics only): the empty map at "GAME STARTING" in Facility, and grass that jumps in City of Brass =====
 * (1) At the end of the countdown the game takes the lobby's stage away and covers that with a fade. When the fade's object is
 *   missing, the empty map shows. Kind 167 at 0x6a7c79 notes it: k42_d[0] times seen, [1]/[2] the fade's object (low/high,
 *   0 = none), [3] menu state +8, [4] eb[152] at that moment.
 * (2) Grass and other moving things take their time from the net clock *(0x17c3580), so an uneven net time would make them
 *   jump. Per frame: k42_d[8] smallest and [9] largest step of the net clock, [10] frames with a step of 0 or less, [11]
 *   frames with more than twice the frame's own step, [12] frames, ring k42_r[32] {net step | frame step << 16}, k42_d[13]
 *   next slot. To compare: U3MP_NET_CLOCK=0 (the helper's own clock), U3MP_NET_TIME=0 (no net time). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t k42_d[16] EXT_BSS __attribute__((used));
static volatile uint32_t k42_r[32] EXT_BSS __attribute__((used));
static int32_t k42_l7 EXT_BSS,k42_lf EXT_BSS;
EXT static int k42_fade(uintptr_t b,uint64_t *r){                    /* r[13] = rax (0x125fdb0 result), r[4] = rbx (menu) */
 (void)b;k42_d[0]++;k42_d[1]=(uint32_t)r[13];k42_d[2]=(uint32_t)(r[13]>>32);
 uint8_t *m=(uint8_t*)r[4];k42_d[3]=stage_ptr_ok(m)?*(uint32_t*)(m+8):0xffffffffu;k42_d[4]=X.eb[152];
 return 0;}
EXT static void k42_clock(uintptr_t b){
 uint8_t *c=*(uint8_t**)(b+0x17c3580u);if(!stage_ptr_ok(c))return;
 int32_t t=*(int32_t*)(c+0xc),f=*(int32_t*)(b+0x17b4a90u+0x114);
 if(k42_d[12]){int32_t d7=t-k42_l7,df=f-k42_lf;
  if(k42_d[12]==1||d7<(int32_t)k42_d[8])k42_d[8]=(uint32_t)d7;
  if(k42_d[12]==1||d7>(int32_t)k42_d[9])k42_d[9]=(uint32_t)d7;
  if(d7<=0)k42_d[10]++;
  if(df>0&&d7>2*df)k42_d[11]++;
  uint32_t i=k42_d[13]&31;k42_r[i]=((uint32_t)d7&0xffffu)|((uint32_t)df<<16);k42_d[13]=i+1;}
 k42_d[12]++;k42_l7=t;k42_lf=f;}
#pragma clang section text="" rodata=""
/* ===== end agent B b042 ===== */
/* ===== b038: the multiplayer animations stay loaded from match to match =====
 * After a match the lobby's character did not come back before the next "Start Game": the lobby waits for the animations
 * anim-proto-multiplayer (0x67adb399), and the game drops every wanted actor without the "keep" mark (flag bit 1) when a match
 * starts. The helper had asked for them once, without that mark. PS3 has them in the level multi-all, which stays loaded as
 * long as multiplayer is on; PS4 has no such level.
 * Now the entry has the mark. k38_keep (every stage_tick) asks again when it is missing, k38_drop takes it out when
 * multiplayer ends.
 * Switch U3MP_PROTO_KEEP=0 (eb[1] bit 4): asked for once, without the mark. Diagnostics: eb[43] marks set, eb[44] asked again,
 * eb[45] taken out. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static void k38_keep(uintptr_t base,ProfileState *s){u3x_proto_keep(base,s);}   /* v7.213 C++ (S02) */
EXT static void k38_drop(uintptr_t base){u3x_proto_drop(base);}   /* v7.213 C++ (S02) */
#pragma clang section text="" rodata=""
/* ===== end agent B b038 ===== */



/* agent B kinds 70..76 (value stubs: rsi = saved registers r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax) */
EXT static int cinema_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r){
 if(kind==70)return cin_open_hook(base,s,r);
 if(kind==71)return cin_delete_hook(base,s);
 if(kind==172){r[3]=(uint64_t)(uint32_t)mission_seconds_left(mission_profile(base));return 0;}   /* x078 */
 if(kind==171){rank_icon_as_texture(base,s,(int32_t*)((uint8_t*)r-8));return 0;}   /* x043: scoreboard level icon, cell out = event+8 */
 if(kind==169)return cin_protect(base,s,1);   /* x038: PS3 f_274f70 */
 if(kind==170)return cin_protect(base,s,0);   /* x038: PS3 f_274f38 */
 if(kind==72)return cin_progress_page(base,s,r);
 if(kind==73)return cin_toggle_list(base,s);
 if(kind==74)return rp_update(base,(uint8_t*)r[4]);   /* b003: RePlaying::Update 0x667410, rdi = state */
 if(kind==75||kind==76)return gt_kind(base,kind);     /* b012: time-sync reset sites 0x6a6690 / 0x6a6e68 */
 if(kind==77)return r19_frame(base,s);                /* agent B b019: round screens before the menu draw 0x571235 */
 if(kind==78)return hk21_load(r);                     /* agent B b021: packfile load 0x1133c6c in the level add 0x1133bf0 */
 if(kind==79)return sk22_push(base,r);                /* agent B b022: cinema PushSysModuleConfig 0x66699f */
 if(kind==160)return k23_hud(base,r);                 /* agent B b023: film-playback HUD tab bar, trap 0xc3534d */
 if(kind==161)return k24_ringsite(base,r);            /* agent B b024: HUD counter ring, trap 0xc37a97 */
 if(kind==162)return k25_fill(base,r);                /* agent B b025: UI material default textures, 0xe41d19 */
 if(kind==165){j10_menu(base,r);if(j04_cell(base,r))return 0;return k40_deftex(base,r);}   /* agent B b040: alpha-icon24 default texture, 0x63dcbb (agent J j004: diagnostic / test modes first) */
 if(kind==167)return k42_fade(base,r);                /* agent B b042: match-start fade target, 0x6a7c79 */
 if(kind==168){l03_item(base,r);return k46_draw(base,r);}   /* agent L l003: item size log first (read-only) */                /* agent B b046: booster level ring, item draw entry 0x641560 */
 if(kind==163)return k27_wstat(base,r);               /* agent B b027: weapon stat index decode (1.19), 0x69a55e */
 if(kind==164)return k32_ring(base,r);                /* agent B b032: HUD-net element ring, trap 0xc31074 */
 return 0;}
/* ===== end agent B ===== */
/* v5.43 marked Shade (builder site 0x34c3c1): PS3 Npc init sets Npc +0x578 bit 14 from spawner property 0x22b25554
 * (default false; f_11940 property lookup). PS4 property set = spawn +0x40, table at +0x68 = {entries, u32 count}, entries
 * sorted 16-byte {u32 sid, pad, value*}; a bool value is {u16 type 1, ..., +8 -> u32}, as PS4 reads 0xc456dde5 just before.
 * The bit is PS4 +0x708 bit 49 = byte +0x70e bit 1 (PS4 writes the 7-byte field as +0x708 dword, +0x70c word, +0x70e byte).
 * Read by the kill-reward port (stat 0x0c65fecd). Counts X.cai: high half of [1] = marked Npcs. */
EXT static void marked_shade_init(uintptr_t base,uint8_t *npc,uint8_t *spawn){
 int on=u3x_spawn_marked(spawn);   /* v7.114 C++ */
 if(on){npc[0x70e]|=2;X.cai[1]+=0x10000;}else npc[0x70e]&=(uint8_t)~2;
 (void)base;}
/* The entry section attribute must stay directly on u3_profile_event (v5.43 crash: a function inserted between
 * them became the blob entry; chk.py now checks the first bytes of region A). */
__attribute__((section(".text.ext"),noinline)) static void vox_req_in119(uintptr_t base,uint64_t *r);
__attribute__((section(".text.ext"),noinline)) static void vox_req_out119(uint64_t *r);
__attribute__((section(".text.entry")))
int u3_profile_event(uintptr_t base,int32_t *event,int kind,ProfileState *s,uintptr_t a5){
 if(!s||!event)return 0;
 if(kind==44){if(base){PLAT_BIND(s);plat_init(base);natives_link(base);u3x_sincos_bind(base);
  const uint8_t *d;u3h_ps3_values_read(s,&d);}   /* the names of the PS3 game: here, before the first level asks for one */
  return 1;}   /* v5.13 script natives: before load(), this runs during early engine init; r2 G56: sin / cos coefficients */
 load(s);
 if(kind==40){if(base)mp_page_event(base,s,event);return 1;}   /* page event catch-all 0x672460 entry */
 if(kind==41){if(base)mp_match_saved(base,s);return 1;}         /* post-match state enter 0x67cb40 */
 if(kind==42){if(base)lan_choice(base,event,s);return 1;}        /* v4.93 LAN choice callback 0x66e510 = PS3 f_27fdf0 */
 if(kind==8){uint32_t m=*(uint32_t*)((uint8_t*)s+0x3d78);int ok=prepare_lobby_menu(event,((m&0x1000000)?1:0)|((m&0x4000000)?2:0));if(ok&&base)register_lobby_click(base);return ok;}
 if(kind==3){if(event[0]==6)startup_tick(base,s);if(base&&!*(uint8_t*)(base+0x17d5c60))stage_tick(base,s);if(base&&mp_lan_or_online(base))loadout_tick(base,s);return 1;}   /* sw02: kit models online too */
 if(kind==16&&base)u3x_lineup_tick(base);   /* lobby-frozen-players: PS3 front-end Update of the line-up characters (G59 part 4) */
 if(kind==16){if(base){net_shutdown_tick(base,s);lnb_tick(base,s);lnb_refresh(base);stage_guard(base,s);force_end_tick(base,s);sd_tick(base,s);nd_tick(base);oasis_tick(base,s);solo_patch_tick(base,s);ss_watch_tick(base,s);adv_tick(base,s);ol_tick(base,s);SMN_TICK(base,s);lb_tick119(base,s);fr_tick(base,s);u3x_recent_tick(base,s);emb_tick119(base,s);emb_wall119(base);mm_start_tick(base,s);j01_tick(base,s);j09_tick(base);j12_tick(base);h24_tick(base);l01_tick(base,s);m03_tick(base,s);onm_tick(base,s);m04_tick(base);s16_tick(base);w01_tick(base);h22_tick(base);h04_tick(base);h08_tick(base);n10_tick(base);n22_tick(base);pl_hidden_guard(base,s);u3x_vc_frame(base,s,ol01_print);}return 1;}   /* v7.253 voice: s, log; per-frame tick (0x10ff75c): v4.93 LAN discovery (its camera-list dump to state+0x2700 was removed) */
 if(kind==17){if(base){RS(s)[12]++;net_local_players_tick(base,(uint8_t*)event,s,17);}return 1;}   /* 0x722e7f, PS3 f_31ad5c */
 if(kind==18){if(base){RS2(s)[2]++;net_local_players_tick(base,(uint8_t*)event,s,18);}return 1;}   /* 0x72628e, PS3 f_31b458 */
 /* v5.11 kind 43: co-op Shade (net game type 8) needs the actor anim-shade-mp, which PS4's list of wanted actors (0x72b570)
  * does not have. It is added at 0x72d28b, after anim-npc-multiplayer. sw[21] calls, sw[22] actors added, sw[23] last net game
  * type seen. */
 if(__builtin_expect(kind==48,0)&&k33_trim(base,(uint64_t*)event))return 1;   /* agent B b033: SP campaign page without the extra prompts */
 if((kind>=45&&kind<=47)||kind==48)return prompt_value(base,(uint64_t*)event,kind,s);
 if(kind==49){if(base&&event)kr_port(base,(uint8_t*)event,s);return 1;}
 if(kind==52){if(base)hud_spotted_draw(base,s);return 1;}   /* v5.28 HUD-net slot 3 0xc3b770 (PS3 0x6603f4) */
 if(kind==51){return (base&&event)?script_teardown_watch(base,s,(uint64_t*)event):0;}   /* v5.31 0x1257010 entry (value stub) */
 if(kind==90){if(base)onb_play_online(base,s);return 1;}   /* b014 U3MP_ONLINE_MM: 0x66e500 = PS3 1.19 f_296628 (Play Online, the online NetInit); b015: replaces the s003 opt-in */
 if(kind==101){return (base&&event)?elim_round_end_hold(base,s,(uint64_t*)event):0;}   /* c003 agent C: call 0x6bcfc0 at 0x7259af (value stub), 1.19 Elimination hold */
 if(kind==102){if(base)elim_wait_text(base);return 1;}   /* c003 agent C: net task 0x72317a, 1.19 "Waiting for new players" text */
 if(kind==100){return (base&&event)?latejoin_closed119(base,s,(uint64_t*)event):0;}
 if(kind==103){if(base)match_taunt_wants119(base);return 1;}   /* c005 agent C: match setup 0x72d12d, PS3 1.19 0x3204a8 taunt wants */
 if(kind==104){if(base&&event)taunt_start_rec119(base,(uint8_t*)event);return 1;}   /* c005 agent C: taunt Start store 0xb85126 */
 if(kind==105){if(base&&event)pinfo_send119(base,(uint8_t*)event);return 1;}   /* c006 agent C: SendPlayerInfo 0x6b846c */
 if(kind==106||kind==107){return (base&&event)?pinfo_serial119(base,(uint64_t*)event,kind==107):0;}   /* c006: msg 0x3a read/write */
 if(kind==108){if(base&&event)pinfo_process119(base,(uint8_t*)event);return 1;}   /* c006: msg 0x3a process 0x709da0 */
 if(kind==109||kind==110){if(base)np_taunt_want119(base,(uint8_t*)event);return 1;}   /* c006: 1.19 0x310b98 taunt want */
 if(kind==112){if(base)hat_mods119(base,s,(uint8_t*)event);return 1;}   /* c006: modifier rebuild exit 0x78f8b3 */
 if(kind==113){return (base&&event)?booster_skip119(base,s,(uint64_t*)event):0;}   /* c006: booster loop 0x78f589 */
 if(kind==114){if(base)spotter119(base,s,(uint8_t*)event);return 1;}   /* c007: spotter loop 0x78ecc7 (1.19 per-screen flags) */
 if(kind==115){if(base)spot_clear119(base,(uint8_t*)event);return 1;}   /* c007: flag[1] clears 0x7262a4 / 0x782ed4 */
 if(kind==116){if(base)spot_read119(base,(uint8_t*)event);return 1;}   /* c007: spotted-flag readers */   /* c002 agent C: 0x7462b0 entry (value stub), PS3 1.19 f_317d8c type 10 */
 if(kind==117){if(base&&event)apply_dec119(base,(uint64_t*)event);return 1;}   /* c009 agent C: apply 0x683c61, 1.19 decoder -> anim state */
 if(kind==118){return (base&&event)?cac119(base,(uint64_t*)event):0;}   /* c009: CreateAnimCmds 0x6847d0 = 1.19 f_2a1248 */
 if(kind==119){return (base&&event)?gloc119(base,(uint64_t*)event):0;}   /* c009: GetLocator 0x684cf0 = 1.19 f_2a0fac */
 if(kind==120){if(base&&event)gen_tables119(base,(uint8_t*)event);return 1;}   /* c009: generator init 0x682f0b, 1.19 f_29f874 tables */
 if(kind==121){if(base&&event)npc_bits119(base,(uint64_t*)event);return 1;}   /* c009: NPC sender 0x6ae57f, 1.19 f_2db1a0 packer call */
 if(kind==131){if(event)vox_req_in119(base,(uint64_t*)event);return 1;}   /* x028: SayRequest 0x4af5f0 entry */
 if(kind==132){if(event)vox_req_out119((uint64_t*)event);return 1;}   /* x028: SayRequest exit 0x4af6c6 */
 if(kind==133){X.eb[248]++;return 1;}   /* x028: say event handler 0x4b3610 */
 if(kind==122){if(base&&event)hat_icon_count119(base,s,(uint64_t*)event);return 1;}   /* c010 agent C: killed-by card icon count 0xc38989 */
 if(kind==249){if(base&&event)hs_save119(base,s,(uint64_t*)event);return 1;}
 if(kind==250){if(base&&event)hs_draw119(base,s,(uint64_t*)event);return 1;}
 if(kind==251){if(base&&event)mm_site(base,(uint64_t*)event);return 1;}
 if(kind==254){if(base&&event)ub_tab(base,(uint64_t*)event);return 1;}
 if(kind==255){if(base&&event)ub_hand(base,(uint64_t*)event);return 1;}
 if(kind==252){if(base&&event)eu_arrow(base,(uint64_t*)event,EU_DL);return 1;}
 if(kind==253){if(base&&event)eu_arrow(base,(uint64_t*)event,EU_DR);return 1;}
 if(kind==219){if(base&&event)ci_icon(base,(uint64_t*)event);return 1;}   /* v7.36 ci01: co-op buddy marker icon */
 if(kind==80){return cs_ranked(base,s,(uint64_t*)event);}   /* coop-score cs01: 0x7270f0 entry, 1 = return ev[8] */
 if(kind==81){cs_add(base,s,(uint64_t*)event);return 1;}     /* coop-score cs02: 0x7abb70 entry, mode refresh + count */
 if(kind==123){if(base&&event)hat_icon_draw119(base,s,(uint64_t*)event);return 1;}   /* c010: killed-by card hat icons 0xc3aa8d */
 if(kind==124){return (base&&event)?emb_look119(base,s,(uint64_t*)event):0;}   /* c011 agent C: NetCharacter look 0x6a5c50 = PS3 f_2ba184 */
 if(kind==125||kind==126){return (base&&event)?emb_ed119(base,s,(uint64_t*)event):0;}   /* c011: emblem editor datasources 0x76a610 / 0x7699e0, event 9 */
 if(kind==127){if(base)emb_ms119(base,s);return 1;}   /* c011: match setup 0x72bdf1, PS3 0x31fad4 f_27d790 */
 if(kind==128){return (base&&event)?dlc_cond119(base,(const int32_t*)event):0;}   /* c012: unlock cond 6, 0x7bb708 (PS3 1.19 f_2a2adc) */
 if(kind>=60&&kind<=65){return base?legacy_kind(base,s,(uint64_t*)event,kind):0;}   /* agent A a009: Legacy 4/5 thunks */
 if(kind==66||kind==67){return base?lb_kind(base,s,(uint64_t*)event,kind):0;}   /* agent A a013: leaderboard widget / post-match */
 if(kind==68){return base?fr_kind(base,s,(uint64_t*)event):0;}   /* agent A a018: friends click / players-met click / report popup */
 if(kind==57){if(base)player_net_anims(base,(uint8_t*)event);return 1;}   /* f004 Player init 0xbd7764 (PS3 f_580bc0 net anim tables) */
 if(kind==56){return base?death_anim_check(base,s,(uint64_t*)event):0;}   /* f003 NetEventPlayerDeath ctor 0x6ba9d0 (value stub) */
 if(kind==55){if(base&&event)ec_enter(base,(uint8_t*)event);return 1;}   /* f002 EstablishConnection Enter (0x67fe20) */
 if(kind==130)return base?leave_mp_yes(base,s):0;   /* t003: Leave Multiplayer? Yes (0x66e520) */
 if(kind==200||kind==201){return (base&&event)?t009_ring_site(base,(uint64_t*)event,kind-200):0;}   /* t009: HUD marker progress ring sites 0xc2a21a / 0xc2a2e3 */
 if(kind==54){return base?cinema_prepare(base,s):1;}   /* v5.47 cinema, value stub at 0x67f240 */
 if((kind>=70&&kind<=79)||(kind>=160&&kind<=179)){return base?cinema_kind(base,kind,s,(uint64_t*)event):0;}   /* agent B cinema value stubs 0x6a2760 / 0x664ba0 / 0x6648a0; b023: kinds 160..179 */
 if(kind>=220){return base?e_kind(base,kind,s,(uint64_t*)event):0;}   /* agent E kinds 220..255 */
 if(kind==53){if(base&&event&&a5)marked_shade_init(base,(uint8_t*)event,(uint8_t*)a5);return 1;}   /* v5.43 Npc init 0x34c3c1 */
 if(kind==50){if(base&&event&&a5)ms_34b91c(base,s,(uint8_t*)event,(int32_t*)a5);return 1;}   /* v5.23 mission complete, 0x77421c */   /* v5.16 kill-reward port, kill handler 0x7350c0 entry */   /* v5.14 PS3 front-end prompts */
 if(kind==43){if(base)u3x_shade_anim_want(base,s);return 1;}   /* v7.213 C++ (S02) */
 if(kind==15){   /* Material::Apply 0xe90510 after the resource gather 0xe8f130 (site 0xe90701):
                   event = {site rsp, tech (rbx), binding tables (r13), instance textures (r15)}.
                   Resource slots that hold a non-pointer would fault in 0xe66940; give them the
                   default resource (0x19eef00) and record the first one at state+0x2780. */
  uint64_t *ev=(uint64_t*)event;uint64_t def=*(uint64_t*)(base+0x19eef00);
  uint8_t *f=(uint8_t*)s+0x2780;
  for(int w=0;w<2;w++){
   uint64_t *arr=(uint64_t*)(ev[0]+(w?0x140:0x340));
   for(int i=0;i<64;i++){
    uint64_t v=arr[i];if(!(v>>40))continue;
    arr[i]=def;
    uint32_t *c=(uint32_t*)f;c[0]++;
    if(c[0]!=1)continue;
    c[1]=(uint32_t)i|(w<<16);*(uint64_t*)(f+8)=v;*(uint64_t*)(f+0x10)=ev[1];*(uint64_t*)(f+0x18)=ev[2];*(uint64_t*)(f+0x20)=ev[3];
    /* v4.92: the shader-parameter dump of the first bad slot (v4.79 diagnosis) was removed for space */
   }
  }
  return 1;}
 /* kind 14 (level error path 0x10f45b7, v4.2x level-load diagnosis at state+0x2600) removed in v4.92 for
  * space; the builder's hook stays and simply gets 0 back. */
 if(kind==9){start_game(base,s);return 1;}
 if(kind==11){clan_tag_open(base,s);return 1;}
 if(kind==12){if(s->show_page)catch_all(base,event,s);return 1;}
 if(kind==10){
  fr_match_players(base,s);   /* agent A a018: PS3 1.19 f_28e950 0x28eb84..0x28ec44 (players met from the match) */
  /* s013: PS3 runs nothing of f_411444 here (match setup 0x72b570 = f_310afc calls the emblem setup directly), and since s007
   * 0x997690 has cleared +0xf70 by now, so loadout_tick would only redo its lobby-side work. Only the old flow
   * (U3MP_KEEP_LOADOUT=1, state+0x20c0 bit1) still requests the kits here. */
  if(*(uint32_t*)((uint8_t*)s+0x20c0)&2)loadout_tick(base,s);
  u3x_match_emblem_setup(base,s);   /* v7.213 C++ (S02): the guarded emblem setup of the match setup */
  return 1;
 }
 if(kind==6){s->k6_calls++;s->k6_last=(uint32_t)event[0];if(event[0]==6)lobby_focus(base,s);if(base)pagemp119(base,s,event);return 1;}   /* a012: PS3 1.19 PAGE_MULTIPLAYER handler f_298e5c */
 if(kind==2){
  if(lobby_buttons(base,event,s))return 1;
  if(cinema_source(base,event,s))return 1;
  if(cinema_hidden_source(base,event))return 1;       /* agent B b002 hidden PAGE_CINEMA buttons */
  if(dead_button_source(event))return 1;         /* agent A a011 hidden dead-service buttons */
  if(eu_source(base,event,s))return 1;
  if(rpm_source(base,event,s))return 1;   /* x037 */
  if(rpx_source(base,event,s))return 1;   /* x075 */
  if(h21_source(base,event,s))return 1;          /* fixer H h021: PAGE_OPTIONS Credits, hidden while MP is active */
  if(j05_source(event))return 1;                 /* agent J j002: hidden Display > Uncharted TV */
  if(n03_source(base,event,s))return 1;   /* fixer L n003: PAGE_FRIENDS sources with the LAN byte as online in offline mode */
  if(n32_source(base,event,s))return 1;   /* fixer L n032: player card Competitive / Co-op tabs (LAN byte as online) */
  if(fr_sources(base,event,s))return 1;          /* a018: the friends lists, LIST_FACEBOOK hidden */
  if(m05_source(base,event,s))return 1;   /* agent M m005: matchmaking-page sources, LAN byte as online during the spoof */
  if(mmv_source(base,event,s))return 1;          /* agent B b017: LIST_MATCHMAKING_VOTE (PS3 1.19 f_352108) */
  if(pause_info_source(base,event,s))return 1;   /* v5.09 PAGE_PAUSE_MULTIPLAYER header (PS3 f_32f970) */
  if(last_game_source(base,event,s))return 1;    /* v5.09 PAGE_MULTIPLAYER_LASTGAMERESULTS title (PS3 f_32cf4c) */
  if(tab_source(base,event,s))return 1;
  if(emblem_source(base,event,s))return 1;
  if(medals_source(base,event,s))return 1;
  if(time_limit_source(base,event,s))return 1;
  if(k_time_source(base,event,s))return 1;   /* agent K k001: Time Limit number */
  if(boosters_source(base,event,s))return 1;
  if(comp_weapon_source(base,event,s))return 1;   /* agent A a021 */
  if(kickback_source(base,event,s))return 1;
  if(coop_weapon_source(base,event,s))return 1;
  if(coop_mods_source(base,event,s))return 1;
  if(missions_source(base,event,s))return 1;
  if(netprofile_source(base,event,s))return 1;   /* agent A a007 */
  if(records_source(base,event,s))return 1;   /* agent A a009 */
  if(profile_box_source(base,event,s))return 1;
  if(u3x_load_box_source(base,event,s))return 1;   /* v7.276 C++: match loading page start box */
  if(custom_load_source(base,event,s))return 1;
  if(r2_team_source(base,event,s))return 1;      /* v5.43 R2 Change Team */
  if(m04_source(base,event,s))return 1;   /* agent M m004: Find Game playlists (PS4 0x752630, LAN byte as online) */
  if(adv_source(base,event,s))return 1;          /* v5.45 Advanced Settings (1.19) */
  if(treasures_source(base,event,s))return 1;
  if(treasure_items_source(base,event,s))return 1;   /* x063 */
  if(spoiler_source(base,event,s))return 1;   /* v4.93 PAGE_SPOILER_SELECT list (PS3 f_338f2c) */
  if(lobby_source(base,event,s)){
   /* Row-count queries of LIST_MAIN_MENU arrive every frame from the list update: a second,
    * known-periodic chance to apply the one-time lobby focus fix. */
   uint8_t *src=*(uint8_t**)((uint8_t*)event+0x98);
   if(event[0]==6&&src&&*(uint32_t*)(src+0x1c)==0x4c414eb3)lobby_focus(base,s);
   return 1;
  }
  return u3x_profile_list_op(base,event,s);   /* v7.149 C++: the profile list ops */
 }
 if(kind==1){
  if(event[0]==6){finish(s);if(s->phase==2)begin_startup(base,s);}
  else if((event[0]==2||event[0]==3)&&s->phase==1){((int(*)(void))s->term)();s->phase=0;}
  return 1;
 }
 if(kind!=0)return 0;
 if(active_page(base)==0x53cbb5f2){
  /* LIST_MAIN_MENU rows, ported from the PS3 catch-all menu event handler 0x28dbf8
   * (row events of table 0x11bf908; PS4 catch-all 0x672450 is a RET stub). */
  u3x_lobby_row(base,event,s);   /* v7.149 C++ */
  return 1;
 }
 /* The profile create/select actions below belong to PAGE_LAN_CHOOSE_PROFILE only. */
 if(active_page(base)!=0x4608c1ad)return 1;
 if(s->error==1)return 1;
 if(event[1]>0){
  if((uint32_t)event[1]<=s->profiles.count){
   ProfileFile next;copy(&next,&s->profiles,sizeof(next));next.selected=(uint32_t)event[1];
   {int saved=save(s,&next);copy(&s->profiles,&next,sizeof(next));s->phase=2;s->startup_phase=0;if(!saved)s->error=4;}
  }
  return 1;
 }
 if(s->phase==1||s->profiles.count>=LIMIT)return 1;
 ImeParam param;clear(&param,sizeof(param));clear(s->text,sizeof(s->text));
 param.user=1;param.max_length=15;param.buffer=s->text;param.title=prompt;
 int r=((int(*)(const ImeParam*,const void*))s->init)(&param,0);
 if(r<0){s->error=5;return 1;}
 s->phase=1;finish(s);
 return 1;
}
/* ===== agent E region ===== */
/* ===== agent E e001: in-match weapon panel at PS3 1.19's position (user item 1: kickback counter position) =====
 * (Drafted by agent D as d001; finished and released by agent E.)
 * hud-settings DC symbol 0x9353ed16 (type 0x863652c5): the top struct holds 14 sub-struct pointers from +0x20 (PS3 4-byte
 * stride, PS4 8-byte). Sub-struct #1 (PS3 *(sym+0x24), PS4 *(sym+0x28)) is the weapon panel; it starts with the panel origin
 * (2 floats): PS3 1.19 goty-patch hud-settings.bin 96,72; PS4 dc1ps4 hud-settings.bin 89,54. Every other field of that
 * sub-struct is the same. The kickback counter descriptors are at 100,149 on both, so the counter did not move: Bluepoint
 * moved the gun / ammo / grenade panel up-left by (-7,-18) in 1280x720 HUD space, which put the counter further below the
 * gun than on PS3 (ps3vid2 f085: "0/10" directly under the gun panel). Readers of top+0x28: PS4 0x63514e, 0xc47856;
 * 0x7c2530 shallow-copies the 0x690-byte top struct, so the sub-struct is shared and patching it in DC memory reaches
 * every reader.
 * Port (b047 style): from lnb_tick (per frame while MP is active), once the symbol is loaded, if the origin is PS4's 89,54
 * it becomes PS3's 96,72. An already patched (or different) sub-struct is left alone.
 * Switch U3MP_HUD_WEAPON_POS=0 (eb[1] bit31, byte rw2+0x4057 bit7; agent E takes eb[1] bits from the top down).
 * Diagnostics e01_d (EXT_BSS): [0] passes that found the sub-struct, [1] origins rewritten, [2] last sub-struct address
 * (low), [3] origin x seen (float bits) when it is neither PS4's nor PS3's. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t e01_d[4] EXT_BSS __attribute__((used));
EXT static void e01_hud(uintptr_t base,ProfileState *s){u3x_e01_hud(base,(void*)s,(uint32_t*)e01_d);}   /* r2 S06 */
#pragma clang section text="" rodata=""
/* ===== end agent E e001 ===== */
/* ===== e002: the boosters in the loadout boxes show their picture and level =====
 * On the loadouts page and in the lobby's loadout box the booster places were empty: PS4 still builds their pictures as type
 * 0x2e (picture with a level: level +0x10, id +0x14, class +0x18, UI number +0x1c), but its menus only draw types up to 0x2a.
 * Kind 220 runs right after PS4 has built one and turns it into the form of b046: type 3, and 0x2e4c0000 | (level & 0xff) at
 * +8. b046 then draws the disc of the level and the picture on it. Level -1 (locked or unknown) has no disc.
 * It is hooked in eight places through the x-stub slots 0x16880 and 0x16900 and one common stub at 0x16800, which keep all
 * registers and flags. r[14] = rbp of the box's code, r[16] = the number of the place.
 * Switch U3MP_LOADOUT_BOOSTER_ICON=0: no hooks (and eb[1] bit 30, byte rw2+0x4057 bit 6, makes kind 220 do nothing). With
 * U3MP_BOOSTER_RING=0 the pictures show without the disc.
 * Diagnostics e02_d: [0] pictures changed, [1] calls whose picture was not type 0x2e, [2] last place | level << 8, [3] bad
 * frame pointer. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t e02_d[4] EXT_BSS __attribute__((used));
static const int16_t e02_off[8]={-0x680,-0x6f0,-0x650,-0x6c0,-0x2a0,-0x2e0,-0x130,-0x2f0};
EXT static int e02_item(uintptr_t b,uint64_t *r){
 if(X.eb[1]&0x40000000u)return 0;
 uint64_t i=r[16];if(i>=8)return 0;
 uint8_t *fp=(uint8_t*)r[14];if(!stage_ptr_ok(fp)){e02_d[3]++;return 0;}
 uint8_t *it=fp+e02_off[i];
 if(*(uint32_t*)it!=0x2eu){e02_d[1]++;return 0;}
 uint32_t lv=*(uint32_t*)(it+0x10);
 *(uint32_t*)it=3u;*(uint32_t*)(it+4)=0;*(uint32_t*)(it+8)=0x2e4c0000u|(lv&0xffu);*(uint32_t*)(it+0xc)=0;*(uint32_t*)(it+0x10)=0;
 e02_d[0]++;e02_d[2]=(uint32_t)i|((lv&0xffu)<<8);
 (void)b;return 0;}
/* v7.107 rs01: kind 261, x-stub at 0xe9a0a2 (submesh draw 0xe99fc0 found its shader slot sub+0x40[v] cleared after its own NULL
 * check; the draw is skipped). r = {r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax}: rax = submesh record (0x3a0 bytes), rcx = variant,
 * rdx = pass, r8 = gfx context. One boot.log line per distinct {material sid, record id, variant, pass} (16 kept, 24 lines at
 * most): sid = *(sub+0x38)+0x64 (the material object the record was built from, 0xe9c0c5..0xe9c22f), id = sub+4 (material
 * record +4), mask = which of the 32 slots are set now, again = the slot read once more here (1 = set again already).
 * rs01_d (EXT_BSS): [0] skipped draws, [1] lines, [2] last sid, [3] last variant | pass << 8 | mask-empty << 16. */
static uint32_t rs01_k[16] EXT_BSS;
static volatile uint32_t rs01_d[4] EXT_BSS __attribute__((used));
EXT static int rs01_null(uintptr_t base,uint64_t *r){
 static const char t_p[]="U3MP render: slot cleared, draw skipped: sid ",t_id[]=" id ",
  t_v[]=" var ",t_ps[]=" pass ",t_m[]=" mask ",t_a[]=" again ",t_n[]=" #";
 if(!r)return 0;
 uint32_t hit=__atomic_add_fetch(&rs01_d[0],1u,__ATOMIC_RELAXED);
 uint8_t *sub=(uint8_t*)r[8];uint32_t v=(uint32_t)r[7]&63u,pass=(uint32_t)r[6]&0xffu;
 uint32_t sid=0,id=0,mask=0,again=0;
 if(stage_ptr_ok(sub)){
  uint8_t *m=*(uint8_t**)(sub+0x38);if(stage_ptr_ok(m))sid=*(uint32_t*)(m+0x64);
  id=*(uint32_t*)(sub+4);
  for(int i=0;i<32;i++)if(*(volatile uint64_t*)(sub+0x40+i*8))mask|=1u<<i;
  if(v<32)again=*(volatile uint64_t*)(sub+0x40+v*8)?1u:0u;}
 rs01_d[2]=sid;rs01_d[3]=v|pass<<8|(mask?0u:1u)<<16;
 uint32_t key=(sid^(id*0x9e3779b1u)^(v<<26)^(pass<<20))|1u;
 for(int i=0;i<16;i++){uint32_t k=__atomic_load_n(&rs01_k[i],__ATOMIC_RELAXED);
  if(k==key)return 0;
  if(!k){uint32_t z=0;if(!__atomic_compare_exchange_n(&rs01_k[i],&z,key,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED)){if(z==key)return 0;continue;}break;}
  if(i==15)return 0;}
 if(__atomic_add_fetch(&rs01_d[1],1u,__ATOMIC_RELAXED)>24)return 0;
 char b[128];int n=0;ol01_cat(b,&n,t_p);cs_hex(b,&n,sid);ol01_cat(b,&n,t_id);cs_hex(b,&n,id);
 ol01_cat(b,&n,t_v);ol01_dec(b,&n,v);ol01_cat(b,&n,t_ps);ol01_dec(b,&n,pass);ol01_cat(b,&n,t_m);cs_hex(b,&n,mask);
 ol01_cat(b,&n,t_a);ol01_dec(b,&n,again);ol01_cat(b,&n,t_n);ol01_dec(b,&n,hit);
 b[n<127?n:127]=0;ol01_print(base,b);
 return 0;}
EXT static int e_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r){   /* agent E kinds 220..255 */
 if(kind==261)return rs01_null(base,r);   /* v7.107 rs01: render slot guard 0xe9a0a2 */
 if(kind>=256&&kind<=260)return m04_kind(base,kind,s,r);   /* v7.100: m004 u16 record index (edits_v7100_u16_records.py) */
 if(kind==220)return e02_item(base,r);
 if(kind>=240&&kind<=255)return k_kind(base,kind,s,r);   /* agent K (kinds 240..255) */
 if(kind>=223&&kind<=255)return j_kind(base,kind,s,r);   /* agent J (kinds 223..239) */
 if(kind>=221&&kind<=239)return i_kind(base,kind,s,r);   /* agent I */
 (void)s;return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent E e002 ===== */
/* ===== e003: the lobby character changes sides with the player's team (off by default, see f005) =====
 * With U3MP_LOBBY_SIDE_LIVE the character takes the hero or villain look as soon as the player changes the team, before
 * "Start Game". The character walks off, and the new look comes in: one exit and one entrance per change. The packages of both
 * looks are loaded anyway, so nothing has to load.
 * Only while the menu is open and the character stands on the stage, not during a match or the start of one (net state
 * 0x1b68810 from 0x2c to 0x2e). The team is the one 0x7927c0 gives for the local player (0 or 1), the side is the first word
 * of the look manager 0x17f9938. The character is taken away when its exit has ended, after 240 frames at the latest; the
 * lobby then puts the new one there by itself. Another team change during the exit counts for that entrance. Leaving the lobby
 * ends it all.
 * The look manager would change a character on the spot (its preview, +0xf60). U3MP_LOBBY_SIDE_INPLACE=1 (eb[1] bit 28, byte
 * rw2+0x4057 bit 4) uses that, without exit and entrance; other previews are always changed on the spot.
 * Switch U3MP_LOBBY_SIDE_LIVE=0 (eb[1] bit 29, byte rw2+0x4057 bit 5): the look changes only when the character is placed.
 * Diagnostics e03_d: [0] side changes, [1] exits started, [2] characters placed again, [3] exits ended by the 240 frames, [4]
 * cancelled (lobby left during the exit), [5] last {side | old side << 8 | team as given << 16}, [6] state (0 idle, 1
 * exiting), [7] exit frames. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static void e03_side(uintptr_t base,ProfileState *s){u3x_e03_side(base,s);}   /* v7.213 C++ (S03) */
#pragma clang section text="" rodata=""
/* ===== end agent E e003 ===== */
/* ===== end agent E region ===== */
/* ===== agent F region ===== */
/* ===== f005: hero or villain look only after "Start Game", on the new stage (the owner's correction of e003) =====
 * PS4's own code does this already: on LAN a character placed in the lobby keeps the side it has, and one placed after "Start
 * Game" (net 0x17d5c58+0x408 is not 0 then) takes the side of the player's team. So this needs no code. It only turns e003's
 * switch off by default (eb[1] bit 29) and counts:
 * f05_d: [0] characters placed (scene+0x1468 changed), [1] of those after "Start Game", [2] last one {side | net+0x408 << 8 |
 * net state 0x1b68810 << 16 | (net+0x40 != 0) << 24}, [3] side in the frame before it, [4] its frame (eb[152]). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t f05_d[6] EXT_BSS __attribute__((used));
static uint32_t f05_cid EXT_BSS;
static int32_t f05_cm EXT_BSS;
EXT static void f05_place(uintptr_t base){
 uintptr_t sc=base+0x17bba90u;uint8_t *net=(uint8_t*)(base+0x17d5c58u);int32_t *cm=(int32_t*)(base+0x17f9938u);
 uint8_t **h=*(uint8_t***)(sc+0x1460);uint32_t id=*(uint32_t*)(sc+0x1468);int live=0;
 if(h&&id&&stage_ptr_ok(h)){uint8_t *c=*h;live=stage_ptr_ok(c)&&*(uint32_t*)(c+0x7c)==id;}
 if(live&&id!=f05_cid){
  int32_t n408=*(int32_t*)(net+0x408);
  f05_d[0]++;if(n408)f05_d[1]++;
  f05_d[2]=(uint32_t)(cm[0]&0xff)|((uint32_t)(n408&0xff)<<8)|((*(uint32_t*)(base+0x1b68810u)&0xff)<<16)|((uint32_t)(*(int32_t*)(net+0x40)!=0)<<24);
  f05_d[3]=(uint32_t)f05_cm;f05_d[4]=X.eb[152];}
 f05_cid=live?id:0;f05_cm=cm[0];}
#pragma clang section text="" rodata=""
/* ===== end agent F f005 ===== */
/* ===== end agent F region ===== */
/* ===== agent G region ===== */
/* ===== g001: the weapon on the weapon mods page =====
 * The page (0x35957e36) shows the picked weapon as a 3D model, but only when the actor with that model is loaded already;
 * otherwise the place stays empty. Ten actors hold all weapons of the versus and co-op lists. PS3 keeps them loaded with the
 * level multi-all; PS4 has no such level, and nothing in its menus asks for them.
 * g01_keep (every stage_tick, after k38_keep) wants those actors of multi-all that PS4 has, with the "keep" mark (flags 1 |
 * 2), so that the start of a match does not drop them. g01_drop takes them out when multiplayer ends.
 * PS4 has no all-pistols-mp, all-rifles-mp and m4-rifle; anim-proto-multiplayer belongs to b038.
 * Switches: U3MP_MULTI_ALL=0 (eb[1] bit 27) none of this; U3MP_MULTI_ALL=2 (eb[1] bit 26) only the ten weapon actors and their
 * two bases (the first 12 of the list, u3h_multi_all_actor).
 * Diagnostics g01_d: [0] actors wanted, [1] marks set, [2] wants refused (list full or not ready), [3] taken out at the end,
 * [4] actors loaded (state 8) in the last pass, [5] their number in the last pass, [6] sid of the first one not loaded in the
 * last pass (0 when all are). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* i004 diag g01_x: [0] actor want list count, [1] capacity, [2] first not-loaded actor's level entry {state byte | type << 8}
 * (0xffff = no level entry at all), [3] its want entry {flags | u16 +0xc << 8 | index << 16} (all ones = no want entry),
 * [4] set actors with a want entry this pass, [5] passes, [6] anim-proto-multiplayer's want flags (b038, for comparison). */
/* main m001's m001_find (GetLevel's walk without the assert) is replaced by i05_actor_find below (i005). */
EXT static void g01_keep(uintptr_t base,ProfileState *s){u3x_multi_all_actors_keep(base,s);}   /* v7.213 C++ (S02) */
EXT static void g01_drop(uintptr_t base){u3x_multi_all_actors_drop(base);}   /* v7.213 C++ (S02) */
#pragma clang section text="" rodata=""
/* ===== end agent G g001 ===== */
/* ===== v7.102: the level multi-all is wanted as long as multiplayer is on =====
 * Kills in the Airport co-op adventure had no sound: "kill-chime" (0x845fa614) and the hit and assist sounds are in the sound
 * bank common-multi, which belongs to the level multi-all. Nearly every map lists that level itself; this adventure
 * (0x1c37ceb7) does not.
 * m01_keep (every stage_tick outside a match, LAN and online) wants multi-all (sid 0x240b27b8, flags 0x0a) with the "keep"
 * mark, as the helper does with "net"; m01_drop takes it out when multiplayer ends.
 * Switch: U3MP_MULTI_ALL=0 (eb[1] bit 27, the switch of g001).
 * Diagnostics m01_d: [0] wants made, [1] marks set on an entry that was there, [2] taken out at the end, [3] last want entry's
 * flags | level state << 8 (0xff.. = no level entry yet; state 8 = loaded). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static void m01_keep(uintptr_t base,ProfileState *s){u3x_multi_all_level_keep(base,s);}   /* v7.213 C++ (S02) */
EXT static void m01_drop(uintptr_t base){u3x_multi_all_level_drop(base);}   /* v7.213 C++ (S02) */
#pragma clang section text="" rodata=""
/* ===== end agent 1 v7.102 ===== */
/* ===== end agent G region ===== */
/* ===== agent I region ===== */
/* ===== i001: the PARTY box: its rows, their colours and clicks =====
 * PS4's own list for the box is empty, so it gets the tag 0x4c414ead and is answered here. One row per member of the party
 * (session 0x17dc298: members from +0x680, 0x120 apart, valid at +0x25): the host first, then the host's team, then the
 * others; a second local player has a row of his own (member data +0x19).
 * Colour of a row: the member's team (member data +9) in PS4's team colours (0x7418e0, which respects the colour-blind
 * setting), dark without a team. A member who is in the match already gets the team he plays in (net player +0x21c). Outside
 * custom games (0x17d603c is not 2) a row has no text; co-op with one member has no colours. In the LAN lobby the game manager
 * has no net game yet, so 0x17d167c is put in for the colour's lookup.
 * Click (0x3406420c): PS4's own function reads a table that nobody fills and would crash, so the stub at x-stub 0x16980
 * (kind 221) handles the LAN lobby; online it stays PS4's 0x671b40.
 * The team comes from the R2 "Change Team" button, which stores it in the profile (+0x77c) and in the member data.
 * Focus (i01_focus, every frame on the page): PS4 gives the focus to the first list with rows, and that would be this box. For
 * 120 frames after a page opens or a popup closes, a focus that lands on the box goes to the first control of the page
 * instead, unless it was on the box before the popup. The profile box (0x649e809a) passes its focus on in the same way.
 * Switches: U3MP_PARTY119=0 (eb[1] bit 16; the builder leaves the click alone too): the old list and click;
 *           U3MP_PARTY_FOCUS=0 (eb[1] bit 17): the box cannot get the focus.
 * Diagnostics i01_d: [0] row refreshes, [1] rows, [2] colours given, [3] last {team | colour number << 8 | net player's team
 * << 16 (0xff none) | row << 24}, [4] clicks, [5] last click {row | items << 8 | self << 16 | lan << 24}, [6] focus moved off
 * the box, [7] focus passed on by the profile box, [8] member data missing for a row, [9] last colour. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define I01_ON() (!(X.eb[1]&0x10000u))
#define I01_FOCUS() (!(X.eb[1]&0x20000u))
typedef struct {
 volatile uint32_t d[12]; uint8_t *tab[10]; uint32_t ntab,row[20],nrow; int32_t sel;
 uint8_t pseudo[0x120]; char name[64]; uint32_t fok,fsolo,fpage,fpopup,ftick;
 uint8_t *fprev,*flast,*fparty; uint32_t fmem[4],fmk;
} I01State;
static I01State I01S EXT_BSS __attribute__((used));
#define i01_d I01S.d
#define i01_tab I01S.tab
#define i01_ntab I01S.ntab
#define i01_row I01S.row
#define i01_nrow I01S.nrow
#define i01_sel I01S.sel
#define i01_pseudo I01S.pseudo
#define i01_name I01S.name
#define i01_fok I01S.fok
#define i01_fsolo I01S.fsolo
#define i01_fpage I01S.fpage
#define i01_fpopup I01S.fpopup
#define i01_ftick I01S.ftick
#define i01_fprev I01S.fprev
#define i01_flast I01S.flast
#define i01_fparty I01S.fparty
#define i01_fmem I01S.fmem
#define i01_fmk I01S.fmk
#define I01_PS(b) ((uint8_t*)((b)+0x17dc298u))
EXT static uint8_t *i01_md(uintptr_t base,uint8_t *m){return u3x_i01_md(base,m);}   /* v7.212 C++ */
EXT static int16_t i01_ngi_push(uintptr_t base){return u3x_i01_ngi_push(base);}   /* v7.212 C++ */
EXT static void i01_ngi_pop(uintptr_t base,int16_t keep){u3x_i01_ngi_pop(base,keep);}   /* v7.212 C++ */
EXT static uint32_t i01_colour(uintptr_t base,int32_t idx){return u3x_i01_colour(base,idx);}   /* v7.212 C++ */
EXT static void i01_row_colour(uintptr_t base,ProfileState *s,int32_t *event,uint8_t *m,int guest,uint32_t row){u3x_i01_row_colour(base,(void*)s,event,m,guest,row);}   /* v7.212 C++ */
EXT static int i01_party(uintptr_t base,int32_t *event,ProfileState *s,const char *selfname){int r=u3x_i01_party(base,event,(void*)s,selfname);u3x_split_guest_badge(base,event,(void*)s);u3x_vc_party_image(base,event);return r;}   /* v7.212 C++; v7.233 #81: the speaker picture; 2026-12-10: a splitscreen guest row's badge */
EXT static void i01_click(uintptr_t base,int32_t *ev){u3x_i01_click(base,ev);}   /* v7.212 C++ */
EXT static int i01_canfocus(uint8_t *c){return u3x_i01_canfocus(c);}   /* v7.212 C++ */
EXT static int i01_leftctl(uint32_t pid,uint32_t id){return u3x_i01_leftctl(pid,id);}   /* v7.212 C++ */
EXT static void i01_focus(uintptr_t base,ProfileState *s){u3x_i01_focus(base,(void*)s);}   /* v7.212 C++ */
EXT static int i01_user_party(void){return u3x_i01_user_party();}   /* v7.212 C++ */
/* ===== i005: Statistics from the party popup (crash at 0x61ca30) =====
 * The statistics page (0x83f24f04) shows the profile that 0x17c3568 points to, and nothing on PS4 ever sets that pointer, so
 * opening the page crashed. The helper has a profile object of its own for it (i05_vp, 0x7b00 bytes) and puts it there
 * before the page opens, when the pointer is empty. After that it fills in the record and sets the load state (+0x7ae8) to 3:
 * the player's own record for the own row or name, for anybody else the empty default record (version 0x56), because there is
 * no way to get another player's record on LAN.
 * Switch U3MP_STATS_VIEW=0 (eb[1] bit 19): without this, so the page crashes. Diagnostics i05_d: [0] pointer set, [1] own
 * record shown, [2] defaults shown, [3] page opened while the pointer was somebody else's. */
typedef struct { uint8_t self,sel[0x24]; } I05State;
static I05State I05S EXT_BSS;
#define i05_self I05S.self
#define i05_sel I05S.sel
static uint8_t i05_vp[0x7b00] EXT_BSS;
static volatile uint32_t i05_d[4] EXT_BSS __attribute__((used));
__attribute__((visibility("hidden"))) int u3x_i02_bar(uintptr_t base,const uint64_t *r,uint32_t *counters);
__attribute__((visibility("hidden"))) void u3x_stats_defaults(uintptr_t base,void *s,uint8_t *object);
__attribute__((visibility("hidden"))) void u3x_view_stats(uintptr_t base,void *s,uint8_t *object,uint32_t *counters);
EXT static void i05_defaults(uintptr_t base,ProfileState *s,uint8_t *p){u3x_stats_defaults(base,s,p);}   /* r2 G28: record defaults */
EXT static void i05_stats(uintptr_t base,ProfileState *s){u3x_view_stats(base,s,i05_vp,(uint32_t*)i05_d);}   /* r2 G28 */
EXT static int i_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r){   /* agent I kinds 221..239 */
 if(kind==221){if(r&&r[0])i01_click(base,(int32_t*)r[0]);r[3]=0;return 1;}
 if(kind==222)return r?i02_bar(base,r):1;   /* agent I i002 */
 (void)s;return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent I i001 ===== */
/* ===== i002: the bars of the weapon pages (long guns, pistols, mods, co-op weapons) =====
 * A bar has one number: the weapon's value, and in the upper 16 bits the value with its mods. PS4 fills the bar in black and
 * takes the whole number as its length, so bars looked empty or ran far past the panel. Kind 222 (x-stub 0x16a00 at 0x645c96)
 * draws them itself: the track in colour 0xb9f73e49 (0x5b9580), 2 pixels further in the value from 0 to 100 in the bar's own
 * colour (at least 1 pixel), and after it what the mods add, in the same colour times (0.8, 0.8, 0.4), a yellow. Rectangles go
 * through 0x647470(frame[-0x2060], frame[-0x2070], rectangle, colour); the game goes on at 0x645eea.
 * The bar's colour at the hook: red ebx >> 16, green r14 >> 8, blue r12, alpha r13 >> 8.
 * Switch: U3MP_STAT_BARS=0 (builder) leaves PS4's bars. Diagnostics i02_d: [0] bars, [1] values drawn, [2] parts for the mods,
 * [3] last number, [4] last colour (A R G B). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t i02_d[8] EXT_BSS __attribute__((used));
EXT static int i02_bar(uintptr_t base,uint64_t *r){return u3x_i02_bar(base,r,(uint32_t*)i02_d);}   /* r2 G28 */
#pragma clang section text="" rodata=""
/* ===== end agent I i002 ===== */
/* ===== agent I i003: cinema tab-bar panel in the deferred UI pass (user item 6) =====
 * TEST (v5.97f / v6.01fq): the timeline, tab icons and labels draw, the dark panel never did, neither through the menu-box path
 * (0x63d6f0, b026) nor as b039's plain quad (0xe42310) - both drew with the HUD frame's immediate draw context
 * dc = [rbp-0x11f8]. The visible items differ from the panel in colour only (light vs black): the light timeline quads also
 * go through that dc, while the tab icons / highlight are 0x11b8dd0 sprites, which pass a null context, and a null context
 * makes 0xe42310 queue the quad (0x18c8700, command 0x3039) for PS4's normal UI pass. A black alpha-0.5 quad that vanishes
 * where light quads show points at that immediate pass's blend, not at the rect (eb47/eb63 = 666 / 489, inside the bar).
 * Change: k26_draw uses dc = 0 for everything it draws itself (panel and transport quads), so the panel and the timeline are
 * queued in PS3's draw order (panel, highlight, tabs, timeline, texts) with the sprites; the panel is drawn as the plain quad
 * (0xe42310 with no context; the menu-box path is not used with a null context). Switch U3MP_CIN_DC0=0 (eb[1] bit18): b026's
 * context again. Diagnostics i03_d: [0] frames drawn with the deferred context. */
/* ===== end agent I region ===== */
/* ===== agent J region (helper / UI fixer J; kinds 223.., x-stub slots 0x16a80.., eb[1] bits 20..25 and 15) ===== */
/* ===== j001: the statistics card (page 0x83f24f04) =====
 * Four faults; the builder's patches solve three of them:
 *  1. The name was garbage, because PS4 never writes it. x-stub 0x16a80 at 0x61d4c0 copies the name of the shown profile
 *     (+0x7ac0; the own name 0x17d6010 when empty). Switch U3MP_STATS_NAME=0.
 *  2. The values stood outside the panel: PS4 gives a stretching part of a row its own width and the free share. With the
 *     patches at 0x65cb05, 0x65cc5d, 0x65ce3d and 0x65cf05 it gets the share alone. Switch U3MP_LAYOUT119=0.
 *  3. The card has 7 rows for versus (Objective Points 0xf84a8361 with number 0x194 last) and 5 for co-op; PS4 has 6 and 6.
 *     The 12 entries are written over PS4's, co-op starts at 0x13a5e98. Switch U3MP_STATS_ROWS119=0.
 *  4. The rank badge shows only while the profile's load state is 3, and the page resets that state when it opens again.
 *     j01_tick (every frame, kind 16) puts record and state back while the card shows i05_vp. Switch U3MP_STATS_KEEP=0 (eb[1]
 *     bit 20).
 * Diagnostics j01_d: [0] state put back, [1] the state before that (0 = page opened again, 2 = reset by the game), [2] frames
 * the card was seen with state 3, [3] what the card holds (1 own record, 2 defaults), [4] last page seen while armed. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j01_d[6] EXT_BSS __attribute__((used));
static uint8_t j01_fill EXT_BSS,j01_seen EXT_BSS;
static uint32_t j01_ox EXT_BSS;   /* v7.78 rf13; v7.228: u3x_ofetch_card's mark */
EXT static void j01_filled(int own){j01_fill=own?1:2;j01_seen=0;j01_d[3]=j01_fill;j01_ox=0;}
EXT static void j01_tick(uintptr_t base,ProfileState *s){
 u3x_ofetch_tick(base);   /* v7.228 #84: other players' records fetched ahead (C++) */
 if(!j01_fill)return;
 if(X.eb[1]&0x100000u){j01_fill=0;return;}   /* U3MP_STATS_KEEP=0 */
 uint8_t *v=*(uint8_t**)(base+0x17c3568u);
 if(v!=i05_vp){j01_fill=0;return;}
 uint32_t pg=active_page(base);j01_d[4]=pg;
 if(pg!=0x83f24f04u){if(j01_seen)j01_fill=0;return;}   /* left the card: disarm */
 j01_seen=1;
 if(j01_fill>1&&u3x_ofetch_card(v,(const char*)(base+0x17c3871u),&j01_ox))j01_fill=3;   /* v7.78 rf13: their record from the server; v7.228 C++ */
 uint32_t st=*(uint32_t*)(v+0x7ae8);
 if(st==3){j01_d[2]++;return;}
 j01_d[0]++;j01_d[1]=st;
 uint8_t *pr=player_profile(base);
 if(j01_fill==1&&pr)copy(v+0x248,lg_rec(base,s,pr),0x2828);else i05_defaults(base,s,v);
 *(uint32_t*)(v+0x7ae8)=3;}
/* v7.228 #82: the rank downloads of party and match room members (v7.78 rf13 / v7.79 rf14, ox_party_tick) are gone: their
 * badges come from the member data as on PS3 (u3x_member_rank); a rank word with the co-op star bit had read as "none". */
/* Kick / Promote (PS4 0x6721e0 / 0x6722b0 find the member by the NpId at 0x1b68a54) */
EXT static void party_kick_promote(uintptr_t base,int promote){
 copy((void*)(base+0x1b68a54u),(const void*)(base+0x17c3871u),0x24);
 static const char t_k[]="kick ",t_p[]="promote to party leader: ";so_note(promote?t_p:t_k,(const char*)(base+0x17c3871u),-1,0);
 ((void(*)(void))(base+(promote?0x6722b0u:0x6721e0u)))();}
EXT static void rpt_popup(uintptr_t base,ProfileState *s){u3x_report_popup(base,s);}   /* v7.213 C++ (G34) */
EXT static void rpt_pick(uintptr_t base,ProfileState *s,uint32_t k){
 const char *why=u3x_report_reason(sym_table(s,0xffac56f2u),k);if(!why)return;   /* v7.114 C++ */
 rpt_queue((const char*)(base+0x17c3871u),why);u3x_svc_report_wait(base);}   /* v7.254: the report wait popup 0xceba0940 (builder sub 37) */
#pragma clang section text="" rodata=""
/* ===== end agent J j001 ===== */
/* ===== j002: opening the cinema or picking a film stopped the game (net-game-manager.cpp:8804) =====
 * A film remembers its net game by number, and the game stops when that number is not in its table (0x3b9a067d: count, entries
 * of 0xd0 bytes; -1 is allowed). In LAN matches the number at NGM+0x661c is not kept up to date, so a film could have a wrong
 * one. Before the film's net game is picked, the number is checked: the one from the film, else the one in its header (+8),
 * else the custom game's selection 0x17d167c. When none is good nothing is picked, and the page opens anyway.
 * Switch U3MP_CIN_GAME_GUARD=0 (eb[1] bit 21).
 * Diagnostics j02_d: [0] bad numbers seen, [1] last bad one, [2] number used instead (0xffffffff: none), [3] number in the
 * header, [4] table count, [5] checks. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j02_d[6] EXT_BSS __attribute__((used));
EXT static int j02_ok(uint8_t *t,int32_t g){return g==-1||(t&&g>=0&&(uint32_t)g<*(uint32_t*)t&&*(uint8_t**)(t+8));}
EXT static int j02_game(uintptr_t base,ProfileState *s,int16_t *game,uint8_t *st){
 if(X.eb[1]&0x200000u)return 1;   /* U3MP_CIN_GAME_GUARD=0 */
 uint8_t *t=sym_table(s,0x3b9a067du);j02_d[5]++;j02_d[4]=t?*(uint32_t*)t:0xffffffffu;
 if(j02_ok(t,*game))return 1;
 j02_d[0]++;j02_d[1]=(uint32_t)(int32_t)*game;
 int16_t h=(int16_t)*(uint32_t*)(st+0x140+8),c=*(int16_t*)(base+0x17d167cu);j02_d[3]=(uint32_t)(int32_t)h;
 if(h!=-1&&j02_ok(t,h)){*game=h;j02_d[2]=(uint32_t)(int32_t)h;return 1;}
 if(c!=-1&&j02_ok(t,c)){*game=c;j02_d[2]=(uint32_t)(int32_t)c;return 1;}
 j02_d[2]=0xffffffffu;return 0;}
/* kind 223 (x-stub 0x16b00 at the film reader's select 0x669c37, 'movsx esi,r14w; lea rdi,[0x17cb060]'): r[0] = the stream word
 * (format 0xe player 0x6699c0, the same index cin_select read). Answers the checked index (-1 when nothing valid: 0x720610 then
 * clears the selection without the assert, r13 = 0 -> 0x720db5). j02_d[5] counts these too. */
EXT static int j_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r){
 if(kind==223){if(!r)return 1;int16_t g=(int16_t)r[0];if(!j02_game(base,s,&g,cin_st(base)))g=-1;r[3]=(uint64_t)(int64_t)g;return 1;}
 if(kind==224)return r?j03_badge(base,s,r):1;   /* agent J j003: Statistics card rank badge */
 if(kind==225)return r?j06_text(base,r):1;   /* agent J j005: static text op 1 with text id 0 */
 if(kind==226)return j07_start(base,s);   /* agent J j006: Start Cinema guard (value stub: 1 = skip the native) */
 if(kind==227)return r?j08_text0(base,r):0;   /* agent J j008: text lookup with id 0 (value stub) */
 if(kind==228)return r?j09_text(base,r):0;   /* agent J j009: text lookup miss in the main db (value stub) */
 if(kind==229)return r?j10_sprite(base,r):0;   /* agent J j010: HUD sprite colour decode (value stub at 0x11b8dd0) */
 if(kind==230){if(r)h11_uv(r);return r?l01_draw(base,s,r):0;}   /* agent L l001: type-2 icon quad 0x64228e (rank badge layers); fixer H h011: map card uv */
 if(kind==231)return r?l02_draw(base,r):0;   /* agent L l002: UI immediate draw 0xe40f00 entry (menu textures raw) */
 if(kind==233)return s_kind(base,kind,s,r);   /* agent S */
 if(kind==236)return r?gt_round_start(base,r):0;   /* v7.91 rf25: round start 0x6d85b4 (grenade lock) */
 return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent J j002 ===== */
/* ===== agent J j002 (item 5, part): "Choose LAN Profile" above BOOSTER SLOT n =====
 * The grey title above the panel is the page title: PAGE_BOOSTERS' page source (descriptor page+0x48: +8 text id 0x28, type 21,
 * enum 0x43 -> retagged 0xcf / 0x4c414e43 by a004, +0x14 marker 0x89e96364) is asked op 1 by 0x7641e0. A null answer makes it
 * fall back to text id 0x28, which the PS4 text db (0xf32ae0: {id, offset} table, strings at +0x10) does not have, so it shows
 * the db's first string, "Choose LAN Profile". a021 answers "" in boosters_source's page branch, but boosters_source returns
 * earlier, with no text, while the booster table 0x916e03b0 is not resolved (sym_ready), so a title asked then got the
 * fallback (PS3 f_3466a8's page branch tests nothing before it). The page-level op 1 is now answered first, and the page
 * descriptor's fallback id 0x28 is cleared at menu load (j05_retag), so no path can show the db's first string there.
 * Switch U3MP_BOOSTER_TITLE0=0 (eb[1] bit22) = a021's order. Diagnostics j05_d: [0] page titles answered "", [1] low 16 bits: op 1 calls that
 * reached the old early return (would have shown the fallback); bit16: fallback id cleared at menu load. */
/* Display > Uncharted TV (user decision: no Uncharted TV / YouTube; dead options are hidden, a011). PS3 1.19 and PS4 PAGE_VIDEO
 * 0x4cdf9353 bind the row to the option key 0xb3202741 (widget datasource type 28, label 0xd32944e7: Brightness, Aim Dot
 * 0xad6c96b1, Uncharted TV 0xb3202741, Colourblind 0x262ed0af). It only switches the lobby TV playback, which never plays without
 * the server's video list. The row gets a011's hiding: datasource type 21, enum 0xcf, tag 0x4c414a01; op 8 (visible) = 0, op 1 "".
 * Switch U3MP_HIDE_UTV=0 (eb[1] bit23). Diagnostics j05_d: [2] rows retagged at menu load (1 expected), [3] op 8 answers. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j05_d[4] EXT_BSS __attribute__((used));
EXT static void j05_inc(int i){j05_d[i&3]++;}
EXT static void j05_retag(uint8_t *page){
 /* PAGE_BOOSTERS: page source descriptor page+0x48, its fallback text id (+8 = page+0x50) 0x28 -> 0, so a null op-1 answer from
  * any path gives "" (0x7641e0: id 0 -> 0x13ac250) instead of text 0x28 (the db's first string, "Choose LAN Profile") */
 if((*(uint32_t*)(page+8)==0x554fbe06u||*(uint32_t*)(page+8)==0xecfa738au)&&!(X.eb[1]&0x400000u)&&*(uint32_t*)(page+0x50)==0x28u){*(uint32_t*)(page+0x50)=0;j05_d[1]|=0x10000u;}
 if(X.eb[1]&0x800000u||*(uint32_t*)(page+8)!=0x4cdf9353u)return;
 uint8_t *col=*(uint8_t**)(page+0x48);if(!col)return;uint32_t n=*(uint32_t*)col;uint8_t *items=*(uint8_t**)(col+8);
 if(!items||n>64)return;
 for(uint32_t j=0;j<n;j++){uint8_t *it=items+j*0x68;
  if(*(uint32_t*)(it+0x30)==28&&*(uint32_t*)(it+0x34)==0xb3202741u&&*(uint32_t*)(it+0x40)==0){
   *(uint32_t*)(it+0x30)=21;*(uint32_t*)(it+0x34)=0xcf;*(uint32_t*)(it+0x40)=0x4c414a01u;j05_d[2]++;}}}
EXT static int j05_source(int32_t *event){
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source||*(uint32_t*)(source+0x1c)!=0x4c414a01u)return 0;
 if(event[0]==8){event[1]=0;j05_d[3]++;}else if(event[0]==1)set_text(event,"");else if(event[0]==6)event[1]=-1;
 return 1;}
#pragma clang section text="" rodata=""
/* ===== end agent J j002 (item 5) ===== */
/* ===== agent J j003: Statistics card rank badge (tester g6b: j01_d[2] rising, state 3 all along, but no badge) =====
 * The card builds the badge as content item type 0x29 with the rank from 0x781ea0 (0x61d0b1..0x61d0c4, items of 0x30 bytes in
 * the layout pool: +0 type, +8 texture, +0x10 value, +0x1c/+0x24 = -1, +0x28 = 1.0; = event[2..12] of a list op 4). PS4's item
 * draw switch 0x64205b (table 0x6473c8, index type - 4) sends type 0x29 to the default 0x645eea: PS4 has no rank-badge drawer,
 * which is why v5.41 answers list badges as a texture icon (rank_icon_as_texture: type 2, vtex "ranks/<n>" / prestige). The
 * card's item is built inline, so kind 224 (x-stub 0x16b80 at 0x61d28b, 'mov [rcx+0xf8],rdi' = the node's content pointer,
 * replayed first) applies the same conversion to that item. U3MP_STATS_BADGE=0 (builder) leaves it out.
 * Diagnostics j03_d: [0] badge items seen, [1] converted, [2] last rank value, [3] texture misses. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j03_d[4] EXT_BSS __attribute__((used));
EXT static int j03_badge(uintptr_t base,ProfileState *s,uint64_t *r){   /* r = {r15,r14,r13,r12,rbx,r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp} */
 uint32_t *it=(uint32_t*)r[9];if(!stage_ptr_ok(it)||it[0]!=0x29u)return 0;
 j03_d[0]++;j03_d[2]=it[4];
 int32_t ev[16];for(int k=0;k<16;k++)ev[k]=0;
 for(int k=0;k<11;k++)ev[2+k]=(int32_t)it[k];
 rank_icon_as_texture(base,s,ev);
 if(ev[2]!=2){j03_d[3]++;return 0;}
 for(int k=0;k<11;k++)it[k]=(uint32_t)ev[2+k];
 j03_d[1]++;return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent J j003 ===== */
/* ===== agent J j004: emblem picker cells (item 6) - diagnostic at b040's hook and three opt-in binding tests =====
 * Static state (b025 / b040 / i003): the picker cells (PAGE_EMBLEM_TYPE 0xe2a309b2) are DXT1 images, so the UI quad 0x63dc40
 * draws them with ctx+0x68 entry 0xc, general/hud/alpha-icon24 (hud/textured-2d.fx: g_tColorMap default default-color-white,
 * g_tTransparencyMap default default-trans), batch {material, image handle, 0, 0} (0x63dcab..0x63dcbb). PS3 1.19 draws them the
 * same way (same material names, f_27e47c "emblems/%s" lookup, one handle) and its material system binds default-trans in the
 * slot the instance leaves empty. On PS4 the empty slot gets c014's 4x4 transparent fallback (blank cells, b041 default), and
 * b040's injection of the material's technique-0 entry-1 default (p0: a 256x256 T#, not PS3's 64x64 default-trans) made every
 * cell show that one texture (TEST4). What is not known statically: whether entry 1 is really the transparency slot (or the
 * executor binds the batch handles in another order), what that 256x256 texture is, and whether the cells' own handles differ.
 * j004 records that from the live batches and adds opt-in binding tests, all at 0x63dcbb (the b040 stub is now installed by
 * default for this; U3MP_EMBLEM_DIAG=0 and no U3MP_UI_DEFTEX=1 leaves it out as before).
 * U3MP_EMBLEM_TEST (eb[1] bits 24/25, builder): 0 = diagnostic only (default, no binding change), 1 = second handle = material
 * entry-1 default (b040), 2 = second handle = entry-0 default, 3 = swapped: first handle = entry-1 default, second = the image.
 * Only alpha-icon24 batches are touched. j04_d (EXT_BSS, see NOTES-j004 for the peek address):
 *  [0] quad calls, [1] alpha-icon24 calls, [2] alpha-icon24 calls on the emblem pages (0xe2a309b2 / 0x85d761b5), [3] distinct
 *  image handles seen there (up to 4), [4..7] those handles (low 32), [8..11] their +0x1c format, [12..15] their +0x20 w | h,
 *  [16] material technique-0 texture count, [17] entry-0 T# word 0, [18] entry-0 +0x20 (w | h), [19] entry-1 T# word 0,
 *  [20] entry-1 +0x20, [21..24] table 0x1b67e60 entries 0..3 +0xc (id), [25..28] their +0x10 (low 32), [29] test mode,
 *  [30] batches changed by a test mode, [31] last page. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j04_d[32] EXT_BSS __attribute__((used));
static K40H j04_h[2] EXT_BSS;static K40W j04_w[2] EXT_BSS;static uint64_t j04_m EXT_BSS;
static uint32_t j04_seen[32] EXT_BSS,j04_n EXT_BSS,j04_pg EXT_BSS;   /* j006 */
EXT static uint8_t *j04_tex(uint8_t *mat,int idx,uint32_t *cnt){   /* technique-0 collection entry idx -> p0 ? p0 : p1 (as k40_tex) */
 int32_t nc=*(int32_t*)(mat+0x18);uint8_t *c=*(uint8_t**)(mat+0x20);if(cnt)*cnt=0;
 if(nc<=0||nc>64||!stage_ptr_ok(c))return 0;
 for(int32_t i=0;i<nc;i++){uint8_t *col=c+16*i;if(*(uint32_t*)col)continue;
  uint32_t nt=*(uint32_t*)(col+4);uint64_t *list=*(uint64_t**)(col+8);if(cnt)*cnt=nt;
  if((uint32_t)idx>=nt||nt>16||!stage_ptr_ok(list))return 0;
  uint64_t *te=(uint64_t*)list[idx];if(!stage_ptr_ok(te))return 0;
  uint64_t t=te[0]?te[0]:te[1];return stage_ptr_ok((void*)t)?(uint8_t*)t:0;}
 return 0;}
EXT static int j04_cell(uintptr_t base,uint64_t *r){   /* r = {r15,r14,r13,r12,rbx,r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp}; 1 = handled */
 j04_d[0]++;
 uint8_t *ctx=(uint8_t*)r[9],*mat=(uint8_t*)r[12],*fp=(uint8_t*)r[14];
 if(!stage_ptr_ok(ctx)||!stage_ptr_ok(mat)||!stage_ptr_ok(fp))return 0;
 if(*(uint8_t**)(ctx+0x68+8*0xc)!=mat)return 0;
 j04_d[1]++;
 uint32_t mode=(X.eb[1]>>24)&3u;j04_d[29]=mode;
 uint32_t pg=active_page(base);j04_d[31]=pg;
 uint64_t *h1=(uint64_t*)(fp-0x78),*h2=(uint64_t*)(fp-0x70);
 if(pg==0xe2a309b2u||pg==0x85d761b5u){
  /* j006: per page (reset when the page changes; j004 kept the first 4 handles ever seen, so the editor's 4 layer handles
   * filled the table before the picker opened). [3] = distinct handles on this page (up to 32 tracked), [4..7] the first 4,
   * [8..11] their +0x1c (format), [12..15] their state: +0x10 loaded byte | (texture object *h != 0) << 8 | the 2 name chars
   * after "emblems/" (+0x28) << 16. */
  if(j04_pg!=pg){j04_pg=pg;j04_n=0;for(int k=4;k<16;k++)j04_d[k]=0;j04_d[3]=0;}
  j04_d[2]++;uint8_t *h=(uint8_t*)*h1;uint32_t lo=(uint32_t)(uintptr_t)h,k=0;
  for(;k<j04_n;k++)if(j04_seen[k]==lo)break;
  if(k==j04_n&&j04_n<32&&stage_ptr_ok(h)){
   if(j04_n<4){j04_d[4+j04_n]=lo;j04_d[8+j04_n]=*(uint32_t*)(h+0x1c);
    j04_d[12+j04_n]=(uint32_t)h[0x10]|(*(uint64_t*)h?0x100u:0u)|(uint32_t)*(uint16_t*)(h+0x28)<<16;}
   j04_seen[j04_n++]=lo;j04_d[3]=j04_n;}
  if(j04_m!=(uint64_t)(uintptr_t)mat){uint32_t c=0;uint8_t *t0=j04_tex(mat,0,&c),*t1=j04_tex(mat,1,0);j04_d[16]=c;
   if(t0){j04_d[17]=*(uint32_t*)t0;j04_d[18]=*(uint32_t*)(t0+0x20);}
   if(t1){j04_d[19]=*(uint32_t*)t1;j04_d[20]=*(uint32_t*)(t1+0x20);}
   for(int e=0;e<4;e++){uint8_t *le=(uint8_t*)(base+0x1b67e60u)+e*0x18;j04_d[21+e]=*(uint32_t*)(le+0xc);j04_d[25+e]=*(uint32_t*)(le+0x10);}}}
 if(!mode)return 0;   /* diagnostic only: b040's own (opt-in) path runs next */
 if(*h2)return 1;
 if(mode==3){*h2=*h1;j04_d[30]++;return 1;}   /* j009: the image in both slots (colour = white shape, alpha = its mask) */
 int e=mode==1?1:0,slot=e;   /* cache one object per entry (modes 1 / 2) */
 if(j04_m!=(uint64_t)(uintptr_t)mat){j04_h[0].obj=0;j04_h[1].obj=0;}
 j04_m=(uint64_t)(uintptr_t)mat;
 if(!j04_h[slot].obj){uint8_t *t=j04_tex(mat,e,0);if(!t)return 1;
  j04_w[slot].tag=2;j04_w[slot].pad=0;j04_w[slot].tsh=(uint64_t)(uintptr_t)t;
  j04_h[slot].obj=(uint64_t)(uintptr_t)&j04_w[slot];j04_h[slot].loaded=1;}
 *h2=(uint64_t)(uintptr_t)&j04_h[slot];
 j04_d[30]++;return 1;}
#pragma clang section text="" rodata=""
/* ===== end agent J j004 ===== */
/* ===== j005: the grey "Choose LAN Profile" above BOOSTER SLOT n =====
 * A text without an id (0) shows the first text of the game's text table, which is "Choose LAN Profile". The boosters page has
 * no title, so it showed that. x-stub 0x16c00 at 0x634f4c (kind 225) answers id 0 with an empty text, except on the page
 * that asks for a LAN profile (0x4608c1ad), whose own title may be such a text. A first try at the page's own list had no
 * effect.
 * Switch U3MP_TEXT_ID0=0 leaves the stub out. Diagnostics j06_d: [0] asks, [1] asks with id 0, [2] page of the last of those,
 * [3] asks with id 0 on the LAN profile page, [4] answered with "", [5] last asking object (low 32), [6] asks with id 0 while
 * the boosters page 0x554fbe06 was open. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j06_d[8] EXT_BSS __attribute__((used));
EXT static int j06_text(uintptr_t base,uint64_t *r){   /* r = {r15,r14,r13,r12,rbx,r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp} */
 uint8_t *obj=(uint8_t*)r[9];j06_d[0]++;
 if(!stage_ptr_ok(obj)||*(uint32_t*)(obj+0x10))return 0;
 uint32_t pg=active_page(base);j06_d[1]++;j06_d[2]=pg;j06_d[5]=(uint32_t)(uintptr_t)obj;
 if(pg==0x554fbe06u)j06_d[6]++;
 if(pg==0x4608c1adu){j06_d[3]++;return 0;}
 r[13]=1;j06_d[4]++;return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent J j005 ===== */
/* ===== j006: "Start Cinema" on a damaged film does nothing instead of stopping the game (cinema.cpp:567) =====
 * A film's data must begin with format 14; the game stops at any other value ("Corrupted Replay?"). Films recorded after the
 * first one of a session could begin with damaged data (j007 found the reason). Now "Start Cinema" (0x665060, kind 226, x-stub
 * 0x16c80) reads the start of the picked film first and does nothing when the format is wrong. Each start of a recording (kind
 * 70) also notes what the recorder was still doing.
 * Switch U3MP_CIN_START_GUARD=0 (builder).
 * Diagnostics j07_d: [0] starts checked, [1] refused, [2]..[4] the first three words of the film, [5] file size (entry
 * +0x210), [6] duration (header +0x18), [7] number of the film; [8..23] the last two recording starts, 8 words each: film +8
 * (file), +0xc, +0x14 (last write or waiting), +0x18, +0x9c | +0xb8 << 8, stream 0x17c3838 +8 (bit position), +0x10 (bytes),
 * count. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j07_d[24] EXT_BSS __attribute__((used));
EXT static void j07_rec(uintptr_t base){
 uint8_t *F=(uint8_t*)(base+CIN_W),*S=(uint8_t*)(base+0x17c3838u);
 volatile uint32_t *o=j07_d+8+((j07_d[23]++)&1u)*8u;
 o[0]=*(uint32_t*)(F+8);o[1]=*(uint32_t*)(F+0xc);o[2]=*(uint32_t*)(F+0x14);o[3]=*(uint32_t*)(F+0x18);
 o[4]=F[0x9c]|(uint32_t)F[0xb8]<<8;o[5]=*(uint32_t*)(S+8);o[6]=*(uint32_t*)(S+0x10);o[7]=j07_d[23];}
EXT static int j07_start(uintptr_t base,ProfileState *s){
 uint8_t *st=cin_st(base);j07_d[0]++;
 if(!cin_on(s)||!CIN_LA(st)||CIN_SEL(st)<0||CIN_SEL(st)>=CIN_CNT(st))return 0;
 uint8_t *e=CIN_LA(st)+(size_t)(uint32_t)CIN_SEL(st)*CIN_E;char path[0x180];
 cin_path(path,sizeof(path),(const char*)(st+0xb9),(const char*)e+0x100);
 int fd=(int)plat_open(s,path,0,0);if(fd<0)return 0;
 uint8_t *hb=st+0x140;uint32_t w[4]={0,0,0,0};   /* the selected film's header buffer (cin_select / the player's Enter read the same header there) */
 int64_t a=plat_read(s,fd,hb,0x1c78),b=plat_read(s,fd,w,0x10);plat_close(s,fd);
 j07_d[2]=w[0];j07_d[3]=w[1];j07_d[4]=w[2];j07_d[5]=*(uint32_t*)(e+0x210);j07_d[6]=*(uint32_t*)(hb+0x18);j07_d[7]=(uint32_t)CIN_SEL(st);
 if(a==0x1c78&&b==0x10&&w[0]!=0xeu){j07_d[1]++;return 1;}   /* PS4 0x669d72 would assert: do not start this film */
 return 0;}
EXT static void j07_zeroed(void){j07_d[1]+=0x10000u;}
#pragma clang section text="" rodata=""
/* ===== end agent J j006 ===== */
/* ===== j007: why films were damaged =====
 * Films are written bit by bit into a 0x20000-byte buffer (0x17c3838). On PS4 a write that starts at a word's first bit keeps
 * the old bits of that word instead of replacing them (it shifts by 32, which does nothing on x86). In an empty buffer that
 * does not matter, so the first film of a session was good; later ones, and long ones after each flushed 0x8000 bytes, mixed
 * with old data.
 * So the buffer is always kept empty ahead of the write position: cinema_prepare (kind 54) clears it before a recording, and
 * x-stub 0x16d00 at 0x6a2ee5 clears the 0x8000 bytes that become free when the buffer moves up. Films recorded before that
 * stay damaged (j006 refuses them).
 * Switch U3MP_CIN_ZERO=0 (eb[1] bit 15, byte rw2+0x4055 bit 7: the builder leaves the stub out, the helper does not clear).
 * The high 16 bits of j07_d[1] count the cleared starts. */
/* ===== agent J j008 (1): emblem picker cells bound like PS3 (g6g: EMBLEM_TEST=1 + the per-page j04_d) =====
 * g6g: on the picker each cell has its own handle (j04_d[3] = 0x17 distinct, every one loaded with a texture object, names
 * "emblems/fr…", "emblems/no…"), so the images are there; with b040's binding (second handle = the material's entry-1 default,
 * 256x256) every cell showed the same dark round grid. The emblem images (batch51, PS3 1.19 files) are DXT1 white shapes on
 * black (frame-circle: 14681 of 16384 blocks black, 1432 white, 461 with 1-bit alpha): masks, i.e. what the material's
 * g_tTransparencyMap reads (alpha-icon24 = an icon whose alpha comes from a 24-bit texture), coloured by the vertex tint over
 * g_tColorMap = default-color-white (collection entry 0, the 4x4 default, j04_d[18] = 0x40004). The quad puts the image in
 * the first handle (colour) and leaves the second (transparency) empty: blank cells; b040's entry-1 texture in the second
 * handle gave image-colour (mostly black) x grid-alpha: the same dark grid in every cell.
 * Fix (U3MP_EMBLEM_TEST=3, now the builder default; 0 = PS4's binding / blank cells, 1 / 2 = the old tests): for an
 * alpha-icon24 batch with no second handle, first handle = the material's entry-0 default (default-color-white), second
 * handle = the image: white x tint with the image's shape as alpha. Only alpha-icon24 (DXT1 UI images) batches change.
 * j009 (g6h: every cell shows its own shape, but as dark outlines on the brown cell; PS3 ps3vid1 f017..f061: light shapes,
 * white on the red selected cell): the alpha from the image is right, the colour slot is not white. The entry-0 "default" is the
 * 4x4 one (j04_d[18] = 0x40004), the size of c014's transparent-black fallback, not PS4's default-color-white, so colour =
 * black x tint. Mode 3 now puts the image in both slots: colour = the image (white shape on black), alpha = the same mask, so
 * the shape draws white x tint and the rest stays clear. No default texture is needed. */
/* ===== agent J j008 (2): the grey "Choose LAN Profile" title, third attempt (g6g: j06_d all 0, the label adapter is never used) =====
 * Every route so far left a text-id-0 lookup somewhere: the db lookup 0xf32ae0(db, id) returns null for an id it does not hold,
 * and its callers (the dispatcher 0x764385, the label adapter 0x634fb2, dozens of inlined copies) then take *(db+0x10), the db's
 * first string, "Choose LAN Profile". PAGE_BOOSTERS has no title id (page +0x18 = 0), so whatever builds its header looks up 0.
 * PS3's lookup f_7aac60 has no such fallback. Fix at the lookup itself: x-stub prefix at 0xf32ae0 (non-zero ids run on at once)
 * and value stub kind 227 for id 0: the caller is recorded, and the lookup returns "" (0x13ac250) instead of null, except on
 * PAGE_LAN_CHOOSE_PROFILE 0x4608c1ad (left alone and counted, in case that page's own title comes from the same fallback).
 * Switch U3MP_TEXT_ID0B=0 (builder). Diagnostics j08_d: [0] id-0 lookups, [1] answered "", [2] on PAGE_LAN_CHOOSE_PROFILE,
 * [3] last page, [4..7] the last four distinct callers (return addresses, low 32), [8] lookups while PAGE_BOOSTERS was active. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j08_d[12] EXT_BSS __attribute__((used));
EXT static int j08_text0(uintptr_t base,uint64_t *r){   /* value stub: r = {r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp,ret}; 1 = return now */
 j08_d[0]++;uint32_t ra=(uint32_t)r[10],pg=active_page(base);j08_d[3]=pg;
 {int k=0;for(;k<4;k++)if(j08_d[4+k]==ra)break;if(k==4){j08_d[4]=j08_d[5];j08_d[5]=j08_d[6];j08_d[6]=j08_d[7];j08_d[7]=ra;}}
 if(pg==0x554fbe06u)j08_d[8]++;
 if(pg==0x4608c1adu){j08_d[2]++;return 0;}
 r[8]=(uint64_t)(base+0x13ac250u);j08_d[1]++;return 1;}
#pragma clang section text="" rodata=""
/* ===== end agent J j008 ===== */
/* ===== j009 (diagnostics only): leaving a film =====
 * A film is left through the pause menu (Options): "Leave Cinema" there and a yes. PS4 has all of that. Circle only shows and
 * hides the HUD, or does nothing, depending on the button setting; this is the same on PS3. Options works only while the game
 * state (mgr+0x6808) is 2 or 3.
 * j09_d: [0] frames with the film flag (0x17cb060+0x6a24) set, [1] mgr+0x6808 now, [2] film flag | abort byte << 8 | menu
 * state (0x17bd080+8, low 8 bits) << 16 | multiplayer byte 0x17d5c61 << 24, [3] active page, [4] 0x16f1c20, [5] menu+0xdf4 |
 * (menu+0x2690 != 0) << 8 | (menu+0xdbc != 0) << 16, [6] bit mask 1 << state, for every state seen in a film, [7] frames with
 * Options held (pad 0x17b4a90 +0x718 / +0x874 bit 3) in a film, [8] times the menu opened in a film, [9] page at the last of
 * those, [10] frames with the abort byte set in a film. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j09_d[12] EXT_BSS __attribute__((used));
static uint32_t j09_ms EXT_BSS;
EXT static void j09_tick(uintptr_t base){
 uint8_t *mg=(uint8_t*)(base+0x17cb060u),*m=(uint8_t*)(base+0x17bd080u),*pad=(uint8_t*)(base+0x17b4a90u);
 uint32_t fl=mg[0x6a24],st=*(uint32_t*)(mg+0x6808),ms=*(uint32_t*)(m+8),ab=*(uint8_t*)(base+0x16e7170u);
 j09_d[1]=st;j09_d[2]=fl|ab<<8|(ms&255)<<16|(uint32_t)*(uint8_t*)(base+0x17d5c61u)<<24;
 if(fl){
  j09_d[0]++;j09_d[3]=active_page(base);j09_d[4]=*(uint32_t*)(base+0x16f1c20u);
  j09_d[5]=m[0xdf4]|(uint32_t)(*(uint32_t*)(m+0x2690)!=0)<<8|(uint32_t)(*(uint32_t*)(m+0xdbc)!=0)<<16;
  if(st<32)j09_d[6]|=1u<<st;
  if((pad[0x718]|pad[0x874])&8)j09_d[7]++;
  if(!j09_ms&&ms){j09_d[8]++;j09_d[9]=active_page(base);}
  if(ab)j09_d[10]++;}
 j09_ms=ms;}
#pragma clang section text="" rodata=""
/* j009 (2): the grey "Choose LAN Profile" above BOOSTER SLOT n, fourth attempt (g6h: j08_d all 0: no lookup ever asks for id 0).
 * So the title comes from a lookup of a NON-zero id the main text db 0x17026b8 does not hold (a021 saw the page descriptor's
 * fallback id 0x28; a 1.19 id from the menu.bin overlays would do the same). 0xf32ae0 returns null for a missing id and 538 of
 * its 591 callers then take *(db+0x10), the db's first string ("Choose LAN Profile"); PS3's lookup has no such fallback.
 * Fix at the lookup's exit: x-stub 0x16e80 at 0xf32b36 (the shared epilogue 'pop rbx; pop r14; pop rbp; ret'; every exit branches
 * there) keeps id / db in edx / rcx, pops, and only for a null result that is not the lookup's own parent-db recursion
 * (return address 0xf32afc) goes to value stub kind 228 (0x16f00). The helper answers "" (0x13ac250) for db 0x17026b8 only:
 * a caller that tries another db first (0xe430e6: 0x16ff5a0, then 0x17026b8) still sees that db's null. PAGE_LAN_CHOOSE_PROFILE
 * is left alone (null, counted), in case its own title comes from the same fallback. Builder switch U3MP_TEXT_MISS=0.
 * j09t_d (12 words): [0] null results seen, [1] answered "", [2] left null on PAGE_LAN_CHOOSE_PROFILE, [3] last page,
 * [4..7] last 4 distinct callers (return address, low 32), [8..10] last 3 distinct missing ids, [11] misses on PAGE_BOOSTERS. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j09t_d[12] EXT_BSS __attribute__((used));
EXT static int j09_text(uintptr_t base,uint64_t *r){   /* value stub: r = {r11,r10,r9,r8,rdi,rsi,rdx = id,rcx = db,rax,rbp,ret} */
 if(r[7]!=(uint64_t)(base+0x17026b8u))return 0;
 j09t_d[0]++;uint32_t ra=(uint32_t)r[10],id=(uint32_t)r[6],pg=active_page(base);j09t_d[3]=pg;
 {int k=0;for(;k<4;k++)if(j09t_d[4+k]==ra)break;if(k==4){j09t_d[4]=j09t_d[5];j09t_d[5]=j09t_d[6];j09t_d[6]=j09t_d[7];j09t_d[7]=ra;}}
 {int k=0;for(;k<3;k++)if(j09t_d[8+k]==id)break;if(k==3){j09t_d[8]=j09t_d[9];j09t_d[9]=j09t_d[10];j09t_d[10]=id;}}
 if(pg==0x554fbe06u)j09t_d[11]++;
 if(pg==0x4608c1adu){j09t_d[2]++;return 0;}
 r[8]=(uint64_t)(base+0x13ac250u);j09t_d[1]++;return 1;}
#pragma clang section text="" rodata=""
/* ===== end agent J j009 ===== */
/* ===== j010: colours of the HUD and the menus in a match =====
 * PS4 draws the HUD and the menus in two ways: what the HUD draws comes out brighter (its colours are converted to sRGB at the
 * end), what the menus draw does not. PS3's colours were made for a screen without that step, so the HUD was too bright.
 *  (1) HUD colours: kind 229 at the picture drawing 0x11b8dd0 converts the colour back first (exact curve, table of 257, alpha
 *      stays), while multiplayer is on and for the HUD's way of drawing only (no drawing context). Switch U3MP_HUD_GAMMA=0
 *      (eb[2] bit 0).
 *  (2) Menu pictures: in the hook of kind 165 (0x63dcbb) a texture marked as sRGB (description word 1, bits 26..29 = 9) is
 *      replaced by a copy of its description with format 0, so a menu shows it as it is. The import can then leave the mark
 *      in the textures, which the HUD needs. 48 copies at most, written again with every draw. Switch U3MP_MENU_UNORM=0 (eb[2]
 *      bit 1).
 * Not covered: the HUD's texts and the HUD rectangles that are drawn without these functions.
 * j10_d: [0] picture calls, [1] colours converted, [2] calls with a context (left alone), [3] menu picture calls, [4] textures
 * replaced, [5] not sRGB (left), [6] not type 3 (left), [7] copies kept, [8] description word 1 of the last one replaced, [9]
 * of the last one left, [10] copies thrown out, [11] menu pictures without a context (left). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static const uint32_t j10_lut[257]={0x00000000u,0x399e8391u,0x3a1e8391u,0x3a6dc55au,0x3a9e8391u,0x3ac62475u,0x3aedc55au,0x3b0ab31fu,0x3b1e8391u,0x3b325403u,0x3b462475u,0x3b5a6a76u,0x3b6fe742u,0x3b8349b8u,0x3b8f39ccu,0x3b9bc61eu,0x3ba8f0e2u,0x3bb6bc3fu,0x3bc52a54u,0x3bd43d33u,0x3be3f6e6u,0x3bf4596cu,0x3c02b35fu,0x3c0b9063u,0x3c14c4b8u,0x3c1e514bu,0x3c283708u,0x3c3276d7u,0x3c3d119du,0x3c48083au,0x3c535b8du,0x3c5f0c71u,0x3c6b1bbdu,0x3c778a46u,0x3c822c6fu,0x3c88c42bu,0x3c8f8cbeu,0x3c96868bu,0x3c9db1f8u,0x3ca50f68u,0x3cac9f3cu,0x3cb461d5u,0x3cbc5792u,0x3cc480d2u,0x3cccddf3u,0x3cd56f51u,0x3cde3548u,0x3ce73032u,0x3cf0606au,0x3cf9c648u,0x3d01b112u,0x3d069a2bu,0x3d0b9e9au,0x3d10be8au,0x3d15fa25u,0x3d1b5196u,0x3d20c505u,0x3d26549du,0x3d2c0086u,0x3d31c8e8u,0x3d37adeeu,0x3d3dafbdu,0x3d43ce7eu,0x3d4a0a58u,0x3d506372u,0x3d56d9f3u,0x3d5d6e01u,0x3d641fc3u,0x3d6aef5eu,0x3d71dcf7u,0x3d78e8b5u,0x3d80095eu,0x3d83ad98u,0x3d87611bu,0x3d8b23fau,0x3d8ef646u,0x3d92d811u,0x3d96c96du,0x3d9aca6cu,0x3d9edb1eu,0x3da2fb96u,0x3da72be5u,0x3dab6c1cu,0x3dafbc4cu,0x3db41c85u,0x3db88cdau,0x3dbd0d5au,0x3dc19e17u,0x3dc63f20u,0x3dcaf087u,0x3dcfb25bu,0x3dd484aeu,0x3dd9678eu,0x3dde5b0du,0x3de35f3au,0x3de87425u,0x3ded99deu,0x3df2d075u,0x3df817f9u,0x3dfd7079u,0x3e016d03u,0x3e042a58u,0x3e06f042u,0x3e09bec9u,0x3e0c95f5u,0x3e0f75cdu,0x3e125e59u,0x3e154fa0u,0x3e1849aau,0x3e1b4c7eu,0x3e1e5824u,0x3e216ca2u,0x3e248a00u,0x3e27b045u,0x3e2adf79u,0x3e2e17a3u,0x3e3158c9u,0x3e34a2f3u,0x3e37f629u,0x3e3b5270u,0x3e3eb7d0u,0x3e422651u,0x3e459df8u,0x3e491eceu,0x3e4ca8d8u,0x3e503c1eu,0x3e53d8a6u,0x3e577e78u,0x3e5b2d9au,0x3e5ee612u,0x3e62a7e9u,0x3e667323u,0x3e6a47c8u,0x3e6e25dfu,0x3e720d6eu,0x3e75fe7cu,0x3e79f90fu,0x3e7dfd2eu,0x3e810570u,0x3e831115u,0x3e852189u,0x3e8736d1u,0x3e8950eeu,0x3e8b6fe5u,0x3e8d93b8u,0x3e8fbc6au,0x3e91e9ffu,0x3e941c7bu,0x3e9653dfu,0x3e98902fu,0x3e9ad16eu,0x3e9d17a0u,0x3e9f62c7u,0x3ea1b2e6u,0x3ea40801u,0x3ea6621au,0x3ea8c135u,0x3eab2555u,0x3ead8e7cu,0x3eaffcaeu,0x3eb26feeu,0x3eb4e83eu,0x3eb765a1u,0x3eb9e81cu,0x3ebc6fafu,0x3ebefc5fu,0x3ec18e2fu,0x3ec42521u,0x3ec6c138u,0x3ec96277u,0x3ecc08e1u,0x3eceb479u,0x3ed16542u,0x3ed41b3eu,0x3ed6d671u,0x3ed996ddu,0x3edc5c86u,0x3edf276du,0x3ee1f797u,0x3ee4cd05u,0x3ee7a7bau,0x3eea87bau,0x3eed6d06u,0x3ef057a3u,0x3ef34792u,0x3ef63cd7u,0x3ef93773u,0x3efc376bu,0x3eff3cc0u,0x3f0123bau,0x3f02abc7u,0x3f043686u,0x3f05c3f9u,0x3f075422u,0x3f08e702u,0x3f0a7c9au,0x3f0c14ebu,0x3f0daff8u,0x3f0f4dc1u,0x3f10ee47u,0x3f12918cu,0x3f143792u,0x3f15e059u,0x3f178be3u,0x3f193a31u,0x3f1aeb44u,0x3f1c9f1eu,0x3f1e55c0u,0x3f200f2cu,0x3f21cb62u,0x3f238a64u,0x3f254c34u,0x3f2710d2u,0x3f28d83fu,0x3f2aa27eu,0x3f2c6f8fu,0x3f2e3f73u,0x3f30122cu,0x3f31e7bcu,0x3f33c022u,0x3f359b62u,0x3f37797bu,0x3f395a6fu,0x3f3b3e3fu,0x3f3d24edu,0x3f3f0e7au,0x3f40fae7u,0x3f42ea35u,0x3f44dc66u,0x3f46d17au,0x3f48c973u,0x3f4ac453u,0x3f4cc21au,0x3f4ec2c9u,0x3f50c662u,0x3f52cce6u,0x3f54d656u,0x3f56e2b4u,0x3f58f200u,0x3f5b043cu,0x3f5d1969u,0x3f5f3189u,0x3f614c9bu,0x3f636aa2u,0x3f658b9fu,0x3f67af93u,0x3f69d67eu,0x3f6c0063u,0x3f6e2d43u,0x3f705d1eu,0x3f728ff5u,0x3f74c5cbu,0x3f76fea0u,0x3f793a75u,0x3f7b794bu,0x3f7dbb24u,0x3f800000u};
static volatile uint32_t j10_d[12] EXT_BSS __attribute__((used));
static uint32_t j10_col[4][4] EXT_BSS __attribute__((aligned(16)));static uint32_t j10_ci EXT_BSS;
typedef struct{uint64_t key;K40H h;K40W w;uint32_t t[8];}J10C;
static J10C j10_c[48] EXT_BSS __attribute__((aligned(16)));static uint32_t j10_n EXT_BSS,j10_rr EXT_BSS;
static inline __attribute__((always_inline)) uint32_t j10_dec(uint32_t xb){   /* sRGB -> linear on float bits */
 if((xb>>31)||xb>=0x3f800000u||!(xb&0x7fffffffu))return xb;   /* <= 0, NaN, >= 1 unchanged */
 float x=bitsf(xb),f=x*kf(0x43800000u);int i=(int)f;if(i>255)i=255;if(i<0)i=0;float t=f-(float)i;
 float a=bitsf(j10_lut[i]),b=bitsf(j10_lut[i+1]);return fbits(a+t*(b-a));}
EXT static int j10_sprite(uintptr_t base,uint64_t *r){   /* value stub at 0x11b8dd0: r = {r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp,ret}; 0 = run on */
 j10_d[0]++;
 if(X.eb[2]&1u)return 0;
 if(!*(volatile uint8_t*)(base+0x17d5c61u))return 0;
 if(r[4]){j10_d[2]++;return 0;}
 const uint32_t *c=(const uint32_t*)r[7];if(!stage_ptr_ok((void*)c))return 0;
 uint32_t *o=j10_col[j10_ci++&3];
 o[0]=j10_dec(c[0]);o[1]=j10_dec(c[1]);o[2]=j10_dec(c[2]);o[3]=c[3];
 r[7]=(uint64_t)(uintptr_t)o;j10_d[1]++;return 0;}
EXT static void j10_menu(uintptr_t base,uint64_t *r){    /* kind 165: r = {r15,r14,r13,r12,rbx,r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp} */
 j10_d[3]++;
 if(X.eb[2]&2u)return;
 if(!*(volatile uint8_t*)(base+0x17d5c61u))return;
 if(!r[10]){j10_d[11]++;return;}   /* null context: the quad goes to the queued (encoding) pass, keep sRGB (0x63dcc3) */
 uint8_t *fp=(uint8_t*)r[14];if(!stage_ptr_ok(fp))return;
 uint64_t *h1=(uint64_t*)(fp-0x78);uint8_t *H=(uint8_t*)*h1;if(!stage_ptr_ok(H)||!H[0x10])return;
 uint8_t *O=*(uint8_t**)H;if(!stage_ptr_ok(O))return;
 if((*(uint32_t*)O&3u)!=3u){j10_d[6]++;return;}
 uint32_t *T=*(uint32_t**)(O+8);if(!stage_ptr_ok(T))return;
 uint32_t w1=T[1];
 if(((w1>>26)&15u)!=9u){j10_d[5]++;j10_d[9]=w1;return;}
 J10C *e=0;uint64_t key=(uint64_t)(uintptr_t)H;
 for(uint32_t k=0;k<j10_n;k++)if(j10_c[k].key==key){e=&j10_c[k];break;}
 if(!e){if(j10_n<48)e=&j10_c[j10_n++];else{e=&j10_c[j10_rr++%48];j10_d[10]++;}
  e->key=key;e->w.tag=3;e->w.pad=0;e->w.tsh=(uint64_t)(uintptr_t)e->t;
  e->h.obj=(uint64_t)(uintptr_t)&e->w;e->h.pad=0;e->h.loaded=1;j10_d[7]=j10_n;}
 for(int k=0;k<8;k++)e->t[k]=T[k];
 e->t[1]=w1&0xc3ffffffu;
 *h1=(uint64_t)(uintptr_t)&e->h;j10_d[4]++;j10_d[8]=w1;}
#pragma clang section text="" rodata=""
/* ===== end agent J j010 ===== */
/* ===== j011: the co-op weapon mods page: weapon pictures and the model =====
 * (a) The rows had no weapon picture. The answer has PS4's form for a weapon's picture: [2] = 0x21, [4..5] = 0, [6] = weapon
 *     id, [7] = [8] = 0, [9] = -1, [10] = 0, [11] = -1, [12] = 1.0 (j11_rowimg).
 * (b) Switching a mod on or off did not change the 3D weapon. After each switch j11_preview gives the shown weapon its new
 *     mods: handle 0x17bba90+0x1490 / id +0x1498, u16 mods at process+0x6f0, then 0xd49270 builds the model again.
 * Switch U3MP_COOP_MODS119=0 (eb[2] bit 2) leaves both out. j11_d: [0] row pictures, [1] models refreshed, [2] refresh without
 * a model, [3] last mods. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j11_d[4] EXT_BSS __attribute__((used));
EXT static int j11_rowimg(int32_t *event,uint32_t wid){
 if(X.eb[2]&4u)return 0;
 u3x_weapon_row_image(event,wid);j11_d[0]++;return 1;}   /* v7.117 C++ */
EXT static void j11_preview(uintptr_t base,uint32_t mask){
 if(X.eb[2]&4u)return;
 j11_d[3]=mask;   /* v7.117 C++ */
 j11_d[u3x_preview_mods(*(uint8_t***)(base+0x17bba90u+0x1490),*(uint32_t*)(base+0x17bba90u+0x1498),mask,(void(*)(uint8_t*))(base+0xd49270u))?1:2]++;}
#pragma clang section text="" rodata=""
/* ===== end agent J j011 ===== */
/* ===== agent J j012: Fort white band / Museum blow-out, runtime side: live render-settings snapshot + opt-in experiments =====
 * Static findings (frame constants builder 0xf0ac40, live render settings 0x1b3b4e0, field names from the render-settings
 * dump 0x1211010):
 *  - general + floor fog (0xf0b500..0xf0b606): [0x20] = density rs+0x250 (only when multiplier rs+0x23c >= 1.0), floor fog
 *    [0x28] = min(density * floor-fog-density-multiplier rs+0x298, 1), floor start/range rs+0x274 / +0x278. Batch89d D1
 *    zeroed rs+0x250, which zeroes BOTH, and changed nothing: the white is not this fog.
 *  - sky fog (0xf0b60b..0xf0b6d4), a second fog block NOT touched by D1: colour rs+0x4a0..0x4a8 (raw, constant, no exposure
 *    term), multiplier rs+0x4ac (density used only when >= 1.0), distance start/range rs+0x4b0 / +0x4b4, HEIGHT start/range
 *    rs+0x4b8 / +0x4bc, density rs+0x4c0. A height-banded fog that D1 left on: the best candidate for "white beyond ~8 m
 *    within a height band".
 *  - exposure: tonemap block 0xedff80 hands the GPU the auto range [rs+0x6f4, rs+0x6f8] (method rs+0x6f0; +0x70 bit31 =
 *    CPU-chosen EV, used for method 0 and for method 1 with the override tm+0x218 / EV tm+0x214). a022 substitutes the
 *    CPU copy B (tm+0x210, used for particle tints w = 1/(2^filmic-bias * B) at 0xf0ae3d and the pickup shimmer) with
 *    2^((min+max)/2) because the port never fills the GPU readback. If the port's GPU auto-exposure lands elsewhere, the
 *    scene, fog colour and particles do not agree; constant-colour terms (fog colour) blow out first.
 * j012 adds (no behaviour change by default):
 *  - j12_d (24 words, refreshed every frame while MP is active): [0] frames, [1] tonemap method, [2] range min, [3] max,
 *    [4] manual EV, [5] curve type, [6] filmic bias, [7] use-improved, [8] improved bias, [9] B (tm+0x210), [10] tm+0x214,
 *    [11] tm+0x218 byte, [12] fog density rs+0x250, [13] fog multiplier rs+0x23c, [14] fog colour r, [15] floor-fog density
 *    multiplier, [16] sky-fog multiplier rs+0x4ac, [17] sky-fog density rs+0x4c0, [18] sky-fog height start, [19] height
 *    range, [20] sky-fog colour r, [21] sky-fog distance start, [22] distance range, [23] experiments applied (bits).
 *  - experiments, builder opt-in (eb[2] bits, all default OFF):
 *    U3MP_EXPO_LOCK=1 (bit4): method-1 levels get tm+0x218 = 1, tm+0x214 = (min+max)/2, so the GPU uses the CPU EV, the same
 *      value a022 gives B (scene, fog and particles then agree).
 *    U3MP_SKYFOG_OFF=1 (bit5): sky-fog multiplier rs+0x4ac = 0 (sky-fog density off).
 *    U3MP_FOG_ALL_OFF=1 (bit6): also the general fog multiplier rs+0x23c = 0.
 *    The render-settings writes go to the live block every frame (from the per-frame tick); j12_d[23] shows they ran. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t j12_d[24] EXT_BSS __attribute__((used));
EXT static void j12_tick(uintptr_t base){
 if(!*(volatile uint8_t*)(base+0x17d5c61u))return;
 uint8_t *rs=(uint8_t*)(base+0x1b3b4e0u),*tm=(uint8_t*)(base+0x1a502c0u);uint32_t e=X.eb[2],ap=0;
 #define RW(o) (*(volatile uint32_t*)(rs+(o)))
 if(e&0x10u){if(RW(0x6f0)==1){float mid=(bitsf(RW(0x6f4))+bitsf(RW(0x6f8)))*kf(0x3f000000u);*(volatile uint32_t*)(tm+0x214)=fbits(mid);tm[0x218]=1;ap|=1;}}
 if(e&0x20u){RW(0x4ac)=0;ap|=2;}
 if(e&0x40u){RW(0x4ac)=0;RW(0x23c)=0;ap|=4;}
 j12_d[0]++;j12_d[1]=RW(0x6f0);j12_d[2]=RW(0x6f4);j12_d[3]=RW(0x6f8);j12_d[4]=RW(0x6fc);j12_d[5]=RW(0x70c);j12_d[6]=RW(0x72c);
 j12_d[7]=RW(0x730);j12_d[8]=RW(0x734);j12_d[9]=*(volatile uint32_t*)(tm+0x210);j12_d[10]=*(volatile uint32_t*)(tm+0x214);j12_d[11]=tm[0x218];
 j12_d[12]=RW(0x250);j12_d[13]=RW(0x23c);j12_d[14]=RW(0x230);j12_d[15]=RW(0x298);j12_d[16]=RW(0x4ac);j12_d[17]=RW(0x4c0);
 j12_d[18]=RW(0x4b8);j12_d[19]=RW(0x4bc);j12_d[20]=RW(0x4a0);j12_d[21]=RW(0x4b0);j12_d[22]=RW(0x4b4);j12_d[23]=ap;
 #undef RW
}
#pragma clang section text="" rodata=""
/* ===== end agent J j012 ===== */
/* ===== end agent J region ===== */
/* ===== agent K region (online menu flow; kinds 240..255, x-stub slots 0x17300..0x17780, switch byte rw2+0x4059 = eb[2] bits 8..15) ===== */
/* ===== agent K k001 (1): Play Online goes straight to the online lobby with the active profile (user request) =====
 * PS3 1.19 Play Online (f_296628, PS4 callback 0x66e500, kind 90 -> onb_play_online) runs NetInit(user, LAN 0) at once with the
 * signed-in PSN user: there is no LAN profile page on the online path (PAGE_LAN_CHOOSE_PROFILE 0x4608c1ad is opened only by the
 * LAN choice f_27fdf0). b014/b044 opened the LAN profile page first because the community sign-in needs a name. Now the
 * active profile (the last one picked, s->profiles.selected, saved in the profile store; the first one when none is saved) is
 * the identity and begin_startup runs directly: Connecting popup (b043), NetInit, online lobby. At the end of the startup the
 * page under the lobby is the page Play Online came from (PAGE_MULTIPLAYER_CHOICE 0x1e66a744 / PAGE_COOP_CHOICE 0xb0e67b0e)
 * instead of the profile page, as on PS3 (Connecting -> lobby above the choice page). With no profile yet (empty store) or a
 * damaged store the profile page still opens (a name is needed). LAN Party keeps its profile page.
 * Switch U3MP_ONLINE_SKIP_PROFILE=0 (byte rw2+0x4059 bit0): the profile page again. k01_d: [0] direct starts, [1] fallbacks to
 * the profile page (no profile / store error / startup busy), [2] profile used (1-based), [3] origin page. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t k01_d[4] EXT_BSS __attribute__((used));
static uint32_t k01_origin EXT_BSS;
static uint8_t k01_skip EXT_BSS;
EXT static int k01_play_online(uintptr_t base,ProfileState *s){
 k01_skip=0;
 if(X.eb[2]&0x100u||!s->show_page)return 0;
 uint32_t pg=active_page(base);
 if(!s->error&&!s->profiles.count&&onb_mode==1&&rp_val[RP_ID][0]){   /* v7.56: online, no saved profile: the RPCN account name */
  uint16_t w[16];clear(w,sizeof(w));for(int i=0;i<15&&rp_val[RP_ID][i];i++)w[i]=(uint8_t)rp_val[RP_ID][i];
  char name[NAME_BYTES];
  if(u3_profile_name(w,name)){ProfileFile next;copy(&next,&s->profiles,sizeof(next));next.magic=MAGIC;next.version=VERSION;
   copy(next.names[0],name,NAME_BYTES);next.count=1;next.selected=1;int saved=save(s,&next);copy(&s->profiles,&next,sizeof(next));if(!saved)s->error=4;}}
 if(s->error||!s->profiles.count||s->startup_phase==1||s->startup_phase==2){k01_d[1]++;return 0;}
 uint32_t sel=s->profiles.selected;if(!sel||sel>s->profiles.count)sel=1;
 s->profiles.selected=sel;s->phase=0;s->startup_phase=0;
 k01_origin=pg;k01_skip=1;
 begin_startup(base,s);
 if(s->startup_phase!=1){k01_skip=0;k01_d[1]++;return 0;}
 k01_d[0]++;k01_d[2]=sel;k01_d[3]=pg;return 1;}
EXT static uint32_t k01_back_page(void){return (k01_skip&&k01_origin)?k01_origin:0x4608c1adu;}
EXT static void k01_lan(void){k01_skip=0;}
#pragma clang section text="" rodata=""
/* ===== k001: Custom Game > Settings (page 0x86799eee) =====
 * (a) Rows that have no meaning in a game type (Round, Difficulty) stayed as empty rows. A row without a name is now not
 *     there at all: no focus, size 0 x 0, not drawn (kinds 240, 241 and 242, only for rows of the class with vtable
 *     0x1678ef0).
 * (b) The value of "Friendly Fire" stood far to the right, because the menu file gives that row style 13, which PS4 builds in
 *     another way. The row gets style 6 when the menu is loaded, on this page only.
 * (c) "Time Limit" said "minutes" without the number, because PS4's texts have no place for it. The row gets kind 0xcf with
 *     tag 0x4c414e2a, and k_time_source puts the number (rule +0x10 + step +0x18 * value) in front when the text has none.
 * Switch U3MP_SETTINGS119=0 (byte rw2+0x4059 bit 1; the builder also leaves the stubs out). k04_d: [0] rows without focus, [1]
 * sizes answered 0 x 0, [2] rows not drawn, [3] Friendly Fire rows changed, [4] Time Limit rows retagged, [5] Time Limit texts
 * given a number. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t k04_d[6] EXT_BSS __attribute__((used));
EXT static void k04_retag(uint8_t *page){u3x_k04_retag(page,(uint32_t*)k04_d);}   /* v7.213 C++ (G38) */
EXT static int k_time_source(uintptr_t base,int32_t *event,ProfileState *s){return u3x_k_time_source(base,event,s,(uint32_t*)k04_d);}   /* v7.213 C++ (G38) */
EXT static int k04_blank(uintptr_t base,uint8_t *o){return u3x_k04_blank(base,o);}   /* v7.213 C++ (S03) */
/* ===== w009: the story heroes in the co-op adventures =====
 * Switch U3MP_COOP_HERO119=0 -> byte rw2+0x405f bit 7 = eb[3] bit 31.
 * Each co-op adventure (net game type 11) names three heroes, one per player: pointer at +0x70 of its entry in 0x3b9a067d,
 * three looks of 0x28 bytes (byte 0 kind of character, byte 1 character, then parts and tints). The game gives every player a
 * number 0 to 2 (+0x42c) in the order of the player table and puts that look at +0x620 (0x727440).
 * Kind 248 makes sure that this look is really used (r = the argument):
 *  - r odd, the lobby (0x5b69aa, r = rbp | 1 of the caller): the look at [rbp-0x58] becomes the local player's hero; without a
 *    valid number the player's place in the table counts;
 *  - r even, the start in the map (0x7887df, r = the net player): +0x620 becomes the player's hero unless it already is.
 * w09_d: [0] lobby calls, [1] lobby looks set, [2] map calls (type 11), [3] map: already right, [4] map: copied, [5] last
 * {kind of character | number << 8 | net game << 16}, [6] calls outside type 11 or without a look, [7] last look before byte 0
 * | hero's byte 0 << 8 | 0x10000 lobby / 0x20000 map. */
static volatile uint32_t w09_d[8] __attribute__((section(".bss.u3ext.w09"),aligned(16),used));   /* own section, placed after .bss.u3ext: no existing EXT_BSS symbol moves */
/* ===== fixer W w011: the co-op hero descs in PS4 net.bin are byte-reversed in their first word =====
 * PS3 1.19 net.bin desc (0x2c, BE): 03 00 00 00 | ... | ff212916 (tints, u32) | ... ; byte 0 = character type
 * (DC 0xbd3bb3b9: 0 hunter = the custom hero, 2 coop-cutter, 3 drake-french, 4 elena, 5 sullivan, 6 chloe).
 * PS4 net.bin (original CUSA02320 and every overlay) converted the whole desc as u32 words, so the four u8 at +0 became
 * 00 00 00 03: byte 0 reads 0 = "hunter". The native copy 0x7294c1 (0x727440 match setup) puts that raw desc into
 * player +0x620 and the spawn / look want / lobby read byte 0 = hunter, i.e. the custom hero (v6.59 run 1793354950:
 * w09_d[7] = 0x10000 / 0x20000 = type 0, net games 0x84 / 0x81 with the native copy in place).
 * Fix: reverse +0..+3 back in the loaded DC (idempotent: only when bytes 0..2 are 0 and byte 3 is a type), for all
 * type-11 entries, before the match setup copies them (from the lobby stub every lobby frame and from the spawn stub).
 * Tints (+0x14 / +0x1c) and the hash (+0x24) are real u32 and stay as they are. Switch: U3MP_COOP_HERO119=0 (w009's bit). */
static volatile uint32_t w11_d[4] __attribute__((section(".bss.u3ext.w09"),aligned(16),used));   /* [0] descs fixed, [1] lobby desc not ready (native kept), [2] lobby desc ready, [3] last fixed {old word0} */
/* ===== end fixer W w011 (helpers; the calls are in w09_desc / w09_kind) ===== */
/* ===== w010: the emblem editor's page (0x85d761b5) =====
 * (1) Width of the rows (builder stub, x-stub 0x12d00 at 0x5df2a0; no helper code). PS4 gives a slider its full width (340) as
 *     the width of its value, so the page was far too wide. The value now gets its share of it, 0.4 (0.25 or 0.75 for rows
 *     with flag bit 0 or 1). Only for the sliders (vtable 0x1678e30), the only rows with a width of their own (+0x5a).
 * (2) The sliders' track. On PC the black background of a bar does not show, only its fill. So the background is drawn here
 *     first as the menu's own box (type 0x1b, colour 0xff000000) in the same place and size, and the game then draws the fill,
 *     2 pixels further in. On this page only; ec[3] bit 1 (U3MP_BAR_TRACK_ALL=1) does it for every bar in multiplayer.
 * Switch U3MP_EMBLEM_LAYOUT119=0: ec[3] bit 0 (byte rw2+0x445c bit 0), both off (the builder's stub tests the same bit).
 * w10_d (section .bss.u3ext.w09 after w11_d): [0] bars seen, [1] tracks drawn, [2] skipped (page, switch or pointers), [3]
 * last track width | height << 16 (in 1280 x 720 units). */
static volatile uint32_t w10_d[4] __attribute__((section(".bss.u3ext.w09"),aligned(16),used));
EXT static int w03_ok(const void *p);
EXT static void w10_track(uintptr_t base,uint64_t *r){
 u3x_slider_track(base,r);}   /* v7.145 C++ */
/* ===== end fixer W w010 (helper part) ===== */
EXT static int w09_kind(uintptr_t base,ProfileState *s,uint64_t *r){return u3x_hero_kind(base,(void*)s,r,(uint32_t*)w09_d,(uint32_t*)w11_d);}   /* r2 G43 */
/* ===== end fixer W w009 ===== */
/* x029: killed-by card boxes only: the two 0x63d6f0 calls in HudNet 0xc3901d / 0xc391dc (PS3 1.19 f_66d284: colours (0.1,0.04,0,1) and (0.4,0.2,0,0.3)). In the HUD pass the
 * output is sRGB-encoded (h008 / j010), so the brown came out yellow. The menus use the same colours in a pass that does not encode, so this goes by call site, not colour. */
EXT static void k29_card(uintptr_t base,uint64_t *r){
 uintptr_t ret=(uintptr_t)r[10];int inner=ret==base+0xc391e1u||ret==base+0xc397cdu||ret==base+0xc3a0b7u;if(ret!=base+0xc39022u&&!inner)return;
 uint32_t *st=(uint32_t*)r[6];if(!w03_ok(st))return;
 if(inner){const uint8_t *it=(const uint8_t*)r[7];if(!w03_ok(it)||*(const uint32_t*)it!=0x18u)return;st[4]=f_mul(st[4],0x3fe00000u);}   /* x031: panels 1.75x as opaque, darker over bright scenes */
 st[1]=j10_dec(st[1]);st[2]=j10_dec(st[2]);st[3]=j10_dec(st[3]);X.ec[228]++;}
/* ===== v7.57 lg01: lobby character placement guard (see edits_v757_login_log_lobby.py) =====
 * Kind 248 at 0x5b69aa (arg = placement rbp | 1, look desc at rbp-0x58): 1 = hold the placement this frame (the stub gives
 * 0x5b6640 al = 0, its own look-not-ready exit; the MenuScene retries next frame). Held when the character's Init 0xbd53f0
 * would fault: the camera manager of screen 0 (handle 0x1d52b80, the Init's own check at 0xbd5883) is not live, or vt+0x190
 * (0x10baed0, called here on a stand-in object whose vt+0x178 returns the Init's art name) says no draw control (+0x138).
 * The art name is the Init's slot 0 (+0x1b80, 0xbd5d6f..0xbd5e01): character table 0xbd3bb3b9 [desc[0]] +0x28 -> list
 * [desc[2]] (0x38 each, tag 0xf114b39d = none) +8. When that name is empty or hashes to 0, vt+0x178 picks a later slot and
 * nothing is held (lg01_d[3]). */
static volatile uint32_t lg01_d[4] EXT_BSS __attribute__((used));
static const char *lg01_nm EXT_BSS;
static uint64_t lg01_vt[0x180/8+1] EXT_BSS;
static uint8_t lg01_obj[0x140] EXT_BSS;
static const char *lg01_name(void *self){(void)self;return lg01_nm;}   /* stand-in vt+0x178 (0xbdb580's result) */
EXT static const char *lg01_slot0(uintptr_t base,const uint8_t *desc){return u3x_lg01_slot0(base,desc);}   /* v7.213 C++ (S03) */
EXT static int lg01_hold(uintptr_t base,uint64_t *r){
 uintptr_t a=(uintptr_t)r;if(!(a&1u))return 0;
 uint8_t *fp=(uint8_t*)(a&~(uintptr_t)1);if(!stage_ptr_ok(fp))return 0;
 uint8_t *h=(uint8_t*)(base+0x1d52b80u);uint8_t **pp=*(uint8_t***)h;uint32_t id=*(uint32_t*)(h+8);
 if(!(pp&&id&&*pp&&*(uint32_t*)(*pp+0x7c)==id)){lg01_d[0]++;lg01_d[1]++;return 1;}   /* Init: pMgr != NULL */
 if(!((uint8_t(*)(void*,const uint8_t*))(base+0x996a60u))(0,fp-0x58))return 0;   /* look not ready: the stub's own 0x996a60 says so */
 const char *nm=lg01_slot0(base,fp-0x58);
 if(!nm||!nm[0]||!((uint32_t(*)(uint64_t,const char*,uint64_t))*(uintptr_t*)(base+0x1702720u))(0,nm,1)){lg01_d[3]++;return 0;}
 lg01_nm=nm;clear(lg01_obj,sizeof(lg01_obj));lg01_vt[0x178/8]=(uint64_t)(uintptr_t)&lg01_name;*(uint64_t*)lg01_obj=(uint64_t)(uintptr_t)lg01_vt;
 if(((uint32_t(*)(void*))(base+0x10baed0u))(lg01_obj))return 0;                      /* draw control will be made */
 lg01_d[0]++;lg01_d[2]++;return 1;}
/* ===== end v7.57 lg01 ===== */
EXT static int k_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r){
 if(kind==248){w09_kind(base,s,r);return lg01_hold(base,r);}   /* fixer W w009: Co-op Adventure story heroes (0x5b69aa lobby / 0x7887df spawn); v7.57 lg01 hold at 0x5b69aa */
 if(kind==244)return n_kind(base,kind,s,r);   /* fixer L (kind 244) */
 if(kind==246){if(r){k29_card(base,r);h11_card(r);h14_size(r);w10_track(base,r);}return w03_box(base,r);}   /* fixer W w003: 0x63d6f0 entry, PS3 item type 0x2d (tab boxes); fixer H h011: map card fill */
 if(kind==247)return h20_bind(base,r);   /* fixer H h020 (opt-in): UI material binds per pass, diagnostic only */
 if(kind==245)return h09_layout(base,s,r);   /* fixer H h009: 0x640ac0 entry, item types PS4 does not draw (new marker, map image) */
 if(kind>=243)return m04_kind(base,kind,s,r);   /* agent M (kinds 243..255) */
 (void)s;if(!r)return 0;
 if(kind==240){if(!k04_blank(base,(uint8_t*)r[4]))return 0;r[8]=0;k04_d[0]++;return 1;}   /* focusable 0x622ee0: al = 0 */
 if(kind==241){if(!k04_blank(base,(uint8_t*)r[5]))return 0;float *out=(float*)r[4];if((uintptr_t)out<0x10000u||((uintptr_t)out&3))return 0;
  out[0]=0.0f;out[1]=0.0f;r[8]=r[4];k04_d[1]++;return 1;}                                          /* measure 0x5df5f0: 0 x 0 */
 if(kind==242){if(!k04_blank(base,(uint8_t*)r[4]))return 0;k04_d[2]++;return 1;}                   /* draw 0x5e2ae0: nothing */
 return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent K k001 ===== */
/* ===== end agent K region ===== */
/* ===== agent M region (kinds 243..255, x-stub slots 0x17480..0x17780, switch byte rw2+0x4059 bits 2..7 = eb[2] 0x400..0x8000) ===== */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t m02_d[8] EXT_BSS __attribute__((used));
/* ===== agent M m002 (2): Online lobby > Community > Cinema and Leaderboards (user request) =====
 * PAGE_MENU_COMMUNITY 0xdb53e8ff has the same 6 widgets in PS3 1.19's menu.bin and PS4's: BUTTON_MULTIPLAYER_CINEMA 0xb85cb12a,
 * BUTTON_LEADERBOARD 0xfb59d351, BUTTON_TUTORIAL / BUTTON_UNCHARTEDTV / BUTTON_YOUTUBE (hidden by a011, user decision) and the
 * profile box. The two buttons have no target page: their clicks reach the catch-all (PS4 0x672450 = helper catch_all, kind 12).
 * PS3 1.19 catch-all f_2902e8: 0xb85cb12a -> 0x291008 (the cinema entry, ported as cinema() and used by the LAN lobby row),
 * 0xfb59d351 -> 0x2910d0: f_26dd50(menu, 0x8236d02a PAGE_MENU_LEADERBOARD, 0, 0). catch_all had neither case, so both did nothing.
 * The leaderboard page (LIST_LEADERBOARD, a013) queries the community server; with none (offline mode, b044), the a013 port
 * raised PS3's net error for the failed "my rank" get. Offline the query is now answered locally (m02_lb_local): one row, the
 * active profile (own NpId = LAN profile name) with rank 1, the board's score from its record (0x514 rec+0x1c54, 0x515 +0x1f38,
 * 0x516 +0x1f34, 0x517 +0x1f2c, as the a013 post-match submits) and the a013 submit blob; page > 0 is empty.
 * Switches U3MP_COMMUNITY119=0 (bit3), U3MP_LB_LOCAL=0 (bit4). Diagnostics m02_d: [0] cinema clicks, [1] leaderboard clicks,
 * [2] local answers, [3] last board. */
EXT static int m02_catch(uintptr_t base,ProfileState *s,uint32_t id){return u3x_m02_catch(base,s,id);}   /* v7.213 C++ (S01) */
__attribute__((visibility("hidden"))) int u3x_lb_local(uintptr_t base,void *s,uint8_t *m,uint32_t board,int32_t req,int backend,uint32_t *diag);
EXT static int m02_lb_local(uintptr_t base,ProfileState *s,uint8_t *m,uint32_t board,int32_t req){   /* r2 G29 */
 return u3x_lb_local(base,s,m,board,req,ona_get()->lb_get!=ona_stub_lb_get,(uint32_t*)m02_d);}
#pragma clang section text="" rodata=""
/* ===== end agent M m002 ===== */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* ===== m003: Find Game without a server, for tests (the owner's wish; U3MP_MM_SPOOF) =====
 * Without a community server (offline mode, b044) Find Game shows a message that the online service cannot be reached. With
 * this switch it shows the real pages, and only the found players are made up. All of that is in this block:
 *  1. Find Game opens the playlists (0x0b7714b5) in net mode 1 (0x17d603c).
 *  2. "Start" shows "Starting in [A]..." (0x73a73dd8) for 2 s and opens the matchmaking page (0xe35f0f1a).
 *  3. m03_tick writes what that page reads: the state at 0x17d5c98 (1 searching, 2 "Voting starts in [A]...", 5 "Waiting for
 *     players...", 6 "GAME STARTING IN [A]...") and its end time at 0x17d5c84 (net clock, 300 a second), the search text's
 *     number at 0x17d79e8 and 0x17d5c70 (1 = "Searching for players..."). m03_players fills the list: this profile, then
 *     "Player 2" and so on, one every 1.2 s, shown 0.6 s as "Found Player", up to the playlist's limit (entry +0x1c, at most
 *     10).
 *  4. At the end of the countdown (U3MP_MM_SPOOF_START) a LAN match starts as from Custom Game, with a net game of the
 *     playlist picked by its weights (entry +0x30). With U3MP_MM_SPOOF_START=0 the page stays at "Waiting for players...".
 *  Circle goes back and ends it (state 0, net state 3).
 *  Only in offline mode (onb_mode 2). On the page the tab bar and the tips stay empty: their settings exist only online.
 * Switches: U3MP_MM_SPOOF=0 (bit 5): the message again; U3MP_MM_SPOOF_START=0 (bit 6): no match at the end.
 * Diagnostics m03_d: [0] Start presses, [1] runs, [2] step, [3] players found, [4] cancelled, [5] matches started,
 * [6] picked net game, [7] list asks. */
#define M03_ON() (!(X.eb[2]&0x2000u))
typedef struct { uint32_t armed,run,t0,phase,found,max,sel,tphase; uint8_t *pl; } M03;
static M03 m03 EXT_BSS;
static volatile uint32_t m03_d[8] EXT_BSS __attribute__((used));
/* agent L n002 (fixer L, v6.31 report "the spoof does not work"): see NOTES n002. Switch byte rw2+0x405e bit1 U3MP_MM_N002=0:
 * no Profile-only clamp and no dialog-yes back-out (the arming fix stays: it is a plain bug fix).
 * n02_d: [0] ticks with the "Starting in" popup up, [1] disarms (popup closed without the matchmaking page), [2] last net state
 * 0x1b68810 seen by the tick, [3] last stack-top page, [4] dialog-yes back-outs, [5] stops on a net-state change (count << 16 |
 * the state), [6] LIST_MATCHMAKING clamps to the Profile row, [7] last status net+0x40. */
#define N02_ON() (!(X.eb[3]&0x20000u))
static volatile uint32_t n02_d[8] EXT_BSS __attribute__((used));
static uint32_t n02_gone EXT_BSS,n02_tarm EXT_BSS;
EXT static int m03_spoof_find(void){return M03_ON();}
EXT static uint32_t m03_now(uintptr_t base){return *(uint32_t*)(base+0x17b4a90u+0x114);}   /* engine clock, 300/s */
#define M03_NET(b) ((uint8_t*)((b)+0x17d5c58u))
EXT static void m03_stop(uintptr_t base,int cancel){
 uint8_t *n=M03_NET(base);*(int32_t*)(n+0x40)=0;n[0x18]=0;
 if(m03.run&&!(X.eb[3]&0x10000u)){*(uint8_t*)(base+0x17d7760u)=0;*(uint8_t*)(base+0x17d7761u)=0;*(uint8_t*)(base+0x17d7784u)=0;}   /* m005: vote closed */
 if(cancel){*(uint32_t*)(base+0x1b68810u)=0;   /* v7.56: idle, not 3 */*(uint32_t*)(base+0x1b68814u)=*(uint32_t*)(base+0x17b4ba4u);   /* n002: state 3 with a fresh clock (0x6a5fa0's 10 s state-3 timeout sets the net error flag and backs a page) */
  *(uint8_t*)(base+0x16e7171u)=0;*(uint8_t*)(base+0x16e7172u)=0;m03_d[4]++;}
 m03.run=0;m03.armed=0;m03.phase=0;}
EXT static int m03_startmatch(uintptr_t base,ProfileState *s){return u3x_m03_startmatch(base,s);}   /* v7.213 C++ (G36) */
EXT static int onb_startmatch(uintptr_t base,ProfileState *s){return u3x_onb_startmatch(base,s);}   /* v7.213 C++ (G36) */
/* the playlist's net game, by weight (entry +0x30 -> {u32 n, u32 0, ptr} of {u32 net game id, u32 weight}) */
EXT static int32_t m03_pick(uintptr_t base,ProfileState *s){
 uint8_t *ng=sym_table(s,0x3b9a067du);if(!ng||!m03.pl)return -1;
 uint8_t *lst=*(uint8_t**)(m03.pl+0x30);if(!lst)return -1;uint32_t n=*(uint32_t*)lst;uint32_t *a=*(uint32_t**)(lst+8);if(!a||!n||n>64)return -1;
 uint32_t tot=0;for(uint32_t i=0;i<n;i++)tot+=a[i*2+1];
 uint32_t r=tot?(m03_now(base)*2654435761u>>8)%tot:0,pick=a[0];
 for(uint32_t i=0;i<n;i++){if(r<a[i*2+1]){pick=a[i*2];break;}r-=a[i*2+1];}
 int32_t cnt=*(int32_t*)ng;uint8_t *rec=*(uint8_t**)(ng+8);if(!rec)return -1;
 for(int32_t i=0;i<cnt;i++)if(*(uint32_t*)(rec+(size_t)i*0xd0)==pick)return i;
 return -1;}
/* m005 (agent M, byte rw2+0x405e bit0 U3MP_MM_FILL119=0 -> the m003 flow above): the PS3 1.19 sequence of the user's shots
 * (ps3-mm-searching / -voting-starts / -vote), with the slots filled as PS3's f_352e58 table shows them:
 *  - "Searching for Close Game" (status 1, net +0x18 = 0, search phase 0x17d79e8 = 2, after 2 s of "Optimal Game"): row 0 is this
 *    profile, then one "Finding Player..." slot becomes "Found Player" (kind 1, with its connection bars) every 1.2 s;
 *  - when every slot is found (the playlist's PS3 player count, entry +0x1c): all rows get names and rank badges, status 2
 *    "Voting Starts in [A]..." for 15 s;
 *  - the vote (V = 0x17d7760: [0] = 1 open, [1] = 0, +4 = 2 candidates, +8 / +0xc = two of the playlist's net games on different
 *    maps, +0x10 / +0x14 = the votes; W[0] = 0x17d7784 = 1): status 3 "Voting ends in [A]..." for 10 s; one fake vote a second.
 *    LIST_MATCHMAKING hides itself for status 3 / 4 (PS4 0x76ea70), so the VOTE panel takes the left side, as on PS3;
 *  - V[1] = 1 (closed), status 6 "GAME STARTING IN [A]..." for 5 s, then the winning net game starts as before. */
#define M05_FILL() (M03_ON()&&!(X.eb[3]&0x10000u))
static uint32_t m05_vt EXT_BSS;   /* last fake vote time */
EXT static int32_t m05_cand(uintptr_t base,ProfileState *s,int32_t not_map){   /* a playlist net game (by weight), map != not_map */
 uint8_t *ng=sym_table(s,0x3b9a067du);if(!ng||!m03.pl)return -1;
 uint8_t *lst=*(uint8_t**)(m03.pl+0x30);if(!lst)return -1;uint32_t n=*(uint32_t*)lst;uint32_t *a=*(uint32_t**)(lst+8);if(!a||!n||n>64)return -1;
 int32_t cnt=*(int32_t*)ng;uint8_t *rec=*(uint8_t**)(ng+8);if(!rec)return -1;
 uint32_t r=m03_now(base)*2654435761u>>7;
 for(uint32_t t=0;t<n;t++){uint32_t k=(r+t)%n;
  for(int32_t i=0;i<cnt;i++)if(*(uint32_t*)(rec+(size_t)i*0xd0)==a[k*2]){
   if(not_map!=-1&&*(int32_t*)(rec+(size_t)i*0xd0+4)==not_map)break;
   if(!u3x_cg_vote_ok(base,i))break;   /* v7.253 cg R5: never offered when the room lacks its content */
   return i;}
  }
 return -1;}
/* the matchmaking-page natives that look up the tab config DC 0xf1514340 (it has the page only for LAN byte 0): during the spoof
 * in the online lobby they run with the LAN byte cleared, as on PS3 online. Retagged at menu load: LIST_MATCHMAKING 0xa01a2a26
 * (0xc5 -> 0x76ea70), MATCHMAKING_TIPS 0xcad0ae76 (0x52 -> 0x75d480), LIST_MATCHMAKING_VOTE_DIFF 0x30a4b8f3 (0x51 -> 0x75c8a0);
 * LIST_MATCHMAKING_VOTE (b017's mmv_source, which reads the tab through fr_tab) is wrapped the same way. */
EXT static void m05_retag(uint8_t *page){
 if(!M03_ON()||*(uint32_t*)(page+8)!=0xe35f0f1au)return;
 uint8_t *c=*(uint8_t**)(page+0x48);if(!c)return;uint32_t n=*(uint32_t*)c;uint8_t *it=*(uint8_t**)(c+8);if(!it||n>64)return;
 for(uint32_t j=0;j<n;j++){uint8_t *w=it+(size_t)j*0x68;uint32_t id=*(uint32_t*)(w+8),en=*(uint32_t*)(w+0x34);
  if(*(uint32_t*)(w+0x30)!=21||*(uint32_t*)(w+0x40)!=0)continue;
  if((id==0xa01a2a26u&&en==0xc5)||(id==0xcad0ae76u&&en==0x52)||(id==0x30a4b8f3u&&en==0x51)){*(uint32_t*)(w+0x34)=0xcf;*(uint32_t*)(w+0x40)=0x4d4d0000u|en;}}}
EXT static int m05_source(uintptr_t base,int32_t *event,ProfileState *s){
 uint8_t *src=*(uint8_t**)((uint8_t*)event+0x98);if(!src)return 0;uint32_t tg=*(uint32_t*)(src+0x1c);
 uintptr_t fn=tg==0x4d4d00c5u?0x76ea70u:tg==0x4d4d0052u?0x75d480u:tg==0x4d4d0051u?0x75c8a0u:0;
 if(!fn&&tg!=0x4c414e50u)return 0;
 if(native_gate_closed(base,event))return 1;
 uint8_t *lan=(uint8_t*)(base+0x17d5c60u),keep=*lan;
 if(keep&&m03.run&&onb_rows_online()&&M05_FILL())*lan=0;
 if(tg==0x4d4d00c5u)u3x_m05_row(base,event,0);   /* v7.258: LIST_MATCHMAKING op 10 remembered */
 if(fn)((void(*)(int32_t*))(base+fn))(event);else mmv_source(base,event,s);
 if(tg==0x4d4d00c5u&&event[0]==6&&event[1]>0&&m03.run&&N02_ON()){event[1]=0;n02_d[6]++;}   /* n002: PS3's left panel minus Tournament = Profile only (PS4 rows: Profile, Tips, Paid Boosters) */
 if(tg==0x4d4d00c5u)u3x_m05_row(base,event,1);   /* v7.258: the highlighted row kept across rebuilds */
 *lan=keep;return 1;}
/* fixer L n005: defined in the n005 block at the end of the file (its diagnostics array must come after n04_d) */
EXT static int n05_backout(uintptr_t base);
EXT static uint32_t n05_top_raw(uintptr_t base);
EXT static void n05_note(int k,uint32_t v);
EXT static void m03_tick(uintptr_t base,ProfileState *s){u3x_m03_tick(base,s);}   /* v7.213 C++ (S01) */
/* LIST_PLAYERS while matchmaking (PS3 1.19 f_352e58 ops 1, 2, 4, 5, 6, 10, 20) */
EXT static int m03_players(uintptr_t base,int32_t *event,ProfileState *s,const char *selfname){
 return u3x_m03_players(base,event,s,selfname);}   /* v7.143 C++ */
/* ===== sw03 (scratch/session-wire): the real matchmaking driver and players list (online backend, onb_mode 1) =====
 * PS3 1.19: the "Starting in" popup's ok (0x66ed20) sets net state 20 and shows PAGE_MULTIPLAYER_MATCHMAKING; the search f_2bc124
 * (= PS4 0x6a6690, named callback 0x3ff2b9cf) then runs from the page flow: net +0x18 = 0, +0x40 = 0, Leave, Search (309 with the
 * session pool), ShowPage 0xe8d59d98, state 6. The result choice (0x5cc5c2b2 = 0x6a6830, event +4 = index) copies results[i]
 * (session +0x220 + 0x38 i) to net +0x78.. (room first) and sets state 0x13; the join handler 0x6a6900 (0xb / 0xf) calls Join with
 * net +0x78; the create handler 0x6a5fa0 (0x11 / 3 / 0x28) hosts. On the PC no page flow fires the named callbacks (v7.48: state 20
 * forever), as none ran the other states before mm_start_tick synthesised their events; this is the same for the search. The UI is
 * PS4's own: status source 0x75c190 (net +0x40 1 = searching, phase index 0x17d79e8 while net +0x18 = 0, "Searching for
 * players..." with +0x18 = 1), LIST_PLAYERS answered below with the match session's members (305 / 306 / 308 via onb_msg_in).
 * onm_d: [0] arms, [1] searches sent, [2] phase, [3] rooms in the 310, [4] joins, [5] hosts, [6] stops, [7] last net state. */
typedef struct { uint32_t armed,run,phase,tarm,tphase,sel,max,nres,min,resch,inroom,merging,wd; } Onm;
static Onm onm EXT_BSS;static volatile uint32_t onm_d[8] EXT_BSS __attribute__((used));
EXT static void onm_arm(uintptr_t base){onm.armed=1;onm.run=0;onm.phase=0;onm.tarm=m03_now(base);onm_d[0]++;}
static const char mm_t_pfx[]="matchmaking: ";   /* v7.79 rf14 */
EXT static void mm_log(const char *a,int32_t v,const char *b){char t[120];int n=0;for(const char *p=mm_t_pfx;*p;)t[n++]=*p++;for(const char *p=a;p&&*p&&n<110;)t[n++]=*p++;t[n]=0;so_note(t,0,v,b);}
EXT static void onm_state(uintptr_t base,uint32_t st){u3x_net_state_set(base,st);}   /* r2 S09 C++ */
EXT static void onm_watch(uintptr_t base,ProfileState *s){   /* S01: the own first part of the old onm_tick (spec 4.8 step 2), unchanged */
 fl_state=s;lnb_follow_tick(0,base,s);   /* v7.87 rf21: the party follows the host online too */
 __atomic_store_n(&hb_mm,onm.run?1u:0u,__ATOMIC_RELEASE);   /* v7.80 rf15: the heartbeat's state */
 if(cg_t0){   /* v7.82 rf17: watch a Custom Game start for two minutes */
  static uint32_t l_ns EXT_BSS,l_lv EXT_BSS,l_ab EXT_BSS,l_room EXT_BSS,l_mem EXT_BSS,armed EXT_BSS;
  uint32_t now=m03_now(base);uint8_t *ms=LNB_SESS_MATCH(base);
  uint32_t ns=*(uint32_t*)(base+0x1b68810u),lv=(uint32_t)((int(*)(uintptr_t,int))(base+0x10ee0e0u))(base+0x1afcf10u,1)&255u,ab=*(uint8_t*)(base+0x16e7170u);
  uint32_t room=*(uint64_t*)(ms+0x18)!=0,mem=0;for(int i=0;i<10;i++)if(lnb_member(ms,i)[0x25])mem++;
  if(!armed){armed=1;l_ns=ns+1;l_lv=lv+1;l_ab=ab+1;l_room=room+1;l_mem=mem+1;}
  static const char t_ns[]="net state ",t_lv[]="level load flag ",t_ab[]="abort flag ",t_rm[]="match room ",t_mb[]="match room members ",t_end[]="watch ended";
  if(ns!=l_ns){l_ns=ns;cg_log(t_ns,(int32_t)ns);}
  if(lv!=l_lv){l_lv=lv;cg_log(t_lv,(int32_t)lv);}
  if(ab!=l_ab){l_ab=ab;cg_log(t_ab,(int32_t)ab);}
  if(room!=l_room){l_room=room;cg_log(t_rm,(int32_t)room);}
  if(mem!=l_mem){l_mem=mem;cg_log(t_mb,(int32_t)mem);}
  if(now-cg_t0>120u*300u){cg_log(t_end,-1);cg_t0=0;armed=0;}}
 {uint32_t ns=*(uint32_t*)(base+0x1b68810u);uint8_t *ms=LNB_SESS_MATCH(base);   /* v7.84 rf19 */
  if(ns==0x30&&*(uint64_t*)(ms+0x18)){int mhost=*(uint32_t*)(ms+0x12e4)==*(uint32_t*)(ms+0x12e8);   /* v7.85: host only, 0x30 only (x017) */
   uint8_t *mg=(uint8_t*)(base+0x17cb060u);uint32_t rem=0,nr=0;
   for(int i=0;i<10;i++){uint8_t *np=mg+0x390+(size_t)i*0x9c0;if(!np[0xe1]||np==*(uint8_t**)(mg+0x370)||np==*(uint8_t**)(mg+0x378))continue;rem++;if(!np[0x5ee]||!np[0x365])nr++;}
   if(mhost)lnb_np_ready(base);
   if(ns==0x30){static uint32_t lw EXT_BSS;uint8_t *lp=*(uint8_t**)(mg+0x380);
    uint32_t w=1u|nr<<1|rem<<8|(uint32_t)(*(uint8_t*)(base+0x17c3868u)!=0)<<16|(uint32_t)(lp&&lp[0x5e4])<<17|(uint32_t)(ms[0x1338]!=0)<<18;
    if(w!=lw){lw=w;static const char t_w[]="at 0x30: remote players not ready / total / 0x17c3868 / local +0x5e4 / start-load flag, packed ";cg_log(t_w,(int32_t)w);}}}}
}
EXT static void onm_tick(uintptr_t base,ProfileState *s){u3x_onm_tick(base,s);}   /* v7.213 C++ (S01) */
EXT static int onm_players(uintptr_t base,int32_t *event,ProfileState *s,const char *selfname){return u3x_onm_players(base,event,s,selfname);}   /* v7.213 C++ (G36) */
/* ===== end sw03 ===== */
#pragma clang section text="" rodata=""
/* ===== end agent M m003 ===== */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* ===== h005: the picture of a playlist on the Find Game page =====
 * PS4's playlist list answers its picture box (0x2138a9b2) with a type (0x26) that its menus draw as something else, so the
 * box stayed empty. After the game's own answer this puts the picture itself there: type 2 with the texture whose name is at
 * +0x10 of the playlist's entry (net-playlists/deathmatch, plunder ...; the import brings them), or the spinner (type 0x10)
 * while it is loading.
 * Switch U3MP_PLAYLIST_IMG119=0 -> ExtState.ec[1] bit 4. Diagnostics ec[210] pictures answered, ec[211] spinners (texture not
 * loaded), ec[212] last name hash (h*31+c). */
EXT static void h05_playlist_img(uintptr_t base,int32_t *ev,ProfileState *s){
 if((X.ec[1]&0x10u)||ev[0]!=4||(uint32_t)ev[0x14]!=0x2138a9b2u||ev[2]!=0x26)return;
 uint8_t *e=((uint8_t*(*)(uint64_t,int32_t))(base+0x73f990u))(0,ev[1]);
 const char *name=e?*(const char**)(e+0x10):0;
 void *(*vtex)(uintptr_t,const char*)=(void*(*)(uintptr_t,const char*))s->natives[NATIVE_VTEX_FIND];
 void *t=(vtex&&name)?vtex(base+0x1b31128u,name):0;
 if(name){uint32_t h=0;for(const char *q=name;*q&&q<name+64;q++)h=h*31+(uint8_t)*q;X.ec[212]=h;}
 u3x_image_answer(ev,t);X.ec[t?210:211]++;}   /* v7.135 C++ */
/* ===== end fixer H h005 ===== */
/* ===== m004: the lists of game types (Find Game and Custom Game) =====
 * (1) Find Game was empty: PS4 lists only playlists whose content pack is installed, and the base pack 1 is never marked as
 *     installed on PS4. m04_tick marks it (0x17c3a40[1]). The list also hides co-op or versus while the LAN byte 0x17d5c60 is
 *     set. Online all of them are shown, so m04_source (tag 0x4d4d0024) asks the game's list with that byte cleared while the
 *     online lobby is up.
 * (2) Custom Game > Game Type. PS4's own list (0x7503c0) follows older rules; m04_refresh (kind 243) replaces it:
 *       - the game types in the order of the net games, each once, never type 16;
 *       - on LAN only co-op types (8, 11, 17) or only versus types, as picked, and never type 10 (Elimination is online only);
 *       - online every type;
 *       - at most 11 types, each with at most 48 maps (maps with +0x94 set are left out) and 8 variations per map. PS4's own
 *         table 0x17d7b30 is too small for that (10 types, 32 maps), so it lives in the helper: rw2+0x13c000, 0x488 bytes per
 *         type (since v7.286). The builder points PS4's code there and changes its distances;
 *       - a net game's number needs 16 bits (v7.100): the low byte stays in PS4's place (map +9 + i), the high byte is in
 *         M04_HI. The kinds 256 to 260 replace every place where PS4 reads those bytes.
 *     Type 10 is moved to right after 19, because the import adds Elimination at the end of the file. Order online: TDM, FFA,
 *     Team Objective, 3TDM, Plunder, Classic, Elimination, Co-op Arena, Co-op Hunter Arena, Co-op Adventure, Co-op Shade
 *     Survival; on LAN: the first six, and Hunter. Their names are in 0xf985c7b6.
 * Switch U3MP_GAMETYPES119=0 (byte rw2+0x4059 bit 7): none of it (the builder leaves the stub and the patches out).
 * Diagnostics m04_d: [0] refreshes, [1] game types, [2] maps, [3] playlist asks with the LAN byte cleared, [4] widgets
 * retagged, [5] net games from number 256 on in the last refresh, [6] variations picked (kind 257), [7] variation rows named
 * (kind 258). */
#define M04_ON() (!(X.eb[2]&0x8000u))
#define M04_NMH ((uint8_t*)&X+0x13c000u)   /* v7.286: 8 + 11 type slots of 0x488 bytes = 0x31e0, room to the D segment 0x140000 */
#define M04_HI ((uint8_t*)&X+0xed000u)   /* v7.286: u8 [11][48][8] high bytes of the record indices (0x1080, in m004's old 0x3000) */
#define M04_SLOT 0x488u   /* game type slot: 8 + 48 maps of 0x18 bytes */
static volatile uint32_t m04_d[8] EXT_BSS __attribute__((used));
EXT static uint8_t *m04_nmh(uintptr_t base){return M04_ON()?M04_NMH:(uint8_t*)(base+0x17d7b30u);}
EXT static int m04_lan(uintptr_t base){return *(uint8_t*)(base+0x17d5c60u)&&!onb_rows_online();}
EXT static void m04_tick(uintptr_t base){if(M04_ON())*(uint8_t*)(base+0x17c3a40u+1)=1;}   /* pack 1 = base multiplayer content */
EXT static void m04_retag(uint8_t *page){
 if(!M04_ON()||*(uint32_t*)(page+8)!=0x0b7714b5u)return;
 uint8_t *col=*(uint8_t**)(page+0x48);if(!col)return;uint32_t n=*(uint32_t*)col;uint8_t *items=*(uint8_t**)(col+8);if(!items||n>64)return;
 for(uint32_t j=0;j<n;j++){uint8_t *it=items+j*0x68;
  if(*(uint32_t*)(it+8)==0x70e80076u&&*(uint32_t*)(it+0x30)==21&&*(uint32_t*)(it+0x34)==0x24){*(uint32_t*)(it+0x34)=0xcf;*(uint32_t*)(it+0x40)=0x4d4d0024u;m04_d[4]++;}}}
EXT static int m04_source(uintptr_t base,int32_t *event,ProfileState *s){
 (void)s;uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source||*(uint32_t*)(source+0x1c)!=0x4d4d0024u)return 0;
 if(native_gate_closed(base,event))return 1;
 uint8_t *lan=(uint8_t*)(base+0x17d5c60u),keep=*lan;
 if(keep&&onb_rows_online()){*lan=0;m04_d[3]++;}
 ((void(*)(int32_t*))(base+0x752630u))(event);
 h05_playlist_img(base,event,s);   /* fixer H h005: the playlist picture as PS4 draws images (type 2 + vtex), LAN byte still as the native saw it */
 *lan=keep;return 1;}
EXT static void m04_info(ProfileState *s,uint8_t *info,uint32_t type,uint8_t *rec,int32_t n,uint8_t *hi){   /* f_35593c + f_355808 */
 u3x_m04_info(s,info,type,rec,n,hi);}   /* v7.182 C++ */
EXT static void m04_refresh(uintptr_t base,ProfileState *s){   /* f_355ae0 */
 u3x_m04_refresh(base,s);}   /* v7.182 C++ */
/* v7.100: the u16 record index of slot i of map j of game type k (t = the NetMenuHost table) and the PS4 readers that
 * used the u8 one, in C (edits_v7100_u16_records.py). Off (M04_ON() clear, or another table): the low byte only, as PS4. */
EXT static int32_t m04_rec(uint8_t *t,uint32_t k,uint32_t j,uint32_t i){
 return u3x_m04_rec(t,k,j,i);}   /* v7.182 C++ */
EXT static uint32_t m04_cur_type(uint8_t *t,uint8_t *ng,int32_t cur){   /* game type slot of net game cur, else 0 */
 return u3x_m04_cur_type(t,ng,cur);}   /* v7.182 C++ */
EXT static uint32_t m04_cur_map(uint8_t *t,uint32_t k,int32_t cur){   /* 0x7508f0: map slot of type k listing cur, else 0 */
 return u3x_m04_cur_map(t,k,cur);}   /* v7.182 C++ */
EXT static void m04_select_var(uintptr_t base,ProfileState *s,int32_t v){   /* 0x750db0 */
 u3x_m04_select_var(base,s,v);}   /* v7.182 C++ */
EXT static uint32_t m04_var_value(uintptr_t base,int solo){   /* 0x753a36..0x753abd (PS3 f_32aa20): row of the selected net game */
 return u3x_m04_var_value(base,solo);}   /* v7.182 C++ */
EXT static int m04_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r){
 if(kind==243){if(!M04_ON())return 0;m04_refresh(base,s);return 1;}   /* value stub 0x7503c0: skip the 1.10 Refresh */
 if(!r)return 0;
 if(kind==256){if(!M04_ON()||(uint8_t*)r[4]!=M04_NMH)return 0;   /* 0x7508f0 entry: rax = selected map slot */
  int32_t cur=*(int16_t*)(base+0x17cb060u+0x661c);r[8]=m04_cur_map(M04_NMH,m04_cur_type(M04_NMH,sym_table(s,0x3b9a067du),cur),cur);return 1;}
 if(kind==257){if(!M04_ON()||(uint8_t*)r[4]!=M04_NMH)return 0;m04_select_var(base,s,(int32_t)r[5]);return 1;}   /* 0x750db0 entry */
 if(kind==258){   /* 0x7539aa (mid-function, always 0): rcx = table + k*M04_SLOT, rsi = 3*j, rax = row -> rax = record index */
  uint8_t *T=(uint8_t*)r[7];uint64_t j3=r[5];int64_t row=(int64_t)r[8];uint32_t v=T[j3*8+0x19+row];
  uint64_t o=(uint64_t)(T-M04_NMH);
  if(M04_ON()&&T>=M04_NMH&&o%M04_SLOT==0&&o/M04_SLOT<11&&j3%3==0&&j3/3<48&&row>=0&&row<8)v=(uint32_t)m04_rec(M04_NMH,(uint32_t)(o/M04_SLOT),(uint32_t)(j3/3),(uint32_t)row);
  r[8]=v;m04_d[7]++;return 0;}
 if(kind==259||kind==260){r[4]=m04_var_value(base,kind==260);return 0;}   /* 0x753a36 (mid-function): rdi -> ebx */
 return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent M m004 ===== */
/* ===== end agent M region ===== */
/* ===== l001: everything is unlocked from rank 1; LAN profiles have the highest rank with the co-op star and the ND paw =====
 * Switch byte rw2+0x405a (= ExtState eb[2] bits 16..23). All parts are on by default; a set bit turns its part off.
 *  bit 16 U3MP_UNLOCK_ALL=0       every condition of the unlock manager (0x7bb5b0) passes, answered by the builder's stub at
 *         slot 0x17280, and every item is owned: l01_tick sets the game's own "Give all Store Items" byte 0x17b2a94 every
 *         frame. So nothing has a price or is hidden, nothing is bought, no cash is spent, and boosters and kickbacks have
 *         their highest level. The places that look for new items (return address in 0x7bd0b0..0x7bde8f) get 0, so there is no
 *         "!" on everything (bit 21 U3MP_UNLOCK_NEW=1: they get 1 too). U3MP_UNLOCK_STORE (s010) sets the same byte; for PS3's
 *         way of unlocking by rank and cash both switches must be 0.
 *  bit 17 U3MP_MAX_RANK=0         each LAN profile gets, when it is loaded, Legacy 5 (record +0x1618; 3 with U3MP_LEGACY119=0)
 *         and the XP of level 75 (+0x4fc, +0x500, from the table 0xc85e199d), so every page shows rank 75.
 *  bit 18 U3MP_COOP_STAR=0        all five co-op adventures count as finished (+0x1624 |= 0x1f), which gives the star.
 *  bit 19 U3MP_ND_PAW=0           record +0x1f1c = 1 gives the paw. PS4 does not use that field.
 *  bit 22 U3MP_MAX_RANK_ONLINE=1  bits 17 to 19 also for the profile that Play Online loads. By default only LAN Party
 *         (0x17d5c60 is not 0 when the profile loads), so the real rank stays online.
 *  bit 20 U3MP_BADGE_LAYERS=0     the rank badge in the menus is drawn in layers: prestige-back-<legacy> behind it (Legacy 1
 *         to 5), the badge, the star (0x0242a063) in the lower right quarter and ranks/ndpaw-icon in the lower left one.
 *         rank_icon_as_texture marks its answer ('B10L' at +0x10, the rank value at +0x14), and kind 230 at 0x64228e (slot
 *         0x17280+0x40) draws the layers.
 * Saved files: the format is the same. mp_publish writes the profile's own values of the five fields (its own XP plus what was
 * earned since the load), so with l001 off the real rank is back. Diagnostics: l01_d. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define L01_ON(bit) (!(X.eb[2]&(1u<<(bit))))
#define L01_MAGIC 0x4c303142u
static volatile uint32_t l01_d[16] EXT_BSS __attribute__((used));static uint32_t l01_q[4] EXT_BSS,l01_t[16] EXT_BSS;
/* [0] store-bool raises [1] profiles applied [2] XP set [3] XP table missing [4] saves with own values [5] badges tagged
 * [6] tagged draws [7] back layers [8] stars [9] paws [10] star icon index+1 [11] vtex misses [12] last rank value tagged
 * [13] star layout empty [14] original legacy | level-XP flags [15] last slot */
static struct { uint32_t valid,slot,what,xp4,xp5,leg,coop,paw,inj4,inj5; } l01_o EXT_BSS;
static void *l01_back[6] EXT_BSS;
static void *l01_pawtex EXT_BSS;
static int32_t l01_star1 EXT_BSS;   /* UI texture index + 1 of the co-op star, 0 = not found */
static int l01_rank(ProfileState *s,uint8_t *r);
EXT static void l01_tick(uintptr_t base,ProfileState *s){
 if(L01_ON(16)){uint8_t *f=(uint8_t*)(base+0x17b2a94u);if(!*f){*f=1;l01_d[0]++;}}
 /* the XP table (net.bin DC 0xc85e199d) was not there at load: try again while the same profile stays loaded */
 if(l01_o.valid&&!(l01_o.what&1)&&L01_ON(17)&&*(uint8_t*)(base+0x17d5c61)){
  uint8_t *obj=mp_obj(base,0);
  if(obj&&*(uint32_t*)(obj+MP_LOAD_STATE)==3&&mp_probe(s)->bound_slot==l01_o.slot)l01_rank(s,obj+MP_LIVE);}}
/* max legacy / level-75 XP into the live record (part of l01_apply) */
EXT static int l01_rank(ProfileState *s,uint8_t *r){
 uint8_t *t=sym_table(s,0xc85e199du);int32_t n=t?*(int32_t*)(t+0x68):0;
 if(!t||n<=0||!*(int32_t**)(t+0x70)){l01_d[3]++;return 0;}
 int32_t idx=n-1>74?74:n-1,leg=LG_OFF?3:5,xp=lg_thresh(s,idx,leg);
 *(int32_t*)(r+0x1618)=leg;
 if(*(int32_t*)(r+0x4fc)<xp)*(int32_t*)(r+0x4fc)=xp;
 if(*(int32_t*)(r+0x500)<xp)*(int32_t*)(r+0x500)=xp;
 l01_o.inj4=*(uint32_t*)(r+0x4fc);l01_o.inj5=*(uint32_t*)(r+0x500);l01_o.what|=1;l01_d[2]=(uint32_t)xp;return 1;}
EXT static void l01_apply(uintptr_t base,ProfileState *s,uint8_t *obj,uint32_t slot){
 l01_o.valid=0;if(!obj||obj!=mp_obj(base,0))return;
 if(!*(uint8_t*)(base+0x17d5c60)&&L01_ON(22)){l01_d[13]|=0x10000u;return;}   /* LAN Party only (0x17d5c60 = 0 after Play Online) unless U3MP_MAX_RANK_ONLINE=1 */
 uint8_t *r=obj+MP_LIVE;
 l01_o.slot=slot;l01_o.what=0;
 l01_o.xp4=*(uint32_t*)(r+0x4fc);l01_o.xp5=*(uint32_t*)(r+0x500);l01_o.leg=*(uint32_t*)(r+0x1618);
 l01_o.coop=*(uint32_t*)(r+0x1624);l01_o.paw=*(uint32_t*)(r+0x1f1c);
 l01_d[14]=l01_o.leg;l01_d[15]=slot;
 if(L01_ON(17))l01_rank(s,r);
 if(L01_ON(18)){*(uint32_t*)(r+0x1624)|=0x1fu;l01_o.what|=2;}
 if(L01_ON(19)){if(!*(uint32_t*)(r+0x1f1c))*(uint32_t*)(r+0x1f1c)=1;l01_o.what|=4;}
 l01_o.valid=1;l01_d[1]++;}
/* after == 0: the LAN copy (just copied from the live record) gets the profile's own values before mp_write; after == 1: the
 * live values go back into the LAN copy (the copy is scratch, PS3 +0x5118, but keep it equal to the live record). */
static int32_t l01_own(uint32_t orig,uint32_t live,uint32_t inj){
 int64_t v=(int64_t)(int32_t)orig+((int64_t)(int32_t)live>(int64_t)(int32_t)inj?(int64_t)(int32_t)live-(int64_t)(int32_t)inj:0);
 return v>0x7fffffff?0x7fffffff:(int32_t)v;}
EXT static void l01_saving(uint8_t *obj,uint32_t slot,int after){
 if(!l01_o.valid||!l01_o.what||!obj||slot!=l01_o.slot)return;
 uint8_t *c=obj+MP_LAN_COPY,*live=obj+MP_LIVE;
 static const uint16_t off[5]={0x4fc,0x500,0x1618,0x1624,0x1f1c};
 if(after){for(int k=0;k<5;k++)*(uint32_t*)(c+off[k])=*(uint32_t*)(live+off[k]);return;}
 if(l01_o.what&1){
  *(int32_t*)(c+0x4fc)=l01_own(l01_o.xp4,*(uint32_t*)(live+0x4fc),l01_o.inj4);
  *(int32_t*)(c+0x500)=l01_own(l01_o.xp5,*(uint32_t*)(live+0x500),l01_o.inj5);
  *(uint32_t*)(c+0x1618)=l01_o.leg;}
 if(l01_o.what&2)*(uint32_t*)(c+0x1624)=l01_o.coop|(*(uint32_t*)(live+0x1624)&~0x1fu);
 if(l01_o.what&4)*(uint32_t*)(c+0x1f1c)=l01_o.paw;
 l01_d[4]++;}
EXT static void l01_tag(uintptr_t base,ProfileState *s,int32_t *event,uint32_t v){
 u3x_rank_tag(base,s,event,v);}   /* v7.167 C++ */
/* fn(a,b,c,d,e,f) with xmm0 = x0 bits (the helper is -mno-sse) */
/* kind 230: r = {rdi ctx, rsi, rdx texture, rcx vertices (4 x 0x40 at rbp-0x330 of 0x641560), r10 item layout, r8 colour,
 * rbp of 0x641560}. Always issues the original quad call. */
static void l01_sharp(void *t){u3x_texture_sharp(t);}   /* v7.167 C++ */
EXT static int l01_draw(uintptr_t base,ProfileState *s,uint64_t *r){
 return u3x_rank_draw(base,s,r);}   /* v7.167 C++ */
#pragma clang section text="" rodata=""
/* ===== end agent L l001 ===== */
/* ===== l002: the other pictures of the menus were too dark as well =====
 * j010 (2) covers only the pictures that go through 0x63dc40 (ranks, emblems, map cards). Icons of the UI table (0x1b24bc8),
 * the weapon pictures (type 0x21) and the frames and boxes reach the menu drawing 0xe40f00(ctx, batch {material, h0, h1, h2},
 * colour) in other ways and were still read as sRGB, so darker than on PS3.
 * Kind 231 at the start of 0xe40f00 (x-stub slot 0x17800): when one of the three textures is a type 3 object marked as sRGB
 * (word 1, bits 26..29 = 9), the draw comes from menu code (return address in 0x5a0000..0x67ffff, also through 0xe42310) and a
 * multiplayer menu is up (0x17d5c61, or the pages that lead there), the batch is copied and gets a texture without the
 * mark, in the form of j010. The caller's batch is never written. The HUD ends in the same function and must keep the mark,
 * hence the check of the caller. Colours, fonts and type 2 objects stay as they are.
 * Switch U3MP_MENU_UNORM119=0 (byte rw2+0x405a bit 7 = eb[2] bit 23; the builder also leaves the stub out).
 * l02_d: [0] calls, [1] batches replaced, [2] candidates from other callers (HUD, left), [3] candidates outside multiplayer
 * (left), [4] textures replaced, [5] copies kept, [6] copies thrown out, [7] last word 1, [8] last menu return address, [9]
 * last other return address, [10] calls through 0xe42310, [11] calls from 0x63ca10. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t l02_d[12] EXT_BSS __attribute__((used));
static J10C l02_c[64] EXT_BSS __attribute__((aligned(16)));static uint32_t l02_n EXT_BSS,l02_rr EXT_BSS;
static uint64_t l02_b[8][4] EXT_BSS __attribute__((aligned(16)));static uint32_t l02_bi EXT_BSS;
static int l02_srgb3(uint64_t h){   /* handle -> type-3 object with an sRGB T# */
 uint8_t *H=(uint8_t*)h;if(!stage_ptr_ok(H)||!H[0x10])return 0;
 uint8_t *O=*(uint8_t**)H;if(!stage_ptr_ok(O)||(*(uint32_t*)O&3u)!=3u)return 0;
 uint32_t *T=*(uint32_t**)(O+8);if(!stage_ptr_ok(T))return 0;
 return ((T[1]>>26)&15u)==9u;}
static uint64_t l02_copy(uint64_t h){
 uint32_t *T=*(uint32_t**)(*(uint8_t**)h+8);J10C *e=0;uint64_t key=(uint64_t)(uintptr_t)T;
 for(uint32_t k=0;k<l02_n;k++)if(l02_c[k].key==key){e=&l02_c[k];break;}
 if(!e){if(l02_n<64)e=&l02_c[l02_n++];else{e=&l02_c[l02_rr++%64];l02_d[6]++;}
  e->key=key;e->w.tag=3;e->w.pad=0;e->w.tsh=(uint64_t)(uintptr_t)e->t;
  e->h.obj=(uint64_t)(uintptr_t)&e->w;e->h.pad=0;e->h.loaded=1;l02_d[5]=l02_n;}
 for(int k=0;k<8;k++)e->t[k]=T[k];
 l02_d[7]=T[1];e->t[1]=T[1]&0xc3ffffffu;l02_d[4]++;
 return (uint64_t)(uintptr_t)&e->h;}
EXT static int l02_draw(uintptr_t base,uint64_t *r){   /* value stub at 0xe40f00: r = {r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp,ret}; 0 = run on */
 l02_d[0]++;
 if(X.eb[2]&0x800000u)return 0;
 uint64_t *bt=(uint64_t*)r[5];if(!stage_ptr_ok(bt))return 0;
 uint32_t cand=0;for(int k=1;k<4;k++)if(bt[k]&&l02_srgb3(bt[k]))cand|=1u<<k;
 if(!cand)return 0;
 uint64_t a=r[10]-base;
 if(a==0xe42368u){l02_d[10]++;uint8_t *fp=(uint8_t*)r[9];a=stage_ptr_ok(fp)?*(uint64_t*)(fp+8)-base:0;}
 else if(a==0x63cc0eu)l02_d[11]++;
 if(!(a>=0x5a0000u&&a<0x680000u)){l02_d[2]++;l02_d[9]=(uint32_t)a;return 0;}
 if(!*(volatile uint8_t*)(base+0x17d5c61u)){uint32_t pg=active_page(base);
  if(pg!=0x1e66a744u&&pg!=0xb0e67b0eu&&pg!=0x4608c1adu&&pg!=0xd45dfccau&&pg!=0x37656388u){l02_d[3]++;return 0;}}
 uint64_t *nb=l02_b[l02_bi++&7u];for(int k=0;k<4;k++)nb[k]=bt[k];
 for(int k=1;k<4;k++)if(cand&(1u<<k))nb[k]=l02_copy(bt[k]);
 r[5]=(uint64_t)(uintptr_t)nb;l02_d[1]++;l02_d[8]=(uint32_t)a;return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent L l002 ===== */
/* ===== agent L l003: menu icon size log (diagnostic only; user: "guns too big" on v6.18 shots, see NOTES-l003.md) =====
 * Every UI item draw passes 0x641560(layout, .., ctx, pos, colour, ..); b046's stub at its entry (kind 168) now calls l03_item
 * first. While MP is active, each non-text item (type >= 2) is logged once per {page, type, id, caller}:
 *  l03_t[48][8] = {page id, type | draws << 16, id (type 3: UI texture sid +0x14; type 0x21: weapon id +0x10; else +8),
 *                  w, h (float bits, layout +0x3c / +0x40 = the size after the box fit, 1280x720 UI units), x, y (float
 *                  bits, pos), caller (image offset: the caller of 0x63d6f0 when the draw came through that wrapper, else
 *                  the caller of 0x641560)}; round robin when full.
 * l03_d: [0] items seen, [1] entries, [2] overwrites, [3] last page. Writes only its own BSS; no game state is touched. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t l03_d[4] EXT_BSS __attribute__((used));
static volatile uint32_t l03_t[48][8] EXT_BSS __attribute__((used));
static uint32_t l03_rr EXT_BSS;
EXT static void l03_item(uintptr_t base,uint64_t *r){   /* kind 168: r = {r15,r14,r13,r12,rbx,r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp} */
 if(!*(volatile uint8_t*)(base+0x17d5c61u))return;
 uint8_t *L=(uint8_t*)r[9],*pos=(uint8_t*)r[12],*fp=(uint8_t*)r[14];
 if(!stage_ptr_ok(L)||(uintptr_t)pos<0x10000u||((uintptr_t)pos&3)||!stage_ptr_ok(fp))return;
 uint32_t ty=*(uint32_t*)L;if(ty<2)return;
 l03_d[0]++;
 uint32_t id=ty==3u?*(uint32_t*)(L+0x14):ty==0x21u?*(uint32_t*)(L+0x10):*(uint32_t*)(L+8);
 uint64_t ret=*(uint64_t*)(fp+8)-base;
 if(ret>=0x63d6f0u&&ret<0x63d980u){uint8_t *cf=*(uint8_t**)fp;ret=stage_ptr_ok(cf)?*(uint64_t*)(cf+8)-base:ret;}
 uint32_t page=active_page(base);l03_d[3]=page;
 volatile uint32_t *e=0;
 for(uint32_t k=0;k<l03_d[1];k++){volatile uint32_t *q=l03_t[k];if(q[0]==page&&(q[1]&0xffffu)==ty&&q[2]==id&&q[7]==(uint32_t)ret){e=q;break;}}
 if(!e){if(l03_d[1]<48)e=l03_t[l03_d[1]++];else{e=l03_t[l03_rr++%48];l03_d[2]++;}
  e[0]=page;e[1]=ty;e[2]=id;e[7]=(uint32_t)ret;}
 if((e[1]>>16)<0xffffu)e[1]+=0x10000u;
 e[3]=*(uint32_t*)(L+0x3c);e[4]=*(uint32_t*)(L+0x40);e[5]=*(uint32_t*)pos;e[6]=*(uint32_t*)(pos+4);}
#pragma clang section text="" rodata=""
/* ===== end agent L l003 ===== */
/* ===== W region (looks of the menus): x-stub slots 0x17d00..0x17e80, switch byte rw2+0x405f (eb[3] bits 24..31) + ec[3],
 * words shared with the stubs ExtState.ea[240..247] =====
 * w001: the pictures of weapons, boosters, kickbacks and mods were too dark in the menus. Their textures belong to the
 *   material, so j010 (2) and l002 never see them. The builder's stubs at the two places that copy a texture's description
 *   (0xe66acf, 0xe67263) take the sRGB mark out of the copy when a menu draws; the HUD is never touched. w01_tick keeps the
 *   gate word ea[240].
 * w002 (off since v6.34) and w007: the medals shown during a match were too bright, because the HUD's colours are converted to
 *   sRGB at the end (j010). The same stubs give a texture the sRGB mark (8_8_8_8, BC1..BC3 and BC7 only) when the HUD draws
 *   it. w002 does that for every type 2 texture, w007 only for textures of the cache 0x1b31128 (32 entries of 0x140 at
 *   +0x2800: object +0x10, name +0x30) whose name starts with "net-medals/".
 * w006: the confirmation windows ("Leave Multiplayer?" and others) were too big. PS4's icons for them are 256 x 256, PS3's 128
 *   x 128, and the window grows with the icon. The builder's stub after 0x5e07d0 halves the icon's size when it is wider than
 *   150 pixels (w above 120 x the draw scale).
 * Gate ea[240]: bit 0 w001 (switch rw2+0x405f bit 0), bit 1 w002 (bit 1, multiplayer on), bit 3 w006 (bit 4), bit 4 w007 (bit
 * 5, multiplayer on). w001 and w006 also work on the pages in front of multiplayer.
 * Diagnostics: ea[241] menu copies changed, [242] medal textures seen, [243] HUD copies changed, [244] last deciding return
 * address for a menu, [245] for the HUD, [246] icons halved, [247] last width before that (float bits). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static void w01_tick(uintptr_t base){
 uint32_t on=0,mp=*(volatile uint8_t*)(base+0x17d5c61u)!=0;
 if(!(X.eb[3]&0x01000000u)){
  if(mp)on=1;
  else{uint32_t pg=active_page(base);
   if(pg==0x1e66a744u||pg==0xb0e67b0eu||pg==0x4608c1adu||pg==0xd45dfccau||pg==0x37656388u)on=1;}}
 if(mp&&!(X.eb[3]&0x02000000u))on|=2;   /* w002: HUD-pass type-2 textures sampled sRGB */
 if(mp&&!(X.eb[3]&0x20000000u))on|=0x10;  /* w007: HUD-pass net-medals vtex sampled sRGB (builder medal gate) */
 if(!(X.eb[3]&0x04000000u)){             /* w003: item type 0x2d drawn (MP or an MP front page, as bit0) */
  if(mp)on|=4;
  else{uint32_t pg=active_page(base);
   if(pg==0x1e66a744u||pg==0xb0e67b0eu||pg==0x4608c1adu||pg==0xd45dfccau||pg==0x37656388u)on|=4;}}
 if(!(X.eb[3]&0x10000000u)){             /* w006: dialog icon at PS3 size (builder asm stub in 0x5e0740, slot 0x17f80) */
  if(mp)on|=8;
  else{uint32_t pg=active_page(base);
   if(pg==0x1e66a744u||pg==0xb0e67b0eu||pg==0x4608c1adu||pg==0xd45dfccau||pg==0x37656388u)on|=8;}}
 X.ea[240]=on;X.ec[173]++;}
/* w003: the boxes behind the tabs (TAB_MEDALS, TAB_NET_PROFILE, TAB_TIPS, the loadout and emblem tabs ...). PS4 still builds a
 * box with a gradient for each tab (item type 0x2d, colour 0x80808080 for the selected tab, 0xa0000000 for the others), but
 * its menus do not draw that type any more, so only the names showed. The helper draws it: texture 0x6e9d9193 (table
 * *(0x1b24bc8)+0x20), colour = draw colour times item colour, at the item's place and size (+0x3c / +0x40), turned by the
 * flags at +0x10 (also read from the top byte, where PS4 puts them). The stub replaces the start of 0x63d6f0, so placement and
 * shadow are done here too. Gate ea[240] bit 2 (switch rw2+0x405f bit 2).
 * w03_d: [0] boxes seen, [1] gate off (left to PS4), [2] bad pointers, [3] boxes drawn, [4] no texture, [5] last colour
 * (ARGB), [6] last place x | y << 16, [7] last flags word. */
static uint32_t w03_d[8] EXT_BSS;
EXT static int w03_ok(const void *p){return u3x_w03_ok(p);}   /* v7.168 C++ */
EXT static uint64_t w03_tex(uintptr_t b){
 return u3x_gradient_texture(b);}   /* v7.168 C++ */
EXT static void w03_quad(uintptr_t b,uint64_t dc,uint64_t tex,const uint8_t *it,uint32_t x,uint32_t y,uint32_t argb){
 u3x_box_quad(b,dc,tex,it,x,y,argb);}   /* v7.168 C++ */
EXT static int w03_box(uintptr_t b,uint64_t *r){   /* value stub at 0x63d6f0: r = {r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp,ret,arg7,arg8} */
 return u3x_box_item(b,r);}   /* v7.168 C++ */
#pragma clang section text="" rodata=""
/* ===== end fixer W region ===== */
/* ===== S region (kinds 233..239, x-stub slots 0x17500..0x17780, switch byte rw2+0x405b = eb[2] bits 24..31) =====
 * s014: alignment of the network heap (builder only, slot 0x17500, bit 0 = eb[2] bit 24).
 * s016: the character in the lobby shows the look under the cursor while the player goes through the Character and Customise
 * lists. PS4's lists still note the look (custom manager 0x17f9938, called cm here: +0xf74 the row's look, +0xfc8 preview on,
 * +0xf70 active, +0xf60 / +0xf68 the preview character), but nothing gave it to the character on the stage. Kind 233 at
 * 0x995d50 (x-stub 0x17580) does: it writes the look to the character (+0x1c40). When the look needs another model, PS4 goes
 * on, takes the character away and brings it in again; with the same model it is dressed on the spot (its vtable +0x4f8). The
 * camera does not move closer for the colours.
 * Switch U3MP_PREVIEW119=0 (byte rw2+0x405b bit 1 = eb[2] bit 25): PS4's function alone.
 * Diagnostics s16_d: [0] calls, [1] looks written, [2] other model, [3] dressed on the spot, [4] calls without a character,
 * [5] cm+0xf74 at the last call, [6] cm[0] | +0xfc8 << 8 | +0xf70 << 16 at the last call, [7] look[0] | number << 8, [8]
 * frames on the page PAGE_BODY_TYPE (0x81bfb972), [9] changes of cm+0xf74 seen there, [10] last {+0xfc8 | +0xf70 << 8 | scene
 * state << 16 | character there << 24}, [11] the character is no player. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t s16_d[16] EXT_BSS __attribute__((used));
/* s017: the look application shared by the 0x995d50 stub (kind 233, s016) and the per-frame poll s17_tick.
 * own_kill = 0: a model change is left to the native 0x995d50 (answer 0); 1 (poll): the poll kills itself (0x11a6250 =
 * f_959398, exactly what 0x995d50 does) and wants the look's packages (0x997230 = f_43a174). Returns 1 when handled. */
EXT static int s16_refresh(uintptr_t base,uint64_t *r){   /* value stub at 0x995d50: r = {r11,r10,r9,r8,rdi,rsi,rdx,rcx,rax,rbp,ret}; 1 = done */
 return u3x_s16_refresh(base,r);}   /* v7.212 C++ */
/* s017: checks every frame while a Character or Customise page is up; s016 alone showed no preview. PS4's preview only works
 * while the custom manager is active (+0xf70), and on the helper's way into the lobby nothing sets that; the return from a
 * match clears it. So while one of those pages is up (lobby scene in state 2, multiplayer on), 0x997670 is called once when
 * the flag is 0, and the look is given to the character whenever it changes, and once more when the page closes: then it is
 * the look the player chose.
 * Switch U3MP_PREVIEW_POLL=0 (byte rw2+0x405b bit 2): s016 only. */
EXT static void s16_tick(uintptr_t base){
 u3x_s16_tick(base);}   /* v7.212 C++ */
/* s019: loadout_tick package list counters, s16_d[15]: low 16 = entries dropped (0), high 16 = parts refused, list full (1);
 * s16_d[11] bits 8..15 = entries in use (2). */
EXT static void s19_count(int what,uint32_t v){
 if(what==2){s16_d[11]=(s16_d[11]&~0xff00u)|(v&0xffu)<<8;return;}   /* [11] bits 8..15: list entries in use */
 if(what){if((s16_d[15]>>16)!=0xffffu)s16_d[15]+=0x10000u;}
 else if((s16_d[15]&0xffffu)!=0xffffu)s16_d[15]++;}
/* ===== h001: the lobby character is dressed again on the spot when its parts change =====
 * With s016 to s019 the character still kept the look it had: PS4 updates the wanted part names, but nothing puts the parts on
 * the character that is already there. The helper does it when the preview is active (cm+0xf70) and a part of the character
 * differs from the wanted one, or when a new dressing was asked for (cm+0x104c). It waits until anim-proto-multiplayer and
 * all wanted packages are loaded. A part that is not loaded becomes "". 11 parts: 0 to 9 through 0xbc8630, part 10 through
 * 0xbcb7c0, which builds the character again from all of them. After that the tints are set, and the next frame is left out.
 * Switch U3MP_REDRESS119=0 (ExtState.ec[1] bit 0): only s016 and s017.
 * s16_d with h001 on: [1] dressings asked for, [2] dressings after a difference, [3] parts set, [4] frames waiting for
 * packages, [5] last mask of different parts | parts set to "" << 16, [6] frames left out, [7] no player character; [14] bit
 * 31 = the next frame is left out. The others as in s016. */
EXT static int s_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r){
 (void)s;
 if(kind==233)return r?s16_refresh(base,r):0;   /* agent S s016: f_439eac 0x995d50 entry (lobby character preview) */
 return 0;}
#pragma clang section text="" rodata=""
/* ===== end agent S region ===== */
/* ===== h004: effects of the kickbacks and other multiplayer particles =====
 * PS4 has the multiplayer effects (part-multiplayer 0x666e04e1 and part-obj-shade-char 0x4be4375d), but nothing loads them, so
 * the glow of an activated kickback, the grenade and marked-man marks, the rings and pillars of the objectives, the treasure
 * bursts and more never showed. h04_tick (kind 16, every frame) wants both modules from the particle manager 0x1a4d910 as long
 * as multiplayer is on (0x17d5c61) and gives back the ones it wanted when multiplayer ends: 0xeb4110 wants, 0xeb41e0 gives
 * back, +0x50 is the list of wanted modules, +0x298 the loaded ones.
 * Switch U3MP_PARTMP119=0 -> ExtState.ec[1] bit 3. Diagnostics ec[204..209]. */
EXT static void h04_tick(uintptr_t base){u3x_part_modules_tick(base);}   /* r2 G59 C++ */
/* ===== end fixer H h004 ===== */
/* ===== fixer L region (prefix n, kind 244, x-stub slots 0x17c00 / 0x17c80, switch bits ExtState.ec[2] = rw2+0x4458..0x445b) ===== */
/* ===== n003: the "(Triangle) Friends" line above the party box =====
 * PS4 has the line (0x61f830 draws it, 0x61fb00 opens PAGE_FRIENDS 0xc8d836e4 on Triangle), but only without the LAN byte
 * 0x17d5c60. Offline mode (b044, onb_mode 2) runs the online lobby with that byte set, so the line and Triangle did not work
 * there. The entries of both functions (0x167a7d0 / 0x167a7d8) now go to value stubs (kind 244, r11: 0 draw, 1 update), and in
 * offline mode the helper runs them with the byte cleared for the call, as m005 does. LAN Party has no such line; online works
 * by itself. There is no Facebook anywhere, so the builder makes the Facebook sign in that line empty (0x61f9a8, 0x61fa01).
 * The friends page itself also needs the cleared byte in offline mode: TAB_FRIENDS (0x27b42cb6, tag 0x4e4e00c3) and the lists
 * for friends, players met and invites are asked that way. Without a server they are empty.
 * Switches (ec[2] = rw2+0x4458): bit 0 U3MP_FRIENDS_HDR=0 (none of this; the builder leaves the entries alone too), bit 1
 * U3MP_FRIENDS_FB=1 (keeps the Facebook sign).
 * n03_d: [0] line drawn that way, [1] updates run that way, [2] Triangle presses, [3] friends page asks run that way, [4] tabs
 * retagged, [5] last LAN byte | onb_mode << 8 | multiplayer byte << 16. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define N03_ON() (!(X.ec[2]&1u))
static volatile uint32_t n03_d[8] EXT_BSS __attribute__((used));
EXT static int n03_offline(uintptr_t base){
 return N03_ON()&&onb_mode==2&&*(uint8_t*)(base+0x17d5c60u)&&*(uint8_t*)(base+0x17d5c61u);}
EXT static int n03_hdr(uintptr_t base,uint64_t *r){   /* kind 244 sub 0 / 1: vtable 0x167a7b0 slots 3 / 2 */
 uint32_t sub=(uint32_t)r[0];if(sub>1)return 0;
 n03_d[5]=*(uint8_t*)(base+0x17d5c60u)|(uint32_t)onb_mode<<8|(uint32_t)*(uint8_t*)(base+0x17d5c61u)<<16;
 if(!n03_offline(base))return 0;
 uint8_t *lan=(uint8_t*)(base+0x17d5c60u),keep=*lan;
 if(sub&&(*(uint8_t*)(base+0x17b4a90u+0x87d)&0x10))n03_d[2]++;
 *lan=0;
 r[8]=((uint64_t(*)(uint64_t,uint64_t,uint64_t,uint64_t))(base+(sub?0x61fb00u:0x61f830u)))(r[4],r[5],r[6],r[7]);
 *lan=keep;n03_d[sub]++;
 return 1;}
EXT static void n03_retag(uint8_t *page){
 if(!N03_ON()||*(uint32_t*)(page+8)!=0xc8d836e4u)return;
 uint8_t *c=*(uint8_t**)(page+0x48);if(!c)return;uint32_t n=*(uint32_t*)c;uint8_t *it=*(uint8_t**)(c+8);if(!it||n>64)return;
 for(uint32_t j=0;j<n;j++){uint8_t *w=it+(size_t)j*0x68;
  if(*(uint32_t*)(w+8)==0x27b42cb6u&&*(uint32_t*)(w+0x30)==21&&*(uint32_t*)(w+0x34)==0xc3&&*(uint32_t*)(w+0x40)==0){
   *(uint32_t*)(w+0x34)=0xcf;*(uint32_t*)(w+0x40)=0x4e4e00c3u;n03_d[4]++;}}}
EXT static int n03_source(uintptr_t base,int32_t *event,ProfileState *s){
 uint8_t *src=*(uint8_t**)((uint8_t*)event+0x98);if(!src)return 0;uint32_t tg=*(uint32_t*)(src+0x1c);
 int tab=tg==0x4e4e00c3u;
 if(!tab&&tg!=0x4c414eaeu&&tg!=0x4c414eafu&&tg!=0x4c414e15u&&tg!=0x4c414eb2u)return 0;
 int off=n03_offline(base)&&menu_page((uint8_t*)(base+0x17bd080u))==0xc8d836e4u;
 if(!tab&&!off)return 0;   /* the a018 / a020 lists as before */
 if(tab&&native_gate_closed(base,event))return 1;   /* native enum 0xc3 is gated by PS4 0x76403e..0x76405f (t001 rule) */
 uint8_t *lan=(uint8_t*)(base+0x17d5c60u),keep=*lan;
 if(off){*lan=0;n03_d[3]++;}
 int done=1;
 if(tab)((void(*)(int32_t*))(base+0x76bbf0u))(event);
 else done=fr_sources(base,event,s);
 *lan=keep;return done;}
__attribute__((visibility("hidden"))) int u3x_fam_hook(uintptr_t base,void *s,uint64_t *r);   /* v7.254 fam (C++) */
EXT static int n_kind(uintptr_t base,int kind,ProfileState *s,uint64_t *r){
 (void)s;if(!r||!base||kind!=244)return 0;
 if(r[0]==3||r[0]==4||r[0]==6||r[0]==7)return u3x_ring_draw(base,r);   /* C++ ring tint: 3/4 around the drawable update, 6/7 around each submesh draw (v7.222) */
 if(r[0]==8||r[0]==9)return u3x_npc_spawn_event(base,r);   /* v7.225 C++: NPC spawn events 0x30 / 0x66 run on guests */
 if(r[0]==5)return u3x_ring_reg(base,r);   /* v7.218 C++ ring tint: particle spawner tint 0xec3b20 */
 if(r[0]==2){n21_log(base,r);return 0;}   /* fixer L n021 (diag, U3MP_LPROBE_LOG=1 only) */
 if(r[0]>=10&&r[0]<=25)return u3x_xp_hook(base,r);   /* v7.245 xp: the PS3 layouts of the event functions (builder add_xp_hooks) */
 if(r[0]==26||r[0]==27)return u3x_hs_process(base,r);   /* v7.253 hs: Process of StartConnection / ConnectionDone (builder add_ps3net_hooks) */
 if(r[0]==28||r[0]==29)return u3x_start_hook(base,r);   /* v7.253 start (A5 H1 / H2): settings-event sender entry, LoadLevels guest gate */
 if(r[0]==30)return u3x_coop_vox(base,s,r,ol01_print);   /* v7.253 coop: speech request entry / exit (R15) */
 if(r[0]==37||r[0]==38)return u3x_svc_hook(base,r);   /* v7.254 svc: the report / network-start wait popup handlers (builder subs 37 / 38) */
 if(r[0]==39||r[0]==40)return u3x_xp_hook(base,r);   /* v7.274 xp: type 16 Write / Read, the animation stream in PS3 word order (builder subs 39 / 40) */
 if(r[0]==41)return u3x_xp_hook(base,r);   /* v7.287: the co-op Monastery window glass on the sending machine (builder sub 41, the script net event sender 0x6b8890) */
 if(r[0]==42)return u3x_xp_hook(base,r);   /* v7.290: the weapon list for network events, PS3 1.19 numbering (builder sub 42, add_weapon_number_fix) */
 if(r[0]>=43&&r[0]<=47)return u3x_fam_hook(base,s,r);   /* v7.254 fam: 43 loadout rename action, 44 its page (builder requests) */
 return n03_hdr(base,r);}
#pragma clang section text="" rodata=""
/* ===== end fixer L n003 ===== */
/* ===== n004: the end of the matchmaking: "GAME STARTING IN ..." with the voted map's card and stage =====
 * When the map vote ends, the winning net game is picked at once, so the card on the left and the lobby's stage show it while
 * the countdown runs: 45 s (13500 on the net clock at 300 a second), status 6. The lobby scene is left (0x5b7040) and the
 * stage of the picked net game is set up (0x72b570, with mgr+0x6a25 = 1 the map itself is not loaded yet); the players are
 * lined up again (0x5b34f0). The match starts when the time is up. Before that, m005 waited only 5 s and picked the net game
 * at the start.
 * Switches (ec[2] = rw2+0x4458): bit 2 U3MP_MM_END119=0 (m005's way), bit 3 U3MP_MM_STAGE119=0 (the time and the pick, but the
 * stage stays).
 * n04_d: [0] votes closed, [1] winning net game, [2] stage changes, [3] starts, [4] net state 0x1b68810 after the stage
 * change, [5] stage (mgr+0x74b8) after it, [6] scene state | phase << 8 after the line-up. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t n04_d[8] EXT_BSS __attribute__((used));
static int32_t n04_idx EXT_BSS;
#pragma clang section text="" rodata=""
/* ===== end fixer L n004 ===== */
/* ===== fixer L n005 ===== */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* fixer L n005 (v6.33 report: Find Game page still empty; "Leave Find Game?" yes loops). Diagnostics n05_d (see NOTES n005):
 * [0] runs started while the menu was mid-transition (active_page 0), [1] armed ticks with active_page 0 after the popup,
 * [2] back-outs completed (page left, leaving flag cleared), [3] back-out retries / give-ups << 16, [4] menu ui state | depth << 8
 * when the popup closed, [5] net state | ok-ran << 16 when the popup closed, [6] raw stack-top page when the popup closed,
 * [7] ticks from the press to the spoof start. */
static volatile uint32_t n05_d[8] EXT_BSS __attribute__((used));
static uint32_t n05_bk EXT_BSS,n05_bkt EXT_BSS,n05_bkn EXT_BSS;
EXT static void n05_note(int k,uint32_t v){if(k&0x100)n05_d[k&7]+=v;else n05_d[k&7]=v;}   /* k | 0x100 = add */
EXT static uint32_t n05_top_raw(uintptr_t base){   /* the stack-top page id, also while the menu is mid-transition */
 uint8_t *pg=active_page_object(base);return pg?*(uint32_t*)(pg+0x10):0;}
/* "Leave "Find Game"?" yes (dialog 0x719e9fec, callback 0x74d590) only sets the leaving flag 0x17d79e4. PS4 leaves on the next
 * back: Menu back 0x652200 -> ShowPage(previous page) -> page handler 0x74dd90 op 3, which, WITH the flag set, sets status 0
 * and lets the back through (0x74ddc9..0x74de0b); with the flag clear, op 3 always shows the dialog again. n002 cleared the
 * flag BEFORE its back, so every back re-opened the dialog: the v6.33 loop (n02_d[4] counting up per yes). Now the back runs
 * with the flag still set, as PS4's second Circle does; the flag is cleared once the page is gone (PS4 itself clears it on the
 * next matchmaking entry, 0x74d610). Offline only (onb_mode 2): online, the matchmaking backend reacts to the flag. */
EXT static int n05_backout(uintptr_t base){
 uint8_t *lf=(uint8_t*)(base+0x17d79e4u);uint32_t tr=n05_top_raw(base),now=m03_now(base);
 if(n05_bk){
  if(tr&&tr!=0xe35f0f1au){*lf=0;n05_bk=0;n05_d[2]++;return 0;}   /* left the matchmaking page */
  if(!*lf){n05_bk=0;return 0;}}
 if(!*lf||tr!=0xe35f0f1au)return 0;
 if(*(uint8_t**)(base+0x17bd080u+0x898))return 0;   /* the dialog (or another popup) is still up */
 if(n05_bk&&now-n05_bkt<300)return 1;   /* a back is under way: give it a second */
 if(n05_bk&&++n05_bkn>3){*lf=0;n05_bk=0;n05_d[3]+=0x10000u;return 0;}   /* give up: never loop */
 if(n05_bk)n05_d[3]++;else n05_bkn=0;
 if(m03.armed||m03.run)m03_stop(base,1);   /* status 0, vote closed, net state 3 with a fresh clock */
 n05_bk=1;n05_bkt=now;n02_d[4]++;
 ((void(*)(void*,int))(base+0x652200u))((void*)(base+0x17bd080u),0);   /* Menu back with the flag set: op 3 lets it through */
 return 1;}
#pragma clang section text="" rodata=""
/* ===== end fixer L n005 ===== */
/* ===== n006: the left side of the matchmaking page =====
 * 1. The block W at 0x17d7784 is the vote for the co-op difficulty: [0] open, [1] closed. The map vote is hidden exactly while
 *    that vote runs. b017 had asked for one of the two bytes and m005 opened the block for that, so every playlist also showed
 *    the difficulty list.
 * 2. The picture on the vote's card: type 2 with the texture named in the map's entry (0xdec97a4, +0x10), or the spinner (type
 *    0x10) while it loads. The former answer, type 36, is not drawn on PS4.
 * 3. A row of the player list has its team's colour only once the player has a team. The made-up players of m003 have none.
 * Switch: ec[2] bit 4 (rw2+0x4458) U3MP_MM_N006=0. Diagnostics n06_d: [0] pictures answered, [1] spinners (texture not
 * loaded), [2] last name hash. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t n06_d[8] EXT_BSS __attribute__((used));
EXT static int n06_on(void){return !(X.ec[2]&0x10u);}
EXT static void n06_mapimg(uintptr_t base,ProfileState *s,int32_t *ev,uint8_t *map){
 void *(*vtex)(uintptr_t,const char*)=(void*(*)(uintptr_t,const char*))s->natives[NATIVE_VTEX_FIND];
 const char *name=map?*(const char**)(map+0x10):0;void *t=(vtex&&name)?vtex(base+0x1b31128u,name):0;
 if(name){uint32_t h=0;for(const char *q=name;*q&&q<name+64;q++)h=h*31+(uint8_t)*q;n06_d[2]=h;}
 u3x_image_answer(ev,t);n06_d[t?0:1]++;}   /* v7.116 C++ */
#pragma clang section text="" rodata=""
/* ===== end fixer L n006 ===== */
/* ===== n008: voting for the map =====
 * During "Voting ends in" the page showed only the first map, and the vote could not be reached with Left. The list
 * (0xdc6e89d8) asks four things by id: votes of a row (0xbedebbb3), the own vote (0x7bc431fb), the winning row (0x7754e7af)
 * and whether it can have the focus (0x17809498). b017 did not know the last two. Now they are answered from the vote V:
 *   winning row: -1 while the vote is open, then 0 or 1 (1 when mgr+0x661c is not the net game at V+8);
 *   focus: only while the vote is open and the player has not voted yet (V+4 = 2).
 * The rest is PS4's own: the VOTE title, the two maps with their votes, and X counts the vote (V+4, V+0x10 / +0x14), once per
 * player. The vote decides the map.
 * Circle does nothing from "Voting Starts in" on, as on PS3; U3MP_MM_BACK_ANY=1 (builder, off by default) allows it in every
 * phase.
 * Switch: U3MP_MM_VOTE119=0 -> ec[2] bit 6: b017's answers only.
 * n08_d = ec[232..239]: [0] asks for the winner, [1] asks for the focus, [2] last winner, [3] last focus answer, [4] V+4 at
 * the last ask, [5] votes seen, [6] votes V+0x10 | V+0x14 << 16, [7] status net+0x40. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define n08_d (X.ec+232)   /* n008 diagnostics in ExtState.ec[232..239] (rw2+0x4450+4*232 = rw2+0x47f0 = 0x20ec7f0), so no EXT_BSS symbol moves */
EXT static int n08_on(void){return !(X.ec[2]&0x40u);}
EXT static int n08_vq(uintptr_t base,int32_t *ev){
 if(!n08_on())return 0;
 uint8_t *V=(uint8_t*)(base+0x17d7760u),*mgr=(uint8_t*)(base+0x17cb060u);uint32_t q=(uint32_t)ev[0x13];
 int32_t mine=*(int32_t*)(V+4);
 if((uint32_t)n08_d[4]>=2u&&(uint32_t)mine<2u)n08_d[5]++;
 n08_d[4]=(uint32_t)mine;n08_d[6]=(*(uint32_t*)(V+0x10)&0xffffu)|*(uint32_t*)(V+0x14)<<16;n08_d[7]=*(uint32_t*)(base+0x17d5c58u+0x40);
 int32_t a;if(!u3x_vote_query(q,V[1],mine,(int32_t)*(int16_t*)(mgr+0x661c),*(int32_t*)(V+8),&a))return 0;   /* v7.116 C++ */
 ev[14]=a;if(q==0x7754e7afu){n08_d[0]++;n08_d[2]=(uint32_t)a;}else{n08_d[1]++;n08_d[3]=(uint32_t)a;}
 return 1;}
#pragma clang section text="" rodata=""
/* ===== end fixer L n008 ===== */
/* ===== n009: the vote for the difficulty in the co-op playlists (Arena, Adventure, Shade Survival) =====
 * After the map vote (n004) a co-op net game opens a second vote W for 10 s: Easy, Normal, Hard or Crushing. PS4's own list
 * shows it (LIST_MATCHMAKING_VOTE_DIFF, 0x75c8a0, wrapped by m05_source) and takes the player's vote (W+4, counts from W+8;
 * Crushing only when unlocked); the map vote is hidden meanwhile (n006). The option with the most votes wins, Normal without
 * any vote, and Crushing with a single vote counts as Hard. It goes to the game manager as 1 to 4 (+0x6a48), and the match
 * starts 25 s later. Hunter Arena has no such vote. In the test mode m005 the other players' votes are made up, one a second.
 * Switch: U3MP_MM_COOP119=0 -> ec[2] bit 7 (no such vote).
 * n09_d = ec[252..255] (0x20ec840; ec[240..251] are h009's): [0] votes opened | closed << 16, [1] last close: winner | counts
 * of Easy, Normal, Hard, Crushing << 8, 12, 16, 20 (4 bits each) | difficulty written << 28, [2] net game type at the last
 * opening | W+4 at the close << 8 (0xff = no vote), [3] made-up votes | W resets << 16. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define n09_d (X.ec+252)   /* ExtState.ec[252..255] = rw2+0x4450+4*252 = rw2+0x4840 = 0x20ec840 */
EXT static int n09_on(void){return !(X.ec[2]&0x80u);}
EXT static void n09_reset(uintptr_t base){
 if(!n09_on())return;
 uint8_t *W=(uint8_t*)(base+0x17d7784u);W[0]=0;W[1]=0;n09_d[3]+=0x10000u;}
#pragma clang section text="" rodata=""
/* ===== end fixer L n009 ===== */
/* ===== fixer L n010: diagnostics for the script relocatable-module heap (Co-op Adventure crash; the size itself is a builder patch) =====
 * Loader::Start (0x11fe4e5..0x11fe58c) takes module size + 0x120 first-fit from the heap *(0x1da6778): block list from +0x60,
 * node {start, u32 size, +0x10 next}, sentinel +0x20 (its start = heap end), gap = next.start - align128(start + size).
 * Every 32 frames while MP is active the list is walked (read only, at most 8192 nodes):
 * n10_d = ExtState.ea[248..253] (0x20ec030): [0] lowest total free seen, [1] lowest largest gap seen, [2] total free now,
 * [3] largest gap now, [4] blocks now, [5] heap size (+0x80 - +0x78); ea[254] is the tick counter. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define n10_d (X.ea+248)
EXT static void n10_tick(uintptr_t base){
 if(!*(uint8_t*)(base+0x17d5c61u))return;
 if((++X.ea[254]&31u)!=0)return;   /* ea[254]: frame counter */
 uint8_t *h=*(uint8_t**)(base+0x1da6778u);if(!stage_ptr_ok(h))return;
 uint8_t *sent=h+0x20,*n=*(uint8_t**)(h+0x60);uint64_t tot=0,big=0;uint32_t k=0;
 while(n&&n!=sent&&k<8192u){
  if(!stage_ptr_ok(n))return;
  uint64_t end=(*(uint64_t*)n+((uint64_t)*(uint32_t*)(n+8)+0x7fu))&~0x7full;
  uint8_t *nx=*(uint8_t**)(n+0x10);if(!stage_ptr_ok(nx))return;
  uint64_t st=*(uint64_t*)nx;uint64_t g=st>end?st-end:0;tot+=g;if(g>big)big=g;
  n=nx;k++;}
 if(k>=8192u)return;
 n10_d[2]=(uint32_t)tot;n10_d[3]=(uint32_t)big;n10_d[4]=k;n10_d[5]=(uint32_t)(*(uint64_t*)(h+0x80)-*(uint64_t*)(h+0x78));
 if(!n10_d[0]||(uint32_t)tot<n10_d[0])n10_d[0]=(uint32_t)tot;
 if(!n10_d[1]||(uint32_t)big<n10_d[1])n10_d[1]=(uint32_t)big;}
#pragma clang section text="" rodata=""
/* ===== end fixer L n010 ===== */
/* ===== end fixer L region ===== */
/* ===== h008: the smoke of a captured zone gets the team's colour (King of the Hill) =====
 * A zone's smoke is white without an owner, green for the own team (blue for colour-blind players) and red for the other one.
 * The owner (+0x34c) changes only with the event 0x0242cbf2, and without a server that event does not seem to arrive: the HUD
 * showed the capture (+0x350 = capturing team, +0x374 = end of the capture on the clock 0x17b4a90+0x214, +0x37c = seconds),
 * the smoke stayed white. Every 16 frames the zones (objects with the vtable 0x167fe30) are checked. When a capture ended more
 * than 1.5 s ago (450 on the clock) and the zone still has another owner, the helper makes the capturing team the owner and
 * builds the smoke again (0x7b2040). A real event clears +0x374, so both never act on the same capture. The points are not
 * touched.
 * Switch: U3MP_KOTH_OWNER=0 (ec[1] bit 5).
 * h08_d: [0] scans, [1] zones in the last scan, [2] owner changes that were not made here, [3] owners set here, [4] owner |
 * capturing team << 8 | own team << 16 | multiplayer << 24 of the last zone (0xff = -1), [5] its +0x374, [6] the clock, [7]
 * its +0x37c, [8] smoke A there | B << 1 | +0x438 << 2, [9] its address (low 32), [10] last owner set | the one before << 8,
 * [11] objects walked in the last scan, [12] smoke built again after an owner change that had left it, [13] last owner change:
 * owner | same smoke as in that scan << 8. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* ===== fixer H h008 part 1: HUD progress rings drawn grey-white (V636 KOTH shots ours-koth-capturing) =====
 * n007 fixed the byte order, so the ring colour reaching t9_ring / k24_ring is PS3's (KOTH capture: 0x4080d030 = rgb 128,208,48 at
 * alpha 0x40, the team colour of 0x741a10). But both rings are drawn through 0xe42310 with an empty context, i.e. into the queued UI
 * pass, which sRGB-encodes its output (j010: every queued HUD element comes out as the encode of PS3's value; j010 decodes the
 * colours of the sprite draw 0x11b8dd0, but the rings never go through it). So the green came out as encode(0.25 x green + 0.75 x
 * bg): over the dark KOTH walls about (101,126,65), a pale grey-green, where PS3 shows (47..52, 67..81, 22..27). With the rgb
 * decoded (alpha kept, exactly as j10_sprite) the same blend gives about (69,112,30) over a dark wall and matches PS3 within a few
 * levels over mid / bright backgrounds. Applies to the t009 marker rings (KOTH / Turf War / Chain Reaction / Plunder capture rings)
 * and the two k024 HUD rings. Switch U3MP_HUD_RING_DECODE=0 -> ExtState.ec[1] bit6. ec[213] decoded ring colours, ec[214] last
 * input rgb (8-bit each, r<<16|g<<8|b). */
EXT static void h08_ringcol(uint32_t *col){
 if(X.ec[1]&0x40u)return;
 X.ec[213]++;
 uint32_t rgb=0;for(int k=0;k<3;k++){float f=bitsf(col[k])*255.0f;int v=(int)(f+0.5f);if(v<0)v=0;if(v>255)v=255;rgb=rgb<<8|(uint32_t)v;}
 X.ec[214]=rgb;
 col[0]=j10_dec(col[0]);col[1]=j10_dec(col[1]);col[2]=j10_dec(col[2]);}
#define h08_d (X.ec+216)   /* h008 diagnostics in ExtState.ec[216..231] (rw2+0x4450+4*216 = rw2+0x47b0), so no EXT_BSS symbol moves */
static uintptr_t h08_obj[8] EXT_BSS;static uint32_t h08_gen[8] EXT_BSS,h08_chg[8] EXT_BSS;static int32_t h08_own[8] EXT_BSS;static uint32_t h08_end[8] EXT_BSS,h08_fr EXT_BSS;
EXT static int h08_on(void){return u3x_h08_on();}   /* v7.164 C++ */
EXT static int h08_hok(uint8_t *h){   /* particle handle {ptr, gen}: valid */
 return u3x_h08_handle_ok(h);}   /* v7.164 C++ */
EXT static void h08_kill(uintptr_t base,uint8_t *h){   /* 0x7b1a77..0x7b1b28 */
 u3x_h08_kill(base,h);}   /* v7.164 C++ */
/* fixer H h010: v6.38 (Chain Reaction, run baseline-1793314134914971800) had h08_d[0] = 0 for the whole match while MP was on
 * (ec[209] = 3): the scan never started, so one of its two gates failed every time. The local player 0x17cb060+0x370 is the
 * pointer PS4's own 0x7b2040 needs to make the (white) smoke at all, so the failing one is the root, process bucket
 * *(0x1b37610+0x100) (PS4 hands 20 different buckets of 0x1b37610 to the walker: +0xb0 27x, +0x100 25x, +0xd0 23x, +0x1c8 20x,
 * +0x128 10x, ...). h08_d[15] now tells which gate fails. The walker 0x11a4580
 * (pre-order: child handle +0x50, sibling +0x58, parent +0x48, each a pointer to the object pointer; +0x70 must be set) only
 * covers what follows its start, so the scan now climbs from the first non-NULL bucket (or the local player, itself a process)
 * to the top process (parent handle +0x48 empty) and walks the whole tree from there (cap 16384 nodes).
 * h08_d[14] = non-NULL buckets (bit k: +0x100, +0xd0, +0xb0, +0x1c8, +0x128, +0xc8, +0x120, +0xf0, +0xe8, +0x118) | climb depth << 16 |
 * 1 << 24 when the player was the start;
 * h08_d[15] = scans skipped: player invalid (low 16) | no root (high 16). */
EXT static uint8_t *h10_up(uint8_t *p){
 uint8_t **h=*(uint8_t***)(p+0x48);if(!stage_ptr_ok(h))return 0;
 uint8_t *q=*h;return (stage_ptr_ok(q)&&q!=p)?q:0;}
EXT static uint8_t *h10_root(uintptr_t base,uint8_t *pl){
 uint32_t mask=0;uint8_t *st=0;
 static const uint16_t bk[10]={0x100,0xd0,0xb0,0x1c8,0x128,0xc8,0x120,0xf0,0xe8,0x118};   /* buckets PS4 itself hands to 0x11a4580 */
 for(int k=0;k<10;k++){uint8_t *b=*(uint8_t**)(base+0x1b37610u+bk[k]);if(stage_ptr_ok(b)){mask|=1u<<k;if(!st)st=b;}}
 if(!st){st=pl;mask|=1u<<24;}
 uint32_t d=0;for(uint8_t *q;d<64&&(q=h10_up(st));d++)st=q;
 h08_d[14]=mask|d<<16;return st;}
/* n023: the search of h008 never found a zone, because the walk through the game's objects (0x11a4580) stops early. Now the
 * zones register themselves: the builder leads the two calls in their update (0x7b5e2a, 0x7b64e7) through x-stub 0x13a00,
 * which adds the zone to n23_tab (ea[128..143], 8 pointers, each once). h08_tick takes its zones from there, drops entries
 * whose vtable is not 0x167fe30 any more, and frees the places of zones that were not seen in a scan (8 places; Chain Reaction
 * has 5 zones). Test aid U3MP_TERR_TEST=1 (green) or 2 (red), rw2+0x405e bits 3 and 4: a zone that has no owner 10 s after it
 * was first seen gets one, once, so the colour can be checked without a capture.
 * ea[128..159] (0x20ebe50): [0..15] table, [16] registrations, [17] entries dropped, [18] good entries | zones << 8 | places
 * freed << 16 (last scan), [19..26] when each place was first seen, [27] places the test aid has used (bits), [28] owners it
 * set, [29] its last one: owner | place << 8 | own team << 16. */
#define n23_tab ((uint64_t*)(X.ea+128))
EXT static void h08_one(uintptr_t base,uint8_t *p,int32_t team,uint32_t now,uint32_t *seen){
 u3x_h08_one(base,p,team,now,seen);}   /* v7.164 C++ */
/* fixer L n030 (diagnostic, always on, read only): the user's v6.55 Chain Reaction run (baseline-1793344779063727300) shows 8..9
 * territories registered (h08_d[1]), the owner of one going -1 -> 0 = the local team at ~685 s (h08_d[2] = 1, h08_d[4] 0x100ff00)
 * and particle A re-made by the game itself (h08_d[13] = 0: generation changed; no h008 re-make or fallback needed). 0x7b2040 /
 * 0x7b3840 then spawn A / B with the owner colour, written into the particle instance (+0x50..+0x58 = friendly (0.05, 1.5, 0.05),
 * enemy (1.5, 0.05, 0.05), neutral (1.5, 1.5, 1.5), flag +4 |= 8; 0x7b2f1f / 0x7b5060), yet the user saw white smoke. This tells
 * which zone the player stands nearest and what tint its particles really carry:
 * ea[173] nearest slot | owner << 8 | capturing team << 16 | local team << 24 (bytes, 0xff = -1); ea[174] distance (dm, 16 bit)
 * | A valid << 16 | B valid << 17 | A instance flags byte << 24; ea[175] A tint r, g, b (x100, bytes) | B flags << 24; ea[176] B
 * tint r, g, b (x100); ea[177] / ea[178] owners of slots 0..3 / 4..7; ea[179] diag runs | slots owned by the local team << 24.
 * Positions: process locator +0xd0 (territory: 0x7b4c37; the local player is the same object family). Peek `n30=20ebf04:0x1c`. */
/* n30_diag (fixer L n030 placement diagnostics) removed in sw06 (v7.52) for ext code room. */
EXT static void h08_tick(uintptr_t base){
 u3x_ring_tick(base,ol01_print);   /* v7.218 C++ ring tint: list reset, boot.log counts */
 if(!*(uint8_t*)(base+0x17d5c61u)){for(int i=0;i<8;i++){h08_obj[i]=0;n23_tab[i]=0;}return;}
 if((++h08_fr&15u)!=0)return;
 uint8_t *pl=*(uint8_t**)(base+0x17cb060u+0x370);if(!stage_ptr_ok(pl)){h08_d[15]++;return;}
 int32_t team=*(int32_t*)(pl+0x21c);uint32_t now=*(uint32_t*)(base+0x17b4a90u+0x214);
 uint8_t *cand[24];uint32_t nc=0,nt=0,nw=0,nv=0,seen=0,freed=0;
 for(int i=0;i<8;i++){uint8_t *q=(uint8_t*)(uintptr_t)n23_tab[i];if(!q)continue;   /* n023: registered territories */
  if(!stage_ptr_ok(q)||*(uintptr_t*)q!=base+0x167fe30u){n23_tab[i]=0;X.ea[145]++;continue;}
  nv++;cand[nc++]=q;}
 uint8_t *root=h10_root(base,pl);
 if(root){uint8_t *(*next)(uint8_t*,uint8_t*)=(uint8_t*(*)(uint8_t*,uint8_t*))(base+0x11a4580u);
  for(uint8_t *p=root;p&&nw<16384;p=next(p,0),nw++){
   if(!stage_ptr_ok(p)||*(uintptr_t*)p!=base+0x167fe30u)continue;
   int dup=0;for(uint32_t c=0;c<nc;c++)if(cand[c]==p)dup=1;
   if(!dup&&nc<24)cand[nc++]=p;}}
 else h08_d[15]+=0x10000u;
 h08_d[0]++;
 for(uint32_t c=0;c<nc;c++){nt++;h08_one(base,cand[c],team,now,&seen);}
 for(int i=0;i<8;i++)if(h08_obj[i]&&!(seen&(1u<<i))){h08_obj[i]=0;freed++;}   /* n023: not seen in this scan: gone */
 X.ea[146]=nv|nc<<8|freed<<16;
 h08_d[1]=nt;h08_d[11]=nw;}
#pragma clang section text="" rodata=""
/* ===== end fixer H h008 (from fixer L n008) ===== */
/* ===== h009: pictures that PS4's menus do not draw (the "new" mark and others) =====
 * PS4's lists still answer some picture types that its menus (0x641560) have no drawing for, so the place stayed empty:
 *   0x2f  "new": new weapon skins, mods, taunts, emblem layers, character parts and rows of the profile
 *   0x31  equipped and new (weapon list, progress)
 *   0x30  the prestige badge of the records page while it is new (value 1 to 3, table 0x13a6670)
 *   0x24  a map's picture in the friends list and the cinema list
 * Kind 245 at the start of 0x640ac0 (x-stub 0x17980; the stub lets only types 0x24 to 0x31 through) changes the picture in
 * place (0x2c bytes: +0 type, +8 texture, +0x10 value, +0x14 icon id, +0x18 class, +0x1c icon number, +0x24 -1, +0x28 1.0) to
 * one that is drawn:
 *   0x2f -> type 3 with icon-new (0x0c1070e4); 0x31 -> type 3 with icon-check (0x08208d0a); 0x30 -> type 3 with the badge, or
 *   icon-new;
 *   0x24 -> type 2 with the map's texture (map entry +0x10), or the spinner (type 0x10) while it loads.
 * In place is safe, because the callers pass a copy made for the draw. An icon that is missing in the UI table leaves the
 * picture as it was. The turning glow behind "new" is not drawn. The other types without a drawing are on no page, or have
 * their own answer.
 * Switch U3MP_NEW_ICON119=0 -> ExtState.ec[1] bit 7; U3MP_NEW_ICON119_STUB=0 leaves the stub out.
 * h09_d = ec[240..251] (0x20ec810): [0] new, [1] equipped and new, [2] badge and new, [3] map pictures, [4] map picture not
 * loaded, [5] icon missing, [6] one bit (type - 0x24) for every type seen, [7] last map id, [8] other types without a drawing
 * (0x25..0x27, 0x29, 0x2b, 0x2c), [9] last of those, [10] calls past the stub's check, [11] last map name hash (h*31+c). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define h09_d (X.ec+240)
/* w008 (switch U3MP_TAB_BOX_PS3COL=0 -> byte rw2+0x405f bit 6 = eb[3] bit 30): the colour of the tab boxes that h015 draws as
 * PS4's plain box (type 0x1b). PS3 multiplies the tab's colour with a gradient picture. Without that picture the box of the
 * selected tab came out grey and the others nearly black. One item colour (+0x24), W08_ITEM = 0xa09ca4ae, brings both close to
 * PS3's average: 0x80808080 (selected) becomes alpha 0x50 with rgb (0x4e, 0x52, 0x57), 0xa0000000 (the others) black with
 * alpha 0x64. Only a white item colour is replaced. The box has one flat colour, without the gradient. */
#define W08_ITEM 0xa09ca4aeu
/* fixer L n028: the HUD popup 0xc22f70 draws a rank-up's badge as a layout item of type 0x29 (0xc24313: value = the entry word
 * +0x2c = rank | prestige << 16 | flag << 31) through 0x640ac0 / 0x63d6f0, PS3 f_25d740 case 41. PS4's item draw 0x641560 has no
 * case 0x29, so M1 (v6.53, MEDAL_TEST=3) showed "RANK UP" with no badge in all 8 pushes (n25[0] = 0: nothing was ever bound).
 * Menu sources already answer type 2 through rank_icon_as_texture; this item never passes a source. Here (h009's 0x640ac0 stub,
 * before the copy) a type-0x29 item becomes type 2 with the rank art named exactly as rank_icon_as_texture / the HUD (0xc230d4)
 * name it ("ranks/prestige-<rank+1>" for prestige 1..3 (1..5 with Legacy), else "ranks/<rank+1>"), from the vtex dict 0x1b31128.
 * Not loaded: the item stays 0x29 (the popup itself waits for "ranks/%i" at 0xc23248 before it draws). U3MP_HUD_RANK_ITEM=0
 * (ExtState ea[170] bit0, set by the builder) turns it off. ea[171] = items converted | misses << 16, ea[172] = last value. */
EXT static int h09_layout(uintptr_t base,ProfileState *s,uint64_t *r){return u3x_item_layout(base,(void*)s,r);}   /* r2 G61 */
#pragma clang section text="" rodata=""
/* ===== end fixer H h009 ===== */
/* ===== h011: the map's card on the matchmaking page: picture as large as the card, both texts inside it =====
 * The name and the mode stand in the card's corners. PS4 kept the picture's shape (2:1), so it was lower than the card and the
 * texts stood above and below it. On PS3 the picture fills the card and shows the middle of the texture.
 * Only for this card's picture (answered by mmv_source, marked with 'H11C' at +0x10):
 *   - kind 246 at the start of 0x63d6f0 (w003's stub) gives the picture (+0x3c / +0x40) the card's width and height and notes
 *     at +0x14 which share of the texture to show (shape of the card / shape of the texture);
 *   - kind 230 at 0x64228e (l001's stub) shows that share from the middle: u from 0.5 - share/2 to 0.5 + share/2, or v for a
 *     taller card.
 * Switch U3MP_MM_CARD119=0 -> ExtState.ec[1] bit 8 (rw2+0x4455 bit 0). Needs w003's stub (U3MP_TAB_BOX119_STUB) and l001's
 * (U3MP_BADGE_LAYERS); both are on by default. h11_d = ec[160..163] (0x20ec6d0): [0] cards sized, [1] pictures cropped, [2]
 * last card width | height << 16, [3] last share (float bits). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define H11_MAGIC 0x43313148u   /* 'H11C' */
#define h11_d (X.ec+160)
EXT static void h11_tag(int32_t *ev){if(!(X.ec[1]&0x100u)&&ev[2]==2){ev[6]=(int32_t)H11_MAGIC;ev[7]=0;}}
EXT static void h11_card(uint64_t *r){
 uint8_t *it=(uint8_t*)r[7];const uint32_t *rc=(const uint32_t*)r[3];
 if((X.ec[1]&0x100u)||!w03_ok(it)||*(uint32_t*)it!=2u||*(uint32_t*)(it+0x10)!=H11_MAGIC||!w03_ok(rc))return;
 uint8_t *tx=*(uint8_t**)(it+8);if(!stage_ptr_ok(tx))return;
 int32_t tw=*(int32_t*)(tx+0x14),th=*(int32_t*)(tx+0x18);uint32_t w=rc[2],h=rc[3];
 if(tw<=0||th<=0||!f_lt(0,w)||!f_lt(0,h))return;
 uint32_t share=f_div(f_mul(w,f_i2f(th)),f_mul(h,f_i2f(tw)));   /* (w / h) / (tw / th) */
 *(uint32_t*)(it+0x3c)=w;*(uint32_t*)(it+0x40)=h;*(uint32_t*)(it+0x14)=share;
 h11_d[0]++;h11_d[2]=((uint32_t)f_trunc(w)&0xffffu)|(uint32_t)f_trunc(h)<<16;h11_d[3]=share;}
EXT static void h11_uv(uint64_t *r){
 uint8_t *vt=(uint8_t*)r[3],*lay=(uint8_t*)r[4];
 if((X.ec[1]&0x100u)||!stage_ptr_ok(lay)||*(uint32_t*)lay!=2u||*(uint32_t*)(lay+0x10)!=H11_MAGIC||!w03_ok(vt))return;
 uint32_t share=*(uint32_t*)(lay+0x14);if(!f_lt(0,share))return;
 int vcrop=f_lt(F_ONE,share);uint32_t q=vcrop?f_div(F_ONE,share):share;   /* shown part of v (rect taller) or of u */
 uint32_t lo=f_sub(0x3f000000u,f_mul(q,0x3f000000u)),hi=f_add(0x3f000000u,f_mul(q,0x3f000000u));
 for(int k=0;k<4;k++){uint32_t *c=(uint32_t*)(vt+0x40*k+(vcrop?0x10:0xc));
  if(*c==0)*c=lo;else if(*c==F_ONE)*c=hi;}
 h11_d[1]++;}
#pragma clang section text="" rodata=""
/* ===== end fixer H h011 ===== */
/* ===== fixer H h013 ===== tab-strip boxes invisible although w003 draws them
 * Run g7a2 (v6.40, peek w03=2140f60): w03_d[0] (type-0x2d items at 0x63d6f0) and [3] (box quads issued through 0xe42310 with the
 * caller's draw object) climb together on every tab page (Loadouts / Emblem / Net Profile), [1] gate-off, [2] bad pointer and
 * [4] no texture stay 0; the gate ea[240] = 0x1c (bit2 set). So the quads are issued and still nothing shows.
 * Default (mode 2): the box goes through PS4's own type-3 item draw. U3MP_TAB_BOX_NATIVE=0 (ec[1] bit10) keeps w003's quad (mode 0);
 * U3MP_TAB_BOX_CYCLE=1 (ec[1] bit9) cycles the modes every 4 s (ec[172] = mode, frame counter ec[173]) for a one-run comparison:
 * 0 = w003 as is (immediate, caller's draw object); 1 = draw object 0 (PS4's queued UI pass, as i003's cinema
 * panel); 2 = the item becomes PS4's own type-3 stretched icon (class 0, id 0x6e9d9193 general/menu/gradient-bar, +0x10 = 0x80:
 * 0x640ac0 sizes it to the box and takes the material, 0x641560 draws it with draw x item colour like every visible menu icon);
 * 3 = mode 0 with an opaque magenta colour (visible = blend/colour problem; invisible = position/order problem).
 * ec[164..171] mirror w03_d[0..7]; ec[174] = mode-2 conversions; ec[175] = last draw object was non-null.
 * h014 (v6.41 run g7d: mode 2 converted ~180 items/s, boxes still invisible): mode 3 is now an UNTEXTURED opaque magenta quad
 * (texture 0) on the w003 path; ec[176] = gradient-bar class-0 index | 0x80000000 once, ec[177..186] = its 40-byte table entry,
 * ec[187..188] = the material 0x11b89b0 returns, ec[189..196] = its first 32 bytes. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static uint32_t h13_mode(void){uint32_t m=(X.ec[1]&0x200u)?((X.ec[173]/240u)&3u):(X.ec[1]&0x400u)?0u:2u;X.ec[172]=m;return m;}
/* h014: at 0x63d6f0's entry the tab icon's laid-out size (the texture's, from 0x6413eb) becomes the cell box kept in +8 / +0xc, so
 * 0x63d6f0 places it at the cell and 0x641560's plain type-3 quad (0x6424f8: x + w, y + h, uv 0..1) fills the cell, as PS3 f_25d740
 * case 0x2d draws the box at the item's laid-out size (= the box, f_25ce40 case 45). v6.41's 0x80 "stretched" icon instead fits the
 * texture's aspect inside the box (0x642329 / 0x6428c8), which gave the small offset rectangles. U3MP_TAB_BOX_FLIP=1 (ec[1] bit11)
 * stores a negative height: 0x63d6f0 then puts y at the cell's bottom and the quad runs upwards, i.e. PS3's 180-degree gradient
 * (item flags 2) for the vertical direction (opt-in: a renderer that culls the reversed quad would hide the box). */
EXT static void h14_size(uint64_t *r){
 uint8_t *it=(uint8_t*)r[7];
 if(!w03_ok(it)||*(uint32_t*)it!=3u||*(uint32_t*)(it+0x14)!=0x6e9d9193u||*(uint32_t*)(it+0x18)!=0)return;
 uint32_t bw=*(uint32_t*)(it+8),bh=*(uint32_t*)(it+0xc);if(!f_lt(0,bw)||!f_lt(0,bh))return;
 *(uint32_t*)(it+0x3c)=bw;*(uint32_t*)(it+0x40)=(X.ec[1]&0x800u)?(bh^0x80000000u):bh;X.ec[198]++;}
#pragma clang section text="" rodata=""
/* fixer H h015: v6.42 (run g7g): with h014 the plain type-3 icon was sized to the cell (ec[198] = ec[174], ec[197] = 0x0028xxxx, cell
 * widths per tab page) and still nothing showed, like w003's own quad: both issue the quad through 0xe42310 with the caller's draw
 * object. v6.41's stretched icon (0x642329 -> 0x6428c8) did show, but that path clamps the quad to the texture's native size
 * (w > tex w -> centred at tex w; h likewise), hence the small rectangles. PS4's own box item, type 0x1b (the list row highlight,
 * 0x5b9eba; the vote title box 0x5f9175), is laid out at exactly the box (0x640ac0 case 0x1b = the default: size = box) and drawn
 * at that size with draw colour x item colour (0x645519 -> 0x63ca10, material slot 0xa) on the same pages where it is visible.
 * So the 0x2d tab box becomes type 0x1b, everything else unchanged: cell size and placement by the native code, PS3's colours
 * (0x80808080 selected / 0xa0000000 others / the 4 px rule). Deviation: no gradient-bar texture (0x1b is PS4's box look).
 * U3MP_TAB_BOX_TEX=1 (ec[1] bit12) keeps h014's textured type-3 route instead. ec[199] counts the conversions. */
/* ===== end fixer H h013 ===== */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* fixer L n021 (DIAGNOSTIC, builder opt-in U3MP_LPROBE_LOG=1, absent from default builds): per-object light-probe lookups.
 * The object light-env builder calls BlendLightProbe 0xf82290 at 0xf8004b with rdx = &pos (rbp-0x4a0, copied from object +0), the
 * object (r15), the level array, and the result SH lands at rbx+0x50..; at 0xf80050 (right after the call) x-stub 0x13b00 calls
 * kind 244 sub 2 with r10 = rbx and r9 = r15 (the object); r[9] is the caller's rbp. Each call appends a 16-word record to the ring n21_ring (32 records, peek n21=20e90f0:0x810):
 * [0] seq, [1..3] position x/y/z (float bits), [4] *(rbp-0x534), [5] *(rbp-0x538) (the call's two outputs), [6..13] rbx+0x50..0x6f
 * (first two output vectors, float bits), [14] object low 32 bits, [15] *(u32*)(object+0x30) (override count). n21_hdr: [0] next
 * index, [1] total calls. */
/* storage: ExtState.rrx (+0x10f0, unused since b010) = image 0x20e90f0: hdr = 4 words, ring = 32 records from +0x10 */
#define n21_hdr ((volatile uint32_t*)&X.rrx[0][0])
#define n21_ring ((volatile uint32_t*)&X.rrx[0][0x10])
EXT static void n21_log(uintptr_t base,uint64_t *r){
 uint8_t *fp=(uint8_t*)r[9],*env=(uint8_t*)r[1];(void)base;
 if(!fp||!env)return;
 uint32_t i=n21_hdr[0]&31u;volatile uint32_t *e=n21_ring+i*16u;
 e[0]=n21_hdr[1];
 for(int k=0;k<3;k++)e[1+k]=*(uint32_t*)(fp-0x4a0+k*4);
 e[4]=*(uint32_t*)(fp-0x534);e[5]=*(uint32_t*)(fp-0x538);
 for(int k=0;k<8;k++)e[6+k]=*(uint32_t*)(env+0x50+k*4);
 e[14]=(uint32_t)r[2];e[15]=r[2]?*(uint32_t*)((uint8_t*)r[2]+0x30):0;
 n21_hdr[0]=i+1;n21_hdr[1]++;}
/* h020 (diagnostics, U3MP_UI_BIND_DIAG=1 = ec[1] bit 13; not built by default): in which list the dark menu icons (h016) are
 * drawn. Kind 247 at 0xe90050 looks at every texture that a UI material uses (r8 = textures, r9d = count) and finds out who
 * draws: a menu directly, the list for the UI (packet +0x8a0), the list for the HUD (packet +0x8a8) or another one. It counts
 * sRGB and other textures (word 1, bits 26..29: 9 = sRGB) for each and changes nothing.
 * ec[177] calls, [178] direct, [179] UI list, [180] HUD list, [181] other lists, [182] last direct caller, [183] last unknown
 * caller, [184]/[185] direct sRGB / other, [186]/[189] UI list sRGB / other, [190]/[191] HUD list, [192]/[193] other lists,
 * [194] last sRGB word 1 of the UI list, [195] of the HUD list, [196] type 3 textures. */
EXT static int h20_bind(uintptr_t base,uint64_t *r){
 if(!r||!(X.ec[1]&0x2000u))return 0;
 uintptr_t lo=(uintptr_t)r,hi=lo+0x40000u;
 uintptr_t f=(uintptr_t)r[9];X.ec[177]++;
 if(f<=lo||f>=hi||(f&7u))return 0;
 uintptr_t f1=*(uintptr_t*)f;if(f1<=lo||f1>=hi||(f1&7u))return 0;
 uintptr_t f2=*(uintptr_t*)f1;if(f2<=lo||f2>=hi||(f2&7u))return 0;
 uint32_t ret2=(uint32_t)(*(uintptr_t*)(f2+8)-base),dec=ret2;int cls=3;
 if(ret2!=0xe400a8u){cls=0;X.ec[178]++;X.ec[182]=ret2;}
 else{uintptr_t g=f2;
  for(int k=0;k<6;k++){uintptr_t g2=*(uintptr_t*)g;if(g2<=g||g2>=hi||(g2&7u))break;
   uint32_t rr=(uint32_t)(*(uintptr_t*)(g2+8)-base);g=g2;
   if(rr==0xeef1c9u){cls=1;break;}
   if(rr==0xc1aff0u||rr==0xc1b11fu){cls=2;break;}
   dec=rr;}
  if(cls==1)X.ec[179]++;else if(cls==2)X.ec[180]++;else{X.ec[181]++;X.ec[183]=dec;}}
 uint32_t si=cls==0?184u:cls==1?186u:cls==2?190u:192u,ui=cls==0?185u:cls==1?189u:cls==2?191u:193u;
 uint32_t n=(uint32_t)r[2];uintptr_t *arr=(uintptr_t*)r[3];
 if(!arr||((uintptr_t)arr&7u)||n>32u)return 0;
 for(uint32_t i=0;i<n;i++){uintptr_t o=arr[i];if(!o||(o&7u))continue;
  uint32_t ty=*(uint32_t*)o&3u;if(ty!=2u&&ty!=3u)continue;
  if(ty==3u)X.ec[196]++;
  uintptr_t tp=*(uintptr_t*)(o+8);if(!tp||(tp&3u))continue;
  uint32_t w1=*(uint32_t*)(tp+4);
  if(((w1>>26)&0xfu)==9u){X.ec[si]++;if(cls==1)X.ec[194]=w1;else if(cls==2)X.ec[195]=w1;}
  else X.ec[ui]++;}
 return 0;}
/* fixer H h021: Pause > Options in an MP match (and the MP lobby's Options) showed Bluepoint's "Credits" button, which starts the
 * single-player credits roll over the match (tester g7q2: magenta-tinted view). PS4 PAGE_OPTIONS 0xc7597732 has 6 static buttons
 * (Gameplay, Controls, Video, Audio, Language, Credits = BUTTON_OPTIONS_CREDITS 0xfd994eee -> PAGE_CREDITS); PS3 1.19's
 * PAGE_OPTIONS (the page its in-match pause and lobby open too; PS3 has no PAGE_INGAME_OPTIONS) has Gameplay, Camera, Buttons,
 * Video, Audio, Language and no Credits button or page anywhere in menu.bin (PS3 credits: the front-end |T| prompt only).
 * Hidden like a011 / j002 hide static buttons: the widget gets a datasource (type 21, enum 0xcf = exempt from the dispatcher's
 * MP gate, so it also answers in SP, tag 0x4c414821) whose op 8 answers 0 and op 1 "" while the MP-active byte 0x17d5c61 is
 * set; in SP op 8 answers 1 and op 1 the button's own text (MENU_CREDITS 0x2a6891c3), so Bluepoint's single-player Options keep
 * it. Switch U3MP_OPTIONS_CREDITS=1 (ec[1] bit14) shows it in MP too. Diagnostics ec[215] (unused before): low 16 bits widgets
 * retagged, high 16 bits hidden answers (op 8 in MP). */
EXT static void h21_retag(uint8_t *page){
 if(*(uint32_t*)(page+8)==0xda1f28d9u){uint8_t *c1=*(uint8_t**)(page+0x48);uint8_t *i1=c1?*(uint8_t**)(c1+8):0;if(i1&&*(uint32_t*)c1==1&&*(uint32_t*)(i1+0x34)==0x58){*(uint32_t*)(i1+0x34)=0xcf;*(uint32_t*)(i1+0x40)=EU_TAG;}return;}
 if(*(uint32_t*)(page+8)!=0xc7597732u)return;
 uint8_t *col=*(uint8_t**)(page+0x48);if(!col)return;uint32_t n=*(uint32_t*)col;uint8_t *items=*(uint8_t**)(col+8);
 if(!items||n>64)return;
 for(uint32_t j=0;j<n;j++){uint8_t *it=items+j*0x68;
  if(n==6&&j==5)eu_row=it;
  if(n==6){*(uint32_t*)(it+0x30)=21;*(uint32_t*)(it+0x34)=0xcf;*(uint32_t*)(it+0x40)=0x4c414830u+j;X.ec[215]++;}}}   /* x037 */
__attribute__((section(".text.ext"),noinline)) static int rpm_source(uintptr_t base,int32_t *event,ProfileState *s);
EXT static int h21_source(uintptr_t base,int32_t *event,ProfileState *s){
 uint8_t *source=*(uint8_t**)((uint8_t*)event+0x98);if(!source||*(uint32_t*)(source+0x1c)!=0x4c414821u)return 0;
 int hide=base&&*(volatile uint8_t*)(base+0x17d5c61u)!=0&&!(X.ec[1]&0x4000u);
 if(event[0]==8){event[1]=hide?0:1;if(hide)X.ec[215]+=0x10000u;}
 else if(event[0]==1)set_text(event,hide?"":text(base,s,0x2a6891c3u));
 else if(event[0]==6)event[1]=-1;
 return 1;}
/* h022 (h016): the weapon, booster, kickback and mod pictures of the lobby's pages were too dark. They are drawn with the
 * HUD's list, so w001 took them for HUD pictures and left the sRGB mark in. The HUD's list has no conversion at the end for
 * menus, so there the mark must go. While the gate bit (ec[1] bit 15) is set, the builder's stub treats that list as a menu
 * (counted in ea[241]):
 *   A (U3MP_MENU_HUDLIST_RAW=0 = ec[1] bit 16 turns it off): multiplayer is on (0x17d5c61) and no match runs (0x17d1868 is not
 *   2);
 *   B (U3MP_MENU_HUDLIST_MATCH=0 = ec[1] bit 17 turns it off): in a match while a loadout page is open. The HUD of the match
 *     uses the same list, so B is only for those pages.
 * Since v7.36 the builder's stub (x-stub 0x13580) decides B itself at the moment of drawing: the tick came one frame late, and
 * the icons were dark for the first frames of Pause > Loadout. The tick sets the bit only for A.
 * While a page is leaving (menu state 8) it is still drawn but one place further up the stack, so both look there too; in
 * state 0 there is no page. The bit stays H22_TAIL ticks longer after B, for draws that were queued before. */
#define H22_TAIL 3
static uint8_t h22_tail EXT_BSS;
EXT static void h22_tick(uintptr_t base){
 uint32_t mp=*(volatile uint8_t*)(base+0x17d5c61u)!=0,on=0;
 if(mp&&!(X.ec[1]&0x10000u)&&*(volatile uint32_t*)(base+0x17d1868u)!=2u)on=1;   /* A; B is the builder's draw-time gate stub */
 if(mp&&(X.ec[1]&0x20000u)&&*(volatile uint32_t*)(base+0x17d1868u)==2u){
  uint8_t *m=(uint8_t*)(base+0x17bd080u);uint32_t st=*(volatile uint32_t*)(m+8);int32_t d=*(volatile int32_t*)(m+0xdb0);int hit=0;
  if(st==8u)d++;
  if(st&&d>=0&&d<160)for(int32_t i=0;i<=d&&!hit;i++){uint8_t *pg=*(uint8_t**)(m+0x8b0+(int64_t)i*8);uint32_t id=pg?*(uint32_t*)(pg+0x10):0;
   hit=id==0xfa6a54c4u||id==0x3192a5eau||id==0x6d627b29u||id==0x35957e36u||id==0x59d14afbu||id==0x8da23252u||id==0xba7ae3b4u||id==0x554fbe06u;}
  if(hit)h22_tail=H22_TAIL;else if(h22_tail){h22_tail--;on=1;}
 }else h22_tail=0;
 if(on)X.ec[1]|=0x8000u;else X.ec[1]&=~0x8000u;}
#pragma clang section text="" rodata=""
/* ===== n022: Find Game crashed with the co-op playlists (read of 0x58 at 0x74dca4) =====
 * The matchmaking page looks up the picked playlist with 0x73f7d0 and does not test whether it found one. While the LAN byte
 * 0x17d5c60 is set, that lookup only finds playlists whose co-op word (+0x28) equals the co-op byte 0x17d6065. Offline mode
 * runs with the LAN byte set and the co-op byte 0, so Co-op Arena, Adventure and Shade Survival (playlists 7, 9 and 10) were
 * not found. 0x73f7d0 is used in 36 places, so the builder changes the test itself (0x73f813, x-stub 0x13a80): while ea[118]
 * is set, the co-op word does not count, as online. n22_tick sets ea[118] every frame: offline mode and the switch on. LAN
 * Party and online stay as they are.
 * Switch: U3MP_MM_COOPLIST119=0 -> byte rw2+0x405e bit 2 (eb[3] 0x40000): no stub, flag never set.
 * Diagnostics (0x20ebe28): ea[118] flag, ea[119] lookups that did not count the co-op word, ea[120] playlist (profile +0x774),
 * ea[121] LAN byte | co-op byte << 8 | onb_mode << 16 | multiplayer byte << 24. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
EXT static void n22_tick(uintptr_t base){
 X.ea[118]=(!(X.eb[3]&0x40000u)&&onb_mode==2)?1u:0u;
 uint8_t *pobj=*(uint8_t**)(base+0x17dd610u);
 X.ea[120]=pobj?*(uint32_t*)(pobj+0x774):0;
 X.ea[121]=(uint32_t)*(uint8_t*)(base+0x17d5c60u)|(uint32_t)*(uint8_t*)(base+0x17d6065u)<<8|(uint32_t)onb_mode<<16|(uint32_t)*(uint8_t*)(base+0x17d5c61u)<<24;
 n24_tick(base);}   /* fixer L n024 */
#pragma clang section text="" rodata=""
/* ===== end fixer L n022 ===== */
/* ===== fixer L n024: opt-in medal popup test aid (w007 verification without kills) =====
 * w007 (medal coins sRGB in the HUD pass) was never seen in a match: a medal needs kills or a treasure chest, and in every run
 * with w01 peeks the medal gate counter ea[242] rose only on PAGE_MULTIPLAYER_MEDALS (0xc98ee52a) in the lobby. The game's own
 * medal popup push is 0x5ae240(local player 0..1, medal index, show points): it builds the popup entry from the medal record
 * (DC 0x980d6543, 0x48 bytes: +0 id, +0x10 flags, +0x18 vtex name "net-medals/...", +0x20 points) and hands it to the HUD queue
 * 0xc22cb0 (callers 0x5ae1d2 in the medal counter 0x5adca0, 0x5aea87 in the per-player event 0x5ae4e0). It only displays:
 * no stats, no XP. With U3MP_MEDAL_TEST=1 (rw2+0x405e bit5 = eb[3] 0x200000), once a match runs (0x17d1868 == 2, MP byte, local
 * player set) the helper calls it 15 s in with the record named "...three-medal-pickup" (the shots/v632 pair), then every 12 s
 * with the next records (indices 0, 1, 2, ...), 8 popups per match. The popup, its coin and its text are then the game's own,
 * drawn exactly as for a real award.
 * ea[158] = popups pushed this match (low 16, max 8) | last medal index << 16, ea[159] = last vtex name hash (h*31+c);
 * ea[123] = match start clock (0 outside a match), ea[124] = next record index for popups 2..8. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static const char n24_tmp[]="/three-medal";   /* fixer L n028: record 126 "net-medals/three-medal" (no record names three-medal-pickup) */
EXT static void n24_medal(uintptr_t base){
 if(!(X.eb[3]&0xa00000u))return;   /* n025: also runs (match clock ea[123]) for the rank test alone */
 int inm=*(uint8_t*)(base+0x17d5c61u)&&*(uint32_t*)(base+0x17d1868u)==2u&&stage_ptr_ok(*(void**)(base+0x17cb060u+0x370));
 uint32_t now=*(uint32_t*)(base+0x17b4a90u+0x114);
 if(!inm){X.ea[123]=0;return;}
 if(!X.ea[123]){X.ea[123]=now|1u;X.ea[124]=0;X.ea[158]&=0xffff0000u;return;}
 if(!(X.eb[3]&0x200000u))return;   /* medal popups only with bit5 */
 uint32_t n=X.ea[158]&0xffffu;if(n>=8)return;
 if((int32_t)(now-(X.ea[123]&~1u))<(int32_t)(4500u+n*3600u))return;   /* 15 s, then every 12 s (clock 300/s) */
 uint8_t *t=((uint8_t*(*)(uint32_t))(base+0x11f2e30u))(0x980d6543u);if(!t)return;
 uint32_t cnt=*(uint32_t*)t;uint8_t *rec=*(uint8_t**)(t+8);if(!cnt||!rec)return;
 uint32_t idx=0xffffffffu;
 if(n==0){for(uint32_t i=0;i<cnt;i++){const char *nm=*(const char**)(rec+(size_t)i*0x48+0x18);if(!nm)continue;
   const char *q=nm;while(*q&&q<nm+64)q++;size_t L=(size_t)(q-nm),M=sizeof(n24_tmp)-1;
   if(L>=M){size_t k=0;while(k<M&&nm[L-M+k]==n24_tmp[k])k++;if(k==M){idx=i;break;}}}}
 if(idx==0xffffffffu){   /* fixer L n028: records 0..~50 have an empty icon name (the popup then draws a blank coin): skip them */
  for(uint32_t g=0;g<cnt;g++){uint32_t k=X.ea[124]++%cnt;const char *q=*(const char**)(rec+(size_t)k*0x48+0x18);if(q&&*q){idx=k;break;}}
  if(idx==0xffffffffu)return;}
 const char *nm=*(const char**)(rec+(size_t)idx*0x48+0x18);
 uint32_t h=0;if(nm)for(const char *q=nm;*q&&q<nm+64;q++)h=h*31+(uint8_t)*q;
 ((void(*)(int32_t,uint32_t,uint32_t))(base+0x5ae240u))(0,idx,1u);
 X.ea[158]=(n+1)|idx<<16;X.ea[159]=h;}
#pragma clang section text="" rodata=""
/* ===== end fixer L n024 ===== */
/* ===== fixer L n025: rank-up / prestige popup badges at PS3 brightness, and a rank-up test aid =====
 * The HUD popup 0xc22f70 that shows medals also shows rank-ups: entry id 0xc2e4ad43, pushed by 0x7abe9c..0x7abf0f with the word
 * +0x2c = new rank (low 16) | prestige byte (player +0x598) << 16 | (+0x598 > 0xff) << 31. Its badge is a vtex fetched by name
 * (0xc23248): "ranks/%i" (rank + 1) or, for a prestige byte 1..3, "ranks/prestige-%i". Like the medal coins (w007) these are
 * UNORM DXT5 drawn in the encoding HUD pass, so they come out one sRGB encode too bright (ranks/10.dds raw median 74,77,57 would
 * show as about 152,155,132). w007's gate (now x-stub 0x13980) takes "ranks/..." objects while ea[240] bit5 is set: here,
 * every frame, when player 0's current HUD popup (*(0x1805fa0+0x228) +0x2b8) is a rank-up (U3MP_HUD_RANK_SRGB=0 = rw2+0x405e
 * bit6 turns it off). Other in-match rank icons (scoreboard) are left alone: no PS3 / ours pair shows them too bright.
 * Test aid U3MP_MEDAL_TEST=2 (bit7; =3 = medals and ranks): in a match, 21 s in and then every 12 s, a rank-up popup is pushed
 * as 0x7abf0f does: ranks 10, 20, 30, 50, 80, then prestige 1, 2, 3 (display only: no XP, no rank change).
 * ea[165] rank objects taken by the gate (asm), ea[166] frames with a rank-up popup current, ea[167] rank popups pushed this
 * match, ea[168] last word pushed. Peek `n25=20ebee4:0x14` (ea[165..169]). */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* x045: scoreboard level. Player +0x204 = member data byte +0xe + local index (0x7273f.., 1 when no data), which 0x74c980 fills from
 * 0x662760. That data can be built before the profile is loaded or wiped by the session reset, so in a match rebuild it (which also
 * sends it to the others) when it is missing or differs. Every 2 s, at most 8 times. ea[62] next time, ea[63] rebuilds. */
/* x053: a guest's level can be stored as 0 before its member data arrives (0x727440 race, inferred). Fill zeros only: player +0x204 and both score snapshots. */
EXT static void x53_levels(uintptr_t base){u3x_x53_levels(base);}   /* r2 S06 */
EXT static void x45_level_tick(uintptr_t base){
 uint32_t now=*(uint32_t*)(base+0x17b4a90u+0x114);
 if((int32_t)(now-X.ea[62])<0)return;
 X.ea[62]=now+600;
 x53_levels(base);
 uint8_t *ms=(uint8_t*)(base+0x17d6420u);
 uint32_t real=(uint32_t)((int(*)(void*,int))(base+0x662760u))(0,0);
 if(*(uint32_t*)(ms+0x12f0)==0x40&&ms[0x12f4+0xe]==(uint8_t)real)return;
 if(X.ea[63]>=8)return;X.ea[63]++;((void(*)(void))(base+0x74c980u))();}
/* x061: Elimination round clock. A new round restarts the time limit (+0x66ec, read at 0x725949) and drops the old deadline. */
/* x061: PS3 0x322408: an Elimination restart moves the net clock (0x17d5c58+0xc, read by the HUD 0xc3ac17) to the new round start (+0x66ec, stamped by 0x73b86c); PS4 dropped it. */
EXT static void x61_round_clock(uintptr_t base){   /* v7.114 C++ */
 u3x_round_clock((const uint8_t*)(base+0x17cb060u),(void**(*)(uint32_t))(base+0x11f2bf0u),(uint32_t*)(base+0x17d5c58u+0xc));}
/* x072: gives the weapons their skins. PS4 still lists every weapon that waits for one (mgr+0x74e0, 64 {handle, id}, filled by
 * 0xd48d00 and 0xd49270) and can apply it (0xd4c510), but nothing went through the list, so no skin ever showed. */
static ProfileState *x72_s EXT_BSS;static uint32_t x72_done EXT_BSS;
EXT static void x72_set(ProfileState *s){x72_s=s;}
EXT static void x87_apply(uintptr_t base,uint8_t *o){u3x_skin_material_apply(base,o);}   /* x087; r2 S08 C++ */

/* emblem / hat report emb_rep119 + hd_rep (/data/u3-emblem-report.txt) removed in sw01 (v7.42) for ext code room; see scratch/hat-colour, scratch/wall-emblem-test. */
/* ===== end report ===== */
/* x099: spawn path log. Natives run on script fibers, so they only append to memory; the tick writes the file. */
static uint32_t sr_tot EXT_BSS,sr_cnt[16] EXT_BSS,sr_len EXT_BSS,sr_done EXT_BSS;static uint64_t sr_seen[16][8] EXT_BSS;static char sr_buf[6000] EXT_BSS;
static char *sr_hex(char *q,char *e,uint64_t v){static const char h[]="0123456789abcdef";int s=60;while(s>0&&!(v>>s))s-=4;for(;s>=0&&q<e;s-=4)*q++=h[(v>>s)&15];return q;}
EXT static void sr_log(uintptr_t b,const char *n,uint32_t i,int32_t c,uint64_t *v,int64_t r,int find){
 if(i>=16)return;if(sr_len>sizeof(sr_buf)-200){sr_len=0;sr_tot=1;}   /* ring: the newest lines survive; sr_tot = wrapped */
 uint64_t a0=c>0?v[0]:0,a1=c>1?v[1]:0;
 if(!find){uint64_t rr=(uint64_t)r<256?(uint64_t)r:256,h=(a0*0x100000001b3ull^a1)*0x100000001b3ull^rr;h|=1;
  for(int k=0;k<8;k++){if(sr_seen[i][k]==h)return;if(!sr_seen[i][k]){sr_seen[i][k]=h;goto sr_new;}}return;sr_new:;}
 char *q=sr_buf+sr_len,*e=q+170;q=fmt_int(q,e,*(int32_t*)(b+0x17b4a90u+0x214),0);q=fmt_append(q,e," ");q=fmt_append(q,e,n);
 q=fmt_append(q,e," a0=");q=sr_hex(q,e,a0);q=fmt_append(q,e," a1=");q=sr_hex(q,e,a1);q=fmt_append(q,e," ret=");q=sr_hex(q,e,(uint64_t)r);
 if(find==1&&a0){uint8_t *sp=((uint8_t*(*)(uintptr_t,uint32_t))(b+0x10ec0c0u))(b+0x1afcf10u,(uint32_t)a0);
  q=fmt_append(q,e," find=");q=fmt_int(q,e,sp!=0,0);if(sp){q=fmt_append(q,e," flags=");q=sr_hex(q,e,*(uint16_t*)(sp+0x50));}}
 *q++='\n';sr_len=(uint32_t)(q-sr_buf);}
/* ldn01 (London draw-gate diagnostic, kinds 82..87) removed in v7.40 for ext code room; see scratch/london. */
EXT static void sr_flush(void){ProfileState *s=x72_s;static uint32_t t EXT_BSS;if(!s||++t%300||sr_len==sr_done)return;sr_done=sr_len;
 int64_t fd=plat_open(s,PLAT_DATA_DIR "/u3-spawn-report.txt",0x601,0600);if(fd<0)return;
 plat_write(s,(int)fd,sr_buf,(uint64_t)(sr_tot?sizeof(sr_buf)-200:sr_len));plat_close(s,(int)fd);}
EXT static void mm_start_tick(uintptr_t base,ProfileState *s){u3x_mm_start_tick(base,s);}   /* v7.213 C++ (G36) */

/* tag trace tt_* (scratch/enemy-stall) removed in sw01 (v7.42) for ext code room: the enemy stall is fixed. */
EXT static void l01_sweep(uintptr_t base,ProfileState *s){   /* 0: ndpaw, 1..5 prestige-back, 6..80 ranks/N, 81..155 ranks/prestige-N */
 static uint32_t i EXT_BSS;if(!s)return;void *(*vtex)(uintptr_t,const char*)=(void*(*)(uintptr_t,const char*))s->natives[NATIVE_VTEX_FIND];if(!vtex)return;
 uint32_t k=i++%156;char n[32],*q=n,*e=n+sizeof(n)-1;
 if(!k)q=fmt_append(q,e,"ranks/ndpaw-icon");else if(k<=5){q=fmt_append(q,e,"ranks/prestige-back-");q=fmt_int(q,e,k,0);}else if(k<=80){q=fmt_append(q,e,"ranks/");q=fmt_int(q,e,k-5,0);}else{q=fmt_append(q,e,"ranks/prestige-");q=fmt_int(q,e,k-80,0);}
 *q=0;void *t=vtex(base+0x1b31128u,n);if(t)l01_sharp(t);}
/* x028 co-op voice diagnostic (scratch/coop-voice2): regs stubs on the vox controller, see the edits file for the ec map */
EXT static void vox_req_in119(uintptr_t base,uint64_t *r){
 uint8_t *c=(uint8_t*)r[9];uint32_t sid=(uint32_t)r[10];X.eb[247]++;X.ec[234]=sid;X.ec[235]=(uint32_t)r[12];
 {void *(*lk)(uint32_t,uint32_t,uint64_t)=(void *(*)(uint32_t,uint32_t,uint64_t))(base+0x11f31b0u);   /* DC symbol lookup (sid, module, 0), as 0x4a7350 calls it */
  X.ec[246]=lk(sid,0x4eb9055fu,0)!=0;X.ec[247]=lk(sid,0x71993c4bu,0)!=0;X.ec[248]=lk(sid,0xfc53fc6bu,0)!=0;X.ec[249]=lk(sid,0xaaefa679u,0)!=0;
  uint8_t *reg=*(uint8_t**)(base+0x1b3aea0u+0x140);X.ec[250]=stage_ptr_ok(reg)?*(uint32_t*)(reg+8):0xffffffffu;}
 if(!stage_ptr_ok(c)||((uintptr_t)c&7))return;
 X.ec[231]=(uint32_t)(*(uint64_t*)c-(uint64_t)base);X.ec[232]=*(uint32_t*)(c+0xfc);
 X.ec[233]=c[0x104]|(uint32_t)*(uint8_t*)(base+0x1b5a830u)<<8|(uint32_t)*(uint8_t*)(base+0x17d5c61u)<<24;
 if(!*(uint32_t*)(c+0xfc)){X.eb[249]++;
  if(X.ec[1]&0x40000000u){uint32_t v=X.ec[201]?X.ec[201]:0x3b6fa41cu;*(uint32_t*)(c+0xfc)=v;X.ec[232]=v;}}}   /* U3MP_VOX_VOICEFIX=1 */
EXT static void vox_req_out119(uint64_t *r){
 uint32_t code=(uint32_t)r[1];X.ec[236]=code;X.ec[237]=(uint32_t)r[3]&0xff;X.ec[238+(code<7u?code:7u)]++;u3x_v52_vox(code,(uint32_t)r[3]&0xffu);}   /* v7.252: one boot.log line per request */
EXT static void x72_skins(uintptr_t base){
 u3x_apply_pending_skins(base,(uint8_t*)(base+0x17cb060u+0x74e0u),(void(*)(void*))(base+0xd4c510u),x87_apply);   /* v7.113 C++ */
 sr_flush();}
EXT static void n25_tick(uintptr_t base){
 x72_skins(base);
 u3x_grenade_tri(base);   /* v7.287 r2 S06 4.26: the grenade throw-back triangle (colon-form material; v7.320: in every mode) */
 if(!*(uint8_t*)(base+0x17d5c61u)){X.ea[63]=0;return;}
 x45_level_tick(base);x61_round_clock(base);
 u3x_rank_popup_tick(base);}   /* r2 S06 */
EXT static void n24_tick(uintptr_t base){n24_medal(base);n25_tick(base);}
#pragma clang section text="" rodata=""
/* ===== end fixer L n025 ===== */
/* ===== fixer H h024: calibrated per-object auto-exposure EV (opt-in U3MP_EXPO_TABLE=1 = ec[1] bit18) =====
 * PS4 hands the GPU the auto range [rs+0x6f4, rs+0x6f8] (method rs+0x6f0 == 1); the GPU measures the scene and picks the EV.
 * PS3 1.19 does the same with its own RSX reduction. The port's GPU path picks EVs that disagree with PS3 per map (v6.55 EXPO A/B:
 * Village sunlit ground ~3x albedo and 9.5% R clipped at spawn, Oasis rocks clipped, Desert darker than PS3), and the GPU result
 * never reaches CPU memory, so the helper cannot measure luminance. h024 uses j012's override instead: for a method-1 object found
 * in h24_tab (match on live range min / max and filmic bias, +-0.01, so region blends at their end points still match) it sets
 * tm+0x218 = 1 and tm+0x214 = the calibrated EV clamped to the live range, every frame. Objects not in the table keep auto
 * exposure (London Streets 1.7 stops darker under the midpoint lock, Oasis brighter, Desert / Old Quarter match PS3 on auto). After a match is lost
 * the last EV is held for 120 frames (blend transitions), then the override is released (tm+0x218 = 0, unless j012's
 * U3MP_EXPO_LOCK is also on). The a022 shimmer-B stub follows tm+0x214 while tm+0x218 is set and this switch is on, so particle /
 * fog / pickup scales agree with the scene. Diagnostics ea[180..187]: [180] frames overridden, [181] frames released/no match,
 * [182] table index+1 in use (0 none), [183] EV written (float bits), [184] hold counter, [185] live min, [186] live max,
 * [187] live filmic bias. Peek h24=20ebf20:0x20. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
typedef struct { uint32_t mn,mx,fb,ev; } H24E;
static const H24E h24_tab[]={
 /* Sign: a HIGHER tm+0x214 EV is BRIGHTER (h024 calibration run baseline-1793343857262050500: Desert EV 1.7 was +0.84 / +1.17
  * stop over auto). */
 /* Village (village-multi 49cf00ad / a264dae0 / -01): midpoints. Auto sits above them (brighter end of the range): spawn -0.62
  * stop, sunlit ground 223,218,157 -> 174,165,94, 0% R>=250, sun/shadow 3.36x -> 4.59x linear. No PS3 reference; user judges. */
 {0x40180000u,0x409c0000u,0x3eccccabu,0x40680000u},{0x40000000u,0x408bd70au,0x3f000000u,0x404bd70au},
 {0x40600000u,0x40900000u,0xbf800000u,0x40800000u}};
 /* h024c: Desert Village removed: auto is within ~0.1 stop of PS3 (v632 matched views); matching auto would need EV 0.2..0.45, at
  * or below the range minimum 0.4. h024b: Oasis not in the table: the lock (EV 1.7, oasis.bin 6557a286 range 0.4..3.0) made it
  * BRIGHTER (shadowed cliff +1.17 stop linear), so Oasis auto sits below the midpoint, at or near the range MINIMUM 0.4 = the
  * darkest exposure PS3's range allows; the remaining clipping is not exposure. London Streets / Old Quarter stay on auto too. */
static float h24_ad(float a,float b){float d=a-b;return d<0?-d:d;}
EXT static void h24_tick(uintptr_t base){
 if(!(X.ec[1]&0x40000u))return;
 uint8_t *rs=(uint8_t*)(base+0x1b3b4e0u),*tm=(uint8_t*)(base+0x1a502c0u);
 uint32_t mp=*(volatile uint8_t*)(base+0x17d5c61u)!=0,meth=*(volatile uint32_t*)(rs+0x6f0);
 uint32_t umn=*(volatile uint32_t*)(rs+0x6f4),umx=*(volatile uint32_t*)(rs+0x6f8),ufb=*(volatile uint32_t*)(rs+0x72c);
 float mn=bitsf(umn),mx=bitsf(umx),fb=bitsf(ufb),lim=kf(0x3c23d70au);int hit=-1;
 X.ea[185]=umn;X.ea[186]=umx;X.ea[187]=ufb;
 if(mp&&meth==1u)
  for(int i=0;i<(int)(sizeof h24_tab/sizeof h24_tab[0]);i++)
   if(h24_ad(mn,bitsf(h24_tab[i].mn))<lim&&h24_ad(mx,bitsf(h24_tab[i].mx))<lim&&h24_ad(fb,bitsf(h24_tab[i].fb))<lim){hit=i;break;}
 float ev;
 if(hit>=0){ev=bitsf(h24_tab[hit].ev);X.ea[182]=(uint32_t)hit+1u;X.ea[184]=120u;}
 else if(mp&&meth==1u&&X.ea[182]&&X.ea[184]){ev=bitsf(X.ea[183]);X.ea[184]--;}
 else{if(X.ea[182]){if(!(X.eb[2]&0x10u))tm[0x218]=0;X.ea[182]=0;}X.ea[181]++;return;}
 if(ev<mn)ev=mn;if(ev>mx)ev=mx;
 *(volatile uint32_t*)(tm+0x214)=fbits(ev);tm[0x218]=1;X.ea[183]=fbits(ev);X.ea[180]++;}
#pragma clang section text="" rodata=""
/* ===== end fixer H h024 ===== */
/* ===== n032: Profile > Records and the tabs of the player card while the LAN byte is set =====
 * (1) Records. With the LAN byte 0x17d5c60 set, PS4 shows 3 rows (Medals, Tips, Legacy), online 5: Missions, Treasures and
 *     those three. LAN Party and offline mode run with the byte set; there records_source answers the 5 rows. Rows 0 and 1 are
 *     answered here (text, no picture, the buttons 0xe4794ab9 -> PAGE_MISSIONS and 0xe9bce205 -> PAGE_NET_TREASURE_SETS), rows
 *     2 to 4 are PS4's rows 0 to 2. PS3 also has rows for Trophies, Message of the Day and Tournament; PS4 has no page for
 *     them.
 * (2) Player card (PAGE_PLAYER_PROFILE 0x83f24f04, party row > Statistics). net.bin has its tabs (Competitive 0xc5a3c7e3,
 *     Co-op 0x5ca3366e) only for a clear LAN byte, so there were no tabs and only one side of the card. The tab bar
 *     (0xaec943f5) and the card (0xbe8cdd10) are retagged (0x4e4e32c3, 0x4e4e32de) and asked with the byte cleared for the
 *     call.
 * Switches in ea[122] (builder): bit 0 U3MP_RECORDS119=0 (3 rows), bit 1 U3MP_CARD_TABS=0 (no tabs), bit 2
 * U3MP_N032_OFFLINE_ONLY=1 (both only in offline mode).
 * Diagnostics: ea[125] count answers (low 16) | clicks on rows 0 and 1 << 16; ea[127] card calls made that way (low 24) |
 * retags << 24. (0x20ebe38: ea[122..127]; ea[123] and ea[124] are n024's.) */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
#define N32_SW (X.ea[122])
EXT static int n32_mode(uintptr_t base){
 return u3x_n32_mode(base);}   /* v7.145 C++ */
EXT static void n32_retag(uint8_t *page){
 u3x_n32_retag(page);}   /* v7.145 C++ */
EXT static int n32_source(uintptr_t base,int32_t *event,ProfileState *s){
 (void)s;return u3x_n32_source(base,event);}   /* v7.145 C++ */
#pragma clang section text="" rodata=""
/* ===== end fixer L n032 ===== */
/* fixer L n033 / ring r01 (zone and co-op checkpoint ring colour): C++ since v7.218, u3x_fixes.cpp "ring tint" */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
/* ===== g003: a grabbed player in co-op: the fist in the blue ring =====
 * PS4 finds the grabbed player and gives his mark mode 2 with a blue ring (b032), but it does not draw the icons inside the
 * rings any more. This draws the one for mode 2: "general/net/coop-icons/grapple" (0x76d3d726, slot at +0x10bc of the HUD
 * module), a square around the mark's place ([rbp-0x160] / [rbp-0x15c]) with half its side = scale (+8) * 0.5 * 60, white,
 * alpha = the mark's (+0x3c) times the screen's (table 0x16eafe0, picked by 0x1806480+0x1d0), depth +0x10, through 0xe42310 as
 * k24_ring does. The other modes (1 and 3 to 6) have no icon. The player's name in the TEAM LIVES row turns blue (0xff0000f0)
 * when bit 2 of his +0x39c is set; only the script's set-focusable-grappled (0xc71650) sets it. g3_d[5..14] note that byte for
 * each player, to see whether it ever happens.
 * g3_d: [0] calls for mode 2, [1] icons drawn, [2] refused (no icon number, material or pointer), [3] last icon number, [4]
 * last icon id, [5..14] player i: 0x100 | +0x39c (0 = none), [15] frames with a grabbed player (bit 2) while a ring was drawn. */
static volatile uint32_t g3_d[16] __attribute__((section(".bss.u3ext.g03"),aligned(16),used));
EXT static void g6_icon(uintptr_t b,const uint8_t *slot,uint32_t idx,uint64_t mat);   /* grab g006, defined below */
EXT static void g6_drawn(uintptr_t b,uint32_t h,uint32_t a);   /* own section after .bss.u3ext (as w09 / x33): no existing EXT_BSS symbol moves */
EXT static void g3_icon(uintptr_t b,const uint8_t *el,const uint8_t *mod,uint32_t x,uint32_t y){u3x_grapple_icon(b,el,mod,x,y,(uint32_t*)g3_d,g6_icon,g6_drawn);}   /* r2 G47 */
/* ===== end agent 3 g003 ===== */
/* ===== g006: the fist and the blue name of a grabbed player, lines in boot.log =====
 * The script of a grab shows the ring every frame (net-hud-set-grapple-indicator), but it sets the bit for the blue name
 * (set-focusable-grappled) only after the grabber's animation has come far enough. So the ring can be up while the name stays
 * green, when the script waits for that animation on this computer or sets the bit on another object. That bit is not sent to
 * other players. Lines (all "U3MP grab:", at most 80, frame = 0x17b4a90+0x214):
 *   wrappers N/4               natives_link took over N of the 4 script functions (4 = every line can appear)
 *   indicator net-id I trk T   a grab began on this computer; T = the player's place in the HUD or -1
 *   ap-ref ret R trk T         the place for the animations was asked; R = 0: there is none
 *   wait-animate ret R         the script asked for the grabber's animation 0xbcf6378a (again = it still waits)
 *   set-focusable-grappled ..  the bit was set: object, value (1 on, 0 off), its place in the HUD (-1 = no player shown there:
 *                              the name cannot turn blue), the player's +0x39c after it (0x04 = blue)
 *   ring up: slot sid S idx I  first icon of a grab; S should be 0x76d3d726; I = -1: no number was kept, it is now looked up
 *   material M                 0 = the icon's texture is not loaded (net.pak missing or not loaded)
 *   icon drawn h H a A         first fist drawn in that grab: half its side and alpha as float bits (0 = invisible)
 *   tracker T flags F          a player's +0x39c changed while a ring is up (0x04 set = blue name)
 *   ring gone after N calls, D drawn   the grab before, written when the next one begins */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static uint32_t g6_s[32] __attribute__((section(".bss.u3ext.g06"),aligned(16),used));
/* g6_s: [0] lines, [1] frame of the last icon call, [2] grab seen, [3] material logged, [4] drawn logged, [5..14] tracker
 * flag bytes last logged (0x100 | byte), [15] sfg lines, [16] wait-animate lines, [17] indicator net id, [18] indicator
 * frame, [19] indicator lines, [20] ap-ref lines, [21] icon calls this grab, [22] icons drawn this grab, [23] link count */
EXT static void g6_t(char *l,int *n,const char *t){while(*t&&*n<150)l[(*n)++]=*t++;}
EXT static void g6_h(char *l,int *n,uint64_t v){static const char hx[]="0123456789abcdef";if(*n>132)return;l[(*n)++]='0';l[(*n)++]='x';
 int s=60;while(s>0&&!((v>>s)&15))s-=4;for(;s>=0;s-=4)l[(*n)++]=hx[(v>>s)&15];}
EXT static void g6_d(char *l,int *n,int32_t v){if(*n>138)return;uint32_t u=(uint32_t)v;if(v<0){l[(*n)++]='-';u=(uint32_t)-v;}
 char d[12];int k=0;do{d[k++]=(char)('0'+u%10);u/=10;}while(u);while(k)l[(*n)++]=d[--k];}
EXT static int32_t g6_fr(uintptr_t b){return *(int32_t*)(b+0x17b4a90u+0x214);}
EXT static void g6_end(uintptr_t b,char *l,int n){static const char tf[]=" frame ";g6_t(l,&n,tf);g6_d(l,&n,g6_fr(b));l[n]=0;g6_s[0]++;ol01_print(b,l);}
EXT static int g6_ok(void){return g6_s[0]<80;}
/* tracker i whose live player is obj (obj != 0) or whose net id is nid (PS4 0xc2c6c2 / x047 formula); -1 if none */
EXT static int g6_trk(uintptr_t b,uint64_t obj,uint32_t nid,uint8_t **pr){
 uint8_t *ngm=(uint8_t*)(b+0x17cb060u);*pr=0;
 for(int i=0;i<10;i++){uint8_t *q=ngm+0x390u+(size_t)i*0x9c0u;
  uint8_t **h=*(uint8_t***)(q+0x10);uint32_t id=*(uint32_t*)(q+0x18);uint8_t *p=0;
  if(h&&id&&stage_ptr_ok(h)&&*h&&stage_ptr_ok(*h)&&*(uint32_t*)(*h+0x7c)==id)p=*h;
  uint32_t lo=*(uint32_t*)(q+0x1e4)&0xfffu,ni=(*(uint32_t*)(q+0x1e8)<<12)+((lo&&q[0x1ec])?lo+0x800u:lo);
  if((obj&&p&&(uint64_t)p==obj)||(!obj&&nid&&ni==nid)){*pr=p;return i;}}
 return -1;}
#define G6_ORIG(FN) uintptr_t b=X.nbase;int64_t r=((int64_t(*)(int32_t,uint64_t*,void*))(b+FN##u))(c,v,x)
__attribute__((used)) EXT static int64_t g6_sfg(int32_t c,uint64_t *v,void *x){   /* set-focusable-grappled 0xc71650 */
 G6_ORIG(0xc71650);
 if(g6_ok()&&g6_s[15]<24){g6_s[15]++;
  static const char t0[]="U3MP grab: set-focusable-grappled obj ",t1[]=" value ",t2[]=" trk ",t3[]=" name ",t4[]=" flags ";
  uint64_t o=c>0?v[0]:0;uint8_t *p;int i=g6_trk(b,o,0,&p);char l[160];int n=0;
  g6_t(l,&n,t0);g6_h(l,&n,o);g6_t(l,&n,t1);g6_d(l,&n,c>1?(int32_t)(uint32_t)v[1]:-1);g6_t(l,&n,t2);g6_d(l,&n,i);
  if(p){g6_t(l,&n,t3);g6_h(l,&n,*(uint32_t*)(p+0x98));g6_t(l,&n,t4);g6_h(l,&n,p[0x39c]);}
  g6_end(b,l,n);}
 return r;}
__attribute__((used)) EXT static int64_t g6_wan(int32_t c,uint64_t *v,void *x){   /* wait-animate 0xfc1040, logged for the grabber's anim only */
 G6_ORIG(0xfc1040);
 if(c>1&&(uint32_t)v[1]==0xbcf6378au&&g6_ok()&&g6_s[16]<12){g6_s[16]++;
  static const char t0[]="U3MP grab: grabber wait-animate 0xbcf6378a obj ",t1[]=" ret ";char l[160];int n=0;
  g6_t(l,&n,t0);g6_h(l,&n,v[0]);g6_t(l,&n,t1);g6_h(l,&n,(uint64_t)r);g6_end(b,l,n);}
 return r;}
__attribute__((used)) EXT static int64_t g6_ind(int32_t c,uint64_t *v,void *x){   /* net-hud-set-grapple-indicator 0x79a4d0 */
 G6_ORIG(0x79a4d0);
 uint32_t nid=c>0?(uint32_t)v[0]:0;int32_t f=g6_fr(b);
 if((nid!=g6_s[17]||f-(int32_t)g6_s[18]>60)&&g6_ok()&&g6_s[19]<16){g6_s[19]++;
  static const char t0[]="U3MP grab: indicator net-id ",t1[]=" trk ";uint8_t *p;int i=g6_trk(b,0,nid,&p);char l[160];int n=0;
  g6_t(l,&n,t0);g6_h(l,&n,nid);g6_t(l,&n,t1);g6_d(l,&n,i);g6_end(b,l,n);}
 g6_s[17]=nid;g6_s[18]=(uint32_t)f;
 return r;}
__attribute__((used)) EXT static int64_t g6_apr(int32_t c,uint64_t *v,void *x){   /* get-grapple-ap-ref 0xb37fa0 */
 G6_ORIG(0xb37fa0);
 if(g6_ok()&&g6_s[20]<8){g6_s[20]++;
  static const char t0[]="U3MP grab: ap-ref ret ",t1[]=" trk ";uint8_t *p;int i=g6_trk(b,c>1?v[1]:0,0,&p);char l[160];int n=0;
  g6_t(l,&n,t0);g6_h(l,&n,(uint64_t)r);g6_t(l,&n,t1);g6_d(l,&n,i);g6_end(b,l,n);}
 return r;}
#undef G6_ORIG
#define G6L(F,REC,FN) if(*(uint64_t*)(base+REC##u)==(uint64_t)(base+FN##u)||*(uint64_t*)(base+REC##u)==0){void *fa;__asm__ volatile("leaq " #F "(%%rip),%0":"=r"(fa));*(uint64_t*)(base+REC##u)=(uint64_t)fa;k++;}
EXT static void g6_link(uintptr_t base){   /* record +0 = function (static ctors 0xc791b3 / 0xfc2cef / 0x7a06d3 / 0xb43044), as x047's 0x1b7e270 */
 int k=0;
 if(*(uint32_t*)(base+0xc71650u)==0xe5894855u){G6L(g6_sfg,0x1bbfdd0,0xc71650)}
 if(*(uint32_t*)(base+0xfc1040u)==0xe5894855u){G6L(g6_wan,0x1d42c48,0xfc1040)}
 if(*(uint32_t*)(base+0x79a4d0u)==0xe5894855u){G6L(g6_ind,0x1b7e360,0x79a4d0)}
 if(*(uint32_t*)(base+0xb37fa0u)==0xe5894855u){G6L(g6_apr,0x1ba7ec8,0xb37fa0)}
 if(g6_s[23]++)return;   /* one line per boot */
 static const char t0[]="U3MP grab: wrappers ",t1[]="/4";char l[160];int n=0;g6_t(l,&n,t0);g6_d(l,&n,k);g6_t(l,&n,t1);g6_end(base,l,n);}
#undef G6L
/* g3_icon: one mode-2 icon call (every frame a grapple ring is up) */
EXT static void g6_icon(uintptr_t b,const uint8_t *slot,uint32_t idx,uint64_t mat){
 int32_t f=g6_fr(b);char l[160];int n;
 if(!g6_s[2]||f-(int32_t)g6_s[1]>30){                                  /* a new grab (ring was gone for > 30 frames) */
  static const char t0[]="U3MP grab: ring gone after ",t1[]=" calls, ",t2[]=" drawn",t3[]="U3MP grab: ring up: slot sid ",t4[]=" idx ";
  if(g6_s[2]&&g6_ok()){n=0;g6_t(l,&n,t0);g6_d(l,&n,(int32_t)g6_s[21]);g6_t(l,&n,t1);g6_d(l,&n,(int32_t)g6_s[22]);g6_t(l,&n,t2);g6_end(b,l,n);}
  g6_s[2]=1;g6_s[3]=g6_s[4]=0;g6_s[21]=g6_s[22]=0;for(int i=0;i<10;i++)g6_s[5+i]=0;
  if(g6_ok()){n=0;g6_t(l,&n,t3);g6_h(l,&n,*(const uint32_t*)slot);g6_t(l,&n,t4);g6_d(l,&n,(int32_t)idx);g6_end(b,l,n);}}
 g6_s[1]=(uint32_t)f;g6_s[21]++;
 if(!g6_s[3]&&g6_ok()){g6_s[3]=1;static const char t5[]="U3MP grab: material ";n=0;g6_t(l,&n,t5);g6_h(l,&n,mat);g6_end(b,l,n);}
 uint8_t *ngm=(uint8_t*)(b+0x17cb060u);
 for(int i=0;i<10;i++){uint8_t *q=ngm+0x390u+(size_t)i*0x9c0u;uint8_t **h=*(uint8_t***)(q+0x10);uint32_t id=*(uint32_t*)(q+0x18),w=0;
  if(h&&id&&stage_ptr_ok(h)&&*h&&stage_ptr_ok(*h)&&*(uint32_t*)(*h+0x7c)==id)w=0x100u|(*h)[0x39c];
  if(w==g6_s[5+i])continue;
  uint32_t was=g6_s[5+i];g6_s[5+i]=w;
  if(!w||(was&&!((was^w)&4)))continue;                                /* log a player's first byte in this grab and bit-2 changes */
  if(!g6_ok())continue;
  static const char t6[]="U3MP grab: tracker ",t7[]=" flags ",t8[]=" name ";
  n=0;g6_t(l,&n,t6);g6_d(l,&n,i);g6_t(l,&n,t7);g6_h(l,&n,w&0xff);g6_t(l,&n,t8);g6_h(l,&n,*(uint32_t*)(*h+0x98));g6_end(b,l,n);}}
EXT static void g6_drawn(uintptr_t b,uint32_t h,uint32_t a){
 g6_s[22]++;if(g6_s[4]||!g6_ok())return;g6_s[4]=1;
 static const char t0[]="U3MP grab: icon drawn h ",t1[]=" a ";char l[160];int n=0;
 g6_t(l,&n,t0);g6_h(l,&n,h);g6_t(l,&n,t1);g6_h(l,&n,a);g6_end(b,l,n);}
/* ===== end grab g006 ===== */
#pragma clang section text="" rodata=""
#endif
/* v7.103 pl_hidden_guard: a saved Find Game pick of a playlist the recipe hid (pack 0xff, the Lab playlist) goes back
 * to 0 before a native looks it up. pg_d: [0] resets, [1] the last id reset. */
#pragma clang section text=".text.ext" rodata=".rodata.ext"
static volatile uint32_t pg_d[2] EXT_BSS __attribute__((used));
EXT static void pl_hidden_guard(uintptr_t base,ProfileState *s){
 uint8_t *pobj=*(uint8_t**)(base+0x17dd610u);if(!pobj)return;
 uint32_t id=*(uint32_t*)(pobj+0x774);if(!id)return;
 uint8_t *t=sym_table(s,0xc1b0be0du);if(!t||*(int32_t*)t<=0)return;uint8_t *e=*(uint8_t**)(t+8);if(!e)return;
 for(int32_t i=0;i<*(int32_t*)t;i++){uint8_t *p=e+(size_t)i*0x68;if(*(uint32_t*)p!=id)continue;
  if(*(int32_t*)(p+0x2c)==0xff){*(uint32_t*)(pobj+0x774)=0;pg_d[0]++;pg_d[1]=id;}
  return;}}
#pragma clang section text="" rodata=""
/* ===== u3h exports: the C part's own helpers and state for the C++ part (u3x_fixes.cpp calls these by name) ===== */
#define U3H __attribute__((visibility("hidden"),section(".text.ext"),noinline))
/* ===== contributor exports: the other contributor's U3H exports and _Static_asserts go between this line and the end line ===== */
U3H void u3h_weapons_fill(uintptr_t base,uint8_t *msg,uint8_t *pl){weapons119(base,msg,pl);}
U3H uint8_t *u3h_np_by_id(uintptr_t base,uint32_t id){return np_by_id119(base,id);}
U3H uint32_t u3h_np_code(uint8_t *np){return np_code(np);}
U3H int32_t u3h_net_now(uintptr_t base){return net_now(base);}
U3H uint32_t u3h_anim_pack_full(uintptr_t base,uint8_t *msg,uint8_t *bs,uint8_t *actor,uint8_t **tabs,int32_t p5,int32_t p6){return anim_pack119(base,msg,bs,actor,tabs,p5,p6);}
U3H uint8_t *u3h_anim_cmd_buffer(void){static uint8_t *p;if(!p)p=(uint8_t*)plat_alloc(0x8000);return p;}
U3H uint8_t *u3h_repl_frame(int i){return repl_frame119[i];}
U3H uint8_t *u3h_repl_loc(void){return repl_loc119;}
U3H uint8_t *u3h_handle_obj(uint8_t *h){return handle_obj(h);}
U3H uint8_t *u3h_cam_mgr(uintptr_t base,int32_t screen){return cam_mgr(base,screen);}
U3H void u3h_loop_src119(uint8_t *buf,uint32_t n){loop_src119(buf,n);}
U3H int u3h_native_gate_closed(uintptr_t base,int32_t *event){return native_gate_closed(base,event);}
U3H char *u3h_fmt_int(char *o,char *end,int64_t v,int32_t commas){return fmt_int(o,end,v,commas);}
U3H void *u3h_fi_state(void){return &fi_state;}
U3H int32_t u3h_inv_send(uintptr_t base,const uint8_t *target,const uint8_t *blob48){return ona_get()->inv_send(base,target,blob48);}
U3H int32_t u3h_inv_list(uintptr_t base,const uint8_t *me,uint8_t *blobs,uint32_t max){return ona_get()->inv_list(base,me,blobs,max);}
U3H int32_t u3h_inv_delete(uintptr_t base,const uint8_t *me,const uint8_t *blob48){return ona_get()->inv_delete(base,me,blob48);}
U3H int32_t u3h_inv_poll(uintptr_t base,int32_t ticket){return ona_get()->inv_poll(base,ticket);}
U3H void u3h_so_inv_diag(uintptr_t base,uint32_t rows,uint32_t kept,uint32_t w1,uint32_t w2,uint32_t w3,uint32_t wf,uint32_t bad,const uint8_t *first,uint32_t fw){
 so_inv_diag(base,rows,kept,w1,w2,w3,wf,bad,first,fw);}
U3H int u3h_n06_on(void){return n06_on();}
U3H void u3h_n06_mapimg(uintptr_t base,void *s,int32_t *ev,uint8_t *map){n06_mapimg(base,(ProfileState*)s,ev,map);}
U3H void u3h_h11_tag(int32_t *ev){h11_tag(ev);}
U3H int u3h_n08_vq(uintptr_t base,int32_t *ev){return n08_vq(base,ev);}
U3H void u3h_start_calls_inc(void *s){probe_of((ProfileState*)s)->start_calls++;}
U3H void u3h_probe_pad2_inc(void *s){probe_of((ProfileState*)s)->pad2++;}
U3H uint32_t *u3h_pt_state(void){return pt_state;}
U3H uint32_t *u3h_cg_t0_ptr(void){return &cg_t0;}
U3H void u3h_cg_log(const char *a,int32_t v){cg_log(a,v);}
U3H void u3h_boot_line(uintptr_t base,const char *line){ol01_print(base,line);}   /* a boot.log line (game printf) */
U3H int u3h_onb_startmatch(uintptr_t base,void *s){return onb_startmatch(base,(ProfileState*)s);}
U3H int u3h_m03_startmatch(uintptr_t base,void *s){return m03_startmatch(base,(ProfileState*)s);}
U3H void u3h_cg_commit_selection(uintptr_t base,void *s){cg_commit_selection(base,(ProfileState*)s);}
U3H int u3h_k26_draw(uintptr_t b,void *el,void *rbp){return k26_draw(b,(uint8_t*)el,(uint8_t*)rbp);}
U3H void *u3h_join_state(void){return &JS;}
U3H int32_t u3h_gt_conn_state(uintptr_t base,int32_t id){return gt_conn_state(base,id);}
U3H uint8_t *u3h_gt_entry_by_id(uintptr_t base,int32_t id){return gt_entry_by_id(base,id);}
U3H int32_t u3h_mq_find(uintptr_t base,uint32_t type,uint32_t *idx,int remove){return mq_find(base,type,idx,remove);}
U3H int32_t u3h_mq_get_np(uintptr_t base,uint32_t idx,uint8_t *npid,void *data,uint32_t *len){return mq_get_np(base,idx,npid,data,len);}
U3H int u3h_onb_pl_np(uintptr_t base,uint8_t *e,const char *name){if(!pl_np_fn)return 0;pl_np_fn(base,e,name);return 1;}
U3H int32_t u3h_smn_pull(uint8_t *rx,uint32_t *len,uint32_t cap){return smn_pull(rx,len,cap);}
U3H uint32_t u3h_smn_len(const uint8_t *m,uint32_t n){return smn_len(m,n);}
U3H uint32_t u3h_smn_swap(uint8_t *m,uint32_t len){return smn_swap(m,len);}
U3H void u3h_smn_got(const uint8_t *m,uint32_t id){smn_got(m,id);u3x_xp_room_msg((uint8_t*)m,id);}   /* v7.245 xp: PS3 members' member data in PC order */
U3H void u3h_smn_unknown(const uint8_t *m,uint32_t n){smn_unknown(m,n);}
U3H int u3h_mp_code_is(uintptr_t base,uint32_t off,const char *hex12){return mp_code_is(base,off,hex12);}
U3H volatile uint32_t *u3h_i03_d(void){return i03_d;}
U3H void *u3h_i01_state(void){return &I01S;}
U3H void *u3h_i05_state(void){return &I05S;}
U3H void u3h_set_text(int32_t *ev,const char *t){set_text(ev,t);}
U3H void u3h_clan_tag_poll(uintptr_t base,void *s){clan_tag_poll(base,(ProfileState*)s);}
U3H char *u3h_fmt_append(char *o,char *e,const char *t){return fmt_append(o,e,t);}
U3H uint8_t *u3h_player_profile(uintptr_t base){return player_profile(base);}
U3H uint8_t *u3h_ec_find_np(uintptr_t base,const uint8_t *m,int32_t idx){return ec_find_np(base,m,idx);}
U3H uint32_t u3h_pad_pressed(uintptr_t base,int32_t screen){return pad_pressed(base,screen);}
U3H uint8_t *u3h_active_page_object(uintptr_t base){return active_page_object(base);}
U3H void u3h_fr_qa_push(uintptr_t base,void *q){fr_qa_push(base,(FrQa*)q);}
U3H volatile uint32_t *u3h_invite_notice_slot(uint32_t i) {
    return rc_m && i < 4 ? &rc_m->iv[i].st : nullptr;
}
U3H int u3h_invite_notice_begin(uint32_t i) {
    SoIv &q = rc_m->iv[i];
    if (q.kind != 1) return 0;
    const int outcome = q.res >= 0 ? 0 : q.rn == -1 ? 2 : q.rn < 1 ? 3 : 4;
    so_iv_line(rc_m, q.to, q.blob, outcome, q.r0);
    if (q.res >= 0) ++rc_m->so_c[SC_INV_SRV];
    return 1;
}
U3H int32_t u3h_invite_notice_enqueue(uintptr_t base, uint32_t i) {
    SoIv &q = rc_m->iv[i];
    const uint8_t *to = reinterpret_cast<const uint8_t *>(q.to);
    return q.res < 0 ? so_inv_fallback(rc_m, to, q.blob) : mq_send(base, to, 0x11du, nullptr, 0);
}
/* ===== end of contributor exports ===== */
/* (keep these three lines unchanged) */
/* (-) */
/* (-) */
U3H int u3h_show(uintptr_t base,void *s,uint32_t page,int silent){return show(base,(ProfileState*)s,page,silent);}
U3H void u3h_show_dialog(uintptr_t base,void *s,uint32_t body,uint32_t title,uint32_t action,int32_t buttons,uint32_t extra,uint32_t close){show_dialog(base,(ProfileState*)s,body,title,action,buttons,extra,close);}
U3H void u3h_lan_chosen(void){onb_lan_chosen();}
U3H int u3h_offline_find(uintptr_t base,void *s){return onb_offline_find(base,(ProfileState*)s);}
U3H void u3h_onm_state(uintptr_t base,uint32_t st){onm_state(base,st);}
U3H void u3h_fj_note(const char *a,const uint8_t *id,const char *b,int32_t v){fj_note(a,id,b,v);}
U3H uint8_t *u3h_ext(void){return (uint8_t*)&X;}
U3H int u3h_party_send(uintptr_t base,uint32_t msg,const void *data,uint32_t len){OnlineIfaceA *o=ona_get();if(!o||!o->party_send)return 0;o->party_send(base,msg,data,len);return 1;}
U3H uint8_t *u3h_nmh(uintptr_t base){return m04_nmh(base);}
U3H int u3h_lan_backend(void){return onb_lan_flag();}
U3H void *u3h_online_backend(uintptr_t base){return onb_mgr(base);}
U3H void u3h_jip_started(void){fl_jip=0;jip_on=1;jip_ns=0x31;}
U3H uint8_t *u3h_jip_party_md(uintptr_t base,const uint8_t *np){return jip_party_md(base,np);}   /* v7.235 #90 */
U3H void u3h_fi_send(uintptr_t base){fi_send(base);}
U3H int32_t u3h_fi_selected(void){return fi_sel;}
U3H void u3h_fi_select(int32_t row){fi_sel=row;}
U3H void u3h_fi_delete(uintptr_t base,int32_t row){fi_delete(base,row);}
U3H int32_t u3h_mq_send(uintptr_t base,const uint8_t *id,uint32_t type,const void *data,uint32_t len){return mq_send(base,id,type,data,len);}
U3H void u3h_join_reset(void){fj_try=0;fj_hi.ok=0;fj_dir_t=0;}
U3H void u3h_join_waiting(uintptr_t base){fj_wait=1;fj_lastc=0xff;fj_wait_t=FR_CLOCK(base);}
U3H void u3h_wait_popup(uintptr_t base,uint32_t text,uintptr_t cb){fr_wait_popup(base,text,cb);}
U3H int32_t u3h_presence(uintptr_t base,const uint8_t *id,uint8_t *pres){return ona_get()->fr_presence(base,id,pres);}
U3H int u3h_key_ok(uintptr_t base,uint32_t key){return fr_key_ok(base,key);}
U3H int u3h_rpm_catch(uintptr_t base,void *s,uint32_t id){return rpm_catch(base,(ProfileState*)s,id);}
U3H int u3h_fr_catch(uintptr_t base,void *s,uint32_t id,uintptr_t cb){return fr_catch(base,(ProfileState*)s,id,cb);}
U3H int u3h_start_match_catch(uintptr_t base,void *s,uint32_t id){return onb_catch(base,(ProfileState*)s,id);}
U3H int u3h_film_action(uintptr_t base,const int32_t *ev){return k41_film(base,ev);}
U3H int u3h_community_catch(uintptr_t base,void *s,uint32_t id){return m02_catch(base,(ProfileState*)s,id);}
U3H void u3h_treasure_first_row(void *s){u3x_treasure_first_row(s);}
U3H void u3h_mission_take(uintptr_t base,void *s){mission_take(base,(ProfileState*)s);}
U3H void u3h_party_kick_promote(uintptr_t base,int promote){party_kick_promote(base,promote);}
U3H void u3h_report_popup(uintptr_t base,void *s){rpt_popup(base,(ProfileState*)s);}
U3H void u3h_report_pick(uintptr_t base,void *s,uint32_t row){rpt_pick(base,(ProfileState*)s,row);}
U3H uint32_t u3h_rpt_busy(void){return __atomic_load_n(&rpt_pend,__ATOMIC_ACQUIRE);}   /* v7.254 svc hooks: a report is being sent */
U3H void u3h_view_stats(uintptr_t base,void *s){i05_stats(base,(ProfileState*)s);}
U3H void u3h_lan_delete_profile(uintptr_t base,void *s,uint32_t action){lan_delete_profile(base,(ProfileState*)s,action);}
U3H int u3h_profiles_save(void *s,const void *store){return save((ProfileState*)s,(const ProfileFile*)store);}   /* r2 G28 */
U3H void u3h_ol_profile_deleted(void *s,uint32_t index,uint32_t count){ol_profile_deleted((ProfileState*)s,index,count);}   /* r2 G28 */
U3H void u3h_j01_filled(int own){j01_filled(own);}   /* r2 G28 */
U3H const char *u3h_text(uintptr_t base,void *s,uint32_t id){return text(base,(ProfileState*)s,id);}
U3H int u3h_publish(uintptr_t base,void *s,uint8_t *profile){return mp_publish(base,(ProfileState*)s,profile);}
U3H int u3h_mp_write(uintptr_t base,void *s,uint32_t slot,const uint8_t *record){return mp_write(base,(ProfileState*)s,slot,record);}
U3H void u3h_rank_fields(uint8_t *profile,uint32_t slot,int after){l01_saving(profile,slot,after);}
U3H void u3h_server_queue(const uint8_t *record){pu_queue(record);}
U3H int u3h_online_profile(void){return onp_on;}
U3H uint32_t *u3h_m03(void){return (uint32_t*)&m03;}
U3H volatile uint32_t *u3h_m03_diag(void){return m03_d;}
U3H void u3h_hud_alias_names(uintptr_t base,void *s){hud_alias_names(base,(ProfileState*)s);}
U3H void u3h_stage_tick(uintptr_t base,void *s){stage_tick(base,(ProfileState*)s);}
U3H void u3h_loadout_tick(uintptr_t base,void *s){loadout_tick(base,(ProfileState*)s);}
U3H void u3h_rank_icon(uintptr_t base,void *s,int32_t *ev){rank_icon_as_texture(base,(ProfileState*)s,ev);}
U3H uint32_t u3h_team_colour(uintptr_t base,int32_t team){return i01_colour(base,team);}
U3H int32_t u3h_msg_send(uintptr_t base,const uint8_t *id,uint32_t type,const void *data,uint32_t len){return ona_get()->msg_send(base,id,type,data,len);}
U3H int u3h_gate_closed(uintptr_t base,int32_t *ev){return native_gate_closed(base,ev);}
U3H uint8_t *u3h_cin_state(uintptr_t base){return cin_st(base);}
U3H char *u3h_cin_path(char *o,int n,const char *dir,const char *name){return cin_path(o,n,dir,name);}
U3H void u3h_cin_scan(uintptr_t base,void *s,uint8_t *st){cin_scan(base,(ProfileState*)s,st);}
U3H void u3h_cin_flags(uint8_t *st){cin_flags(st);}
U3H int u3h_cin_game(uintptr_t base,void *s,int16_t *game,uint8_t *st){return j02_game(base,(ProfileState*)s,game,st);}
U3H uint8_t u3h_spot_flag(uintptr_t base,uint8_t *np){return spot_flag119(base,np);}
U3H int u3h_onb_mode(void){return onb_mode;}
U3H void *u3h_onb_mgr(uintptr_t base){return onb_mgr(base);}
U3H void u3h_net_shutdown_parts(uintptr_t base,void *s){u3x_net_shutdown_parts(base,s);}   /* v7.213 C++ (G39) */
U3H void u3h_multi_all(uintptr_t base,void *s,int keep){if(keep){k38_keep(base,(ProfileState*)s);g01_keep(base,(ProfileState*)s);m01_keep(base,(ProfileState*)s);}else{k38_drop(base);g01_drop(base);m01_drop(base);}}
U3H int u3h_stage_logout_hold(uintptr_t base,void *s,const char *stage){return stage_logout_hold(base,(ProfileState*)s,stage);}
U3H void u3h_match_stage_cleanup(uintptr_t base,void *s,void *find,void *showl){match_stage_cleanup(base,(ProfileState*)s,(void*(*)(uintptr_t,uint32_t))find,(void(*)(void*,int))showl);}
_Static_assert(offsetof(ProfileState,startup_phase)==680&&offsetof(ProfileState,natives)==768&&NATIVE_LEVEL_FIND==42&&NATIVE_NAME_HASH==40&&NATIVE_LEVEL_REQUEST==41&&NATIVE_LEVEL_SHOW==45&&NATIVE_MP_SCENE_ENTER==46&&NATIVE_MP_CAMERA==47&&NATIVE_TITLE_CAM_ENTER==52&&offsetof(ExtState,lob)==0x1ff0,"leave-MP state as u3x_fixes.cpp uses it");
U3H int u3h_j11_rowimg(int32_t *ev,uint32_t weapon){return j11_rowimg(ev,weapon);}
_Static_assert(offsetof(ProfileState,lookup)==656&&offsetof(ProfileState,profile_base)==760&&offsetof(ProfileState,show_page)==648&&NATIVE_LOOKUP_SYMBOL==13&&NATIVE_UNLOCK_FIND==24&&NATIVE_UNLOCK_STATUS==35&&NATIVE_UNLOCK_NEW==37&&offsetof(ExtState,ea)==0x3c50,"co-op weapon state as u3x_fixes.cpp uses it");
U3H int u3h_register_lobby_click(uintptr_t base){return register_lobby_click(base);}
U3H int u3h_onb_signin_wait(uintptr_t base,void *s){return onb_signin_wait(base,(ProfileState*)s);}
U3H void u3h_ngm_init(uintptr_t base){match_defaults_init(base);}
U3H void u3h_netinit_services(uintptr_t base,void *s){u3x_netinit_services(base,s);}   /* v7.213 C++ (G39) */
U3H void u3h_lnb_netinit(uintptr_t base,void *s){lnb_netinit(base,(ProfileState*)s);}
U3H int u3h_onb_netinit(uintptr_t base,void *s){return onb_netinit(base,(ProfileState*)s);}
U3H void u3h_mp_profile_start(uintptr_t base,void *s){mp_profile_start(base,(ProfileState*)s);}
U3H int u3h_onp_fail_take(void){int f=onp_fail;onp_fail=0;return f;}
U3H int u3h_emb_netinit(uintptr_t base,void *s){return emb_netinit119(base,(ProfileState*)s);}
U3H int u3h_k43_gate(uintptr_t base,void *s){return k43_gate(base,(ProfileState*)s);}
_Static_assert(offsetof(ProfileState,phase)==76&&offsetof(ProfileState,lookup)==656&&offsetof(ProfileState,loader)==664&&offsetof(ProfileState,pool_init)==672&&offsetof(ProfileState,startup_error)==684&&offsetof(ProfileState,startup_ticks)==688&&offsetof(ProfileState,profiles.names)==136&&NAME_BYTES==64&&NATIVE_EMBLEM_INIT==11&&NATIVE_SESSION_RESET==12&&offsetof(Probe,alloc_lo)==192&&offsetof(Probe,alloc_hi)==196&&offsetof(Probe,net_alias)==200&&offsetof(Probe,runs)==4,"NetInit state as u3x_fixes.cpp uses it");
U3H uint8_t *u3h_emb_h(uintptr_t b,void *s,uintptr_t ha){return emb_h119(b,(ProfileState*)s,ha);}
U3H uint8_t *u3h_emb_cache(uintptr_t b,const char *name){return emb_cache119(b,name);}
U3H void *u3h_emb_alloc(uintptr_t b,uint64_t n){return emb_alloc119(b,n);}
U3H void u3h_emb_free(uintptr_t b,void *p){emb_free119(b,p);}
U3H int u3h_emb_dds(uintptr_t b,const char *name,void *t){return emb_dds119(b,name,(Dds119*)t);}
U3H void u3h_emb_quad(uint8_t *pix,uint32_t size,const void *t,const uint32_t *uv,const void *mk,const uint32_t *c16){emb_quad119(pix,size,(const Dds119*)t,uv,(const Dds119*)mk,c16);}
U3H void u3h_emb_decal(uint8_t *pix,uint32_t size,const void *t,const uint32_t *q,const uint32_t *c16){emb_decal119(pix,size,(const Dds119*)t,q,c16);}
U3H int u3h_emb_texcreate(uintptr_t b,void *r,const uint8_t *pix,uint32_t size){return emb_texcreate119(b,(EmbRec119*)r,pix,size);}
U3H void *u3h_emb_ralloc(uint32_t size){return emb_ralloc119(size);}
U3H uint32_t u3h_h16q16(uint32_t f){return h16q16_119(f);}
_Static_assert(sizeof(EmbRec119)==80&&offsetof(EmbRec119,pin)==36&&offsetof(EmbRec119,key)==40&&sizeof(Dds119)==88&&offsetof(Dds119,off)==24&&EMB119==0x17c3440u,"emblem records as u3x_fixes.cpp uses them");
U3H uint32_t u3h_current_tab(uintptr_t base,void *s){return current_tab(base,(ProfileState*)s);}
_Static_assert(NATIVE_PROFILE_RANK==21&&NATIVE_TEXT_NUM==38&&NATIVE_MISSION_CAN==39&&NATIVE_LOOKUP_SYMBOL==13&&offsetof(ExtState,eb)==0x4050,"missions state as u3x_fixes.cpp uses it");
U3H uint8_t *u3h_stream_root(uintptr_t base,uint8_t *x,uint32_t *phase){return stream_root119(base,x,phase);}
_Static_assert(offsetof(V119,loc)==0x60&&offsetof(V119,v1)==0x138&&offsetof(V119,v60)==0x140&&offsetof(V119,key)==0x144&&offsetof(V119,abort)==0x14c&&offsetof(V119,active)==0x14d&&offsetof(ExtState,ec)==0x4450,"visitors as u3x_fixes.cpp uses them");
U3H void u3h_j05_inc(int i){j05_inc(i);}
U3H void u3h_booster_icons(uintptr_t base,void *s,int32_t *ev,uint8_t *l,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *pr){booster_icons(base,(ProfileState*)s,ev,l,slot,user,loadout,pr);}
U3H int u3h_k46_op4(uintptr_t base,void *s,int32_t *ev,uint8_t *l,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *pr){return k46_op4(base,(ProfileState*)s,ev,l,slot,user,loadout,pr);}
U3H void u3h_k49_booster(uintptr_t base,void *s,uint8_t *l,uint32_t slot,uint32_t user,int32_t loadout,uint8_t *pr,int32_t row){k49_booster(base,(ProfileState*)s,l,slot,user,loadout,pr,row);}
U3H void u3h_k49_snd(uintptr_t base,int n){k49_snd(base,n);}   /* r2 G23 */
_Static_assert(sizeof(BoosterState)==0x854&&offsetof(BoosterState,selected)==0x840&&offsetof(BoosterState,built)==0x850&&NATIVE_BOOSTER_LEVEL==23&&NATIVE_UNLOCK_FIND==24&&NATIVE_UNLOCK_IS==25&&NATIVE_ITEM_TEXT==26&&NATIVE_ONLINE_ALLOWED==27&&NATIVE_SET_LOADOUT==28&&NATIVE_BOOSTER_LIST==29&&NATIVE_MISSION_NEXT==31&&NATIVE_UNLOCK_SEEN==32&&MP_OBJ_STRIDE==0x7b00u,"boosters as u3x_fixes.cpp uses them");
_Static_assert(offsetof(ExtState,oob)==0x2070&&offsetof(ExtState,oob2)==0x20b0,"oob counters as u3x_fixes.cpp uses them");
U3H void u3h_onp_be2le(uint8_t *d,const uint8_t *s){onp_be2le(d,s);}
U3H void u3h_pu_seal(uint8_t *r){u3x_seal_record(r,bf_tab,(const uint8_t*)pf_hkey,(uint32_t)(sizeof(pf_hkey)-1));}
U3H int u3h_pf_unseal(uint8_t *r){return pf_unseal(r);}
U3H const char *u3h_pu_key(int secret){return secret?pu_sk:pu_ak;}   /* the player's own EBOOT values, filled on their PC */
U3H uint64_t u3h_nl_connect(uint32_t ip,uint32_t port){return nl_connect(ip,port);}
U3H int u3h_nl_sendall(uint64_t f,const uint8_t *p,int n){return nl_sendall(f,p,n);}
U3H int u3h_sock_recv(uint64_t f,void *b,int n){return plat_sock_recv(f,b,n,0);}
U3H void u3h_sock_close(uint64_t f){plat_sock_close(f);}
U3H char *u3h_pu_why(void){return pu_why;}
U3H void *u3h_rc_mem(void){return rc_m;}
_Static_assert(sizeof(((EbootKeys*)0)->sk)==41&&PLAT_BADSOCK==~0ull&&MP_RECORD_BYTES==0x2828u&&MP_RECORD_VERSION==0x56u&&offsetof(ExtState,room)==0xbc0
 &&offsetof(RcMem,me)==125132&&offsetof(RcMem,pf_rec)==799792&&offsetof(RcMem,pf_state)==810072&&offsetof(RcMem,pu_rec)==810088&&offsetof(RcMem,pu_work)==820368
 &&offsetof(RcMem,pu_be)==830648&&offsetof(RcMem,pu_chk)==840928&&offsetof(RcMem,pu_out)==851208&&offsetof(RcMem,pu_head)==859400&&offsetof(RcMem,pu_req)==875784
 &&offsetof(RcMem,pu_seq)==876424&&offsetof(RcMem,pu_busy)==876428&&offsetof(RcMem,pu_done)==876432&&offsetof(RcMem,pu_seen)==876436&&offsetof(RcMem,pu_quiet)==876440
 &&offsetof(RcMem,pu_ok)==876444&&offsetof(RcMem,pu_fail)==876448&&offsetof(RcMem,pu_skip)==876452&&offsetof(RcMem,pu_http)==876456&&offsetof(RcMem,pu_len)==876460,
 "the upload state as u3x_fixes.cpp uses it");
_Static_assert(CAM_FIXED_TYPE==0x1ae95e0u&&PAGE_SPOILER_SELECT==0xd3a938b7u&&PAD_RIGHT==0x20u&&PAD_LEFT==0x80u&&NATIVE_KILL_PROCESS==57&&offsetof(ExtState,fcam)==0x20f0&&offsetof(ExtState,coop)==0x100,"the death camera as u3x_fixes.cpp uses it");
U3H void u3h_s19_count(int what,uint32_t v){s19_count(what,v);}
_Static_assert(NATIVE_LOADOUT_REQUEST==49&&NATIVE_ACTOR_FIND==50&&offsetof(ExtState,taunt)==0xb80,"the package list as u3x_fixes.cpp uses it");
U3H void u3h_cs_tick(uintptr_t base,void *s){cs_tick(base,(ProfileState*)s);}
U3H uint8_t *u3h_custom_map(uintptr_t base,void *s,int32_t *gametype){return custom_map(base,(ProfileState*)s,gametype);}
_Static_assert(offsetof(ExtState,adv)==0x31f0&&offsetof(ExtState,fsw)==0x3a70&&offsetof(AdvRules,f1)==16&&offsetof(AdvRules,gt)==20&&offsetof(AdvRules,stats)==28,"Advanced Settings as u3x_fixes.cpp uses them");
U3H void u3h_rp_cam_mode12(uintptr_t base,uint8_t *st,uint8_t *own){u3x_rp_cam_mode12(base,st,own);}   /* r2 film_cameras */
U3H void u3h_rp_render_vars(uintptr_t base,uint8_t *own){u3x_rp_render_vars(base,own);}   /* r2 film_maths */
U3H void u3h_rp_cam_target(uintptr_t base,uint8_t *own){u3x_rp_cam_target(base,own);}   /* r2 film_cameras */
U3H const char *u3h_fmt(void *s,const char *f,int64_t a0,const char *s0,const char *s1,const char *s2){return fmt((ProfileState*)s,f,a0,s0,s1,s2);}
U3H void u3h_k49_kickback(uintptr_t base,void *s,uint32_t user,int coop,int32_t row){k49_kickback(base,(ProfileState*)s,user,coop,row);}
_Static_assert(NATIVE_KICKBACK_LEVEL==33&&NATIVE_GET_LOADOUT==34&&NATIVE_UNLOCK_STATUS==35&&NATIVE_CAN_BUY==36&&NATIVE_UNLOCK_FIND==24&&NATIVE_UNLOCK_SEEN==32&&NATIVE_SET_LOADOUT==28,"kickbacks as u3x_fixes.cpp uses them");
U3H void *u3h_ona(void){return ona_get();}
U3H uint8_t *u3h_lb_buf(int which){return which==0?lb_rows:which==1?lb_blobs:which==2?lb_names:which==3?lb_trows:lb_tblobs;}
U3H int u3h_m02_lb_local(uintptr_t base,void *s,uint8_t *m,uint32_t board,int32_t req){return m02_lb_local(base,(ProfileState*)s,m,board,req);}
U3H uint32_t u3h_fr_lb_names(uintptr_t base,char *out,uint32_t max){return fr_lb_names(base,out,max);}
U3H void u3h_pm119(uintptr_t base,void *s,uint8_t *param){pm119(base,(ProfileState*)s,param);}
_Static_assert(offsetof(OnlineIfaceA,lb_get)==0x20&&offsetof(OnlineIfaceA,lb_range)==0x28&&offsetof(OnlineIfaceA,lb_update)==0x30&&offsetof(OnlineIfaceA,lb_poll)==0x38&&offsetof(OnlineIfaceA,friend_names)==0x48&&sizeof(LbRowA)==0x80&&LB_TAB==200,"leaderboards as u3x_fixes.cpp uses them");
U3H void u3h_lnb_follow_tick(void *be,uintptr_t base,void *s){lnb_follow_tick((LanBe*)be,base,(ProfileState*)s);}
U3H void u3h_lnb_cli_update(uintptr_t base,void *b){lnb_cli_update(base,(LnbBind*)b);}
U3H void u3h_lnb_send_join(void *be,void *b,uint8_t *ss,int host,int32_t *res){lnb_send_join((LanBe*)be,(LnbBind*)b,ss,host,res);}
U3H void u3h_lnb_rank_stamp(void *be,uint8_t *md,uint32_t len){lnb_rank_stamp((LanBe*)be,md,len);}
U3H uint64_t *u3h_lnb_match_room(void){return &lnb_match_room;}
U3H uint8_t *u3h_lnb_udpbuf(void){return lnb_udpbuf;}
_Static_assert(sizeof(LnbBind)==0x9140&&offsetof(LnbBind,cli)==0x8930&&offsetof(LnbBind,rx)==0x8940&&sizeof(LanBe)==0x249d8&&offsetof(LanBe,b)==0x4b8&&offsetof(LanBe,udp)==0x249bc&&offsetof(LanBe,base)==0x249c8&&offsetof(Probe,create_calls)==0xac&&offsetof(Probe,backend_calls)==0xb0&&offsetof(Probe,last_slot)==0xb4&&NATIVE_CREATE_PLAYER==8&&NETF_SENDTO==3&&NETF_RECVFROM==4,"the LAN backend as u3x_fixes.cpp uses it");
U3H int32_t u3h_pm_type(uintptr_t base,void *s){return pm_type(base,(ProfileState*)s);}
U3H int u3h_pm_coop(uintptr_t base,void *s){return pm_coop(base,(ProfileState*)s);}
U3H void u3h_ol01_tick(uintptr_t base){ol01_tick(base);}
U3H void u3h_rc_auto_tick(uintptr_t base){rc_auto_tick(base);}
U3H void *u3h_emb_fallback(void){return &er119_fb;}
U3H void *u3h_emb_retire_queue(void){return erq119;}
U3H const uint8_t *u3h_emb_zero(void){return er119_zero;}
_Static_assert(sizeof(EmbRet119)==24&&sizeof(Dds119)==88&&sizeof(Lod119)==12&&NATIVE_FIND_MODULE==9,"emblem helpers as u3x_fixes.cpp uses them");
U3H void *u3h_onb_object(void){return &onb_object;}
U3H uint8_t *u3h_onb_msg(void){return onb_msg;}
U3H uint64_t *u3h_onb_pj(void){return onb_pj;}
U3H void **u3h_onb_vt(void){return onb_vt;}
U3H int u3h_smn_send(const void *m,uint32_t n){(void)m;(void)n;return smn_send(m,n);}
U3H void u3h_smn_attach(int on){(void)on;smn_attach(on);}
U3H int u3h_ol_up(void){return OL.st==2;}
U3H int u3h_ol_frame(uint32_t type,const void *m,uint32_t n){uint8_t *p=ol_begin(type,0);if(!p)return 0;copy(p,m,n);return ol_end(p,p+n);}
U3H void u3h_fw_line(const char *a,uint32_t hex,int dig,const char *b,int32_t v){fw_line(a,hex,dig,b,v);}
U3H const char *u3h_fw_sess(uintptr_t base,uint8_t *ss){return fw_sess(base,ss);}
U3H uint32_t u3h_fw_game_ra(uintptr_t base,uintptr_t ra,uintptr_t fp){return fw_game_ra(base,ra,fp);}
U3H int32_t u3h_fw_host_link(uintptr_t base){return fw_host_link(base);}
U3H void *u3h_fl_state(void){return fl_state;}
U3H void u3h_ng_stamp(uintptr_t base,void *s,uint8_t *md){ng_stamp(base,(ProfileState*)s,md);}
U3H void u3h_lnb_marks(uint8_t *guest_wait,uint8_t *host_playing,uint8_t *at_start,uint64_t *followed){*guest_wait=lnb_guest_wait;*host_playing=lnb_host_playing;*at_start=lnb_at_start;*followed=lnb_followed;}
_Static_assert(sizeof(OnbBe)==0x1060&&__builtin_offsetof(OnbBe,bind)==0x30&&__builtin_offsetof(OnbBe,next_ping)==0x50&&__builtin_offsetof(OnbBe,base)==0x1058,"OnbBe as u3x_fixes.cpp uses it");
U3H uint32_t u3h_active_page(uintptr_t base){return active_page(base);}
U3H volatile uint32_t *u3h_w10_diag(void){return w10_d;}
U3H uint64_t u3h_game_call(void *call){return k26_call((K26C*)call);}
_Static_assert(sizeof(V119)==0x160&&offsetof(V119,base)==0x120&&offsetof(V119,ents)==0x128&&offsetof(V119,cb)==0x130&&offsetof(V119,chan)==0x148&&offsetof(V119,kind)==0x150&&offsetof(V119,err)==0x154,"V119 = u3x_fixes.cpp Visitor");
U3H void u3h_decode(void *v,uint8_t *S,uint8_t *g,int32_t a4,int32_t a5){dec119((V119*)v,*(uint8_t**)(S+8),S[0],*(uint32_t*)(S+0x308),(uint8_t**)(g+0x68),a4,a5,*(int32_t*)(g+0x64),gen_skel119(g));}
U3H int32_t u3h_pick_snapshot(uintptr_t base,uint8_t *g,uint32_t *bl){return gen_pick119(base,g,bl);}
U3H uint64_t u3h_call_f32(uintptr_t fn,uint32_t f0,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3){return call_x0_119(fn,f0,a0,a1,a2,a3);}
U3H uint32_t u3h_anim_pack(uintptr_t base,uint8_t *msg,uint8_t *bs,uint8_t *actor,uint8_t **tabs){return anim_pack119(base,msg,bs,actor,tabs,0,2);}
U3H uint32_t *u3h_repl_error(void){return &repl_err119;}
U3H void u3h_repl_loop(uintptr_t base,uint8_t *actor,uint8_t **tabs,uint8_t *msg,uint32_t bits){loop119(base,actor,tabs,msg,bits);}
U3H uint8_t *u3h_emb_team_player(uintptr_t b,int32_t team){return emb_teamnp119(b,team);}
U3H int u3h_emb_is_record(uint64_t p){return emb_isrec119(p);}
U3H uint32_t *u3h_emb_wall_diag(void){return ew119;}
U3H void u3h_rp_assert(uintptr_t base){u3x_stream_assert(base);}   /* r2 S09 C++ */
U3H void u3h_v_pose(void *v,uint32_t f,uint8_t *an,uint32_t i){c6_119((V119*)v,f,an,i);}
U3H void u3h_v_blend(void *v,uint32_t f,uint32_t a,uint32_t b,uint32_t c,uint32_t m){c7_119((V119*)v,f,a,b,c,m);}
U3H void u3h_v_ice(void *v,uint16_t ty,uint32_t i,uint64_t p1,uint64_t p2,uint64_t p3){c9b_119((V119*)v,ty,i,p1,p2,p3);}
U3H void u3h_v_bind(void *v,uint32_t i){c10_119((V119*)v,i);}
U3H void u3h_v_error(void *v,int code){verr119((V119*)v,code);}
U3H uint8_t *u3h_net_art_group(uintptr_t base,uint32_t row,uint32_t col){return net_ag119(base,row,col);}
U3H uint8_t *u3h_anim_by_sid(uint8_t *g,uint32_t sid){return tab_sid119(g,sid);}
U3H int32_t u3h_skeleton(uint8_t *g){return gen_skel119(g);}
U3H int u3h_join_locked(uintptr_t base){return fj_locked(base);}
U3H int u3h_join_can_accept(uint8_t *ps,uint32_t st){return fj_can_accept(ps,st);}
U3H uint64_t u3h_join_party_reply(uintptr_t base){return fj_party_reply(base);}
U3H void u3h_join_info_send(uintptr_t base,const uint8_t *id){fj_info_send(base,id);}
U3H void u3h_join_answer(uintptr_t base,const uint8_t *id,uint64_t party,uint8_t flag){fj_answer(base,id,party,flag);}
U3H uint8_t *u3h_join_request(void){return fj_req;}
U3H uint8_t *u3h_join_request_on(void){return &fj_req_on;}
U3H uint8_t *u3h_join_request_pc(void){return &fj_req_pc;}
U3H int32_t u3h_msg_event(uintptr_t base,uint8_t *id,uint32_t *ty,uint8_t *d,uint32_t max){return ona_get()->msg_event(base,id,ty,d,max);}
U3H int u3h_join_host_answer(uintptr_t base,const uint8_t *id,const uint8_t *d,int32_t n){return fj_host_answer(base,id,d,n);}
U3H int u3h_join_msg_in(uintptr_t base,const uint8_t *id,uint32_t ty,const uint8_t *d,int32_t n){return fj_msg_in(base,id,ty,d,n);}
U3H void *u3h_rc(void *m_,int field){RcMem *m=(RcMem*)m_;
 switch(field){
  case 0:return m->me;case 1:return m->pf_rx;case 2:return &m->pf_rx_len;case 3:return m->pf_rec;case 4:return (void*)&m->pf_state;
  case 5:return &m->pf_http;case 6:return &m->pf_body;case 7:return &m->pf_dec;
  case 8:return &m->sm_ip;case 9:return &m->sm_port;case 10:return (void*)&m->sm_state;case 11:return &m->sm_fd;case 12:return m->sm_sh;
  case 13:return &m->sm_txlen;case 14:return &m->sm_tries;case 15:return &m->sm_next_ping;case 16:return &m->sm_hs;case 17:return (void*)&m->sm_dirty;
  case 18:return &m->ticket_len;case 19:return m->ticket;case 20:return m->wbuf;case 21:return m->tk_rx;case 22:return &m->ban_len;case 23:return m->ban_rx;
  case 24:return (void*)&m->n18_state;case 25:return m->srv_host;case 26:return m->srv_port;
  case 27:return m->hello_rx;case 28:return &nl_hr;   /* r2 G15: the last hello reply and hello value */
  case 30:return &sm_keyok;case 31:return sm_keyb;case 32:return &rp_st;case 33:return &rp_try;case 34:return &nl_tk_ok;case 35:return &nl_rep_ip;case 36:return &nl_rep_port;
  case 37:return m->ox_rec;case 38:return (void*)&ox_state;case 39:return ox_name;   /* r2 S05: the other player's record, its state, its name */
  case 40:return m->ox_keep;   /* v7.228 #84: the Statistics card's copy */
 }
 return 0;}
_Static_assert(sizeof(plat_sock)==8&&sizeof(((RcMem*)0)->srv_host[0])==64&&sizeof(((RcMem*)0)->pf_rx)==0x3000&&sizeof(((RcMem*)0)->ban_rx)==0x100,"RcMem fields as u3x_fixes.cpp reads them");
U3H uint64_t u3h_net_connect(uint32_t ip,uint32_t port){return nl_connect(ip,port);}
U3H int u3h_net_sendall(uint64_t f,const uint8_t *p,int n){return nl_sendall(f,p,n);}
U3H int u3h_net_recv(uint64_t f,void *b,int n,int flags){return plat_sock_recv(f,b,n,flags);}
U3H void u3h_net_close(uint64_t f){plat_sock_close(f);}
U3H int u3h_net_error(void){return plat_sock_err();}
U3H void u3h_net_nonblock(uint64_t f,uint32_t on){plat_sock_nonblock(f,on);}
U3H void u3h_utc(uint16_t *st){plat_utc(st);}
U3H int u3h_unseal(uint8_t *rec){return pf_unseal(rec);}
U3H const char *u3h_profile_host(void){return rp_host;}
U3H int u3h_sm_recv(void *m,uint64_t f,uint8_t *b,int want,int all){return sm_recv((RcMem*)m,f,b,want,all);}
U3H uint32_t u3h_dns(void){return nl_dns();}
U3H void u3h_sleep_ms(uint32_t ms){plat_sleep_ms(ms);}
U3H int u3h_resolve(const char *host,uint32_t *ip){return plat_resolve(host,ip);}
U3H uint32_t u3h_parse_ipv4(const char *t){return parse_ipv4(t);}
U3H int u3h_hello(void *m,uint64_t f,const char *name){return nl_hello((RcMem*)m,f,name);}
U3H int u3h_xchg(void *m,uint64_t f,const uint8_t *d,uint32_t n,uint8_t *o,uint32_t cap){return nl_xchg((RcMem*)m,f,d,n,o,cap);}
U3H void u3h_so_note(const char *a,const char *nm,int32_t v,const char *b){so_note(a,nm,v,b);}
U3H void u3h_pl_say(uintptr_t base,void *p,int kind){RcMem *m=rc_m;if(m)pl_say(base,m,(PlPeer*)p,kind);}   /* v7.253 link */
U3H void u3h_pf_fetch(void *m,uint32_t ip){pf_fetch((RcMem*)m,ip);}
U3H void u3h_pf_note(void *m,const char *why){pf_note((RcMem*)m,why);}
U3H void u3h_cin_netinit(uintptr_t base,void *s){cin_netinit(base,(ProfileState*)s);}
U3H void u3h_j07_rec(uintptr_t base){j07_rec(base);}
U3H void u3h_j07_zeroed(void){j07_zeroed();}
U3H int u3h_lan_party_size(uintptr_t base){return lan_party_size(base);}
_Static_assert(sizeof(LobbyRow)==12&&offsetof(LobbyRow,action)==8,"LobbyRow = 3 words");
U3H const uint32_t *u3h_lobby_rows(uintptr_t base,uint32_t *n){return (const uint32_t*)lobby_rows(base,n);}
U3H void u3h_lnb_find_party(uintptr_t base){lnb_find_party(base);}
U3H void u3h_splitscreen(uintptr_t base,void *s){splitscreen(base,(ProfileState*)s);}
U3H void u3h_net_pick(void){plat_net_pick();}
U3H uint32_t u3h_fr_tab(uintptr_t base,void *s){return fr_tab(base,(ProfileState*)s);}
U3H void u3h_fi_mark_seen(uintptr_t base,void *s){fi_mark_seen(base,(ProfileState*)s);}
U3H void u3h_fi_refresh(uintptr_t base,void *s,int notify){fi_refresh(base,(ProfileState*)s,notify);}
U3H uint8_t *u3h_fr_ent(uintptr_t base,uint32_t i){return fr_ent(base,i);}
U3H int u3h_fr_strcmp(uintptr_t base,const void *a,const void *b){return fr_strcmp(base,a,b);}
U3H void u3h_fr_icon22(int32_t *ev,int32_t v){fr_icon22(ev,v);}
U3H int32_t u3h_fr_state_icon(uintptr_t base,uint8_t *e){return fr_state_icon(base,e);}
U3H char *u3h_fr_buffer(void){return fr_buf[fr_bufi++&3];}
U3H uint64_t u3h_fi_time(int32_t i){return fi_time[i];}
U3H int32_t *u3h_fi_list_selection(void){return &fi_lsel;}
U3H const char *u3h_fi_ago(uintptr_t base,void *s,uint32_t sec){return fi_ago(base,(ProfileState*)s,sec);}
U3H uint8_t *u3h_spot_flags(void){return spot1_119;}
U3H uint8_t *u3h_netgame(uintptr_t base,void *s){return netgame_cur(base,(ProfileState*)s);}
U3H int64_t u3h_lnb_call(void *o,int slot){return lnb_call(o,slot);}
U3H void u3h_cm_lanaddr(uintptr_t base,const char *name,uint32_t ip){lnb_cm_lanaddr(base,name,ip);}
U3H volatile uint8_t *u3h_elim_received(void){return &lnb_elim_rx;}
_Static_assert(offsetof(AdvRules,respawn)==4&&offsetof(AdvRules,weapon)==12&&offsetof(AdvRules,f1)==16&&offsetof(AdvRules,f2)==17,"AdvRules as u3x_fixes.cpp writes it");
U3H uint8_t *u3h_adv_rules(void){return (uint8_t*)adv();}
U3H uint8_t *u3h_adv_received(void){return &lnb_adv_rx;}
U3H int u3h_sym_ready(uintptr_t base,void *s,uint32_t id){return sym_ready(base,(ProfileState*)s,id);}
U3H uint8_t *u3h_coop_weapon(void *s,uint32_t i){return coop_weapon((ProfileState*)s,i);}
U3H void u3h_coop_mod_sound(uintptr_t base,void *s,uint32_t user,uint32_t wid,uint8_t *mods,uint32_t n,int32_t row){k49_coopmod(base,(ProfileState*)s,user,wid,mods,n,row);}
U3H int u3h_unlock_status(uintptr_t base,void *s,uint32_t user,uint32_t id,uint32_t mod){return unlock_status(base,(ProfileState*)s,user,id,mod);}
U3H void u3h_money_text(uintptr_t base,void *s,int32_t *ev){money_text(base,(ProfileState*)s,ev);}
U3H uint8_t *u3h_weapon_def(void *s,uint32_t id){return weapon_def((ProfileState*)s,id);}
U3H void u3h_set_icon(uintptr_t base,int32_t *ev,uint32_t id){set_icon_safe(base,ev,id);}
U3H uint32_t u3h_mod_icon(void *s,uint32_t bit){return mod_icon((ProfileState*)s,bit);}
U3H void u3h_lock_overlay(int32_t *ev){set_lock_overlay(ev);}
U3H void u3h_preview_mods(uintptr_t base,uint32_t mask){j11_preview(base,mask);}
U3H uint32_t u3h_sincos(uint32_t x,uint32_t cosine){return sincos119(x,cosine);}
U3H void u3h_ring_colour(uint32_t *col){h08_ringcol(col);}
U3H uint32_t *u3h_t009_diag(void){return t009d;}
U3H uint8_t *u3h_netgame_entry(uintptr_t base,void *s){return pm_ngentry(base,(ProfileState*)s);}
U3H int u3h_coop(uintptr_t base,void *s){return pm_coop(base,(ProfileState*)s);}
U3H uint32_t *u3h_scene_was(void){return &k34_was;}
U3H uint8_t *u3h_cm_entry(uintptr_t base,int i){return lnb_cm_entry(base,i);}
U3H uint32_t u3h_members(uint8_t *S,uint8_t **out){return ec_members(S,out);}
U3H int u3h_link_timeout(uintptr_t base,uint8_t *e){return gt_link_timeout(base,e);}
U3H void u3h_sync_request(uintptr_t base){gt_sync_request(base);}
U3H uint32_t u3h_player_fill(uintptr_t base,void *s,uint8_t *msg,uint8_t *pl){return player_fill119(base,(ProfileState*)s,msg,pl);}
U3H uint8_t *u3h_camera_manager(uintptr_t base){return rp_cammgr(base);}
U3H uint64_t u3h_rp_fcall(uint64_t *r){return rp_fcall(r);}
U3H uint8_t *u3h_friend_storage(int which){switch(which){case 0:return nf_ent;case 1:return nf_pmv;case 2:return nf_newv;case 3:return nf_blk[0];default:return nf_blk[1];}}
U3H int32_t u3h_friend_count(uintptr_t base){return ona_get()->fr_count(base);}
U3H int32_t u3h_friend_get(uintptr_t base,uint32_t i,uint8_t *id,uint8_t *pr){return ona_get()->fr_get(base,i,id,pr);}
U3H int32_t u3h_presence_set(uintptr_t base,const uint8_t *d,uint32_t options){return ona_get()->presence_set(base,d,options);}
U3H void u3h_fr_sort(uint8_t *v,int64_t n){fr_sort(v,n);}
U3H uint32_t u3h_fr_key(uintptr_t base){return FR_KEY(base);}
U3H uint8_t *u3h_lg_profile(uintptr_t base,uint32_t user){return lg_profile(base,user);}
U3H uint8_t *u3h_lg_rec(uintptr_t base,void *s,uint8_t *p){return lg_rec(base,(ProfileState*)s,p);}
/* the presence data's match end time: 0 when the match has no time limit */
U3H int u3h_match_end_time(uintptr_t base,void *s,int64_t *out){return u3x_match_end_time(base,s,out);}   /* r2 G18 */
U3H uint32_t u3h_kr_statw(uintptr_t base,uint32_t idx){return kr_statw(base,idx);}
U3H void u3h_kr_stat(uintptr_t base,void *s,uint32_t id,uint32_t amount,uint8_t *np){kr_stat(base,(ProfileState*)s,id,amount,np);}
U3H uint8_t *u3h_kr_prec(uint8_t *S,uint8_t *np){return kr_prec(S,np);}
U3H uint8_t *u3h_kr_np_by_id(uintptr_t base,uint32_t id){return kr_np_by_id(base,id);}
_Static_assert(sizeof(np119[0])==8,"np119 entries as u3x_fixes.cpp reads them");
U3H uint8_t *u3h_np119(void){return (uint8_t*)np119;}
U3H void u3h_taunt_want(uintptr_t base,uint32_t id){taunt_want119(base,id);}
U3H void u3h_text_num(uintptr_t base,void *s,char *buf,uint32_t size,uint32_t id,int32_t v){text_num(base,(ProfileState*)s,buf,size,id,v);}
U3H int u3h_fr_in_session(uintptr_t base,uint8_t *e){return fr_in_session(base,e);}
U3H int u3h_fr_in_title(uint8_t *e){return fr_in_title(e);}
U3H uint8_t *u3h_fr_pdata(uintptr_t base,uint8_t *e){return fr_pdata(base,e);}
U3H void u3h_fr_refresh(uintptr_t base){fr_refresh(base);}
U3H int u3h_net_coop_mode(uintptr_t base,void *s){return net_coop_mode(base,(ProfileState*)s);}
U3H int u3h_np_alive(void *s,uint8_t *p){return np_alive((ProfileState*)s,p);}
U3H uint32_t u3h_respawn_delay(void *s,uint8_t *p){return respawn_delay_bits((ProfileState*)s,p);}
U3H int64_t u3h_f_ticks(uint32_t f,int64_t half){return f_ticks(f,half);}
U3H uint8_t *u3h_fr_find(uintptr_t base,const uint8_t *nm){return fr_find(base,nm);}
U3H int32_t u3h_pm_add(uintptr_t base,const uint8_t *nm,const char *t){return ona_get()->pm_add(base,nm,t);}
U3H int32_t u3h_pm_count(uintptr_t base){return ona_get()->pm_count(base);}
U3H int32_t u3h_pm_get(uintptr_t base,uint32_t i,uint8_t *id){return ona_get()->pm_get(base,i,id);}
U3H int32_t u3h_fr_event(uintptr_t base,uint8_t *id){return ona_get()->fr_event(base,id);}
U3H int u3h_take_rebuild(void){return so_take_rebuild();}
U3H volatile uint32_t *u3h_s16_diag(void){return s16_d;}
U3H uint32_t u3h_crc_sid(const char *p){return crc_sid(p);}
U3H uint32_t *u3h_h08_state(int which){switch(which){case 0:return (uint32_t*)h08_obj;case 1:return h08_gen;case 2:return h08_chg;case 3:return (uint32_t*)h08_own;default:return h08_end;}}
_Static_assert(sizeof(GtSample)==16&&offsetof(GtSample,half)==8,"GtSample as u3x_fixes.cpp reads it");
U3H uint32_t *u3h_time_sync(int which){switch(which){case 0:return (uint32_t*)&gt_nsmp;case 1:return (uint32_t*)gt_smp;case 2:return &gt_rng;
 case 3:return (uint32_t*)&lnb_resync_on;case 4:return (uint32_t*)&rs_host_t;case 5:return (uint32_t*)&rs_used;default:return (uint32_t*)&rs_pend;}}
U3H void u3h_sync_reset(void){gt_sync_reset();}
U3H void u3h_set_icon_plain(uintptr_t base,int32_t *ev,uint32_t id){set_icon(base,ev,id);}
U3H uint8_t *u3h_l01_state(int which){switch(which){case 0:return (uint8_t*)l01_d;case 1:return (uint8_t*)l01_q;case 2:return (uint8_t*)l01_t;case 3:return (uint8_t*)l01_back;case 4:return (uint8_t*)&l01_pawtex;default:return (uint8_t*)&l01_star1;}}
U3H int32_t u3h_icon_index(uintptr_t base,uint32_t id){return icon_index(base,id);}
U3H uint32_t u3h_h13_mode(void){return h13_mode();}
U3H uint32_t *u3h_w03_diag(void){return w03_d;}
U3H int32_t u3h_kr_mode_type(uintptr_t base){return kr_mode_type(base);}
U3H int u3h_kr_30feec(uintptr_t base){return kr_30feec(base);}
U3H int u3h_cam_fixed(uintptr_t base,void *s,uint8_t *p,int32_t idx){return cam_fixed(base,(ProfileState*)s,p,idx);}
U3H void *u3h_lnb_setup(uintptr_t base,void *s){void *s0;__asm__ volatile("leaq lnb_s0(%%rip),%0":"=r"(s0));return u3x_lan_setup(base,s,lnb_vt,&lnb_object,s0);}   /* r2 G08 */
U3H void *u3h_lnb_object(uintptr_t base){return lnb_obj(base);}
U3H int32_t u3h_gt_open(uintptr_t base){return gt_open(base);}
U3H void u3h_gt_close(uintptr_t base){gt_close(base);}
U3H void u3h_cm_init_lan(uintptr_t base){lnb_cm_init_lan(base);}
U3H void u3h_cm_shutdown(uintptr_t base){lnb_cm_shutdown(base);}
U3H void *u3h_online_manager(uintptr_t base){return onb_mgr(base);}
U3H int u3h_onb_lan_flag(void){return onb_lan_flag();}
U3H int u3h_profile_new_marker(uintptr_t base,int32_t *ev){return profile_new_marker(base,ev);}
U3H const char *u3h_onp_id(void *s){return onp_id((ProfileState*)s);}
U3H int u3h_onm_players(uintptr_t base,int32_t *ev,void *s,const char *name){return onm_players(base,ev,(ProfileState*)s,name);}
U3H int u3h_i01_party(uintptr_t base,int32_t *ev,void *s,const char *name){return i01_party(base,ev,(ProfileState*)s,name);}
_Static_assert(offsetof(ExtState,sw)==0x2130&&offsetof(ExtState,rb)==0x31b0&&offsetof(ExtState,fsw)==0x3a70&&offsetof(ProfileState,lobby_selected)==692,"lobby list state as u3x_fixes.cpp uses it");
U3H int u3h_m04_lan(uintptr_t base){return m04_lan(base);}
U3H volatile uint32_t *u3h_m04_diag(void){return m04_d;}
U3H int u3h_np_has_effect(void *s,uint8_t *p,uint32_t h){return np_has_effect((ProfileState*)s,p,h);}
U3H uint8_t *u3h_screen_player(uintptr_t base,uint8_t *p){return screen_player(base,p);}
U3H int u3h_net_late_joining(uintptr_t base){return net_late_joining(base);}
U3H void u3h_spawn_fade(uintptr_t base,void *s,uint8_t *p,int on){spawn_fade(base,(ProfileState*)s,p,on);}
U3H int u3h_spawn_locator(uintptr_t base,void *s,uint8_t *p,void *loc,uint32_t spawner,uint32_t index){return spawn_locator(base,(ProfileState*)s,p,loc,spawner,index);}
U3H void u3h_spawn_region_request(uintptr_t base,void *s,uint8_t *p,uint32_t spawner){spawn_region_request(base,(ProfileState*)s,p,spawner);}
U3H int u3h_spawn_levels_ready(uintptr_t base,void *s,uint32_t spawner){return spawn_levels_ready(base,(ProfileState*)s,spawner);}
U3H int32_t u3h_netgame_type(uintptr_t base,void *s){return netgame_type(base,(ProfileState*)s);}
U3H int u3h_vis_oob_tick(uintptr_t base,void *s,uint8_t *p,uint8_t *pl,int32_t now,int test){return vis_oob_tick(base,(ProfileState*)s,p,pl,now,test);}
U3H void u3h_camera_tick(uintptr_t base,void *s,uint8_t *p,int idx){camera_tick(base,(ProfileState*)s,p,idx);}
_Static_assert(NATIVE_NETPLAYER_SPAWN==53&&NATIVE_KILL_PROCESS==57&&offsetof(ExtState,oob)==0x2070,"respawn natives / oob as u3x_fixes.cpp uses them");
U3H void u3h_gt_stamp(uintptr_t base,uint8_t *sub,int off){gt_stamp(base,sub,off);}
U3H void u3h_gt_free(uintptr_t base,void *p){GT_FREE(base,p);}
U3H volatile uint32_t *u3h_bc_state(int which){return which?&bc_reads:&bc_where;}
_Static_assert(sizeof(EmbRec119)==0x50&&offsetof(EmbRec119,pin)==0x24&&offsetof(EmbRec119,used)==0x26,"EmbRec119 as u3x_fixes.cpp reads it");
U3H uint8_t *u3h_emb_np(uintptr_t b,uint32_t i){return emb_np119(b,i);}
U3H void u3h_emb_new_records(uintptr_t b,uint32_t off,uint32_t size){emb_newrecs119(b,off,size);}
U3H void u3h_emb_set_record(uintptr_t b,uint8_t *np,int32_t k,uint64_t r){emb_setrec119(b,np,k,r);}
U3H void u3h_emb_free_record(uintptr_t b,uint64_t r){emb_rfree119(b,(EmbRec119*)r);}
U3H uint8_t *u3h_emb_profile(uintptr_t b,uint32_t u){return emb_prof119(b,u);}
U3H void u3h_emb_bind(uintptr_t b,void *s){emb_dcbind119(b,(ProfileState*)s);}
U3H void u3h_emb_frame_parts(uintptr_t b,void *s,int which){if(which==0)emb_fb119(b);else if(which==1)emb_retick119(b);else emb_pass119(b,(ProfileState*)s);}
U3H uint64_t u3h_emb_alloc_default(uintptr_t b){return u3x_emblem_default_record(b);}   /* r2 G58 C++ */
U3H uint8_t *u3h_emb_records(uint8_t **flag){*flag=&er119_flag;return (uint8_t*)er119;}
U3H int u3h_onb_shell_route(uintptr_t base){return onb_shell_route(base);}
U3H int u3h_online_config(void *s){if(!OL.cfg_read){OL.cfg_read=1;ol_read_cfg((ProfileState*)s);}return OL.cfg_ok;}
U3H int u3h_online_cfg_ok(void){return OL.cfg_ok;}
U3H int32_t u3h_online_status(void){return OL.st;}
U3H int u3h_smn_up(void){return smn_up();}
U3H int u3h_rc_signing_in(void){return rc_signing_in();}
U3H int u3h_offline_ok(void){return onb_offline_ok();}
U3H void u3h_go_offline(void){onb_go_offline();}
U3H void u3h_set_onb_mode(int m){onb_mode=(uint8_t)m;}
U3H int u3h_onb_mode_get(void){return onb_mode;}
U3H int u3h_k01_play_online(uintptr_t base,void *s){return k01_play_online(base,(ProfileState*)s);}
U3H void u3h_k01_lan(void){k01_lan();}
U3H uint32_t u3h_k01_back_page(void){return k01_back_page();}
U3H void u3h_onp_name_apply(uintptr_t base){onp_name_apply(base);}
U3H void u3h_k43_step(uintptr_t base,uint32_t v){k43_step(base,v);}
U3H int u3h_onp_pending(void){return onp_pending();}
U3H int u3h_srv_retry_pending(void){return srv_retry_pending();}
U3H int32_t u3h_rc_state(void){return rc_state;}
/* v7.312: what the RPCN sign-in is doing, in a few words (at most 20 characters), for the Play Online failure note */
U3H const char *u3h_rc_state_name(void){int rs=rc_state;
 return rs==RC_IDLE?((!rp_val[RP_ID][0]||!rp_val[RP_PASS][0])?"no account set":"not signed in"):rs==RC_CONNECT||rs==RC_TLS||rs==RC_LOGIN||rs==RC_TICKET?"signing in":
  rs==RC_READY?"signed in":rs==RC_E_NOTLS?"not available":rs==RC_E_DNS?"no internet":rs==RC_E_CONN?"can't connect":rs==RC_E_TLS?"secure link failed":
  rs==RC_E_LOST?(u3x_lso_active()?"launcher signed out":"disconnected"):rs==RC_E_LOGIN?"login error":rs==RC_E_TICKET?"ticket refused":rs==RC_E_NAME?"wrong account":rs==RC_E_PASS?"wrong password":
  rs==RC_E_TOKEN?"wrong token":rs==RC_E_DUP?"signed in elsewhere":"unknown state";}
/* v7.312: where the sign-in settings come from: 1 the launcher, 2 u3-rpcn.cfg (an account set), 0 none */
U3H int u3h_rp_settings(void){return rp_lh_state==1?1:(rp_val[RP_ID][0]&&rp_val[RP_PASS][0])?2:0;}
U3H uint32_t u3h_profile_state(int *has){RcMem *pm=rc_m;*has=pm!=0;return pm?__atomic_load_n(&pm->pf_state,__ATOMIC_ACQUIRE):1u;}
U3H int u3h_rc_server_ready(void){return rc_running&&rc_srv==1;}
/* v7.316: the server sign-in again for Play Online (srv_again_tick). op 1: ask for it (1 asked, 0 nothing to do: not
 * signed in to the server); op 0: 1 while it is asked or runs */
U3H int u3h_srv_again(int op){
 if(op==1){RcMem *am=rc_m;if(!rc_running||rc_srv!=1||!am||!am->ticket_len)return 0;
  __atomic_store_n(&srv_again,1,__ATOMIC_RELEASE);return 1;}
 return rc_running&&__atomic_load_n(&srv_again,__ATOMIC_ACQUIRE)!=0;}
U3H void u3h_profile_retry(void){__atomic_store_n(&pf_want,1u,__ATOMIC_RELEASE);}
U3H void u3h_pl_open(uintptr_t base){if(pl_open_fn)pl_open_fn(base);}
U3H char *u3h_cin_cat(char *o,char *end,const char *t){return cin_cat(o,end,t);}
U3H char *u3h_cin_num(char *o,char *end,int64_t v,int width){return cin_num(o,end,v,width);}
_Static_assert(offsetof(CinTm,min)==4&&offsetof(CinTm,hour)==8&&offsetof(CinTm,mday)==12&&offsetof(CinTm,mon)==16&&offsetof(CinTm,year)==20,"CinTm as u3x_fixes.cpp reads it");
U3H const int32_t *u3h_cin_localtime(const int64_t *t){return (const int32_t*)cin_localtime(t);}
U3H char *u3h_cin_buffer(int which){return which?cin_tmp:cin_txt;}
U3H void u3h_mp_quit(uintptr_t base,void *s){mp_quit119(base,(ProfileState*)s);}
U3H int32_t u3h_server_notice(uintptr_t base,int32_t *arg){int32_t k=ona_get()->server_notice(base,arg);if(k==1)u3x_fam_notice1(base);return k>=0?k:u3x_svc_ban_notice(base,arg);}   /* v7.254 svc: else the sign-in ban answer (R9); v7.254 fam (NP-R6): notice 1 = emblems to the default */
U3H int u3h_chat_restricted(uintptr_t base){return ona_get()->chat_restricted(base);}
U3H int32_t u3h_tab_find(uint8_t *t,uint32_t key){return tab_find119(t,key);}
U3H uint8_t *u3h_find_art_group_name(uintptr_t base,const char *name){return find_art_group(base,name);}
_Static_assert(sizeof(BR119)==0x20&&offsetof(BR119,lim)==0x14&&offsetof(BR119,err)==0x18,"BR119 = u3x_fixes.cpp BitReader");
U3H int u3h_stage_unwant(uintptr_t base,uint32_t sid){return stage_unwant(base,sid);}
_Static_assert(offsetof(ExtState,lob)==0x1ff0&&offsetof(ExtState,lob2)==0x2030&&NATIVE_NAME_HASH==40&&NATIVE_LEVEL_REQUEST==41&&NATIVE_LEVEL_FIND==42,"level want state as u3x_fixes.cpp uses it");
_Static_assert(NATIVE_SPAWNER_FIND==58,"spawner native as u3x_fixes.cpp uses it");
_Static_assert(offsetof(ExtState,krp)==0x2d70&&KR_NOPTS==0x4000u&&KR_NOPOPUP==0x8000u,"krp / switches as u3x_fixes.cpp uses them");
_Static_assert(L01_MAGIC==0x4c303142u&&NATIVE_VTEX_FIND==20,"l001 constants as u3x_fixes.cpp uses them");
_Static_assert(offsetof(ExtState,spoiler_sel)==0x180&&offsetof(ExtState,spoiler_toggle)==0x190&&NATIVE_LOOKUP_SYMBOL==13,"spoiler state as u3x_fixes.cpp uses it");
_Static_assert(offsetof(ProfileState,lookup)==656&&FR_IN==1,"lookup / FR_IN as u3x_fixes.cpp uses them");
_Static_assert(sizeof(KRec)==0x28&&offsetof(KRec,f25)==0x25&&offsetof(ExtState,krb)==0x2d90,"KRec / krb as u3x_fixes.cpp reads them");
_Static_assert(sizeof(RpLoc)==0x20,"RpLoc = 8 floats");
_Static_assert(offsetof(ProfileState,profile_base)==760,"profile_base as u3x_fixes.cpp writes it");
_Static_assert(sizeof(LnbSock)==12&&sizeof(SceSockaddrIn)==16&&offsetof(SceSockaddrIn,addr)==4&&offsetof(ExtState,net)==0x200&&NETF_RECV==11&&NETF_CTL_INFO==6,"socket layout as u3x_fixes.cpp uses it");
_Static_assert(offsetof(ProfileState,reserved)==84&&offsetof(ProfileState,profiles)+offsetof(ProfileFile,names)==136,"ProfileState as u3x_fixes.cpp reads it");
/* ===== r2 exports (G41-G52, G61, S06): one-line U3H exports the reimpl2 parts of these groups call ===== */
/* G49: the first id of the 15 consecutive animation layers that are never sent (a single id: named constant) */
#define LAYER_RANGE_FIRST 0xb4e30afau
U3H uint32_t u3h_layer_range_first(void){return LAYER_RANGE_FIRST;}
/* ===== end of r2 exports (G41-G52, G61, S06) ===== */

/* r2 private groups (G15, G16, S05; their code is in the private u3x_private.cpp): the C part's own glue and platform calls
 * they use */
U3H int u3h_random(void *b,uint32_t n){return plat_random(b,n);}
U3H uint64_t u3h_plat_sock_open(int family,int type,int protocol){return plat_sock_open(family,type,protocol);}
U3H int u3h_plat_sock_timeout(uint64_t f,int option,int32_t ms){return plat_sock_timeout(f,option,ms);}
U3H int u3h_plat_sock_connect(uint64_t f,uint32_t ip,uint16_t port_network_order){return plat_sock_connect(f,ip,port_network_order);}
U3H int u3h_plat_sock_send(uint64_t f,const void *b,int n,int flags){return plat_sock_send(f,b,n,flags);}
U3H int u3h_mp_natives_ok(uintptr_t base){return mp_natives_ok(base);}
U3H int u3h_mp_load(uintptr_t base,void *s_,uint32_t slot,uint8_t *lan_copy){   /* the online / LAN read of the profile start */
 ProfileState *s=(ProfileState*)s_;
 onp_on=(uint8_t)!onb_lan_flag();onp_overrides(base);   /* op01: online backend = the online profile and slot file; op05 */
 int r=onp_on?onp_load(base,s,slot,lan_copy):mp_read(base,s,slot,lan_copy);
 return onp_fail?-2:r;}   /* op03: no record from the server */
U3H void u3h_l01_apply(uintptr_t base,void *s,uint8_t *profile,uint32_t slot){l01_apply(base,(ProfileState*)s,profile,slot);}
/* ===== r2 exports (merge-prep p3: G30-G40, S01-S03): one-line U3H exports the reimpl2 parts call ===== */
U3H void u3h_n09_reset(uintptr_t base){n09_reset(base);}   /* G30, G36 */
U3H void u3h_n02_arm(uint32_t now){n02_gone=0;n02_tarm=now;}   /* G30, G36 */
U3H void u3h_rp_tick(uintptr_t base,void *s){rp_tick(base,(ProfileState*)s);}   /* G33 */
U3H void u3h_fi_netinit(uintptr_t base,void *s){fi_netinit(base,(ProfileState*)s);}   /* G39 */
U3H volatile uint8_t *u3h_elim_send(void){return &lnb_elim_tx;}   /* G35 */
U3H uint32_t *u3h_onm(void){return (uint32_t*)&onm;}   /* G36, S01 */
U3H void u3h_onm_arm(uintptr_t base){onm_arm(base);}   /* G36 */
U3H volatile uint32_t *u3h_k44_diag(void){return k44_d;}   /* G36 */
U3H int32_t *u3h_n04_idx(void){return &n04_idx;}   /* G36, S01 */
U3H volatile uint32_t *u3h_n04_diag(void){return n04_d;}   /* G36, S01 */
U3H uint32_t *u3h_m05_vt(void){return &m05_vt;}   /* G36, S01 */
U3H uint8_t *u3h_mm_bg(void){return &mm_bg;}   /* G36, S01 */
U3H uint8_t *u3h_mm_quiet(void){return &mm_quiet;}   /* G36 */
U3H volatile uint32_t *u3h_m02_diag(void){return m02_d;}   /* S01 */
U3H void u3h_m03_stop(uintptr_t base,int cancel){m03_stop(base,cancel);}   /* S01 */
U3H int32_t u3h_m03_pick(uintptr_t base,void *s){return m03_pick(base,(ProfileState*)s);}   /* S01 */
U3H int32_t u3h_m05_cand(uintptr_t base,void *s,int32_t not_map){return m05_cand(base,(ProfileState*)s,not_map);}   /* S01 */
U3H int u3h_n05_backout(uintptr_t base){return n05_backout(base);}   /* S01 */
U3H void u3h_n05_note(int k,uint32_t v){n05_note(k,v);}   /* S01 */
U3H uint32_t *u3h_n02_gone(void){return &n02_gone;}   /* S01 */
U3H uint32_t *u3h_n02_tarm(void){return &n02_tarm;}   /* S01 */
U3H volatile uint32_t *u3h_n02_diag(void){return n02_d;}   /* S01 */
U3H volatile uint32_t *u3h_onm_diag(void){return onm_d;}   /* S01 */
U3H void u3h_onm_watch(uintptr_t base,void *s){onm_watch(base,(ProfileState*)s);}   /* S01 */
U3H void u3h_mm_log(const char *a,int32_t v,const char *b){mm_log(a,v,b);}   /* S01 */
/* ===== end r2 exports (p3) ===== */
/* ===== r2 exports (p1: film block, G03-G14, S04): one line each, for the reimpl2 C++ (INTEGRATION-PLAN.md 1.3) ===== */
U3H void u3h_gt_entry_reset(uint8_t *e){gt_entry_reset(e);}   /* G07 */
U3H void u3h_onb_cm_np(uintptr_t base,uint8_t *e,const char *name){onb_cm_np(base,e,name);}   /* G07 */
U3H void u3h_pl_drop(const char *name){if(pl_drop_fn)pl_drop_fn(name);}   /* G07 */
U3H void u3h_gt_frame(uintptr_t base){gt_frame(base);}   /* G08 */
U3H void u3h_gt_net_time_block(uintptr_t base){gt_net_time_block(base);}   /* G08 */
U3H void u3h_e03_side(uintptr_t base,void *s){e03_side(base,(ProfileState*)s);}   /* G08 */
U3H void u3h_f05_place(uintptr_t base){f05_place(base);}   /* G08 */
U3H void u3h_k42_clock(uintptr_t base){k42_clock(base);}   /* G08 */
U3H void u3h_k47_hud(uintptr_t base,void *s){k47_hud(base,(ProfileState*)s);}   /* G08 */
U3H void u3h_e01_hud(uintptr_t base,void *s){e01_hud(base,(ProfileState*)s);}   /* G08 */
U3H void u3h_gt_master_channel(uintptr_t base){gt_master_channel(base);}   /* G08 */
U3H void u3h_onb_probe_tick(uintptr_t base){onb_probe_tick(base);}   /* G08 */
U3H uint8_t *u3h_gt_state(int which){return which==0?(uint8_t*)gt_sock:which==1?(uint8_t*)gt_tm:(uint8_t*)&gt_next_req;}   /* G11 */
U3H int32_t u3h_pl_send(const void *data,uint32_t size,uint32_t ip,uint32_t port){return pl_send_fn?pl_send_fn(data,size,ip,port):-2;}   /* G11 */
U3H int32_t u3h_pl_recv(uintptr_t base,void *buffer,uint32_t size,uint32_t *ip,uint32_t *port){return pl_recv_fn?pl_recv_fn(base,buffer,size,ip,port):-2;}   /* G11 */
U3H void u3h_onb_addr_reset(void){onb_addr_reset();}   /* G13 */
/* ===== end of r2 exports (p1) ===== */
/* ===== values of the PS3 game (begin) =====
 * Names and numbers that only the PS3 game has: its list of taunts, the animation packages of its civilians, the weapon
 * actors that a session keeps loaded, the place of the weapon panel and how the stats of a hat read. None of them is in
 * this source: the import reads them from the player's own PS3 files into u3-ps3-values.bin, and the launcher puts that
 * file into the game's /data. Little endian (u3mp/patcher/importer/ps3values.cpp): "U3PV", u32 version 1, then records:
 * u32 kind, u32 count, u32 bytes, data.
 * The launcher leaves that file away while the data of another server is in place, because its other records belong to one
 * server. The records used here do not, so the helper keeps them in a file of its own (u3-ps3-names.bin, the same form)
 * and reads that one when the import's file is not there.
 * Each record is taken once, into memory of its own (every read uses the read buffer again). A record that is missing or
 * not as expected is left out; the game then goes on without it: no name (nothing more is loaded), the weapon panel where
 * PS4 has it, no class for a stat. */
namespace ps3v {
enum:uint32_t{TAUNTS=1,CIVILIANS=3,WEAPON_ACTORS=4,PANEL_PLACE=5,STAT_CLASSES=6,FLAG_STAT=7};   /* the record kinds used here */
/* all zero = not there. Texts lie one after another, each with its end zero; an empty text ends the list */
static char taunts[0x600] EXT_BSS,civilians[0x80] EXT_BSS,weapon_actors[0x400] EXT_BSS;
static uint32_t panel_place[2] EXT_BSS,stat_classes[12] EXT_BSS,flag_stat[1] EXT_BSS;
EXT static uint32_t word(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
/* exactly `count` texts of 1..63 letters and nothing behind the last one */
EXT static void take_texts(char *list,uint32_t room,const uint8_t *d,uint32_t count,uint32_t bytes){
 if(list[0]||bytes>=room)return;
 uint32_t texts=0,letters=0;
 for(uint32_t k=0;k<bytes;k++){
  if(d[k]){if(++letters>63)return;}
  else{if(!letters)return;letters=0;texts++;}}
 if(letters||texts!=count)return;
 while(bytes--)list[bytes]=(char)d[bytes];}   /* from the end: the list is there as soon as its first letter is */
/* exactly `want` words */
EXT static void take_words(uint32_t *to,uint32_t want,const uint8_t *d,uint32_t count,uint32_t bytes){
 if(to[0]||count!=want||bytes!=4*want)return;
 while(want--)to[want]=word(d+4*want);}
/* the file's n bytes at b; a record that goes past the end ends it */
EXT static void take(const uint8_t *b,uint32_t n){
 if(n<8||word(b)!=0x56503355u||word(b+4)!=1)return;   /* "U3PV", version 1 */
 for(uint32_t at=8;n-at>=12;){
  const uint32_t kind=word(b+at),count=word(b+at+4),bytes=word(b+at+8);
  const uint8_t *d=b+at+12;
  if(bytes>n-at-12)return;
  if(kind==TAUNTS)take_texts(taunts,sizeof(taunts),d,count,bytes);
  else if(kind==CIVILIANS)take_texts(civilians,sizeof(civilians),d,count,bytes);
  else if(kind==WEAPON_ACTORS)take_texts(weapon_actors,sizeof(weapon_actors),d,count,bytes);
  else if(kind==PANEL_PLACE)take_words(panel_place,2,d,count,bytes);
  else if(kind==STAT_CLASSES)take_words(stat_classes,12,d,count,bytes);
  else if(kind==FLAG_STAT)take_words(flag_stat,1,d,count,bytes);
  at+=12+bytes;}}
static const char names_path[]=PLAT_DATA_DIR "/u3-ps3-names.bin";
/* the records of the n bytes at b that are used here, into the helper's own file */
EXT static void keep(ProfileState *s,const uint8_t *b,uint32_t n){
 if(!taunts[0]||n<8)return;   /* an old import without them: what is kept stays */
 const int64_t fd=plat_open(s,names_path,0x601,0600);if(fd<0)return;
 plat_write(s,(int)fd,b,8);
 for(uint32_t at=8;n-at>=12;){
  const uint32_t kind=word(b+at),bytes=word(b+at+8);
  if(bytes>n-at-12)break;
  if(kind==TAUNTS||(kind>=CIVILIANS&&kind<=FLAG_STAT))plat_write(s,(int)fd,b+at,12+(uint64_t)bytes);
  at+=12+bytes;}
 plat_close(s,(int)fd);}
}   /* namespace ps3v */
/* u3-ps3-values.bin read into game memory (16 KiB, allocated once); its length, -1 none. First at the start of the game
 * (kind 44), then for the parts of u3x_fixes.cpp that take other records of it (u3x_pv_load, u3x_cg_load) */
EXT static int64_t ps3_file_read(ProfileState *s,const char *path,uint8_t *b){
 const int64_t fd=plat_open(s,path,0,0);if(fd<0)return -1;
 int64_t n=0;for(int64_t got;n<0x4000&&(got=plat_read(s,(int)fd,b+n,(uint64_t)(0x4000-n)))>0;)n+=got;
 plat_close(s,(int)fd);ps3v::take(b,(uint32_t)n);return n;}
U3H int64_t u3h_ps3_values_read(void *s_,const uint8_t **data){
 ProfileState *s=(ProfileState*)s_;static uint8_t *b EXT_BSS;static uint8_t again EXT_BSS;*data=0;
 if(!b)b=(uint8_t*)plat_alloc(0x4000u);if(!b)return -1;
 const int first=!again;again=1;
 const int64_t n=ps3_file_read(s,pv_path,b);
 if(n<0){if(first)ps3_file_read(s,ps3v::names_path,b);return -1;}
 if(first)ps3v::keep(s,b,(uint32_t)n);
 *data=b;return n;}
/* the names by their number, 0 past the last one (r2 G54, G51, S02) */
U3H const char *u3h_taunt_row_name(uint32_t row){return u3x_nth_name(ps3v::taunts,row);}
U3H const char *u3h_civ_package(int which){return which<0?0:u3x_nth_name(ps3v::civilians,(uint32_t)which);}
U3H const char *u3h_multi_all_actor(uint32_t i){return u3x_nth_name(ps3v::weapon_actors,i);}   /* the first 12: the weapon preview set */
/* the place of the weapon panel, x and y as float patterns: 0 PS4's own, 1 the PS3 game's (S06) */
static const float ps4_panel_place[2]={89.0f,54.0f};
U3H const uint32_t *u3h_e01_origin(int which){return which&&ps3v::panel_place[0]?ps3v::panel_place:(const uint32_t*)ps4_panel_place;}
/* how a stat of a hat reads: 1 as its inverse, 2 always "+", 3 better when lower, 0 any other (G53) */
U3H int u3h_stat_class(uint32_t stat){
 for(int i=0;stat&&i<12;i++)if(ps3v::stat_classes[i]==stat)return i<3?1:i<8?2:3;
 return 0;}
U3H uint32_t u3h_stat_flag2_id(void){return ps3v::flag_stat[0];}   /* the stat without a number that PS4's program does not hold; 0 none (G55) */
/* ===== values of the PS3 game (end) ===== */
}  /* extern "C" */
/* ===== u3x (C++): the generated assembly block is not published =====
 * The maintainer's build compiles u3x_fixes.cpp, together with private parts that are not in this repository,
 * to assembly and adds it here as one block (see README.md). Never add or commit such a block. */
