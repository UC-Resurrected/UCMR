// G49 part C: the animation state packer without its command list (spec G49_anim_packer.md, 2.3, 3.8, 4.14, 4.15).

extern "C" {
// parts A and B of this group
void u3x_bsw(uint8_t *bs, uint32_t val, uint32_t n);
uint32_t u3x_ppc_ctiwz(uint32_t f);
void u3x_bsw_vec(uint8_t *bs, const uint32_t *v);
void u3x_bsw_frame(uintptr_t base, uint8_t *bs, uint8_t *f);
void u3x_loc_rel(uint32_t *o, const uint32_t *a, const uint32_t *b);
void u3x_bf_world(uintptr_t base, uint8_t *f, uint32_t *o);
uint8_t *u3x_bind_root(uintptr_t base, uint8_t *obj);
uint64_t u3x_ev_query(uintptr_t base, uint32_t sid, uint8_t *obj);
// other groups and the C part
uint8_t *u3x_np_by_id(uintptr_t base, uint32_t id);
uint8_t *u3h_repl_frame(int i);
uint8_t *u3h_repl_loc(void);
uint8_t *u3h_handle_obj(uint8_t *h);
uint8_t *u3h_cam_mgr(uintptr_t base, int32_t screen);
uint8_t *u3h_anim_cmd_buffer(void);
void u3h_loop_src119(uint8_t *buf, uint32_t n);
int u3x_xp_ps3_present(void);   // v7.280: a PS3 player is in the party or match session (xp)

uint32_t u3x_anim_pack_body(uintptr_t base, uint8_t *msg, uint8_t *bs, uint8_t *actor, uint8_t **tabs, int32_t param5,
                            int32_t param6, uint8_t **buf);
}

namespace g49c {

constexpr uintptr_t IMG_PACKING = 0x16e79f0;       // u8: a state is being packed
constexpr uintptr_t GAME_REBIND = 0x1196230;       // (bound frame, body or null)
constexpr uintptr_t GAME_CMD_LIST = 0xfbe270;      // (animation controller, output block)
constexpr uint32_t CMD_CAPACITY = 0x2000;          // words

constexpr uint32_t EV_IS_CARRIED = 0x660778e0u;
constexpr uint32_t EV_CARRY_PLAYER = 0xfbd8cf95u;
constexpr uint32_t QUERY_AIM = 0x3a83fc57u;

constexpr uint32_t FRAME_NAN = 0x7fccccccu;

constexpr uint32_t MAX_NOTES = 64;    // table entries and uses

[[gnu::always_inline]] inline uint32_t *ec() { return reinterpret_cast<uint32_t *>(u3h_ext() + 0x4450); }

// the animations of a pose and the table that names them
struct Notes {
    uint32_t index[MAX_NOTES];     // table: index in the art group's animation table
    uint32_t group[MAX_NOTES];     // table: art group code
    uint32_t sid[MAX_NOTES];       // table: the animation's name id (wide form)
    uint32_t gsid[MAX_NOTES];      // table: the art group's name id (wide form)
    bool wide;                     // the wide form: ids and groups by name, every phase in 16 bits
    uint32_t entries;              // E
    uint32_t uses;                 // R
};

// 4.15: the actor's bound frame, relative to the carrying player's character when attached
U3X_FN void pack_actor_frame(uintptr_t base, uint8_t *bs, uint8_t *actor) {
    uint8_t *frame = u3h_repl_frame(0);
    for (uint32_t i = 0; i < 0x60; i++) frame[i] = actor[0xb0 + i];

    uint32_t carrier = 0;
    if (u3x_ev_query(base, EV_IS_CARRIED, actor) & 0xff)
        carrier = static_cast<uint32_t>(u3x_ev_query(base, EV_CARRY_PLAYER, actor));

    if (!carrier) {
        u3x_bsw(bs, 0, 1);
    } else {
        u3x_bsw(bs, 1, 1);
        u3x_bsw(bs, carrier, 13);
        uint8_t *player = u3x_np_by_id(base, carrier);
        uint8_t *character = player ? u3h_handle_obj(player + 0x10) : nullptr;
        if (!character) {
            ec()[67] += 1;
        } else {
            uint32_t theirs[8], ours[8], rel[8];
            u3x_bf_world(base, character + 0xb0, theirs);
            u3x_bf_world(base, frame, ours);
            u3x_loc_rel(rel, theirs, ours);
            game_call<void>(base + GAME_REBIND, frame, static_cast<uint8_t *>(nullptr));
            uint32_t *local = reinterpret_cast<uint32_t *>(frame + 0x40);
            for (int i = 0; i < 8; i++) local[i] = rel[i];
        }
    }
    u3x_bsw_frame(base, bs, frame);
}

// 4.15: camera frame, zoom and aim point of a player; false when there is no camera manager
U3X_FN bool pack_camera(uintptr_t base, uint8_t *bs, uint8_t *actor) {
    const int32_t screen = rd<int32_t>(actor, 0x1c68);
    uint8_t *cam = (screen == 0 || screen == 1) ? u3h_cam_mgr(base, screen) : nullptr;
    if (!cam) {
        ec()[68] += 1;
        return false;
    }

    uint8_t *frame = u3h_repl_frame(1);
    for (uint32_t i = 0; i < 0x60; i++) frame[i] = 0;
    uint32_t *fw = reinterpret_cast<uint32_t *>(frame);
    fw[0] = FRAME_NAN;
    fw[1] = FRAME_NAN;
    fw[0x3c / 4] = F_ONE;
    for (int i = 0; i < 8; i++) fw[0x40 / 4 + i] = rd<uint32_t>(cam, 0x4c0 + i * 4);
    if (uint8_t *root = u3x_bind_root(base, actor)) game_call<void>(base + GAME_REBIND, frame, root);
    u3x_bsw_frame(base, bs, frame);

    const uint8_t *zoom = rd<const uint8_t *>(cam, 0xc0);
    u3x_bsw(bs, zoom ? u3x_ppc_ctiwz(rd<uint32_t>(zoom, 0x30)) : 0, 8);

    uint8_t *aim = u3h_repl_loc();
    for (uint32_t i = 0; i < 0x40; i++) aim[i] = 0;
    const uintptr_t aim_fn = rd<uintptr_t>(rd<const uint8_t *>(actor, 0), 0x170);
    game_call<void>(aim_fn, aim, actor, QUERY_AIM);
    u3x_bsw_vec(bs, reinterpret_cast<const uint32_t *>(aim));
    return true;
}

U3X_FN bool not_found(uint32_t id) {
    uint32_t *e = ec();
    e[75] += 1;
    e[76] = id;
    return false;
}

U3X_FN void write_group_code(uint8_t *bs, uint32_t code) {
    if (code < 7) {
        u3x_bsw(bs, code, 3);
    } else {
        u3x_bsw(bs, 7, 3);
        u3x_bsw(bs, code, 32);
    }
}

// 3.8 item 5: the animation table
U3X_FN void write_table(uint8_t *bs, const Notes *t) {
    const uint32_t e = t->entries;
    u3x_bsw(bs, e, 5);
    u3x_bsw(bs, e == t->uses ? 1 : 0, 1);
    // v7.280: the wide form names each animation by its name id (32 bits) and each art group by its name id (escape 7
    // and 32 bits), so the receiver needs no slot numbering of its own. PS3 1.19 numbers a remote character's 8 art
    // groups its own way, and reads a code of 7 or more as a group name id: slot numbers from this PC's actor put it on a
    // missing group, a fatal assert (RPCS3 trap at PS3 0x386f84). Both readers (PS3 0x3869cc, u3x_decode_anim) take it.
    const uint32_t *code = t->wide ? t->gsid : t->group;
    for (uint32_t i = 0; i < e; i++) {
        if (t->wide) u3x_bsw(bs, t->sid[i], 32);
        else u3x_bsw(bs, t->index[i], 12);
    }

    bool same = true;
    for (uint32_t i = 1; i < e; i++)
        if (code[i] != code[0]) same = false;
    u3x_bsw(bs, same ? 1 : 0, 1);
    if (same) {
        write_group_code(bs, e ? code[0] : 0);
    } else {
        for (uint32_t i = 0; i < e; i++) write_group_code(bs, code[i]);
    }
}

// 4.14 steps 3 to 14 (the "packing" byte is set around this)
U3X_FN uint32_t pack(uintptr_t base, uint8_t *msg, uint8_t *bs, uint8_t *actor, uint8_t **tabs, int32_t param5, int32_t param6, uint8_t **buf) { return u3x_pack_network_pose(base, msg, bs, actor, tabs, param5, param6, buf); }

}  // namespace g49c

extern "C" U3X_FN uint32_t u3x_anim_pack_body(uintptr_t base, uint8_t *msg, uint8_t *bs, uint8_t *actor, uint8_t **tabs,
                                              int32_t param5, int32_t param6, uint8_t **buf) {
    if (!actor || !tabs) {
        g49c::ec()[66] += 1;
        return 0;
    }
    at<uint8_t>(base + g49c::IMG_PACKING) = 1;
    const uint32_t position = g49c::pack(base, msg, bs, actor, tabs, param5, param6, buf);
    at<uint8_t>(base + g49c::IMG_PACKING) = 0;
    return position;
}
