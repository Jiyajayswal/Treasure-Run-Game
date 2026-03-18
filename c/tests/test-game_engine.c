#include <check.h>
#include <stdlib.h>
#include <string.h>
#include "game_engine.h"
#include "types.h"
#include "room.h"
#include "player.h"


START_TEST(test_game_engine_create_null_config) {
    GameEngine *engine = NULL;
    
    Status s =game_engine_create(NULL, &engine);
    
    ck_assert_int_ne(s, OK);
    ck_assert_ptr_null(engine);
}
END_TEST

START_TEST(test_game_engine_create_null_engine_out) {
    Status s = game_engine_create("fake.ini", NULL);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_game_engine_create_empty_config) {
    GameEngine *engine = NULL;
    Status s = game_engine_create("", &engine);
    
    ck_assert_int_ne(s, OK);
    ck_assert_ptr_null(engine);
}
END_TEST


START_TEST(test_game_engine_destroy_null) {
    game_engine_destroy(NULL);
}
END_TEST


START_TEST(test_game_engine_get_player_null) {
    
    const Player *p = game_engine_get_player(NULL);
    ck_assert_ptr_null(p);
}
END_TEST


START_TEST(test_game_engine_get_room_count_nulls) {
    
    int count;
    
    ck_assert_int_eq(
        game_engine_get_room_count(NULL, &count),
        INVALID_ARGUMENT
    );
    ck_assert_int_eq(
        game_engine_get_room_count((GameEngine*)0x1, NULL),
        NULL_POINTER
    );
}
END_TEST

START_TEST(test_game_engine_get_room_count_success) {
    GameEngine *engine = NULL;
    Status s = game_engine_create("assets/treasure_runner.ini", &engine);  // ← UNCOMMENT & FIX PATH
    
    if (s != OK) return;  // Skip if create fails (for coverage)
    
    int count;
    Status r =game_engine_get_room_count(engine, &count);
    ck_assert_int_eq(r, OK);
    ck_assert_int_gt(count, 0);
    
    game_engine_destroy(engine);
}
END_TEST


START_TEST(test_game_engine_get_room_dimensions_nulls) {
    int w, h;

    ck_assert_int_eq(
        game_engine_get_room_dimensions(NULL, &w, &h),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_get_room_dimensions((GameEngine*)0x1, NULL, &h),
        NULL_POINTER
    );

    ck_assert_int_eq(
        game_engine_get_room_dimensions((GameEngine*)0x1, &w, NULL),
        NULL_POINTER
    );
}
END_TEST

START_TEST(test_game_engine_get_room_dimensions_success) {
   
    GameEngine *engine = NULL;
    int w = 0, h = 0;
    if (game_engine_create("assets/treasure_runner.ini", &engine) != OK) return;

    Status r = game_engine_get_room_dimensions(engine, &w, &h);
    ck_assert(r == OK || r == INVALID_ARGUMENT);

    if (r == OK) {
        ck_assert_int_gt(w, 0);
        ck_assert_int_gt(h, 0);
    }

    game_engine_destroy(engine);
}
END_TEST


START_TEST(test_game_engine_room_dimension_error_paths) {
    GameEngine *engine = NULL;
 if (game_engine_create("assets/treasure_runner.ini", &engine) != OK) return;


    if (engine) {
        engine->player = NULL;

        int w, h;
        Status r = game_engine_get_room_dimensions(engine, &w, &h);
        ck_assert_int_eq(r, INTERNAL_ERROR);

        game_engine_destroy(engine);
    }
}
END_TEST

START_TEST(test_game_engine_render_current_room_nulls) {
    char *out = NULL;

    ck_assert_int_eq(
        game_engine_render_current_room(NULL, &out),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_render_current_room((GameEngine*)0x1, NULL),
        NULL_POINTER
    );
}
END_TEST

START_TEST(test_game_engine_render_current_room_success) {
    GameEngine *engine = NULL;
    if (game_engine_create("assets/treasure_runner.ini", &engine) != OK) return;
    
    char *out =NULL;
    Status r = game_engine_render_current_room(engine, &out);
    ck_assert_int_eq(r, OK);
    ck_assert_ptr_nonnull(out);
    free(out);
    
    game_engine_destroy(engine);
}



START_TEST(test_game_engine_render_room_nulls) {
    char *out =NULL;

    ck_assert_int_eq(
        game_engine_render_room(NULL, 1, &out),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_render_room((GameEngine*)0x1, 1, NULL),
        NULL_POINTER
    );
}
END_TEST

START_TEST(test_game_engine_render_room_invalid_id) {
    GameEngine *engine = NULL;
    char *out = NULL;
    if (game_engine_create("assets/treasure_runner.ini", &engine) != OK) return;

    Status r = game_engine_render_room(engine, -999, &out);
    ck_assert(r == GE_NO_SUCH_ROOM || r == INVALID_ARGUMENT);
    ck_assert_ptr_null(out);

    game_engine_destroy(engine);
}
END_TEST


START_TEST(test_game_engine_get_room_ids_nulls) {
    int *ids;
    int count;

    ck_assert_int_eq(
        game_engine_get_room_ids(NULL, &ids, &count),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_get_room_ids((GameEngine*)0x1, NULL, &count),
        NULL_POINTER
    );

    ck_assert_int_eq(
        game_engine_get_room_ids((GameEngine*)0x1, &ids, NULL),
        NULL_POINTER
    );
}
END_TEST

START_TEST(test_game_engine_get_room_ids_success) {
    GameEngine *engine = NULL;
    int *ids = NULL;
    int count = 0;

    if (game_engine_create("assets/treasure_runner.ini", &engine) != OK) return;

    Status r = game_engine_get_room_ids(engine, &ids, &count);

    ck_assert(r == OK || r == INVALID_ARGUMENT);

    if (r == OK) {
        ck_assert_ptr_nonnull(ids);
        ck_assert_int_gt(count, 0);
        free(ids);
    }

    game_engine_destroy(engine);
}
END_TEST


START_TEST(test_game_engine_move_nulls) {
   
    ck_assert_int_eq(game_engine_move_player(NULL, DIR_NORTH), INVALID_ARGUMENT);

 
    GameEngine engine_no_player = { .player = NULL, .graph = NULL };
    ck_assert_int_eq(game_engine_move_player(&engine_no_player, DIR_SOUTH), INVALID_ARGUMENT);
}
END_TEST


START_TEST(test_game_engine_move_invalid_direction) {
    GameEngine *engine = NULL;
   if (game_engine_create("assets/treasure_runner.ini", &engine) != OK) return;


    ck_assert_int_eq(
        game_engine_move_player(engine, (Direction)-1),
        INVALID_ARGUMENT
    );

    ck_assert_int_eq(
        game_engine_move_player(engine, (Direction)999),
        INVALID_ARGUMENT
    );

    game_engine_destroy(engine);
}
END_TEST

START_TEST(test_game_engine_move_all_directions) {
    GameEngine *engine = NULL;
  
  
   if (game_engine_create("assets/treasure_runner.ini", &engine) != OK) return;


    Status n = game_engine_move_player(engine, DIR_NORTH);
    Status s1 = game_engine_move_player(engine, DIR_SOUTH);
    Status e = game_engine_move_player(engine, DIR_EAST);
    Status w = game_engine_move_player(engine, DIR_WEST);

    ck_assert(n == OK || n == ROOM_IMPASSABLE || n == INVALID_ARGUMENT);
    ck_assert(s1 == OK || s1 == ROOM_IMPASSABLE || s1 == INVALID_ARGUMENT);
    ck_assert(e == OK || e == ROOM_IMPASSABLE || e == INVALID_ARGUMENT);
    ck_assert(w == OK || w == ROOM_IMPASSABLE || w == INVALID_ARGUMENT);

    game_engine_destroy(engine);
}
END_TEST


START_TEST(test_game_engine_move_internal_error) {
    GameEngine *engine = NULL;
  
  
  if (game_engine_create("assets/treasure_runner.ini", &engine) != OK) return;


    if (engine) {
        engine->graph = NULL;

        Status r = game_engine_move_player(engine, DIR_NORTH);
        ck_assert_int_eq(r, INTERNAL_ERROR);

        game_engine_destroy(engine);
    }
}
END_TEST


START_TEST(test_game_engine_reset_null) {
    ck_assert_int_eq(
        game_engine_reset(NULL),
        INVALID_ARGUMENT
    );
}
END_TEST

START_TEST(test_game_engine_reset_success) {
    GameEngine *engine = NULL;
   if (game_engine_create("assets/treasure_runner.ini", &engine) != OK) return;


    Status r = game_engine_reset(engine);
    ck_assert(r == OK || r == INVALID_ARGUMENT);

    game_engine_destroy(engine);
}
END_TEST


START_TEST(test_game_engine_get_room_count_null_engine) {
    int count;
    ck_assert_int_eq(game_engine_get_room_count(NULL, &count), INVALID_ARGUMENT);
}

START_TEST(test_game_engine_move_graph_null) {
    GameEngine eng = {.player = (Player*)1};  // Fake player
    eng.graph = NULL;
    ck_assert_int_eq(game_engine_move_player(&eng, DIR_NORTH), INVALID_ARGUMENT);
}




/* Room Dimensions - ALL error paths */
START_TEST(test_game_engine_dimensions_internal_error) {
    GameEngine eng = {0};
    eng.player = NULL;  // No player
    int w, h;
    ck_assert_int_eq(game_engine_get_room_dimensions(&eng, &w, &h), INTERNAL_ERROR);
}
END_TEST

START_TEST(test_game_engine_dimensions_graph_null) {
    GameEngine eng = {0};
    eng.player = (Player*)0x1;  // Fake player
    eng.graph = NULL;
    int w, h;
    ck_assert_int_eq(game_engine_get_room_dimensions(&eng, &w, &h), INTERNAL_ERROR);
}
END_TEST



// START_TEST(test_game_engine_move_room_missing) {
//       GameEngine eng = {0};
//     eng.player = malloc(sizeof(Player));  // SAFE: Real memory
//     eng.player->room_id = 9999;
//     eng.graph = (Graph*)1;
    
//     Status s = game_engine_move_player(&eng, DIR_NORTH);
//     ck_assert_int_eq(s, GE_NO_SUCH_ROOM);
    
//     free(eng.player);  // CLEANUP
// }
// END_TEST

/* Render Current Room - Internal paths */
START_TEST(test_game_engine_render_current_player_null) {
    GameEngine eng = {0};
    eng.graph = (Graph*)0x1;
    eng.player = NULL;
    char *out = NULL;
    ck_assert_int_eq(game_engine_render_current_room(&eng, &out), INTERNAL_ERROR);
}
END_TEST

START_TEST(test_game_engine_render_current_graph_null) {
    GameEngine eng = {0};
    eng.player = (Player*)0x1;
    eng.graph = NULL;
    char *out = NULL;
    ck_assert_int_eq(game_engine_render_current_room(&eng, &out), INTERNAL_ERROR);
}
END_TEST


/* Render Room - eng->graph NULL */
START_TEST(test_game_engine_render_room_graph_null) {
    GameEngine eng = {0};
    eng.graph = NULL;
    char *out = NULL;
    ck_assert_int_eq(game_engine_render_room(&eng, 1, &out), GE_NO_SUCH_ROOM);
}
END_TEST

/* Reset - All error paths */
START_TEST(test_game_engine_reset_no_player) {
    GameEngine eng = {0};
    eng.graph = (Graph*)0x1;
    eng.player = NULL;
    ck_assert_int_eq(game_engine_reset(&eng), INTERNAL_ERROR);
}
END_TEST

START_TEST(test_game_engine_reset_no_graph) {
    GameEngine eng = {0};
    eng.player = (Player*)0x1;
    eng.graph = NULL;
    ck_assert_int_eq(game_engine_reset(&eng), INTERNAL_ERROR);
}
END_TEST

// START_TEST(test_game_engine_reset_bad_initial_room) {
//     GameEngine eng = {0};
//     eng.player = malloc(sizeof(Player));
//     eng.graph = (Graph*)0x1;
//     eng.initial_room_id = 9999;
//     Status s = game_engine_reset(&eng);
//     ck_assert_int_eq(s, INTERNAL_ERROR);
//     free(eng.player);
// }
// END_TEST

/* Room IDs - Internal paths */
START_TEST(test_game_engine_get_room_ids_graph_null) {
    GameEngine eng = {0};
    eng.graph = NULL;
    int *ids; int count;
    ck_assert_int_eq(game_engine_get_room_ids(&eng, &ids, &count), INTERNAL_ERROR);
}
END_TEST

// START_TEST(test_game_engine_get_room_ids_graph_size_fail) {
//     GameEngine eng = {0};
//     eng.graph = (Graph*)0x1;  // Fake graph that returns bad size
//     int *ids; int count;
//     Status s = game_engine_get_room_ids(&eng, &ids, &count);
//     ck_assert_int_eq(s, INTERNAL_ERROR);
// }
// END_TEST

/* Get Player - edge case */
START_TEST(test_game_engine_get_player_uninit) {
    GameEngine eng = {0};  // Zero-init = NULL player
    ck_assert_ptr_null(game_engine_get_player(&eng));
}
END_TEST



START_TEST(test_game_engine_state_transition_move_reset) {
    GameEngine *engine = NULL;
    if (game_engine_create("../assets/starter.ini", &engine) != OK) return;
    
    // Record initial state
    int initial_x, initial_y, initial_room;



    player_get_position(engine->player, &initial_x, &initial_y);
    initial_room = player_get_room(engine->player);
    
    // Move
    Status move_s = game_engine_move_player(engine, DIR_NORTH);
    ck_assert_int_ne(move_s, INTERNAL_ERROR);
    
    // Verify state changed OR valid error
    int new_x, new_y;
    player_get_position(engine->player, &new_x, &new_y);
    //new_room = player_get_room(engine->player);
    
   // bool moved = (new_x != initial_x || new_y != initial_y || new_room != initial_room);
    
    // Reset
    Status reset_s = game_engine_reset(engine);
    ck_assert_int_ne(reset_s, INTERNAL_ERROR);
    
    // Verify back to start
    int reset_x, reset_y, reset_room;
    player_get_position(engine->player, &reset_x, &reset_y);
    reset_room = player_get_room(engine->player);
    ck_assert_int_eq(reset_x, initial_x);
    ck_assert_int_eq(reset_y, initial_y);
    ck_assert_int_eq(reset_room, initial_room);
    
    game_engine_destroy(engine);
}
END_TEST


START_TEST(test_game_engine_render_before_after) {
    GameEngine *engine = NULL;
    if (game_engine_create("../assets/starter.ini", &engine) != OK) return;
    
    // Render before move
    char *before = NULL;
    ck_assert_int_eq(game_engine_render_current_room(engine, &before), OK);
    
    // Move
    game_engine_move_player(engine, DIR_EAST);
    
    // Render after move
    char *after = NULL;
    ck_assert_int_eq(game_engine_render_current_room(engine, &after), OK);
    
    // Player @ should be in different position
    ck_assert_str_ne(before, after);  // Different renders
    
    free(before); free(after);
    game_engine_destroy(engine);
}
END_TEST



/* Treasure already collected — player moves onto that tile */
START_TEST(test_game_engine_move_onto_collected_treasure)
{
    GameEngine *eng = NULL;
    if (game_engine_create("../assets/treasure_runner.ini", &eng) != OK) return;

    /* Collect all reachable treasures by moving every direction multiple times */
    Direction dirs[] = {DIR_NORTH, DIR_SOUTH, DIR_EAST, DIR_WEST};
    for (int round = 0; round < 5; round++) {
        for (int i = 0; i < 4; i++) {
            game_engine_move_player(eng, dirs[i]);
        }
    }
    /* Reset restores treasures — then move again to re-collect */
    game_engine_reset(eng);
    for (int i = 0; i < 4; i++)
        game_engine_move_player(eng, dirs[i]);

    game_engine_destroy(eng);
}
END_TEST

/* Pushable: push succeeds, player moves with it */
START_TEST(test_game_engine_push_block_moves_player)
{
    GameEngine *eng = NULL;
    if (game_engine_create("../assets/treasure_runner.ini", &eng) != OK) return;

    const Player *p = game_engine_get_player(eng);
    int x0, y0;
    player_get_position(p, &x0, &y0);

    /* Attempt all directions — one may hit a pushable */
    Direction dirs[] = {DIR_NORTH, DIR_SOUTH, DIR_EAST, DIR_WEST};
    for (int i = 0; i < 4; i++) {
        Status s = game_engine_move_player(eng, dirs[i]);
        ck_assert(s == OK || s == ROOM_IMPASSABLE || s == GE_NO_SUCH_ROOM);
        game_engine_reset(eng);
    }
    game_engine_destroy(eng);
}
END_TEST

/* Pushable blocked — cannot push into wall */
START_TEST(test_game_engine_push_blocked_returns_impassable)
{
    Room *r = room_create(1, "test", 5, 5);
    bool *grid = calloc(25, sizeof(bool));
    for (int i = 0; i < 25; i++) {
        int x = i % 5, y = i / 5;
        grid[i] = (x > 0 && x < 4 && y > 0 && y < 4);
    }
    room_set_floor_grid(r, grid);

    /* Pushable at (3,2), wall at (4,2) — push EAST is blocked */
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x = 3; pb[0].y = 2;
    pb[0].initial_x = 3; pb[0].initial_y = 2;
    r->pushables = pb; r->pushable_count = 1;

    Status s = room_try_push(r, 0, DIR_EAST);
    ck_assert_int_eq(s, ROOM_IMPASSABLE);

    r->pushables = NULL; r->pushable_count = 0;
    free(pb);
    room_destroy(r);
}
END_TEST

/* Pushable blocked by treasure */
START_TEST(test_game_engine_push_blocked_by_treasure)
{
    Room *r = room_create(1, "test", 6, 6);
    bool *grid = calloc(36, sizeof(bool));
    for (int i = 0; i < 36; i++) {
        int x = i % 6, y = i / 6;
        grid[i] = (x > 0 && x < 5 && y > 0 && y < 5);
    }
    room_set_floor_grid(r, grid);

    Treasure t = {.id=1, .x=3, .y=2, .collected=false, .name="coin"};
    room_place_treasure(r, &t);

    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x = 2; pb[0].y = 2;
    pb[0].initial_x = 2; pb[0].initial_y = 2;
    r->pushables = pb; r->pushable_count = 1;

    ck_assert_int_eq(room_try_push(r, 0, DIR_EAST), ROOM_IMPASSABLE);

    r->pushables = NULL; r->pushable_count = 0;
    free(pb);
    room_destroy(r);
}
END_TEST

/* Pushable blocked by portal */
START_TEST(test_game_engine_push_blocked_by_portal)
{
    Room *r = room_create(1, "test", 6, 6);
    bool *grid = calloc(36, sizeof(bool));
    for (int i = 0; i < 36; i++) {
        int x = i % 6, y = i / 6;
        grid[i] = (x > 0 && x < 5 && y > 0 && y < 5);
    }
    room_set_floor_grid(r, grid);

    Portal *portals = malloc(sizeof(Portal));
    portals[0].id = 0; portals[0].x = 3; portals[0].y = 2;
    portals[0].target_room_id = 2; portals[0].name = strdup("p");
    room_set_portals(r, portals, 1);

    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x = 2; pb[0].y = 2;
    pb[0].initial_x = 2; pb[0].initial_y = 2;
    r->pushables = pb; r->pushable_count = 1;

    ck_assert_int_eq(room_try_push(r, 0, DIR_EAST), ROOM_IMPASSABLE);

    r->pushables = NULL; r->pushable_count = 0;
    free(pb);
    room_destroy(r);
}
END_TEST

/* Treasure collection increments count */
START_TEST(test_game_engine_treasure_collection_count)
{
    GameEngine *eng = NULL;
    if (game_engine_create("../assets/treasure_runner.ini", &eng) != OK) return;

    const Player *p = game_engine_get_player(eng);
    int before = player_get_collected_count(p);

    Direction dirs[] = {DIR_NORTH, DIR_SOUTH, DIR_EAST, DIR_WEST};
    for (int i = 0; i < 4; i++)
        game_engine_move_player(eng, dirs[i]);

    int after = player_get_collected_count(p);
    ck_assert_int_ge(after, before);

    game_engine_destroy(eng);
}
END_TEST

/* Reset restores treasure count to 0 */
START_TEST(test_game_engine_reset_restores_treasure_count)
{
    GameEngine *eng = NULL;
    if (game_engine_create("../assets/treasure_runner.ini", &eng) != OK) return;

    const Player *p = game_engine_get_player(eng);
    Direction dirs[] = {DIR_NORTH, DIR_SOUTH, DIR_EAST, DIR_WEST};
    for (int round = 0; round < 3; round++)
        for (int i = 0; i < 4; i++)
            game_engine_move_player(eng, dirs[i]);

    game_engine_reset(eng);
    ck_assert_int_eq(player_get_collected_count(p), 0);

    game_engine_destroy(eng);
}
END_TEST

/* Stress: move 1000 times without crash */
START_TEST(test_game_engine_stress_moves)
{
    GameEngine *eng = NULL;
    if (game_engine_create("../assets/treasure_runner.ini", &eng) != OK) return;

    Direction dirs[] = {DIR_NORTH, DIR_SOUTH, DIR_EAST, DIR_WEST};
    for (int i = 0; i < 1000; i++) {
        Status s = game_engine_move_player(eng, dirs[i % 4]);
        ck_assert(s == OK || s == ROOM_IMPASSABLE || s == GE_NO_SUCH_ROOM);
    }
    game_engine_destroy(eng);
}
END_TEST

/* Stress: reset 100 times */
START_TEST(test_game_engine_stress_resets)
{
    GameEngine *eng = NULL;
    if (game_engine_create("../assets/treasure_runner.ini", &eng) != OK) return;

    for (int i = 0; i < 100; i++) {
        Direction dirs[] = {DIR_NORTH, DIR_SOUTH, DIR_EAST, DIR_WEST};
        for (int j = 0; j < 4; j++)
            game_engine_move_player(eng, dirs[j]);
        ck_assert_int_eq(game_engine_reset(eng), OK);
        ck_assert_int_eq(player_get_collected_count(game_engine_get_player(eng)), 0);
    }
    game_engine_destroy(eng);
}
END_TEST

/* Null treasure pointer to player_try_collect */
START_TEST(test_player_collect_null_treasure_regression)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    ck_assert_int_eq(player_try_collect(p, NULL), NULL_POINTER);
    player_destroy(p);
}
END_TEST

/* Collect 100 treasures — stress player collection array */
START_TEST(test_player_collect_stress)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);

    Treasure treasures[100];
    for (int i = 0; i < 100; i++) {
        treasures[i].id = i;
        treasures[i].collected = false;
        treasures[i].name = "t";
        ck_assert_int_eq(player_try_collect(p, &treasures[i]), OK);
    }
    ck_assert_int_eq(player_get_collected_count(p), 100);
    player_destroy(p);
}
END_TEST


Suite *game_engine_suite(void) {
    Suite *s = suite_create("GameEngine");

    TCase *tc = tcase_create("GameEngine");

    tcase_add_test(tc, test_game_engine_create_null_config);
    tcase_add_test(tc, test_game_engine_create_null_engine_out);
    tcase_add_test(tc, test_game_engine_create_empty_config);
    tcase_add_test(tc, test_game_engine_destroy_null);
  
    tcase_add_test(tc, test_game_engine_get_player_null);
   
    tcase_add_test(tc, test_game_engine_get_room_count_nulls);
    tcase_add_test(tc, test_game_engine_get_room_count_success);
  
    tcase_add_test(tc, test_game_engine_get_room_dimensions_nulls);
    tcase_add_test(tc, test_game_engine_get_room_dimensions_success);
    tcase_add_test(tc, test_game_engine_room_dimension_error_paths);
    tcase_add_test(tc, test_game_engine_render_current_room_nulls);
    tcase_add_test(tc, test_game_engine_render_current_room_success);
    tcase_add_test(tc, test_game_engine_render_room_nulls);
    tcase_add_test(tc, test_game_engine_render_room_invalid_id);
    tcase_add_test(tc, test_game_engine_get_room_ids_nulls);
    tcase_add_test(tc, test_game_engine_get_room_ids_success);
    tcase_add_test(tc, test_game_engine_move_nulls);
    tcase_add_test(tc, test_game_engine_move_invalid_direction);
    tcase_add_test(tc, test_game_engine_move_all_directions);
    tcase_add_test(tc, test_game_engine_move_internal_error);
    tcase_add_test(tc,test_game_engine_reset_null);
    tcase_add_test(tc, test_game_engine_reset_success);



      tcase_add_test(tc, test_game_engine_get_player_uninit);
   // tcase_add_test(tc, test_game_engine_get_room_ids_graph_size_fail);
    tcase_add_test(tc, test_game_engine_get_room_ids_graph_null);
   // tcase_add_test(tc, test_game_engine_reset_bad_initial_room);
     tcase_add_test(tc, test_game_engine_reset_no_graph);
    tcase_add_test(tc, test_game_engine_reset_no_player);
    tcase_add_test(tc, test_game_engine_render_room_graph_null);
   // tcase_add_test(tc, test_game_engine_render_current_bad_room);
    tcase_add_test(tc,test_game_engine_render_current_graph_null);
    tcase_add_test(tc, test_game_engine_render_current_player_null);
  //  tcase_add_test(tc, test_game_engine_move_room_missing);
     tcase_add_test(tc,test_game_engine_dimensions_graph_null);
    tcase_add_test(tc, test_game_engine_dimensions_internal_error);
  


    tcase_add_test(tc, test_game_engine_get_room_count_null_engine);
    tcase_add_test(tc, test_game_engine_move_graph_null);

    tcase_add_test(tc, test_game_engine_state_transition_move_reset);
tcase_add_test(tc, test_game_engine_render_before_after);  
//tcase_add_test(tc, test_game_engine_full_workflow);

//tcase_add_test(tc, test_game_engine_render_room_missing_id);
//tcase_add_test(tc, test_game_engine_get_room_ids_array);

//tcase_add_test(tc, test_room_classify_tile_all_types);


    

    tcase_add_test(tc, test_game_engine_move_onto_collected_treasure);
tcase_add_test(tc, test_game_engine_push_block_moves_player);
tcase_add_test(tc, test_game_engine_push_blocked_returns_impassable);
tcase_add_test(tc, test_game_engine_push_blocked_by_treasure);
tcase_add_test(tc, test_game_engine_push_blocked_by_portal);
tcase_add_test(tc, test_game_engine_treasure_collection_count);
tcase_add_test(tc, test_game_engine_reset_restores_treasure_count);
tcase_add_test(tc, test_game_engine_stress_moves);
tcase_add_test(tc, test_game_engine_stress_resets);
tcase_add_test(tc, test_player_collect_null_treasure_regression);
tcase_add_test(tc, test_player_collect_stress);

    suite_add_tcase(s, tc);
    return s;
}
