#include <check.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "player.h"
#include "room.h"
#include "game_engine.h"
#include "types.h"
#include "A3add.h"

/* ================================================================
 * Helpers
 * ================================================================ */

#define TEST_CONFIG "../../assets/example_integration.ini"
#define STARTER_CONFIG "../../assets/starter.ini"

/* Build a minimal room with a walkable floor grid */
static Room *make_room(int id, int w, int h)
{
    Room *r = room_create(id, "test", w, h);
    if (!r) return NULL;

    bool *grid = malloc(sizeof(bool) * w * h);
    if (!grid) { room_destroy(r); return NULL; }

    for (int i = 0; i < w * h; i++) {
        int x = i % w;
        int y = i / w;
        grid[i] = (x > 0 && x < w - 1 && y > 0 && y < h - 1);
    }
    room_set_floor_grid(r, grid);
    return r;
}

/* ================================================================
 * PlayerModule Tests
 * ================================================================ */

/* --- Basic creation / destruction --- */

START_TEST(test_player_create_valid)
{
    Player *p = NULL;
    Status s = player_create(0, 1, 1, &p);
    ck_assert_int_eq(s, OK);
    ck_assert_ptr_nonnull(p);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_create_null_out)
{
    Status s = player_create(0, 0, 0, NULL);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_destroy_null)
{
    player_destroy(NULL); /* must not crash */
}
END_TEST

START_TEST(test_player_initial_position)
{
    Player *p = NULL;
    player_create(3, 5, 7, &p);
    ck_assert_int_eq(player_get_room(p), 3);
    int x = -1, y = -1;
    player_get_position(p, &x, &y);
    ck_assert_int_eq(x, 5);
    ck_assert_int_eq(y, 7);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_get_room_null)
{
    ck_assert_int_eq(player_get_room(NULL), -1);
}
END_TEST

START_TEST(test_player_get_position_null)
{
    int x, y;
    Status s = player_get_position(NULL, &x, &y);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_get_position_null_out)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    ck_assert_int_eq(player_get_position(p, NULL, NULL), INVALID_ARGUMENT);
    player_destroy(p);
}
END_TEST

/* --- Treasure collection --- */

START_TEST(test_player_collect_single_treasure)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);

    Treasure t = {.id = 1, .x = 2, .y = 2, .collected = false, .name = "gold"};
    Status s = player_try_collect(p, &t);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(player_get_collected_count(p), 1);
    ck_assert(t.collected);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_collect_duplicate_rejected)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);

    Treasure t = {.id = 1, .x = 2, .y = 2, .collected = false, .name = "gold"};
    player_try_collect(p, &t);

    /* Reset collected flag to simulate a second direct call */
    t.collected = false;
    Status s = player_try_collect(p, &t);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_collect_null_player)
{
    Treasure t = {.id = 1, .collected = false};
    ck_assert_int_eq(player_try_collect(NULL, &t), NULL_POINTER);
}
END_TEST

START_TEST(test_player_collect_null_treasure)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    ck_assert_int_eq(player_try_collect(p, NULL), NULL_POINTER);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_collect_multiple)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);

    Treasure t1 = {.id = 1, .collected = false, .name = "a"};
    Treasure t2 = {.id = 2, .collected = false, .name = "b"};
    Treasure t3 = {.id = 3, .collected = false, .name = "c"};

    ck_assert_int_eq(player_try_collect(p, &t1), OK);
    ck_assert_int_eq(player_try_collect(p, &t2), OK);
    ck_assert_int_eq(player_try_collect(p, &t3), OK);
    ck_assert_int_eq(player_get_collected_count(p), 3);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_has_collected_treasure_true)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    Treasure t = {.id = 42, .collected = false, .name = "gem"};
    player_try_collect(p, &t);
    ck_assert(player_has_collected_treasure(p, 42));
    player_destroy(p);
}
END_TEST

START_TEST(test_player_has_collected_treasure_false)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    ck_assert(!player_has_collected_treasure(p, 99));
    player_destroy(p);
}
END_TEST

START_TEST(test_player_has_collected_treasure_null)
{
    ck_assert(!player_has_collected_treasure(NULL, 1));
}
END_TEST

START_TEST(test_player_get_collected_treasures_empty)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    int count = -1;
    const Treasure * const *arr = player_get_collected_treasures(p, &count);
    ck_assert_int_eq(count, 0);
    (void)arr;
    player_destroy(p);
}
END_TEST

START_TEST(test_player_get_collected_treasures_null)
{
    int count;
    ck_assert_ptr_null(player_get_collected_treasures(NULL, &count));
}
END_TEST

START_TEST(test_player_get_collected_count_null)
{
    ck_assert_int_eq(player_get_collected_count(NULL), 0);
}
END_TEST

/* --- Reset --- */

START_TEST(test_player_reset_clears_position)
{
    Player *p = NULL;
    player_create(0, 5, 5, &p);
    player_set_position(p, 3, 3);
    player_reset_to_start(p, 0, 5, 5);
    int x, y;
    player_get_position(p, &x, &y);
    ck_assert_int_eq(x, 5);
    ck_assert_int_eq(y, 5);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_reset_clears_collected)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    Treasure t = {.id = 1, .collected = false, .name = "x"};
    player_try_collect(p, &t);
    ck_assert_int_eq(player_get_collected_count(p), 1);

    player_reset_to_start(p, 0, 1, 1);
    ck_assert_int_eq(player_get_collected_count(p), 0);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_reset_null)
{
    ck_assert_int_eq(player_reset_to_start(NULL, 0, 0, 0), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_reset_changes_room)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    player_move_to_room(p, 5);
    player_reset_to_start(p, 0, 1, 1);
    ck_assert_int_eq(player_get_room(p), 0);
    player_destroy(p);
}
END_TEST

/* --- Room transitions --- */

START_TEST(test_player_move_to_room)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    Status s = player_move_to_room(p, 7);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(player_get_room(p), 7);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_move_to_room_null)
{
    ck_assert_int_eq(player_move_to_room(NULL, 1), INVALID_ARGUMENT);
}
END_TEST

/* ================================================================
 * Room Tests
 * ================================================================ */

START_TEST(test_room_create_valid)
{
    Room *r = room_create(1, "hall", 10, 8);
    ck_assert_ptr_nonnull(r);
    ck_assert_int_eq(room_get_width(r), 10);
    ck_assert_int_eq(room_get_height(r), 8);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_create_null_name)
{
    Room *r = room_create(2, NULL, 5, 5);
    ck_assert_ptr_nonnull(r);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_create_clamps_dimensions)
{
    Room *r = room_create(0, NULL, 0, -3);
    ck_assert_ptr_nonnull(r);
    ck_assert_int_ge(room_get_width(r), 1);
    ck_assert_int_ge(room_get_height(r), 1);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_destroy_null)
{
    room_destroy(NULL); /* must not crash */
}
END_TEST

START_TEST(test_room_get_width_null)
{
    ck_assert_int_eq(room_get_width(NULL), 0);
}
END_TEST

START_TEST(test_room_get_height_null)
{
    ck_assert_int_eq(room_get_height(NULL), 0);
}
END_TEST

/* --- Treasure management --- */

START_TEST(test_room_place_treasure_valid)
{
    Room *r = make_room(1, 6, 6);
    Treasure t = {.id = 10, .x = 2, .y = 2, .collected = false, .name = "coin"};
    Status s = room_place_treasure(r, &t);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(room_get_treasure_at(r, 2, 2), 10);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_place_treasure_null_room)
{
    Treasure t = {.id = 1, .x = 1, .y = 1, .name = "x"};
    ck_assert_int_eq(room_place_treasure(NULL, &t), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_room_place_treasure_null_treasure)
{
    Room *r = make_room(1, 6, 6);
    ck_assert_int_eq(room_place_treasure(r, NULL), INVALID_ARGUMENT);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_get_treasure_at_not_found)
{
    Room *r = make_room(1, 6, 6);
    ck_assert_int_eq(room_get_treasure_at(r, 2, 2), -1);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_get_treasure_at_null)
{
    ck_assert_int_eq(room_get_treasure_at(NULL, 1, 1), -1);
}
END_TEST

START_TEST(test_room_pick_up_treasure_valid)
{
    Room *r = make_room(1, 6, 6);
    Treasure t = {.id = 5, .x = 2, .y = 2, .collected = false, .name = "gem"};
    room_place_treasure(r, &t);

    Treasure *out = NULL;
    Status s = room_pick_up_treasure(r, 5, &out);
    ck_assert_int_eq(s, OK);
    ck_assert_ptr_nonnull(out);
    ck_assert(out->collected);
    /* Should no longer appear at that position */
    ck_assert_int_eq(room_get_treasure_at(r, 2, 2), -1);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_pick_up_treasure_already_collected)
{
    Room *r = make_room(1, 6, 6);
    Treasure t = {.id = 5, .x = 2, .y = 2, .collected = false, .name = "gem"};
    room_place_treasure(r, &t);

    Treasure *out = NULL;
    room_pick_up_treasure(r, 5, &out);

    /* Second pick-up must fail */
    Status s = room_pick_up_treasure(r, 5, &out);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_pick_up_treasure_not_found)
{
    Room *r = make_room(1, 6, 6);
    Treasure *out = NULL;
    Status s = room_pick_up_treasure(r, 999, &out);
    ck_assert_int_eq(s, ROOM_NOT_FOUND);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_pick_up_treasure_null_room)
{
    Treasure *out = NULL;
    ck_assert_int_eq(room_pick_up_treasure(NULL, 1, &out), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_room_set_treasures_valid)
{
    Room *r = room_create(1, NULL, 6, 6);
    Treasure *arr = malloc(sizeof(Treasure));
    arr[0].id = 7; arr[0].x = 1; arr[0].y = 1;
    arr[0].collected = false; arr[0].name = strdup("ruby");
    Status s = room_set_treasures(r, arr, 1);
    ck_assert_int_eq(s, OK);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_set_treasures_null_room)
{
    ck_assert_int_eq(room_set_treasures(NULL, NULL, 0), INVALID_ARGUMENT);
}
END_TEST

/* --- Pushable management --- */

START_TEST(test_room_has_pushable_at_true)
{
    Room *r = make_room(1, 8, 8);

    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x = 3; pb[0].y = 3;
    pb[0].initial_x = 3; pb[0].initial_y = 3;
    r->pushables = pb;
    r->pushable_count = 1;

    int idx = -1;
    ck_assert(room_has_pushable_at(r, 3, 3, &idx));
    ck_assert_int_eq(idx, 0);
    r->pushables = NULL; r->pushable_count = 0; /* prevent double-free */
    free(pb);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_has_pushable_at_false)
{
    Room *r = make_room(1, 8, 8);
    ck_assert(!room_has_pushable_at(r, 3, 3, NULL));
    room_destroy(r);
}
END_TEST

START_TEST(test_room_has_pushable_at_null)
{
    ck_assert(!room_has_pushable_at(NULL, 1, 1, NULL));
}
END_TEST

START_TEST(test_room_try_push_valid)
{
    Room *r = make_room(1, 8, 8);

    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x = 3; pb[0].y = 3;
    pb[0].initial_x = 3; pb[0].initial_y = 3;
    r->pushables = pb;
    r->pushable_count = 1;

    Status s = room_try_push(r, 0, DIR_EAST);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(r->pushables[0].x, 4);
    ck_assert_int_eq(r->pushables[0].y, 3);

    r->pushables = NULL; r->pushable_count = 0;
    free(pb);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_try_push_into_wall)
{
    Room *r = make_room(1, 8, 8);

    /* Place pushable against the east wall */
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x = 6; pb[0].y = 3;   /* one tile from wall at x=7 */
    pb[0].initial_x = 6; pb[0].initial_y = 3;
    r->pushables = pb;
    r->pushable_count = 1;

    Status s = room_try_push(r, 0, DIR_EAST);
    ck_assert_int_eq(s, ROOM_IMPASSABLE);

    r->pushables = NULL; r->pushable_count = 0;
    free(pb);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_try_push_null_room)
{
    ck_assert_int_eq(room_try_push(NULL, 0, DIR_NORTH), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_room_try_push_invalid_idx)
{
    Room *r = make_room(1, 8, 8);
    ck_assert_int_eq(room_try_push(r, -1, DIR_NORTH), INVALID_ARGUMENT);
    ck_assert_int_eq(room_try_push(r, 0, DIR_NORTH), INVALID_ARGUMENT);
    room_destroy(r);
}
END_TEST

/* --- Portal management --- */

START_TEST(test_room_get_portal_destination_found)
{
    Room *r = room_create(1, NULL, 8, 8);
    Portal *portals = malloc(sizeof(Portal));
    portals[0].id = 0; portals[0].x = 2; portals[0].y = 2;
    portals[0].target_room_id = 5;
    portals[0].name = strdup("p1");
    room_set_portals(r, portals, 1);
    ck_assert_int_eq(room_get_portal_destination(r, 2, 2), 5);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_get_portal_destination_not_found)
{
    Room *r = room_create(1, NULL, 8, 8);
    ck_assert_int_eq(room_get_portal_destination(r, 2, 2), -1);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_get_portal_destination_null)
{
    ck_assert_int_eq(room_get_portal_destination(NULL, 1, 1), -1);
}
END_TEST

/* --- Tile classification --- */

START_TEST(test_room_classify_tile_wall)
{
    Room *r = make_room(1, 8, 8);
    ck_assert_int_eq(room_classify_tile(r, 0, 0, NULL), ROOM_TILE_WALL);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_classify_tile_floor)
{
    Room *r = make_room(1, 8, 8);
    ck_assert_int_eq(room_classify_tile(r, 3, 3, NULL), ROOM_TILE_FLOOR);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_classify_tile_invalid_oob)
{
    Room *r = make_room(1, 8, 8);
    ck_assert_int_eq(room_classify_tile(r, -1, 0, NULL), ROOM_TILE_INVALID);
    ck_assert_int_eq(room_classify_tile(r, 0, -1, NULL), ROOM_TILE_INVALID);
    ck_assert_int_eq(room_classify_tile(r, 100, 0, NULL), ROOM_TILE_INVALID);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_classify_tile_null)
{
    ck_assert_int_eq(room_classify_tile(NULL, 1, 1, NULL), ROOM_TILE_INVALID);
}
END_TEST

START_TEST(test_room_classify_tile_treasure)
{
    Room *r = make_room(1, 8, 8);
    Treasure t = {.id = 3, .x = 3, .y = 3, .collected = false, .name = "coin"};
    room_place_treasure(r, &t);

    int out_id = -1;
    ck_assert_int_eq(room_classify_tile(r, 3, 3, &out_id), ROOM_TILE_TREASURE);
    ck_assert_int_eq(out_id, 3);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_classify_tile_pushable)
{
    Room *r = make_room(1, 8, 8);
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x = 4; pb[0].y = 4;
    pb[0].initial_x = 4; pb[0].initial_y = 4;
    r->pushables = pb;
    r->pushable_count = 1;

    int out_id = -1;
    ck_assert_int_eq(room_classify_tile(r, 4, 4, &out_id), ROOM_TILE_PUSHABLE);
    ck_assert_int_eq(out_id, 0);

    r->pushables = NULL; r->pushable_count = 0;
    free(pb);
    room_destroy(r);
}
END_TEST

/* --- Rendering --- */

START_TEST(test_room_render_valid)
{
    Room *r = make_room(1, 6, 5);
    Charset cs = {.wall = '#', .floor = '.', .player = '@',
                  .pushable = 'O', .treasure = '*', .portal = 'P'};
    char *buf = malloc(6 * 5);
    Status s = room_render(r, &cs, buf, 6, 5);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(buf[0], '#');               /* top-left corner = wall */
    ck_assert_int_eq(buf[1 * 6 + 1], '.');       /* interior = floor */
    free(buf);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_render_null_room)
{
    Charset cs = {0};
    char buf[10];
    ck_assert_int_eq(room_render(NULL, &cs, buf, 5, 2), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_room_render_dimension_mismatch)
{
    Room *r = make_room(1, 6, 5);
    Charset cs = {0};
    char buf[6 * 5];
    ck_assert_int_eq(room_render(r, &cs, buf, 99, 5), INVALID_ARGUMENT);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_render_shows_treasure)
{
    Room *r = make_room(1, 6, 6);
    Treasure t = {.id = 1, .x = 2, .y = 2, .collected = false, .name = "t"};
    room_place_treasure(r, &t);
    Charset cs = {.wall = '#', .floor = '.', .player = '@',
                  .pushable = 'O', .treasure = '*', .portal = 'P'};
    char buf[6 * 6];
    room_render(r, &cs, buf, 6, 6);
    ck_assert_int_eq(buf[2 * 6 + 2], '*');
    room_destroy(r);
}
END_TEST

START_TEST(test_room_render_treasure_collected_hidden)
{
    Room *r = make_room(1, 6, 6);
    Treasure t = {.id = 1, .x = 2, .y = 2, .collected = false, .name = "t"};
    room_place_treasure(r, &t);
    /* Mark collected */
    Treasure *out = NULL;
    room_pick_up_treasure(r, 1, &out);

    Charset cs = {.wall = '#', .floor = '.', .player = '@',
                  .pushable = 'O', .treasure = '*', .portal = 'P'};
    char buf[6 * 6];
    room_render(r, &cs, buf, 6, 6);
    /* Treasure should no longer appear */
    ck_assert_int_ne(buf[2 * 6 + 2], '*');
    room_destroy(r);
}
END_TEST

START_TEST(test_room_render_shows_pushable)
{
    Room *r = make_room(1, 8, 8);
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x = 3; pb[0].y = 3;
    pb[0].initial_x = 3; pb[0].initial_y = 3;
    r->pushables = pb;
    r->pushable_count = 1;

    Charset cs = {.wall = '#', .floor = '.', .player = '@',
                  .pushable = 'O', .treasure = '*', .portal = 'P'};
    char buf[8 * 8];
    room_render(r, &cs, buf, 8, 8);
    ck_assert_int_eq(buf[3 * 8 + 3], 'O');

    r->pushables = NULL; r->pushable_count = 0;
    free(pb);
    room_destroy(r);
}
END_TEST

/* --- Start position --- */

START_TEST(test_room_get_start_position_portal_preferred)
{
    Room *r = room_create(1, NULL, 8, 8);
    Portal *portals = malloc(sizeof(Portal));
    portals[0].id = 0; portals[0].x = 3; portals[0].y = 3;
    portals[0].target_room_id = 2; portals[0].name = strdup("p");
    room_set_portals(r, portals, 1);

    int x = -1, y = -1;
    ck_assert_int_eq(room_get_start_position(r, &x, &y), OK);
    ck_assert_int_eq(x, 3);
    ck_assert_int_eq(y, 3);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_get_start_position_null)
{
    int x, y;
    ck_assert_int_eq(room_get_start_position(NULL, &x, &y), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_room_get_start_position_null_out)
{
    Room *r = make_room(1, 6, 6);
    ck_assert_int_eq(room_get_start_position(r, NULL, NULL), INVALID_ARGUMENT);
    room_destroy(r);
}
END_TEST

/* --- Walkability --- */

START_TEST(test_room_is_walkable_interior)
{
    Room *r = make_room(1, 6, 6);
    ck_assert(room_is_walkable(r, 2, 2));
    room_destroy(r);
}
END_TEST

START_TEST(test_room_is_walkable_wall)
{
    Room *r = make_room(1, 6, 6);
    ck_assert(!room_is_walkable(r, 0, 0));
    room_destroy(r);
}
END_TEST

START_TEST(test_room_is_walkable_oob)
{
    Room *r = make_room(1, 6, 6);
    ck_assert(!room_is_walkable(r, -1, 0));
    ck_assert(!room_is_walkable(r, 0, -1));
    ck_assert(!room_is_walkable(r, 99, 0));
    room_destroy(r);
}
END_TEST

START_TEST(test_room_is_walkable_null)
{
    ck_assert(!room_is_walkable(NULL, 1, 1));
}
END_TEST

START_TEST(test_room_is_walkable_blocked_by_pushable)
{
    Room *r = make_room(1, 8, 8);
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x = 3; pb[0].y = 3;
    pb[0].initial_x = 3; pb[0].initial_y = 3;
    r->pushables = pb;
    r->pushable_count = 1;

    ck_assert(!room_is_walkable(r, 3, 3));

    r->pushables = NULL; r->pushable_count = 0;
    free(pb);
    room_destroy(r);
}
END_TEST


////////

START_TEST(test_get_portal_directions_null_args)
{
    int *data = NULL;
    int count = 0;

    ck_assert_int_eq(
        game_engine_get_portal_directions(NULL, &data, &count),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_get_portal_directions((GameEngine*)1, NULL, &count),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_get_portal_directions((GameEngine*)1, &data, NULL),
        INVALID_ARGUMENT
    );
}
END_TEST

START_TEST(test_get_portal_directions_zero_case)
{
    GameEngine *eng = NULL;
    game_engine_create("assets/example_integration_run.ini", &eng);

    int *data = (int*)1; /* sentinel */
    int count = -1;

    game_engine_get_portal_directions(eng, &data, &count);

    if (count == 0) {
        ck_assert_ptr_eq(data, NULL);
    }

    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_get_portal_directions_basic)
{
    GameEngine *eng = NULL;
    ck_assert_int_eq(
        game_engine_create("../assets/example_integration_run.ini", &eng),
        OK
    );

    int *data = NULL;
    int count = 0;

    ck_assert_int_eq(
        game_engine_get_portal_directions(eng, &data, &count),
        OK
    );

    ck_assert(count >= 0);

    if (count > 0) {
        ck_assert_ptr_nonnull(data);

        /* Each portal has 3 values */
        for (int i = 0; i < count * 3; i += 3) {
            int from = data[i];
            int to   = data[i + 1];
            int dir  = data[i + 2];

            ck_assert_int_ge(from, 0);
            ck_assert_int_ge(to, -1);   /* -1 allowed before linking */
            ck_assert_int_ge(dir, 0);
            ck_assert_int_le(dir, 3);
        }
    }

    free(data);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_get_adjacency_matrix_null_args)
{
    int *matrix = NULL;
    int *ids = NULL;
    int size = 0;

    ck_assert_int_eq(
        game_engine_get_adjacency_matrix(NULL, &matrix, &ids, &size),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_get_adjacency_matrix((GameEngine*)1, NULL, &ids, &size),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_get_adjacency_matrix((GameEngine*)1, &matrix, NULL, &size),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_get_adjacency_matrix((GameEngine*)1, &matrix, &ids, NULL),
        INVALID_ARGUMENT
    );
}
END_TEST

START_TEST(test_get_adjacency_matrix_basic)
{
    GameEngine *eng = NULL;
    ck_assert_int_eq(
        game_engine_create("../assets/example_integration_run.ini", &eng),
        OK
    );

    int *matrix = NULL;
    int *ids = NULL;
    int size = 0;

    ck_assert_int_eq(
        game_engine_get_adjacency_matrix(eng, &matrix, &ids, &size),
        OK
    );

    ck_assert_int_gt(size, 0);
    ck_assert_ptr_nonnull(matrix);
    ck_assert_ptr_nonnull(ids);

    /* Matrix should be size x size */
    for (int i = 0; i < size * size; i++) {
        ck_assert(matrix[i] == 0 || matrix[i] == 1);
    }

    free(matrix);
    free(ids);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_get_adjacency_matrix_symmetry)
{
    GameEngine *eng = NULL;
    game_engine_create("assets/example_integration_run.ini", &eng);

    int *matrix = NULL;
    int *ids = NULL;
    int size = 0;

    game_engine_get_adjacency_matrix(eng, &matrix, &ids, &size);

    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            /* Optional: if graph is undirected */
            if (matrix[i * size + j] == 1) {
                ck_assert(matrix[j * size + i] == 1);
            }
        }
    }

    free(matrix);
    free(ids);
    game_engine_destroy(eng);
}
END_TEST


Suite *A2_suite(void)
{
    Suite *s = suite_create("PlayerModule");
    TCase *tc = tcase_create("Player");

    tcase_add_test(tc, test_get_portal_directions_null_args);
tcase_add_test(tc, test_get_portal_directions_basic);
tcase_add_test(tc, test_get_portal_directions_zero_case);

tcase_add_test(tc, test_get_adjacency_matrix_null_args);
tcase_add_test(tc, test_get_adjacency_matrix_basic);
tcase_add_test(tc, test_get_adjacency_matrix_symmetry);

    tcase_add_test(tc, test_player_create_valid);
    tcase_add_test(tc, test_player_create_null_out);
    tcase_add_test(tc, test_player_destroy_null);
    tcase_add_test(tc, test_player_initial_position);
    tcase_add_test(tc, test_player_get_room_null);
    tcase_add_test(tc, test_player_get_position_null);
    tcase_add_test(tc, test_player_get_position_null_out);
    tcase_add_test(tc, test_player_collect_single_treasure);
    tcase_add_test(tc, test_player_collect_duplicate_rejected);
    tcase_add_test(tc, test_player_collect_null_player);
    tcase_add_test(tc, test_player_collect_null_treasure);
    tcase_add_test(tc, test_player_collect_multiple);
    tcase_add_test(tc, test_player_has_collected_treasure_true);
    tcase_add_test(tc, test_player_has_collected_treasure_false);
    tcase_add_test(tc, test_player_has_collected_treasure_null);
    tcase_add_test(tc, test_player_get_collected_treasures_empty);
    tcase_add_test(tc, test_player_get_collected_treasures_null);
    tcase_add_test(tc, test_player_get_collected_count_null);
    tcase_add_test(tc, test_player_reset_clears_position);
    tcase_add_test(tc, test_player_reset_clears_collected);
    tcase_add_test(tc, test_player_reset_null);
    tcase_add_test(tc, test_player_reset_changes_room);
    tcase_add_test(tc, test_player_move_to_room);
    tcase_add_test(tc, test_player_move_to_room_null);


    tcase_add_test(tc, test_room_create_valid);
    tcase_add_test(tc, test_room_create_null_name);
    tcase_add_test(tc, test_room_create_clamps_dimensions);
    tcase_add_test(tc, test_room_destroy_null);
    tcase_add_test(tc, test_room_get_width_null);
    tcase_add_test(tc, test_room_get_height_null);
    tcase_add_test(tc, test_room_place_treasure_valid);
    tcase_add_test(tc, test_room_place_treasure_null_room);
    tcase_add_test(tc, test_room_place_treasure_null_treasure);
    tcase_add_test(tc, test_room_get_treasure_at_not_found);
    tcase_add_test(tc, test_room_get_treasure_at_null);
    tcase_add_test(tc, test_room_pick_up_treasure_valid);
    tcase_add_test(tc, test_room_pick_up_treasure_already_collected);
    tcase_add_test(tc, test_room_pick_up_treasure_not_found);
    tcase_add_test(tc, test_room_pick_up_treasure_null_room);
    tcase_add_test(tc, test_room_set_treasures_valid);
    tcase_add_test(tc, test_room_set_treasures_null_room);
    tcase_add_test(tc, test_room_has_pushable_at_true);
    tcase_add_test(tc, test_room_has_pushable_at_false);
    tcase_add_test(tc, test_room_has_pushable_at_null);
    tcase_add_test(tc, test_room_try_push_valid);
    tcase_add_test(tc, test_room_try_push_into_wall);
    tcase_add_test(tc, test_room_try_push_null_room);
    tcase_add_test(tc, test_room_try_push_invalid_idx);
    tcase_add_test(tc, test_room_get_portal_destination_found);
    tcase_add_test(tc, test_room_get_portal_destination_not_found);
    tcase_add_test(tc, test_room_get_portal_destination_null);
    tcase_add_test(tc, test_room_classify_tile_wall);
    tcase_add_test(tc, test_room_classify_tile_floor);
    tcase_add_test(tc, test_room_classify_tile_invalid_oob);
    tcase_add_test(tc, test_room_classify_tile_null);
    tcase_add_test(tc, test_room_classify_tile_treasure);
    tcase_add_test(tc, test_room_classify_tile_pushable);
    tcase_add_test(tc, test_room_render_valid);
    tcase_add_test(tc, test_room_render_null_room);
    tcase_add_test(tc, test_room_render_dimension_mismatch);
    tcase_add_test(tc, test_room_render_shows_treasure);
    tcase_add_test(tc, test_room_render_treasure_collected_hidden);
    tcase_add_test(tc, test_room_render_shows_pushable);
    tcase_add_test(tc, test_room_get_start_position_portal_preferred);
    tcase_add_test(tc, test_room_get_start_position_null);
    tcase_add_test(tc, test_room_get_start_position_null_out);
    tcase_add_test(tc, test_room_is_walkable_interior);
    tcase_add_test(tc, test_room_is_walkable_wall);
    tcase_add_test(tc, test_room_is_walkable_oob);
    tcase_add_test(tc, test_room_is_walkable_null);
    tcase_add_test(tc, test_room_is_walkable_blocked_by_pushable);


    suite_add_tcase(s, tc);
    return s;
}

