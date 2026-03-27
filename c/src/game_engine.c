

#include <stdlib.h>
#include <stdio.h>



#include "world_loader.h"
#include "datagen.h"

#include "graph.h"     // assuming Graph is defined here
#include "player.h"    // Player is defined here
#include "types.h"

#include "game_engine.h"
#include "room.h"

Status game_engine_get_adjacency_matrix(const GameEngine *eng, int **matrix_out, int **room_ids_out, int *size_out);
Status game_engine_get_room_treasure_status(const GameEngine *eng, int room_id, int *has_treasure_out);
Status game_engine_get_total_treasure_count(const GameEngine *eng, int *count_out);


Status game_engine_get_portal_directions(const GameEngine *eng,
                                          int **data_out,
                                          int *count_out);



Status game_engine_get_portal_directions(const GameEngine *eng,
                                          int **data_out,
                                          int *count_out) {
    if (!eng || !data_out || !count_out) return INVALID_ARGUMENT;
    if (!eng->graph) return INTERNAL_ERROR;

    int room_count = 0;
    const void * const *payloads = NULL;
    graph_get_all_payloads(eng->graph, &payloads, &room_count);

    /* warning 1: braces around loop body */
    int total = 0;
    for (int i = 0; i < room_count; i++) {
        total += ((Room *)payloads[i])->portal_count;
    }

    /* warning 2: malloc of 0 bytes when total=0 */
    if (total == 0) {
        *data_out = NULL;
        *count_out = 0;
        return OK;
    }

    /* Each portal: [from_room_id, to_room_id, direction] */
    int *data = malloc(sizeof(int) * (size_t)total * 3);
    if (!data) return NO_MEMORY;

    int idx = 0;
    for (int i = 0; i < room_count; i++) {
        Room *r = (Room *)payloads[i];

        /* warning 3: split declarations onto separate lines */
        int w = r->width;
        int h = r->height;

        for (int p = 0; p < r->portal_count; p++) {
            int px = r->portals[p].x;
            int py = r->portals[p].y;

            /* warning 4: uninitialised dir — give it a default */
            /* warning 5,6,7,8: braces around all if/else branches */
            int dir = 3; /* default WEST */
            if (py == 0) {
                dir = 0; /* NORTH */
            } else if (py == h - 1) {
                dir = 1; /* SOUTH */
            } else if (px == w - 1) {
                dir = 2; /* EAST */
            } else {
                dir = 3; /* WEST */
            }

            data[idx++] = r->id;
            data[idx++] = r->portals[p].target_room_id;
            data[idx++] = dir;
        }
    }

    *data_out = data;
    *count_out = total;
    return OK;
}

Status game_engine_get_adjacency_matrix(const GameEngine *eng,
                                         int **matrix_out,
                                         int **room_ids_out,
                                         int *size_out) {
    if (!eng || !matrix_out || !room_ids_out || !size_out) return INVALID_ARGUMENT;
    if (!eng->graph) return INTERNAL_ERROR;

    int count = 0;
    const void * const *payloads = NULL;
    GraphStatus gst = graph_get_all_payloads(eng->graph, &payloads, &count);
    if (gst != GRAPH_STATUS_OK) return INTERNAL_ERROR;

    int *ids = malloc(sizeof(int) * (size_t)count);

    /* warning 9: implicit widening — cast to (size_t) before multiply */
    int *matrix = calloc((size_t)count * (size_t)count, sizeof(int));
    if (!ids || !matrix) {
        free(ids);
        free(matrix);
        return NO_MEMORY;
    }

    /* warning 10: braces around loop body */
    for (int i = 0; i < count; i++) {
        ids[i] = ((Room *)payloads[i])->id;
    }

    for (int i = 0; i < count; i++) {
        Room *r = (Room *)payloads[i];
        for (int p = 0; p < r->portal_count; p++) {
            int target = r->portals[p].target_room_id;
            for (int j = 0; j < count; j++) {
                if (ids[j] == target) {
                    matrix[i * count + j] = 1;
                    break;
                }
            }
        }
    }

    *matrix_out = matrix;
    *room_ids_out = ids;
    *size_out = count;
    return OK;
}

Status game_engine_get_room_treasure_status(const GameEngine *eng,
                                             int room_id,
                                             int *has_treasure_out) {
    if (!eng || !has_treasure_out) return INVALID_ARGUMENT;
    Room key; key.id = room_id;
    Room *room = (Room *)graph_get_payload(eng->graph, &key);
    if (!room) return GE_NO_SUCH_ROOM;

    *has_treasure_out = 0;
    for (int i = 0; i < room->treasure_count; i++) {
        if (!room->treasures[i].collected) {
            *has_treasure_out = 1;
            break;
        }
    }
    return OK;
}

Status game_engine_get_total_treasure_count(const GameEngine *eng, int *count_out) {
    if (!eng) return INVALID_ARGUMENT;
    if (!count_out) return NULL_POINTER;
    if (!eng->graph) return INTERNAL_ERROR;

    int total = 0;
    int room_count = 0;
    const void * const *payloads = NULL;
    GraphStatus gst = graph_get_all_payloads(eng->graph, &payloads, &room_count);
    if (gst != GRAPH_STATUS_OK) return INTERNAL_ERROR;

    for (int i = 0; i < room_count; i++) {
        Room *room = (Room *)payloads[i];
        total += room->treasure_count;
    }

    *count_out = total;
    return OK;
}


void game_engine_free_string(void *ptr)
{
    free(ptr);
}




Status game_engine_create(const char *config_file_path, GameEngine **engine_out) {
    if (!config_file_path || !engine_out) {
        return INVALID_ARGUMENT;
    }

    *engine_out = NULL;

    Graph *graph_out = NULL;
    Room *first_room = NULL;
    Charset charset;
    int room_count = 0;

    Status st = loader_load_world(config_file_path, &graph_out,
                                 &first_room, &room_count, &charset);

    if (st != OK) {
        if (graph_out) graph_destroy(graph_out);
        return st;
    }

    if (first_room == NULL) {
        graph_destroy(graph_out);
        return INTERNAL_ERROR;
    }

    int start_x = 0;
    int start_y = 0;
    st = room_get_start_position(first_room, &start_x, &start_y);
    if (st != OK) {
        graph_destroy(graph_out);
        return st;
    }

    Player *player1 = NULL;
    st = player_create(first_room->id, start_x, start_y, &player1);
    if (st != OK) {
        graph_destroy(graph_out);
        return st;
    }

    GameEngine *game_eng = malloc(sizeof(GameEngine));
    if (!game_eng) {
        player_destroy(player1);
        graph_destroy(graph_out);
        return NO_MEMORY;
    }

    game_eng->graph = graph_out;
    game_eng->player = player1;
    game_eng->charset = charset;
    game_eng->initial_room_id = first_room->id;
    game_eng->initial_player_x = start_x;
    game_eng->initial_player_y = start_y;
    game_eng->room_count = room_count;

    *engine_out = game_eng;
    return OK;
}


/*
 * game_engine_destroy
 * -------------------
 * Destroy the game engine and all owned state.
 *
 * This frees:
 *   • The player
 *   • The connectivity graph
 *   • All rooms owned by the graph
 */
void game_engine_destroy(GameEngine *eng){

    if(!eng){
        return;
    }

    if(eng->player){
        player_destroy(eng->player);
    }

    if(eng->graph){
        graph_destroy(eng->graph);
    }
  
    free(eng);

}

/* ============================================================
 * Player Access
 * ============================================================ */

/*
 * Retrieve the current player.
 *
 * The returned pointer is owned by the engine and remains valid
 * for the lifetime of the engine.
 *
 * Returns:
 *   Pointer to the player on success
 *   NULL if eng is NULL
 */
const Player *game_engine_get_player(const GameEngine *eng){

    if(eng == NULL){
        return NULL;
    }

    return eng->player;
}




Status game_engine_move_player(GameEngine *eng, Direction dir)
{
    if (!eng || !eng->player || !eng->graph) {
        return INVALID_ARGUMENT;
    }

    Room key;
    key.id = eng->player->room_id;
    Room *room = (Room *)graph_get_payload(eng->graph, &key);
    if (!room) {
        return GE_NO_SUCH_ROOM;
    }

    int dx = 0;
    int dy = 0;
    switch (dir) {
        case DIR_NORTH: dy = -1; break;
        case DIR_SOUTH: dy =  1; break;
        case DIR_EAST:  dx =  1; break;
        case DIR_WEST:  dx = -1; break;
        default: return INVALID_ARGUMENT;
    }

    int next_x = eng->player->x + dx;
    int next_y = eng->player->y + dy;

    int out_id = -1;
    RoomTileType tile = room_classify_tile(room, next_x, next_y, &out_id);

    switch (tile)
    {
        case ROOM_TILE_INVALID:
        case ROOM_TILE_WALL:
            return ROOM_IMPASSABLE;

        case ROOM_TILE_PUSHABLE:
        {
            Status s = room_try_push(room, out_id, dir);
            if (s != OK) {
                return ROOM_IMPASSABLE;
            }
            eng->player->x = next_x;
            eng->player->y = next_y;
            return OK;
        }

        
        case ROOM_TILE_TREASURE:
        {
            Treasure *t = NULL;
            Status s = room_pick_up_treasure(room, out_id, &t);
            if (s != OK) {
                // Already collected - treat as floor, just move
                eng->player->x = next_x;
                eng->player->y = next_y;
                return OK;
            }
            s = player_try_collect(eng->player, t);
            if (s != OK) {
                return ROOM_IMPASSABLE;
            }
            // Collect but don't move (TA spec)
            return OK;
        }

       
        case ROOM_TILE_PORTAL:
        {
            Room key2;
            key2.id = out_id;
            Room *next_room = (Room *)graph_get_payload(eng->graph, &key2);
            if (!next_room) {
                return GE_NO_SUCH_ROOM;
            }
            int start_x = 0;
            int start_y = 0;
            Status s = room_get_start_position(next_room, &start_x, &start_y);
            if (s != OK) {
                return INTERNAL_ERROR;
            }
            eng->player->room_id = out_id;
            eng->player->x = start_x;
            eng->player->y = start_y;
            return OK;
        }

        case ROOM_TILE_FLOOR:
            eng->player->x = next_x;
            eng->player->y = next_y;
            return OK;
    }

    return INTERNAL_ERROR;
}
/* ============================================================
 * Metadata Queries
 * ============================================================ */

/*
 * Retrieve the total number of rooms in the world.
 *
 * Returns:
 *   OK on success (count_out is set)
 *   INVALID_ARGUMENT if eng is NULL
 *   NULL_POINTER if count_out is NULL
 */
Status game_engine_get_room_count(const GameEngine *eng, int *count_out){

    if(eng == NULL){
        return INVALID_ARGUMENT;
    }

    if(count_out == NULL){
        return NULL_POINTER;
    }

    *count_out = eng->room_count;

    return OK;
   
}

/*
 * Retrieve the width and height of the player's current room.
 *
 * Returns:
 *   OK on success (width_out and height_out are set)
 *   INVALID_ARGUMENT if eng is NULL
 *   NULL_POINTER if width_out or height_out are NULL
 *   INTERNAL_ERROR if player or room is invalid
 *   GE_NO_SUCH_ROOM if the current room cannot be found
 */
Status game_engine_get_room_dimensions(const GameEngine *eng, int *width_out, int *height_out){

    if(eng == NULL){
        return INVALID_ARGUMENT;
    }

    if(width_out == NULL || height_out == NULL){
        return NULL_POINTER;
    }

    if(eng->player == NULL || eng->graph == NULL){
        return INTERNAL_ERROR;
    }

    Room key;
    key.id = eng->player->room_id;
    
    //const Room *room = graph_get_payload(eng->graph, &key );
    //Room key;
    //key.id = room_id;
    const Room *room = graph_get_payload(eng->graph, &key);
    
    if(room == NULL){
        return GE_NO_SUCH_ROOM;
    }

    int w = room_get_width(room);
    int h = room_get_height(room);

    if(w <= 0 || h <= 0){
        return INTERNAL_ERROR;
    }
    *width_out = w;
    *height_out = h;

    return OK;


    
}


/*
 * Reset the game to its initial state.
 *
 * Effects:
 *   • Player returns to starting room and position
 *
 * Returns:
 *   OK on success
 *   INVALID_ARGUMENT if eng is NULL
 *   INTERNAL_ERROR if reset cannot complete
 */
// Status game_engine_reset(GameEngine *eng){

//     if(eng == NULL){
//         return INVALID_ARGUMENT;
//     }

//     if(eng->player == NULL || eng->graph == NULL){
//         return INTERNAL_ERROR;
//     }


//     Room key;
//     key.id = eng->initial_room_id;

//     Room *initial_room = (Room *)graph_get_payload(eng->graph, &key);
//     if (initial_room == NULL)
//         return INTERNAL_ERROR;  // cannot find the initial room

//     // Reset player's room and coordinates
//     eng->player->room_id = eng->initial_room_id;
   
//     eng->player->x = eng->initial_player_x;
    
//     eng->player->y = eng->initial_player_y;

//     return OK;


// }
Status game_engine_reset(GameEngine *eng)
{
    if (!eng) return INVALID_ARGUMENT;
    if (!eng->graph || !eng->player) return INTERNAL_ERROR;

    int count = graph_size(eng->graph);
    const void * const *payloads = NULL;
    GraphStatus gst = graph_get_all_payloads(eng->graph, &payloads, &count);
    if (gst != GRAPH_STATUS_OK) return INTERNAL_ERROR;

    for (int i = 0; i < count; i++) {
        Room *room = (Room *)payloads[i];

        // /* Reset treasures */
        // for (int t = 0; t < room->treasure_count; t++) {
        //     room->treasures[t].collected = false;
        // }
        for (int t = 0; t < room->treasure_count; t++) {
            room->treasures[t].collected = false;
            room->treasures[t].x = room->treasures[t].initial_x;  // ADD
            room->treasures[t].y = room->treasures[t].initial_y;  // ADD
        }

        /* Reset pushables */
        for (int p = 0; p < room->pushable_count; p++) {
            room->pushables[p].x = room->pushables[p].initial_x;
            room->pushables[p].y = room->pushables[p].initial_y;
        }
    }

    /* Reset player */
    player_reset_to_start(eng->player,
                          eng->initial_room_id,
                          eng->initial_player_x,
                          eng->initial_player_y);

    return OK;
}


Status game_engine_render_current_room(const GameEngine *eng, char **str_out)
{
    // if (!eng || !str_out) {
    //     return INVALID_ARGUMENT;
    // }

    if (!eng) {
    return INVALID_ARGUMENT;
}
if (!str_out) {
    return NULL_POINTER;
}


    if ( !eng->player || !eng->graph ) {
        return INTERNAL_ERROR;
    }

    int room_id = eng->player->room_id;
    //const Room *room = graph_get_payload(eng->graph, &room_id);
    Room key;
    key.id = room_id;
    const Room *room = graph_get_payload(eng->graph, &key);
    if (!room) {
        return INTERNAL_ERROR;
    }

    int width = room_get_width(room);
    int height = room_get_height(room);

    /* +1 per row for '\n', +1 for '\0' */
    int buf_size = (width + 1) * height + 1;
    char *buffer = malloc(buf_size);
    if (!buffer) {
        return NO_MEMORY;
    }

    /* Fill buffer with room_render */
    Status st = room_render(room, &eng->charset, buffer, width, height);
    if (st != OK) {
        free(buffer);
        return INTERNAL_ERROR;
    }

    /* Overlay player */
    int px = eng->player->x;
    int py = eng->player->y;
    if (px >= 0 && px < width && py >= 0 && py < height) {
        int index = py * width + px;
        
        
            buffer[index] = eng->charset.player;
        

    }

    /* Add linefeeds for multi-line string */
    char *final_buffer = malloc(buf_size + height); // extra space for '\n's
    if (!final_buffer) {
        free(buffer);
        return NO_MEMORY;
    }

    int k = 0;
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            final_buffer[k++] = buffer[row * width + col];
        }
        final_buffer[k++] = '\n';
    }
    final_buffer[k] = '\0';

    free(buffer);
    *str_out = final_buffer;

    return OK;
}


/*
 * Render a room by ID into a newly allocated string (no player overlay).
 *
 * The output includes:
 *   - Walls and floor
 *   - Portals
 *   - Treasures
 *   - Does NOT include player character
 *
 * The output is formatted as a multi-line string with linefeeds after
 * each row, suitable for printing to the console.
 *
 * Returns:
 *   OK on success (str_out receives newly allocated string)
 *   INVALID_ARGUMENT if eng is NULL
 *   NULL_POINTER if str_out is NULL
 *   GE_NO_SUCH_ROOM if room_id is invalid
 *
 * Ownership:
 *   The caller must free() the returned string.
 */
Status game_engine_render_room(const GameEngine *eng,
                                int room_id,
                               char **str_out){
    if (eng == NULL) {
        return INVALID_ARGUMENT;
    }
    if (str_out == NULL) {
        return NULL_POINTER;
    }
    if (eng->graph == NULL) {
        return GE_NO_SUCH_ROOM;
    }

   // const Room *room = graph_get_payload(eng->graph, &room_id);
   Room key;
key.id = room_id;
const Room *room = graph_get_payload(eng->graph, &key);
    if (!room) {
        return GE_NO_SUCH_ROOM;
    }

    if (room->width <= 0 || room->height <= 0) {
        return INTERNAL_ERROR;
    }

    int width = room_get_width(room);
    int height = room_get_height(room);

    int buf_size = (width + 1) * height + 1;
    char *buffer = malloc(buf_size);
    if (!buffer) {
        return NO_MEMORY;
    }

    Status st = room_render(room, &eng->charset, buffer, width, height);
    if (st != OK) {
        free(buffer);
        return INTERNAL_ERROR;
    }

    /* Add linefeeds for multi-line string */
    char *final_buffer = malloc(buf_size + height);
    if (!final_buffer) {
        free(buffer);
        return NO_MEMORY;
    }

    int k = 0;
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            final_buffer[k++] = buffer[row * width + col];
        }
        final_buffer[k++] = '\n';
    }
    final_buffer[k] = '\0';

    free(buffer);
    *str_out = final_buffer;

    return OK;
}
/*
 * Retrieve all room IDs in the loaded world.
 *
 * Returns:
 *   OK on success (ids_out and count_out are set)
 *   INVALID_ARGUMENT if eng is NULL
 *   NULL_POINTER if ids_out or count_out are NULL
 *   INTERNAL_ERROR if graph is invalid
 *   NO_MEMORY on allocation failure
 *
 * Ownership:
 *   The caller owns the returned array and must free() it.
 */
Status game_engine_get_room_ids(const GameEngine *eng, int **ids_out, int *count_out){

    if (!eng) return INVALID_ARGUMENT;
   
    if (!ids_out || !count_out) return NULL_POINTER;
    if (!eng->graph) return INTERNAL_ERROR;


    int count = graph_size(eng->graph);  // <-- use graph_size
    if (count < 0) return INTERNAL_ERROR;

    const void * const *payloads = NULL;
    GraphStatus gst = graph_get_all_payloads(eng->graph, &payloads, &count);
    if (gst != GRAPH_STATUS_OK) return INTERNAL_ERROR;


    int *ids = malloc(sizeof(int) * count);
    if (!ids) return NO_MEMORY;


    for (int i = 0; i < count; i++) {
     
        Room *room = (Room *)payloads[i];
        ids[i] = room->id;
    }

    *ids_out =ids;
    *count_out =count;
    return OK;
 }



