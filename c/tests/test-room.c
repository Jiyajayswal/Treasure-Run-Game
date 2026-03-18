#include <check.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <limits.h>
#include "room.h"
#include "types.h"


START_TEST(test_room_create_basic) {
    Room *r = room_create(1, "Test", 3, 3);
    ck_assert_ptr_nonnull(r);
    
    ck_assert_int_ne(room_get_width(r), 0);
    
    ck_assert_int_ne(room_get_height(r), 0);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_create_null_name) {
   
    Room *r = room_create(2, NULL, 4, 4);
   
    ck_assert_ptr_nonnull(r);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_create_zero_size) {
    Room *r =room_create(3, "Zero", 0, 0);
    ck_assert_ptr_nonnull(r);
    ck_assert_int_eq(room_get_width(r), 1);
    ck_assert_int_eq(room_get_height(r), 1);
    room_destroy(r);
}
END_TEST

START_TEST(test_room_create_negative_size) {
    Room *r = room_create(4, "Negative", -1, 10);
    ck_assert_ptr_nonnull(r);
    room_destroy(r);
}
END_TEST


START_TEST(test_room_destroy_null) {
    room_destroy(NULL);  /* Must be NULL-safe */
}
END_TEST




START_TEST(test_room_set_floor_grid_null_room) {
    Status s = room_set_floor_grid(NULL, NULL);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_room_set_portals_null_room) {
    Status s = room_set_portals(NULL, NULL, 0);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

START_TEST(test_room_set_treasures_null_room) {
    Status s = room_set_treasures(NULL, NULL, 0);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST




/* Test 1: SUCCESSFUL room_create + basic queries */
START_TEST(test_room_create_happy_path) {
    Room *r = room_create(1, "Test", 5, 5);
    ck_assert_ptr_nonnull(r);
    ck_assert_int_eq(room_get_width(r), 5);    // ← COVERS get_width()
    ck_assert_int_eq(room_get_height(r), 5);   // ← COVERS get_height()
    room_destroy(r);
}
END_TEST

/* Test 2: SUCCESSFUL floor_grid */
START_TEST(test_room_set_floor_grid_null_success) {
    Room *r = room_create(1, "Test", 3, 3);
    Status s = room_set_floor_grid(r, NULL);  // NULL = no free()
    ck_assert_int_eq(s, OK);  // +8% coverage!
    room_destroy(r);
}
END_TEST

START_TEST(test_room_set_floor_grid_dynamic) {
    Room *r = room_create(1, "Test", 3, 3);
    bool *grid = calloc(9, sizeof(bool));     // Heap memory ✓
    Status s = room_set_floor_grid(r, grid);  // room TAKES OWNERSHIP
    ck_assert_int_eq(s, OK);
    room_destroy(r);  // Frees grid automatically
}
END_TEST







/* +8% - ALL room_set_* NULL=OK success paths */
START_TEST(test_room_setters_null_success) {
    Room *r = room_create(1, "Test", 3, 3);
    ck_assert_ptr_nonnull(r);
    ck_assert_int_eq(room_set_floor_grid(r, NULL), OK);
    ck_assert_int_eq(room_set_portals(r, NULL, 0), OK);
    ck_assert_int_eq(room_set_treasures(r, NULL, 0), OK);
    room_destroy(r);
}
END_TEST

/* +6% - room_is_walkable FLOOR success */
START_TEST(test_room_is_walkable_floor_success) {
    Room *r = room_create(1, "Test", 3, 3);
    room_set_floor_grid(r, NULL);  // All floors
    ck_assert_int_eq(room_is_walkable(r, 1, 1), 1);
    room_destroy(r);
}
END_TEST



/* +4% - room_classify_tile FLOOR */
START_TEST(test_room_classify_tile_floor) {
    Room *r = room_create(1, "Test", 3, 3);
    room_set_floor_grid(r, NULL);
    int id;
    ck_assert_int_eq(room_classify_tile(r, 1, 1, &id), ROOM_TILE_FLOOR);
    room_destroy(r);
}
END_TEST

/* +3% - room_render success */
START_TEST(test_room_render_basic) {
    Room *r = room_create(1, "Test", 2, 2);
    room_set_floor_grid(r, NULL);
    Charset charset = {'#', '.', '@', '$', 'X', 'P', 'S', 'S'};
    char buffer[4] = {0};
    ck_assert_int_eq(room_render(r, &charset, buffer, 2, 2), OK);
    room_destroy(r);
}
END_TEST




START_TEST(test_room_create_clamps_dimensions) {
    Room *r = room_create(1, "Clamp", 0, -5);
    ck_assert_ptr_nonnull(r);

    ck_assert_int_eq(room_get_width(r), 1);
    ck_assert_int_eq(room_get_height(r), 1);

    room_destroy(r);
}
END_TEST


START_TEST(test_room_create_negative_clamps_to_min) {
    Room *r = room_create(4, "Negative", -5, -10);
    ck_assert_ptr_nonnull(r);
    ck_assert_int_eq(room_get_width(r), 1);
    ck_assert_int_eq(room_get_height(r), 1);
    room_destroy(r);
}
END_TEST





// NEW TEST CASES TO INCREASE COVERAGE

START_TEST(test_room_create_max_size) {
    Room *r = room_create(9999, "MaxRoom", 100, 100); // Example max size
    ck_assert_ptr_nonnull(r);
    ck_assert_int_eq(room_get_width(r), 100);
    ck_assert_int_eq(room_get_height(r), 100);
    room_destroy(r);
}
END_TEST


START_TEST(test_room_create_min_size) {
    Room *r = room_create(10, "MinRoom", 0, -5);
    ck_assert_ptr_nonnull(r);
    ck_assert_int_eq(room_get_width(r), 1);
    ck_assert_int_eq(room_get_height(r), 1);
    room_destroy(r);
}
END_TEST


START_TEST(test_room_place_treasure_bounds) {
    Room *r = room_create(11, "BoundsRoom", 3, 3);
    // Treasure t1 = {1, NULL, 1, 0, 0, 0, 0, false}; // top-left
    // Treasure t2 = {2, NULL, 1, 0, 0, 2, 2, false}; // bottom-right
    Treasure t2 = {
    .id = 2,
    .name = NULL,
    .starting_room_id = 11,
    .initial_x = 2,   // top-left corner of the room grid
    .initial_y = 2,
    .x = 2,
    .y = 2,
    .collected = false
};
Treasure t1 = {
    .id = 1,
    .name = NULL,
    .starting_room_id = 11,
    .initial_x = 0,
    .initial_y = 0,
    .x = 0,
    .y = 0,
    .collected = false
};

    ck_assert_int_eq(room_place_treasure(r, &t1), OK);
    ck_assert_int_eq(room_place_treasure(r, &t2), OK);
    ck_assert_int_eq(room_get_treasure_at(r, 0, 0), 1);
    ck_assert_int_eq(room_get_treasure_at(r, 2, 2), 2);
    room_destroy(r);
}
END_TEST


START_TEST(test_room_place_treasure_out_of_bounds) {
    Room *r = room_create(12, "OOBRoom", 3, 3);
    Treasure t = {1, NULL, 1, 0, 0, 3, 3, false}; // outside
    Status s = room_place_treasure(r, &t);
    ck_assert_int_ne(s, OK);
    room_destroy(r);
}
END_TEST



START_TEST(test_room_portals_edges) {
    Room *r = room_create(14, "PortalEdge", 3, 3);
    
    // Heap-allocated array
    Portal *portals = malloc(sizeof(Portal));
    portals[0] = (Portal){
        .name = NULL,
        .target_room_id = 1,
        .x = 0,
        .y = 0
    };
    
    room_set_portals(r, portals, 1);
    ck_assert_int_eq(room_get_portal_destination(r, 0, 0), 1);
    
    room_destroy(r);  // Now safe - r->portals points to heap
    // Don't free(portals) - room_destroy already did
}
END_TEST



START_TEST(test_room_start_position_always_ok) {
    Room *r = room_create(15, "StartPosRoom", 3, 3);
    ck_assert_ptr_nonnull(r);
    
    int x, y;
    Status st = room_get_start_position(r, &x, &y);
    ck_assert_int_eq(st, OK);
    
    // For 3x3 room, center fallback should be (1,1)
    ck_assert_int_eq(x, 1);  // width/2 = 3/2 = 1
    ck_assert_int_eq(y, 1);  // height/2 = 3/2 = 1
    
    room_destroy(r);
}
END_TEST




START_TEST(test_room_classify_tile_walls_vs_floor) {
        Room *r = room_create(17, "TileClassRoom", 3, 3);

    bool *grid = calloc(9, sizeof(bool));
    grid[1*3 + 1] = true; // center walkable
    room_set_floor_grid(r, grid);

    int id;
    ck_assert_int_eq(room_classify_tile(r, 1, 1, &id), ROOM_TILE_FLOOR);
    ck_assert_int_eq(room_classify_tile(r, 0, 0, &id), ROOM_TILE_WALL);

    room_destroy(r);

}
END_TEST


START_TEST(test_room_destroy_multiple_rooms) {
    Room *r1 = room_create(18, "Room1", 2, 2);
    Room *r2 = room_create(19, "Room2", 3, 3);
    room_destroy(r1);
    room_destroy(r2);
}
END_TEST


START_TEST(test_room_set_floor_grid_null_and_dynamic) {
    Room *r = room_create(20, "FloorGridRoom", 2, 2);
    ck_assert_int_eq(room_set_floor_grid(r, NULL), OK);
    bool *grid = calloc(4, sizeof(bool));
    ck_assert_int_eq(room_set_floor_grid(r, grid), OK);
    room_destroy(r);
}
END_TEST


START_TEST(test_room_query_functions_null) {
    ck_assert_int_eq(room_get_width(NULL), 0);
    ck_assert_int_eq(room_get_height(NULL), 0);
    ck_assert_int_eq(room_is_walkable(NULL, 0, 0), 0);
    ck_assert_int_eq(room_get_treasure_at(NULL, 0, 0), -1);
    ck_assert_int_eq(room_get_portal_destination(NULL, 0, 0), -1);
}
END_TEST

START_TEST(test_room_integration_portal_treasure) {
    Room *r = room_create(21, "IntegrationRoom", 3, 3);
    
    Treasure t = {
        .id = 1, .name = NULL, .starting_room_id = 1,
        .initial_x = 1, .initial_y = 1, .x = 1, .y = 1, .collected = false
    };
    
    // Heap-allocated portal array
    Portal *portals = malloc(sizeof(Portal));
    portals[0] = (Portal){
        .id = 0, .name = NULL, .x = 2, .y = 2, .target_room_id = 5
    };

    ck_assert_int_eq(room_place_treasure(r, &t), OK);
    ck_assert_int_eq(room_set_portals(r, portals, 1), OK);
    ck_assert_int_eq(room_get_treasure_at(r, 1, 1), 1);
    ck_assert_int_eq(room_get_portal_destination(r, 2, 2), 5);

    room_destroy(r);  // Safe now
}
END_TEST


START_TEST(test_room_is_walkable_default_edges) {
    Room *r = room_create(99, "EdgeTest", 3, 3);
    
    // Default NULL grid: all edges should be walls
    ck_assert_int_eq(room_is_walkable(r, 0, 0), 0);  // top-left WALL
    ck_assert_int_eq(room_is_walkable(r, 2, 0), 0);  // top-right WALL
    ck_assert_int_eq(room_is_walkable(r, 0, 2), 0);  // bottom-left WALL
    ck_assert_int_eq(room_is_walkable(r, 2, 2), 0);  // bottom-right WALL
    ck_assert_int_eq(room_is_walkable(r, 1, 1), 1);  // center FLOOR
    
    room_destroy(r);
}
END_TEST



START_TEST(test_room_classify_tile_treasure_priority) {
    Room *r = room_create(99, "ClassifyTest", 3, 3);
    Treasure t = {.id=42, .x=1, .y=1, .collected=false /* other fields */};
    room_place_treasure(r, &t);
    
    int id;
    RoomTileType type = room_classify_tile(r, 1, 1, &id);
    ck_assert_int_eq(type, ROOM_TILE_TREASURE);
    ck_assert_int_eq(id, 42);
    
    room_destroy(r);
}
END_TEST


START_TEST(test_room_portals_with_names_memory) {
    Room *r = room_create(99, "PortalMemTest", 5, 5);
    
    Portal *portals = malloc(2 * sizeof(Portal));
    portals[0].id = 1;
    portals[0].x = 1;
    portals[0].y = 1;
    portals[0].target_room_id = 2;
    portals[0].name = strdup("North Exit");  // Heap allocated!
    
    portals[1].id = 2;
    portals[1].x = 3;
    portals[1].y = 3;
    portals[1].target_room_id = 3;
    portals[1].name = strdup("South Exit");  // Heap allocated!
    
    room_set_portals(r, portals, 2);
    
    // If room_destroy doesn't free portal names, this leaks!
    room_destroy(r);  
}
END_TEST


// START_TEST(test_room_create_very_large) {
//     Room *r = room_create(1, "Huge", 1000, 1000);
//     ck_assert_ptr_nonnull(r);
//     ck_assert_int_eq(room_get_width(r), 1000);
//     ck_assert_int_eq(room_get_height(r), 1000);
//     room_destroy(r);
// }
// END_TEST

// START_TEST(test_room_treasure_first_and_last) {
//     Room *r = room_create(1, "Test", 10, 10);
    
//     // Place treasures at corners
//     Treasure t1 = {1, NULL, 1, 0, 0, 0, 0, false};  // First
//     Treasure t2 = {2, NULL, 1, 0, 0, 9, 9, false};  // Last
    
//     room_place_treasure(r, &t1);
//     room_place_treasure(r, &t2);
    
//     ck_assert_int_eq(room_get_treasure_at(r, 0, 0), 1);
//     ck_assert_int_eq(room_get_treasure_at(r, 9, 9), 2);
    
//     room_destroy(r);
// }
// END_TEST

// START_TEST(test_room_operations_with_no_portals_treasures) {
//     Room *r = room_create(1, "Empty", 5, 5);
    
//     // No portals/treasures set
//     ck_assert_int_eq(room_get_portal_destination(r, 2, 2), -1);
//     ck_assert_int_eq(room_get_treasure_at(r, 2, 2), -1);
    
//     int id;
//     RoomTileType type = room_classify_tile(r, 2, 2, &id);
//     ck_assert_int_eq(type, ROOM_TILE_FLOOR);  // Should be floor, not crash
    
//     room_destroy(r);
// }
// END_TEST

START_TEST(test_room_render_mismatched_buffer) {
    Room *r = room_create(1, "Test", 5, 5);
    Charset charset = {'#', '.', '@', '$', 'O', 'P', 'S', 'S'};
    char buffer[100];
    
    // Buffer claims to be 3x3 but room is 5x5
    Status s = room_render(r, &charset, buffer, 3, 3);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
    
    room_destroy(r);
}
END_TEST





START_TEST(test_room_classify_tile_collected_treasure) {
    Room *r = room_create(1, "Test", 5, 5);
    
    Treasure t = {42, NULL, 1, 0, 0, 2, 2, true};  // collected=true
    room_place_treasure(r, &t);
    
    int id;
    RoomTileType type = room_classify_tile(r, 2, 2, &id);
    // Should return FLOOR, not TREASURE
    ck_assert_int_eq(type, ROOM_TILE_FLOOR);
    
    room_destroy(r);
}
END_TEST


START_TEST(test_room_portal_with_collected_treasure_same_position) {
    Room *r = room_create(1, "Test", 5, 5);
    
    // Collected treasure at (2,2)
    Treasure t = {1, NULL, 1, 0, 0, 2, 2, true};
    room_place_treasure(r, &t);
    
    // Portal at same position
    Portal *portals = malloc(sizeof(Portal));
    portals[0] = (Portal){1, strdup("Exit"), 2, 2, 10, false, -1};
    room_set_portals(r, portals, 1);
    
    int id;
    RoomTileType type = room_classify_tile(r, 2, 2, &id);
    // Should still be portal (collected treasure doesn't interfere)
    ck_assert_int_eq(type, ROOM_TILE_PORTAL);
    ck_assert_int_eq(id, 10);
    
    room_destroy(r);
}
END_TEST


START_TEST(test_room_classify_tile_out_of_bounds) {
    Room *r = room_create(1, "Test", 5, 5);
    
    int id;
    RoomTileType type1 = room_classify_tile(r, -1, 0, &id);
    ck_assert_int_eq(type1, ROOM_TILE_INVALID);
    
    RoomTileType type2 = room_classify_tile(r, 0, -1, &id);
    ck_assert_int_eq(type2, ROOM_TILE_INVALID);
    
    RoomTileType type3 = room_classify_tile(r, 5, 5, &id);  // width=5, so x=5 is OOB
    ck_assert_int_eq(type3, ROOM_TILE_INVALID);
    
    RoomTileType type4 = room_classify_tile(r, 100, 100, &id);
    ck_assert_int_eq(type4, ROOM_TILE_INVALID);
    
    room_destroy(r);
}
END_TEST

START_TEST(test_room_get_start_position_all_walls) {
    Room *r = room_create(1, "AllWalls", 3, 3);
    
    // Set all tiles to walls
    bool *grid = calloc(9, sizeof(bool));
    // All false (walls)
    room_set_floor_grid(r, grid);
    
    int x, y;
    Status s = room_get_start_position(r, &x, &y);
    
    // Implementation choice: either OK with center fallback or ROOM_NOT_FOUND
    // Check what your implementation does
    if (s == OK) {
        ck_assert_int_eq(x, 1);
        ck_assert_int_eq(y, 1);
    } else {
        ck_assert_int_eq(s, ROOM_NOT_FOUND);
    }
    
    room_destroy(r);
}
END_TEST


START_TEST(test_room_render_exact_dimensions) {
    Room *r = room_create(1, "Test", 3, 3);
    room_set_floor_grid(r, NULL);
    
    Charset charset = {'#', '.', '@', '$', 'O', 'P', 'S', 'S'};
    char buffer[9];  // Exactly 3x3
    
    Status s = room_render(r, &charset, buffer, 3, 3);
    ck_assert_int_eq(s, OK);
    
    // Verify all 9 positions are set
    for (int i = 0; i < 9; i++) {
        ck_assert(buffer[i] != '\0');
    }
    
    room_destroy(r);
}
END_TEST


START_TEST(test_room_entities_at_boundaries) {
    Room *r = room_create(1, "Test", 5, 5);
    
    // Portal at top-left corner
    Portal *portals = malloc(sizeof(Portal));
    portals[0] = (Portal){1, strdup("Corner"), 0, 0, 99, false, -1};
    room_set_portals(r, portals, 1);
    
    // Treasure at bottom-right corner
    Treasure t = {1, NULL, 1, 0, 0, 4, 4, false};
    room_place_treasure(r, &t);
    
    ck_assert_int_eq(room_get_portal_destination(r, 0, 0), 99);
    ck_assert_int_eq(room_get_treasure_at(r, 4, 4), 1);
    
    int id;
    RoomTileType type1 = room_classify_tile(r, 0, 0, &id);
    ck_assert_int_eq(type1, ROOM_TILE_PORTAL);
    
    RoomTileType type2 = room_classify_tile(r, 4, 4, &id);
    ck_assert_int_eq(type2, ROOM_TILE_TREASURE);
    
    room_destroy(r);
}
END_TEST

START_TEST(test_room_set_zero_count_arrays) {
    Room *r = room_create(1, "Test", 5, 5);
    
    // Set with NULL pointer but count=0
    Status s1 = room_set_portals(r, NULL, 0);
    ck_assert_int_eq(s1, OK);
    
    Status s2 = room_set_treasures(r, NULL, 0);
    ck_assert_int_eq(s2, OK);
    
    // Queries should return -1
    ck_assert_int_eq(room_get_portal_destination(r, 2, 2), -1);
    ck_assert_int_eq(room_get_treasure_at(r, 2, 2), -1);
    
    room_destroy(r);
}
END_TEST


START_TEST(test_room_entities_on_walls) {
    Room *r = room_create(1, "Test", 5, 5);
    
    bool *grid = calloc(25, sizeof(bool));
    grid[0] = false;  // (0,0) is a wall
    room_set_floor_grid(r, grid);
    
    // Place portal on wall (unusual but should work)
    Portal *portals = malloc(sizeof(Portal));
    portals[0] = (Portal){1, strdup("WallPortal"), 0, 0, 10, false, -1};
    room_set_portals(r, portals, 1);
    
    // Is it walkable? No (it's a wall)
    ck_assert_int_eq(room_is_walkable(r, 0, 0), 0);
    
    // But portal should still exist
    ck_assert_int_eq(room_get_portal_destination(r, 0, 0), 10);
    
    // Classification should prioritize portal
    int id;
    RoomTileType type = room_classify_tile(r, 0, 0, &id);
    ck_assert_int_eq(type, ROOM_TILE_PORTAL);
    
    room_destroy(r);
}
END_TEST

// START_TEST(test_room_stress_hundreds_of_treasures) {
//     Room *r = room_create(1, "Vault", 50, 50);
    
//     // Place 500+ treasures
//     for(int i = 0; i < 500; i++) {
//         Treasure t = {i, NULL, 1, 0, 0, i % 50, i / 50, false};
//         Status s = room_place_treasure(r, &t);
//         ck_assert_int_eq(s, OK);
//     }
    
//     // Verify retrieval still works
//     ck_assert_int_eq(room_get_treasure_at(r, 0, 0), 0);
//     ck_assert_int_eq(room_get_treasure_at(r, 49, 9), 499);
    
//     room_destroy(r);
// }
// END_TEST

START_TEST(test_room_stress_many_portals) {
    Room *r = room_create(1, "PortalHub", 20, 20);
    
    Portal *portals = malloc(100 * sizeof(Portal));
    for(int i = 0; i < 100; i++) {
        portals[i] = (Portal){
            i, 
            strdup("Portal"), 
            i % 20, 
            i / 20, 
            i * 10,
            false,
            -1
        };
    }
    
    Status s = room_set_portals(r, portals, 100);
    ck_assert_int_eq(s, OK);
    
    // Verify retrieval
    ck_assert_int_eq(room_get_portal_destination(r, 0, 0), 0);
    ck_assert_int_eq(room_get_portal_destination(r, 19, 4), 990);
    
    room_destroy(r);
}
END_TEST

START_TEST(test_room_stress_huge_floor_grid) {
    Room *r = room_create(1, "Massive", 500, 500);
    
    // Allocate 250,000 bools
    bool *grid = calloc(500 * 500, sizeof(bool));
    
    // Make a checkerboard pattern
    for(int y = 0; y < 500; y++) {
        for(int x = 0; x < 500; x++) {
            grid[y * 500 + x] = ((x + y) % 2 == 0);
        }
    }
    
    Status s = room_set_floor_grid(r, grid);
    ck_assert_int_eq(s, OK);
    
    // Verify pattern
    ck_assert_int_eq(room_is_walkable(r, 0, 0), 1);   // even+even = walkable
    ck_assert_int_eq(room_is_walkable(r, 1, 0), 0);   // odd+even = wall
    ck_assert_int_eq(room_is_walkable(r, 250, 250), 1);
    
    room_destroy(r);
}
END_TEST

START_TEST(test_room_stress_rapid_replacements) {
    Room *r = room_create(1, "Churn", 10, 10);
    
    // Replace floor grid 1000 times
    for(int i = 0; i < 1000; i++) {
        bool *grid = calloc(100, sizeof(bool));
        grid[50] = (i % 2 == 0);  // Alternate pattern
        room_set_floor_grid(r, grid);
    }
    
    // Should still work
    ck_assert_int_eq(room_is_walkable(r, 0, 5), 0);  // Last grid had false at [50]
    
    room_destroy(r);
}
END_TEST

START_TEST(test_room_stress_rapid_portal_replacements) {
    Room *r = room_create(1, "PortalChurn", 10, 10);
    
    for(int i = 0; i < 500; i++) {
        Portal *portals = malloc(5 * sizeof(Portal));
        for(int j = 0; j < 5; j++) {
            portals[j] = (Portal){j, strdup("P"), j, j, i*5+j,  false,
                -1};
        }
        room_set_portals(r, portals, 5);
    }
    
    // Last set should be in effect
    ck_assert_int_eq(room_get_portal_destination(r, 0, 0), 499*5);
    
    room_destroy(r);
}
END_TEST

// START_TEST(test_room_stress_render_large) {
//     Room *r = room_create(1, "BigRender", 100, 100);
//     room_set_floor_grid(r, NULL);
    
//     // Add treasures scattered throughout
//     for(int i = 0; i < 100; i++) {
//         Treasure t = {i, NULL, 1, 0, 0, i, i, false};
//         room_place_treasure(r, &t);
//     }
    
//     // Render 10,000 character buffer
//     Charset charset = {'#', '.', '@', '$', 'O', 'P', 'S', 'S'};
//     char *buffer = calloc(10000, sizeof(char));
    
//     Status s = room_render(r, &charset, buffer, 100, 100);
//     ck_assert_int_eq(s, OK);
    
//     // Verify some treasures rendered
//     int treasure_count = 0;
//     for(int i = 0; i < 10000; i++) {
//         if(buffer[i] == '$') treasure_count++;
//     }
//     ck_assert_int_ge(treasure_count, 50);  // At least half rendered
    
//     free(buffer);
//     room_destroy(r);
// }
// END_TEST

START_TEST(test_room_stress_everything_at_once) {
    Room *r = room_create(1, "StressTest", 100, 100);
    
    // Massive floor grid
    bool *grid = calloc(10000, sizeof(bool));
    for(int i = 0; i < 10000; i++) grid[i] = true;
    room_set_floor_grid(r, grid);
    
    // Many portals
    Portal *portals = malloc(50 * sizeof(Portal));
    for(int i = 0; i < 50; i++) {
        portals[i] = (Portal){i, strdup("Portal"), i*2 % 100, i*2 / 100, i,  false, -1};
    }
    room_set_portals(r, portals, 50);
    
    // Many treasures
    for(int i = 0; i < 200; i++) {
        Treasure t = {i, NULL, 1, 0, 0, i % 100, i / 100, false};
        room_place_treasure(r, &t);
    }
    
    // Query everything
    for(int i = 0; i < 50; i++) {
        int dest = room_get_portal_destination(r, i*2 % 100, i*2 / 100);
        ck_assert_int_eq(dest, i);
    }
    
    for(int i = 0; i < 200; i++) {
        int tid = room_get_treasure_at(r, i % 100, i / 100);
        ck_assert_int_eq(tid, i);
    }
    
    // Classify tiles across entire room
    for(int y = 0; y < 100; y += 10) {
        for(int x = 0; x < 100; x += 10) {
            int id;
            RoomTileType type = room_classify_tile(r, x, y, &id);
            ck_assert(type != ROOM_TILE_INVALID);
        }
    }
    
    room_destroy(r);
}
END_TEST

START_TEST(test_room_stress_empty_max_size) {
    Room *r = room_create(1, "EmptyHuge", 1000, 1000);
    
    // Don't set anything - all defaults
    // Just verify queries work
    ck_assert_int_eq(room_get_width(r), 1000);
    ck_assert_int_eq(room_get_height(r), 1000);
    ck_assert_int_eq(room_get_treasure_at(r, 500, 500), -1);
    ck_assert_int_eq(room_get_portal_destination(r, 500, 500), -1);
    
    // Should have center walkable
    ck_assert_int_eq(room_is_walkable(r, 500, 500), 1);
    
    room_destroy(r);
}
END_TEST

START_TEST(test_room_stress_boundary_queries) {
    Room *r = room_create(1, "BoundaryTest", 1000, 1000);
    
    // Test all four corners + edges
    for(int i = 0; i < 1000; i++) {
        // Top edge
        RoomTileType t1 = room_classify_tile(r, i, 0, NULL);
        ck_assert(t1 == ROOM_TILE_WALL || t1 == ROOM_TILE_FLOOR);
        
        // Bottom edge
        RoomTileType t2 = room_classify_tile(r, i, 999, NULL);
        ck_assert(t2 == ROOM_TILE_WALL || t2 == ROOM_TILE_FLOOR);
        
        // Left edge
        RoomTileType t3 = room_classify_tile(r, 0, i, NULL);
        ck_assert(t3 == ROOM_TILE_WALL || t3 == ROOM_TILE_FLOOR);
        
        // Right edge
        RoomTileType t4 = room_classify_tile(r, 999, i, NULL);
        ck_assert(t4 == ROOM_TILE_WALL || t4 == ROOM_TILE_FLOOR);
    }
    
    room_destroy(r);
}
END_TEST


START_TEST(test_room_classify_tile_null_room) {
    int id;
    RoomTileType type = room_classify_tile(NULL, 0, 0, &id);
    ck_assert_int_eq(type, ROOM_TILE_INVALID);
}
END_TEST






START_TEST(test_room_set_treasures_null_array_nonzero_count) {
    Room *r = room_create(1, "Test", 3, 3);
    Status s = room_set_treasures(r, NULL, 3);  // Invalid
    ck_assert_int_eq(s, INVALID_ARGUMENT);
    room_destroy(r);
}
END_TEST

/* room_render buffer size mismatch */
// START_TEST(test_room_render_buffer_size_mismatch) {
//     Room *r = room_create(1, "Test", 5, 5);
//     Charset charset = {'#','.','@','$','X','P', 'S', 'S'};
//     char buffer[9]; 
    
//     Status s = room_render(r, &charset, buffer, 3, 3);
//     ck_assert_int_eq(s, INVALID_ARGUMENT);
//     room_destroy(r);
// }
END_TEST


START_TEST(test_room_get_start_position_all_null) {
 //   int x, y;
    Status s = room_get_start_position(NULL, NULL, NULL);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST




/* player_has_collected_treasure: negative id returns false */
/* room_pick_up_treasure: treasure_id < 0 */
START_TEST(test_room_pick_up_treasure_negative_id)
{
    Room *r = room_create(1, "test", 5, 5);
    Treasure *out = NULL;
    Status s = room_pick_up_treasure(r, -1, &out);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
    room_destroy(r);
}
END_TEST

/* room_pick_up_treasure: null treasure_out */
START_TEST(test_room_pick_up_treasure_null_out)
{
    Room *r = room_create(1, "test", 5, 5);
    Treasure t = {.id=1, .x=2, .y=2, .collected=false, .name="x"};
    room_place_treasure(r, &t);
    Status s = room_pick_up_treasure(r, 1, NULL);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
    room_destroy(r);
}
END_TEST

/* room_try_push: all 4 directions succeed */
START_TEST(test_room_try_push_all_directions)
{
    /* North */
    {
        Room *r = room_create(1, "t", 5, 5);
        bool *g = calloc(25, sizeof(bool));
        for (int i = 0; i < 25; i++) { int x=i%5,y=i/5; g[i]=(x>0&&x<4&&y>0&&y<4); }
        room_set_floor_grid(r, g);
        Pushable *pb = malloc(sizeof(Pushable));
        pb[0].x=2; pb[0].y=2; pb[0].initial_x=2; pb[0].initial_y=2;
        r->pushables=pb; r->pushable_count=1;
        ck_assert_int_eq(room_try_push(r, 0, DIR_NORTH), OK);
        ck_assert_int_eq(r->pushables[0].y, 1);
        r->pushables=NULL; r->pushable_count=0; free(pb);
        room_destroy(r);
    }
    /* SOUTH */
    {
        Room *r = room_create(1, "t", 5, 5);
        bool *g = calloc(25, sizeof(bool));
        for (int i = 0; i < 25; i++) { int x=i%5,y=i/5; g[i]=(x>0&&x<4&&y>0&&y<4); }
        room_set_floor_grid(r, g);
        Pushable *pb = malloc(sizeof(Pushable));
        pb[0].x=2; pb[0].y=2; pb[0].initial_x=2; pb[0].initial_y=2;
        r->pushables=pb; r->pushable_count=1;
        ck_assert_int_eq(room_try_push(r, 0, DIR_SOUTH), OK);
        ck_assert_int_eq(r->pushables[0].y, 3);
        r->pushables=NULL; r->pushable_count=0; free(pb);
        room_destroy(r);
    }
    /* WEST */
    {
        Room *r = room_create(1, "t", 5, 5);
        bool *g = calloc(25, sizeof(bool));
        for (int i = 0; i < 25; i++) { int x=i%5,y=i/5; g[i]=(x>0&&x<4&&y>0&&y<4); }
        room_set_floor_grid(r, g);
        Pushable *pb = malloc(sizeof(Pushable));
        pb[0].x=2; pb[0].y=2; pb[0].initial_x=2; pb[0].initial_y=2;
        r->pushables=pb; r->pushable_count=1;
        ck_assert_int_eq(room_try_push(r, 0, DIR_WEST), OK);
        ck_assert_int_eq(r->pushables[0].x, 1);
        r->pushables=NULL; r->pushable_count=0; free(pb);
        room_destroy(r);
    }
    /* EAST */
    {
        Room *r = room_create(1, "t", 5, 5);
        bool *g = calloc(25, sizeof(bool));
        for (int i = 0; i < 25; i++) { int x=i%5,y=i/5; g[i]=(x>0&&x<4&&y>0&&y<4); }
        room_set_floor_grid(r, g);
        Pushable *pb = malloc(sizeof(Pushable));
        pb[0].x=2; pb[0].y=2; pb[0].initial_x=2; pb[0].initial_y=2;
        r->pushables=pb; r->pushable_count=1;
        ck_assert_int_eq(room_try_push(r, 0, DIR_EAST), OK);
        ck_assert_int_eq(r->pushables[0].x, 3);
        r->pushables=NULL; r->pushable_count=0; free(pb);
        room_destroy(r);
    }
}
END_TEST

/* room_try_push: invalid direction */
START_TEST(test_room_try_push_invalid_direction)
{
    Room *r = room_create(1, "t", 5, 5);
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x=2; pb[0].y=2; pb[0].initial_x=2; pb[0].initial_y=2;
    r->pushables=pb; r->pushable_count=1;
    ck_assert_int_eq(room_try_push(r, 0, (Direction)999), INVALID_ARGUMENT);
    r->pushables=NULL; r->pushable_count=0; free(pb);
    room_destroy(r);
}
END_TEST

/* room_render: pushable appears in buffer */
START_TEST(test_room_render_shows_pushable)
{
    Room *r = room_create(1, "t", 5, 5);
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x=2; pb[0].y=2; pb[0].initial_x=2; pb[0].initial_y=2;
    r->pushables=pb; r->pushable_count=1;
    Charset cs = {.wall='#',.floor='.',.player='@',.pushable='O',.treasure='*',.portal='P'};
    char buf[25];
    ck_assert_int_eq(room_render(r, &cs, buf, 5, 5), OK);
    ck_assert_int_eq(buf[2*5+2], 'O');
    r->pushables=NULL; r->pushable_count=0; free(pb);
    room_destroy(r);
}
END_TEST

/* room_classify_tile: PUSHABLE with and without out_id */
START_TEST(test_room_classify_tile_pushable_null_out)
{
    Room *r = room_create(1, "t", 5, 5);
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x=2; pb[0].y=2; pb[0].initial_x=2; pb[0].initial_y=2;
    r->pushables=pb; r->pushable_count=1;

    /* with out_id */
    int idx = -1;
    ck_assert_int_eq(room_classify_tile(r, 2, 2, &idx), ROOM_TILE_PUSHABLE);
    ck_assert_int_eq(idx, 0);

    /* without out_id — must not crash */
    ck_assert_int_eq(room_classify_tile(r, 2, 2, NULL), ROOM_TILE_PUSHABLE);

    r->pushables=NULL; r->pushable_count=0; free(pb);
    room_destroy(r);
}
END_TEST

/* room_get_start_position: no portals, floor_grid set, finds walkable tile */
START_TEST(test_room_get_start_position_floor_grid_fallback)
{
    Room *r = room_create(1, "t", 5, 5);
    bool *g = calloc(25, sizeof(bool));
    g[2*5+2] = true; /* only center walkable */
    room_set_floor_grid(r, g);

    int x=-1, y=-1;
    ck_assert_int_eq(room_get_start_position(r, &x, &y), OK);
    ck_assert_int_eq(x, 2);
    ck_assert_int_eq(y, 2);
    room_destroy(r);
}
END_TEST

/* room_get_start_position: no portals, NULL floor_grid, uses center fallback */
START_TEST(test_room_get_start_position_center_fallback)
{
    Room *r = room_create(1, "t", 6, 8);
    /* no portals, no floor_grid */
    int x=-1, y=-1;
    ck_assert_int_eq(room_get_start_position(r, &x, &y), OK);
    ck_assert_int_eq(x, 3); /* 6/2 */
    ck_assert_int_eq(y, 4); /* 8/2 */
    room_destroy(r);
}
END_TEST

/* room_has_pushable_at: null idx_out still returns true */
START_TEST(test_room_has_pushable_at_null_idx)
{
    Room *r = room_create(1, "t", 5, 5);
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x=1; pb[0].y=1; pb[0].initial_x=1; pb[0].initial_y=1;
    r->pushables=pb; r->pushable_count=1;

    ck_assert(room_has_pushable_at(r, 1, 1, NULL));
    ck_assert(!room_has_pushable_at(r, 3, 3, NULL));

    r->pushables=NULL; r->pushable_count=0; free(pb);
    room_destroy(r);
}
END_TEST

/* room_is_walkable: blocked by pushable */
START_TEST(test_room_is_walkable_pushable_blocks)
{
    Room *r = room_create(1, "t", 5, 5);
    Pushable *pb = malloc(sizeof(Pushable));
    pb[0].x=2; pb[0].y=2; pb[0].initial_x=2; pb[0].initial_y=2;
    r->pushables=pb; r->pushable_count=1;

    ck_assert(!room_is_walkable(r, 2, 2)); /* blocked by pushable */
    ck_assert(room_is_walkable(r, 1, 1));  /* free interior tile */

    r->pushables=NULL; r->pushable_count=0; free(pb);
    room_destroy(r);
}
END_TEST

/* room_get_treasure_at: skips collected treasures */
START_TEST(test_room_get_treasure_at_skips_collected)
{
    Room *r = room_create(1, "t", 5, 5);
    Treasure t1 = {.id=1, .x=2, .y=2, .collected=true,  .name="a"};
    Treasure t2 = {.id=2, .x=2, .y=2, .collected=false, .name="b"};
    room_place_treasure(r, &t1);
    room_place_treasure(r, &t2);

    /* t1 is collected so should be skipped, t2 returned */
    ck_assert_int_eq(room_get_treasure_at(r, 2, 2), 2);
    room_destroy(r);
}
END_TEST

Suite *room_suite(void) {
    Suite *s = suite_create("Room");
    TCase *tc_create = tcase_create("Create");
    TCase *tc_destroy = tcase_create("Destroy");
    TCase *tc_queries = tcase_create("Queries");
    TCase *tc_errors = tcase_create("Errors");
    TCase *tc_edge = tcase_create("Edge");

TCase *tc_treasure = tcase_create("Edge");

    tcase_add_test(tc_create, test_room_classify_tile_collected_treasure);
    tcase_add_test(tc_create, test_room_portal_with_collected_treasure_same_position);
    tcase_add_test(tc_create, test_room_classify_tile_out_of_bounds);
    tcase_add_test(tc_create, test_room_get_start_position_all_walls);
    tcase_add_test(tc_create, test_room_render_exact_dimensions);
    tcase_add_test(tc_create, test_room_entities_at_boundaries);
    tcase_add_test(tc_create, test_room_set_zero_count_arrays);
    tcase_add_test(tc_create, test_room_entities_on_walls);

    tcase_add_test(tc_create, test_room_create_max_size);
tcase_add_test(tc_create, test_room_create_min_size);
tcase_add_test(tc_create, test_room_place_treasure_bounds);
tcase_add_test(tc_create, test_room_place_treasure_out_of_bounds);

tcase_add_test(tc_create, test_room_is_walkable_default_edges);

tcase_add_test(tc_create, test_room_portals_edges);
tcase_add_test(tc_create, test_room_start_position_always_ok);
//tcase_add_test(tc_create, test_room_render_treasures_and_walls);
tcase_add_test(tc_create, test_room_classify_tile_walls_vs_floor);
tcase_add_test(tc_create, test_room_destroy_multiple_rooms);
tcase_add_test(tc_create, test_room_set_floor_grid_null_and_dynamic);
tcase_add_test(tc_create, test_room_query_functions_null);
tcase_add_test(tc_create, test_room_integration_portal_treasure);


       tcase_add_test(tc_create, test_room_create_clamps_dimensions);
  tcase_add_test(tc_create, test_room_create_negative_clamps_to_min);
    
     // tcase_add_test(tc_create, test_room_set_floor_grid_null_success);

  tcase_add_test(tc_create, test_room_classify_tile_treasure_priority);
    
     //tcase_add_test(tc_create, test_room_portals_with_names_memory);

    


        tcase_add_test(tc_create, test_room_setters_null_success);
    tcase_add_test(tc_create, test_room_is_walkable_floor_success);
    //tcase_add_test(tc_create, test_room_place_treasure_basic);
    tcase_add_test(tc_create, test_room_classify_tile_floor);
    tcase_add_test(tc_create, test_room_render_basic);


    
    tcase_add_test(tc_create, test_room_create_basic);
    tcase_add_test(tc_create, test_room_create_null_name);
    tcase_add_test(tc_create, test_room_create_zero_size);
    tcase_add_test(tc_create, test_room_create_negative_size);

    tcase_add_test(tc_create, test_room_create_happy_path);
    tcase_add_test(tc_create, test_room_set_floor_grid_null_success);
    tcase_add_test(tc_create, test_room_set_floor_grid_dynamic);

  
    tcase_add_test(tc_destroy, test_room_destroy_null);
    //tcase_add_test(tc_destroy, test_room_destroy_single);
    


    tcase_add_test(tc_errors, test_room_set_floor_grid_null_room);
    tcase_add_test(tc_errors, test_room_set_portals_null_room);
    tcase_add_test(tc_errors, test_room_set_treasures_null_room);
    
tcase_add_test(tc_create, test_room_portals_with_names_memory);

// Add to tc_errors (Error handling tests):
tcase_add_test(tc_errors, test_room_render_mismatched_buffer);
//tcase_add_test(tc_errors, test_room_classify_tile_null_out_id);


//tcase_add_test(tc_errors, test_room_stress_hundreds_of_treasures);
tcase_add_test(tc_errors, test_room_stress_many_portals);
tcase_add_test(tc_errors, test_room_stress_rapid_replacements);
//tcase_add_test(tc_errors, test_room_stress_render_large);
tcase_add_test(tc_errors, test_room_stress_everything_at_once);

tcase_add_test(tc_errors, test_room_stress_huge_floor_grid);
tcase_add_test(tc_errors, test_room_stress_boundary_queries);
tcase_add_test(tc_errors, test_room_stress_empty_max_size);
tcase_add_test(tc_errors, test_room_stress_rapid_portal_replacements);


/* Add these to your suite_create in room_suite(): */
tcase_add_test(tc_errors, test_room_classify_tile_null_room);
//tcase_add_test(tc_errors, test_room_classify_tile_null_out_id_safe);
//tcase_add_test(tc_errors, test_room_set_portals_null_array_nonzero_count);
tcase_add_test(tc_errors, test_room_set_treasures_null_array_nonzero_count);
// tcase_add_test(tc_errors, test_room_render_buffer_size_mismatch);
tcase_add_test(tc_errors, test_room_get_start_position_all_null);



tcase_add_test(tc_errors, test_room_pick_up_treasure_negative_id);
tcase_add_test(tc_errors, test_room_pick_up_treasure_null_out);
tcase_add_test(tc_errors, test_room_try_push_all_directions);
tcase_add_test(tc_errors, test_room_try_push_invalid_direction);
tcase_add_test(tc_errors, test_room_render_shows_pushable);
tcase_add_test(tc_errors, test_room_classify_tile_pushable_null_out);
tcase_add_test(tc_errors, test_room_get_start_position_floor_grid_fallback);
tcase_add_test(tc_errors, test_room_get_start_position_center_fallback);
tcase_add_test(tc_errors, test_room_has_pushable_at_null_idx);
tcase_add_test(tc_errors, test_room_is_walkable_pushable_blocks);
tcase_add_test(tc_errors, test_room_get_treasure_at_skips_collected);



     suite_add_tcase(s, tc_treasure);
    suite_add_tcase(s, tc_create);
    suite_add_tcase(s, tc_destroy);
    suite_add_tcase(s, tc_queries);
    suite_add_tcase(s, tc_errors);
    suite_add_tcase(s, tc_edge);
    
    return s;
}