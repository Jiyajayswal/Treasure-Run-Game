#include <check.h>
#include <stdlib.h>
#include "player.h"
#include <limits.h>


static Player *player = NULL;

static void setup_player(void) {
    Status s = player_create(1, 10, 20, &player);
    ck_assert_int_eq(s, OK);
    ck_assert_ptr_nonnull(player);
}

static void teardown_player(void) {
    player_destroy(player);
    player = NULL;
}


START_TEST(test_player_create_normal) {
    ck_assert_int_eq(player->room_id, 1);
    ck_assert_int_eq(player->x, 10);
    ck_assert_int_eq(player->y, 20);
}
END_TEST

START_TEST(test_player_create_null_out) {
    Status s = player_create(5, 0, 0, NULL);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_create_negative_coords) {
    Player *p = NULL;
    Status s = player_create(7, -5, 999, &p);
    ck_assert_int_eq(s, OK);
    ck_assert_ptr_nonnull(p);
    ck_assert_int_eq(p->x, -5);
    ck_assert_int_eq(p->y, 999);
    player_destroy(p);
}
END_TEST

START_TEST(test_player_destroy_null_safe) {
    player_destroy(NULL);  // must not crash
}
END_TEST


START_TEST(test_player_get_room_normal) {
    ck_assert_int_eq(player_get_room(player), 1);
}
END_TEST

START_TEST(test_player_get_room_null) {
    ck_assert_int_eq(player_get_room(NULL), -1);
}
END_TEST

START_TEST(test_player_get_position_normal) {
    int x = 0, y = 0;
    Status s = player_get_position(player, &x, &y);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(x, 10);
    ck_assert_int_eq(y, 20);
}
END_TEST

START_TEST(test_player_get_position_null_player) {
    int x = 0, y = 0;
    Status s = player_get_position(NULL, &x, &y);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_get_position_null_out) {
    int dummy = 0;
    Status s1 = player_get_position(player, NULL, &dummy);
    Status s2 = player_get_position(player, &dummy, NULL);
    ck_assert_int_eq(s1, INVALID_ARGUMENT);
    ck_assert_int_eq(s2, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_set_position_normal) {
    Status s = player_set_position(player, 55, -77);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(player->x, 55);
    ck_assert_int_eq(player->y, -77);
}
END_TEST

START_TEST(test_player_set_position_null) {
    Status s = player_set_position(NULL, 100, 200);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_move_to_room_normal) {
    Status s = player_move_to_room(player, 42);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(player_get_room(player), 42);
    // position should remain unchanged
    int x = 0, y = 0;
    player_get_position(player, &x, &y);
    ck_assert_int_eq(x, 10);
    ck_assert_int_eq(y, 20);
}
END_TEST

START_TEST(test_player_move_to_room_null) {
    Status s = player_move_to_room(NULL, 999);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_player_move_to_same_room) {
    int original_room = player_get_room(player);
    Status s = player_move_to_room(player, original_room);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(player_get_room(player), original_room);
}
END_TEST

/* ============================================================
 * Test Cases - Reset
 * ============================================================ */

START_TEST(test_player_reset_to_start_normal) {
    player_set_position(player, 999, 888);
    player_move_to_room(player, 500);

    Status s = player_reset_to_start(player, 7, 3, 4);
    ck_assert_int_eq(s, OK);

    ck_assert_int_eq(player->room_id, 7);
    ck_assert_int_eq(player->x, 3);
    ck_assert_int_eq(player->y, 4);
}
END_TEST

START_TEST(test_player_reset_to_start_null) {
    Status s = player_reset_to_start(NULL, 10, 20, 30);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_reset_after_multiple_changes) {
    player_move_to_room(player, 100);
    player_set_position(player, -1, -1);
    player_move_to_room(player, 200);
    player_set_position(player, 500, 600);

    Status s = player_reset_to_start(player, 1, 10, 20);
    ck_assert_int_eq(s, OK);

    ck_assert_int_eq(player->room_id, 1);
    ck_assert_int_eq(player->x, 10);
    ck_assert_int_eq(player->y, 20);
}
END_TEST


/* 1. Extreme coordinate values (INT_MIN/INT_MAX) */
START_TEST(test_player_extreme_coordinates) {
    Player *p = NULL;
    Status s1 = player_create(1, INT_MIN, INT_MIN, &p);
    Status s2 = player_create(1, INT_MAX, INT_MAX, &p);
    ck_assert_int_eq(s1, OK);
    ck_assert_int_eq(s2, OK);
    player_destroy(p);
}
END_TEST

/* 2. player_reset_to_start with extreme values */
START_TEST(test_player_reset_extreme_coords) {
    player_set_position(player, INT_MAX, INT_MAX);
    Status s = player_reset_to_start(player, 99, INT_MIN, INT_MAX);
    ck_assert_int_eq(s, OK);
    ck_assert_int_eq(player->x, INT_MIN);
    ck_assert_int_eq(player->y, INT_MAX);
}
END_TEST


/* Duplicate ID rejected */
START_TEST(test_player_collect_duplicate_id)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);

    Treasure t1 = {.id=5, .collected=false, .name="gold"};
    ck_assert_int_eq(player_try_collect(p, &t1), OK);
    ck_assert_int_eq(player_get_collected_count(p), 1);

    /* Same ID again — should be rejected */
    Treasure t2 = {.id=5, .collected=false, .name="gold2"};
    Status s = player_try_collect(p, &t2);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
    ck_assert_int_eq(player_get_collected_count(p), 1);

    player_destroy(p);
}
END_TEST

/* has_collected with negative id returns false */
START_TEST(test_player_has_collected_negative_id)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    ck_assert(!player_has_collected_treasure(p, -1));
    ck_assert(!player_has_collected_treasure(p, -999));
    player_destroy(p);
}
END_TEST

/* get_collected_treasures with null count_out */
START_TEST(test_player_get_collected_treasures_null_count)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);
    const Treasure * const *arr = player_get_collected_treasures(p, NULL);
    ck_assert_ptr_null(arr);
    player_destroy(p);
}
END_TEST

/* collect then verify has_collected returns true for each */
START_TEST(test_player_has_collected_after_collect)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);

    Treasure t1 = {.id=10, .collected=false, .name="a"};
    Treasure t2 = {.id=20, .collected=false, .name="b"};
    Treasure t3 = {.id=30, .collected=false, .name="c"};

    player_try_collect(p, &t1);
    player_try_collect(p, &t2);
    player_try_collect(p, &t3);

    ck_assert(player_has_collected_treasure(p, 10));
    ck_assert(player_has_collected_treasure(p, 20));
    ck_assert(player_has_collected_treasure(p, 30));
    ck_assert(!player_has_collected_treasure(p, 99));

    player_destroy(p);
}
END_TEST

/* get_collected_treasures returns correct pointers */
START_TEST(test_player_get_collected_treasures_contents)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);

    Treasure t1 = {.id=1, .collected=false, .name="x"};
    Treasure t2 = {.id=2, .collected=false, .name="y"};
    player_try_collect(p, &t1);
    player_try_collect(p, &t2);

    int count = 0;
    const Treasure * const *arr = player_get_collected_treasures(p, &count);
    ck_assert_int_eq(count, 2);
    ck_assert_ptr_nonnull(arr);
    ck_assert_int_eq(arr[0]->id, 1);
    ck_assert_int_eq(arr[1]->id, 2);

    player_destroy(p);
}
END_TEST

/* reset clears collected array, then can collect again */
START_TEST(test_player_reset_then_recollect)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);

    Treasure t = {.id=7, .collected=false, .name="gem"};
    player_try_collect(p, &t);
    ck_assert_int_eq(player_get_collected_count(p), 1);

    player_reset_to_start(p, 0, 1, 1);
    ck_assert_int_eq(player_get_collected_count(p), 0);
    ck_assert(!player_has_collected_treasure(p, 7));

    /* Can collect same treasure again after reset */
    t.collected = false;
    player_try_collect(p, &t);
    ck_assert_int_eq(player_get_collected_count(p), 1);

    player_destroy(p);
}
END_TEST

/* stress: collect 500, reset, collect 500 again */
START_TEST(test_player_collect_reset_stress)
{
    Player *p = NULL;
    player_create(0, 1, 1, &p);

    Treasure treasures[500];
    for (int i = 0; i < 500; i++) {
        treasures[i].id = i;
        treasures[i].collected = false;
        treasures[i].name = "t";
        ck_assert_int_eq(player_try_collect(p, &treasures[i]), OK);
    }
    ck_assert_int_eq(player_get_collected_count(p), 500);

    player_reset_to_start(p, 0, 0, 0);
    ck_assert_int_eq(player_get_collected_count(p), 0);

    /* Recollect after reset */
    for (int i = 0; i < 500; i++) {
        treasures[i].collected = false;
        ck_assert_int_eq(player_try_collect(p, &treasures[i]), OK);
    }
    ck_assert_int_eq(player_get_collected_count(p), 500);

    player_destroy(p);
}
END_TEST


/* ============================================================
 * Suite & Runner
 * ============================================================ */

Suite *player_suite(void) {
    Suite *s = suite_create("PlayerModule");

    TCase *tc_creation = tcase_create("CreationAndDestroy");
    tcase_add_checked_fixture(tc_creation, setup_player, teardown_player);
    tcase_add_test(tc_creation, test_player_create_normal);
    tcase_add_test(tc_creation, test_player_create_null_out);
    tcase_add_test(tc_creation, test_player_create_negative_coords);
    tcase_add_test(tc_creation, test_player_destroy_null_safe);

    TCase *tc_getters = tcase_create("Getters");
    tcase_add_checked_fixture(tc_getters, setup_player, teardown_player);
    tcase_add_test(tc_getters, test_player_get_room_normal);
    tcase_add_test(tc_getters, test_player_get_room_null);
    tcase_add_test(tc_getters, test_player_get_position_normal);
    tcase_add_test(tc_getters, test_player_get_position_null_player);
    tcase_add_test(tc_getters, test_player_get_position_null_out);

    TCase *tc_setters = tcase_create("SettersAndMovement");
    tcase_add_checked_fixture(tc_setters, setup_player, teardown_player);
    tcase_add_test(tc_setters, test_player_set_position_normal);
    tcase_add_test(tc_setters, test_player_set_position_null);
    tcase_add_test(tc_setters, test_player_move_to_room_normal);
    tcase_add_test(tc_setters, test_player_move_to_room_null);
    tcase_add_test(tc_setters, test_player_move_to_same_room);

    TCase *tc_reset = tcase_create("Reset");
    tcase_add_checked_fixture(tc_reset, setup_player, teardown_player);
    tcase_add_test(tc_reset, test_player_reset_to_start_normal);
    tcase_add_test(tc_reset, test_player_reset_to_start_null);
    tcase_add_test(tc_reset, test_reset_after_multiple_changes);

    tcase_add_test(tc_reset, test_player_extreme_coordinates);
    tcase_add_test(tc_reset, test_player_reset_extreme_coords);

    
    TCase *tc_treasure = tcase_create("TreasureCollection");
tcase_add_test(tc_treasure, test_player_collect_duplicate_id);
tcase_add_test(tc_treasure, test_player_has_collected_negative_id);
tcase_add_test(tc_treasure, test_player_get_collected_treasures_null_count);
tcase_add_test(tc_treasure, test_player_has_collected_after_collect);
tcase_add_test(tc_treasure, test_player_get_collected_treasures_contents);
tcase_add_test(tc_treasure, test_player_reset_then_recollect);
tcase_add_test(tc_treasure, test_player_collect_reset_stress);


suite_add_tcase(s, tc_treasure);

    suite_add_tcase(s, tc_creation);
    suite_add_tcase(s, tc_getters);
    suite_add_tcase(s, tc_setters);
    suite_add_tcase(s, tc_reset);



    return s;
}

