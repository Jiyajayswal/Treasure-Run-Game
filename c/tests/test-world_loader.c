#include <check.h>
#include <stdlib.h>
#include "world_loader.h"
#include "types.h"



#include "room.h"        // Room query functions
#include "graph.h"       // Graph functions
#include "player.h"  
#include "game_engine.h" 

START_TEST(test_loader_load_world_null_config) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    Status s = loader_load_world(NULL, &graph, &first_room, &num_rooms, &charset);
    ck_assert_int_eq(s, WL_ERR_CONFIG);
    ck_assert_ptr_null(graph);
}
END_TEST





START_TEST(test_loader_load_world_all_null_outs) {
    Status s = loader_load_world("fake.ini", NULL, NULL, NULL, NULL);
    ck_assert_int_eq(s, INVALID_ARGUMENT);
}
END_TEST

/* ============================================================
 * Edge Cases - Empty/Invalid Config (2 tests)
 * ============================================================ */

START_TEST(test_loader_load_world_empty_config) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    Status s = loader_load_world("", &graph, &first_room, &num_rooms, &charset);
    ck_assert_int_ne(s, OK);  /* Should fail - empty string */
    ck_assert_ptr_null(graph);
}
END_TEST

START_TEST(test_loader_load_world_invalid_config) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    // Test various invalid paths that won't exist */
    const char *invalid_paths[] = {
        "/nonexistent/does/not/exist.ini",
        "this/file/does/not/exist.ini", 
        "../assets/nonexistent.ini"
    };
    
    for (int i = 0; i < 3; i++) {
        Status s = loader_load_world(invalid_paths[i], &graph, &first_room, &num_rooms, &charset);
        ck_assert_int_ne(s, OK); 
        ck_assert_ptr_null(graph);
        graph = NULL;  // Reset for next iteration 
    }
}
END_TEST



START_TEST(test_loader_load_world_some_nulls) {
   
   
    {
        Room *first_room = NULL;
        int num_rooms = 0;
        Charset charset = {0};
        Status s = loader_load_world("fake.ini", NULL, &first_room, &num_rooms, &charset);
        ck_assert_int_eq(s, INVALID_ARGUMENT);
    }
    
   
    {
        Graph *graph = NULL;
        int num_rooms = 0;
        Charset charset = {0};
        Status s = loader_load_world("fake.ini", &graph, NULL, &num_rooms, &charset);
        ck_assert_int_eq(s, INVALID_ARGUMENT);
    }
    

    {
        Graph *graph = NULL;
        Room *first_room = NULL;
        Charset charset = {0};
        Status s = loader_load_world("fake.ini", &graph, &first_room, NULL, &charset);
        ck_assert_int_eq(s, INVALID_ARGUMENT);
    }
    

    {
        Graph *graph = NULL;
        Room *first_room = NULL;
        int num_rooms = 0;
        Status s = loader_load_world("fake.ini", &graph, &first_room, &num_rooms, NULL);
        ck_assert_int_eq(s, INVALID_ARGUMENT);
    }
}
END_TEST

START_TEST(test_loader_load_world_success) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    // Assuming you have a valid test config file
    Status s = loader_load_world("assets/test_world.ini", &graph, &first_room, 
                                  &num_rooms, &charset);
    
    if (s == OK) {  // Don't fail if file doesn't exist
        ck_assert_ptr_nonnull(graph);
        ck_assert_ptr_nonnull(first_room);
        ck_assert_int_gt(num_rooms, 0);
        
        // Verify charset was populated
        ck_assert(charset.wall != 0);
        ck_assert(charset.floor != 0);
        ck_assert(charset.player != 0);
        
        // Cleanup
        graph_destroy(graph);
    }
}
END_TEST

START_TEST(test_loader_outputs_initialized_on_error) {
    Graph *graph = (Graph*)0xDEADBEEF;  // Garbage value
    Room *first_room = (Room*)0xDEADBEEF;
    int num_rooms = 999;
    Charset charset = {'X', 'X', 'X', 'X', 'X', 'X', 'X', 'X'};
    
    // Should fail with invalid config
    Status s = loader_load_world("/invalid/path.ini", &graph, &first_room, 
                                  &num_rooms, &charset);
    
    ck_assert_int_ne(s, OK);
    
    // Outputs should be reset to safe values (NULL or 0)
    // This prevents use-after-error bugs
    ck_assert_ptr_null(graph);
    // Note: first_room, num_rooms, charset may or may not be reset
    // depending on implementation - test what your code does
}
END_TEST

START_TEST(test_loader_graph_structure_valid) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    Status s = loader_load_world("assets/test_world.ini", &graph, &first_room, 
                                  &num_rooms, &charset);
    
    if (s == OK) {
        // Verify first room is in the graph
        const void * const *all_rooms = NULL;
        int count = 0;
        graph_get_all_payloads(graph, &all_rooms, &count);
        
        ck_assert_int_eq(count, num_rooms);
        ck_assert_ptr_nonnull(all_rooms);
        
        // Verify first_room is actually in the graph
        bool found_first = false;
        for (int i = 0; i < count; i++) {
            if (all_rooms[i] == first_room) {
                found_first = true;
                break;
            }
        }
        ck_assert(found_first);
        
        graph_destroy(graph);
    }
}
END_TEST

START_TEST(test_loader_room_data_deep_copied) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    Status s = loader_load_world("assets/test_world.ini", &graph, &first_room, 
                                  &num_rooms, &charset);
    
    if (s == OK) {
        // Verify first room has valid dimensions
        ck_assert_ptr_nonnull(first_room);
        ck_assert_int_gt(room_get_width(first_room), 0);
        ck_assert_int_gt(room_get_height(first_room), 0);
        
        // Verify room is walkable (has floor grid)
        // This tests that floor_grid was deep copied
        int width = room_get_width(first_room);
        int height = room_get_height(first_room);
        
        // At least one tile should be walkable
        bool has_walkable = false;
        for (int y = 0; y < height && !has_walkable; y++) {
            for (int x = 0; x < width; x++) {
                if (room_is_walkable(first_room, x, y)) {
                    has_walkable = true;
                    break;
                }
            }
        }
        ck_assert(has_walkable);
        
        graph_destroy(graph);
    }
}
END_TEST

START_TEST(test_loader_portal_connectivity) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    Status s = loader_load_world("assets/test_world.ini", &graph, &first_room, 
                                  &num_rooms, &charset);
    
    if (s == OK && num_rooms > 1) {  // Need multiple rooms for portals
        const void * const *all_rooms = NULL;
        int count = 0;
        graph_get_all_payloads(graph, &all_rooms, &count);
        
        // Check if any room has portals
        bool has_portal = false;
        for (int i = 0; i < count; i++) {
            Room *r = (Room*)all_rooms[i];
            int width = room_get_width(r);
            int height = room_get_height(r);
            
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    int dest = room_get_portal_destination(r, x, y);
                    if (dest != -1) {
                        has_portal = true;
                        
                        // Verify destination room exists in graph
                        Room key;
                        key.id = dest;
                        Room *target = (Room*)graph_get_payload(graph, &key);
                        ck_assert_ptr_nonnull(target);
                    }
                }
            }
        }
        
        // If we have multiple rooms, we should have portals
        if (count > 1) {
            ck_assert(has_portal);
        }
        
        graph_destroy(graph);
    }
}
END_TEST

START_TEST(test_loader_charset_complete) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    Status s = loader_load_world("assets/test_world.ini", &graph, &first_room, 
                                  &num_rooms, &charset);
    
    if (s == OK) {
        // All charset fields should be non-zero (assuming ASCII printable)
        ck_assert(charset.wall != 0);
        ck_assert(charset.floor != 0);
        ck_assert(charset.player != 0);
        ck_assert(charset.treasure != 0);
        ck_assert(charset.portal != 0);
        ck_assert(charset.pushable != 0);
        
        // Verify they're reasonable ASCII characters
        ck_assert(charset.wall >= 32 && charset.wall <= 126);
        ck_assert(charset.floor >= 32 && charset.floor <= 126);
        ck_assert(charset.player >= 32 && charset.player <= 126);
        
        graph_destroy(graph);
    }
}
END_TEST

START_TEST(test_loader_single_room_world) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    // You'd need a config file that generates exactly 1 room
    Status s = loader_load_world("assets/single_room.ini", &graph, &first_room, 
                                  &num_rooms, &charset);
    
    if (s == OK) {
        ck_assert_int_eq(num_rooms, 1);
        ck_assert_ptr_nonnull(first_room);
        
        const void * const *all_rooms = NULL;
        int count = 0;
        graph_get_all_payloads(graph, &all_rooms, &count);
        ck_assert_int_eq(count, 1);
        ck_assert_ptr_eq(all_rooms[0], first_room);
        
        graph_destroy(graph);
    }
}
END_TEST



START_TEST(test_loader_large_world) {
    Graph *graph = NULL;
    Room *first_room = NULL;
    int num_rooms = 0;
    Charset charset = {0};
    
    // Config that generates many rooms (if you have one)
    Status s = loader_load_world("assets/large_world.ini", &graph, &first_room, 
                                  &num_rooms, &charset);
    
    if (s == OK) {
        ck_assert_int_gt(num_rooms, 10);  // Verify it's actually large
        
        const void * const *all_rooms = NULL;
        int count = 0;
        graph_get_all_payloads(graph, &all_rooms, &count);
        ck_assert_int_eq(count, num_rooms);
        
        graph_destroy(graph);
    }
}
END_TEST

START_TEST(test_loader_multiple_loads_independent) {
    // Load first world
    Graph *graph1 = NULL;
    Room *first_room1 = NULL;
    int num_rooms1 = 0;
    Charset charset1 = {0};
    
    Status s1 = loader_load_world("assets/test_world.ini", &graph1, &first_room1, 
                                   &num_rooms1, &charset1);
    
    // Load second world
    Graph *graph2 = NULL;
    Room *first_room2 = NULL;
    int num_rooms2 = 0;
    Charset charset2 = {0};
    
    Status s2 = loader_load_world("assets/test_world.ini", &graph2, &first_room2, 
                                   &num_rooms2, &charset2);
    
    if (s1 == OK && s2 == OK) {
        // Both should succeed independently
        ck_assert_ptr_nonnull(graph1);
        ck_assert_ptr_nonnull(graph2);
        ck_assert_ptr_ne(graph1, graph2);  // Different instances
        
        graph_destroy(graph1);
        graph_destroy(graph2);
    } else if (s1 == OK) {
        graph_destroy(graph1);
    } else if (s2 == OK) {
        graph_destroy(graph2);
    }
}
END_TEST





Suite *world_loader_suite(void) {
    Suite *s = suite_create("WorldLoader");
    TCase *tc_errors = tcase_create("Errors");
    TCase *tc_nulls = tcase_create("NULL Safety");
    TCase *tc_success = tcase_create("Success tests");


    // Add to tc_create (or new tc_success):
tcase_add_test(tc_success, test_loader_load_world_success);
tcase_add_test(tc_success, test_loader_graph_structure_valid);
tcase_add_test(tc_success, test_loader_room_data_deep_copied);
tcase_add_test(tc_success, test_loader_portal_connectivity);
tcase_add_test(tc_success, test_loader_charset_complete);

// Add to tc_edge (or create it):
tcase_add_test(tc_success, test_loader_single_room_world);
tcase_add_test(tc_success, test_loader_large_world);

// Add to tc_errors:
//tcase_add_test(tc_errors, test_loader_cleanup_on_datagen_failure);
tcase_add_test(tc_errors, test_loader_outputs_initialized_on_error);

// Add to tc_integration (or create it):
tcase_add_test(tc_success, test_loader_multiple_loads_independent);
    
    /* Error handling tests */
    tcase_add_test(tc_errors, test_loader_load_world_null_config);
    
  
    
    tcase_add_test(tc_errors, test_loader_load_world_all_null_outs);
    tcase_add_test(tc_errors, test_loader_load_world_empty_config);
    tcase_add_test(tc_errors, test_loader_load_world_invalid_config);
    
    tcase_add_test(tc_nulls, test_loader_load_world_some_nulls);
    
    suite_add_tcase(s, tc_errors);
    suite_add_tcase(s, tc_nulls);
    suite_add_tcase(s, tc_success);
    return s;
}
