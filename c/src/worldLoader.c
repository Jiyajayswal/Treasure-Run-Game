
#define WORLD_LOADER_H


#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "room.h"

#include "graph.h"     // assuming Graph is defined here
#include "player.h"    // Player is defined here
#include "types.h"



#include "world_loader.h"  
#include "datagen.h"


static Status copy_floor_grid(Room *r, const DG_Room *dg);
static Status copy_portals(Room *r, const DG_Room *dg);
static Status copy_treasures(Room *r, const DG_Room *dg);
static Status process_room(Graph *graph, Room **first_room, int *room_count);
static void build_connectivity(Graph *graph);
static void copy_charset(Charset *charset_out);



static Status copy_pushables(Room *r, const DG_Room *dg)
{
    if (dg->pushable_count <= 0) {
        return OK;
    }

    Pushable *pushables = malloc(
        (size_t)dg->pushable_count * sizeof(Pushable)
    );

    if (!pushables) {
        return NO_MEMORY;
    }

    for (int i = 0; i < dg->pushable_count; i++) {
        pushables[i].x = dg->pushables[i].x;
        pushables[i].y = dg->pushables[i].y;

        /* Required for reset logic */
        pushables[i].initial_x = dg->pushables[i].x;
        pushables[i].initial_y = dg->pushables[i].y;
    }

    /* Directly assign into Room struct */
    r->pushables = pushables;
    r->pushable_count = dg->pushable_count;

    return OK;
}

static int room_compare(const void *a, const void *b) {
    const Room *ra = a;
    const Room *rb = b;
    if (ra->id < rb->id) return -1;
    if (ra->id > rb->id) return 1;
    return 0;
}

static void room_payload_destroy(void *payload)
{
    if (payload == NULL) {
        return;
    }

    room_destroy((Room *)payload);
}

// Helper: Deep copy floor grid from datagen
static Status copy_floor_grid(Room *r, const DG_Room *dg) {
    if(!dg->floor_grid) {
        return OK;
    }

    size_t grid_size = (size_t)dg->width * (size_t)dg->height * sizeof(bool);
    bool *grid = malloc(grid_size);
    if (!grid) {
        return NO_MEMORY;
    }

    memcpy(grid, dg->floor_grid, grid_size);
    room_set_floor_grid(r, grid);
    return OK;
}

// Helper: Deep copy portals from datagen
static Status copy_portals(Room *r, const DG_Room *dg) {
    if(dg->portal_count <= 0) {
        return OK;
    }

    Portal *portals = malloc((size_t)dg->portal_count * sizeof(Portal));
    if (!portals) {
        return NO_MEMORY;
    }

    for(int idx = 0; idx < dg->portal_count; idx++) {
        portals[idx].id = dg->portals[idx].id;
        portals[idx].x = dg->portals[idx].x;
        portals[idx].y = dg->portals[idx].y;
        portals[idx].target_room_id = dg->portals[idx].neighbor_id;
        portals[idx].name = strdup("portal");

        if(!portals[idx].name) {
            // Cleanup on failure
            for(int j = 0; j < idx; j++) {
                free(portals[j].name);
            }
            free(portals);
            return NO_MEMORY;
        }
    }

    room_set_portals(r, portals, dg->portal_count);
    return OK;
}

// Helper: Deep copy treasures from datagen
static Status copy_treasures(Room *r, const DG_Room *dg) {
    if(dg->treasure_count <= 0) {
        return OK;
    }

    Treasure *treasures = malloc((size_t)dg->treasure_count * sizeof(Treasure));
    if (!treasures) {
        return NO_MEMORY;
    }

    for(int idx = 0; idx < dg->treasure_count; idx++) {
        treasures[idx].id = dg->treasures[idx].global_id;
        treasures[idx].name = strdup(dg->treasures[idx].name);
        treasures[idx].starting_room_id = dg->id;
        treasures[idx].initial_x = dg->treasures[idx].x;
        treasures[idx].initial_y = dg->treasures[idx].y;
        treasures[idx].x = dg->treasures[idx].x;
        treasures[idx].y = dg->treasures[idx].y;
        treasures[idx].collected = false;

        if(!treasures[idx].name) {
            // Cleanup on failure
            for(int j = 0; j < idx; j++) {
                free(treasures[j].name);
            }
            free(treasures);
            return NO_MEMORY;
        }
    }

    room_set_treasures(r, treasures, dg->treasure_count);
    return OK;
}

// Helper: Process a single room from datagen
static Status process_room(Graph *graph, Room **first_room, int *room_count) {
    DG_Room dg = get_next_room();

    Room *r = room_create(dg.id, NULL, dg.width, dg.height);
    if(!r) {
        return NO_MEMORY;
    }

    // Copy floor grid
    Status status = copy_floor_grid(r, &dg);
    if(status != OK) {
        room_destroy(r);
        return status;
    }

    // Copy portals
    status = copy_portals(r, &dg);
    if(status != OK) {
        room_destroy(r);
        return status;
    }

    // Copy treasures
    status = copy_treasures(r, &dg);
    if(status != OK) {
        room_destroy(r);
        return status;
    }

    status = copy_pushables(r, &dg);
if(status != OK) {
    room_destroy(r);
    return status;
}

    // Insert into graph
    GraphStatus gstatus = graph_insert(graph, r);
    if(gstatus != GRAPH_STATUS_OK) {
        room_destroy(r);
        return NO_MEMORY;
    }

    // Track first room
    if(*room_count == 0) {
        *first_room = r;
    }
    (*room_count)++;

    return OK;
}

// Helper: Build graph connectivity from portal links
static void build_connectivity(Graph *graph) {
    const void * const *all_rooms = NULL;
    int total_rooms = 0;
    
    graph_get_all_payloads(graph, &all_rooms, &total_rooms);

    for(int i = 0; i < total_rooms; i++) {
        Room *from_room = (Room *)all_rooms[i];

        for(int portal_idx = 0; portal_idx < from_room->portal_count; portal_idx++) {
            int target_id = from_room->portals[portal_idx].target_room_id;

            if(target_id >= 0) {
                Room key;
                key.id = target_id;
                Room *to_room = (Room *)graph_get_payload(graph, &key);

                if(to_room) {
                    graph_connect(graph, from_room, to_room);
                }
            }
        }
    }
}

// Helper: Copy charset from datagen
static void copy_charset(Charset *charset_out) {
    const DG_Charset *dg_charset = dg_get_charset();

    if(dg_charset) {
        charset_out->wall = dg_charset->wall;
        charset_out->floor = dg_charset->floor;
        charset_out->player = dg_charset->player;
        charset_out->pushable = dg_charset->pushable;
        charset_out->treasure = dg_charset->treasure;
        charset_out->portal = dg_charset->portal;
    }
}

// Main function - now much simpler
Status loader_load_world(const char *config_file, Graph **graph_out, Room **first_room_out,
        int *num_rooms_out, Charset *charset_out) {

    if(!graph_out || !first_room_out || !num_rooms_out || !charset_out) {
        return INVALID_ARGUMENT;
    }

    if(!config_file) {
        return WL_ERR_CONFIG;
    }

    *graph_out = NULL;
    *first_room_out = NULL;
    *num_rooms_out = 0;

    // Start datagen
    int dg_status = start_datagen(config_file);
    if(dg_status == DG_ERR_CONFIG) {
        return WL_ERR_CONFIG;
    }
    if(dg_status != DG_OK) {
        return WL_ERR_DATAGEN;
    }

    // Create graph
    GraphStatus gstatus = graph_create(room_compare, room_payload_destroy, graph_out);
    if(gstatus != GRAPH_STATUS_OK) {
        stop_datagen();
        return NO_MEMORY;
    }

    Graph *graph = *graph_out;
    int room_count = 0;

    // Process all rooms from datagen
    while(has_more_rooms()) {
        Status status = process_room(graph, first_room_out, &room_count);
        if(status != OK) {
            graph_destroy(graph);
            stop_datagen();
            return status;
        }
    }

    // Build connectivity graph
    build_connectivity(graph);

    // Copy charset
    copy_charset(charset_out);

    // Cleanup and return
    stop_datagen();
    *graph_out = graph;
    *num_rooms_out = room_count;

    return OK;
}

