/* ===== agent C ports (gameplay functions, PS3 1.19 deltas, shortcuts). Helper kinds 100..109, x-stub slots
 * 0x11a00..0x11f80, switch words ExtState.ec[0..3], diagnostics ec[4..255]. Included after kr_port.inc (uses its float
 * helpers f_i2f / f_mul / f_div / f_lt). =====
 *
 * ec[16] kr 1.19 mode-10 doubled kill points (c001), ec[17] late-join fade 1.19 type-10 checks (c002),
 * ec[18..23] late-join closed check (kind 100): [18] calls, [19] type-10 answers, [20] last answer, [21] last lead team,
 * [22] last lead score, [23] last round | rounds << 16. */
#pragma clang section rodata=".rodata.ext"   /* agent C constants go to the ext code segment (main helper area is nearly full) */


EXT static int latejoin_closed119(uintptr_t base,ProfileState *s,uint64_t *regs){return u3x_latejoin_closed(base,s,regs);}   /* v7.213 C++ (G35) */

EXT static int elim_round_end_hold(uintptr_t base,ProfileState *s,uint64_t *regs){(void)s;return u3x_gaps_elim_hold(base,regs);}   /* v7.213 C++ (G35); v7.254 open O2: + the owner's 152 */
EXT static void elim_wait_text(uintptr_t base){u3x_gaps_elim_text(base);}   /* v7.213 C++ (G35); v7.254 open O2: + a received 152 */

/* ---- c004: the net game manager's start values ----
 * A few fields of the manager must have their start values before a match reads them, and PS4 sets them nowhere. The helper
 * sets them when multiplayer starts: +0x350 = -1 (no saved random seed; the game stops when it is anything else), +0x354,
 * +0x358 and +0x35c = 0, +0x6a24 = 0 (the flag camera_tick reads), +0x6a48 = 2 (difficulty Normal). Players and the net game
 * are set up by the helper's lobby at "Start Game".
 * loadout_tick still corrects a seed of 0 to -1, as a safety net that counts (ec[30]). ec[29] counts the calls. */
static void match_defaults_init(uintptr_t base){
 uint8_t *m=(uint8_t*)(base+0x17cb060u);
 u3x_match_defaults(m);   /* v7.113 C++ */
 X.ec[29]++;}

/* ---- c005: the taunts of 1.19 are loaded for a match ----
 * A taunt's animations are in a package of their own, which must be wanted before the match loads. taunt_want119(id) does
 * that: it finds the taunt's row in the table 0xb2b6e512 / 0x4240ef2e and wants the package with the row's name. Row 0 and the
 * taunt 0x0e69839d ("multi-celebrate-none") have none. PS4's table holds only the id of a name, so the names come from the
 * player's own PS3 files, which the import reads (u3h_taunt_row_name, "values of the PS3 game" in u3_lan_profiles.cpp); a name
 * is used only when its id is the row's id.
 * Kind 103 in the match setup (0x72b570) wants the taunt the player's character started last, and also the one before it when
 * Player+0xcea is set (the character of the lobby). The taunt controller is at Player+0x6e8, its current taunt at +0x128. PS4
 * does not keep the one before, so kind 104 notes it when a taunt starts (0xb85126). The taunts of the other players: c006.
 * Switch U3MP_TAUNT119=0 (ec[0] bit 3). Diagnostics: ec[31] kind 103 runs, ec[32] packages wanted, ec[33] last id wanted,
 * ec[34] ids whose row has no known name, ec[35] starts noted, ec[36] last one before. */
static void taunt_want119(uintptr_t base,uint32_t id){u3x_taunt_want(base,id);}   /* PS3 1.19 f_30af18; r2 G54 C++ */
/* kind 104: PS4 vt5 Start 0xb85010 at its store 0xb85126 (mov [r14+0x128],esi), arg = controller (r14): 1.19 0x57447c's
 * "+0x70 = +0x74" before the new id is stored. */
EXT static void taunt_start_rec119(uintptr_t base,uint8_t *tc){u3x_taunt_start_record(base,tc);}   /* r2 G54 C++ */
/* kind 103: PS4 match setup 0x72b570 at 0x72d12d (right after the anim-proto-multiplayer want, before anim-proto-shield) =
 * PS3 1.19 0x3204a8..0x32054c. */
EXT static void match_taunt_wants119(uintptr_t base){u3x_match_taunt_wants(base);}   /* r2 G54 C++ */

/* ---- c006: what players tell each other in 1.19: taunt, hat stats and more; hat stats in a match ----
 * Player info (message 0x3a). 1.19 sends four more things than PS4: the ND paw (+0x25 bit 3, from profile +0x2164), the
 *   rank index (+0x69), hat stats off (+0x6a, from profile +0x215c, the row of a007) and the equipped taunt (+0xc0, from
 *   profile +0x784). The profile is *(0x17dd610) + screen * 0x7b00. The message grows from 0xc0 to 0xc8 bytes (builder:
 *   0x6b7c0e and 0x6c44e6). The rank index is sent as 0, because it belongs to the tournaments, which are left out (a015).
 *   Kind 105 fills them in before the message goes out (0x6b846c). Kinds 106 and 107 run PS4's own read and write (addresses
 *   from the builder in ec[40] / ec[41]) and then the new fields: 8 bits, 1 bit, 32 bits (0x1272b50, 0x1272c90, 0x1272c00).
 *   Kind 108 (0x709da0) keeps what was received in np119[], one entry per net player, since PS4's net player has no room for
 *   it.
 * Taunts of the others: kinds 109 (own player, 0x72c21c) and 110 (the two teams, 0x72c2ba and 0x72c88a) want the package of
 *   each player's taunt in the match setup. taunt_tick's way is only a fallback (U3MP_TAUNT_TICK=1, ec[0] bit 4).
 * Hat stats: a hat can change a player's values. They go into the player's list of modifiers (count +0x84c, 16 bytes each at
 *   +0x850: id, value, source, type, level; room for 16), which 0x78f3b0 builds.
 *   Kind 113 (0x78f589): the booster 0xdff8181f does not count in game type 0x13.
 *   Kind 112 (0x78f8b3): while boosters are allowed and the player has not turned hat stats off, each worn part (slots 2 to 6)
 *       that is in the table 0xb8a3581b adds its pairs {stat, value} with type 4. Table: {u32 count, u64 rows}, row {u32 item,
 *       s32 n, u64 pairs}, pair {u32 stat, f32 value}. Without the table nothing is added. The list stops at 16 (counted in
 *       ec[49]).
 * Switches: U3MP_PINFO119=0 (ec[0] bit 5) leaves the message as it is on PS4; U3MP_HAT119=0 (ec[0] bit 6) leaves kinds 112 and
 * 113 out.
 * Diagnostics: ec[37] sends, ec[38] reads, ec[39] writes, ec[42] messages kept, ec[43] last player | hat stats off << 8 | paw
 * << 9, ec[44] last taunt received, ec[45] runs of kinds 109 and 110, ec[46] boosters left out, ec[47] hat entries added,
 * ec[48] lists built with the table, ec[49] lists that were full. */
static struct{uint32_t taunt;uint8_t rank,hatoff,f112,set;} np119[10] EXT_BSS;
/* kind 105: PS4 SendPlayerInfo 0x6b7b30 at 0x6b846c (lea rdi,[0x17d6420] before the send 0x7a2ef0), arg = message (r13). */
EXT static void pinfo_send119(uintptr_t base,uint8_t *msg){
 u3x_pinfo_send(base,msg);}   /* v7.159 C++ */
/* kinds 106 / 107: msg 0x3a slot 2 (read) 0x70b3c0 / slot 3 (write) 0x709dc0, value stubs at the entries (rdi msg, rsi bs). */
EXT static int pinfo_serial119(uintptr_t base,uint64_t *regs,int wr){
 return u3x_pinfo_serial(base,regs,wr);}   /* v7.159 C++ */
/* kind 108: process 0x709a90 at 0x709da0, arg = message (r15). The player is found as PS4 does (0x709ab0..0x709b05). */
EXT static void pinfo_process119(uintptr_t base,uint8_t *msg){
 u3x_pinfo_process(base,msg);}   /* v7.159 C++ */
/* kinds 109 / 110: the inlined 1.19 0x310b98 tail, f_30af18(np+0x4e4); arg = net player. */
EXT static void np_taunt_want119(uintptr_t base,uint8_t *np){
 u3x_np_taunt_want(base,np);}   /* v7.159 C++ */
/* kind 113: 0x78f589 in the booster loop (rax = booster record), value stub; returns 0 (replay), rewriting rdx/rcx so the
 * replayed "mov eax,[rdx+rcx+4]" reads zero for the booster 1.19 skips. */
EXT static int booster_skip119(uintptr_t base,ProfileState *s,uint64_t *regs){return u3x_booster_skip(base,s,regs);}   /* r2 G53 C++ */
/* kind 112: modifier rebuild exit 0x78f8b3, arg = net player (r12). */
EXT static void hat_mods119(uintptr_t base,ProfileState *s,uint8_t *np){u3x_hat_mods(base,s,np);}   /* r2 G53 C++ */

/* ---- c007: the spotter booster counts for each half of the screen ----
 * The booster 0x1ca807a marks enemies near the player. PS4 has one mark per enemy (net player +0x9b1), so with two players at
 * one computer one saw what the other had spotted. As in 1.19 there is now one mark per screen: the first stays at +0x9b1, so
 * everything that reads it is right for screen 0; the second is in spot1_119[].
 * An enemy is marked for a screen when he is alive, not yet marked and within the booster's distance, unless he or the player
 * of that screen has the booster against it (0x41479fa0).
 * Kind 114 (0x78ecc7) does this in place of PS4's loop and goes on at 0x78ee54. Kind 115 clears the second mark where PS4
 * clears the first (0x7262a4, 0x782ed4). Kind 116 answers the HUD's reads with the mark of the screen being drawn
 * (*(0x1806480)+0x1d0), in the low byte of ec[54].
 * Switch U3MP_SPOT119=0 (ec[0] bit 7): one mark, as on PS4. Diagnostics: ec[50] runs, ec[51] marks for screen 0, ec[52] for
 * screen 1, ec[53] reads on screen 1. */
static uint8_t spot1_119[10] EXT_BSS;
/* kind 114: 0x78ecc7 (spotter r13 alive, before the radius query); continues at 0x78ee54. */
EXT static void spotter119(uintptr_t base,ProfileState *s,uint8_t *sp){
 u3x_spotter(base,s,sp);}   /* v7.152 C++ */
/* kind 115: clears of flag[1]. arg = player (player reset 0x782ed4) or 0 (net task 0x7262a4: every player without +0x5e4). */
EXT static void spot_clear119(uintptr_t base,uint8_t *np){
 u3x_spot_clear(base,np);}   /* v7.152 C++ */
/* the flag of np for the screen being drawn (1.19 np+0x7f5+hud->screen) */
static uint8_t spot_flag119(uintptr_t base,uint8_t *np){
 return u3x_spot_flag(base,np);}   /* v7.152 C++ */
/* kind 116: reader stubs, arg = the player the reader tests. */
EXT static void spot_read119(uintptr_t base,uint8_t *np){u3x_spot_read(base,np);}   /* v7.152 C++ */
/* ===================================================================================================================
 * c008: the own player is sent to the others
 * PS4 can receive a player's state (message type 0x10, vtable 0x16d5b90, 0x240 bytes: read 0x71a010, taken over at 0x718350
 * and 0x683670), but nothing sends one, so the other players would not move. This builds and sends it as 1.19 does.
 * The message: +0x14 time, +0x18 bits of the animation (300 bytes), +0x144 their number, +0x148 flags, +0x14c..+0x15c, +0x160
 * and +0x170 place and turn (0x60 bytes), +0x1d0..+0x1ec, +0x1f0..+0x210, +0x220, +0x230..+0x235. PS4's own message for
 * enemies (0x6ae2a0) has the same form; its animation bits are part of c009.
 * Switch: U3MP_REPL119=0 (ec[0] bit 8) sends nothing. Diagnostics: ec[60..79]. */
static uint8_t repl_frame119[3][0x60] EXT_BSS;          /* BoundFrames handed to PS4 code (vmovaps: 16-byte aligned) */
static uint8_t repl_loc119[0x40] EXT_BSS;
static uint8_t *find_art_group(uintptr_t base,const char *name);   /* u3_lan_profiles.c (PS3 f_88668c / 1.19 f_89a45c) */
/* f_a12834(bs, v, n, -): PS3 bit order (MSB first in 32-bit words), as PS4 0x1272b50 writes them. PS3 asserts on overflow
 * (f_2cf8f8 budget checks before every write); here an overflow sets repl_err119 and stops writing. */
static uint32_t repl_err119 EXT_BSS;
static void bsw119(uint8_t *bs,uint32_t val,uint32_t n){u3x_bsw(bs,val,n);}   /* v7.212 C++ */
/* f_a12d50(bs, v): position, 1.19 0xa12d50..0xa12f74 (r30 = 0x1173c90: 255, 127, 512, 256): |x|<255 && |y|<127 && |z|<255
 * -> bit 0, x*512 (18 bits), y*256 (17), z*512 (18) (fctiwz); else bit 1 and the three floats raw (32 each). */
static uint32_t fabs119(uint32_t f){return u3x_fabs(f);}   /* v7.212 C++ */
/* PPC fctiwz: truncation with saturation (>= 2^31 -> 0x7fffffff, <= -2^31 -> 0x80000000, NaN -> 0x80000000); x86 cvttss2si
 * returns 0x80000000 for every out-of-range value, which differs in the low bits the packer keeps (1-frame anims: x/0). */
static uint32_t ppc_ctiwz119(uint32_t f){
 return u3x_ppc_ctiwz(f);}   /* v7.199 C++ */
static void bsw_vec119(uint8_t *bs,const uint32_t *v){u3x_bsw_vec(bs,v);}   /* v7.212 C++ */
/* the BoundFrame writer f_2bbf5c = PS4 0x7befc0(bs, frame) (writes into the zeroed buffer: see anim_pack119) */
static void bsw_frame119(uintptr_t base,uint8_t *bs,uint8_t *f){u3x_bsw_frame(base,bs,f);}   /* v7.212 C++ */
/* quaternion / locator math for the attach branch (Locator = {pos x,y,z,w; quat x,y,z,w}) */
static void q_mul119(uint32_t *o,const uint32_t *a,const uint32_t *b){u3x_q_mul(o,a,b);}   /* v7.212 C++ */
static void q_rot119(uint32_t *o,const uint32_t *q,const uint32_t *v){u3x_q_rot(o,q,v);}   /* v7.212 C++ */
static void loc_mul119(uint32_t *o,const uint32_t *a,const uint32_t *b){u3x_loc_mul(o,a,b);}   /* v7.212 C++ */
static void loc_rel119(uint32_t *o,const uint32_t *a,const uint32_t *b){u3x_loc_rel(o,a,b);}   /* v7.212 C++ */
/* 1.19 f_953e48: world locator of a BoundFrame = parent o local; the parent is the binding's locator when the handle is
 * valid (PS4 frame +8 handle / +0x10 id, binding +0x00 pos / +0x10 quat, as 0x1196230 refreshes it), else the cached
 * parent (+0x20 / +0x30). Local +0x40 / +0x50. */
static void bf_world119(uintptr_t base,uint8_t *f,uint32_t *o){u3x_bf_world(base,f,o);}   /* v7.212 C++ */
/* 1.19 f_854d14(player) as PS4 inlines it (0x3d14eb..0x3d159d): binding = vt+0x248(obj, 0) (PS3 vt+0x120); while obj:
 * if WORD obj+0x128 bit 0x800 (PS3 u64 obj+0xd0 bit 20) return binding; binding = the binding of obj's BoundFrame
 * (obj+0xb8 / +0xc0, PS3 f_85df94 = obj+0x70); obj = 0x10c5010(obj) (PS3 f_85ea6c, the binding's owner). 0 at the end. */
static uint8_t *bind_root119(uintptr_t base,uint8_t *obj){return u3x_bind_root(base,obj);}   /* v7.212 C++ */
/* 1.19 f_9555d0(out, 0, sid, obj, no args) = PS4 0x1197380; the answer value is the first word */
static uint64_t ev_query119(uintptr_t base,uint32_t sid,uint8_t *obj){return u3x_ev_query(base,sid,obj);}   /* v7.212 C++ */
/* 1.19 f_3097d0(mgr, id): the net player with that id (np code f_367278 = np_code), 0 for id 0 */
static uint8_t *np_by_id119(uintptr_t base,uint32_t id){return u3x_np_by_id(base,id);}   /* v7.212 C++ */
/* 1.19 f_8abdc4(table, key): binary search of {u32 count; entries {u32 sid, ptr}} (PS3 8-byte entries, PS4 16-byte entries
 * {u32 sid; u64 ptr} at +8, as PS4 0x6ba9d0 reads them); same loop bounds (64-bit unsigned) as PS3. */
static int32_t tab_find119(uint8_t *t,uint32_t key){return u3x_tab_find(t,key);}   /* v7.212 C++ */
static uint8_t *art_tab119(uint8_t *g){return u3x_art_tab(g);}   /* v7.212 C++ */
static uint32_t sid119(uintptr_t base,const char *s){return u3x_sid(base,s);}   /* v7.212 C++ */
/* 1.19 f_2d9270(&table, &index, anim id, anim, tables): the anim in the 8 player tables (a table counts only when its
 * art group id, PS4 +0x18 / PS3 +4, is the sid of the anim's group name, PS4 anim +0x38 / PS3 +0x30); else in the art
 * group of that name (table = that sid). */
static int anim_lookup119(uintptr_t base,uint32_t *tab,int32_t *idx,uint32_t id,uint8_t *anim,uint8_t **tabs){
 return u3x_anim_lookup(base,tab,idx,id,anim,tabs);}   /* v7.212 C++ */
/* 1.19 f_7f9c80 / f_7f7590: a streaming chunk anim -> the streamed (root) anim and the stream's phase. PS4 reworked the
 * stream records (anim-streaming.cpp, list 0x1d46090 / count 0x1d46088); its forward lookup 0xfd4c60 goes root id -> slot u
 * (ids[u][k] == id, index[u][k] = a) -> chunk table (**rec+0x48)[a][chunk][u], storing the phase at rec+0x20 (PS3 rec+0x10).
 * The inverse walks the same tables; the root anim is PS4 0xfd62a0(chunk skel +0x40, clip id, root id) = PS3 f_7fb034
 * (as PS4's AnimStreamLoginBuffer 0xfd49d4 calls it). Returns 0 for any anim that is not a chunk, as PS3. */
static uint8_t *stream_root119(uintptr_t base,uint8_t *x,uint32_t *phase){return u3x_stream_root(base,x,phase);}   /* v7.212 C++ */
/* PS3 command types -> PS4 (CreateAnimCmds 0xfbe270 / emitters 0xfc68d0, 0xfcdaa0, 0xfd2360): 2->3, 3->4, 6->8 (anim u64 @+4,
 * layer @+0xc, frame @+0x10), 0x16->0x1b (same + @+0x14), 9->0xc (layer @+4), 10->0xd (layer @+4), 7->9 (@+4..+0x10, f @+0x14),
 * 8->0xa (@+4), 0x14->0x19 (layer id @+4), 0x15->0x1a. PS3 0xc (callback-emitted) has no PS4 producer. */
#define C4_LBEGIN 3
#define C4_LEND 4
#define C4_ANIM 8
#define C4_MANIM 0x1b
#define C4_SNAP 0xc
#define C4_NONE 0xd
#define C4_BLEND 9
#define C4_BLEND2 0xa
#define C4_LMARK 0x19
#define C4_LCOUNT 0x1a
/* 1.19 f_2d96a4(msg, bs, actor, tables, is_player, max): the anim state packer. Returns the bit count. */
static void loop_src119(uint8_t *buf,uint32_t n);   /* c009 loopback (U3MP_REPL119_LOOP=1) */
static uint32_t anim_pack_body119(uintptr_t base,uint8_t *msg,uint8_t *bs,uint8_t *actor,uint8_t **tabs,int param5,int param6,uint8_t **buf);
static uint32_t anim_pack119(uintptr_t base,uint8_t *msg,uint8_t *bs,uint8_t *actor,uint8_t **tabs,int param5,int param6){
 uint8_t *buf=0;return anim_pack_body119(base,msg,bs,actor,tabs,param5,param6,&buf);}   /* v7.98: buf is kept */
static uint32_t anim_pack_body119(uintptr_t base,uint8_t *msg,uint8_t *bs,uint8_t *actor,uint8_t **tabs,int param5,int param6,uint8_t **buf){
 return u3x_anim_pack_checked(base,msg,bs,actor,tabs,param5,param6,buf);}   /* v7.212 C++, v7.236 length check */
/* 1.19 f_2cf964(msg, player): weapons. Player+0x520 (PS3 +0x3d8) vt+0x70 (PS3 vt+0x38) = weapon in slot i (as PS4 0x78bbb7);
 * weapon item id +0x6ec (PS3 +0x568, f_6dd758), +0x6f0 (+0x56c), +0x6f2 (+0x56e), vt+0x438 (PS3 vt+0x210), vt+0x398
 * (vt+0x1c4): the gun vtable 0x16af910 lines up with PS3 0x1102218 entry by entry, PS4 inserts one virtual at 0x430; the
 * pair is checked by body: PS3 f_6d1bf8 = 2 or a +0x698/+0x6b8 bit, PS4 0xd49d40 = 2 or a +0x888/+0x8ac bit. */
static void weapons119(uintptr_t base,uint8_t *msg,uint8_t *pl){u3x_weapons_fill(base,msg,pl);}   /* r2 G48 */
/* 1.19 f_958ba8(char, sid) as PS4 inlines it (0x9fb2ff): char+0x80 (PS3 +0x54) -> *p -> +0x10 -> +0x18 == sid */
static int has_eff119(uint8_t *c,uint32_t sid){return u3x_has_eff(c,sid);}   /* v7.212 C++ */
/* 1.19 f_30a2d4(mgr, char): the net player of a character (MP only): Player -> local np of its screen; NetCharacter
 * (0xf2c86c22) -> the np whose code is char+0x3f8 (PS3 +0x2e8; PS4 apply 0x683a00 does the same match) */
static uint8_t *char_np119(uintptr_t base,uint8_t *c){return u3x_char_np(base,c);}   /* v7.212 C++ */
/* The parts of a Player that player_fill119 asks, with their vtables: +0x520 0x16a0b70 (+0x70 and +0x78 weapon, +0x60,
 * +0x198), +0x528 0x1689f50 (+0xc8), +0x548 0x168c8b0 (+0x98), +0x550 0x16e1230 (+0x80), +0x598 0x168cbb0 (+0xa8), +0x5f8
 * 0x168dd10 (+0x68, +0x70), +0x688 0x168a2b0 (+0x120), +0x668 0x16a04e0 (+0x60), +0x6c0 0x1698a50 (+0x58). */
/* 1.19 f_2db504(msg, player): the player filler. Returns the packer's bit count (the message is sent when non-zero). */
static void loop119(uintptr_t base,uint8_t *actor,uint8_t **tabs,uint8_t *msg,uint32_t bits);   /* c009 */
static uint32_t player_fill119(uintptr_t base,ProfileState *s,uint8_t *msg,uint8_t *pl){
 return u3x_player_fill(base,s,msg,pl);}   /* v7.212 C++ */
/* 1.19 f_2f6910(player, mask): build, fill and send the state message. Allocation as PS4 0x6ae2cf..0x6ae305 (alloc context
 * 0xda1590(&0x14, file) / 0xd9e990(0x240, &0x14, 16), PS3 tag 0x1b), the PS4 inline ctor (0x6ae308..0x6ae45e = 1.19
 * f_2c5a98), send 0x7336e0 (f_30c554), release (+0xa refcount, vt+8), context pop 0xda18b0 (f_725008(0)). The 1.19 debug
 * loop under +0xb7 (copies to each np, f_2cab94) is a stripped debug option on PS4. */
static void player_send119(uintptr_t base,ProfileState *s,uint8_t *pl,uint32_t mask){
 u3x_send_player_state(base,s,pl,mask);}   /* v7.156 C++ */
/* 1.19 f_363ed4 0x373074..0x3732ec: per remote net player a send interval from the distance (15/s within 15 m, down to
 * 8/s at 30 m; the second local screen's np is skipped, a split-screen pair counts its nearer player), then send to the
 * due ones (mask), and the same for what the player rides (Player+0x6c0 vt+0x58 = PS3 +0x4a8 vt+0x2c) through PS4's own
 * NPC sender 0x6ae2a0 (= 1.19 f_2f6804). Called from respawn_tick at 1.19's place (np = this local net player). */
static uint32_t dist119(const uint8_t *a,const uint8_t *b){
 return u3x_distance(a,b);}   /* v7.156 C++ */
EXT static void repl_loop119(uintptr_t base,ProfileState *s,uint8_t *np,uint8_t *pl){
 u3x_replication(base,s,np,pl);}   /* v7.156 C++ */
/* ===================================================================================================================
 * c009: the animations of the other players and of the enemies in co-op
 * Each message about a character carries what its animations do, packed in bits. PS4 has the object that plays them
 * (NetAnimCmdGenerator, NetCharacter+0x400, vtable 0x167ec40), but nothing unpacks the bits, so the others had none of these
 * animations. The helper unpacks them and uses the result in the places where 1.19 does: taking over a message (0x683670), the
 * list of animation commands (0x6847d0), the character's place (0x684cf0) and the start of the object (0x682ea0). It also
 * packs the animations of the enemies, whose message (0x6ae2a0) had none (0x6ae57f).
 *
 * The object: +0x8 + k*0x20 snapshots of ice {u64 x3; u8 waiting +0x18; f32 time +0x1c}, +0x48 / +0x50 handle, +0x58, +0x60
 *  row, +0x64 default number, +0x68 8 tables, +0xa8 count, +0xb0 + i*0x3f0 snapshots, +0x1854 + j*300 their bits, +0x1f60
 *  current state (count +0x2170), +0x2178, +0x217c, +0x2180 time.
 * A snapshot: [0] number of bytes, +4 time, +8 bits, +0x10 entries of 0x18 bytes {u32 key; u64 animation +8; f32 phase +0x10;
 *  u8 valid +0x14; u8 marked +0x15}, count +0x220, message flags +0x308.
 * An animation: +0x18 id, +0x24 flags, +0x28 clip (frames: u16 +0x22), +0x38 name of its group, +0x40 skeleton id, +0x48 list
 *  of effects {u32 key; i32 count; ...}.
 * Functions used: 0x6844f0 which snapshots and how far between them (time in xmm0), 0x7bf430 read a frame, 0x1274970 read a
 *  vector, 0xfbaca0 read a channel (request {+8 animation, +0x10 channel, +0x14 phase, +0x18 pointer, +0x20 u8, +0x21 u8}),
 *  0xfd3c60 blend two places, 0xdc4240 use an animation on another skeleton, 0xfd4c60 phase of a streamed animation (without a
 *  record: phase 0 and no animation).
 * The command list {u64 buffer; u32 room; u32 position; u32 highest number; u64 count}: u16 type, u16 words, pointers of 8
 *  bytes. Types used: 8 (5 words), 9 (6), 0xa (2), 0xc (8), 0xd (2), 0xe (8), 0xf (3).
 * Bad data never stops the game: unpacking ends (V119.err), and PS4's own function runs instead; a message that is too short
 *  ends at its length.
 * Switches (ec[0]): bit 9 U3MP_DEC119=0 (nothing is unpacked), bit 10 U3MP_NETANIM_TABLES119=0 (PS4's empty tables), bit 11
 *  U3MP_NPC_ANIM119=0 (no animations of the enemies), bit 12 U3MP_REPL119_LOOP=1 (test: the own message is unpacked again).
 * Diagnostics: ec[80..104]. */
static int f_eq119(uint32_t a,uint32_t b){return u3x_float_equal(a,b);}   /* v7.175 C++ */
/* call fn(rdi..rcx) with xmm0 = f0 (float bits); returns rax */
static uint64_t call_x0_119(uintptr_t fn,uint32_t f0,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3){
 return u3x_call_float_arg(fn,f0,a0,a1,a2,a3);}   /* v7.175 C++ */
/* ---- bit reader: 1.19 f_a123c0 / f_a123d8 (bs, buf, bytes: cap = bytes*8) / f_a12430 (n bits, MSB first in 32-bit words;
 * PS4 keeps the words native, as its writer 0x1272b50 and reader 0x1272c00). The struct starts as PS4's {u64 buf; u32 pos;
 * u32 cap; u32 0} so PS4's frame / vector readers can read from it; there cap is the 300-byte buffer (2400 bits: memory-safe,
 * PS4's readers trap past it) and lim is the message length that f_a123d8 sets; PS3 traps on a read past lim (f_a12430
 * tw after the read), here err stops the decode. A 0-bit read returns 0 without moving (PS3: srw by 32). ---- */
typedef struct{uint32_t *w;uint32_t pos,cap,z;uint32_t lim,err;}BR119;
static void br_init119(BR119 *r,uint8_t *buf,uint32_t nbytes){u3x_bits_init(r,buf,nbytes);}   /* v7.175 C++ */
static uint32_t br119(BR119 *r,uint32_t n){
 return u3x_bits_read(r,n);}   /* v7.175 C++ */
static void br_frame119(uintptr_t base,BR119 *r,uint8_t *f){   /* f_2bbd48 = PS4 0x7bf430 */
 u3x_bits_frame(base,r,f);}   /* v7.175 C++ */
static void br_vec119(uintptr_t base,BR119 *r,uint8_t *v){     /* f_a13238 = PS4 0x1274970 */
 u3x_bits_vector(base,r,v);}   /* v7.175 C++ */
/* BoundFrame ctor 1.19 f_952e28 as PS4 inlines it (0x683b30..: the apply's stack frame): {0x7fcccccc, 0x7fcccccc, u64 0,
 * u32 0, Locator {0, (0,0,0,1)}, Locator {0, (0,0,0,1)}} (0x60 bytes) */
static void frame_init119(uint8_t *f){
 u3x_frame_fresh(f);}   /* v7.175 C++ */
/* ---- lookups ---- */
/* 1.19 f_89a3ac(levels, sid, 0): the art group with that sid in any loaded package (find_art_group's probe, sid given) */
static uint8_t *art_group_sid119(uintptr_t base,uint32_t sid){
 return u3x_art_group_sid(base,sid);}   /* v7.175 C++ */
/* 1.19 f_8abd94(art table, index): entries[index].slot -> anim, 0 past the count (unsigned compare) */
static uint8_t *tab_idx119(uint8_t *g,int32_t i){
 return u3x_anim_by_index(g,i);}   /* v7.175 C++ */
/* 1.19 f_8abfc4(art table, sid) probes the table's hash index (+0xc). The PS4 hash layout is not verified, so the sorted
 * entry array (same entries) is searched with f_8abdc4's loop: same anim for a unique sid. Reached only with the packet's
 * mode bit set (debug "data-independent" packets, never sent) and on the generator's no-snapshot path. */
static uint8_t *tab_sid119(uint8_t *g,uint32_t sid){
 return u3x_anim_by_sid(g,sid);}   /* v7.175 C++ */
/* 1.19 f_3868f0(row, col) = f_89a45c(levels, names[row*8+col], 0); names 1.19 0x10f8100 (6 x 8; inline strings: the helper
 * link has no absolute relocations); row > 5 or col > 7 trap on PS3 (0 here). */
static uint8_t *net_ag119(uintptr_t base,uint32_t row,uint32_t col){
 return u3x_net_art_group(base,row,col);}   /* v7.175 C++ */
/* PS4 0xfd4c60's record search (stream records 0x1d46090 / count 0x1d46088): the record whose id lists hold 'id' */
static uint8_t *stream_rec119(uintptr_t base,uint32_t id){
 return u3x_stream_record(base,id);}   /* v7.175 C++ */
/* generator: handle object (PS3 +0x2c/+0x30 -> +0x48/+0x50) and its vt+0xc4 -> vt+0x190 */
static int32_t gen_skel119(uint8_t *g){return u3x_generator_skeleton(g);}   /* v7.175 C++ */
static int32_t gen_pick119(uintptr_t base,uint8_t *g,uint32_t *bl){   /* f_29f1f0 = 0x6844f0 */
 return u3x_generator_pick(base,g,bl);}   /* v7.175 C++ */
/* ---- visitors (1.19 vtables 0x10f5148 state, 0x10f50e8 commands, 0x10f50b8 locator; base 0x10f80d8: slots 1/2/4..7
 * return, 0 f_386884, 3 / 8 return) ---- */
typedef struct{
 uint8_t frame[0x60];      /* PS3 vis+0x10 (the decoder reads the packet's BoundFrame into it) */
 uint8_t loc[4][0x30];     /* locator: PS3 vis+0x70 + i*0x30 {scale; quat; trans} */
 uintptr_t base;
 uint8_t *ents;            /* state: PS3 vis+0x68 (the snapshot's entries) */
 uint8_t *cb;              /* commands: PS3 vis+0x68 (command buffer) */
 int32_t v1,v2;            /* PS3 vis+4 / +8 (decoder args 4 / 5) */
 uint32_t v60,key,chan;    /* PS3 vis+0x60 (13-bit id), +0x6c (state key), +0x130 (locator channel) */
 uint8_t abort,active;     /* PS3 vis+0x64, +0x134 */
 int kind,err;             /* 0 state, 1 commands, 2 locator; err = the PS3 trap that would have fired (ec[82]) */
}__attribute__((aligned(16))) V119;
/* v7.190 C++: the visitors are u3x_v_* in u3x_fixes.cpp */
static void verr119(V119 *v,int code){u3x_v_error(v,code);}   /* 12: empty */
static void c6_119(V119 *v,uint32_t f,uint8_t *an,uint32_t i){u3x_v_pose(v,f,an,i);}   /* f_21568 -> 8 */
static void c7_119(V119 *v,uint32_t f,uint32_t a,uint32_t b,uint32_t c,uint32_t m){u3x_v_blend_cmd(v,f,a,b,c,m);}   /* f_21458 -> 9 */
static void c10_119(V119 *v,uint32_t i){u3x_v_bind(v,i);}   /* f_29e9b8 -> 0xd */
static void c9b_119(V119 *v,uint16_t ty,uint32_t i,uint64_t p1,uint64_t p2,uint64_t p3){u3x_v_ice(v,ty,i,p1,p2,p3);}   /* f_29ec98 / f_29eae0 */
static uint32_t frames119(uint8_t *an){return u3x_v_frames(an);}
static void vbegin119(V119 *v){u3x_v_begin(v);}
static void vblend119(V119 *v,uint32_t w,uint32_t a,uint32_t b,uint32_t c,uint32_t m){u3x_v_blend(v,w,a,b,c,m);}   /* slots 1 / 2 */
static void vanim119(V119 *v,uint32_t ph,uint8_t *an,uint32_t dep){u3x_v_anim(v,ph,an,dep);}   /* slot 3 */
static void vsub0_119(V119 *v,uint32_t x){u3x_v_sub0(v,x);}   /* slot 4 */
static void vsub3_119(V119 *v,uint32_t dep){u3x_v_sub3(v,dep);}   /* slot 5 */
static void vsub4_119(V119 *v){u3x_v_sub4(v);}   /* slot 6 */
static void vsub2_119(V119 *v){u3x_v_sub2(v);}   /* slot 7 */
static void vmark119(V119 *v,uint32_t ph,uint8_t *an,uint32_t dep,int32_t p7){u3x_v_mark(v,ph,an,dep,p7);}   /* slot 8 */
/* ---- 1.19 0x3869cc (v, snapshot bits, bytes, flags (+0x228), tables, a4 -> v+4, a5 -> v+8, a6 default index, a7) ---- */
static void dec119(V119 *v,uint8_t *bits,uint32_t nbytes,uint32_t flags,uint8_t **tabs,int32_t a4,int32_t a5,int32_t a6,int32_t a7){
 u3x_decode_anim(v,bits,nbytes,flags,tabs,a4,a5,a6,a7);}   /* v7.197 C++ */
/* ---- kind 117: apply 0x683670 at 0x683c61 (after the state clear and the vt+0x190 call; rbx = generator, r12 = snapshot
 * offset): 1.19 f_2a19c0 0x2a1d6c..0x2a1de0, decode the new snapshot into its anim state (state visitor, args 0, 0, +0x3c,
 * vt+0xc4). PS4 discarded vt+0x190's result; it is a getter (PS4 calls it twice in a row in 0x684d61 / 0x684d87), so the
 * helper calls it again for the value. ---- */
EXT static void apply_dec119(uintptr_t base,uint64_t *regs){
 u3x_apply_decode(base,regs);}   /* v7.146 C++ */
/* 1.19 f_29e318(t, other, gen): the ice snapshot that holds neither time, marked pending with time t; both held -> trap */
/* one snapshot of f_2a1248 (0x2a1304..0x2a1490 / 0x2a14a4..0x2a1650): a held, finished ice snapshot -> 9 [i][p1][p2][p0];
 * else decode it (command visitor, args i / a5) and ice it again (0xb), taking the oldest free ice snapshot (f_29e318) or,
 * for a held one, clearing its pending byte on proc group 1. Returns 1 when the held ice was used. */
/* ---- kind 118: CreateAnimCmds 0x6847d0 entry (value stub; rdi gen, rsi command buffer, rdx skeleton (PS4's added arg),
 * ecx proc group, r8d instance base) = 1.19 f_2a1248(gen, cmds, group, base). Returns 0 (PS4's native runs) when off or
 * when a PS3 trap would fire (buffer, ice snapshots restored first). ---- */
EXT static int cac119(uintptr_t base,uint64_t *regs){
 return u3x_anim_commands_safe(base,regs);}   /* v7.147 C++, v7.236 no fall-back to the decoder-less native */
/* ---- kind 119: GetLocator 0x684cf0 entry (value stub; rdi out, rsi gen, edx channel) = 1.19 f_2a0fac(out, gen, channel):
 * locator visitor over the snapshot pair (args 0,0 / 1,1), then f_29904 (pos lerp, quat slerp) through 0xfd3c60 on
 * {pos; quat; 0} (f_29904 and f_7eca54 both lerp the vector and slerp the quat with f_a82dbc). Returns out in rax. ---- */
EXT static int gloc119(uintptr_t base,uint64_t *regs){
 return u3x_blended_locator(base,regs);}   /* v7.146 C++ */
/* ---- kind 120: generator init 0x682ea0 at 0x682f0b (after PS4's zeroing of the tables; r12 = generator) = 1.19 f_29f874
 * 0x29f8a8..0x29f8d8: tables[i] = f_3868f0(+0x38 row, i). NPC generators (0x339ad0 -> 0x33b9a0, stored at char+0x3d8)
 * and NetCharacters (0x68fbe0 -> 0x33b9a0, +0x400) both come here. ---- */
EXT static void gen_tables119(uintptr_t base,uint8_t *g){
 u3x_ice_note(g);   /* v7.236 C++: ice copy sizes noted (diagnostic) */
 if(X.ec[0]&1024)return;
 uint32_t row=*(uint32_t*)(g+0x60),got=u3x_anim_tables(base,g,net_ag119);   /* v7.113 C++ */
 X.ec[88]++;X.ec[89]=(X.ec[89]&0x80000000u)|row<<8|got;}
/* ---- loopback (U3MP_REPL119_LOOP=1): the sender decodes its own packet (state and command visitors, args as the receiver's
 * apply / CreateAnimCmds with base 0) and compares the decoded anim commands with the PS4 commands the packer read. ---- */
static uint8_t *loop_src_an119[64] EXT_BSS;static uint32_t loop_src_fr119[64] EXT_BSS;static uint32_t loop_src_n119 EXT_BSS;
static uint32_t loop_cmd119[0x800] EXT_BSS;static uint8_t loop_ents119[0x220] EXT_BSS;
static void loop_src119(uint8_t *buf,uint32_t n){       /* the packer's PS4 command list: its anim commands (type 8) */
 loop_src_n119=0;uint32_t p=0;
 while(p<n){uint32_t ty=*(uint16_t*)(buf+4*(size_t)p),len=*(uint16_t*)(buf+4*(size_t)p+2);if(!len)break;
  if(ty==C4_ANIM&&len>=5&&loop_src_n119<64){loop_src_an119[loop_src_n119]=*(uint8_t**)(buf+4*(size_t)(p+1));
   loop_src_fr119[loop_src_n119]=*(uint32_t*)(buf+4*(size_t)(p+4));loop_src_n119++;}
  p+=len;}}
static void loop119(uintptr_t base,uint8_t *actor,uint8_t **tabs,uint8_t *msg,uint32_t bits){
 if(!(X.ec[0]&4096)||!bits||!actor||!tabs)return;
 X.ec[93]++;
 uint32_t nb=((bits+7)>>3)&0xff,fl=*(uint32_t*)(msg+0x148);   /* as the PS4 process 0x7185d8 */
 int32_t sk=((int32_t(*)(uint8_t*))(*(uintptr_t**)actor)[0x190/8])(actor);
 V119 v;v.base=base;v.kind=0;v.err=0;v.ents=loop_ents119;v.cb=0;v.chan=0;
 for(int i=0;i<0x220;i++)loop_ents119[i]=0;
 dec119(&v,msg+0x18,nb,fl,tabs,0,0,0,sk);
 X.ec[95]=*(uint32_t*)(loop_ents119+0x210);if(v.err){X.ec[94]++;return;}
 uint8_t cb[0x20] __attribute__((aligned(16)));for(int i=0;i<0x20;i++)cb[i]=0;
 *(uint32_t**)cb=loop_cmd119;*(uint32_t*)(cb+8)=0x800;
 v.kind=1;v.err=0;v.cb=cb;
 dec119(&v,msg+0x18,nb,fl,tabs,0,0,0,sk);
 uint32_t n=*(uint32_t*)(cb+0xc);X.ec[100]=n;if(v.err){X.ec[94]++;return;}
 uint32_t p=0,k=0,nd=0,um=0,mx=X.ec[99];
 while(p<n){uint32_t ty=*(uint16_t*)(loop_cmd119+p),len=*((uint16_t*)(loop_cmd119+p)+1);if(!len)break;
  if(ty==8){uint8_t *an=*(uint8_t**)(loop_cmd119+p+1);uint32_t fr=loop_cmd119[p+4];nd++;
   uint32_t j=k;while(j<loop_src_n119&&loop_src_an119[j]!=an)j++;
   if(j>=loop_src_n119)um++;
   else{uint32_t d=f_sub(fr,loop_src_fr119[j])&0x7fffffffu;if(f_lt(mx,d))mx=d;k=j+1;}}
  p+=len;}
 X.ec[96]=loop_src_n119;X.ec[97]=nd;X.ec[98]+=um;X.ec[99]=mx;}
/* ---- kind 121: NPC sender 0x6ae2a0 at 0x6ae57f (after vt+0x698; rbx = message, r15 = NPC, rax = its table holder, a
 * NetAnimCmdGenerator made by 0x33b9a0): 1.19 f_2db1a0 0x2db2e4..0x2db318: bits = f_2d96a4(msg, bs(msg+0x14 -> +0x18,
 * 300), npc, holder+0x40 -> +0x68, 0, 2); msg+0x140 -> +0x144 = bits (PS4 stores 0). ---- */
EXT static void npc_bits119(uintptr_t base,uint64_t *regs){
 u3x_npc_bits(base,regs);}   /* v7.146 C++ */
/* ===================================================================================================================
 * c010: the hat's stats on the card of the player who killed you
 * 1.19 shows up to two more icons on that card, after the boosters and the kickback: the first two stats of the killer's hat.
 * An icon stands for the stat with a plus or a minus. The hat's stats come from the table 0xb8a3581b, their icons from
 * 0x53ed596a; a player who has turned hat stats off (np119, c006) shows none.
 * PS4 draws the card inside 0xc32ba0. Kind 122 adds the icons to the number that gives the card its width (0xc38989; ec[105] =
 * the new number). Kind 123 at 0xc3aa8d draws them after the last icon (its place is kept in ec[106..109] by the stub at
 * 0xc3a945), each 4 further to the right, 2 smaller on every side, as type 2 pictures through 0x640ac0 and 0x63d6f0. The
 * killer is at [rbp-0x12b0]. An icon whose texture is not loaded yet is left out until it is.
 * Switch U3MP_HATICON119=0 (ec[0] bit 13). Diagnostics: ec[110] cards, ec[111] icons drawn, ec[112] number of icons on the
 * last one. */
static uint64_t call8_119(uintptr_t fn,uint32_t f0,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5,uint64_t s0,uint64_t s1){
 return u3x_call8(fn,f0,a0,a1,a2,a3,a4,a5,s0,s1);}   /* v7.173 C++ */
/* 1.19 f_207398 (texture part): the icon for (stat, multiplier) */
static uint8_t *stat_icon119(uintptr_t base,ProfileState *s,uint32_t stat,uint32_t m){
 return u3x_stat_icon(base,s,stat,m);}   /* v7.173 C++ */
/* 1.19 f_36c9dc(np, i) */
static uint8_t *hat_icon119(uintptr_t base,ProfileState *s,uint8_t *np,int32_t i){
 return u3x_hat_icon(base,s,np,i);}   /* v7.173 C++ */
/* kind 122: 0xc38989 (regs stub), the 1.19 count of the two icons (0x66d5a4) -> ec[105] */
EXT static void hat_icon_count119(uintptr_t base,ProfileState *s,uint64_t *regs){
 u3x_hat_icon_count(base,s,regs);}   /* v7.173 C++ */
/* kind 123: 0xc3aa8d (regs stub), after the kickback icon: 1.19 0x66e300..0x66e480 */
EXT static void hat_icon_draw119(uintptr_t base,ProfileState *s,uint64_t *regs){
 u3x_hat_icon_draw(base,s,regs);}   /* v7.173 C++ */

/* ===== c011: the player's own emblem on his character, on the walls and in the emblem editor =====
 * An emblem has 4 layers. PS3 lets the graphics chip draw them into a picture; PS4 has nothing for that, so the helper draws
 * the picture itself, pixel by pixel, and makes a texture of it (128 x 128 for a player, 256 x 256 for the editor).
 *
 * The emblem manager 0x17c3440 (PS4's own object): +0 editor on, +1 which of two pictures, +2 drawing failed, +4 / +8 the
 *  editor's layers (4 x 8 bytes), +0x28 / +0x2c the player's layers, +0x4c local user, +0x50 / +0x58 the player's records,
 *  +0x60 player number (-1 = none), +0x68 / +0x70 the editor's records, +0x78 default record, +0x80 the editor's selection,
 *  +0x84 its countdown.
 * A record (EmbRec119) holds the finished texture. Each net player has two (+0x7e8 / +0x7f0 from 0x17cb3f0 + i*0x9c0). PS4
 *  sets those fields to 0 without giving the records back, so emb_sweep119 frees, once per frame, every record that nobody
 *  uses any more.
 *  emb_daa8_119  every frame while multiplayer is on (0x17d5c61), from emb_tick119
 *  emb_d050_119  takes the next player without records and has his emblem drawn
 *  emb_d790_119  has the editor's emblem drawn again (countdown 4): after a change in the editor (kinds 125 and 126) and in
 *                the match setup (kind 127 at 0x72bdf1)
 *  emb_pass119   draws what is waiting, emb_render119 one emblem
 *  emb_look119   gives each character its picture, every frame (kind 124 at 0x6a5c50)
 *  emb_netinit119, emb_shutdown119  the default picture and the part lists when multiplayer starts, and the end
 *
 * A layer of 8 bytes: [0] icon (0 = no layer), [1] angle (0 to 255 = a full turn), [2] size, [4] colour. The icons come from
 *  the lists 0xc7f8567c (layer 0), 0xe2311588 (layer 1) and 0x03ffae77 (layers 2 and 3), the colours from 0xbcbbdfbd, smallest
 *  and largest size from 0x88f9bd5c, 0x83d670b8 and 0x4cfe4557.
 *  Every layer is one colour with the icon's red channel as its shape. Layer 1 is also cut with emblems/spray-01 and gets the
 *  icon's paint drops: a list of {part, x, y} on a grid, drawn with the 4 x 4 pictures of emblems/emblem-16-drips.
 *  The one pixel wide edge stays empty. Textures are read with their smaller sizes (trilinear, bias -1), DXT1 and DXT5. The
 *  result is A8R8G8B8 (bytes B, G, R, A). An icon that is not loaded yet sets +2, and the emblem is drawn again later. An
 *  emblem whose layers did not change keeps its texture.
 * Switch U3MP_EMBLEM119=0 (ec[0] bit 14): everything off. U3MP_EMBLEM119_FLIPV=1 (ec[0] bit 15): upside down (test).
 * Diagnostics ec[113..130], c013: ec[133..146] (see emb_look119 and emb_netinit119). ===== */
#define EMB119 0x17c3440u
#define EMB_OFF119 (X.ec[0]&0x4000u)
/* c014: a record is a texture-info handle, the layout every PS4 reader of a UI "type 2" value uses (the texture cache
 * entry+0x10 that 0x1189430 returns): +0 Ndgi texture, +8 map, u8 +0x10 loaded, +0x14 width, +0x18 height, +0x1c format.
 * Readers: UI layout 0x640dd2 (+0x10, +0, +0x14, +0x18), UI draw 0x642152 (+0x10), quad 0x63dc40 (+0x1c: 0x47 = DXT1 shader
 * 0xc, else 0xb), packet executor 0xe41c7a (+0x10, +0). c011's record had the size at +0x10, so the editor preview 0x76acc0
 * (type 2, EmblemMgr+0x68) read loaded = 0 (size 0x100) and was never drawn. Like a PS3 VRAM pool record, a record always
 * holds a valid texture: until its first composite (and after it is freed) that is the shared 4x4 transparent texture
 * er119_fb (never released), so no reader can see texture 0. map != 0 = the record owns its texture. */
typedef struct { uint64_t tex,map; uint8_t ok,pad0[3]; uint32_t w,h,fmt; uint32_t size; uint16_t pin,used; uint8_t key[40]; } EmbRec119;
static EmbRec119 er119_fb EXT_BSS;   /* c014: permanent fallback texture (4x4, zero pixels) */
static EmbRec119 er119[24] EXT_BSS;
static uint8_t er119_flag EXT_BSS;   /* PS3 render flag (base-0x7ff0)+0x4a8 */
static const uint8_t er119_zero[64]={0};
/* t007: helper code must not read thread values through gs (gs:0). On PC the game runs as a Windows thread, where gs belongs
 * to Windows; only PS4 code that the runtime has prepared can use it. A direct read crashed after a match (address
 * 0xffffffffffffffd8).
 *  - Allocator stack: through PS4's own function 0xda0d60.
 *  - "Is this a job thread?" (which frame counter counts, 0x1c1f300 or 0x1c1f308): PS4 has no function for it. The helper's
 *    tick and the emblem calls run on the main thread, which is none, so it is always 0x1c1f308. */
/* v7.209 C++: sin / cos, the number conversions, engine temp memory, DDS files, the DC binds, the records and the CPU
 * rasterizer are u3x_* in u3x_fixes.cpp; the record arrays stay here while the C emblem code uses them */
static uint32_t sincos119(uint32_t x,uint32_t flag){return u3x_sincos119(x,flag);}
EXT static uint32_t h16q16_119(uint32_t f){return u3x_h16q16(f);}
EXT static void *emb_alloc119(uintptr_t b,uint64_t n){return u3x_emb_alloc(b,n);}
EXT static void emb_free119(uintptr_t b,void *p){u3x_emb_free(b,p);}
EXT static uint8_t *emb_cache119(uintptr_t b,const char *name){return u3x_emb_cache(b,name);}
EXT static uint8_t *emb_h119(uintptr_t b,ProfileState *s,uintptr_t ha){return u3x_emb_h(b,s,ha);}
EXT static void emb_dcbind119(uintptr_t b,ProfileState *s){u3x_emb_dcbind(b,s);}
static int emb_isrec119(uint64_t p){return u3x_emb_isrec(p);}
typedef struct { uint64_t tex,map; uint32_t age,pad; } EmbRet119;
static EmbRet119 erq119[16] EXT_BSS;
static void emb_retick119(uintptr_t b){u3x_emb_retick(b);}
EXT static EmbRec119 *emb_ralloc119(uint32_t size){return (EmbRec119*)u3x_emb_ralloc(size);}
EXT static void emb_rfree119(uintptr_t b,EmbRec119 *r){u3x_emb_rfree(b,r);}
EXT static int emb_texcreate119(uintptr_t b,EmbRec119 *r,const uint8_t *pix,uint32_t size){return u3x_emb_texcreate(b,r,pix,size);}
EXT static void emb_fb119(uintptr_t b){u3x_emb_fb(b);}
typedef struct { uint8_t *file; uint32_t w,h,maxl,bs; uint32_t off[16]; } Dds119;
EXT static int emb_dds119(uintptr_t b,const char *name,Dds119 *t){return u3x_emb_dds(b,name,t);}
typedef struct { uint32_t l0,l1,f; } Lod119;
EXT static void emb_quad119(uint8_t *pix,uint32_t size,const Dds119 *t,const uint32_t *uv,const Dds119 *mk,const uint32_t *c16){u3x_emb_quad(pix,size,t,uv,mk,c16);}
EXT static void emb_decal119(uint8_t *pix,uint32_t size,const Dds119 *t,const uint32_t *q,const uint32_t *c16){u3x_emb_decal(pix,size,t,q,c16);}
static uint8_t *emb_rec_slot119(uintptr_t b,uint32_t sl){return u3x_emb_rec_slot(b,sl);}   /* f_27d29c, v7.188 C++ */
static uint32_t emb_size119(uintptr_t b){return u3x_emb_size(b);}   /* f_27c888, v7.188 C++ */
/* PS3 f_2800c8(emb, sl) */
EXT static void emb_render119(uintptr_t b,ProfileState *s,uint32_t sl,EmbRec119 *rec,uint32_t size){
 u3x_emb_render(b,s,sl,rec,size);}   /* v7.188 C++ */
/* PS3 f_64f288 0x64f300..0x64f3fc (render frame) */
EXT static void emb_pass119(uintptr_t b,ProfileState *s){
 u3x_emb_pass(b,s);}   /* v7.188 C++ */
static uint8_t *emb_np119(uintptr_t b,uint32_t i){return u3x_emb_np(b,i);}   /* f_301a58, v7.188 C++ */
static int emb_valid119(const uint8_t *np){return u3x_emb_valid(np);}   /* f_368308(np, 0), v7.188 C++ */
static uint32_t emb_local119(uintptr_t b){return u3x_emb_local(b);}   /* v7.188 C++ */
static uint8_t *emb_prof119(uintptr_t b,uint32_t u){return u3x_emb_prof(b,u);}   /* f_363810, v7.188 C++ */
/* PS3 f_3687d0(np, k, rec): f_27cbe4 frees the old record, then the store (PS4 setter 0x78fa70, no caller left on PS4) */
EXT static void emb_setrec119(uintptr_t b,uint8_t *np,int32_t k,uint64_t r){
 u3x_emb_setrec(b,np,k,r);}   /* v7.188 C++ */
EXT static void emb_newrecs119(uintptr_t b,uint32_t off,uint32_t size){
 u3x_emb_newrecs(b,off,size);}   /* v7.188 C++ */
/* PS3 f_27d050 (player mode) */
EXT static void emb_d050_119(uintptr_t b,ProfileState *s){
 u3x_emblem_players(b,s);}   /* v7.179 C++ */
/* PS3 f_27d790 (editor re-render request) */
EXT static void emb_d790_119(uintptr_t b,ProfileState *s){
 u3x_emblem_editor(b,s);}   /* v7.179 C++ */
/* PS3 f_27daa8 (update) */
EXT static void emb_daa8_119(uintptr_t b,ProfileState *s){
 u3x_emblem_update(b,s);}   /* v7.179 C++ */
/* records no slot references any more: the frees PS3 does where PS4 only zeroes (see the header) */
EXT static void emb_sweep119(uintptr_t b){
 u3x_emblem_sweep(b);}   /* v7.179 C++ */
EXT static void emb_tick119(uintptr_t b,ProfileState *s){
 u3x_emblem_tick(b,s);}   /* v7.179 C++ */
/* NetInit: f_27d610 (default record 4x4, zeroed by f_27d5b8, + table binds) then the worker's f_27d5b8 (memset, pin 0, binds) */
EXT static int emb_netinit119(uintptr_t b,ProfileState *s){
 return u3x_emblem_netinit(b,s);}   /* v7.179 C++ */
/* PS3 f_302bd0(mgr, team, 1) as PS4 inlines it in 0x6a5c50 (f_3885c8 = the 0x17e2864 / 0x17e384c lookup, default 0x1b7f114) */
EXT static uint8_t *emb_teamnp119(uintptr_t b,int32_t team){
 return u3x_emblem_team_player(b,team);}   /* v7.160 C++ */
/* PS3 f_30a2d4(mgr, obj) (PS4 inline e.g. 0x35967d) */
EXT static uint8_t *emb_objnp119(uintptr_t b,uint8_t *obj){
 return u3x_emblem_object_player(b,obj);}   /* v7.160 C++ */
/* PS3 f_a17d68(spawner, sid): tag table 0x1b3efd8 (PS4: 16-byte buckets, entry sid +0x10, bit +0x14, spawner bits +0x20) */
EXT static int emb_tag119(uintptr_t b,uint8_t *sp,uint32_t sid){
 return u3x_emblem_tag(b,sp,sid);}   /* v7.160 C++ */
/* kind 124: value stub at 0x6a5c50 (NetCharacter look, PS3 f_2ba184); regs[4] = this, regs[5] = object */
EXT static int emb_look119(uintptr_t b,ProfileState *s,uint64_t *regs){
 (void)s;return u3x_emblem_look(b,regs);}   /* v7.160 C++ */
/* 1.19 f_217000 stat lines. Kind 249 0x61a3f1: ds/row; kind 250 0x61a638: draw. PS3 draws them whatever the Hat Stats setting is. */
/* v7.199 C++: the stat lines are u3x_hs_* in u3x_fixes.cpp (with their text buffer) */
EXT static void hs_save119(uintptr_t base,ProfileState *s,uint64_t *regs){u3x_hs_save(base,s,regs);}   /* x097: kind 249, 0x61a402 */
EXT static void hs_draw119(uintptr_t base,ProfileState *s,uint64_t *regs){u3x_hs_draw(base,s,regs);}   /* x102: kind 250, 0x61a638 */
/* ===== the emblems on the walls (air-multi) =====
 * The map has places for the emblems of the players. Here each one is an actor (loading-menu-cloth) whose table of pictures
 * (obj+0x240, ri+0x158) nobody fills, so the helper puts the picture in every frame: names that end in -blackboard take the
 * player's record +0x7e8, the others +0x7f0; without a player or an emblem it is the default picture (EMB119+0x78). Because
 * this runs every frame, a freed record stays in a table for one frame at most.
 * The actors are in the list *(0x1b37610+0x100) (next: 0x11a4580(p, 0)) with +0x40 & 5 == 1 and +0x30 == 0x2db62a42; the name
 * is at +0x28 of what vtable +0xe8 answers.
 * ew119[0] ticks, [1] objects filled, [2] objects without a table, [3] objects without a record. Switch: EMB_OFF119. */
static uint32_t ew119[4] EXT_BSS;
EXT static void emb_wall119(uintptr_t b){
 u3x_wall_emblems(b);}   /* v7.146 C++ */
/* ===== end wall emblems ===== */
/* kinds 125 / 126: editor datasource entries 0x76a610 / 0x7699e0, event 9 -> f_27d790 first (then PS4's own handler) */
EXT static int emb_ed119(uintptr_t b,ProfileState *s,uint64_t *regs){
 if(!EMB_OFF119&&regs[4]&&*(int32_t*)regs[4]==9){emb_d790_119(b,s);X.ec[129]++;}
 return 0;}
/* kind 127: match setup 0x72bdf1 (r23 == 0, r18 != 0): f_27d790 (PS3 0x31fad4) */
EXT static void emb_ms119(uintptr_t b,ProfileState *s){if(!EMB_OFF119){emb_d790_119(b,s);X.ec[130]++;}}
/* ===== c012: items of the add-on packs count as owned =====
 * An unlock condition of type 6 asks whether add-on pack n is installed. PS4 looks in a list of 0x100 bytes (0x17c3a40), but
 * 194 items of the 1.19 list need packs from 278 to 535, which are past its end.
 * The import brings the content of every pack, and every player owns all of it in LAN, co-op and competitive (the owner's
 * decision). So every pack from 2 to 0x3ff counts as installed, without a list of their numbers; above that none does. Two
 * stay closed, 51 and 52: the one entry of each names a helmet where a hero belongs, and the game has no such hero. Packs 0
 * and 1 (the base game; m04_tick marks 1) keep PS4's own byte.
 * While U3MP_UNLOCK_ALL is on (the default) no condition gets this far: all of them pass before.
 * PS4's other readers of that list (levels, playlists, some unlock entries) stay as they are.
 * Switch U3MP_DLC119=0 (ec[0] bit 16): PS4's own list for every pack. Diagnostics: ec[131] calls, ec[132] calls answered here.
 * ===== */
EXT static int dlc_cond119(uintptr_t b,const int32_t *cond){
 int32_t v=cond[2];X.ec[131]++;
 if(!(X.ec[0]&0x10000u)&&v>=2){X.ec[132]++;return v<0x400&&v!=51&&v!=52;}
 return *(const uint8_t*)(b+0x17c3a40u+(intptr_t)v)!=0;}   /* PS4 0x7bb708: movsxd; cmp byte [0x17c3930+rax+0x110],0 */
#pragma clang section rodata=""
