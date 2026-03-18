#include <check.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "player.h"
#include "room.h"
#include "game_engine.h"
#include "world_loader.h"
#include "graph.h"
#include "types.h"

#define TEST_CONFIG     "../assets/example_integration.ini"
#define STARTER_CONFIG  "../assets/starter.ini"
#define TREASURE_CONFIG "../assets/treasure_runner.ini"

static GameEngine *try_create_engine(void)
{
    GameEngine *eng = NULL;
    if (game_engine_create(TEST_CONFIG,     &eng) == OK) return eng;
    if (game_engine_create(STARTER_CONFIG,  &eng) == OK) return eng;
    if (game_engine_create(TREASURE_CONFIG, &eng) == OK) return eng;
    return NULL;
}



START_TEST(test_world_loader_null_config)
{
    Graph *g = NULL; Room *r = NULL; int n = 0; Charset cs;
    Status s = loader_load_world(NULL, &g, &r, &n, &cs);
    ck_assert_int_ne(s, OK);
}
END_TEST

START_TEST(test_world_loader_bad_config)
{
    Graph *g = NULL; Room *r = NULL; int n = 0; Charset cs;
    Status s = loader_load_world("/no/such/file.ini", &g, &r, &n, &cs);
    ck_assert_int_ne(s, OK);
}
END_TEST







START_TEST(test_world_loader_charset_populated)
{
    Graph *g = NULL; Room *r = NULL; int n = 0; Charset cs;
    memset(&cs, 0, sizeof(cs));
    Status s = loader_load_world(TREASURE_CONFIG, &g, &r, &n, &cs);
    if (s != OK) return;
    ck_assert(cs.wall != 0 || cs.floor != 0 || cs.player != 0);
    graph_destroy(g);
}
END_TEST


START_TEST(test_room_set_portals_zero_count)
{
    Room *r = room_create(1, NULL, 6, 6);
    Status s = room_set_portals(r, NULL, 0);
    ck_assert_int_eq(s, OK);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_set_portals_count_nonzero_null_portals)
{
    Room *r = room_create(1, NULL, 6, 6);
    Status s = room_set_portals(r, NULL, 3);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_set_floor_grid_null_grid)
{
    Room *r = room_create(1, NULL, 4, 4);
    Status s = room_set_floor_grid(r, NULL);
    ck_assert_int_eq(s, OK);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_set_floor_grid_null_room)
{
    ck_assert_int_eq(room_set_floor_grid(NULL, NULL), INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_room_render_no_floor_grid)
{
    Room *r = room_create(1, NULL, 5, 5);
    Charset cs = {.wall='#', .floor='.', .player='@',
                  .pushable='O', .treasure='*', .portal='P'};
    char buf[5 * 5];
    Status s = room_render(r, &cs, buf, 5, 5);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(buf[0], '#');
    ck_assert_int_eq(buf[1 * 5 + 1], '.');
    room_destroy(r);
}
END_TEST

START_TEST(test_room_classify_tile_portal)
{
    Room *r = room_create(1, NULL, 8, 8);
    Portal *portals = malloc(sizeof(Portal));
    portals[0].id = 0; portals[0].x = 3; portals[0].y = 3;
    portals[0].target_room_id = 2; portals[0].name = strdup("p");
    room_set_portals(r, portals, 1);

    int out_id = -1;
    ck_assert_int_eq(room_classify_tile(r, 3, 3, &out_id), ROOM_TILE_PORTAL);
    ck_assert_int_eq(out_id, 2);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_get_id_valid)
{
    Room *r = room_create(42, NULL, 5, 5);
    ck_assert_int_eq(room_get_id(r), 42);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_get_id_null)
{
    ck_assert_int_eq(room_get_id(NULL), -1);
}
END_TEST

/* ================================================================
 * GameEngine - additional branch coverage
 * ================================================================ */

START_TEST(test_game_engine_render_room_valid)
{
    GameEngine *eng = try_create_engine();
    if (!eng) return;

    int *ids = NULL; int count = 0;
    game_engine_get_room_ids(eng, &ids, &count);
    ck_assert_int_gt(count, 0);

    char *str = NULL;
    Status s = game_engine_render_room(eng, ids[0], &str);
    ck_assert_int_eq(s, OK);
    ck_assert_ptr_nonnull(str);
    ck_assert_int_gt((int)strlen(str), 0);
    free(str);
    free(ids);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_game_engine_render_room_bad_id)
{
    GameEngine *eng = try_create_engine();
    if (!eng) return;
    char *str = NULL;
    Status s = game_engine_render_room(eng, 99999, &str);
    ck_assert_int_ne(s, OK);
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_game_engine_render_room_null_eng)
{
    char *str = NULL;
    ck_assert_int_eq(game_engine_render_room(NULL, 0, &str), INVALID_ARGUMENT);
}
END_TEST



START_TEST(test_game_engine_player_position_in_bounds_after_move)
{
    GameEngine *eng = try_create_engine();
    if (!eng) return;

    int w = 0, h = 0;
    game_engine_get_room_dimensions(eng, &w, &h);

    Direction dirs[] = {DIR_NORTH, DIR_SOUTH, DIR_EAST, DIR_WEST};
    for (int i = 0; i < 4; i++) {
        game_engine_move_player(eng, dirs[i]);
        const Player *p = game_engine_get_player(eng);
        int x, y;
        player_get_position(p, &x, &y);
        ck_assert_int_ge(x, 0); ck_assert_int_lt(x, w);
        ck_assert_int_ge(y, 0); ck_assert_int_lt(y, h);
        game_engine_reset(eng);
    }
    game_engine_destroy(eng);
}
END_TEST

START_TEST(test_game_engine_free_string)
{
    char *s = malloc(10);
    game_engine_free_string(s);
    game_engine_free_string(NULL);
}
END_TEST





Suite *Extra_suite(void)
{
    Suite *s = suite_create("extraModule");
    TCase *tc = tcase_create("Extra");



   
   
    
    

    tcase_add_test(tc, test_world_loader_null_config);
    tcase_add_test(tc, test_world_loader_bad_config);
    

    tcase_add_test(tc, test_world_loader_charset_populated);

    tcase_add_test(tc, test_room_set_portals_zero_count);
    tcase_add_test(tc, test_room_set_portals_count_nonzero_null_portals);
    tcase_add_test(tc, test_room_set_floor_grid_null_grid);
    tcase_add_test(tc, test_room_set_floor_grid_null_room);
    tcase_add_test(tc, test_room_render_no_floor_grid);
    tcase_add_test(tc, test_room_classify_tile_portal);
    tcase_add_test(tc, test_room_get_id_valid);
    tcase_add_test(tc, test_room_get_id_null);

    tcase_add_test(tc, test_game_engine_render_room_valid);
    tcase_add_test(tc, test_game_engine_render_room_bad_id);
    tcase_add_test(tc, test_game_engine_render_room_null_eng);
  
    
    tcase_add_test(tc, test_game_engine_player_position_in_bounds_after_move);
    tcase_add_test(tc, test_game_engine_free_string);

    suite_add_tcase(s, tc);
    return s;
}