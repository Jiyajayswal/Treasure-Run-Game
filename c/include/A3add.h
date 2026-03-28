#include <stdbool.h>
#include <stdint.h>

Status game_engine_get_adjacency_matrix(const GameEngine *eng, int **matrix_out, int **room_ids_out, int *size_out);
Status game_engine_get_room_treasure_status(const GameEngine *eng, int room_id, int *has_treasure_out);
Status game_engine_get_total_treasure_count(const GameEngine *eng, int *count_out);


Status game_engine_get_portal_directions(const GameEngine *eng,
                                          int **data_out,
                                          int *count_out);

